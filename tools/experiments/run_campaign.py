#!/usr/bin/env python3
"""Run the FPGA experiment campaign over the UART1 console.

Examples:
  python tools/experiments/run_campaign.py --port COM7 --platform custom_core
  python tools/experiments/run_campaign.py --port COM7 --platform neorv32 --skip-manual
"""

from __future__ import annotations

import argparse
import csv
import pathlib
import re
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[2]
REF = ROOT / "tools" / "reference" / "odom_ref.py"

BENCH_RE = re.compile(
    r"\$BENCH,(irq|switch|jitter),n=(\d+),min=(\d+),med=(\d+),p95=(\d+),max=(\d+),mean=(\d+)"
)
BENCHUS_RE = re.compile(
    r"\$BENCHUS,(irq|switch),med_us=(\d+),p95_us=(\d+),max_us=(\d+)"
)
DEADLINE_RE = re.compile(
    r"\$BENCH,deadline,miss=(\d+),n=(\d+),peak_cycles=(\d+),period_cycles=(\d+),peak_ppm=(\d+)"
)
ODO_RE = re.compile(
    r"\$ODO,(\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+),(\d+),(\d+),(\d+),(\d+),(\d+)"
)
RAW_RE = re.compile(r"\$RAW,(-?\d+),(-?\d+),(-?\d+)")
ENC_RE = re.compile(
    r"\$ENC,(\d+),(-?\d+),(-?\d+),(-?\d+),(\d+),(-?\d+),(-?\d+),(\d+)"
)


def read_for(port, seconds: float) -> str:
    """Read UART text for a fixed window.

    @param port Open serial port.
    @param seconds Capture duration.
    @return Decoded ASCII text.
    """
    deadline = time.time() + seconds
    chunks: list[bytes] = []
    while time.time() < deadline:
        data = port.read(256)
        if data:
            chunks.append(data)
    return b"".join(chunks).decode("ascii", errors="replace")


def command(port, text: str, wait: float) -> str:
    """Send one shell line and collect the reply.

    @param port Open serial port.
    @param text Command without newline.
    @param wait Seconds to keep reading after the command.
    @return UART text received after the command.
    """
    port.write((text + "\n").encode("ascii"))
    port.flush()
    return read_for(port, wait)


def wait_token(port, token: str, timeout: float, log: list[str]) -> str:
    """Read until token appears or timeout expires.

    @param port Open serial port.
    @param token Substring that ends the wait.
    @param timeout Maximum seconds to wait.
    @param log Accumulator for the session log.
    @return Text collected while waiting.
    """
    deadline = time.time() + timeout
    collected = ""
    while time.time() < deadline:
        chunk = read_for(port, 0.2)
        if chunk:
            collected += chunk
            log.append(chunk)
            if token in collected:
                return collected
    return collected


def parse_bench(text: str) -> dict:
    """Extract bench summary fields from UART text.

    @param text Capture that may contain $BENCH lines.
    @return Nested dictionary of parsed measurements.
    """
    out: dict = {"irq": {}, "switch": {}, "jitter": {}, "deadline": {}}
    for match in BENCH_RE.finditer(text):
        kind = match.group(1)
        out[kind] = {
            "n": int(match.group(2)),
            "min": int(match.group(3)),
            "med": int(match.group(4)),
            "p95": int(match.group(5)),
            "max": int(match.group(6)),
            "mean": int(match.group(7)),
        }
    for match in BENCHUS_RE.finditer(text):
        kind = match.group(1)
        out.setdefault(kind, {})
        out[kind]["med_us"] = int(match.group(2))
        out[kind]["p95_us"] = int(match.group(3))
        out[kind]["max_us"] = int(match.group(4))
    match = DEADLINE_RE.search(text)
    if match:
        out["deadline"] = {
            "miss": int(match.group(1)),
            "n": int(match.group(2)),
            "peak_cycles": int(match.group(3)),
            "period_cycles": int(match.group(4)),
            "peak_ppm": int(match.group(5)),
        }
    return out


