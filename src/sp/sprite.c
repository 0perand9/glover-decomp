/* sp/sprite.c -- the N64 SDK's display-list sprite library, vram
 * 0x801CC0D0-0x801CE2E4.
 *
 * The object names itself: spDraw hands the pair ("EX", "sprite.c") and a
 * line number to the assert handler at __assert, which is the IRIX assert()
 * macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. Every
 * object in this part of .text carries the same "EX\0\0<file>.c\0" pair at the
 * head of its rodata run, which is how these library objects can be told apart
 * at all -- the $Revision rcsid stamps stop at ROM 0xCF40 and there are no SN
 * object-record seams anywhere in this 96 KB of text.
 *
 * The line number in the one surviving assert is 0x2CB = 715, from the
 * `addiu $a2, $zero, 0x2CB` at 0x801CE1C4, so the file was at least that long;
 * this object holds only its last eight functions.
 *
 * WHERE THE NAMES COME FROM. A linked ROM carries no symbol table, so every
 * identifier below is a claim. The claims are the sprite library's published
 * interface, cross-checked against decompals/ultralib, which is a matching
 * decompilation of this same library at SDK 2.0I-2.0L. Each one is then
 * confirmed against what this ROM's code actually does -- see the note above
 * each function. Nothing is named by size or by position alone.
 *
 * GLOVER'S SDK IS OLDER THAN THE REFERENCE, and this file dates it. By 2.0I
 * the sprite library is seven functions in sprite.c -- spSetZ, spMove,
 * spScissor, drawbitmap, spInit, spDraw, spFinish -- with spSetAttribute
 * living in its own one-function file, setattribute.c. Here spSetAttribute is
 * still the first function of sprite.c, ahead of spSetZ and inside the same
 * object: there is no alignment pad between it and spSetZ, and the only pad
 * in the neighbourhood is the single word at 0x801CC0CC that ends the
 * preceding object. So the eighth function is not a helper this version has
 * and the reference lacks; it is one function's worth of a split that had not
 * happened yet. The rest of that split HAD: spColor (0x801CC010),
 * spClearAttribute (0x801CC030) and spScale (0x801CC050) are already three
 * separate one-function objects immediately below this one, each padded out
 * to its own 16-byte boundary, exactly as color.c, clearattribute.c and
 * spscale.c are in 2.0I.
 *
 * Glover linked an assert-ENABLED build, so spDraw's assert is really there
 * where the reference decompiled a build with it compiled out.
 *
 * STILL SPELLED AS RAW COMMAND WORDS. Every display-list command below is the
 * literal pair of words read off the ROM, annotated with the command byte it
 * carries, rather than the g* macro call the original must have used. The
 * macros leave no trace in a linked ROM -- only the words they produced -- so
 * recovering the spelling means reconstructing gbi.h first. See PR/gbi.h.
 */
#include <PR/gbi.h>
#include <PR/sp.h>
#include <assert.h>

/* File-scope state. All six are static in the original: nothing outside this
 * object's text touches any of them, which is how the object's boundaries
 * were closed in the first place -- the four scissor bounds are referenced
 * from 38 sites between 0x801CC0F4 and 0x801CE038 and nowhere else, and the
 * two caches from 12 sites between 0x801CC2B8 and 0x801CE2A4 and nowhere
 * else. They are declared extern here only because their storage still lives
 * in the raw .data and .bss segments; carving those is a separate job.
 *
 * Both the .bss order (xmax, ymax, xmin, ymin) and the .data order
 * (prev_bmbuf then sp_attr) are the declaration order the reference uses,
 * which is independent corroboration of the names.
 *
 * prev_bmbuf caches the last bitmap loaded into TMEM so that a repeat can
 * skip the load; spDraw clears it on entry. sp_attr caches the attribute
 * word the emitted RDP state currently reflects, so that spDraw only emits
 * the state that actually changed and spFinish knows what to put back. */
