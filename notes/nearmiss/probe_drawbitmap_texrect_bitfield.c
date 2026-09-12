/* PROBE, not a candidate. Establishes drawbitmap's 16-byte scratch local.
 *
 *   cpp -nostdinc -Iinclude -I. <this> -o /tmp/p.i
 *   tools/sn272/cc1-sn0001 /tmp/p.i -o /tmp/p.s -O2 -G0 -quiet
 *
 * RESULT: POSITIVE. `probe` reproduces the ROM's 0x801CD21C-0x801CD2B0
 * instruction for instruction and `emit` reproduces 0x801CD2F0-0x801CD318,
 * which is what proves the sixteen bytes at the bottom of drawbitmap's frame
 * are one bit-field struct and not four scalars. In particular it reproduces
 *   - `sb 0xE4` for the 8-bit command field on a byte boundary;
 *   - ONE read-modify-write with TWO ands (0xF8FFFFFF then 0xFF000FFF) for the
 *     adjacent `tile = 0` and `xl = ...` writes -- gcc merges them;
 *   - the 1,0,1,0 interleaving of the four coordinate writes between the two
 *     words, which follows from the field order tile, xl, xh, yl, yh;
 *   - `and $2, 0x00FFF000` for reading `xh` back and shifting it left 12.
 *
 * `sink` is deliberately undeclared: the probe only has to force the struct
 * into memory, and it is never linked.
 */
typedef unsigned int u32;
typedef unsigned short u16;

/* Candidate layout for drawbitmap's 16-byte scratch, read off the masks the
 * ROM applies to it at 0x801CD21C-0x801CD2B0. */
typedef struct {
    u32 cmd:8;
    u32 xh:12;
    u32 yh:12;
    u32 pad:5;
    u32 tile:3;
    u32 xl:12;
    u32 yl:12;
    u16 s, t;
    u16 dsdx, dtdy;
} Rect;

void probe(int ulx, int uly, int lrx, int lry, int s, int t)
{
    Rect r;

    r.cmd = 0xE4;
    r.s = s;
    r.t = t;
    r.tile = 0;
    r.xl = ulx;
    r.xh = lrx;
    r.yl = uly;
    r.yh = lry;
    sink(&r);
}

void emit(Rect *r, u32 *dl)
{
    dl[0] = (0xE4 << 24) | (r->xh << 12) | r->yh;
    dl[1] = (r->tile << 24) | (r->xl << 12) | r->yl;
}
