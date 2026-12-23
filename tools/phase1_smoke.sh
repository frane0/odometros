#!/usr/bin/env bash
set -euo pipefail
cd /mnt/c/git/odometros

make PLATFORM=qemu

echo "==== QEMU ===="
set +e
timeout 4 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -nographic -kernel build/qemu/kernel.elf \
    > /tmp/phase1-qemu.log 2>&1
status=$?
set -e
echo "qemu_status:${status}"
echo "==== LOG ===="
cat -A /tmp/phase1-qemu.log

grep -q "illegal instruction caught" /tmp/phase1-qemu.log
grep -q "resumed after illegal" /tmp/phase1-qemu.log
grep -q "tick 1" /tmp/phase1-qemu.log
grep -q "tick 2" /tmp/phase1-qemu.log
echo "phase1 smoke ok"
