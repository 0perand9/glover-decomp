/*
 * vram 0x8012C2B0-0x8012C5E0 (0x330 bytes, 3 functions), -O0. COMPLETE.
 *
 * An LZSS decompressor with a 0x1000-byte sliding window, plus the memset and
 * the output-byte routine it uses. Carved out of the `main` blob (vram
 * 0x8010C920-0x80139D70, 185 KB), which had no translation unit at all before
 * this. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 11: 0x801019A0-0x801019D0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals, which is why
 * no rodata is claimed for it in glover.yaml and why nothing here needed any.
 *
 * LOWER boundary 0x8012C2B0 -- FILL, the 0x03002E74 word described as
 * code_8012ACC0.c's upper seam. Corroborated by optimisation level.
 *
 * UPPER boundary 0x8012C5E0 -- FILL. jr $ra at 0x8012C5D0, delay slot
 * 0x8012C5D4, then two words at 0x8012C5D8 -- 0x00000000 0x00000177. The
 * second is not an instruction. Corroborated by optimisation level.
 *
 * THIS OBJECT IS -O0 and both its neighbours are -O2, which is an independent
 * proof of both its seams: a different optimisation level cannot be the same
 * translation unit. Verified, not inferred: all three functions build a real
 * frame with "addu $fp, $sp, $zero" and two of them spill their incoming
 * arguments to $fp-relative slots. (MATCHING_GUIDE warns that
 * "sra $fp, $v0, 1" is an ordinary callee-saved use and not a frame; the
 * instruction found here is the frame-pointer setup itself.)
 *
 * Function count: the raw split produced 9 symbols for these 3 functions,
 * because -O0 reaches each loop's epilogue with an unconditional `j` and
 * spimdisasm reads that as a function end. The merges are declared in
 * linker_scripts/symbol_addrs.txt.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Run 11, ROM 0x29A0: this object's "$Revision:" pair and nothing else. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S DATA, defined here; nothing else references any of it.
 * .data: vram 0x801E76C0..0x801E76C8, linker debris on both sides
 * ("@@Z?_Clocpt" below, "p@locale" above). .bss: vram 0x801F9690..
 * 0x801FA692, 16-aligned at the bottom behind code_8012ACC0's last word.
 * notes/code_8012C2B0_DATA.md.
 *
 * The output cursor and the running output length -- lzssPutByte advances
 * both. gLzssOut is loaded with lw and stored through with sb, so it is a
 * u8 *; gLzssOutCount increments by 1 per byte written. Both are zero in the
 * ROM; lzssDecode sets them before each use. */
u8 *gLzssOut = 0;
s32 gLzssOutCount = 0;

/* The 0x1000-byte sliding window and its write index, which the ROM masks
 * with 0xFFF. The index is read with lh where it is used as a subscript and
 * with lhu where it is only being incremented, i.e. an s16. */
u8 gLzssWindow[0x1000];
s16 gLzssWindowPos;

void lzssPutByte(u8 arg0);

void memFill(u8 *dst, u8 c, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        dst[i] = c;
    }
}

/* Emit one byte: to the output, and into the window. */
void lzssPutByte(u8 arg0) {
    *gLzssOut++ = arg0;
    gLzssOutCount++;
    gLzssWindow[gLzssWindowPos] = arg0;
    gLzssWindowPos = (gLzssWindowPos + 1) & 0xFFF;
}

/* LZSS: one flag byte per eight items, a set bit meaning a back-reference.
 * A back-reference whose first byte is zero ends the stream. Returns the
 * number of bytes written.
 *
 * "(len & 0xF0) * 16" is the ROM's own arithmetic, not a stylistic choice.
 * Written as "(len & 0xF0) << 4" this function is 133/135, and the two
 * missing words are the sll 16 / sra 16 pair that sign-extends the AND result
 * from s16 to int. gcc 2.7's build_binary_op gives LSHIFT_EXPR
 * "result_type = type0" and marks its operands already converted, so a shift
 * stays in the short type and needs no extension, while a multiply goes
 * through the usual arithmetic conversions and emits one. "(s16)(len & 0xF0)
 * << 4" is also 133/135, so the cast is not what the ROM is showing either.
 * With the multiply: 135/135.
 *
 * The inner "else" is likewise the ROM's: without it the dead "j" to the end
 * of the outer then-branch at 0x8012C4A8 is not emitted and the guard's
 * branch displacement is two words short. */
s32 lzssDecode(u8 *src, u8 *dst) {
    s16 flags = 0;
    s16 len = 0;
    s16 off = 0;
    s16 i = 0;

    gLzssOut = dst;
    gLzssOutCount = 0;
    gLzssWindowPos = 0;
    memFill(gLzssWindow, 0, 0x1000);

    while (1) {
        flags = *src++;
        for (i = 0; i != 8; i++) {
            if (flags & 0x80) {
                if ((len = *src++) == 0) {
                    return gLzssOutCount;
                } else {
                    off = 0x1000 - ((len & 0xF0) * 16 + *src++);
                    len = len & 0xF;
                    len = len + 2;
                    while (len != 0) {
                        lzssPutByte(gLzssWindow[(gLzssWindowPos + off) & 0xFFF]);
                        len--;
                    }
                }
            } else {
                lzssPutByte(*src++);
            }
            flags = flags + flags;
        }
    }
    return gLzssOutCount;
}
