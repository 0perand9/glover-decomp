#!/usr/bin/env python3
"""
Apply the original linker's gap rule to splat's linker script.

The rule (notes/LINKER_FILL.md). SN's linker started every object's .text,
.rodata and .data on a 16-byte boundary and left in the gap whatever its own
buffer held there: zeros, or fragments of its memory (the debris). In this
ROM every input section of every object starts 16-aligned, without exception,
and every gap between objects is shorter than 16 bytes except one (the zero
run at 0x801F3640, which is unowned and placed like debris).

So the build does what the linker did:

  * ". = ALIGN(16);" in front of every input statement of the main segment's
    loaded part (.rodata, .text, .data; not .main_bss). Where an object ends
    off the line, that is the zero fill. Where it ends on the line it is a
    no-op.
  * The bytes no alignment can make come from src/sn/linker_debris.s, one
    section per piece, named for its vram address. Each piece is placed
    directly behind the input statement of the object it follows, so the
    fill behind it (if any) is still the ALIGN's zeros. A gap with zeros and
    then debris starts its piece at the gap start; one with debris and then
    zeros ends its piece at the last non-zero byte.

The object a piece follows is found from glover.yaml: the last main-segment
subsegment starting at or below the piece. A gap needs no yaml entry of its
own; where the subsegment in front of it is one splat extracts by extent (an
asm or data blob), a one-element end marker "- [0x...]" stops it there.

    link_fill.py LDSCRIPT_IN LDSCRIPT_OUT [--yaml glover.yaml] [--fill FILE.s]
    link_fill.py --check MAP [--fill FILE.s]   # after linking: every piece
                                               # landed at its own address
"""
import argparse
import re
import sys

import yaml

FILL_DEFAULT = "src/sn/linker_debris.s"
FILL_OBJ = "build/sn/linker_debris.o"
# Section kinds a piece may be (the file's header says what each means).
PIECE_RE = re.compile(r"^\s*\.section\s+\.(debris|unowned|objdata)\.([0-9A-F]{8})\b", re.M)
INPUT_RE = re.compile(r"^(\s*)build/\S+\((\.rodata|\.text|\.data)\);\s*$")


def pieces(path):
    out = [(int(a, 16), "." + k + "." + a) for k, a in PIECE_RE.findall(open(path).read())]
    if len(set(a for a, _ in out)) != len(out):
        sys.exit(f"link_fill: {path}: two pieces at one address")
    return sorted(out)


def main_segment(path):
    doc = yaml.safe_load(open(path))
    for seg in doc["segments"]:
        if isinstance(seg, dict) and seg.get("name") == "main":
            vram = seg["vram"] - seg["start"]
            return seg["subsegments"], vram
    sys.exit("link_fill: no main segment in " + path)


def input_line(sub):
    """The linker-script input statement splat writes for a subsegment."""
    if isinstance(sub, dict):
        typ, name = sub["type"], sub.get("name")
        sec = sub.get("section") or sub.get("linker_section_order")
    else:
        typ, name, sec = sub[1], sub[2] if len(sub) > 2 else None, None
    if typ == "c":
        return f"build/src/{name}.c.o(.text);"
    if typ in (".rodata", ".data", ".text"):
        return f"build/src/{name}.c.o({typ});"
    if typ in ("asm", "hasm"):
        return f"build/asm/{name}.s.o(.text);"
    if typ in ("rodata", "data"):
        return f"build/asm/data/{name}.{typ}.s.o(.{typ});"
    if typ == "o":
        return f"build/{name}.o({sec or '.text'});"
    if typ == "bin":
        return f"build/assets/{name}.bin.o(.data);"
    sys.exit(f"link_fill: cannot place a piece behind a '{typ}' subsegment ({name})")


def predecessor(subs, vram, addr):
    """The subsegment whose object the gap at ADDR follows."""
    best = None
    for i, s in enumerate(subs):
        start = s["start"] if isinstance(s, dict) else s[0]
        if start + vram > addr:
            break
        best = i
    if best is None:
        sys.exit(f"link_fill: piece {addr:08X} is below the main segment")
    i = best
    while isinstance(subs[i], list) and len(subs[i]) == 1:   # an end marker
        i -= 1
    return subs[i]


def generate(args):
    subs, vram = main_segment(args.yaml)
    behind = {}
    for addr, sec in pieces(args.fill):
        behind.setdefault(input_line(predecessor(subs, vram, addr)), []).append(sec)

    out, in_main, placed = [], False, set()
    for line in open(args.ldscript_in).read().split("\n"):
        if re.match(r"^\s*\.main\s", line):
            in_main = True
        elif in_main and re.match(r"^\s*\}", line):
            in_main = False
        m = INPUT_RE.match(line) if in_main else None
        if not m:
            out.append(line)
            continue
        indent = m.group(1)
        out.append(f"{indent}. = ALIGN(16);")
        out.append(line)
        key = line.strip()
        for sec in behind.get(key, []):
            if key in placed:
                sys.exit(f"link_fill: {key} appears twice in the main segment")
            out.append(f"{indent}{FILL_OBJ}({sec});")
        if key in behind:
            placed.add(key)
    missing = set(behind) - placed
    if missing:
        sys.exit("link_fill: no input statement for: " + ", ".join(sorted(missing)))
    open(args.ldscript_out, "w").write("\n".join(out))


def check(args):
    text = open(args.check).read()
    bad = 0
    for addr, sec in pieces(args.fill):
        m = re.search(r"^\s*" + re.escape(sec) + r"\s*\n?\s*0x([0-9a-fA-F]+)\s+0x", text, re.M)
        if not m:
            print(f"link_fill: {sec} is not in the map (discarded?)")
            bad += 1
        elif int(m.group(1), 16) & 0xFFFFFFFF != addr:
            print(f"link_fill: {sec} landed at {int(m.group(1), 16) & 0xFFFFFFFF:08X}")
            bad += 1
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("ldscript_in", nargs="?")
    ap.add_argument("ldscript_out", nargs="?")
    ap.add_argument("--yaml", default="glover.yaml")
    ap.add_argument("--fill", default=FILL_DEFAULT)
    ap.add_argument("--check", metavar="MAP")
    args = ap.parse_args()
    if args.check:
        return check(args)
    if not (args.ldscript_in and args.ldscript_out):
        ap.error("need LDSCRIPT_IN and LDSCRIPT_OUT, or --check MAP")
    generate(args)
    return 0


if __name__ == "__main__":
    sys.exit(main())
