#!/usr/bin/env python3
"""Where one initialiser of string pointers ends and the next begins
(notes/code_801EAB30_DATA.md): cc1 emits one initialiser's strings in
reverse and initialisers in definition order, so a new table starts where a
pointer goes above every string seen so far. Prints each start, and every
word that is not a pointer into runs 13..15."""
import struct
rom = open('baserom.z64', 'rb').read()
OFF = 0x800FF000
def w(a): return struct.unpack_from('>I', rom, a - OFF)[0]
def cs(v):
    o = v - OFF; return rom[o:rom.index(b'\0', o)]
mx = 0
starts = []
a = 0x801EAB2C
while a < 0x801EC740:
    v = w(a)
    if 0x80101F70 <= v < 0x80105910:
        if v > mx:
            starts.append(a)
            print('%08X start  -> %08X %r' % (a, v, cs(v)))
        mx = max(mx, v)
    elif v:
        print('%08X nonptr %08X' % (a, v))
    a += 4
