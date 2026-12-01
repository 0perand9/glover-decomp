/*
 * code_801BB710 -- vram 0x801BB710-0x801BC710, 7 functions, 4096 bytes.
 *
 * Object 14 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 50, ROM 0xCF40..0xD020
 * (vram 0x8010BF40..0x8010C020).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BF64 is referenced by func_801BB9AC -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704.
 *
 * UPPER SEAM 0x801BC710.  PAD -- one zero word at 0x801BC70C, and above it RSP microcode rather
  than CPU code (COP2 0x4Axxxxxx opcodes, the RSP's own branch
  encodings, and "functions" that never execute a jr $ra). So this is the
  last game object in main1f; 0x801BC710-0x801C4030 is carved as the asm
  subsegment main1f2 and is not decompilation work.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * The point of the carve is that this can be decompiled: a function in an
 * uncarved blob cannot be worked at all, because its object's rodata
 * ownership and its neighbours are unknown.
 *
 * The .rodata half is NOT carved yet: run 50 still sits in main_rdata2c2f
 * (glover.yaml), so a function that emits rodata -- func_801BC5E4's jump
 * table jtbl_8010C018, func_801BC43C's float D_8010C014 -- cannot be C until
 * it is.  notes/nearmiss/func_801BC5E4_74of74_RODATA_BLOCKED.c has the C.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The cheat-code table: 26 rows of 44 bytes, the first eight of each the
 * button sequence func_801BB938 compares D_801F2198 against
 * (src/code_8019A990.c has the same view). */
typedef struct Row44 { u8 unk[44]; } Row44;

extern u8    D_801F2198[8];
extern Row44 D_801F21DC[];

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BB710.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BB8D4.s")

s8 func_801BB938(void) {
    s32 i;
    s32 j;
    u8 n;

    for (i = 0; i < 26; i++) {
        n = 0;
        for (j = 0; j < 8; j++) {
            if (D_801F2198[j] == D_801F21DC[i].unk[j]) {
                n++;
            }
        }
        if (n == 8) {
            return i;
        }
    }
    return -1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BB9AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BC240.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BC43C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BC5E4.s")
