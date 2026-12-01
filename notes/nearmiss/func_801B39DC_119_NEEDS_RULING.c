/*
 * func_801B39DC -- 119/119 with try_match, NOT committed: it needs a change to
 * include/functions.h, which this branch may not edit.
 *
 * BLOCKER: the prototype.  include/functions.h:39 declares
 *     void func_801B39DC(s8 arg0, s8 arg1, f32 arg2);
 * The callee never sign-extends either index (`sll $a0,$a0,2` straight into the
 * D_8029F440 index at 0x801B3A08, the same for $a1 at 0x801B3A10).  gcc 2.7
 * re-extends a char parameter at every widening use (no SUBREG_PROMOTED_VAR_P
 * yet), so with s8 parameters cc1 emits sll 24 / sra 22 for both and the
 * function comes out 111 words, 0/119 in place.  The definition is (s32, s32, f32).
 * The callers agree: func_801AEE04 passes `lw D_8029F588` in $a1 with no
 * extension (0x801AF6F4).
 *
 * WHAT THE HEADER CHANGE COSTS, measured: func_801B3BB8 (matched) does sign-
 * extend its first argument at the call (sll/sra 24 of $s1 at 0x801B3C68;
 * build/src/code_801AE510.c.o +0x5758).  Today that comes from the s8
 * prototype.  With the prototype at (s32, s32, f32) the call
 *     func_801B39DC(arg0, old, 0);
 * drops to 44/60, and
 *     func_801B39DC(D_8029F487, old, 0);
 * -- passing the mode just stored, read back from the s8 global -- is 60/60.
 * That spelling is also what func_801AEE04 does at both of its calls (it passes
 * `lb D_8029F487` / `lb -0x13D($a3)` as the first argument).
 * code_8011C7F0.c's call func_801B39DC(6, 0, 1.0f) is constants and unaffected.
 *
 * So the full change is: functions.h:39 -> (s32 arg0, s32 arg1, f32 arg2);
 * func_801B3BB8's call -> func_801B39DC(D_8029F487, old, 0); this function as
 * below; and the TU's private Grid gains `u16 *unk20` at 0x20 (Grid is private
 * to src/code_801AE510.c, so that part needs no ruling).
 *
 * Spelling notes:
 *  - the arg2 tests nest: the ROM's 0.99 test branches straight to the blend
 *    loop and the 2.0 test guards only the copy loop, copy loop first in the
 *    text.  `if (>= 0.99) copy; else if (<= 2.0) blend;` is 106/119.
 *  - the blended colour is assigned back into `c0` before the store: the ROM
 *    keeps the result in the register that held the first pixel ($a2), which a
 *    fresh temporary does not give (106/119 -> 119/119).
 *  - 0.99 is a double literal (c.le.d against cvt.d.s of arg2); 2.0f and 1.0f
 *    are floats.  The g1 read really is unk20[j - 1], not a row/column index.
 */

typedef struct Grid {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ u8 *cells;
    /* 0x20 */ u16 *unk20;
} Grid;

void func_801B39DC(s32 arg0, s32 arg1, f32 arg2) {
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        if (arg2 >= 0.99) {
            if (arg2 <= 2.0f) {
                for (j = 1; j < 16; j++) {
                    D_8029F440[arg0]->unk20[j * 16 + i] = D_8029F440[arg0]->unk20[i];
                }
            }
        } else {
            for (j = 1; j < 16; j++) {
                u16 c0 = D_8029F440[arg0]->unk20[i];
                u16 c1 = D_8029F440[arg1]->unk20[j - 1];
                f32 r = (c0 >> 11) * arg2 + (c1 >> 11) * (1.0f - arg2);
                f32 g = ((c0 & 0x7C0) >> 6) * arg2 + ((c1 & 0x7C0) >> 6) * (1.0f - arg2);
                f32 b = ((c0 & 0x3E) >> 1) * arg2 + ((c1 & 0x3E) >> 1) * (1.0f - arg2);

                c0 = (((s32)r << 11) + ((s32)g << 6) + ((s32)b << 1)) | 1;
                D_8029F440[arg0]->unk20[j * 16 + i] = c0;
            }
        }
    }
}
