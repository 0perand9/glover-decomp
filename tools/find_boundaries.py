#!/usr/bin/env python3
"""
Find UNDECLARED object boundaries in the ROM's uncarved .text.

The premise, established by tools/check_boundaries.py's FILL verdict: the
period linker padded each object up to a 16-byte boundary and did NOT zero the
fill -- it emitted whatever sat in its buffer, which is why some pads read as
"_imp_??_" or "tor@DU?$". Fill therefore exists only at an object's END, so
finding fill finds a boundary.

Two rules make that precise, and both are load-bearing. They were derived by
calibrating against the 144 declared object starts in the SDK library region
and the 42 in the game's code, then tightening until the false positives
reached zero:

  1. The fill must be NON-EMPTY. A function that happens to end exactly on a
     16-byte boundary proves nothing -- that is check_boundaries' FLUSH case,
     a ~78% bet. Without this rule 80 of 228 hits landed inside objects that
     are byte-exact single TUs.
  2. The fill must LOOK like fill: all zeros, or containing a word that cannot
     be an instruction, or ≥75% printable. Without this rule the scan mistakes
     the code after an early-return "jr $ra" for padding, since a mid-function
     return is followed by a block reached from a branch.

Calibrated result: 0 false positives in either region, recall 67% in the SDK
library and 17% in the game's code.

RECALL IS NOT COMPLETE AND SILENCE IS NOT EVIDENCE. An object whose last
function ends flush on a 16-byte boundary emits no fill and is invisible here.
This tool proposes boundaries; it never rules one out.
"""
import re
import struct
import sys

BASE_ROM = 0x1000
BASE_VRAM = 0x80100000
JR_RA = 0x03E00008


def word(rom, off):
    return struct.unpack(">I", rom[off:off + 4])[0]


def is_code(x):
    """Conservative: could this word be an instruction cc1 would emit?"""
    op = x >> 26
    if x == 0:
        return True
    if op == 0x10:
        # COP0 moves. mfc0 is rs=0, mtc0 is rs=4; the ROM's exception vectors,
        # cache routines and RSP boot microcode are full of them. Rejecting
        # these produced two false positives (0x8010D9C0, where the "fill" is
        # really the three-instruction leaf "mfc0 $v0,$12 / jr $ra / nop", and
        # 0x8011C780 mid-microcode).
        return ((x >> 21) & 0x1F) in (0, 4)
    if op == 0:
        f = x & 0x3F
        rd = (x >> 11) & 0x1F
        if f in (0x0C, 0x0D):
            return True                       # syscall, break
        if rd == 0 and f in (0x20, 0x21, 0x24, 0x25, 0x2A, 0x2B, 0, 2, 3):
            return False                      # writes $zero: not real code
        return f in (0, 2, 3, 4, 6, 7, 8, 9, 0x10, 0x11, 0x12, 0x13, 0x18,
                     0x19, 0x1A, 0x1B, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25,
                     0x26, 0x27, 0x2A, 0x2B)
    return op in (1, 2, 3, 4, 5, 6, 7, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF,
                  0x11, 0x14, 0x15, 0x16, 0x17, 0x20, 0x21, 0x22, 0x23, 0x24,
                  0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x31, 0x35, 0x39,
                  0x3D)


def scan(rom, lo, hi):
    """Boundaries in [lo, hi) as ROM offsets. Returns {vram: (words, fill)}."""
    out = {}
    off = lo
    while off + 8 <= hi:
        if word(rom, off) == JR_RA:
            after = off + 8                      # past jr $ra and its slot
            vram = BASE_VRAM + after - BASE_ROM
            pad = (-vram) % 16
            if pad >= 4 and after + pad <= hi:               # rule 1
                fill = [word(rom, after + 4 * i) for i in range(pad // 4)]
                raw = b"".join(struct.pack(">I", f) for f in fill)
                printable = sum(1 for c in raw if 32 <= c < 127)
                if (all(f == 0 for f in fill)                # rule 2
                        or any(not is_code(f) for f in fill)
                        or printable >= 0.75 * len(raw)):
                    out[BASE_VRAM + (after + pad) - BASE_ROM] = (pad // 4, fill)
            off = after
        else:
            off += 4
    return out


def load_yaml(path="glover.yaml"):
    rows = []
    for line in open(path):
        m = re.match(r"\s+- \[(0x[0-9A-Fa-f]+)\s*,\s*(\w+)\s*,\s*([\w/]+)", line)
        if m:
            rows.append((int(m.group(1), 16), m.group(2), m.group(3)))
    rows.sort()
    return rows


def main():
    rom = open("baserom.z64", "rb").read()
    rows = load_yaml()
    declared = {BASE_VRAM + o - BASE_ROM for o, k, n in rows
                if not n.startswith("pad_")}
    # uncarved asm subsegments hold the code with no TU yet
    todo = []
    for i, (off, kind, name) in enumerate(rows):
        if kind == "asm" and re.match(r"main", name) and i + 1 < len(rows):
            todo.append((name, off, rows[i + 1][0]))

    total = 0
    for name, lo, hi in todo:
        found = scan(rom, lo, hi)
        new = {a: v for a, v in found.items() if a not in declared}
        if not new:
            continue
        print("%s  (%d B, vram 0x%08X-0x%08X)  %d candidate(s)"
              % (name, hi - lo, BASE_VRAM + lo - BASE_ROM,
                 BASE_VRAM + hi - BASE_ROM, len(new)))
        for a in sorted(new):
            n, fill = new[a]
            raw = b"".join(struct.pack(">I", f) for f in fill)
            txt = "".join(chr(c) if 32 <= c < 127 else "." for c in raw)
            kind = "zero" if all(f == 0 for f in fill) else "debris"
            print("    0x%08X   %d word %-6s |%s|" % (a, n, kind, txt))
        total += len(new)
        print()
    print("%d undeclared object-boundary candidates." % total)
    print("Recall is incomplete: an object ending flush emits no fill and is")
    print("invisible here. This proposes boundaries; it never rules one out.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
