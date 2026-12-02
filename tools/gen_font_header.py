#!/usr/bin/env python3
"""Generate sg_font_generated.h: the embedded UI font bytes.

Reads the committed Roboto-Regular.ttf asset and emits it as a C
byte array. Invoked from CMake as a custom command into the build
directory; the .ttf in native/assets/ is the source of truth, so
no giant header is committed and no network is needed at build
time:

    gen_font_header.py <input.ttf> <output.h>
"""
import sys


def main():
    src, dst = sys.argv[1], sys.argv[2]
    with open(src, "rb") as f:
        data = f.read()
    if len(data) < 4 or data[:4] != b"\x00\x01\x00\x00":
        raise SystemExit("gen_font_header: %s is not a TTF" % src)
    lines = [
        "#pragma once",
        "",
        "static const unsigned char kSgFontRoboto[] = {",
    ]
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        lines.append("    " + ",".join("0x%02x" % b for b in chunk) + ",")
    lines.append("};")
    lines.append(
        "static const unsigned int kSgFontRobotoSize = %d;" % len(data))
    lines.append("")
    with open(dst, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    print("gen_font_header: %d bytes -> %s" % (len(data), dst))


if __name__ == "__main__":
    main()
