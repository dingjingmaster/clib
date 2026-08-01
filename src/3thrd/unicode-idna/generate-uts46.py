#!/usr/bin/env python3
"""Generate the embedded non-transitional UTS #46 mapping table."""

import pathlib
import sys


def main() -> None:
    source = pathlib.Path(sys.argv[1])
    output = pathlib.Path(sys.argv[2])
    mappings = []
    ranges = []
    kinds = {"valid": 0, "ignored": 1, "mapped": 2, "deviation": 3, "disallowed": 4}

    for raw_line in source.read_text(encoding="utf-8").splitlines():
        line = raw_line.split("#", 1)[0].strip()
        if not line:
            continue
        fields = [field.strip() for field in line.split(";")]
        start_end = fields[0].split("..")
        start = int(start_end[0], 16)
        end = int(start_end[-1], 16)
        status = fields[1]
        values = [int(value, 16) for value in fields[2].split()] if len(fields) > 2 else []
        if status not in kinds:
            raise ValueError(f"unknown UTS #46 status: {status}")
        offset = len(mappings)
        mappings.extend(values)
        ranges.append((start, end, kinds[status], offset, len(values)))

    with output.open("w", encoding="utf-8", newline="\n") as stream:
        stream.write("/* Generated from Unicode 17.0.0 IdnaMappingTable.txt. */\n")
        stream.write("static const uint32_t gsIdnaUts46Map[] = {\n")
        for index in range(0, len(mappings), 8):
            stream.write("    " + ", ".join(f"0x{value:06x}" for value in mappings[index:index + 8]) + ",\n")
        stream.write("};\n\nstatic const CIdnaUts46Range gsIdnaUts46Ranges[] = {\n")
        for start, end, kind, offset, count in ranges:
            stream.write(f"    {{0x{start:06x}, 0x{end:06x}, {kind}, {offset}, {count}}},\n")
        stream.write("};\n")


if __name__ == "__main__":
    main()
