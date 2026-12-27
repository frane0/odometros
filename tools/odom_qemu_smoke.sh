#!/usr/bin/env bash
# Boot QEMU, start odometry, and require $ODO telemetry.
set -euo pipefail
cd /mnt/c/git/odometros

log=/tmp/odom-qemu.log
fail() {
    echo "FAIL qemu odom: $1"
    echo "==== LOG ===="
    cat -A "$log" || true
    exit 1
}

(
    sleep 0.4
    printf "odom\n"
    sleep 2.5
    printf "\x03"
    sleep 0.3
) | timeout 8 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -display none \
    -chardev stdio,id=serial0,mux=on,signal=off \
    -mon chardev=serial0,mode=readline \
    -serial chardev:serial0 \
    -kernel build/qemu/kernel.elf \
    > "$log" 2>&1 || true

grep -q "odom imu missing" "$log" || fail "odom did not start"
grep -q "odom calib" "$log" || fail "calibration banner missing"
grep -q "\$ODO," "$log" || fail "missing \$ODO telemetry"
echo "PASS qemu odom"
