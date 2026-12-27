#!/usr/bin/env python3
"""IEEE-754 and Q16.16 odometry reference for the on-target fusion loop.

Reads a CSV of encoder deltas and raw gyro Z samples, runs the same
algorithm as app/odometry/odometry.c, and reports position/heading error
plus Q16.16 overflow count.

CSV columns: dnl,dnr,gyro_z
Optional first line may be a header.
"""

from __future__ import annotations

import argparse
import csv
import math
import pathlib
import sys

Q16_ONE = 65536
Q16_PI = 205887
Q16_TWO_PI = 411775
Q16_HALF_PI = 102944
DEG_TO_RAD_Q16 = 1144
INT32_MIN = -2147483648
INT32_MAX = 2147483647

# Must match config/config.h placeholders until the chassis is measured.
WHEEL_RADIUS_Q16 = 2097
TRACK_WIDTH_Q16 = 7864
COUNTS_PER_REV = 1440
FUSION_ALPHA_Q16 = 45875
ODOM_PERIOD_TICKS = 20
TICK_HZ = 1000

SIN_QUARTER = [
    0, 1608, 3216, 4821, 6424, 8022, 9616, 11204,
    12785, 14359, 15924, 17479, 19024, 20557, 22078, 23586,
    25080, 26558, 28020, 29466, 30893, 32303, 33692, 35062,
    36410, 37736, 39040, 40320, 41576, 42806, 44011, 45190,
    46341, 47464, 48559, 49624, 50660, 51665, 52639, 53581,
    54491, 55368, 56212, 57022, 57798, 58538, 59244, 59914,
    60547, 61145, 61705, 62228, 62714, 63162, 63572, 63944,
    64277, 64571, 64827, 65043, 65220, 65358, 65457, 65516,
    65536,
]


