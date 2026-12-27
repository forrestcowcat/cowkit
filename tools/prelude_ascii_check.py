#!/usr/bin/env python3
"""CowKit 0.39.05: cowkit_posix/prelude/include is plain ASCII.  Requested by Forrest Cowcat (2026-12-27).

Programs include these headers without -utf-8 (libX11's and Motif's C files); on a Chinese Windows (code page 936)
MSVC then reads a UTF-8 comment as GBK and says C4819.

   python tools/prelude_ascii_check.py [folder]      0: all ASCII; 1: the lines that are not
"""
import os, sys

here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "cowkit_posix", "prelude", "include")
files = bad = 0
for folder, _, names in os.walk(root):
    for name in sorted(names):
        path = os.path.join(folder, name)
        files += 1
        with open(path, "rb") as f:
            for number, line in enumerate(f, 1):
                if any(c > 127 for c in line):
                    bad += 1
                    print(f"{os.path.relpath(path, root)}:{number}: not ASCII")
print(f"{files} headers, {bad} lines not ASCII")
sys.exit(1 if bad or not files else 0)
