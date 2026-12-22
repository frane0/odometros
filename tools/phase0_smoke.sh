#!/usr/bin/env bash
set -euo pipefail
cd /mnt/c/git/odometros

echo "==== ELF ===="
riscv64-unknown-elf-readelf -h build/qemu/kernel.elf | grep -E 'Entry|Class|Machine'

echo "==== DISASM ===="
riscv64-unknown-elf-objdump -d build/qemu/kernel.elf | head -n 40

echo "==== QEMU ===="
set +e
timeout 2 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -nographic -kernel build/qemu/kernel.elf \
    > /tmp/phase0-qemu.log 2>&1
status=$?
set -e
echo "qemu_status:${status}"
echo "==== LOG ===="
cat -A /tmp/phase0-qemu.log