extern s32 scissor_xmax;    /* 0x802AD620 */
extern s32 scissor_ymax;    /* 0x802AD624 */
extern s32 scissor_xmin;    /* 0x802AD628 */
extern s32 scissor_ymin;    /* 0x802AD62C */
extern void *prev_bmbuf;    /* 0x801F46E0 */
extern u16 sp_attr;         /* 0x801F46E4 */

/* Append one command and step the packet pointer -- the shape every gbi macro
 * expands to. A stand-in for the macros themselves; see the file header. */
#define SPCMD(pkt, hi, lo)         \
{                                  \
    Gfx *_g = (Gfx *)(pkt);        \
    _g->w0 = (u32)(hi);            \
    _g->w1 = (u32)(lo);            \
}

/* spSetAttribute / spSetZ / spMove are the accessors the library exports for
 * the three Sprite fields a caller changes most often. spSetAttribute is
 * named from the far end rather than from its body: spScale at 0x801CC050,
 * whose documented job is to set SP_SCALE when either scale differs from 1.0
 * and clear it when neither does, calls func_801CC030 with 0x10 on the
 * "both are 1.0" arm and this function with 0x10 on the other. func_801CC030
 * is `attr &= ~x` and this is `attr |= x`, so the pair is
 * spClearAttribute/spSetAttribute and this is the setter. */
void spSetAttribute(Sprite *sp, s32 attr) {
    sp->attr |= attr;
}

void spSetZ(Sprite *sp, s32 z) {
    sp->zdepth = z;
}

void spMove(Sprite *sp, s32 x, s32 y) {
    sp->x = x;
    sp->y = y;
}

/* The clipping window drawbitmap rejects and clamps against. The argument
 * order is fixed by the ROM and matches the published one: the first argument
 * lands in the same word drawbitmap uses as the low x bound and spInit resets
 * to 0, the second in the one used as the high x bound and reset to 320. */
void spScissor(s32 xmin, s32 xmax, s32 ymin, s32 ymax) {
    scissor_xmin = xmin;
    scissor_ymin = ymin;
    scissor_xmax = xmax;
    scissor_ymax = ymax;
}

/* Renders one Bitmap of a sprite into the caller's display list: rejects it
 * against the scissor window, clamps it to the window while compensating the
 * texture coordinates, loads the texel data into TMEM unless prev_bmbuf says
 * it is already there, and emits the texture rectangle.
 *
 * static in the original -- spDraw is its only caller anywhere in the ROM,
 * and it is the one function here with no sp* name, i.e. not part of the
 * published interface. Still assembly; the eleven arguments are confirmed
 * from both ends, the first four in $a0-$a3 and the rest at 0x88..0xA0($sp)
 * off a 0x78 frame, which is exactly what spDraw stores at its 0x10..0x28.
 *
 * Two things about it are now settled rather than guessed, and both are in
 * notes/nearmiss/drawbitmap_NOTES.md. The sixteen bytes at the bottom of its
 * frame are ONE bit-field struct, not four scalars -- the layout there
 * reproduces 0x801CD21C-0x801CD2B0 instruction for instruction, including the
 * sb for the 8-bit command field and the single read-modify-write that gcc
 * merges two adjacent field writes into. And the four callee-saved registers
 * $s4-$s7, each written once with zero and never read anywhere in the 1194
 * instructions, are NOT plain s32 locals threaded through the tile macro:
 * that spelling was compiled and gcc deletes all four. */
#pragma GLOBAL_ASM("asm/nonmatchings/sp/sprite/drawbitmap.s")

/* Opens a sprite sequence in the caller's display list: resets the clipping
 * window to the whole screen and the cached attribute state, then appends the
 * eleven RDP setup commands every sprite in the sequence relies on -- pipe
 * sync, one-cycle mode, the identity texture scale with tile 0 enabled, and
 * eight further render-state words ending in the sprite render mode.
 *
 * Named from the reset: 320x240 is the full screen, and no other function in
 * this object writes the scissor bounds except spScissor, which takes them
 * from its caller. Its own caller in the game, func_80145680.c's text
 * renderer, calls it once ahead of a run of spDraw calls and spFinish once
 * after, which is the documented spInit/spDraw/spFinish sequence. */
