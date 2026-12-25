#!/usr/bin/env bash
set -euo pipefail
cd /mnt/c/git/odometros

make PLATFORM=qemu

echo "==== QEMU ===="
set +e
(
    sleep 0.4
    printf "help\nhigh\nps\n"
    sleep 0.4
    printf "\x03"
    sleep 0.3
    printf "ps\nuptime\n"
    sleep 0.5
) | timeout 4 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -display none \
    -chardev stdio,id=serial0,mux=on,signal=off \
    -mon chardev=serial0,mode=readline \
    -serial chardev:serial0 \
    -kernel build/qemu/kernel.elf \
    > /tmp/phase3-qemu.log 2>&1
status=$?
set -e
echo "qemu_status:${status}"
echo "==== LOG ===="
cat -A /tmp/phase3-qemu.log

grep -q "phase3" /tmp/phase3-qemu.log
grep -q "shell ready" /tmp/phase3-qemu.log
grep -q "started high" /tmp/phase3-qemu.log
grep -q "\^C" /tmp/phase3-qemu.log
grep -q "ticks " /tmp/phase3-qemu.log
echo "phase3 smoke ok"
