#!/usr/bin/env python3
"""Generate sg_seed.h: the per-build random seed for sgobf.h.

Reads 32 bytes from os.urandom and emits them as four uint64
constants. Invoked from CMake as a custom command into the build
directory, so every fresh build tree gets a fresh seed and the
header is never committed. With --fixed it emits a deterministic
seed instead (host test builds only):

    gen_seed.py <output.h> [--fixed]
"""
import hashlib
import os
import struct
import sys


def main():
    dst = sys.argv[1]
    fixed = len(sys.argv) > 2 and sys.argv[2] == "--fixed"
    if fixed:
        raw = hashlib.sha256(b"sgobf host test seed").digest()
    else:
        raw = os.urandom(32)
    words = struct.unpack("<4Q", raw)
    lines = [
        "#pragma once",
        "#include <cstdint>",
        "",
    ]
    for i, w in enumerate(words):
        lines.append("#define SG_SEED_%d 0x%016xULL" % (i, w))
    lines.append("")
    with open(dst, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    print("gen_seed: %s seed -> %s" % ("fixed" if fixed else "random", dst))


if __name__ == "__main__":
    main()
