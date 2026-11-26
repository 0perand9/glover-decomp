/* sp/color.c -- spColor, vram 0x801CC010-0x801CC028. One leaf function, six
 * instructions, which is the whole object.
 *
 * It stores its second, third and fourth arguments as bytes at +0x18, +0x19
 * and +0x1A of the Sprite and its fifth, fetched from 0x13($sp) with lbu, at
 * +0x1B. Those four bytes are the red/green/blue/alpha that spDraw (in
 * sp/sprite.c) reads back with four lbu's at 0x801CD7C0-0x801CD7D8 and again
 * at 0x801CE088-0x801CE098, which is what makes this the colour setter and
 * not just a four-byte store.
 *
 * THE FILE NAME is the reference decompilations' and not the ROM's: this
 * object emits no rodata, so nothing in the image spells it. The reference
 * keeps spColor alone in sp/color.c, and the ROM agrees that it is alone --
 * see the boundaries.
 *
 * What the ROM decides about the spelling: only the order of the four stores,
 * which is ascending and is the reference's. The ROM disagrees with the
 * reference nowhere.
 *
 * Boundaries, both pad-proved: the 12-byte pad at 0x801CC004 below, which
 * ends audio/synallocfx.c, and the 8-byte pad at 0x801CC028 above, which ends
 * at spClearAttribute. In this part of .text functions are only 4-aligned, so
 * a run of nops up to a 16-byte boundary is a section start.
 *
 * No .rodata, .data or .bss.
 */
#include <PR/sp.h>

void spColor(Sprite *sp, u8 red, u8 green, u8 blue, u8 alpha) {
    sp->red = red;
    sp->green = green;
    sp->blue = blue;
    sp->alpha = alpha;
}
