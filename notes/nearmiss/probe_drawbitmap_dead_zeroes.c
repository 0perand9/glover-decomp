/* PROBE, not a candidate. Tests the obvious explanation for drawbitmap's four
 * dead zero initialisations ($s4-$s7, each written once with zero at
 * 0x801CC2AC-0x801CC2C8 and never read in 1194 instructions) and for the
 * `addiu 2` / `sll 18` / `sll 8` / `or` form its SETTILE w1 takes at six of
 * seven sites.
 *
 *   cpp -nostdinc -Iinclude -I. <this> -o /tmp/p.i
 *   tools/sn272/cc1-sn0001 /tmp/p.i -o /tmp/p.s -O2 -G0 -quiet
 *
 * RESULT: NEGATIVE, both halves. With six plain s32 locals threaded through a
 * three-armed _SHIFTL-built SETTILE, cc1-sn0001 -O2 -G0 gives
 *   - no dead zero initialisations at all: cse propagates the zeros into every
 *     arm, the `or` terms vanish and all four sets are deleted;
 *   - `cms`/`cmt` folded to `li 0x00080000 / ori 0x0200` in each arm, i.e. the
 *     lui/ori form the ROM uses at only ONE site (0x801CC3C4) and not the
 *     register-shift form it uses at the other six.
 *
 * So plain s32 locals are the wrong spelling. Kept so nobody spends the
 * session rediscovering it. The live hypothesis is a narrow-typed local, by
 * analogy with alFxPull's 0x801CA7D8 -- see the note.
 */
typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;

typedef struct Gfx { u32 w0, w1; } Gfx;

#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((1 << (w)) - 1)) << (s)))

#define SETTILE(pkt, fmt, siz, line, tmem, tile, pal, cmt, mt, st, cms, ms, ss) \
{                                                                              \
    Gfx *_g = (Gfx *)(pkt);                                                    \
    _g->w0 = _SHIFTL(0xF5, 24, 8) | _SHIFTL(fmt, 21, 3) |                      \
             _SHIFTL(siz, 19, 2) | _SHIFTL(line, 9, 9) | _SHIFTL(tmem, 0, 9);  \
    _g->w1 = _SHIFTL(tile, 24, 3) | _SHIFTL(pal, 20, 4) |                      \
             _SHIFTL(cmt, 18, 2) | _SHIFTL(mt, 14, 4) | _SHIFTL(st, 10, 4) |   \
             _SHIFTL(cms, 8, 2)  | _SHIFTL(ms, 4, 4)  | _SHIFTL(ss, 0, 4);     \
}

/* Does a set of locals initialised to 0 and threaded through the macro leave
 * the initialisations behind as dead code, the way the ROM's $s4-$s7 are? */
void probe(Gfx **glistp, u8 fmt, s32 line, s32 sel)
{
    Gfx *dl = *glistp;
    s32 masks = 0, maskt = 0, shifts = 0, shiftt = 0;
    s32 cms = 2, cmt = 2;

    if (sel == 0) {
        SETTILE(dl++, fmt, 0, line, 0, 0, 0, cmt, maskt, shiftt, cms, masks, shifts);
    } else if (sel == 1) {
        SETTILE(dl++, fmt, 1, line, 0, 0, 0, cmt, maskt, shiftt, cms, masks, shifts);
    } else {
        SETTILE(dl++, fmt, 2, line, 0, 7, 0, cmt, maskt, shiftt, cms, masks, shifts);
    }
    *glistp = dl;
}
