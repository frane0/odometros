#!/usr/bin/env bash
set -euo pipefail
cd /mnt/c/git/odometros

make PLATFORM=qemu
make PLATFORM=custom_core

echo "==== QEMU still boots ===="
set +e
(
    sleep 0.3
    printf "uptime\n"
    sleep 0.3
) | timeout 2 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -display none \
    -chardev stdio,id=serial0,mux=on,signal=off \
    -mon chardev=serial0,mode=readline \
    -serial chardev:serial0 \
    -kernel build/qemu/kernel.elf \
    > /tmp/phase5-qemu.log 2>&1
set -e
cat -A /tmp/phase5-qemu.log
grep -q "ticks " /tmp/phase5-qemu.log

echo "==== CUSTOM CORE IMAGE ===="
riscv64-unknown-elf-readelf -h build/custom_core/kernel.elf | grep -E 'Entry|Class|Machine'
riscv64-unknown-elf-size build/custom_core/kernel.elf
python3 - <<'PY'
from pathlib import Path
hex_path = Path("build/custom_core/kernel.hex")
lines = hex_path.read_text(encoding="ascii").splitlines()
assert len(lines) == 8192, len(lines)
assert all(len(line) == 8 for line in lines)
print("hex_words", len(lines))
print("first_word", lines[0])
PY
entry=$(riscv64-unknown-elf-readelf -h build/custom_core/kernel.elf | awk '/Entry point/ {print $4}')
test "$entry" = "0x0"
echo "phase5 smoke ok"
