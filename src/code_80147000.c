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


typedef struct {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3f;

/* libultra/gu/sqrtf.s, vram 0x801C4030. Spelled as a call rather than as
 * __builtin_sqrt: the ROM's shape is `sqrt.s` / `c.eq.s $f0,$f0` / `bc1t` over
 * a `jal`, i.e. the hardware square root with a call to the library routine on
 * the NaN path, which is what this cc1 emits for a declared sqrtf(). Same
 * declaration src/code_80155B90.c already uses. */
extern f32 sqrtf(f32);

/* Data this object reads and writes. All four are defined by splat in the
 * still-asm data/bss blobs (asm/data/main_data.data.s,
 * asm/data/main_bss.bss.s), so these are plain externs: no storage is
 * claimed here and the link resolves them exactly as it resolved the
 * GLOBAL_ASM references before.
 *
 * D_801ED3F0 -- the random-number state. func_80147000 (still asm) is the
 *   generator that steps it (x ^= x << 1, then +1 / wrap-to-0 on the sign
 *   bit, then `% n` via divu); func_8014707C below re-seeds it. Its .data
 *   initialiser is .word 0x0006151F, the very constant func_8014707C stores,
 *   which is what identifies it as "reset to the boot seed". Typed s32: the
 *   generator tests the stepped value with `bltz`, a signed compare, and
 *   s32 % u32 still promotes to unsigned and so still gives its divu. The
 *   type does not affect func_8014707C's code (a 32-bit store is `sw` either
 *   way); it is chosen for the generator that will land next to it.
 *
 * D_801DDE20 / D_801DDE22 -- the first two halfwords of a u16 table in .data
 *   (.short 0x3D0A, 0x007D, then entries). Typed u16 because every read is
 *   `lhu` (an s16 would have compiled to `lh`). func_801473F8 (still asm)
 *   indexes the same table at +4, i.e. entries start after these two header
 *   halfwords. Declared as the two separate symbols splat named because the
 *   ROM references each by its own %hi/%lo; a `u16 D_801DDE20[]` spelling
 *   with [0]/[1] also compiles to the identical 15 words (measured), so this
 *   is a naming choice, not a codegen one.
 *
 * D_80284DB4 / D_80284DB6 -- two u16 .bss cells written by func_801473BC
 *   (`sh`) and read by func_801473F8 (`lhu`, then cvt.s.w), so u16. */
extern s32 D_801ED3F0;
extern u16 D_801DDE20;
extern u16 D_801DDE22;
extern u16 D_80284DB4;
extern u16 D_80284DB6;

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_8014707C(void);
void func_801470F8(Vec3f *dst, Vec3f *src);
void func_801473BC(void);
void func_80148CC8(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
void func_80148D0C(Vec3f *a, Vec3f *b, f32 s);
void func_80148D50(Vec3f *a, Vec3f *b, f32 s);
void func_80148D80(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
f32  func_80148E48(Vec3f *a, Vec3f *b);
f32  func_80148EBC(Vec3f *a, Vec3f *b);
void func_801492D4(Vec3f *v);
void func_801492FC(Vec3f *v);
void func_80149318(Vec3f *dst, Vec3f *src);
void func_8014932C(Vec3f *a, Vec3f *b);
void func_80149350(Vec3f *a, Vec3f *b);
void func_80149374(Vec3f *dst, Vec3f *a, Vec3f *b);
void func_80149398(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb);
void func_801493EC(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb);
void func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b);

/* The XZ-only variants below (no y component) are not truncated
 * decompilations: the ROM touches offsets 0x0 and 0x8 and not 0x4. They are
 * the ground-plane forms of their 3D neighbours, and src/code_80155B90.c
 * corroborates func_80149428 from the call side -- it passes a Vec3f and then
 * reads only .x and .z from the result. */

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147000.s")

/* Re-seed the random-number generator (func_80147000) to its boot value.
 *
 * ROM, 6 words:
 *   8014707C lui  $v0,0x0006      } the constant 0x0006151F, built with
 *   80147080 ori  $v0,$v0,0x151F  } lui/ori because it does not fit 16 bits
 *   80147084 lui  $at,%hi(D_801ED3F0)
 *   80147088 sw   $v0,%lo(D_801ED3F0)($at)
 *   8014708C jr   $ra
 *   80147090 nop
 *
 * WHY THIS SOURCE: a single constant store to a global and nothing else --
 * no argument registers are read, no value is left in $v0 for a caller to
 * use beyond the scratch constant, so `void f(void)`. 0x6151F is written as
 * the literal the ROM materialises; it equals the .word initialiser of
 * D_801ED3F0 in .data, which is why this reads as "reset the seed" rather
 * than "set some value". The `nop` delay slot (not the sw) is the -O1
 * assembler at work: the Makefile pins this TU's gas at -O1, which does not
 * hoist the macro-expanded sw into jr's slot. Scored 6/6 FULL MATCH. */
void func_8014707C(void) {
    D_801ED3F0 = 0x6151F;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147094.s")

/* XZ-plane perpendicular: dst = (src.z, 0, -src.x), i.e. src rotated a
 * quarter turn about the Y axis with the Y component cleared. Another of
 * the ground-plane helpers of this object (see the XZ note above).
 *
 * ROM, 7 words:
 *   801470F8 lwc1  $f0,0x8($a1)   load src->z
 *   801470FC sw    $zero,0x4($a0) dst->y = 0
 *   80147100 swc1  $f0,0x0($a0)   dst->x = src->z
 *   80147104 lwc1  $f0,0x0($a1)   load src->x
 *   80147108 neg.s $f0,$f0
 *   8014710C jr    $ra
 *   80147110 swc1  $f0,0x8($a0)   dst->z = -src->x  (delay slot)
 *
 * WHY THIS STATEMENT ORDER: the x assignment must be written FIRST. With
 * `dst->y = 0` first, cc1's scheduler keeps source order and emits the
 * `sw $zero` before the `lwc1` -- measured 5/7, words 0 and 1 swapped. With
 * x first, the scheduler hoists the independent `sw $zero` into the load
 * delay of `lwc1 $f0,8($a1)`, giving exactly the ROM's lwc1 / sw / swc1.
 * The y store is `sw $zero`, not `swc1` of a zeroed FPR: cc1 stores a +0.0f
 * float constant through the integer zero register, so the plain float
 * literal `0.0f` is the right spelling (integer `0` also matches, being
 * converted to the same f32 bit pattern; 0.0f is kept as the typed form).
 * (Not measured: z-before-x orders, which cannot give the ROM's leading
 * lwc1 of offset 8 followed by a swc1 to offset 0 before the neg.s.)
 * Scored 7/7 FULL MATCH. */
void func_801470F8(Vec3f *dst, Vec3f *src) {
    dst->x = src->z;
    dst->y = 0.0f;
    dst->z = -src->x;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147114.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80147260.s")

/* Initialise the two u16 cells func_801473F8 consumes from the header of
 * the u16 table at D_801DDE20: D_80284DB4 = header[1] (0x7D in the ROM
 * data) and D_80284DB6 = header[0] / header[1] (0x3D0A / 0x7D = 125 in the
 * shipped data; what the quotient means is not yet established).
 * func_801473F8 then clamps its float argument against D_80284DB6, scales
 * it by D_80284DB4 and indexes the table body at +4.
 *
 * ROM, 15 words:
 *   801473BC lui  $v1,%hi(D_801DDE22)
 *   801473C0 lhu  $v1,%lo(D_801DDE22)($v1)   divisor, loaded first
 *   801473C4 lui  $v0,%hi(D_801DDE20)
 *   801473C8 lhu  $v0,%lo(D_801DDE20)($v0)   dividend
 *   801473CC divu $zero,$v0,$v1
 *   801473D0 bnez $v1,.L801473DC             } gcc's divide-by-zero trap,
 *   801473D4 nop                             } emitted by cc1 itself for
 *   801473D8 break 7                         } every integer `/`
 *   801473DC mflo $v0
 *   801473E0 lui  $at,%hi(D_80284DB4)
 *   801473E4 sh   $v1,%lo(D_80284DB4)($at)   D_80284DB4 = divisor
 *   801473E8 lui  $at,%hi(D_80284DB6)
 *   801473EC sh   $v0,%lo(D_80284DB6)($at)   D_80284DB6 = quotient
 *   801473F0 jr   $ra
 *   801473F4 nop
 *
 * WHY THIS SOURCE:
 * - `divu`, not `div`: both operands are u16 (lhu), and cc1 knows two
 *   zero-extended halfwords promoted to int are non-negative, so it uses
 *   the unsigned divide. No cast is needed or wanted.
 * - STATEMENT ORDER IS PINNED: the D_80284DB4 store must come first. With
 *   the quotient assignment first, the order of the two `sh` (and the
 *   loads) changes -- measured 11/15. Writing DB4 = DE22 first also makes
 *   DE22 the first value loaded, which is why the divisor's lhu precedes
 *   the dividend's in the ROM; the one loaded register $v1 then serves
 *   both the divu and the first store (one load, two uses).
 * - D_801DDE22 is read twice in the source but loaded once: plain globals
 *   (not volatile) are CSE'd across the two statements at -O2.
 * Scored 15/15 FULL MATCH. */
void func_801473BC(void) {
    D_80284DB4 = D_801DDE22;
    D_80284DB6 = D_801DDE20 / D_801DDE22;
}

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

void func_80148CC8(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s) {
    dst->x = a->x + b->x * s;
    dst->y = a->y + b->y * s;
    dst->z = a->z + b->z * s;
}

void func_80148D0C(Vec3f *a, Vec3f *b, f32 s) {
    a->x += b->x * s;
    a->y += b->y * s;
    a->z += b->z * s;
}

void func_80148D50(Vec3f *a, Vec3f *b, f32 s) {
    a->x += b->x * s;
    a->z += b->z * s;
}

void func_80148D80(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s) {
    dst->x = a->x + b->x * s;
    dst->z = a->z + b->z * s;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148DB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148E0C.s")

f32 func_80148E48(Vec3f *a, Vec3f *b) {
    Vec3f d;

    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
}

/* The squared-distance form of func_80148E48. The three stores to `d` survive
 * at -O2 because gcc 2.7 keeps every aggregate in memory, which is why the
 * function allocates 0x10 of frame it never reads back. */
f32 func_80148EBC(Vec3f *a, Vec3f *b) {
    Vec3f d;

    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148F10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80148FA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_80149044.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_801490AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80147000/func_8014915C.s")

void func_801492D4(Vec3f *v) {
    v->x = -v->x;
    v->y = -v->y;
    v->z = -v->z;
}

void func_801492FC(Vec3f *v) {
    v->x = -v->x;
    v->z = -v->z;
}

void func_80149318(Vec3f *dst, Vec3f *src) {
    dst->x = src->x;
    dst->z = src->z;
}

void func_8014932C(Vec3f *a, Vec3f *b) {
    a->x += b->x;
    a->z += b->z;
}

void func_80149350(Vec3f *a, Vec3f *b) {
    a->x -= b->x;
    a->z -= b->z;
}

void func_80149374(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x + b->x;
    dst->z = a->z + b->z;
}

void func_80149398(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb) {
    dst->x = a->x * sa + b->x * sb;
    dst->y = a->y * sa + b->y * sb;
    dst->z = a->z * sa + b->z * sb;
}

void func_801493EC(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb) {
    dst->x = a->x * sa + b->x * sb;
    dst->z = a->z * sa + b->z * sb;
}

void func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x - b->x;
    dst->z = a->z - b->z;
}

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
