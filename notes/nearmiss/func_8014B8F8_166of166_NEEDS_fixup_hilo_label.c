/* func_8014B8F8 (src/code_8014A5C0.c, 0x8014B8F8, 166 instructions): the
 * sprite's per-frame animation step.
 *
 * STATE: 166/166 standalone, and BYTE-EXACT IN THE LINKED ROM with one
 * assembler-layer rule that is not in the tree
 * (notes/fixup_asm-hilo-label.patch, measured there). Without the rule the
 * linked ROM is 2 bytes off: the two `j` into the shared divide land on the
 * hazard nop in the ROM (0x8014B998, 0x8014BA28) and on the `div` behind it
 * in ours. The pragma stays until the rule is ruled on.
 *
 * WHICH PREMISE OF THE OLD VERDICT WAS TESTED.  HANDOFF.md closed this as a
 * cc1 jump-optimiser decision ("does the merge label sit before or after the
 * scheduling nop"). cc1's own output for this body was read: there is no nop
 * in it. cc1 writes `mflo $2 / #nop / addu $4,$4,-1 / $L36: / div $2,$2,$4`
 * -- the `#nop` is a comment, the label is on the div, and that is where the
 * source puts it. The nop is the assembler's HI/LO padding, and the ROM's
 * assembler left the label in front of it where GNU as moves the label
 * behind it (mips_move_text_labels). So no source shape can change it; the
 * patch file has the mechanism and the ROM-wide count (14 padded writers in
 * the game's .text, 2 reached by a branch, both here, both landing on the
 * nop, no counter-example).
 *
 * WHAT THE BODY NEEDED, each measured on the way (the earlier candidate was
 * never saved, so this was rebuilt from the ROM):
 *
 * - The two interpolations are an inline helper each, with the STORE inside
 *   and written in BOTH arms. The ROM skips the store when from == to, so
 *   the helper cannot return the value; and the divide, the add and the store
 *   are one shared tail that the if-arm jumps into, which is jump2
 *   cross-jumping two identical tails. Written with `num`/`den` locals and
 *   one divide after the if/else the multiply is cross-jumped too (164
 *   instructions), or `den` becomes a pseudo of its own (170).
 * - `from` is a u8 (u16) PARAMETER and `to` is an int. The ROM masks `from`
 *   once (`andi $a2,$t1,0xFF`) for the compare and the subtraction and adds
 *   the raw load at the end; `to` is used straight off its `lbu`. That is a
 *   promoted-subreg parameter (MATCHING_GUIDE), on one of the two only.
 * - The helpers take `self` and the anim pointer; with the value returned
 *   and stored by the caller `self` comes out in $a3 instead of $t0.
 * - The 8-byte frame with nothing in it is the inliner's (it falls out of
 *   the two inlined calls; nothing in the source asks for it).
 *
 * TWO DECLARATIONS IT NEEDS IN include/structs.h, both the ROM's and both
 * measured objcheck-neutral (170 objects, the same 12 differ before and
 * after, all of them this session's own):
 *     WidgetDesc.unk0E  s16 -> u16   `lhu` at 0x8014B8FC and 0x8014B954; it
 *                                    is tested and divided by
 *     Spr.unk34         s16 -> u16   `andi 0xFFFF` at 0x8014B918 after the
 *                                    count-down, `lhu` multiplier at 0x8014B960
 * With s16 the function is 164/166 (`lh`, and `sll 16` for the test).
 *
 * ONE THING THAT IS NOT RIGHT YET AND IS FLAGGED, NOT HIDDEN.  The ROM
 * addresses +0x34, +0x36 and +0x37 of the sprite off the SAME base register
 * as the WidgetDesc copy at +0x24 (`lhu $v1,0x10($a1)`, `lbu 0x12($a1)`,
 * `lb 0x13($a1)`), so the object at +0x24 is 0x14 bytes: the 0x10-byte
 * WidgetDesc func_8014B7F0 copies in, then a u16 count, the u8 frame index
 * and an s8 timer. include/structs.h has those three as Spr's own members
 * (unk34, unk36, unk37), used under those names by six files. Here the
 * layout is a local view reached through a cast,
 * `(WidgetAnim *)&self->unk24`. The right fix is the member in Spr itself
 * (Spr.unk24 a WidgetAnim whose first member is the WidgetDesc) with every
 * user respelled, byte-neutral by objcheck -- a shared-header change across
 * other agents' files, so it was not made from this scope.
 *
 * To reproduce: apply notes/fixup_asm-hilo-label.patch, make the two
 * structs.h edits, replace the pragma in src/code_8014A5C0.c with everything
 * below the #includes, `make verify`.
 * Standalone: bash tools/try_match.sh <this> func_8014B8F8 '-O2 -G0'
 * (with the two structs.h edits; 164/166 without them).
 */
#include "common.h"
#include "structs.h"

/* The 0x14 bytes at Spr+0x24, as this function addresses them. */
typedef struct WidgetAnim {
    /* 0x00 */ WidgetSub *unk00;
    /* 0x04 */ u8  unk04;
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  unk06;
    /* 0x07 */ u8  unk07;
    /* 0x08 */ u16 unk08;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
    /* 0x10 */ u16 unk10;
    /* 0x12 */ u8  unk12;
    /* 0x13 */ s8  unk13;
} WidgetAnim;

static __inline void step8(Spr *self, WidgetAnim *a, u8 from, s32 to) {
    if (from != to) {
        if (a->unk0E != 0) {
            self->unk20 = from + (to - from) * a->unk10 / a->unk0E;
        } else {
            self->unk20 = from + (to - from) * (a->unk00->unk04 - a->unk12 - 1) / (a->unk00->unk04 - 1);
        }
    }
}

static __inline void step16(Spr *self, WidgetAnim *a, u16 from, s32 to) {
    if (from != to) {
        if (a->unk0E != 0) {
            self->unk18 = self->unk1A = from + (to - from) * a->unk10 / a->unk0E;
        } else {
            self->unk18 = self->unk1A = from + (to - from) * (a->unk00->unk04 - a->unk12 - 1) / (a->unk00->unk04 - 1);
        }
    }
}

void func_8014B8F8(Spr *self) {
    WidgetAnim *a = (WidgetAnim *)&self->unk24;

    if (self->unk24.unk0E != 0) {
        self->unk34--;
        if (self->unk34 == 0) {
            self->unk08 = 0;
            self->unk24.unk05 = 0;
            return;
        }
    }
    if (a->unk05 == 7) {
        return;
    }
    step8(self, a, a->unk07, a->unk06);
    step16(self, a, a->unk0A, a->unk08);
    if (a->unk05 == 5) {
        return;
    }
    if (a->unk12 >= a->unk00->unk04) {
        if (a->unk05 == 1) {
            a->unk12 = 0;
        } else if (a->unk05 == 2) {
            self->unk08 = 0;
            return;
        }
    } else if (a->unk05 == 6) {
        if (a->unk12 == 0) {
            self->unk08 = 0;
            return;
        }
    }
    self->unk08 = a->unk00->unk00[a->unk12];
    if (a->unk13 > 0) {
        a->unk13 -= 0x20;
        return;
    }
    if (self->unk21 & 0x10) {
        a->unk12--;
    } else {
        a->unk12++;
    }
    a->unk13 += a->unk04;
    if (a->unk05 == 3) {
        if (a->unk12 >= a->unk00->unk04) {
            self->unk21 |= 0x10;
            a->unk12--;
        } else if (a->unk12 == 0) {
            self->unk21 &= 0xEF;
        }
    }
}