void spInit(Gfx **glistp) {
    Gfx *dl = *glistp;

    scissor_xmax = 320;
    scissor_ymax = 240;
    sp_attr = 0;
    scissor_xmin = 0;
    scissor_ymin = 0;

    SPCMD(dl++, 0xE7000000, 0x00000000);  /* pipe sync                      */
    SPCMD(dl++, 0xBA001402, 0x00000000);  /* cycle type = 1 cycle           */
    SPCMD(dl++, 0xBB000001, 0x80008000);  /* texture on, scale 1.0, tile 0  */
    SPCMD(dl++, 0xB9000002, 0x00000000);  /* alpha compare off              */
    SPCMD(dl++, 0xBA001301, 0x00000000);  /* texture persp off              */
    SPCMD(dl++, 0xBA000C02, 0x00002000);  /* texture filter                 */
    SPCMD(dl++, 0xBA000903, 0x00000C00);  /* texture convert                */
    SPCMD(dl++, 0xBA001102, 0x00000000);  /* texture detail                 */
    SPCMD(dl++, 0xBA001001, 0x00000000);  /* texture LOD off                */
    SPCMD(dl++, 0xBA000E02, 0x00000000);  /* texture LUT off                */
    SPCMD(dl++, 0xB900031D, 0x0F0A7008);  /* render mode                    */

    *glistp = dl;
}

/* Builds the sprite's own sub-display-list and returns where it begins, for
 * the caller to branch to. That hand-off is visible at the call site: the
 * text renderer in func_80145680.c does the equivalent of
 * `gSPDisplayList(gfx++, spDraw(sp))`, storing the returned pointer straight
 * into the second word of a branch command. It is also the function that
 * names the file, and the only one here that asserts -- the bound it checks
 * is Sprite.ndisplist against the command count it has emitted.
 *
 * Still assembly. 654/813 LCS-aligned at the correct length, and the whole
 * remaining gap is register allocation -- every one of the 159 differing
 * words differs only in which register it names. The ROM has one more value
 * live across the tile loop than any candidate so far, kept in memory at
 * 0x3C($sp) for its whole range and read once, for the assert; that extra
 * value is what reverses the Sprite pointer against `lry` in $s0/$s1 and
 * `ty` against the bm+8 induction variable in $s4/$s5. Four things are ruled
 * out by measurement, including the compiler: see the spDraw entry in
 * notes/nearmiss/README.md, and notes/nearmiss/spDraw_652of813.c. */
#pragma GLOBAL_ASM("asm/nonmatchings/sp/sprite/spDraw.s")

/* Closes a sprite sequence: restores the identity texture scale, puts back
 * whichever of the two render-state words the sequence changed -- sp_attr
 * still holds the last sprite's attributes, so SP_TRANSPARENT means the
 * render mode needs restoring and SP_CUTOUT means the alpha compare does --
 * and ends the sub-list. */
void spFinish(Gfx **glistp) {
    Gfx *dl = *glistp;

    SPCMD(dl++, 0xBB000000, 0x80008000);  /* texture off                    */
    SPCMD(dl++, 0xFCFFFFFF, 0xFFFE793C);  /* combine mode = shade           */
    if (sp_attr & SP_TRANSPARENT) {
        SPCMD(dl++, 0xB900031D, 0x0F0A4000);  /* render mode back to opaque */
    }
    if (sp_attr & SP_CUTOUT) {
        SPCMD(dl++, 0xB9000002, 0x00000000);  /* alpha compare back off     */
    }
    SPCMD(dl++, 0xB8000000, 0x00000000);  /* end display list               */

    *glistp = dl;
}
