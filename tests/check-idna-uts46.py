#!/usr/bin/env python3
"""Scan the non-transitional UTS #46 ToASCII conformance vectors."""

import argparse
import ctypes
import sys
from pathlib import Path


class CStringView(ctypes.Structure):
    _fields_ = [("data", ctypes.c_char_p), ("size", ctypes.c_size_t)]


def decode_field(value: str) -> str:
    value = value.strip()
    if value == '""':
        return ""
    result = []
    index = 0
    while index < len(value):
        if value.startswith("\\x{", index):
            end = value.find("}", index + 3)
            if end < 0:
                raise ValueError("unterminated \\x escape")
            result.append(chr(int(value[index + 3:end], 16)))
            index = end + 1
        elif value.startswith("\\u", index):
            result.append(chr(int(value[index + 2:index + 6], 16)))
            index += 6
        else:
            result.append(value[index])
            index += 1
    return "".join(result)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("library", type=Path)
    parser.add_argument("vectors", type=Path)
    args = parser.parse_args()

    library = ctypes.CDLL(str(args.library), use_errno=True)
    convert = library.c_idna_uts46_to_ascii
    convert.argtypes = [
        CStringView,
        ctypes.c_void_p,
        ctypes.c_size_t,
        ctypes.POINTER(ctypes.c_size_t),
        ctypes.POINTER(ctypes.c_size_t),
    ]
    convert.restype = ctypes.c_int

    checked = 0
    skipped = 0
    failures = []
    for raw_line in args.vectors.read_text(encoding="utf-8").splitlines():
        fields = raw_line.split("#", 1)[0].split(";")
        if not raw_line.strip() or len(fields) < 7:
            continue
        source, to_unicode, _, to_ascii, status = (decode_field(field) for field in fields[:5])
        expect_success = status in ("", "[]")
        expected = to_ascii or to_unicode or source
        try:
            source_bytes = source.encode("utf-8", "surrogatepass")
            expected_bytes = expected.encode("utf-8", "surrogatepass")
        except UnicodeEncodeError:
            skipped += 1
            continue
        output = ctypes.create_string_buffer(4096)
        required = ctypes.c_size_t()
        error_offset = ctypes.c_size_t()
        result = convert(
            CStringView(source_bytes, len(source_bytes)),
            output,
            len(output),
            ctypes.byref(required),
            ctypes.byref(error_offset),
        )
        checked += 1
        actual = output.raw[:required.value] if result == 0 else None
        valid = (result == 0 and actual == expected_bytes) if expect_success else result != 0
        if not valid:
            if len(failures) < 10:
                failures.append((source, status, expected, result, actual, error_offset.value))

    print(f"checked={checked} skipped_ill_formed={skipped} failures={len(failures)}")
    for failure in failures:
        print(f"failure={failure!r}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
