#!/usr/bin/env python3
"""
List comment blocks that a removed declaration left behind.

    orphans.py BASE          BASE is the commit to compare the working tree with

Moving a declaration into a shared header deletes its line from the .c. A
comment that sat directly above it then describes nothing, or worse, the next
declaration. This prints every place where a line removed since BASE had a
comment block directly above it and now has a blank line (or the end of a
block) below, so each can be moved to the header or deleted by hand.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def main():
    base = sys.argv[1]
    diff = subprocess.run(["git", "diff", "-U0", base, "--", "src"], cwd=ROOT, capture_output=True, text=True).stdout
    cur = None
    n = 0
    for ln in diff.split("\n"):
        m = re.match(r"^\+\+\+ b/(.*)$", ln)
        if m:
            cur = m.group(1)
            lines = open(os.path.join(ROOT, cur)).read().split("\n")
            continue
        m = re.match(r"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@", ln)
        if not m or cur is None:
            continue
        removed = int(m.group(2) or 1)
        added = int(m.group(4) or 1)
        new_at = int(m.group(3))            # with +N,0 the hunk sits AFTER line N
        if removed == 0 or added != 0:
            continue
        above = new_at - 1                  # 0-based index of the line above the gap
        below = new_at
        if above < 0 or not lines[above].rstrip().endswith("*/"):
            continue
        if below < len(lines) and lines[below].strip() and not lines[below].lstrip().startswith("/*"):
            continue                        # something is still under the comment
        k = above
        while k >= 0 and "/*" not in lines[k]:
            k -= 1
        if k < 0 or not lines[k].lstrip().startswith("/*"):
            continue
        n += 1
        print("%s:%d" % (cur, k + 1))
        for l in lines[k:above + 1]:
            print("    " + l)
    print("%d orphaned comment block(s)" % n)


if __name__ == "__main__":
    main()
