#!/usr/bin/env bash
set -euo pipefail
cd /mnt/c/git/odometros

make PLATFORM=qemu

echo "==== QEMU ===="
set +e
timeout 2 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -nographic -kernel build/qemu/kernel.elf \
    > /tmp/phase2-qemu.log 2>&1
status=$?
set -e
echo "qemu_status:${status}"
echo "==== LOG ===="
cat -A /tmp/phase2-qemu.log

grep -q "phase2" /tmp/phase2-qemu.log
grep -q "L" /tmp/phase2-qemu.log
grep -q "H" /tmp/phase2-qemu.log
grep -q "A" /tmp/phase2-qemu.log
grep -q "B" /tmp/phase2-qemu.log
echo "phase2 smoke ok"
