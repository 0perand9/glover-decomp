#!/usr/bin/env python3
"""
Check that every piece of linker output landed at its own address.

The original linker's gap rule (notes/LINKER_FILL.md). SN's linker started
every object's .text, .rodata and .data on a 16-byte boundary and left in the
gap whatever its own buffer held there: zeros, or fragments of its memory
(the debris). In this ROM every input section of every object starts
16-aligned, without exception, and every gap between objects is shorter than
16 bytes except one (the zero run at 0x801F3640, which is unowned and placed
like debris).

The layout, linker_scripts/rom.ld, does what the linker did:

  * ". = ALIGN(16);" in front of every input statement of the main segment's
    loaded part (.rodata, .text, .data; not .main_bss). Where an object ends
    off the line, that is the zero fill. Where it ends on the line it is a
    no-op.
  * The bytes no alignment can make come from src/sn/linker_debris.s, one
    section per piece, named for its vram address (.debris.<ADDR>,
    .unowned.<ADDR>, .objdata.<ADDR>). Each piece is placed directly behind
    the input statement of the object it follows, so the fill behind it (if
    any) is still the ALIGN's zeros. A gap with zeros and then debris starts
    its piece at the gap start; one with debris and then zeros ends its
    piece at the last non-zero byte.

A piece the layout does not name is discarded, and one named behind the wrong
object lands at the wrong address; neither shows in the ROM until something
moves. So after every link:

    link_fill.py --check MAP [--fill FILE.s ...]

reads each FILE.s for its pieces (any ".section .<kind>.<8 hex digits>") and
fails unless every one is in the map at the address in its name.
"""
import argparse
import re
import sys

FILL_DEFAULT = ["src/sn/linker_debris.s"]
PIECE_RE = re.compile(r"^\s*\.section\s+(\.[a-z_]+\.[0-9A-F]{8})\b", re.M)


def pieces(path):
    out = []
    for sec in PIECE_RE.findall(open(path).read()):
        out.append((int(sec.rsplit(".", 1)[1], 16), sec))
    if len(set(a for a, _ in out)) != len(out):
        sys.exit(f"link_fill: {path}: two pieces at one address")
    return sorted(out)


def check(args):
    text = open(args.check).read()
    bad = 0
    for path in args.fill or FILL_DEFAULT:
        for addr, sec in pieces(path):
            m = re.search(r"^\s*" + re.escape(sec) + r"\s*\n?\s*0x([0-9a-fA-F]+)\s+0x", text, re.M)
            if not m:
                print(f"link_fill: {sec} ({path}) is not in the map (not in the layout?)")
                bad += 1
            elif int(m.group(1), 16) & 0xFFFFFFFF != addr:
                print(f"link_fill: {sec} ({path}) landed at {int(m.group(1), 16) & 0xFFFFFFFF:08X}")
                bad += 1
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--check", metavar="MAP", required=True)
    ap.add_argument("--fill", action="append", metavar="FILE.s",
                    help="a file of pieces (repeatable; default %s)" % FILL_DEFAULT[0])
    return check(ap.parse_args())


if __name__ == "__main__":
    sys.exit(main())
