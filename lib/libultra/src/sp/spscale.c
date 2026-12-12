/* sp/spscale.c -- spScale, vram 0x801CC050-0x801CC0CC. One function, 31
 * instructions, which is the whole object.
 *
 * It stores its two float arguments at +0x08 and +0x0C of the Sprite (scalex
 * and scaley, the pair spDraw honours only under SP_SCALE), then keeps that
 * attribute bit in step with them: spClearAttribute(sp, 0x10) when both are
 * exactly 1.0, spSetAttribute(sp, 0x10) otherwise. The two calls are what
 * name its neighbours, and 0x10 is SP_SCALE.
 *
 * THE FILE NAME is the reference decompilations' and not the ROM's: this
 * object emits no rodata, so nothing in the image spells it. The reference
 * keeps spScale alone in sp/spscale.c, and the ROM agrees that it is alone.
 *
 * What the ROM decides about the spelling:
 *
 *  * The test is the conjunction of two equalities with the CLEAR on the true
 *    arm, as the reference has it. cc1 evaluates both comparisons without a
 *    short circuit -- two "c.eq.s"/"bc1t" pairs each producing a 0/1, then
 *    "and" -- and branches once on the result. The De Morgan twin, `if (sx !=
 *    1.0F || sy != 1.0F) set; else clear;`, is the same function to a reader
 *    and 28/31 to the ROM: both branches flip to "bc1f" and the "and" becomes
 *    an "or".
 *  * The two stores come before the test, in the order scalex, scaley. The
 *    second one sits in the first bc1t's delay slot.
 *
 * The ROM disagrees with the reference nowhere in this object. Where the two
 * differ is next door: the spSetAttribute this calls is the first function of
 * this ROM's sp/sprite.c, and has a file of its own in the reference.
 *
 * THIS OBJECT IS WHY THE GROUP NEEDS THE SDK ASSEMBLER REGIME. The 1.0f is
 * the inline "lui $at, 0x3F80" / "mtc1 $at, $f4" at the top, not a pooled
 * literal, and the two compare/branch sites carry that assembler's hazard
 * nops: one at 0x801CC074 after the first compare, where cc1 had already
 * scheduled a store into the gap, and two at 0x801CC088/8C after the second.
 * Both branches have compiler-filled delay slots, which is the case where the
 * distance is two instructions (notes/history/IO_REST_NOTES.md, rule 2). Without
 * fixup_asm --sdk and -march=mips2 the same C is 29 instructions and 8/31.
 *
 * Boundaries, both pad-proved: the 12-byte pad at 0x801CC044 below, which
 * ends sp/clearattribute.c, and the single nop at 0x801CC0CC above, which
 * ends at sp/sprite.c. That last one is a real pad and not a delay slot: the
 * "jr $ra" is at 0x801CC0C4 and its slot, "addiu $sp, $sp, 0x18", is at
 * 0x801CC0C8.
 *
 * No .rodata, .data or .bss.
 */
#include <PR/sp.h>

void spScale(Sprite *sp, f32 sx, f32 sy) {
    sp->scalex = sx;
    sp->scaley = sy;

    if ((sx == 1.0F) && (sy == 1.0F)) {
        spClearAttribute(sp, SP_SCALE);
    } else {
        spSetAttribute(sp, SP_SCALE);
    }
}
