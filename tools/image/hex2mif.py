#!/usr/bin/env python3
"""Convert an 8192-word $readmemh image into a Quartus MIF file."""

import argparse
import pathlib
import sys

WORD_COUNT = 8192


def main() -> int:
    """Read kernel.hex and write a 32-bit MIF with the same contents.

    @return 0 on success, 1 if the hex image is malformed.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("hexfile", type=pathlib.Path)
    parser.add_argument("miffile", type=pathlib.Path)
    args = parser.parse_args()

    lines = [line.strip() for line in args.hexfile.read_text(encoding="ascii").splitlines()
             if line.strip()]
    if len(lines) != WORD_COUNT:
        print(f"expected {WORD_COUNT} words, found {len(lines)}", file=sys.stderr)
        return 1

    out = [
        "WIDTH=32;",
        f"DEPTH={WORD_COUNT};",
        "ADDRESS_RADIX=UNS;",
        "DATA_RADIX=HEX;",
        "CONTENT BEGIN",
    ]
    for index, word in enumerate(lines):
        if len(word) != 8:
            print(f"bad word at {index}: {word}", file=sys.stderr)
            return 1
        int(word, 16)
        out.append(f"{index} : {word};")
    out.append("END;")
    args.miffile.write_text("\n".join(out) + "\n", encoding="ascii")
    print(f"wrote {args.miffile}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
