#!/usr/bin/env python3
"""Build both platforms and run Phase 6 unit, QEMU, and serial tests."""

import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def run(command: list[str]) -> None:
    """Run a command and stop the suite if it fails.

    @param command Argument vector passed to subprocess.run().
    """
    print("+", " ".join(command))
    subprocess.check_call(command, cwd=ROOT)


def main() -> int:
    """Build firmware images and execute the Phase 6 test sequence.

    @return 0 if every test passes.
    """
    run(["wsl", "-e", "bash", "-lc",
         "cd /mnt/c/git/odometros && make PLATFORM=qemu && make PLATFORM=custom_core"])
    run(["wsl", "-e", "bash", "-lc",
         "cd /mnt/c/git/odometros && bash tests/kernel/test_qemu.sh"])
    run([sys.executable, str(ROOT / "tests" / "unit" / "test_elf2hex.py")])
    run([sys.executable, str(ROOT / "tests" / "unit" / "test_odom_ref.py")])
    run([sys.executable, str(ROOT / "tests" / "kernel" / "test_serial.py")])
    print("PASS phase6")
    return 0


if __name__ == "__main__":
    sys.exit(main())
