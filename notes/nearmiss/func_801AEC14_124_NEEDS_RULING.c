/*
 * func_801AEC14 -- 124/124 with try_match, NOT committed: it reads a member
 * that include/structs.h declares as padding.
 *
 * BLOCKER: Unk164 (D_8029F468) +0x163 is `u8 pad163` in include/structs.h.
 * The ROM reads it with `lbu %lo(D_8029F5CB)` at 0x801AECF8 and compares it
 * with unk161 (`beq $v1,$v0` at 0x801AECFC).  The header needs
 *     /* 0x163 * / u8 unk163;     (lbu at 0x801AECF8, func_801AEC14)
 * in place of pad163.  Measured with exactly that one-line change to a scratch
 * copy of include/: 124/124.  (Note structs.h:1223 already has an s8 unk163
 * at the same offset of a different record; the u8 here is the lbu.)
 *
 * RODATA, needed when this is committed (same plumbing as func_801B0DDC's in
 * this branch): the 0.7 double is pooled at 0x8010B664, 4 mod 8, and spimdisasm
 * has typed func_801AE510's f32 at 0x8010B660 as an f64 that swallows the
 * double's high word.  symbol_addrs.txt needs
 *     D_8010B660 = 0x8010B660; // type:f32 size:0x4
 *     D_8010B664 = 0x8010B664; // type:f32 size:0x4
 * so func_801AE510.s keeps only its own word; then the literals below pool as
 * 0.7, 1.0f, 3.0f, 1.0f, 3.0f at 0x8010B664..0x8010B67B, which is the ROM.
 *
 * Spelling notes:
 *  - the timer test and the distance test are one `&&`: the ROM's distance
 *    test falls into the mode block when it fails (bc1f to 0x801AECC4), and
 *    the mode block tests the timer again (0x801AED1C), which an if/else on
 *    the timer would make dead and cc1 drops (108/124).
 *  - unk15C is read as a float, so it is D_8029F468.unk15C, not this file's
 *    `Timers` view.
 */

extern Actor D_8029F5D8[];
void func_801B3EF4(f32 arg0, f32 arg1, f32 arg2);

void func_801AEC14(void) {
    if (D_8029F468.unk162 == 0) {
        if (D_8029F468.unk15C != 0.0f
            && D_8029F978.unkD8->unk070 > D_801ED938[D_8029F468.unk1F].unk00 + 0.7) {
            func_801B3EF4(1.0f, 3.0f, 1.5f);
        } else if (D_8029F468.unk1F != 1 && D_8029F468.unk1F != 3) {
            if (D_8029F468.unk161 == D_8029F468.unk163 || D_8029F468.unk1F == 6) {
                func_801B0DDC();
            } else {
                if (D_8029F468.unk15C != 0.0f) {
                    func_801B3EF4(1.0f, 3.0f, 1.5f);
                }
                func_80178134(0x8B, &D_8029F978.unk34, 100, 128);
                func_8015C840(&D_8029F5D8[D_8029F468.unk161++]);
                D_8029F468.unk162 = 60;
                if (func_8015C4C8() != 0) {
                    func_80167604(9);
                }
                func_801785E0(&D_8029F468.unk124[1], 0x5B, 100, &D_8029F978.unk34, 0xA0);
            }
        }
    }
}
