#!/usr/bin/env python3
"""Host-side checks for the custom-core hex image generator."""

import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools" / "image" / "elf2hex.py"


def fail(message: str) -> None:
    """Print a failure message and exit with status 1.

    @param message Description of the failed check.
    """
    print(f"FAIL unit: {message}")
    sys.exit(1)


def main() -> int:
    """Convert a tiny binary and the built kernel image, then check sizes.

    @return 0 if every check passes.
    """
    with tempfile.TemporaryDirectory() as tmp:
        binary = pathlib.Path(tmp) / "sample.bin"
        hexfile = pathlib.Path(tmp) / "sample.hex"
        binary.write_bytes(b"\x17\x81\x00\x00")
        subprocess.check_call([sys.executable, str(TOOL), str(binary), str(hexfile)])
        lines = hexfile.read_text(encoding="ascii").splitlines()
        if len(lines) != 8192:
            fail(f"expected 8192 words, got {len(lines)}")
        if lines[0] != "00008117":
            fail(f"first word {lines[0]} != 00008117")
        if any(len(line) != 8 for line in lines):
            fail("hex line width is not 8")

    built = ROOT / "build" / "custom_core" / "kernel.hex"
    if not built.exists():
        fail(f"missing {built}")
    built_lines = built.read_text(encoding="ascii").splitlines()
    if len(built_lines) != 8192:
        fail(f"built hex has {len(built_lines)} words")

    print("PASS unit elf2hex")
    return 0


if __name__ == "__main__":
    sys.exit(main())
