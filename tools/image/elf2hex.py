#!/usr/bin/env python3
"""Convert a custom-core binary image into 8192 $readmemh words."""

import argparse
import pathlib
import sys

RAM_BYTES = 32 * 1024
WORD_COUNT = RAM_BYTES // 4


def main() -> int:
    """Read a raw binary, pad it to 32 KiB, and write hex words.

    @return Process exit status. 0 on success, 1 if the image is too large.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=pathlib.Path)
    parser.add_argument("hexfile", type=pathlib.Path)
    args = parser.parse_args()

    data = args.binary.read_bytes()
    if len(data) > RAM_BYTES:
        print(f"image is {len(data)} bytes, RAM is {RAM_BYTES}", file=sys.stderr)
        return 1

    data = data + bytes(RAM_BYTES - len(data))
    lines = []
    for offset in range(0, RAM_BYTES, 4):
        word = int.from_bytes(data[offset:offset + 4], "little")
        lines.append(f"{word:08x}")

    args.hexfile.write_text("\n".join(lines) + "\n", encoding="ascii")
    print(f"wrote {WORD_COUNT} words to {args.hexfile}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
