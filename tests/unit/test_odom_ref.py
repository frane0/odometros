#!/usr/bin/env python3
"""Host checks for the IEEE-754 / Q16.16 odometry reference."""

import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools" / "reference" / "odom_ref.py"


def fail(message: str) -> None:
    """Print a failure message and exit with status 1.

    @param message Description of the failed check.
    """
    print(f"FAIL unit: {message}")
    sys.exit(1)


def main() -> int:
    """Run the built-in reference vectors and require H4 bounds.

    @return 0 if the reference reports PASS for every vector.
    """
    proc = subprocess.run(
        [sys.executable, str(TOOL), "--self-test"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    sys.stdout.write(proc.stdout)
    sys.stderr.write(proc.stderr)
    if proc.returncode != 0:
        fail("odom_ref self-test did not meet H4 bounds")
    if "PASS straight" not in proc.stdout:
        fail("missing straight vector result")
    print("PASS unit odom_ref")
    return 0


if __name__ == "__main__":
    sys.exit(main())
