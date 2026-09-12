#include "common.h"

/* sprite.c -- the display-list sprite library, vram 0x801CC0D0-0x801CE2E4.
 *
 * The object names itself: func_801CD578 hands the pair ("EX", "sprite.c")
 * and a line number to the assert handler at func_801CA030, which is the
 * IRIX assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. Every
 * object in this part of .text carries the same "EX\0\0<file>.c\0" pair at the
 * head of its rodata run, which is how these library objects can be told apart
 * at all -- the $Revision rcsid stamps stop at ROM 0xCF40 and there are no SN
 * object-record seams anywhere in this 96 KB of text.
 *
 * The line number in the one surviving assert is 0x2CB = 715, so the file was
 * at least that long; this object holds only its last eight functions.
 */

/* One display-list command. The library only ever writes whole commands as a
 * pair of words, which is what the gbi packing macros expand to. */
typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* The sprite record. Layout recovered from this file plus code_8014A5C0.c,
 * which embeds one at ObjB+0x28 and so pins the total size at 0x44:
 * func_8014A5C0 writes +0x04/+0x06 from the source image's width and height
 * and +0x30/+0x31 from its format and size fields.
 *
 * +0x2A is the cap the assert in func_801CD578 tests: that function counts the
 * commands it has emitted, ((dl - first) >> 3), and asserts the count is below
 * it before storing the advanced pointer back into +0x3C. */
typedef struct Sprite {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 width;
    /* 0x06 */ s16 height;
    /* 0x08 */ f32 scalex;
    /* 0x0C */ f32 scaley;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u16 attr;
    /* 0x16 */ s16 zdepth;
    /* 0x18 */ u8  red;
    /* 0x19 */ u8  green;
    /* 0x1A */ u8  blue;
    /* 0x1B */ u8  alpha;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ void **bitmap;
    /* 0x24 */ u8  pad24[4];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 dlSize;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8  fmt;
    /* 0x31 */ u8  siz;
    /* 0x32 */ u8  pad32[2];
    /* 0x34 */ void *rects;
    /* 0x38 */ void *unk38;
    /* 0x3C */ Gfx *dl;
    /* 0x40 */ s16 unk40;
    /* 0x42 */ s16 unk42;
} Sprite; /* 0x44 */

/* Clipping window, reset to the full screen by func_801CD3C0 and overridden by
 * func_801CC0F4. Four separate scalars, not one object: every reference in the
 * file is an independent lui/%lo pair, never a common base register. */
extern s32 D_802AD620; /* right   */
extern s32 D_802AD624; /* bottom  */
extern s32 D_802AD628; /* left    */
extern s32 D_802AD62C; /* top     */

/* File-scope state. The two low bits of D_801F46E4 record which render-mode
 * words the sprite path left changed, so func_801CE22C knows which ones to put
 * back; func_801CD3C0 clears it. D_801F46E0 is written by func_801CC118 and
 * cleared by func_801CD578, and read back by func_801CC118. */
extern Gfx *D_801F46E0;
extern u16  D_801F46E4;

/* Append one command and step the packet pointer, the shape the gbi macros
 * expand to. */
#define SPCMD(pkt, hi, lo)         \
{                                  \
    Gfx *_g = (Gfx *)(pkt);        \
    _g->w0 = (u32)(hi);            \
    _g->w1 = (u32)(lo);            \
}

void func_801CC0D0(Sprite *sp, u16 attr) {
    sp->attr |= attr;
}

void func_801CC0E0(Sprite *sp, s16 z) {
    sp->zdepth = z;
}

void func_801CC0E8(Sprite *sp, s16 x, s16 y) {
    sp->x = x;
    sp->y = y;
}

void func_801CC0F4(s32 left, s32 right, s32 top, s32 bottom) {
    D_802AD628 = left;
    D_802AD62C = top;
    D_802AD620 = right;
    D_802AD624 = bottom;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libsprite/sprite/func_801CC118.s")

/* Opens a sprite sequence in the caller's display list: resets the clipping
 * window to the whole screen and the saved-render-mode flags, then appends the
 * eleven RDP setup commands every sprite in the sequence relies on -- pipe
 * sync, one-cycle mode, the identity texture scale with tile 0 enabled, and
 * eight further render-state words ending in the sprite render mode. */
void func_801CD3C0(Gfx **glistp) {
    Gfx *dl = *glistp;

    D_802AD620 = 320;
    D_802AD624 = 240;
    D_801F46E4 = 0;
    D_802AD628 = 0;
    D_802AD62C = 0;

    SPCMD(dl++, 0xE7000000, 0x00000000);
    SPCMD(dl++, 0xBA001402, 0x00000000);
    SPCMD(dl++, 0xBB000001, 0x80008000);
    SPCMD(dl++, 0xB9000002, 0x00000000);
    SPCMD(dl++, 0xBA001301, 0x00000000);
    SPCMD(dl++, 0xBA000C02, 0x00002000);
    SPCMD(dl++, 0xBA000903, 0x00000C00);
    SPCMD(dl++, 0xBA001102, 0x00000000);
    SPCMD(dl++, 0xBA001001, 0x00000000);
    SPCMD(dl++, 0xBA000E02, 0x00000000);
    SPCMD(dl++, 0xB900031D, 0x0F0A7008);

    *glistp = dl;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libsprite/sprite/func_801CD578.s")

void func_801CE22C(Gfx **glistp) {
    Gfx *dl = *glistp;

    SPCMD(dl++, 0xBB000000, 0x80008000);
    SPCMD(dl++, 0xFCFFFFFF, 0xFFFE793C);
    if (D_801F46E4 & 1) {
        SPCMD(dl++, 0xB900031D, 0x0F0A4000);
    }
    if (D_801F46E4 & 2) {
        SPCMD(dl++, 0xB9000002, 0x00000000);
    }
    SPCMD(dl++, 0xB8000000, 0x00000000);
    *glistp = dl;
}
