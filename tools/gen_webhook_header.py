#!/usr/bin/env python3
"""Generate webhook_generated.hpp: the bug-report webhook URL.

The value is a bearer secret: it is extracted at build time
from the v1 product tree (where it lives SG_OBF'd in source)
and written ONLY into the build directory. It is never
committed and never printed — this script reports its length
only. If the v1 tree cannot be found, an empty value is
generated and the payload's bug report disables sending.

    gen_webhook_header.py <output.h>
"""
import os
import re
import sys


def find_product_main():
    here = os.path.dirname(os.path.abspath(__file__))
    cand = os.path.join(here, "..", "..", "scrabble-go-suggester",
                        "native", "main.cpp")
    cand = os.path.normpath(cand)
    return cand if os.path.exists(cand) else None


def main():
    dst = sys.argv[1]
    url = ""
    src = find_product_main()
    if src:
        text = open(src).read()
        i = text.find("BugPostWebhook")
        if i >= 0:
            m = re.search(r'SG_OBF\(\s*"([^"]+)"\s*"([^"]+)"\)',
                          text[i:i + 2000])
            if m:
                url = m.group(1) + m.group(2)
    with open(dst, "w") as f:
        f.write("#pragma once\n")
        f.write("// Generated at build time. Never commit.\n")
        f.write('#define SG_WEBHOOK_URL "%s"\n' % url)
    print("gen_webhook_header: wrote %s (value length %d)"
          % (dst, len(url)))


if __name__ == "__main__":
    main()
