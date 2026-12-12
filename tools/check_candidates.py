#!/usr/bin/env python3
"""
Check that every preserved near-miss candidate actually carries a body.

The preservation rule -- "preserve every candidate under notes/nearmiss/ with
its measured score in the filename" -- was followed in letter and defeated in
substance four times: the file was created with a header documenting the
diagnosis and NO CODE. A score in a filename with no body behind it is worse
than nothing, because it reads as preserved work and silently is not. Three
functions had to be rebuilt from the ROM because of it.

So the rule is now checkable. Run this in the merge path.

A candidate is a file under notes/nearmiss/ (a new near-miss) or
notes/history/nearmiss/ (the matching-era archive) named *.c. Probe and FALSIFIED
files are held to the same standard: a falsified candidate is only useful if
the thing that was falsified is still readable.

Exit 1 if any candidate has fewer than MIN_LINES lines that carry a brace or a
semicolon after comments and preprocessor directives are stripped. The
threshold is deliberately low -- _ldexpf is a legitimate four-line function --
so this catches the empty-shell case and nothing else.
"""
import glob
import re
import sys

MIN_LINES = 3
GREEN, RED, YELLOW, OFF = "\033[32m", "\033[31m", "\033[33m", "\033[0m"


def code_lines(path):
    s = open(path, errors="replace").read()
    s = re.sub(r"/\*.*?\*/", "", s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    n = 0
    for line in s.split("\n"):
        t = line.strip()
        if not t or t.startswith("#"):
            continue
        if "{" in t or "}" in t or ";" in t:
            n += 1
    return n


def main():
    files = sorted(glob.glob("notes/nearmiss/*.c") + glob.glob("notes/history/nearmiss/*.c"))
    bad = []
    for f in files:
        n = code_lines(f)
        if n < MIN_LINES:
            bad.append((f, n))
    for f, n in bad:
        print("%sBODYLESS%s  %-58s %d code line(s)" % (RED, OFF, f, n))
    print("-" * 72)
    if bad:
        print("%s%d of %d candidates carry no body.%s" % (RED, len(bad), len(files), OFF))
        print("A score in a filename with no code behind it reads as preserved")
        print("work and is not. Write the body or delete the file.")
        return 1
    print("%sall %d candidates carry a body%s" % (GREEN, len(files), OFF))
    return 0


if __name__ == "__main__":
    sys.exit(main())