def write_summary(path: pathlib.Path, platform: str, port_name: str,
                  bench: dict, odo_stats: dict, enc_note: str,
                  ref_text: str) -> None:
    """Write a Markdown summary with report placeholders.

    @param path Destination Markdown file.
    @param platform Platform name.
    @param port_name Serial port used.
    @param bench Parsed bench results.
    @param odo_stats Odometry capture statistics.
    @param enc_note Encoder experiment note.
    @param ref_text Host Q16 vs float comparison output.
    """
    irq = bench.get("irq", {})
    sw = bench.get("switch", {})
    jit = bench.get("jitter", {})
    ddl = bench.get("deadline", {})
    lines = [
        f"# Kampanya özeti ({platform})",
        "",
        f"- Port: {port_name}",
        f"- Platform: {platform}",
        "",
        "## D1 kesme gecikmesi",
        f"- n={irq.get('n', '')} medyan={irq.get('med', '')} p95={irq.get('p95', '')} max={irq.get('max', '')} çevrim",
        f"- medyan={irq.get('med_us', '')} p95={irq.get('p95_us', '')} max={irq.get('max_us', '')} us",
        "",
        "## D2 görev geçişi",
        f"- n={sw.get('n', '')} medyan={sw.get('med', '')} p95={sw.get('p95', '')} max={sw.get('max', '')} çevrim",
        f"- medyan={sw.get('med_us', '')} p95={sw.get('p95_us', '')} max={sw.get('max_us', '')} us",
        "",
        "## D3 jitter ve deadline",
        f"- n={jit.get('n', '')} tepe={jit.get('max', '')} çevrim",
        f"- miss={ddl.get('miss', '')} / {ddl.get('n', '')} peak_ppm={ddl.get('peak_ppm', '')}",
        "",
        "## D4 encoder",
        enc_note,
        "",
        "## D5 odometri",
        f"- ornek={odo_stats.get('n', 0)} imu_son={odo_stats.get('imu', '')} "
        f"enc_err={odo_stats.get('enc_err', '')} drop={odo_stats.get('drop', '')} "
        f"ovf={odo_stats.get('ovf', '')}",
        f"- tick araligi medyan={odo_stats.get('dt_med', '')} max={odo_stats.get('dt_max', '')}",
        "",
        "## D6 Q16.16 / IEEE-754",
        "```",
        ref_text.strip() or "(ornek yok)",
        "```",
        "",
        "## Rapora aktarilacak yer tutucular",
        f"- D1_IRQ_MED_CYC={irq.get('med', '[D1_IRQ_MED_CYC]')}",
        f"- D1_IRQ_P95_CYC={irq.get('p95', '[D1_IRQ_P95_CYC]')}",
        f"- D1_IRQ_MAX_CYC={irq.get('max', '[D1_IRQ_MAX_CYC]')}",
        f"- D1_IRQ_MED_US={irq.get('med_us', '[D1_IRQ_MED_US]')}",
        f"- D2_SW_MED_CYC={sw.get('med', '[D2_SW_MED_CYC]')}",
        f"- D2_SW_P95_CYC={sw.get('p95', '[D2_SW_P95_CYC]')}",
        f"- D2_SW_MAX_CYC={sw.get('max', '[D2_SW_MAX_CYC]')}",
        f"- D2_SW_MED_US={sw.get('med_us', '[D2_SW_MED_US]')}",
        f"- D3_JITTER_PEAK_CYC={jit.get('max', '[D3_JITTER_PEAK_CYC]')}",
        f"- D3_JITTER_PEAK_PPM={ddl.get('peak_ppm', '[D3_JITTER_PEAK_PPM]')}",
        f"- D3_DEADLINE_MISS={ddl.get('miss', '[D3_DEADLINE_MISS]')}",
        f"- D3_DEADLINE_N={ddl.get('n', '[D3_DEADLINE_N]')}",
        f"- D5_ODO_N={odo_stats.get('n', '[D5_ODO_N]')}",
        f"- D5_ENC_ERR={odo_stats.get('enc_err', '[D5_ENC_ERR]')}",
        f"- D5_DROP={odo_stats.get('drop', '[D5_DROP]')}",
        f"- D5_OVF={odo_stats.get('ovf', '[D5_OVF]')}",
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8")


def odo_stats(text: str) -> tuple[dict, list[tuple[int, int, int]]]:
    """Parse $ODO and $RAW lines from an odometry capture.

    @param text UART capture.
    @return Statistics dictionary and raw encoder/gyro rows.
    """
    ticks: list[int] = []
    last = {}
    raw_rows: list[tuple[int, int, int]] = []
    for match in ODO_RE.finditer(text):
        ticks.append(int(match.group(1)))
        last = {
            "imu": int(match.group(7)),
            "enc_err": int(match.group(8)),
            "drop": int(match.group(9)),
            "ovf": int(match.group(10)),
        }
    for match in RAW_RE.finditer(text):
        raw_rows.append((int(match.group(1)), int(match.group(2)), int(match.group(3))))
    dts = [b - a for a, b in zip(ticks, ticks[1:]) if b >= a]
    dts_sorted = sorted(dts)
    stats = {
        "n": len(ticks),
        "imu": last.get("imu", ""),
        "enc_err": last.get("enc_err", ""),
        "drop": last.get("drop", ""),
        "ovf": last.get("ovf", ""),
        "dt_med": dts_sorted[len(dts_sorted) // 2] if dts_sorted else "",
        "dt_max": max(dts) if dts else "",
    }
    return stats, raw_rows


def main() -> int:
    """Run the campaign and write results under results/<platform>/.

    @return 0 if the automated bench portion completed.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM7", help="UART1 serial port")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--platform", default="custom_core",
                        choices=["custom_core", "neorv32"])
    parser.add_argument("--skip-manual", action="store_true",
                        help="Skip encoder and odometry interactive steps")
    parser.add_argument("--irq-only", action="store_true",
                        help="Run only boot checks and the interrupt-latency bench")
    parser.add_argument("--odom-seconds", type=float, default=30.0)
    args = parser.parse_args()

    try:
        import serial
    except ImportError:
        print("pyserial gerekli: python -m pip install pyserial", file=sys.stderr)
        return 1

    out_dir = ROOT / "results" / args.platform
    out_dir.mkdir(parents=True, exist_ok=True)
    log: list[str] = []

    port = serial.Serial(args.port, args.baud, timeout=0.2)
    try:
        time.sleep(0.3)
        port.reset_input_buffer()
        port.write(b"\x03")
        port.flush()
        log.append(read_for(port, 0.4))
        port.write(b"\n")
        port.flush()
        boot = read_for(port, 0.5)
        log.append(boot)

        help_txt = command(port, "help", 0.6)
        log.append(help_txt)
        if "bench irq" not in help_txt:
            print("FAIL: karttaki firmware bench komutunu tanimiyor.")
            print("NEORV32 icin tam derleme yapip yeni SOF yukle: help ciktisinda 'bench irq' olmali.")
            print(help_txt)
            return 1

        ps_txt = command(port, "ps", 0.5)
        up_txt = command(port, "uptime", 0.5)
        log.extend([ps_txt, up_txt])
        print("D0 acilis OK")

        print("D1 kesme gecikmesi...")
        irq_txt = command(port, "bench irq", 0.3)
        irq_txt += wait_token(port, "bench done", 8.0, log)
        log.append(irq_txt)
        print(irq_txt)

        if args.irq_only:
            bench = parse_bench(irq_txt)
            (out_dir / "uart.log").write_text("".join(log), encoding="utf-8")
            write_summary(out_dir / "summary.md", args.platform, args.port, bench,
                          {}, "Atlandi (--irq-only).", "")
            irq = bench.get("irq", {})
            if not irq or irq.get("med", 0) > 100000:
                print("UYARI: kesme gecikmesi ornekleri gecersiz gorunuyor.")
                return 1
            print(f"Yazildi: {out_dir / 'summary.md'}")
            return 0

        print("D2 gorev gecisi...")
        sw_txt = command(port, "bench switch", 0.3)
        sw_txt += wait_token(port, "bench done", 8.0, log)
        log.append(sw_txt)
        print(sw_txt)

        print("D3 jitter (yaklasik 20 s)...")
        jit_txt = command(port, "bench jitter", 0.3)
        jit_txt += wait_token(port, "bench done", 40.0, log)
        log.append(jit_txt)
        print(jit_txt)

        bench = parse_bench(irq_txt + sw_txt + jit_txt)
        enc_note = "Atlandi (--skip-manual)."
        odo_capture = ""
        raw_rows: list[tuple[int, int, int]] = []
        stats: dict = {}
        ref_text = ""

        if not args.skip_manual:
            print()
            print("D4: enc yaz, ENC0 milini yaklasik 10 tur ileri, sonra 10 tur geri cevir.")
            input("Hazir olunca Enter...")
            command(port, "enc", 0.4)
            input("Turlar bitince Enter...")
            enc0 = read_for(port, 0.6)
            log.append(enc0)
            port.write(b"\x03")
            port.flush()
            log.append(read_for(port, 0.5))

            print("D4: ENC1 icin ayni islemi tekrarla.")
            input("Hazir olunca Enter...")
            command(port, "enc", 0.4)
            input("Turlar bitince Enter...")
            enc1 = read_for(port, 0.6)
            log.append(enc1)
            port.write(b"\x03")
            port.flush()
            log.append(read_for(port, 0.5))
            enc_note = "ENC0/ENC1 kayitlari uart.log ve enc.csv icindedir."
            enc_rows = ENC_RE.findall(enc0 + enc1)
            with (out_dir / "enc.csv").open("w", newline="", encoding="utf-8") as handle:
                writer = csv.writer(handle)
                writer.writerow(["tick", "c0", "d0", "rev_milli", "e0", "c1", "d1", "e1"])
                writer.writerows(enc_rows)

            print(f"D5: odom baslayacak. {args.odom_seconds:.0f} s boyunca tekerlekleri elle cevir.")
            input("Hazir olunca Enter...")
            command(port, "odom", 1.2)
            odo_capture = read_for(port, args.odom_seconds)
            log.append(odo_capture)
            port.write(b"\x03")
            port.flush()
            log.append(read_for(port, 0.5))
            stats, raw_rows = odo_stats(odo_capture)
            raw_path = out_dir / "odom_raw.csv"
            with raw_path.open("w", newline="", encoding="utf-8") as handle:
                writer = csv.writer(handle)
                writer.writerow(["dnl", "dnr", "gyro_z"])
                writer.writerows(raw_rows)
            if raw_rows:
                proc = subprocess.run(
                    [sys.executable, str(REF), str(raw_path), "--encoder-only"],
                    cwd=ROOT,
                    capture_output=True,
                    text=True,
                    check=False,
                )
                ref_text = proc.stdout + proc.stderr
                print(ref_text)
    finally:
        try:
            port.write(b"\x03")
            port.flush()
        except Exception:
            pass
        port.close()

    (out_dir / "uart.log").write_text("".join(log), encoding="utf-8")
    write_summary(out_dir / "summary.md", args.platform, args.port, bench,
                  stats, enc_note, ref_text)
    print(f"Yazildi: {out_dir / 'summary.md'}")
    if not bench.get("irq") or not bench.get("switch") or not bench.get("jitter"):
        print("UYARI: bench satirlari eksik. uart.log dosyasina bak.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
