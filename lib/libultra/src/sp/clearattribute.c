/* sp/clearattribute.c -- spClearAttribute, vram 0x801CC030-0x801CC044. One
 * leaf function, five instructions, which is the whole object.
 *
 * It loads the halfword at +0x14 of the Sprite, ands it with the complement
 * of its second argument ("nor $a1, $zero, $a1") and stores it back: the
 * clearing half of the attribute pair, whose setting half is spSetAttribute
 * at 0x801CC0D0. spScale names the two between them -- it calls this one with
 * SP_SCALE when both scale factors are 1.0 and the setter otherwise.
 *
 * THE FILE NAME is the reference decompilations' and not the ROM's: this
 * object emits no rodata, so nothing in the image spells it. The reference
 * keeps spClearAttribute alone in sp/clearattribute.c, and the ROM agrees
 * that it is alone -- see the boundaries.
 *
 * The ROM does disagree with the reference about its PARTNER: there
 * spSetAttribute has a one-function file of its own, sp/setattribute.c, and
 * here it is the first function of sp/sprite.c, with no pad between it and
 * spSetZ. That is this ROM's grouping and it is left as it is; see the header
 * of lib/libultra/src/sp/sprite.c. About this object the two agree entirely.
 *
 * What the ROM decides about the spelling: nothing beyond the reference's one
 * statement. The complement is taken of the full-width argument before the
 * and, and the store is a halfword, so `attr` the member is 16 bits wide and
 * `attr` the argument is a word.
 *
 * Boundaries, both pad-proved: the 8-byte pad at 0x801CC028 below, which ends
 * sp/color.c, and the 12-byte pad at 0x801CC044 above, which ends at spScale.
 *
 * No .rodata, .data or .bss.
 */
#include <PR/sp.h>

void spClearAttribute(Sprite *sp, s32 attr) {
    sp->attr &= ~attr;
}
