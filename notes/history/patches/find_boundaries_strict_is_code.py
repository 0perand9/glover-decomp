#!/usr/bin/env python3
"""Relaxed re-scan of find_boundaries.py with a STRICTER instruction validator.

find_boundaries.py's is_code() only looks at the primary opcode, so a word
whose opcode is legal but whose reserved register fields are non-zero is
accepted as code and the fill is discarded.  0x5C8B0200 at 0x8018B30C is
exactly that: opcode 0x17 is BGTZL, which requires rt == 0, and here rt = 11.
spimdisasm agrees it is not an instruction -- splat emitted it as
".word 0x5C8B0200 /* invalid instruction */".

This script re-runs the same scan with the reserved-field checks added.  It is
scratch, not a tools/ change.
"""
import struct, sys, re

BASE_ROM = 0x1000
BASE_VRAM = 0x80100000
JR_RA = 0x03E00008

SPECIAL_OK = {0,2,3,4,6,7,8,9,0x0C,0x0D,0x10,0x11,0x12,0x13,0x14,0x16,0x17,
              0x18,0x19,0x1A,0x1B,0x1C,0x1D,0x1E,0x1F,
              0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2A,0x2B,0x2C,0x2D,
              0x2E,0x2F,0x38,0x3A,0x3B,0x3C,0x3E,0x3F}
OP_OK = {1,2,3,4,5,6,7,8,9,0xA,0xB,0xC,0xD,0xE,0xF,0x10,0x11,0x14,0x15,0x16,
         0x17,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,
         0x2C,0x2D,0x2E,0x2F,0x30,0x31,0x34,0x35,0x37,0x38,0x39,0x3C,0x3D,0x3F}

def strict_is_code(x):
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
    out = {}
    off = lo
    while off + 8 <= hi:
        if struct.unpack(">I", rom[off:off+4])[0] == JR_RA:
            after = off + 8
            vram = BASE_VRAM + after - BASE_ROM
            pad = (-vram) % 16
            if pad >= 4 and after + pad <= hi:
                fill = [struct.unpack(">I", rom[after+4*i:after+4*i+4])[0]
                        for i in range(pad//4)]
                raw = b"".join(struct.pack(">I", f) for f in fill)
                printable = sum(1 for c in raw if 32 <= c < 127)
                if (all(f == 0 for f in fill)
                        or any(not strict_is_code(f) for f in fill)
                        or printable >= 0.75*len(raw)):
                    out[BASE_VRAM + after + pad - BASE_ROM] = (pad//4, fill)
            off = after
        else:
            off += 4
    return out

if __name__ == "__main__":
    rom = open("baserom.z64","rb").read()
    lo = int(sys.argv[1],16) - BASE_VRAM + BASE_ROM
    hi = int(sys.argv[2],16) - BASE_VRAM + BASE_ROM
    found = scan(rom, lo, hi)
    for a in sorted(found):
        n, fill = found[a]
        raw = b"".join(struct.pack(">I", f) for f in fill)
        txt = "".join(chr(c) if 32<=c<127 else "." for c in raw)
        kind = "zero" if all(f==0 for f in fill) else "debris"
        print("0x%08X   %d word %-6s |%s|  %s" % (a, n, kind, txt,
              " ".join("%08X"%f for f in fill)))
    print("%d candidates" % len(found))
