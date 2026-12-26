#!/usr/bin/env bash
# QEMU kernel checks: boot, shell, task start, Ctrl+C, uptime.
set -euo pipefail
cd /mnt/c/git/odometros

log=/tmp/phase6-qemu.log
fail() {
    echo "FAIL qemu: $1"
    echo "==== LOG ===="
    cat -A "$log" || true
    exit 1
}

(
    sleep 0.4
    printf "help\nps\nuptime\n"
    sleep 0.3
    printf "high\n"
    sleep 0.5
    printf "ps\n"
    sleep 0.3
    printf "\x03"
    sleep 0.4
    printf "ps\n"
    sleep 0.3
) | timeout 6 qemu-system-riscv32 -machine virt -cpu rv32 -m 128M -smp 1 \
    -bios none -display none \
    -chardev stdio,id=serial0,mux=on,signal=off \
    -mon chardev=serial0,mode=readline \
    -serial chardev:serial0 \
    -kernel build/qemu/kernel.elf \
    > "$log" 2>&1 || true

grep -q "phase5" "$log" || fail "missing boot banner"
grep -q "shell ready" "$log" || fail "missing shell ready"
grep -q "commands:" "$log" || fail "help did not list commands"
grep -q "idle" "$log" || fail "ps did not show idle"
grep -q "shell" "$log" || fail "ps did not show shell"
grep -q "ticks " "$log" || fail "uptime did not print ticks"
grep -q "started high" "$log" || fail "high did not start"
grep -q "H" "$log" || fail "high task did not print H"
grep -q "stopped " "$log" || fail "Ctrl+C did not stop demo tasks"

# After Ctrl+C the last ps should not list high as a live task.
tail_ps=$(awk 'BEGIN{p=0} /stopped /{p=1} p && /id  name/{buf=""} p{buf=buf $0 "\n"} END{print buf}' "$log")
echo "$tail_ps" | grep -q "high" && fail "high still present after Ctrl+C"

echo "PASS qemu kernel"