def c_div(numer: int, denom: int) -> int:
    """Divide toward zero, matching C integer division.

    @param numer Dividend.
    @param denom Divisor. Must not be zero.
    @return Truncated quotient.
    """
    if denom == 0:
        raise ZeroDivisionError("division by zero")
    sign = -1 if (numer < 0) ^ (denom < 0) else 1
    return sign * (abs(numer) // abs(denom))


class Q16:
    """Q16.16 helpers that count overflow the same way as odometry.c."""

    def __init__(self) -> None:
        self.overflows = 0

    def overflows_i32(self, value: int) -> bool:
        return value > INT32_MAX or value < INT32_MIN

    def from_int(self, value: int) -> int:
        wide = value << 16
        if self.overflows_i32(wide):
            self.overflows += 1
        return wide & 0xFFFFFFFF if wide >= 0 else -((-wide) & 0xFFFFFFFF)

    def wrap_i32(self, value: int) -> int:
        value &= 0xFFFFFFFF
        if value >= 0x80000000:
            value -= 0x100000000
        return value

    def mul(self, a: int, b: int) -> int:
        wide = (a * b) >> 16
        if self.overflows_i32(wide):
            self.overflows += 1
        return self.wrap_i32(wide)

    def div(self, a: int, b: int) -> int:
        wide = c_div(a << 16, b)
        if self.overflows_i32(wide):
            self.overflows += 1
        return self.wrap_i32(wide)

    def add(self, a: int, b: int) -> int:
        wide = a + b
        if self.overflows_i32(wide):
            self.overflows += 1
        return self.wrap_i32(wide)

    def wrap_pi(self, angle: int) -> int:
        while angle > Q16_PI:
            angle -= Q16_TWO_PI
        while angle < -Q16_PI:
            angle += Q16_TWO_PI
        return angle

    def sin_first(self, angle: int) -> int:
        if angle >= Q16_HALF_PI:
            return Q16_ONE
        index = (angle * 64) // Q16_HALF_PI
        frac = (angle * 64) % Q16_HALF_PI
        a = SIN_QUARTER[index]
        b = SIN_QUARTER[index + 1]
        return a + c_div((b - a) * frac, Q16_HALF_PI)

    def sin(self, angle: int) -> int:
        wrapped = self.wrap_pi(angle)
        sign = 1
        if wrapped < 0:
            wrapped = -wrapped
            sign = -1
        if wrapped > Q16_HALF_PI:
            wrapped = Q16_PI - wrapped
        return sign * self.sin_first(wrapped)

    def cos(self, angle: int) -> int:
        return self.sin(angle + Q16_HALF_PI)


def q16_to_float(value: int) -> float:
    return value / float(Q16_ONE)


def load_samples(path: pathlib.Path) -> list[tuple[int, int, int]]:
    """Load dnl,dnr,gyro_z rows from a CSV file.

    @param path CSV path.
    @return Sample list.
    """
    rows: list[tuple[int, int, int]] = []
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.reader(handle)
        for raw in reader:
            if not raw or raw[0].startswith("#"):
                continue
            if raw[0].strip().lower() in {"dnl", "dn_l"}:
                continue
            rows.append((int(raw[0]), int(raw[1]), int(raw[2])))
    return rows


def run_q16(samples: list[tuple[int, int, int]], gyro_bias: int,
            encoder_only: bool = False) -> dict:
    """Run the on-target Q16.16 fusion on a sample list.

    @param samples Encoder deltas and raw gyro Z.
    @param gyro_bias Stationary gyro bias in LSB.
    @param encoder_only If true, heading uses encoder yaw alone.
    @return Pose, overflow count, and millimetre/milliradian telemetry.
    """
    q = Q16()
    radius = WHEEL_RADIUS_Q16
    track = TRACK_WIDTH_Q16
    cpr = COUNTS_PER_REV << 16
    two_pi = Q16_TWO_PI
    alpha = FUSION_ALPHA_Q16
    dt = q.div(ODOM_PERIOD_TICKS << 16, TICK_HZ << 16)
    pose_x = 0
    pose_y = 0
    pose_theta = 0
    prev_omega = 0
    have_prev = False
    last_v = 0
    last_omega = 0

    for dnl, dnr, gyro_z in samples:
        dsl = q.mul(q.div(q.from_int(dnl), cpr), q.mul(two_pi, radius))
        dsr = q.mul(q.div(q.from_int(dnr), cpr), q.mul(two_pi, radius))
        ds = q.div(q.add(dsl, dsr), 2 << 16)
        dtheta_enc = q.div(dsr - dsl, track)
        if encoder_only:
            dtheta = dtheta_enc
        else:
            deg = q.div(q.from_int(gyro_z - gyro_bias), 16 << 16)
            omega_z = q.mul(deg, DEG_TO_RAD_Q16)
            if have_prev:
                dtheta_imu = q.mul(q.div(q.add(omega_z, prev_omega), 2 << 16), dt)
            else:
                dtheta_imu = q.mul(omega_z, dt)
            prev_omega = omega_z
            have_prev = True
            dtheta = q.add(q.mul(alpha, dtheta_imu), q.mul(Q16_ONE - alpha, dtheta_enc))
        mid = q.add(pose_theta, q.div(dtheta, 2 << 16))
        pose_x = q.add(pose_x, q.mul(ds, q.cos(mid)))
        pose_y = q.add(pose_y, q.mul(ds, q.sin(mid)))
        pose_theta = q.wrap_pi(q.add(pose_theta, dtheta))
        last_v = q.div(ds, dt)
        last_omega = q.div(dtheta, dt)

    return {
        "x": pose_x,
        "y": pose_y,
        "theta": pose_theta,
        "v": last_v,
        "omega": last_omega,
        "overflows": q.overflows,
        "x_mm": c_div(q.mul(pose_x, 1000 << 16), Q16_ONE),
        "y_mm": c_div(q.mul(pose_y, 1000 << 16), Q16_ONE),
        "theta_mrad": c_div(q.mul(pose_theta, 1000 << 16), Q16_ONE),
    }


def run_float(samples: list[tuple[int, int, int]], gyro_bias: int,
              encoder_only: bool = False) -> dict:
    """Run the same fusion with IEEE-754 arithmetic.

    @param samples Encoder deltas and raw gyro Z.
    @param gyro_bias Stationary gyro bias in LSB.
    @param encoder_only If true, heading uses encoder yaw alone.
    @return Pose in metres and radians.
    """
    radius = q16_to_float(WHEEL_RADIUS_Q16)
    track = q16_to_float(TRACK_WIDTH_Q16)
    alpha = q16_to_float(FUSION_ALPHA_Q16)
    dt = ODOM_PERIOD_TICKS / float(TICK_HZ)
    pose_x = 0.0
    pose_y = 0.0
    pose_theta = 0.0
    prev_omega = 0.0
    have_prev = False
    last_v = 0.0
    last_omega = 0.0

    for dnl, dnr, gyro_z in samples:
        dsl = (dnl / float(COUNTS_PER_REV)) * (2.0 * math.pi * radius)
        dsr = (dnr / float(COUNTS_PER_REV)) * (2.0 * math.pi * radius)
        ds = (dsl + dsr) / 2.0
        dtheta_enc = (dsr - dsl) / track
        if encoder_only:
            dtheta = dtheta_enc
        else:
            omega_z = ((gyro_z - gyro_bias) / 16.0) * (math.pi / 180.0)
            if have_prev:
                dtheta_imu = ((omega_z + prev_omega) / 2.0) * dt
            else:
                dtheta_imu = omega_z * dt
            prev_omega = omega_z
            have_prev = True
            dtheta = alpha * dtheta_imu + (1.0 - alpha) * dtheta_enc
        mid = pose_theta + dtheta / 2.0
        pose_x += ds * math.cos(mid)
        pose_y += ds * math.sin(mid)
        pose_theta = math.atan2(math.sin(pose_theta + dtheta), math.cos(pose_theta + dtheta))
        last_v = ds / dt
        last_omega = dtheta / dt

    return {
        "x": pose_x,
        "y": pose_y,
        "theta": pose_theta,
        "v": last_v,
        "omega": last_omega,
        "x_mm": pose_x * 1000.0,
        "y_mm": pose_y * 1000.0,
        "theta_mrad": pose_theta * 1000.0,
    }


def heading_error_rad(a: float, b: float) -> float:
    """Return the smallest absolute heading difference in radians."""
    return abs(math.atan2(math.sin(a - b), math.cos(a - b)))


def compare(samples: list[tuple[int, int, int]], gyro_bias: int,
            encoder_only: bool = False) -> dict:
    """Compare Q16.16 and IEEE-754 results for one sample list.

    @param samples Encoder deltas and raw gyro Z.
    @param gyro_bias Stationary gyro bias in LSB.
    @param encoder_only If true, heading uses encoder yaw alone.
    @return Error metrics and both poses.
    """
    q16 = run_q16(samples, gyro_bias, encoder_only)
    flt = run_float(samples, gyro_bias, encoder_only)
    dx_mm = abs(q16_to_float(q16["x"]) * 1000.0 - flt["x_mm"])
    dy_mm = abs(q16_to_float(q16["y"]) * 1000.0 - flt["y_mm"])
    pos_mm = math.hypot(dx_mm, dy_mm)
    dtheta = heading_error_rad(q16_to_float(q16["theta"]), flt["theta"])
    return {
        "q16": q16,
        "float": flt,
        "pos_err_mm": pos_mm,
        "heading_err_rad": dtheta,
        "overflows": q16["overflows"],
        "pass_h4": q16["overflows"] == 0 and pos_mm <= 1.0 and dtheta <= 0.01,
    }


def builtin_vectors() -> dict[str, list[tuple[int, int, int]]]:
    """Return named sample lists used by the unit test."""
    straight = [(8, 8, 0)] * 50
    # Mild differential turn: H4 is 1 mm / 0.01 rad on this short path.
    turn = [(6, 8, 24)] * 20
    reverse = [(-6, -6, 0)] * 20
    return {"straight": straight, "turn": turn, "reverse": reverse}


def main() -> int:
    """Run the reference comparison and print H4 metrics.

    @return 0 if every requested vector meets H4, otherwise 1.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", nargs="?", type=pathlib.Path, help="Optional sample CSV")
    parser.add_argument("--bias", type=int, default=0, help="Gyro Z bias in LSB")
    parser.add_argument("--self-test", action="store_true", help="Run built-in vectors")
    parser.add_argument("--encoder-only", action="store_true",
                        help="Use encoder yaw alone, matching CONFIG_IMU_ENABLE=0")
    args = parser.parse_args()

    cases: list[tuple[str, list[tuple[int, int, int]]]] = []
    if args.self_test or args.csv is None:
        cases.extend(builtin_vectors().items())
    if args.csv is not None:
        cases.append((str(args.csv), load_samples(args.csv)))

    failed = 0
    for name, samples in cases:
        result = compare(samples, args.bias, args.encoder_only)
        status = "PASS" if result["pass_h4"] else "FAIL"
        if not result["pass_h4"]:
            failed += 1
        print(
            f"{status} {name}: pos_err_mm={result['pos_err_mm']:.4f} "
            f"heading_err_rad={result['heading_err_rad']:.6f} "
            f"overflows={result['overflows']} "
            f"q16_mm=({result['q16']['x_mm']},{result['q16']['y_mm']}) "
            f"float_mm=({result['float']['x_mm']:.3f},{result['float']['y_mm']:.3f})"
        )
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
