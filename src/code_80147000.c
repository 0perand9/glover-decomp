#include "common.h"

/* RUN 22'S OBJECT, WHOLE: vram [0x80147000, 0x8014A5C0), 57 functions, 13772
 * bytes. Previously the whole of asm/main2, with no translation unit.
 *
 * Shape: this is the game's vector / matrix / quaternion maths layer. Two
 * already-matching files next door name functions in it -- src/code_80155B90.c
 * declares `func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b)` (a vector
 * subtract), `func_801499A0(Vec3f *dst, Unk58 *src, f32 *mtx)`,
 * `func_80148C3C(Quat *dst, Quat *src)` and
 * `func_801488C0(Quat *dst, Quat *a, Quat *b)` -- so the vocabulary is partly
 * recovered already. Roughly half the functions are small float leaves whose
 * first instruction is an `lwc1`.
 *
 * THE BOUNDARY, both ends:
 *
 * 1. THE RCSID PARTITION IS DECISIVE AND SAYS "ONE OBJECT". Every %hi/%lo
 *    pair in .text 0x80146FF4-0x8014A5C0, parsed from the ROM (not from
 *    asm/*.s -- spimdisasm bails to .word at each fill blob and swallows the
 *    next function) and matched only within three instructions, lands in
 *    rodata run 22 and in no other run: 168 references, zero exceptions.
 *    Run 21 (pair 0x801060F0) is referenced only from
 *    0x8014570C..0x80146A60, entirely inside code_80145680 below; run 23
 *    (pair 0x80106440) only from func_8014A5C0 upwards. One run, one object,
 *    nothing left over on either side.
 *
 * 2. THE HEAD is FILL-proved. func_80146CC8's jr $ra is at 0x80146FEC and
 *    its delay slot at 0x80146FF0; the twelve non-zero bytes
 *    "03012600 00000200 00000000" at 0x80146FF4 are the SN object record
 *    padding that object up to 0x80147000. check_boundaries.py: FILL, proof.
 *
 * 3. THE TAIL is the already-declared and already-derived head of
 *    code_8014A5C0 (run 23). This object ends FLUSH at it: func_8014A50C's
 *    jr $ra is at 0x8014A5B8, its delay slot at 0x8014A5BC, and 0x8014A5C0
 *    is `addiu $sp,$sp,-0x30` with no fill between. Nothing new is claimed
 *    at that end.
 *
 * OPT LEVEL: -O2, measured for this object and not inherited from a
 * neighbour (notes/TU_MAP.md records that inferring it has been wrong twice).
 * There is not one `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame
 * setup) anywhere in [0x80147000, 0x8014A5C0), against 13 of them in
 * code_801425D0's object two objects below. The assembler stays at -O1.
 *
 * NO SPLAT MIS-SPLIT, checked rather than assumed. Because the object is -O2
 * the -O0 loop-epilogue trap does not apply, and all 57 labels spimdisasm
 * emits are real function starts: every one is preceded by jr $ra + delay
 * slot, and every one whose first basic block contains no jr $ra (because the
 * function continues past an unconditional `j`) is the target of a `jal`
 * somewhere in .text. No symbol_addrs.txt entry was needed for the carve.
 *
 * RODATA: run 22, ROM 0x7160..0x7440, deliberately NOT claimed -- it is still
 * in main_rdata2a1. Ownership only pays when a function being matched uses a
 * pooled literal. Whoever claims it should expect two things: the
 * unreferenced rcsid pair needs a hand-placed D_80106160 pragma at the top of
 * this file BEFORE the split that generates it, and because this object
 * contains switches its run's real head is further back than the pair by the
 * size of its jump tables (notes/MAIN_CARVE.md).
 */


#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147000.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014707C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147094.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801470F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147114.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147260.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801473BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801473F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147460.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147704.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147B10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148000.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801484F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148654.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801488C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801489F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148C3C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148CC8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148D0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148D50.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148D80.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148DB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148E0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148E48.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148EBC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148F10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148FA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149044.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801490AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014915C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801492D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801492FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149318.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014932C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149350.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149374.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149398.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801493EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149428.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014944C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801494CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149568.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149604.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149688.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801496C8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149724.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149750.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801497D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149834.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801498CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149940.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801499A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801499EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149C4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014A040.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014A460.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014A50C.s")
