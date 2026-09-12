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


# Instruction validity, used only to tell fill from code. STRICTER THAN THE
# PRIMARY OPCODE: a word whose opcode is legal but whose reserved register
# fields are non-zero is not an instruction, and accepting it throws the
# fill away. 0x5C8B0200 forced this -- opcode 0x17 is BGTZL, which requires
# rt == 0, and there rt = 11; spimdisasm itself emits it as ".word ..."
# with "invalid instruction". Missing it lost the boundary at 0x8018B310.
# Erring LOOSE is the safe direction here: more words counting as code
# means FEWER proposed boundaries, never a wrong one.
SPECIAL_OK = {0,2,3,4,6,7,8,9,0x0C,0x0D,0x10,0x11,0x12,0x13,0x14,0x16,0x17,
              0x18,0x19,0x1A,0x1B,0x1C,0x1D,0x1E,0x1F,
              0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2A,0x2B,0x2C,0x2D,
              0x2E,0x2F,0x38,0x3A,0x3B,0x3C,0x3E,0x3F}
OP_OK = {1,2,3,4,5,6,7,8,9,0xA,0xB,0xC,0xD,0xE,0xF,0x10,0x11,0x14,0x15,0x16,
         0x17,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,
         0x2C,0x2D,0x2E,0x2F,0x30,0x31,0x34,0x35,0x37,0x38,0x39,0x3C,0x3D,0x3F}


def is_code(x):
    op = x >> 26
    rs = (x >> 21) & 0x1F
    rt = (x >> 16) & 0x1F
    rd = (x >> 11) & 0x1F
    sa = (x >> 6) & 0x1F
    f  = x & 0x3F
    if x == 0:
        return True
    if op == 0:
        if f not in SPECIAL_OK:
            return False
        if f in (0, 2, 3) and rs != 0:            # sll/srl/sra
            return False
        if f in (4, 6, 7) and sa != 0:            # sllv/srlv/srav
            return False
        if f == 8 and (rt or rd or sa):           # jr
            return False
        if f == 9 and (rt or sa):                 # jalr
            return False
        if f in (0x10, 0x12) and (rs or rt or sa):  # mfhi/mflo
            return False
        if f in (0x11, 0x13) and (rt or rd or sa):  # mthi/mtlo
            return False
        if f in (0x18, 0x19, 0x1A, 0x1B) and (rd or sa):  # mult/div
            return False
        if f in (0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2A,0x2B,
                 0x2C,0x2D,0x2E,0x2F) and sa != 0:
            return False
        # arithmetic writing $zero is not something cc1 emits
        if rd == 0 and f in (0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2A,
                             0x2B,0,2,3,4,6,7):
            return False
        return True
    if op not in OP_OK:
        return False
    if op == 1:                                   # REGIMM
        return rt in (0,1,2,3,0x10,0x11,0x12,0x13)
    if op in (6, 7, 0x16, 0x17):                  # blez/bgtz/blezl/bgtzl
        return rt == 0
    if op == 0x11:                                # COP1
        if rs in (0,2,4,6):                       # mfc1/cfc1/mtc1/ctc1
            return sa == 0 and f == 0
        if rs == 8:                               # bc1t/bc1f
            return rt in (0,1,2,3)
        if rs in (0x10, 0x11, 0x14, 0x15):        # fmt ops
            return True
        return False
    if op in (0x28,0x29,0x2A,0x2B,0x2E,0x22,0x26,0x20,0x21,0x23,0x24,0x25,
              0x27,0x2C,0x2D,0x2F,0x30,0x31,0x34,0x35,0x37,0x38,0x39,0x3C,
              0x3D,0x3F,0x0F,0x18,0x19,0x1A,0x1B):
        pass
    if op == 0x0F:                                # lui
        return rs == 0
    return True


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
