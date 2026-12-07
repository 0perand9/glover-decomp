#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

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
 * OPT LEVEL: -O3, i.e. -O2 plus -finline-functions, measured for this object
 * and not inherited from a neighbour (notes/TU_MAP.md records that inferring
 * it has been wrong twice). Optimised: there is not one `addu $fp,$sp,$zero`
 * (0x03A0F021, SN cc1's -O0 frame setup) anywhere in [0x80147000,
 * 0x8014A5C0), against 13 of them in code_801425D0's object two objects
 * below. And -O3, not -O2, because the compiler inlined on its own:
 *
 *   - the ROM has six `jal`s from this object into itself, and every one is
 *     to a function the compiler could not expand: func_80149428 (9 words)
 *     twice, from callers DEFINED AHEAD of it, func_801499EC from one caller
 *     ahead of it, and func_80147704 (259 words, twice) and func_801489F0
 *     (147 words), which are over the size limit;
 *   - every other use of an earlier function is an expansion of its body in
 *     place, each with its own pool entries: func_80147114 nine times
 *     (three each in func_80147B10 and func_80148000, two in
 *     func_80149C4C, one in func_8014A040), func_801473F8 four times,
 *     func_80147260 twice, and in func_8014A040 func_801496C8,
 *     func_80149318, func_80149604, func_801470F8 and func_801488C0 once
 *     and func_80148C3C twice: nine callees, twenty-two sites.
 *
 *   No function in this file is declared inline. With -O3 on the command
 *   line and plain calls in the source all 57 functions are byte-identical,
 *   the size limit falling where the ROM has it (func_80147260, 87 words, is
 *   expanded; func_801489F0, which contains that expansion, is called). With
 *   -O2 the same source calls where the ROM expands (seven functions
 *   differ). The same bytes can be had at -O2 by marking those nine callees
 *   `__inline`; that asks for nine keywords placed exactly where the
 *   compiler's own rule would have put them. The assembler stays at -O1.
 *
 * NO SPLAT MIS-SPLIT, checked rather than assumed. Because the object is
 * optimised
 * the -O0 loop-epilogue trap does not apply, and all 57 labels spimdisasm
 * emits are real function starts: every one is preceded by jr $ra + delay
 * slot, and every one whose first basic block contains no jr $ra (because the
 * function continues past an unconditional `j`) is the target of a `jal`
 * somewhere in .text. No symbol_addrs.txt entry was needed for the carve.
 *
 * RODATA: this object owns run 22, ROM 0x7160..0x7434 (glover.yaml has the
 * closure). The run is function-ordered and is the period assembler's pool:
 * one entry per li.s / li.d that survived cse, never deduplicated, doubles
 * on 4-byte boundaries. So every constant in this file is written as the
 * literal it was, each function's strings and pool entries come out where
 * that function stands, and the functions still in assembly carry theirs in
 * their own .s. Until 2026-12-07 the file named each entry as an `extern`
 * into a blob; all 53 matched functions are byte-identical with literals
 * except func_801496C8, which had only matched against two different
 * externs for one value and is respelled (see there).
 */



/* THE MATRIX STACK, D_80284870 in .bss (splat's main_bss blob), one object:
 *   0x000 stack[20]  20 x 0x40      (splat: D_80284870 .. D_802848AC+0x4C4)
 *   0x500 top        s16 index      (splat: D_80284D70)
 *   0x504 cur        current matrix (splat: D_80284D74)
 * WHY ONE STRUCT: every function here reaches stack[] by arithmetic on the
 * address of a neighbouring member -- `&top - 0x500` (func_80149750,
 * func_801497D4, func_80149834), `&cur - 0x504` (func_80149940) -- which is
 * cse reusing one symbol's address. Distinct globals could not be reached
 * from each other that way. splat's several D_ labels are just the
 * addresses the ROM's %hi/%lo pairs happen to resolve to. The 2 bytes
 * after top are alignment padding for cur. Declared extern: storage stays
 * in the asm .bss blob. */
/* The head of this object's .rodata run (rcsid run 22, ROM 0x7160..0x7434):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * written as the two `#ident` lines it came from. cc1 puts them at the head
 * of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

typedef struct {
    /* 0x000 */ MtxF stack[20];
    /* 0x500 */ s16 top;
    /* 0x502 */ u8 pad502[2];
    /* 0x504 */ MtxF cur;
} MtxStack; /* 0x544 */

/* The 0x74-byte sprite object of src/code_8014A5C0.c (ObjB there), as far
 * as func_8014A460 / func_8014A50C touch it. Member names and offsets are
 * that file's; unk3C (inside its Sprite unk28, which starts at 0x28) and
 * unk70 (its pad70) are the two fields only this file writes, added at the
 * same offsets. The pointer members are void * here because their pointee
 * types (Src, Tile) are private to that file and never dereferenced here. */
typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ void *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 unk22;
    /* 0x23 */ u8 unk23;
    /* 0x24 */ void *unk24;
    /* 0x28 */ u8 pad28[0x14];
    /* 0x3C */ s16 unk3C;
    /* 0x3E */ u8 pad3E[0x2E];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ s32 unk70;
} ObjB; /* 0x74 */

/* libultra/gu/sqrtf.s, vram 0x801C4030. Spelled as a call rather than as
 * __builtin_sqrt: the ROM's shape is `sqrt.s` / `c.eq.s $f0,$f0` / `bc1t` over
 * a `jal`, i.e. the hardware square root with a call to the library routine on
 * the NaN path, which is what this cc1 emits for a declared sqrtf(). Same
 * declaration src/code_80155B90.c already uses. */
extern f32 sqrtf(f32);

/* libultra/gu/sinf.c (0x801C6000) and gu/cosf.c (0x801C4040): f32 in $f12,
 * f32 back in $f0. guMtxCatF is gu/mtxcatf.c (0x801C5580), the prototype of
 * include/PR/gu.h with its array parameters spelled out (that header is not
 * included here). */
extern f32 sinf(f32);
extern f32 cosf(f32);
extern void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 res[4][4]);

/* Other objects' functions. Declarations copied from the files that already
 * call or define them: sprintf with the (void *, void *, ...) prototype the
 * repo uses everywhere (code_801425D0.c's note explains it); the debug print
 * pair func_80139D70 / func_80139D94 (code_8014A5C0.c, code_8014F400.c);
 * func_80139CA0 / func_8014FCF8 / func_8014A5C0 / func_8014AB20 as
 * code_8014A5C0.c declares and defines them. */
extern s32 sprintf(void *buf, void *fmt, ...);
extern s32 func_80139CA0(char *arg0);
extern void func_8014A5C0(ObjB *arg0);
extern void func_8014AB20(ObjB *node);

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
extern u32 D_801ED3F0;
extern u16 D_801DDE20;
extern u16 D_801DDE22;
extern u16 D_80284DB4;
extern u16 D_80284DB6;

/* The matrix stack (see MtxStack above), and the shared debug-print buffer
 * code_8014A5C0.c / code_80180A80.c also declare as u8 D_8025D578[]. */
extern MtxStack D_80284870;

/* The arc-cosine table in .data (asm/data/main_data.data.s; 0xF56F =
 * pi*20000 at its head, ~pi/2*20000 at D_801D8FF0, its middle), u16 because
 * every read is lhu. */
extern u16 D_801D41D0[];

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
f32  func_801473F8(f32 x);
f32  func_80148E0C(Vec3f *a, Vec3f *b);
void func_80149688(f32 *p);
void func_801497D4(MtxF *m);
void func_80149940(void);
void func_801499EC(Vec3f *dst, Vec3f *src, Quat *q);
void func_8014A460(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);

/* Still-asm functions of this file that the C here calls. */
void func_80147704(Quat *from, Quat *to, f32 t, Quat *res);
void func_801489F0(Quat *dst, Quat *src);

/* The XZ-only variants below (no y component) are not truncated
 * decompilations: the ROM touches offsets 0x0 and 0x8 and not 0x4. They are
 * the ground-plane forms of their 3D neighbours, and src/code_80155B90.c
 * corroborates func_80149428 from the call side -- it passes a Vec3f and then
 * reads only .x and .z from the result. */

/* The game's random-number generator: step the 32-bit state D_801ED3F0 and
 * return it modulo n (0 when n is 0). func_8014707C below re-seeds it.
 *
 * ROM, 31 words:
 *   80147000 bnez  $a0,.L80147010          n == 0 ?
 *   80147004 addiu $sp,$sp,-8              (delay slot: frame set up on both paths)
 *   80147008 j     .L80147070              } return 0 through the shared epilogue
 *   8014700C addu  $v0,$zero,$zero         }
 *   80147010 lw    $v1,D_801ED3F0          state
 *   80147018 sll   $v0,$v1,1               state << 1
 *   8014701C xor   $v0,$v1,$v0             state ^ (state << 1), kept in $v0
 *   80147024 sw    $v0,D_801ED3F0          stored back at once
 *   80147028 bltz  $v0,.L80147044          the sign-bit test
 *   8014702C lui   $v1,0x8000              (delay slot: 0x80000000 for the taken arm)
 *   80147030 addiu $v0,$v0,1 / sw          sign clear: state++
 *   8014703C j     .L80147054
 *   80147044 bne   $v0,$v1,.L80147054      sign set: only exactly 0x80000000 ...
 *   80147050 sw    $zero,D_801ED3F0        ... is wrapped to 0
 *   80147054 lw    $v1,D_801ED3F0          state reloaded (a global, after stores)
 *   8014705C divu  $v1,$a0 + break-7 trap  unsigned %
 *   8014706C mfhi  $v0
 *   80147070 addiu $sp,$sp,8 / jr / nop
 *
 * WHY THIS SOURCE:
 * - THE SIGN TEST IS `!(D_801ED3F0 & 0x80000000)`, not `D_801ED3F0 >= 0`.
 *   Both compile to a bltz on the stepped value, but they allocate it
 *   differently. With `>= 0` (and every respelling of the step measured --
 *   `^=`, `= x ^ (x << 1)`, `= (x << 1) ^ x`, `x * 2`, a local copy, the
 *   if/else arms swapped, an unsigned extern with `(s32)x >= 0` or
 *   `x < 0x80000000`) the xor result is tied to the loaded register $v1, the
 *   `state + 1` arm is free to fill bltz's delay slot, and the function
 *   also loses its 8-byte frame: 1/31 (length 28). Adding a dead aggregate
 *   to force the frame back only reaches 21/31. The mask test is what makes
 *   cc1 produce the ROM's xor-into-$v0, hoist the 0x80000000 constant into
 *   the slot and keep the frame: 31/31 with no padding local at all.
 * - `% n` IS UNSIGNED: the ROM divides with divu, which needs one unsigned
 *   operand. This function cannot say which one: `s32 state % u32 n` and
 *   `u32 state % s32 n` are both 31/31 (the mask test and the `== 0x80000000`
 *   compare are against an unsigned constant either way, and func_8014707C
 *   stores the state with sw).
 *   CHOICE: `s32 n` and a u32 state. The callers do not decide it either.
 *   Four files pass it a float, and the ROM converts that float two ways:
 *     unsigned (compare against 2147483648.0 and a second trunc):
 *       code_80188F90.c  func_8018A050, nine calls
 *       code_80179810.c  three calls
 *     signed (a bare `trunc.w.s`):
 *       code_801B7B40.c  func_801B9C44, one call
 *       code_80191120.c  three calls and their inlined copies
 *   Two files each way. Whichever type the parameter has, the files on the
 *   other side carry an explicit cast: with `s32 n` the first two write
 *   `func_80147000((u32)x)`, with `u32 n` the last two would write
 *   `func_80147000((s32)x)` (code_80191120.c already does). The ROM cannot tell
 *   those apart, and by count
 *   of sites (twelve unsigned, four signed plus copies) it does not lean
 *   toward this choice. `s32` was taken when only one file was known on
 *   each side, because it was what the sources then matched fitted as
 *   written; it is kept because changing it moves a cast from two files to
 *   two others and proves nothing. Every caller that passes an integer is
 *   byte-identical under both.
 * - The state is read through the global after the if/else (the reload at
 *   80147054) because each arm stored to it; no local is involved.
 * Scored 31/31 FULL MATCH. */
s32 func_80147000(s32 n) {
    if (n == 0) {
        return 0;
    }
    D_801ED3F0 ^= D_801ED3F0 << 1;
    if (!(D_801ED3F0 & 0x80000000)) {
        D_801ED3F0++;
    } else if (D_801ED3F0 == 0x80000000) {
        D_801ED3F0 = 0;
    }
    return D_801ED3F0 % n;
}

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

/* Cross product: dst = a x b, written component by component straight into
 * dst.
 *
 * ROM, 25 words, three identical 8-word groups:
 *   80147094 lwc1 a->y / lwc1 b->z / mul.s      a.y*b.z
 *   801470A0 lwc1 b->y / lwc1 a->z / mul.s      a.z*b.y
 *   801470AC sub.s / swc1 0x0($a0)              dst->x
 *   801470B4 ...                                dst->y = a.z*b.x - a.x*b.z
 *   801470D4 ...                                dst->z = a.x*b.y - a.y*b.x
 *   801470F4 swc1 0x8($a0)                      in jr's delay slot
 *
 * WHY THIS SOURCE: each component is stored before the next one's loads,
 * i.e. three independent assignments to dst. That is the aliasing-unsafe
 * form (dst == a would corrupt y and z), and the ROM really does it: the
 * copy-through-a-temporary spelling `Vec3f t; ...; *dst = t;` keeps t in
 * memory (gcc 2.7 never registerises an aggregate) and costs a frame plus
 * a word copy -- measured 7/25, length mismatch. Operand order inside each
 * product follows the ROM's load order (a's member is the first lwc1).
 * Scored 25/25 FULL MATCH. */
void func_80147094(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->y * b->z - a->z * b->y;
    dst->y = a->z * b->x - a->x * b->z;
    dst->z = a->x * b->y - a->y * b->x;
}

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

/* acosf by table: range-check x (printing "ACOS" through the debug path
 * when |x| > 1.000001), return 0 for exactly 1.0, otherwise the u16 entry of
 * the 20001-entry arc-cosine table D_801D41D0 at (s32)(x * 10000) + 10000,
 * divided by 20000. (The table runs from 0xF56F = pi*20000 at x = -1 down
 * through 0x7AB9 ~ pi/2*20000 at the middle, D_801D8FF0 -- an acos table.)
 *
 * ROM, 83 words:
 *   80147114 l.d   (D_80106190 + 4) = 1.000001        cvt.d.s $f20 = (double)x,
 *                                                    x itself kept in $f22
 *   80147144 la    $s0,D_801D41D0                     table base, early, in a
 *                                                    callee-saved register
 *   80147140 c.lt.d 1.000001,x ; bc1f
 *   80147154 sprintf(D_8025D578, D_80106184 "\n%f\n", (double)x in $a2/$a3)
 *   80147174 func_80139D70(that) ; func_80139D94(D_8010618C "ACOS")
 *   8014718C l.d (D_80106198 + 4) = -1.000001 ; c.lt.d x,-1.000001 ; same print
 *   801471E0 l.d (D_801061A0 + 4) = 1.0 ; c.eq.d ; bc1t -> mtc1 $zero (0.0f)
 *   801471FC lwc1 D_801061AC (10000.0f) ; mul.s ; trunc.w.s ; mfc1
 *   80147210 sll 1 ; addiu 0x4E20 ; addu $s0        t += i + 10000
 *   8014721C lhu 0($s0) ; lwc1 D_801061B0 (20000.0f) ; cvt ; j ; div.s
 *
 * WHY THIS SOURCE:
 * - `t += (s32)(x * 10000.0f) + 10000; return *t / 20000.0f;` -- the same
 *   advanced-pointer law as func_801473F8 (the +0x4E20 is added to the
 *   scaled index before the base, and the lhu has offset 0); `u16 *t =
 *   D_801D41D0` is assigned at the top, which is what loads the base into
 *   $s0 before the first test.
 * - the three range constants are DOUBLES compared against (double)x
 *   (cvt.d.s once into $f20/$f21, reused by all three tests and passed to
 *   sprintf as the variadic double) -- unsuffixed literals in the original.
 * - the two diagnostics are two separate ifs with the identical
 *   func_80139D70(sprintf(...)) / func_80139D94(...) body (the idiom of
 *   func_801498CC and code_8014A5C0.c's func_8014AB20).
 * - THE THREE DOUBLES ARE 4 MOD 8 in the ROM (0x80106194, 0x8010619C,
 *   0x801061A4): the period assembler pooled each li.d where it met it, on
 *   a 4-byte boundary, behind the two strings. fixup_asm's pooling does the
 *   same, so they are plain literals here.
 * - the ROM has this body at its own address (other objects call it) and
 *   nine more times inside func_80147B10, func_80148000, func_80149C4C and
 *   func_8014A040, each copy with its own five pool entries and all ten
 *   sharing the two strings: the compiler's own expansions of calls (OPT LEVEL note at the
 *   top; func_80147B10 has the sharpest evidence).
 * Scored 83/83 FULL MATCH. */
f32 func_80147114(f32 x) {
    u16 *t = D_801D41D0;

    if (x > 1.000001) {
        func_80139D70(sprintf(D_8025D578, "\n%f\n", x));
        func_80139D94("ACOS");
    }
    if (x < -1.000001) {
        func_80139D70(sprintf(D_8025D578, "\n%f\n", x));
        func_80139D94("ACOS");
    }
    if (x == 1.0) {
        return 0.0f;
    }
    t += (s32)(x * 10000.0f) + 10000;
    return *t / 20000.0f;
}

/* Arc cosine by table WITH linear interpolation between neighbouring
 * entries: func_80147114's companion over the same u16 table (entries are
 * acos * 20000, index (x + 1) * 10000). Its diagnostic is "ACOSBETTER".
 * func_80147704 and func_801489F0 contain an expansion of it each.
 *
 * ROM, 87 words:
 *   8014726C li.s  $f22 = 1.0f, once, kept across the call
 *   8014728C (x > 1.0f) | (x < -1.0f): both flags materialised and or'ed
 *   801472D8 i = (s32)(x * 10000.0) in DOUBLE; i == 10000 returns 0.0f
 *   8014730C f = x * 10000.0f in single; a = table[i + 10000] / 20000.0f
 *   80147334 f > (f32)i ? g = f - (f32)i, i++
 *   80147354   i == 10000: a *= 1.0f - g
 *   80147364   else b = table[i + 10000] / 20000.0f (addressed off the
 *              symbol), a = a * (1.0f - g) + b * g
 *   80147394 mov.s $f0,$f4, the one return of a
 *
 * WHY THIS SOURCE:
 * - the range test is the BITWISE `|` of the two compares; `||` branches.
 * - `a = *t; a /= 20000.0f;` in two statements puts the converted u16
 *   straight into a's register (72 -> 78 words right when it was found).
 * - THE SECOND LOOKUP RE-SEATS t AND READS THROUGH IT, the first lookup's
 *   own three statements over again: `t = D_801D41D0; t += i + 10000;
 *   b = *t; b /= 20000.0f;`. The address still folds to the ROM's
 *   symbol-plus-index form, but the two FP temporaries of the last
 *   statement then get the ROM's registers (the table value in $f0, 1 - g
 *   in $f2). Indexed, `b = D_801D41D0[i + 10000] / 20000.0f`, they come
 *   out exchanged and 20000.0f moves to $f6: 78/87, the residual this
 *   function was parked on (as 85/87 in another arrangement) for a long
 *   time. `t = D_801D41D0 + i + 10000;` and `t = &D_801D41D0[i + 10000];`
 *   are 78 as well; `b = *t / 20000.0f;` behind the re-seating is 87.
 * - THE FRACTION IS ITS OWN VARIABLE g, not `f -= i`. Here the two spellings
 *   are the same 87 words (f and g land in $f12 both). They are told apart
 *   in func_80147704, where the expansion has the scaled value in $f2 and
 *   the fraction in $f4 -- two registers, so two variables: 259/259 with g,
 *   253 with `f -= i`.
 * - the last arm is one expression, `a * (1.0f - g) + b * g` (the product
 *   in a fresh register, then add.s into a's), and the i == 10000 arm
 *   multiplies in place.
 * Scored 87/87 FULL MATCH. */
f32 func_80147260(f32 x) {
    u16 *t = D_801D41D0;
    s32 i;
    f32 f;
    f32 a;
    f32 b;
    f32 g;

    if ((x > 1.0f) | (x < -1.0f)) {
        func_80139D94("ACOSBETTER");
    }
    i = x * 10000.0;
    if (i == 10000) {
        return 0.0f;
    }
    f = x * 10000.0f;
    t += i + 10000;
    a = *t;
    a /= 20000.0f;
    if (f > i) {
        g = f - i;
        i++;
        if (i == 10000) {
            a *= 1.0f - g;
        } else {
            t = D_801D41D0;
            t += i + 10000;
            b = *t;
            b /= 20000.0f;
            a = a * (1.0f - g) + b * g;
        }
    }
    return a;
}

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

/* Table lookup: clamp x to D_80284DB6, scale it by D_80284DB4, and return
 * the u16 entry at that index of the table body (header at D_801DDE20 is
 * two halfwords, entries start at +4) divided by 40000.0f. func_801473BC
 * above sets the two cells from the table's header.
 *
 * ROM, 26 words:
 *   801473F8 lhu   D_80284DB6 / mtc1 / cvt.s.w   (f32)limit
 *   80147408 c.lt.s $f0,$f12                     limit < x ?
 *   8014740C lui/addiu $a0,&D_801DDE20           table base, hoisted above
 *                                                the clamp into its own reg
 *   80147414 bc1tl  -> mov.s $f12,$f0            x = limit  (likely slot)
 *   8014741C lhu   D_80284DB4 / mtc1 / cvt.s.w
 *   8014742C mul.s / trunc.w.s / mfc1            (s32)(x * scale)
 *   80147438 sll   $v0,$v0,1                     *2
 *   8014743C addiu $v0,$v0,4                     +4  (the header skip)
 *   80147440 addu  $a0,$v0,$a0                   base += that
 *   80147444 lhu   0x0($a0)                      entry, offset 0
 *   80147448 lwc1  D_801061D8 (40000.0f)
 *   80147450 mtc1 / cvt.s.w
 *   80147458 jr ; div.s $f0,$f0,$f2              in the delay slot
 *
 * WHY THIS SOURCE:
 * - `t += (s32)(x * D_80284DB4) + 2; return *t / ...;` -- the pointer is
 *   ADVANCED and then dereferenced at offset 0. That is the only spelling
 *   measured that keeps the +4 in the index arithmetic (addiu before the
 *   addu) instead of folding it into the lhu's displacement:
 *     (&D_801DDE20)[(s32)(...) + 2]           5/26 (no early base, lhu 4(at))
 *     (&D_801DDE20)[2 + (s32)(...)]           5/26
 *     t[(s32)(...) + 2], t a local base       17/26 (lhu 4($v0))
 *     (t + 2)[(s32)(...)] / u8* byte forms    17/26
 *     i = (s32)(...) + 2; return t[i];        22/26
 *     t += (s32)(...) + 2; return *t;         26/26
 * - `u16 *t = &D_801DDE20;` is assigned BEFORE the clamp: that is what puts
 *   the lui/addiu of the base at 8014740C, inside the compare's shadow.
 * - The table is addressed through D_801DDE20 (the repo's existing extern,
 *   the header's first halfword) because the ROM's relocation is
 *   %hi/%lo(D_801DDE20) -- there is no separate symbol at +4.
 * - 40000.0f is the pool entry at 0x801061D8.
 * - The clamp is `if (x > limit) x = limit;` -- c.lt.s limit,x + bc1tl
 *   into the mov. limit is a u16 promoted to int then to float (lhu,
 *   cvt.s.w), so no cast is written.
 * Scored 26/26 FULL MATCH. */
f32 func_801473F8(f32 x) {
    u16 *t = &D_801DDE20;

    if (x > D_80284DB6) {
        x = D_80284DB6;
    }
    t += (s32)(x * D_80284DB4) + 2;
    return *t / 40000.0f;
}

/* atan2f by table: the angle of (x, y) in (-pi, pi], 0 for the origin.
 * Each quadrant reduces to a ratio in [0, inf) and looks it up exactly as
 * func_801473F8 above does -- clamp to D_80284DB6, scale by D_80284DB4,
 * index the u16 table body at D_801DDE20 + 4, divide by 40000.0f -- then
 * offsets the result by +-pi/2 (doubles) or negates it. The axes return
 * constants. Callers pass (y, x) in that order, e.g. func_80147460(d.x, d.z)
 * for a heading.
 *
 * ROM, 169 words:
 *   80147460 (x == 0) & (y == 0), two setcc's anded; bnez to the jr with
 *            $f0 still holding the 0.0f it was compared against
 *   80147498 x > 0:  y > 0 -> y/x,  first-quadrant lookup, / D_801061DC
 *                    else  -> -y/x, lookup, -(... / D_801061E0)
 *   80147594 x < 0:  y > 0 -> -x/y, lookup / D_801061E4 + D_801061E8 (l.d,
 *                    add.d: a double pi/2)
 *            y < 0 -> x/y,  D_801061F4 (l.d, 4 mod 8) - lookup / D_801061F0
 *            else  -> D_801061FC (pi)
 *   801476E0 x == 0: lwc1 D_80106200 into $f0, bc1t on 0 < y past the
 *            second lwc1 of D_80106204 into $f0
 *
 * WHY THIS SOURCE:
 * - THE FOUR LOOKUPS ARE CALLS OF func_801473F8, which the compiler
 *   expands (OPT LEVEL note at the top): the ROM has that body four times,
 *   each copy dividing by its own pool entry (0x801061DC, E0, E4, F0, all
 *   40000.0f). (While this file's literals were externs the four copies
 *   were written out by hand, each naming its own entry; the same 78
 *   words.)
 * - x == 0: `r = D_80106200; if (!(y > 0.0f)) r = D_80106204;` is the
 *   ROM's order (first constant loaded unconditionally, then overwritten).
 *   Measured: `if (y > 0.0f) return A; else return B;`, the ternary, and an
 *   if/else into r all give 160/169 (length 172: two loads on two
 *   branches); `y <= 0.0f` in place of `!(y > 0.0f)` 167/169 (the NaN-
 *   correct sense differs: c.le.s); `r = B; if (y > 0.0f) r = A;` 168/169.
 * - `x == 0.0f && y == 0.0f`: cc1 turns the && of two float compares into
 *   the and of two setcc's; x is tested first in the ROM.
 * Scored 169/169 FULL MATCH. */
f32 func_80147460(f32 y, f32 x) {
    if (x == 0.0f && y == 0.0f) {
        return 0.0f;
    }
    if (x > 0.0f) {
        if (y > 0.0f) {
            return func_801473F8(y / x);
        } else {
            return -(func_801473F8(-y / x));
        }
    } else if (x < 0.0f) {
        if (y > 0.0f) {
            return func_801473F8(-x / y) + 1.570796327;
        } else if (y < 0.0f) {
            return -1.570796327 - func_801473F8(x / y);
        } else {
            return 3.1415927f;
        }
    } else {
        f32 r = 1.5707964f;

        if (!(y > 0.0f)) {
            r = -1.5707964f;
        }
        return r;
    }
}

/* Quaternion slerp: res = slerp(from, to, t), by the textbook routine.
 * The nearer of to / -to is taken (|from - to|^2 against |from + to|^2; the
 * negated copy is a stack Quat); cosom is the 4D dot product. If 1 + cosom
 * is not tiny: omega = acos(cosom) through func_80147260, and the weights
 * are sin((1 - t) omega) / sin(omega) and sin(t omega) / sin(omega), or
 * plain 1 - t and t when 1 - cosom is tiny. Otherwise (opposite
 * quaternions) res is the perpendicular (-y, x, -w, z) and its xyz part is
 * blended with sin((1 - t) pi/2), sin(t pi/2). Callers: code_801425D0.c,
 * code_80165340.c, and func_80147B10 / func_80148000 below.
 *
 * ROM, 259 words:
 *   80147750 the four differences, each squared into a register of its own,
 *            then the four sums; the eight components stay loaded
 *            throughout, so the block needs fifteen FP registers
 *   801477E0 tmp = -to (to->x from its register, the rest reloaded)
 *   80147810 cosom into $f20
 *   80147884 func_80147260's body on cosom (pool 0x80106210..20)
 *   80147994 sinf x3, the weights
 *   801479CC res = sclp * from + sclq * q
 *   80147A34 the opposite case
 *
 * WHY THIS SOURCE:
 * - THE DIFFERENCES AND THE SUMS GO THROUGH FOUR VARIABLES ASSIGNED TWICE.
 *   The ROM holds each difference in $f22 / $f24 / $f26 and squares it into
 *   another register, and then holds each sum in those same registers: a
 *   value that is not tied to its own square and sits in a callee-saved
 *   register is a pseudo local-alloc would not take, i.e. one that is set
 *   more than once. Written inside the comparison (the form that suits
 *   func_80147B10, where the components are needed again afterwards) each
 *   difference is squared in place, the sums overwrite the components, and
 *   the function is 251 words with eight FP saves for the ROM's twelve.
 *   Eight variables, four for the differences and four for the sums, are
 *   251 words as well: it has to be the same four.
 * - the first length is assigned (dm) and the second compared in place;
 *   assigning both is the same 259 words.
 * - `omega = func_80147260(cosom)` is a call the compiler expands (OPT LEVEL
 *   note at the top). The expansion shares the caller's 1.0f: the range
 *   test at 80147884 reads $f22, loaded at 8014784C for `1.0f + cosom`,
 *   which is one literal in two places meeting in cse. A hand-written copy
 *   of the body was the previous attempt and stopped at 180/259.
 * - four more 1.0f / 0.00001f / pi/2 literals: each its own pool entry
 *   where no cse path joins them (0x80106208, 0C, 24, 28).
 * Scored 259/259 FULL MATCH. */
void func_80147704(Quat *from, Quat *to, f32 t, Quat *res) {
    Quat tmp;
    f32 dx, dy, dz, dw;
    f32 dm;
    Quat *q;
    f32 cosom;
    f32 omega;
    f32 sinom;
    f32 sclp;
    f32 sclq;

    dx = from->xyz.x - to->xyz.x;
    dy = from->xyz.y - to->xyz.y;
    dz = from->xyz.z - to->xyz.z;
    dw = from->w - to->w;
    dm = dx * dx + dy * dy + dz * dz + dw * dw;
    dx = from->xyz.x + to->xyz.x;
    dy = from->xyz.y + to->xyz.y;
    dz = from->xyz.z + to->xyz.z;
    dw = from->w + to->w;
    if (dm < dx * dx + dy * dy + dz * dz + dw * dw) {
        q = to;
    } else {
        tmp.xyz.x = -to->xyz.x;
        tmp.xyz.y = -to->xyz.y;
        tmp.xyz.z = -to->xyz.z;
        tmp.w = -to->w;
        q = &tmp;
    }
    cosom = from->xyz.x * q->xyz.x + from->xyz.y * q->xyz.y + from->xyz.z * q->xyz.z + from->w * q->w;
    if (1.0f + cosom > 0.00001f) {
        if (1.0f - cosom > 0.00001f) {
            omega = func_80147260(cosom);
            sinom = sinf(omega);
            sclp = sinf((1.0f - t) * omega) / sinom;
            sclq = sinf(t * omega) / sinom;
        } else {
            sclp = 1.0f - t;
            sclq = t;
        }
        res->xyz.x = sclp * from->xyz.x + sclq * q->xyz.x;
        res->xyz.y = sclp * from->xyz.y + sclq * q->xyz.y;
        res->xyz.z = sclp * from->xyz.z + sclq * q->xyz.z;
        res->w = sclp * from->w + sclq * q->w;
    } else {
        res->xyz.x = -from->xyz.y;
        res->xyz.y = from->xyz.x;
        res->xyz.z = -from->w;
        res->w = from->xyz.z;
        sclp = sinf((1.0f - t) * 1.5707964f);
        sclq = sinf(t * 1.5707964f);
        res->xyz.x = sclp * from->xyz.x + sclq * res->xyz.x;
        res->xyz.y = sclp * from->xyz.y + sclq * res->xyz.y;
        res->xyz.z = sclp * from->xyz.z + sclq * res->xyz.z;
    }
}

/* |x| the way this file writes it everywhere (func_8014944C, func_80149688):
 * a conditional expression, so the argument is evaluated twice on either
 * path. func_80147B10 is where that shows. */
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

/* Turn `from` toward `to` by at most `max`: if the angle between them is
 * larger, res = func_80147704(from, to, max / angle) (slerp) and 0 is
 * returned; otherwise res = *to and 1 (arrived). The angle is
 * |acos(cos)| with cos the 4D dot product taken positive -- the two
 * squared distances |from - to|^2 and |from + to|^2 pick the hemisphere, as
 * in func_80147704 -- and acos is func_80147114's table lookup. Callers:
 * src/code_80165340.c and code_80197360.c, `func_80147B10(&actor->unk9C,
 * &q, 0.15f, &actor->unk9C)`.
 *
 * ROM, 316 words:
 *   80147B58 all eight components loaded and kept ($f26/$f20, $f24/$f18,
 *            $f14/$f10, $f16/$f12): |from - to|^2 into $f22, then
 *            |from + to|^2, c.lt.s
 *   80147BE0 the dot product from the same registers, negated on the far
 *            side; into $f22 again
 *   80147C30 acos #1 (D_8010622C..48), its result in $f0
 *   80147D40 0.0f < it ? acos #2 (D_8010624C..68) : -acos #3 (D_8010626C..88)
 *   80147F64 mov.s $f22,$f0 -- the angle, into $f22 a third time
 *   80147F68 max < angle ? (div.s in the bc1tl slot) slerp, 0 : *res = *to, 1
 *
 * WHY THIS SOURCE:
 * - ONE SCALAR f carries the squared distance, then the cosine, then the
 *   angle (the ROM's $f22 all three times; the same habit as
 *   func_801499EC's f). Assigning the distance to f FIRST is what orders
 *   the schedule: written inside the comparison the two sums interleave
 *   and the components die early (312 words). The angle goes back into f:
 *   compared without being assigned first it loses the mov.s (315 words,
 *   254/316).
 * - THE ANGLE IS `ABS(func_80147114(f))`, ONE EXPRESSION. The ROM has
 *   func_80147114's whole body THREE times in a row on the same f -- once
 *   to test `> 0.0f`, then once in each arm, the second negated -- each
 *   with its own five pool entries (0x8010622C, 0x8010624C, 0x8010626C).
 *   Nobody computes one table lookup three times by hand; that is a macro
 *   that names its argument three times, handed a call the compiler expands
 *   in place (OPT LEVEL note at the top). That one line compiles to the
 *   ROM's 316 words. (Until this file took its literals the three copies
 *   were written out, each naming its own externs: the same 316 words. The
 *   hand-written form is not excluded by the bytes, only by what it says
 *   the author did.)
 * Scored 316/316 FULL MATCH. */
s32 func_80147B10(Quat *from, Quat *to, f32 max, Quat *res) {
    f32 f;

    f = (from->xyz.x - to->xyz.x) * (from->xyz.x - to->xyz.x)
      + (from->xyz.y - to->xyz.y) * (from->xyz.y - to->xyz.y)
      + (from->xyz.z - to->xyz.z) * (from->xyz.z - to->xyz.z)
      + (from->w - to->w) * (from->w - to->w);
    if (f < (from->xyz.x + to->xyz.x) * (from->xyz.x + to->xyz.x)
          + (from->xyz.y + to->xyz.y) * (from->xyz.y + to->xyz.y)
          + (from->xyz.z + to->xyz.z) * (from->xyz.z + to->xyz.z)
          + (from->w + to->w) * (from->w + to->w)) {
        f = from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w;
    } else {
        f = -(from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w);
    }
    f = ABS(func_80147114(f));
    if (max < f) {
        func_80147704(from, to, max / f, res);
        return 0;
    }
    *res = *to;
    return 1;
}

/* func_80147B10 with the hemisphere test the other way round: the dot
 * product is used as is when |from - to|^2 > |from + to|^2 and negated
 * otherwise, so the angle measured and stepped is the long way round.
 * src/code_80165340.c calls it `func_80148000(&actor->unk9C, &target,
 * speed * 1.5, &actor->unk9C)`.
 *
 * ROM, 316 words: func_80147B10's code word for word except c.lt.s
 * $f0,$f22 (sum < distance) at 801480C0 and the pool entries
 * (0x8010628C..A8, 0x801062AC..C8, 0x801062CC..E8).
 *
 * WHY THIS SOURCE: func_80147B10's, with `f > ...` for `f < ...`; see the
 * notes there. Scored 316/316 FULL MATCH. */
s32 func_80148000(Quat *from, Quat *to, f32 max, Quat *res) {
    f32 f;

    f = (from->xyz.x - to->xyz.x) * (from->xyz.x - to->xyz.x)
      + (from->xyz.y - to->xyz.y) * (from->xyz.y - to->xyz.y)
      + (from->xyz.z - to->xyz.z) * (from->xyz.z - to->xyz.z)
      + (from->w - to->w) * (from->w - to->w);
    if (f > (from->xyz.x + to->xyz.x) * (from->xyz.x + to->xyz.x)
          + (from->xyz.y + to->xyz.y) * (from->xyz.y + to->xyz.y)
          + (from->xyz.z + to->xyz.z) * (from->xyz.z + to->xyz.z)
          + (from->w + to->w) * (from->w + to->w)) {
        f = from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w;
    } else {
        f = -(from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w);
    }
    f = ABS(func_80147114(f));
    if (max < f) {
        func_80147704(from, to, max / f, res);
        return 0;
    }
    *res = *to;
    return 1;
}

/* Quaternion to rotation matrix (Shoemake's form, normalising by
 * s = 2 / |q|^2 so q need not be unit length); the bottom row and right
 * column are 0 with 1 in the corner. src/code_801425D0.c declares it
 * `func_801484F0(Quat *q, f32 *m)` and passes an f32[16].
 *
 * ROM, 89 words: leaf, $f20-$f29 saved; 2.0f (D_801062EC) / |q|^2 by
 * div.s, the twelve products, then 1.0f (D_801062F0) loaded ONCE and used
 * by all four diagonal terms; six `sw $zero` for the zero elements.
 *
 * WHY THIS SOURCE:
 * - the matrix is an MtxF *, written through its member array. With
 *   `f32 m[4][4]` the stores do not carry MEM_IN_STRUCT_P, so each store
 *   may alias the 1.0f extern and cc1 reloads it after the first stores
 *   (87 words, 10/89). Through the struct member it is loaded once, as
 *   in the ROM. MtxF * is also how func_801497D4 / func_80149834 take a
 *   matrix in this file.
 * - the products are the textbook xs/ys/zs, wx/wy/wz, xx/xy/xz, yy/yz/zz
 *   with the quaternion's member first, which is the ROM's mul.s operand
 *   order.
 * Scored 89/89 FULL MATCH. */
void func_801484F0(Quat *q, MtxF *m) {
    f32 s;
    f32 xs, ys, zs;
    f32 wx, wy, wz;
    f32 xx, xy, xz;
    f32 yy, yz, zz;

    s = 2.0f / (q->xyz.x * q->xyz.x + q->xyz.y * q->xyz.y + q->xyz.z * q->xyz.z + q->w * q->w);
    xs = q->xyz.x * s;
    ys = q->xyz.y * s;
    zs = q->xyz.z * s;
    wx = q->w * xs;
    wy = q->w * ys;
    wz = q->w * zs;
    xx = q->xyz.x * xs;
    xy = q->xyz.x * ys;
    xz = q->xyz.x * zs;
    yy = q->xyz.y * ys;
    yz = q->xyz.y * zs;
    zz = q->xyz.z * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[0][1] = xy + wz;
    m->m[0][2] = xz - wy;
    m->m[0][3] = 0.0f;
    m->m[1][0] = xy - wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[1][2] = yz + wx;
    m->m[1][3] = 0.0f;
    m->m[2][0] = xz + wy;
    m->m[2][1] = yz - wx;
    m->m[2][2] = 1.0f - (xx + yy);
    m->m[2][3] = 0.0f;
    m->m[3][0] = 0.0f;
    m->m[3][1] = 0.0f;
    m->m[3][2] = 0.0f;
    m->m[3][3] = 1.0f;
}

/* Rotation matrix to quaternion, Shoemake's method: from the trace when it
 * is positive, otherwise from the largest diagonal element i with j, k the
 * next two axes cyclically. The inverse of func_801484F0 above.
 * src/code_801425D0.c declares it `func_80148654(f32 *m, u8 *name)` and
 * passes an f32[16] and the quaternion's address.
 *
 * ROM, 155 words:
 *   80148684 m00 + m11 + m22 ; c.lt.s 0,tr          trace > 0 ?
 *   801486AC sqrtf(tr + 1.0f) ; *0.5f, 0.5f / s       one load of 0.5f
 *   801486EC w first, then x, y, z
 *   80148730 the three-way choice of i, each arm setting i/j/k ($a1/$v1/$a0)
 *            and &q[i]/&q[j]/&q[k] ($fp/$s3/$a2); the two i = 2 arms are
 *            cross-jumped into one (8014877C)
 *   801487AC row pointers m[i]/m[j]/m[k] and column offsets i*4/j*4/k*4
 *   801487FC sqrtf(m[i][i] - (m[j][j] + m[k][k]) + 1.0f), then q[i], w, q[j],
 *            q[k]
 *
 * WHY THIS SOURCE:
 * - THE COMPONENT POINTERS ARE SOURCE VARIABLES. The ROM materialises
 *   &q[i], &q[j], &q[k] as constants inside each arm while i/j/k survive
 *   the join for the matrix indexing, so the original set both; an index
 *   into the quaternion after the join would compute the addresses there.
 * - each arm assigns the pointer before its index (qi, i, qj, j, qk, k);
 *   the index-first order gives 95/155.
 * - each 0.5f is loaded once and used for both s * 0.5f and 0.5f / s,
 *   across the store of q->w / *qi: a literal is a CONST_DOUBLE, which no
 *   store can invalidate.
 * Scored 155/155 FULL MATCH. */
void func_80148654(MtxF *m, Quat *q) {
    f32 tr;
    f32 s;
    s32 i, j, k;
    f32 *qi, *qj, *qk;

    tr = m->m[0][0] + m->m[1][1] + m->m[2][2];
    if (tr > 0.0f) {
        s = sqrtf(tr + 1.0f);
        q->w = s * 0.5f;
        s = 0.5f / s;
        q->xyz.x = (m->m[1][2] - m->m[2][1]) * s;
        q->xyz.y = (m->m[2][0] - m->m[0][2]) * s;
        q->xyz.z = (m->m[0][1] - m->m[1][0]) * s;
    } else {
        if (m->m[0][0] < m->m[1][1]) {
            if (m->m[1][1] < m->m[2][2]) {
                qi = &q->xyz.z;
                i = 2;
                qj = &q->xyz.x;
                j = 0;
                qk = &q->xyz.y;
                k = 1;
            } else {
                qi = &q->xyz.y;
                i = 1;
                qj = &q->xyz.z;
                j = 2;
                qk = &q->xyz.x;
                k = 0;
            }
        } else if (m->m[0][0] < m->m[2][2]) {
            qi = &q->xyz.z;
            i = 2;
            qj = &q->xyz.x;
            j = 0;
            qk = &q->xyz.y;
            k = 1;
        } else {
            qi = &q->xyz.x;
            i = 0;
            qj = &q->xyz.y;
            j = 1;
            qk = &q->xyz.z;
            k = 2;
        }
        s = sqrtf(m->m[i][i] - (m->m[j][j] + m->m[k][k]) + 1.0f);
        *qi = s * 0.5f;
        s = 0.5f / s;
        q->w = (m->m[j][k] - m->m[k][j]) * s;
        *qj = (m->m[i][j] + m->m[j][i]) * s;
        *qk = (m->m[i][k] + m->m[k][i]) * s;
    }
}

/* Quaternion product dst = a * b (Hamilton, w the scalar part), built in a
 * stack Quat and copied out so dst may alias a or b. src/code_80155B90.c
 * declares it `func_801488C0(Quat *dst, Quat *a, Quat *b)`.
 *
 * ROM, 76 words:
 *   801488C0 a.x*b.x, a.y*b.y, a.z*b.z, a.w*b.w ; add, add ; sub.s
 *   80148900 swc1 0xC($sp)        t.w = a.w*b.w - (a.x*b.x + a.y*b.y + a.z*b.z)
 *   80148904 a.w*b.x, b.w*a.x, a.y*b.z, a.z*b.y ; add, add, sub
 *   80148940 swc1 0x0($sp)        t.x
 *   80148944 ... 80148980 swc1 0x4($sp)   t.y
 *   80148984 ... 801489C0 swc1 0x8($sp)   t.z
 *   801489C4 lw x4 ; sw x4 0..0xC($a0)    *dst = t
 *   (frame 0x10: the temporary only; leaf, no $ra save)
 *
 * WHY THIS SOURCE:
 * - t.w is computed and stored FIRST (the ROM's first swc1 is to +0xC).
 * - w = a.w*b.w - (dot): the three-term dot is parenthesised and summed
 *   left to right, then subtracted (add.s, add.s, sub.s $f0,$f0,$f2).
 * - each vector component is `a.w*b.c + b.w*a.c + (cross term) - (cross
 *   term)`, summed left to right; the operand order inside every product is
 *   the ROM's load order ($a1's member first except in the b.w*a.c term,
 *   where b.w is loaded first).
 * - `Quat t; ...; *dst = t;` for the stack temporary + 4-word copy, as in
 *   func_801490AC.
 * Scored 76/76 FULL MATCH. */
void func_801488C0(Quat *dst, Quat *a, Quat *b) {
    Quat t;

    t.w = a->w * b->w - (a->xyz.x * b->xyz.x + a->xyz.y * b->xyz.y + a->xyz.z * b->xyz.z);
    t.xyz.x = a->w * b->xyz.x + b->w * a->xyz.x + a->xyz.y * b->xyz.z - a->xyz.z * b->xyz.y;
    t.xyz.y = a->w * b->xyz.y + b->w * a->xyz.y + a->xyz.z * b->xyz.x - a->xyz.x * b->xyz.z;
    t.xyz.z = a->w * b->xyz.z + b->w * a->xyz.z + a->xyz.x * b->xyz.y - a->xyz.y * b->xyz.x;
    *dst = t;
}

/* Quaternion to axis-angle: dst->w = 2 * acos(src->w) (the interpolating
 * table lookup), and dst->xyz = src->xyz / sin(dst->w / 2) normalised, or
 * (0, 1, 0) when that sine is zero. func_801499A0 calls it.
 *
 * ROM, 147 words:
 *   80148A28 func_80147260's body on src->w (pool 0x80106304..18); its
 *            result joins in $f2 and is doubled into $f20 (add.s
 *            $f20,$f2,$f2)
 *   80148B38 sinf(angle / 2.0f); dst->w = angle in the bc1t slot
 *   80148B50 the three divides, then the normalise with the inline sqrt
 *   80148C1C (0, 1, 0)
 *
 * WHY THIS SOURCE:
 * - `func_80147260(src->w) * 2.0f` with the call expanded by the compiler
 *   (OPT LEVEL note at the top). The expansion's return value is a pseudo
 *   of its own, which is the ROM's `mov.s $f2,$f20` / `add.s $f20,$f2,$f2`:
 *   the lookup's result and the angle are two values. Written out by hand
 *   the two are one register and the function is a word short; that copy
 *   stopped at 66/147.
 * - `* 2.0f` is the add.s (x * 2 is x + x to this compiler), and the
 *   `/ 2.0f` under sinf is a real div.s against the pool's 2.0f.
 * - the normalise is written out: func_80149568 is defined further down
 *   the file, where the compiler cannot expand it from here, and the ROM
 *   has no call.
 * Scored 147/147 FULL MATCH. */
void func_801489F0(Quat *dst, Quat *src) {
    f32 angle;
    f32 s;
    f32 len;

    angle = func_80147260(src->w) * 2.0f;
    s = sinf(angle / 2.0f);
    dst->w = angle;
    if (s != 0.0f) {
        dst->xyz.x = src->xyz.x / s;
        dst->xyz.y = src->xyz.y / s;
        dst->xyz.z = src->xyz.z / s;
        len = sqrtf(dst->xyz.x * dst->xyz.x + dst->xyz.y * dst->xyz.y + dst->xyz.z * dst->xyz.z);
        if (len != 0.0f) {
            dst->xyz.x /= len;
            dst->xyz.y /= len;
            dst->xyz.z /= len;
        }
    } else {
        dst->xyz.x = 0.0f;
        dst->xyz.y = 1.0f;
        dst->xyz.z = 0.0f;
    }
}

/* Axis-angle to quaternion: dst = (axis * sin(w/2), cos(w/2)), where src
 * holds the axis in x/y/z and the angle in w. src/code_80155B90.c already
 * declares it `func_80148C3C(Quat *dst, Quat *src)`.
 *
 * ROM, 35 words:
 *   80148C3C frame 0x28; save $s0 (src), $s1 (dst), $ra, $f20/$f21
 *   80148C58 lwc1  $f20,0xC($s0)                src->w
 *   80148C5C lwc1  $f0,D_80106324 (2.0f)
 *   80148C64 div.s $f20,$f20,$f0                half = w / 2  (kept in $f20)
 *   80148C6C jal   sinf ; mov.s $f12,$f20
 *   80148C74 mov.s $f12,$f20
 *   80148C78 jal   cosf ; mov.s $f20,$f0         s parked in $f20 in the slot
 *   80148C80 swc1  $f0,0xC($s1)                 dst->w = cos   (first store)
 *   80148C84 lwc1/mul.s/swc1 x, y, z            dst->x/y/z = s * src->...
 *   80148CA0 mul.s $f20,$f20,$f0                last product reuses $f20
 *
 * WHY THIS SOURCE:
 * - `half` is a named local computed ONCE: the division appears once and
 *   its value is re-fed to cosf from $f20. Writing src->w / 2.0f in both
 *   calls re-divides after sinf (src->w reloaded across the call) --
 *   measured 8/35, length mismatch.
 * - sinf is called before cosf and its result held in `s`; dst->w is the
 *   first store, straight from cosf's return.
 * - Products are `s * src->x` (s first): the ROM's mul.s has $f20 as the
 *   first source operand.
 * - Division by 2.0f, not a multiply by 0.5f, because the ROM has div.s.
 * Scored 35/35 FULL MATCH. */
void func_80148C3C(Quat *dst, Quat *src) {
    f32 half = src->w / 2.0f;
    f32 s = sinf(half);

    dst->w = cosf(half);
    dst->xyz.x = s * src->xyz.x;
    dst->xyz.y = s * src->xyz.y;
    dst->xyz.z = s * src->xyz.z;
}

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

/* XZ (ground-plane) distance between a and b: sqrtf(dx*dx + dz*dz), with
 * the difference produced by func_80149428 (the XZ subtract below) into a
 * stack Vec3f. src/code_80191120.c calls it with two positions.
 *
 * ROM, 23 words:
 *   80148DB0 addiu $sp,-0x28 ; $v0 = a ; $a2 = b ; $a0 = &d (sp+0x10)
 *   80148DC4 jal   func_80149428 ; $a1 = $v0       func_80149428(&d, a, b)
 *   80148DCC lwc1  d.x (0x10) / mul.s              d.x*d.x
 *   80148DD4 lwc1  d.z (0x18) / mul.s              d.z*d.z  (d.y never read)
 *   80148DDC add.s $f12
 *   80148DE0 sqrt.s / c.eq.s / bc1t / jal func_801C4030   sqrtf, NaN path
 *   80148DFC epilogue
 *
 * WHY THIS SOURCE: the argument shuffle ($a0 -> $v0 -> $a1, $a1 -> $a2,
 * $a0 = sp+0x10) is exactly func_80149428(&d, a, b). sqrtf is the repo's
 * declared extern, which this cc1 expands to the hardware sqrt.s with the
 * library call on the NaN path (see the sqrtf note above). d is a Vec3f
 * because func_80149428 writes x and z through a Vec3f and the frame holds
 * 12+ bytes at 0x10. Same shape as func_80148E48 below, minus the y term.
 * Scored 23/23 FULL MATCH. */
f32 func_80148DB0(Vec3f *a, Vec3f *b) {
    Vec3f d;

    func_80149428(&d, a, b);
    return sqrtf(d.x * d.x + d.z * d.z);
}

/* The squared form of func_80148DB0: dx*dx + dz*dz, no square root.
 *
 * ROM, 15 words: the same func_80149428(&d, a, b) call setup as
 * func_80148DB0, then lwc1 d.x / mul.s, lwc1 d.z / mul.s, add.s into $f0,
 * with the frame pop in jr's delay slot (80148E44).
 *
 * WHY THIS SOURCE: identical to func_80148DB0 minus the sqrtf; the result
 * lands in $f0 directly because it is the return value. Scored 15/15 FULL
 * MATCH. */
f32 func_80148E0C(Vec3f *a, Vec3f *b) {
    Vec3f d;

    func_80149428(&d, a, b);
    return d.x * d.x + d.z * d.z;
}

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

/* Is point p inside the axis-aligned box b (pos = min corner, size =
 * extents)? Inclusive on every face.
 *
 * ROM, 38 words: for each of x (0x0/0xC), y (0x4/0x10), z (0x8/0x14):
 *   lwc1 $f4,p->c ; lwc1 $f2,b->pos.c ; c.le.s $f2,$f4 ; bc1f false
 *   lwc1 $f0,b->size.c ; add.s $f0,$f2,$f0 ; c.le.s $f4,$f0 ; bc1f false
 * with $v0 = 0 set in the first branch's delay slot (80148F24) and the
 * final test's bc1tl putting 1 in $v0 (80148F9C).
 *
 * WHY THIS SOURCE:
 * - one `&&` chain returned as an int: cc1 turns it into the branch ladder
 *   with the 0/1 result in $v0, exactly the ROM's shape.
 * - each comparison is written with p's member on the LEFT
 *   (`p->x >= b->pos.x`): that makes p's lwc1 the first of the pair. The
 *   mirrored spelling `b->pos.x <= p->x` loads b first -- measured on the
 *   XZ sibling func_80149044, 22/26 (the two lwc1 swapped at each axis).
 * - pos + size is added inside the comparison (add.s $f0,$f2,$f0 reuses the
 *   loaded pos), not precomputed.
 * - Box is a {Vec3f pos; Vec3f size;} pair: offsets 0x0..0x14.
 * Scored 38/38 FULL MATCH. */
s32 func_80148F10(Box *b, Vec3f *p) {
    return p->x >= b->pos.x && p->x <= b->pos.x + b->size.x
        && p->y >= b->pos.y && p->y <= b->pos.y + b->size.y
        && p->z >= b->pos.z && p->z <= b->pos.z + b->size.z;
}

/* func_80148F10 with the box's top raised by `extra`: the y upper bound is
 * pos.y + size.y + extra.
 *
 * ROM, 39 words: the same ladder as func_80148F10 plus
 *   80148FB4 mtc1  $a2,$f6          extra arrives in $a2 (third argument
 *                                   after two pointers, so an int register)
 *   80148FF8 add.s $f0,$f0,$f6      (pos.y + size.y) + extra
 *
 * WHY THIS SOURCE: `b->pos.y + b->size.y + extra` associates left, giving
 * the ROM's two add.s in that order. Everything else as func_80148F10
 * (p's member on the left of each compare). Scored 39/39 FULL MATCH. */
s32 func_80148FA8(Box *b, Vec3f *p, f32 extra) {
    return p->x >= b->pos.x && p->x <= b->pos.x + b->size.x
        && p->y >= b->pos.y && p->y <= b->pos.y + b->size.y + extra
        && p->z >= b->pos.z && p->z <= b->pos.z + b->size.z;
}

/* The XZ (ground-plane) form of func_80148F10: is p inside box b,
 * ignoring y? src/code_8019A990.c calls it `func_80149044(Vec3 *, Vec3 *)`.
 *
 * ROM, 26 words: the x and z rungs of func_80148F10's ladder (offsets
 * 0x0/0xC and 0x8/0x14), $v0 = 0 in the first slot (80149058), bc1tl
 * -> $v0 = 1 at 801490A0.
 *
 * WHY THIS SOURCE: p's member on the LEFT of each compare. Measured:
 * `b->pos.x <= p->x && ...` gives 22/26 -- the ROM loads p->x ($a1) before
 * b->pos.x ($a0) at 80149044/48 and p->z before b->pos.z at 80149074/78,
 * and the b-first spelling swaps both pairs. Scored 26/26 FULL MATCH. */
s32 func_80149044(Box *b, Vec3f *p) {
    return p->x >= b->pos.x && p->x <= b->pos.x + b->size.x
        && p->z >= b->pos.z && p->z <= b->pos.z + b->size.z;
}

/* Rotate src about the Y axis by -angle into dst (through a stack Vec3f, so
 * dst may alias src). Callers: src/code_8014A5C0.c / code_80180A80.c declare
 * it `func_801490AC(Vec3f *dst, Vec3f *src, f32 angle)`.
 *
 * ROM, 44 words:
 *   801490AC mtc1  $a2,$f8               angle (third arg after 2 pointers)
 *   801490CC neg.s $f20,$f8              -angle, held in callee-saved $f20
 *   801490D4 jal   cosf ; mov.s $f12,$f20
 *   801490DC mov.s $f12,$f20
 *   801490E0 jal   sinf ; mov.s $f20,$f0 c parked in $f20 in the slot
 *   801490E8 lwc1 src->y ; swc1 0x14($sp)          t.y = src->y   (FIRST)
 *   801490F0 c*src->x + (-s)*src->z ; swc1 0x10    t.x  (neg.s $f2,$f0)
 *   8014910C c*src->z + s*src->x   ; swc1 0x18     t.z
 *   80149124 lw/lw/lw ; sw/sw/sw  0..8($s1)        *dst = t
 *
 * WHY THIS SOURCE:
 * - `Vec3f t` + `*dst = t`: the three swc1 to sp+0x10..0x18 and the
 *   three-word lw/sw copy are a struct assignment from a stack aggregate.
 *   Writing dst directly loses the frame copy -- measured 21/44.
 * - t.y is assigned FIRST: the ROM's first post-call instruction pair is
 *   the y copy. With t.x first the scheduler keeps source order -- measured
 *   35/44.
 * - cosf is called before sinf, both on the same `-angle` (negated once,
 *   kept in $f20 across the first call). `-s * src->z` is written as the
 *   negated sine times z (neg.s $f2,$f0 then mul.s), not as a subtraction.
 * - cosf/sinf are the SDK's gu objects at 0x801C4040/0x801C6000.
 * Scored 44/44 FULL MATCH. */
void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle) {
    Vec3f t;
    f32 c = cosf(-angle);
    f32 s = sinf(-angle);

    t.y = src->y;
    t.x = c * src->x + -s * src->z;
    t.z = c * src->z + s * src->x;
    *dst = t;
}

/* Rotate src by `angle` about coordinate axis `axis` (0 = X, 1 = Y,
 * 2 = Z) into dst, through a stack Vec3f. The two components that change
 * are chosen by a switch: (u, v) = (1, 2) for X, (2, 0) for Y, (0, 1) for Z,
 * and then t[u] = c*src[u] - s*src[v], t[v] = c*src[v] + s*src[u].
 *
 * ROM, 94 words:
 *   8014915C frame 0x50 ; $s5 = dst ; $s3 = src ; angle -> $f22 (mtc1 $a2)
 *   80149170 sll/sra 24 on $a3                   axis is an s8
 *   801491A4 beq axis,1 / slti 2 / beql axis,2 / beql axis,0
 *                                                gcc's compare tree for the
 *                                                switch; $s0 = u, $s1 = v
 *                                                set in the arms' slots
 *   801491F4 sll 24 / sra 22 ; addu src ; lwc1   src[axis] (s8 index * 4)
 *   80149204 addiu $s2,$sp,0x10 ; swc1 t[axis]   (in cosf's delay slot)
 *   80149214 jal cosf ; ... mul.s $f20 = c * src[u]
 *   8014922C jal sinf ; neg.s ; mul.s src[v] ; add.s   t[u] (swc1 in the
 *                                                next cosf's slot)
 *   8014925C jal cosf ; mul.s src[v] ; jal sinf ; mul.s src[u] ; add.s
 *   80149280 swc1 t[v]
 *   80149284 lw x3 / sw x3                       *dst = t
 *
 * WHY THIS SOURCE:
 * - `switch (axis)` with three cases and no default: cc1 emits the compare
 *   tree (a 3-case switch is below its jump-table threshold, so no jtbl in
 *   .rodata), and u/v are simply left unset on any other axis value, as in
 *   the ROM (no default arm exists there).
 * - u and v are s8 locals: each index use is sll 24 / sra 22, i.e.
 *   sign-extend a byte then *4.
 * - cosf(angle) and sinf(angle) are CALLED TWICE each, once per component,
 *   in the order cos, sin, cos, sin -- the ROM has four jals and keeps only
 *   angle (in $f22) across them; there is no cached sine/cosine.
 * - `-sinf(angle) * src[v]` for the first component (neg.s on the return
 *   value, then mul.s).
 * - indexing a Vec3f by component number needs the (f32 *) view of src and
 *   of the temporary; the temporary is a Vec3f so `*dst = t` is the ROM's
 *   three-word struct copy (as in func_801490AC).
 * Scored 94/94 FULL MATCH. */
void func_8014915C(Vec3f *dst, Vec3f *src, f32 angle, s8 axis) {
    Vec3f t;
    s8 u;
    s8 v;

    switch (axis) {
        case 0:
            u = 1;
            v = 2;
            break;
        case 1:
            u = 2;
            v = 0;
            break;
        case 2:
            u = 0;
            v = 1;
            break;
    }
    ((f32 *)&t)[axis] = ((f32 *)src)[axis];
    ((f32 *)&t)[u] = cosf(angle) * ((f32 *)src)[u] + -sinf(angle) * ((f32 *)src)[v];
    ((f32 *)&t)[v] = cosf(angle) * ((f32 *)src)[v] + sinf(angle) * ((f32 *)src)[u];
    *dst = t;
}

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

/* Unsigned angular distance between angles a and b (radians): |a - b|
 * folded into [0, pi]... as the ROM computes it: if |a - b| > pi the
 * result is (b - a when a > b, else a - b) + 2pi, otherwise |a - b|.
 * Callers in src/code_80139D70.c, code_80191120.c declare
 * `f32 func_8014944C(f32, f32)`.
 *
 * ROM, 32 words:
 *   8014944C sub.s $f4,$f12,$f14            d = a - b
 *   80149450 mtc1  $zero,$f6
 *   80149454 c.lt.s $f6,$f4 ; bc1t (mov.s $f0,$f4) ; neg.s $f0,$f4
 *                                           |d| as `d > 0 ? d : -d`
 *   80149468 l.d   D_80106328 (pi, double) ; cvt.d.s ; c.lt.d pi,|d|
 *   80149480 bc1f  .L801494B4 ; mov.s $f0,$f4    (slot: $f0 = d, both arms)
 *   80149488 c.lt.s $f14,$f12 ; bc1tl -> sub.s $f0,$f14,$f12   a > b ? b - a
 *   80149498 l.d   D_80106330 (2pi) ; cvt.d.s ; add.d ; j epilogue ; cvt.s.d
 *   801494B4 c.lt.s $f6,$f0 ; bc1fl -> neg.s $f0,$f0         |d| again
 *
 * WHY THIS SOURCE:
 * - |d| is written as the ternary `d > 0.0f ? d : -d` TWICE (once in the
 *   test, once as the fall-through return): the ROM computes it twice,
 *   with two different shapes (bc1t over a neg.s, then bc1fl into a neg.s)
 *   because the second copy works on the $f0 = d the delay slot set up.
 * - `((a > b) ? b - a : d) + D_80106330`: the conditional SELECTS between
 *   the already-computed d and a freshly computed b - a (sub.s $f0,$f14,$f12
 *   in the likely slot), then adds 2pi. Measured: the if-statement form
 *   `if (a > b) d = b - a; return d + 2pi;` gives 29/32 (d's register is
 *   overwritten: sub.s lands in $f4 and the bc1f becomes a bc1fl); the
 *   same with a separate `r = d` local also gives 32/32 -- the ternary is
 *   kept as the shorter of the two equivalent spellings. Folding the whole
 *   function into one `f32 r = d; if ... else ...` gives 25/32.
 * - pi and 2pi are DOUBLE constants (l.d pairs, cvt.d.s, c.lt.d/add.d,
 *   cvt.s.d): the original wrote unsuffixed literals. Each use is its own
 *   pool entry in the ROM (0x80106328, 0x80106330).
 * Scored 32/32 FULL MATCH. */
f32 func_8014944C(f32 a, f32 b) {
    f32 d = a - b;

    if ((d > 0.0f ? d : -d) > 3.141592654) {
        return ((a > b) ? b - a : d) + 6.283185308;
    }
    return d > 0.0f ? d : -d;
}

/* Signed angle difference a - b wrapped into (-pi, pi]. Callers in
 * src/code_8014A5C0.c / code_80182090.c declare `f32 func_801494CC(f32, f32)`.
 *
 * ROM, 39 words:
 *   801494CC sub.s $f4,$f12,$f14                d = a - b
 *   801494D0 l.d D_80106338 (-pi) ; cvt.d.s $f2,$f4 ; c.lt.d -pi,d
 *   801494E8 bc1f .L8014950C
 *   801494F0 l.d D_80106340 (pi) ; c.le.d d,pi
 *   80149504 bc1t .L80149560 ; mov.s $f0,$f4    in range: return d
 *   8014950C l.d D_80106348 (pi) ; cvt.d.s ; c.lt.d pi,d
 *   80149524 bc1tl ; sub.s $f0,$f12,$f14        d > pi: a - b RECOMPUTED
 *   8014952C l.d D_80106350 (2pi) ; cvt.d.s $f0,$f12 ; add.d   (double)a + 2pi
 *   80149540 j ; cvt.d.s $f2,$f14               ... - (double)b
 *   80149548 l.d D_80106358 (2pi) ; cvt.d.s $f0,$f0             (a - b) - 2pi
 *   80149558 sub.d ; cvt.s.d                    shared tail
 *
 * WHY THIS SOURCE:
 * - The `> pi` arm returns `a - b - 2pi` with a - b written OUT again (the
 *   ROM's second sub.s at 80149528 -- gcc 2.7's cse is local to extended
 *   basic blocks, and this block is a join point, so the earlier d is not
 *   reused). Measured: `return d - 2pi;` there gives 26/39.
 * - The last arm is `a + 2pi - b`: a is widened and 2pi added BEFORE b is
 *   subtracted, all in double (cvt.d.s $f0,$f12 / add.d / cvt.d.s $f2,$f14
 *   / sub.d). Measured: `return d + 2pi;` -- length mismatch.
 * - The range test is `d > -pi && d <= pi` against two separate constants;
 *   the second `d > pi` uses yet another pool entry. Five uses, five
 *   pool doubles (0x80106338..0x80106358): none of the five literals shares
 *   a cse block with another, so each keeps its own li.d.
 * Scored 39/39 FULL MATCH. */
f32 func_801494CC(f32 a, f32 b) {
    f32 d = a - b;

    if (d > -3.141592654 && d <= 3.141592654) {
        return d;
    }
    if (d > 3.141592654) {
        return a - b - 6.283185308;
    }
    return a + 6.283185308 - b;
}

/* Normalise v in place (no-op on the zero vector).
 *
 * ROM, 39 words:
 *   80149568 frame 0x18, $s0 = v
 *   80149578 lwc1/mul.s x, y, z ; add.s ; add.s $f12     x*x + y*y + z*z
 *   80149598 sqrt.s $f6,$f12 / c.eq.s / bc1t / jal func_801C4030 / mov.s
 *                                                    len = sqrtf(...)
 *   801495B8 mtc1 $zero ; c.eq.s len,0 ; bc1t out    if (len != 0)
 *   801495CC lwc1/div.s x, y, z (all three divides first)
 *   801495E4 swc1 x, y, z                            then all three stores
 *
 * WHY THIS SOURCE: three `v->c /= len` statements. Their three loads and
 * divides are scheduled ahead of the three stores (the stores are to the
 * same base at distinct offsets, so cc1's scheduler may lift the later
 * loads over them); `v->x = v->x / len` spellings measure identically
 * (checked on the XZ form func_80149604). sqrtf is the repo's extern, as
 * in func_80148E48. Scored 39/39 FULL MATCH. */
void func_80149568(Vec3f *v) {
    f32 len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

    if (len != 0.0f) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
}

/* The XZ form of func_80149568: normalise (x, z) in place, y untouched.
 *
 * ROM, 33 words: x*x + z*z (offsets 0x0/0x8), sqrt.s + NaN-path jal
 * (80149628..80149644), `c.eq.s len,0 ; bc1t` skip, then lwc1/div.s x,
 * lwc1/div.s z, swc1 x, swc1 z.
 *
 * WHY THIS SOURCE: as func_80149568. Measured alternate: `v->x = v->x /
 * len; v->z = v->z / len;` also 33/33 (same RTL); the compound form is kept
 * for symmetry with the 3D one. Scored 33/33 FULL MATCH. */
void func_80149604(Vec3f *v) {
    f32 len = sqrtf(v->x * v->x + v->z * v->z);

    if (len != 0.0f) {
        v->x /= len;
        v->z /= len;
    }
}

/* Snap *p to exactly 0 when |*p| < 0.0001.
 *
 * ROM, 16 words:
 *   80149688 lwc1  $f0,0($a0)
 *   8014968C mtc1  $zero,$f4
 *   80149690 c.lt.s $f4,$f0 ; bc1fl ; neg.s $f0,$f0     |*p| = *p > 0 ? *p : -*p
 *   801496A0 l.d   D_80106360 (0.0001, double) ; cvt.d.s
 *   801496B0 c.lt.d $f0,$f2 ; bc1tl ; swc1 $f4,0($a0)   *p = 0.0f (stores the
 *                                                       already-zero $f4)
 *
 * WHY THIS SOURCE:
 * - |*p| is the `x > 0.0f ? x : -x` idiom (the same one func_8014944C
 *   uses): c.lt.s 0,x + branch-likely into the neg.s. Measured: the
 *   `if (t < 0.0f) t = -t;` spelling compiles to c.lt.s x,0 with the
 *   opposite branch sense -- 14/16. `f32 t = *p; if (!(t > 0.0f)) t = -t;`
 *   is equivalent and also 16/16; the ternary is kept.
 * - 0.0001 is a double (l.d pair + cvt.d.s + c.lt.d): an unsuffixed
 *   literal.
 * - the stored 0.0f is the `mtc1 $zero,$f4` already made for the compare:
 *   cse shares the one +0.0f register.
 * Scored 16/16 FULL MATCH. */
void func_80149688(f32 *p) {
    if ((*p > 0.0f ? *p : -*p) < 0.0001) {
        *p = 0.0f;
    }
}

/* Wrap an angle once into [0, 2pi): subtract 2pi if above it, then add 2pi
 * if negative. Callers in src/code_80191120.c, code_8019A990.c,
 * code_80182090.c declare `f32 func_801496C8(f32 a)`.
 *
 * ROM, 23 words:
 *   801496C8 l.d   D_80106368 (2pi) ; cvt.d.s $f0,$f12 ; c.lt.d 2pi,a
 *   801496E0 bc1f ; nop
 *   801496E8 sub.d ; cvt.s.d $f12,$f0           a -= 2pi (in double)
 *   801496F0 mtc1 $zero ; c.lt.s a,0
 *   801496FC bc1fl .L8014971C ; mov.s $f0,$f12  not negative: return a
 *   80149704 l.d   D_80106370 (2pi) ; cvt.d.s ; add.d ; cvt.s.d $f0
 *                                               negative: return a + 2pi
 *   8014971C jr ; nop
 *
 * WHY THIS SOURCE: BOTH steps are conditional expressions, the first
 * assigned back to a. Two things in the ROM decide it.
 * - The ROM loads 2pi twice (0x80106368 for the compare and the
 *   subtraction, 0x80106370 for the addition), and the three literals are
 *   one constant. `if (a > 2pi) a -= 2pi;` for the first step -- what this
 *   function carried while the two entries were two externs -- is 20 words
 *   with literals: all three uses sit on one cse path and share one li.d.
 *   As a conditional expression the first step ends in a join cse does not
 *   carry the constant across, and the second li.d appears.
 * - func_8014A040 has an expansion of this function, and there the
 *   argument, the wrapped value and the result are three registers
 *   ($f4, $f2, $f4 again: `mov.s $f2,$f4` in the bc1fl slot, `mov.s
 *   $f4,$f2` ahead of the `< 0` test). Assigning the first step to a
 *   second local (`r = (a > 2pi) ? a - 2pi : a;`) is the same 23 words
 *   HERE and one word short THERE, as is every arrangement with a second
 *   variable that was tried (seven first steps by eight second steps, with
 *   the argument passed directly and through a local). Assigned back to
 *   the parameter both come out.
 * - the second step is the RETURNED conditional expression: the result goes
 *   straight to $f0 on both arms (mov.s in the likely slot, cvt.s.d into
 *   $f0). The statement form `if (a < 0.0f) a += 2pi; return a;` is 19/23.
 * Scored 23/23 FULL MATCH. */
f32 func_801496C8(f32 a) {
    a = (a > 6.283185308) ? a - 6.283185308 : a;
    return (a < 0.0f) ? a + 6.283185308 : a;
}

/* sinf((t + offset) / period): one sample of a sine wave of the given
 * period, at integer time t plus a float phase offset. Every caller
 * multiplies the result by an amplitude, e.g. src/code_801425D0.c's
 * `func_80149724(20.0f, (f32)..., D_802004E0) * 8.0f` and
 * src/code_8014A5C0.c's `(func_80149724(2.0f, D_802004E0 / 3.0f, 0) + 1.0f)`
 * (D_802004E0 is a frame counter there).
 *
 * ROM, 11 words:
 *   80149724 mtc1    $a2,$f0
 *   80149728 cvt.s.w $f0,$f0                (f32)t   -- t is the 3rd arg,
 *                                           an int after two floats, so $a2
 *   8014972C add.s   $f0,$f0,$f14           + offset (2nd arg, $f14)
 *   80149730 addiu   $sp,$sp,-0x18 / sw $ra,0x10($sp)
 *   80149738 jal     sinf
 *   8014973C div.s   $f12,$f0,$f12          (delay slot) the ARGUMENT:
 *                                           (t + offset) / period, period
 *                                           being the 1st arg in $f12
 *   80149740 lw $ra / addiu $sp / jr / nop  sinf's $f0 is returned as is
 *
 * WHY THIS SOURCE -- and what the earlier decode
 * (notes/nearmiss/func_80149724_decode.md) got wrong: the div.s in the
 * jal's delay slot computes sinf's ARGUMENT into $f12 (the first float
 * argument register); it is not an operation on sinf's result. sinf
 * (src/libultra/gu/sinf.c, f32 sinf(f32 x)) takes x in $f12 and returns in
 * $f0, and nothing follows the call, so the function is a plain
 * `return sinf(...)`. The candidates C1/C2/C3 recorded there all divided
 * BY sinf(phase) -- i.e. kept a float live across the call, which is what
 * forced the $f20/$f21 spill the ROM does not have. With the division
 * inside the argument nothing is live across the call, so the frame is
 * just $ra. `(t + offset)`: t is converted (cvt.s.w) and added first,
 * int promoted to float by the usual conversions; no cast is written.
 * The callers' extern names the parameters (phase, arg, table); they are
 * renamed here to what the arithmetic shows. Scored 11/11 FULL MATCH. */
f32 func_80149724(f32 period, f32 offset, s32 t) {
    return sinf((t + offset) / period);
}

/* Reset the matrix stack (D_80284870, see the MtxStack note above): top = 0,
 * every entry of every slot zeroed, then slot 0 set to the identity.
 * Called from src/code_80139D70.c.
 *
 * ROM, 33 words:
 *   80149750 la    $v0,D_80284D70                &s.top  (= s + 0x500)
 *   80149758 sh    $zero,0($v0)                  s.top = 0
 *   8014975C $a3 = 0 ; addiu $a2,$v0,-0x500      &s.stack[0], from &s.top
 *   80149764 ... three nested loops: i < 20 (slti 0x14), j < 4 (slti 4),
 *            innermost k counted DOWN from 3 (bgez) storing sw $zero
 *            from m[j][3] back to m[j][0] (addiu $v0,-4)
 *   801497A4 lwc1  $f0,D_80106378 (1.0f)
 *   801497AC swc1  -> D_80284870, D_80284884, D_80284898, D_802848AC
 *                    = s.stack[0].m[0][0], [1][1], [2][2], [3][3]
 *
 * WHY THIS SOURCE:
 * - `D_80284870` is ONE struct: the ROM addresses s.stack as
 *   `&s.top - 0x500` (addiu $a2,$v0,-0x500) -- cse reusing the address it
 *   already built for the s.top store. Separate globals for the stack and
 *   the counter could not be reached from each other's address. The four
 *   diagonal stores use their own lui each (constant addresses,
 *   s+0x0/0x14/0x28/0x3C), which is why splat named all four.
 * - The innermost loop is written ascending (k = 0..3): gcc 2.7's loop
 *   optimiser reverses it itself (the index is used only for addressing,
 *   check_dbra_loop), giving the ROM's count-down bgez. Writing it
 *   descending measures the same 33/33; the ascending form is kept.
 * - The zero is integer 0 stored to f32 elements: cc1 stores +0.0 via
 *   sw $zero, same as 0.0f.
 * - 1.0f is loaded once (cse across the four statements): one pool entry,
 *   0x80106378.
 * - THE FOUR DIAGONAL STORES ARE FOUR STATEMENTS IN ASCENDING ORDER
 *   (m[0][0], [1][1], [2][2], [3][3] -> %lo 0x4870, 0x4884, 0x4898, 0x48AC
 *   at 801497B0..801497C8). A chained `a = b = c = d = 1.0f` assignment
 *   evaluates right to left and stores [3][3] FIRST -- it scores "33/33"
 *   under try_match only because that tool masks the imm16 of relocated
 *   words, but the linked image differs in the two middle %lo halves
 *   (0xAC/0x98 for 0x70/0x84; caught by the full make verify). The
 *   separate statements reproduce the ROM order exactly (checked in the
 *   object's relocation addends, not just the masked score).
 * Scored 33/33 FULL MATCH. */
void func_80149750(void) {
    s32 i;
    s32 j;
    s32 k;

    D_80284870.top = 0;
    for (i = 0; i < 20; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 4; k++) {
                D_80284870.stack[i].m[j][k] = 0;
            }
        }
    }
    D_80284870.stack[0].m[0][0] = 1.0f;
    D_80284870.stack[0].m[1][1] = 1.0f;
    D_80284870.stack[0].m[2][2] = 1.0f;
    D_80284870.stack[0].m[3][3] = 1.0f;
}

/* Load matrix m into the current stack slot (clamping a negative top to
 * 0 first): s.stack[s.top] = *m.
 *
 * ROM, 24 words:
 *   801497D4 la    $v1,D_80284D70                &s.top
 *   801497DC lh    $v0,0($v1)
 *   801497E0 bltzl $v0 ; sh $zero,0($v1)         if (s.top < 0) s.top = 0
 *   801497EC lh    $v0,0($v1)                    s.top reloaded after the store
 *   801497F4 addiu $v1,$v1,-0x500 ; sll 6 ; addu  &s.stack[s.top]
 *   80149800 4-word lw/sw loop, 0x40 bytes       64-byte struct assignment
 *
 * WHY THIS SOURCE: a struct assignment of a 0x40-byte MtxF is gcc 2.7's
 * movstrsi block move, which for this size is the 16-byte lw/sw loop. The
 * clamp is `< 0` on the s16 top (lh, bltzl). Measured: `<= -1` also 24/24.
 * Scored 24/24 FULL MATCH. */
void func_801497D4(MtxF *m) {
    if (D_80284870.top < 0) {
        D_80284870.top = 0;
    }
    D_80284870.stack[D_80284870.top] = *m;
}

/* Push: ++s.top, copy m into the new slot, then multiply it by the slot
 * below -- stack[i] = m * stack[i-1] via guMtxCatF. src/code_801425D0.c
 * declares it `func_80149834(f32 *m)`.
 *
 * ROM, 38 words:
 *   80149838 la    $a1,D_80284D70 ; lhu $v1,0($a1)       s.top
 *   80149850 addiu $a0,$a1,-0x500                        &s.stack
 *   80149854 addiu $v1,1 ; $t0 = $v1 ; andi $v0,$t0,0xFF  i = (u8)(top+1)
 *   80149860 sll 6 ; addu ; sh $v1,0($a1)                s.top = top+1
 *   8014986C 0x40-byte lw/sw loop                        s.stack[i] = *m
 *   80149898 andi 0xFF ; sll 6 ; la D_80284870 ; addu    &s.stack[i]
 *   801498AC addiu -0x40 ; addu                          &s.stack[i-1]
 *   801498B4 jal guMtxCatF ; $a2 = $a0                   (stack[i], stack[i-1],
 *                                                         stack[i])
 *
 * WHY THIS SOURCE:
 * - the slot index is a u8 local: the ROM masks the incremented top with
 *   andi 0xFF at BOTH uses (80149858, 80149898). Measured: an s32 local
 *   gives 22/38 (no masks); indexing through s.top directly three times
 *   gives 15/38 (reloads).
 * - `u8 i = ++D_80284870.top;` -- pre-increment stored back once (sh at
 *   80149868), the value kept in $t0 for the second mask.
 * - guMtxCatF(m, n, res) is the SDK's gu product (0x801C5580); the args
 *   are res = m = stack[i], n = stack[i-1], the ROM's $a2 = $a0.
 * - the second address computation uses the D_80284870 symbol directly
 *   (la at 801498A0): cse no longer has &s.top live after the loop.
 * Scored 38/38 FULL MATCH. */
void func_80149834(MtxF *m) {
    u8 i = ++D_80284870.top;

    D_80284870.stack[i] = *m;
    guMtxCatF(D_80284870.stack[i].m, D_80284870.stack[i - 1].m, D_80284870.stack[i].m);
}

/* Pop: --s.top, reporting "MatrixStack underflow" through the debug
 * print path first when the stack is already empty (top == -1).
 * src/code_801425D0.c declares it `func_801498CC(void)`.
 *
 * ROM, 29 words:
 *   801498D4 la    $s0,D_80284D70 ; lh $v1,0($s0)
 *   801498E4 li    $v0,-1 ; bne $v1,$v0,.L80149920      if (s.top == -1)
 *   801498F0 la $a0,D_8025D578 ; la $a1,D_8010637C ; jal sprintf
 *   80149908 jal func_80139D70 ; $a0 = $v0             func_80139D70(sprintf(...))
 *   80149910 la $a0,D_80106394 ; jal func_80139D94     ("POP MATRIX")
 *   80149920 lhu ; addiu -1 ; sh                       s.top--
 *
 * WHY THIS SOURCE:
 * - the test is `== -1`, not `< 0`: the ROM compares against a
 *   materialised -1 with bne. Measured: `< 0` gives 5/29 (bgez form).
 * - func_80139D70(sprintf(buf, fmt)) feeds sprintf's return value straight
 *   to the print routine -- exactly the idiom code_8014A5C0.c's
 *   func_8014AB20 already uses with the same buffer D_8025D578.
 * Scored 29/29 FULL MATCH. */
void func_801498CC(void) {
    if (D_80284870.top == -1) {
        func_80139D70(sprintf(D_8025D578, "MatrixStack underflow\n"));
        func_80139D94("POP MATRIX");
    }
    D_80284870.top--;
}

/* Copy the top-of-stack matrix out to the "current" matrix:
 * s.cur = s.stack[s.top]. (D_80284D74, s.cur, is what the still-asm
 * renderers in code_801425D0 hand on.)
 *
 * ROM, 24 words:
 *   80149940 addiu $sp,$sp,-0x10                 an otherwise UNUSED frame
 *   80149944 la    $v0,D_80284D74                &s.cur (= s + 0x504)
 *   8014994C lh    D_80284D70                    s.top
 *   80149958 addiu $v0,$a3,-0x504 ; sll 6 ; addu &s.stack[s.top], from &s.cur
 *   80149968 0x40-byte lw/sw loop
 *   80149994 addiu $sp,$sp,0x10 ; jr ; nop
 *
 * WHY THIS SOURCE: the struct assignment is the obvious part; the
 * 16-byte frame nothing touches is the dead `Vec3f unused`. gcc 2.7 never
 * registerises an aggregate, so a declared-but-unused one still reserves
 * its stack slot (the same reason func_80148EBC allocates 0x10 it never
 * reads back). Measured, with the copy unchanged:
 *   no local                       22 words, no frame (length mismatch)
 *   f32 u (scalar)                 22 words (lives in no register at all)
 *   f32 u[2]   (8 bytes)           frame 8:    22/24
 *   f32 u[3] / Vec3f (12 bytes)    frame 0x10: 24/24
 *   f32 u[4]   (16 bytes)          frame 0x10: 24/24
 *   f32 u[5]   (20 bytes)          frame 0x18: 22/24
 * so the dead local is 9..16 bytes; Vec3f is this file's own 12-byte
 * aggregate and the natural leftover in a maths file. The other
 * spellings of the copy (through an MtxF pointer, __builtin_memcpy, a
 * named temporary) do not make the frame either.
 * Scored 24/24 FULL MATCH. */
void func_80149940(void) {
    Vec3f unused;

    D_80284870.cur = D_80284870.stack[D_80284870.top];
}

/* Rotate src by quaternion q into dst: func_801489F0 (still asm) converts q
 * into a 16-byte stack temporary, which func_801499EC (below) then
 * applies to src. src/code_8011AB30.c declares it
 * `func_801499A0(Vec3 *dst, Vec3 *src, Quat *q)` (code_80155B90.c's
 * `(Vec3f *, Unk58 *, f32 *)` is the same call with looser types).
 *
 * ROM, 19 words:
 *   801499A0 frame 0x30 ; $s0 = dst ; $s1 = src
 *   801499B4 addiu $a0,$sp,0x10 ; jal func_801489F0 ; $a1 = $a2
 *                                                func_801489F0(&t, q)
 *   801499C4 $a0 = $s0 ; $a1 = $s1 ; jal func_801499EC ; addiu $a2,$sp,0x10
 *                                                func_801499EC(dst, src, &t)
 *
 * WHY THIS SOURCE: the two calls and their argument registers say it all;
 * t is a Quat (the temporary occupies sp+0x10..0x1F, and func_801489F0
 * reads a source quaternion's w at +0xC). Scored 19/19 FULL MATCH. */
void func_801499A0(Vec3f *dst, Vec3f *src, Quat *q) {
    Quat t;

    func_801489F0(&t, q);
    func_801499EC(dst, src, &t);
}

/* Rotate src about the unit axis q->xyz by the angle q->w into dst
 * (Rodrigues by decomposition): par is src's projection on the axis, perp
 * the remainder, cr = axis x perp rescaled to |perp|; then
 * dst = par + cos(w) * perp + sin(w) * cr. A src on the axis (|perp| == 0)
 * is copied straight through. func_801499A0 above calls it with the
 * axis-angle func_801489F0 builds.
 *
 * ROM, 152 words: frame 0x60 with par/perp/cr at sp+0x10/0x20/0x30; $s2 =
 * dst, $s1 = src, $s0 = q; the two sqrtf are inline sqrt.s with the library
 * call on the NaN path; cosf before sinf.
 *
 * WHY THIS SOURCE:
 * - ONE SCALAR f carries the dot product, then |perp|, then |perp| / |cr|:
 *   the ROM keeps all three in $f20, down to the dot product's partial
 *   sums (add.s $f20,$f20,...). The dot product is accumulated with +=;
 *   the single-expression sum puts the partials in a scratch register and
 *   the sqrt result in $f10 rather than $f14 -- measured 140/152 -- and a
 *   separate d for the dot product changes the length (151 words).
 * - cr is computed BEFORE |perp|: its three stores precede the first
 *   sqrtf's NaN-path call, which is why cr is reloaded from the stack
 *   afterwards. With |perp| first cse keeps cr in registers (76/152).
 * Scored 152/152 FULL MATCH. */
void func_801499EC(Vec3f *dst, Vec3f *src, Quat *q) {
    Vec3f par;
    Vec3f perp;
    Vec3f cr;
    f32 f;
    f32 m;
    f32 c;
    f32 s;

    f = src->x * q->xyz.x;
    f += src->y * q->xyz.y;
    f += src->z * q->xyz.z;
    par.x = f * q->xyz.x;
    par.y = f * q->xyz.y;
    par.z = f * q->xyz.z;
    perp.x = src->x - par.x;
    perp.y = src->y - par.y;
    perp.z = src->z - par.z;
    cr.x = q->xyz.y * perp.z - q->xyz.z * perp.y;
    cr.y = q->xyz.z * perp.x - q->xyz.x * perp.z;
    cr.z = q->xyz.x * perp.y - q->xyz.y * perp.x;
    f = sqrtf(perp.x * perp.x + perp.y * perp.y + perp.z * perp.z);
    if (f == 0.0f) {
        *dst = *src;
        return;
    }
    m = sqrtf(cr.x * cr.x + cr.y * cr.y + cr.z * cr.z);
    if (m != 0.0f) {
        f /= m;
        cr.x *= f;
        cr.y *= f;
        cr.z *= f;
    }
    c = cosf(q->w);
    s = sinf(q->w);
    dst->x = par.x + c * perp.x + s * cr.x;
    dst->y = par.y + c * perp.y + s * cr.y;
    dst->z = par.z + c * perp.z + s * cr.z;
}

/* The rotation quaternion taking +Y onto the unit vector dir: axis
 * Y x dir = (dir.z, 0, -dir.x) normalised, angle acos(dir.y). The axis is
 * built without a square root of x^2 + z^2: its z is +-sqrt(1 / (z^2/x^2 +
 * 1)) (negative when dir.x > 0), its x is -dir.z * az / dir.x. When dir.x is
 * 0 the axis is +-X by the sign of dir.z; when dir is vertical the result is
 * the identity (dir.y > 0) or a half turn about Z. q->y is always 0.
 * notes/nearmiss/func_801A77D8_185of187.c calls it `func_80149C4C(&q, dir)`.
 *
 * ROM, 253 words:
 *   80149C4C frame 0x38; $s0 = q, $s1 = dir; 0.0f made once in $f22
 *   80149C94 z^2/x^2 + 1.0f, 1.0f / that, sqrt.s (NaN path to sqrtf) -> q->z,
 *            one load of D_801063A0 for both 1.0s
 *   80149D10 func_80147114's body (acosf by table) on dir->y in $f24, table
 *            base in $s1 (dir is dead by then); the range doubles are 4 mod 8
 *   80149E18 / 2.0f -> q->w ; q->x *= sinf(q->w) ; q->z *= sinf(q->w) ;
 *            q->w = cosf(q->w), the cosf call shared with the next arm
 *   80149E54 dir->z != 0: q->z = 0, the acos body again (base in $s2, dir
 *            still live), q->x = +-sinf, q->w = cosf
 *   80149FD0 vertical: q->x = 0 in the bc1f slot, then (0, 1) or (-1, 0)
 *   8014A008 q->y = 0, the tail every arm cross-jumps to
 *
 * WHY THIS SOURCE:
 * - THE TWO ACOS LOOKUPS ARE CALLS OF func_80147114, which the compiler
 *   expands (OPT LEVEL note at the top), each
 *   expansion with its own pool entries (0x801063A4..C0, 0x801063C8..E4).
 *   The expansion gives each copy its own locals, which is what the ROM
 *   shows: the table base is in $s1 in the first copy and $s2 in the
 *   second. (Written out by hand, as this was while the literals were
 *   externs, it needed y / t / a declared once per arm to get that; one
 *   function-level set is 250/253.)
 * - THE VERTICAL CASE SETS q->x IN EACH ARM: reorg then fills the bc1f slot
 *   with the q->x store common to both arms. A single `q->x = 0.0f` before
 *   the test puts that store in the bc1t slot of the dir->z test instead
 *   (233/253). Of the 36 orders of the three stores per arm, nine match;
 *   x, z, w in both arms is one of them.
 * - q->y = 0.0f is written once after the chain: every arm ends in it.
 * Scored 253/253 FULL MATCH. */
void func_80149C4C(Quat *q, Vec3f *dir) {
    if (dir->x != 0.0f) {
        q->xyz.z = sqrtf(1.0f / (dir->z * dir->z / (dir->x * dir->x) + 1.0f));
        if (dir->x > 0.0f) {
            q->xyz.z = -q->xyz.z;
        }
        q->xyz.x = -(dir->z * q->xyz.z) / dir->x;
        q->w = func_80147114(dir->y) / 2.0f;
        q->xyz.x *= sinf(q->w);
        q->xyz.z *= sinf(q->w);
        q->w = cosf(q->w);
    } else if (dir->z != 0.0f) {
        q->xyz.z = 0.0f;
        q->w = func_80147114(dir->y) / 2.0f;
        if (dir->z > 0.0f) {
            q->xyz.x = sinf(q->w);
        } else {
            q->xyz.x = -sinf(q->w);
        }
        q->w = cosf(q->w);
    } else if (dir->y > 0.0f) {
        q->xyz.x = 0.0f;
        q->xyz.z = 0.0f;
        q->w = 1.0f;
    } else {
        q->xyz.x = 0.0f;
        q->xyz.z = -1.0f;
        q->w = 0.0f;
    }
    q->xyz.y = 0.0f;
}

/* The orientation of an actor standing on a surface with normal n: its yaw
 * about +Y (taken from the global axis-angle D_801ED3E0, whose angle is set
 * here from a->unk78.y) followed by the tilt that takes +Y onto n. The tilt
 * axis is the horizontal perpendicular of n, normalised, and its angle
 * acos(n->y); a normal pointing straight down has no such axis, so that
 * case turns half a circle about +X and mirrors the yaw (2pi - yaw,
 * wrapped). src/code_80165340.c calls it with (Actor *, Quat *, Plane *);
 * the normal is the plane's first member.
 *
 * This is src/code_8015C350.c's func_801628F4 over again (that one takes
 * the perpendicular of the normal as it is; this one first copies the
 * normal's XZ part into a vector of its own). There the helpers are CALLED
 * -- func_801496C8, func_801470F8, func_80149604, func_80147114,
 * func_80148C3C, func_801488C0 -- being in another object. Here, with all
 * of them defined above, the compiler expands every one (OPT LEVEL note at
 * the top). That is the whole function: eight expansions, 264 words.
 *
 * WHY THIS SOURCE:
 * - with the calls written as calls every register is the ROM's at the
 *   first writing. The previous attempt had the bodies that own literals
 *   copied in by hand and stopped at 257/264 after forty spellings of the
 *   wrap alone:
 *   an expansion gives each parameter and each return value a pseudo of
 *   its own, which is what the ROM's registers show and what copied text
 *   does not have. (func_801496C8 had to be right first; see there.)
 * - `v.y = 0.0f` between the XZ copy and the normalise is the ROM's
 *   `sw $zero,0x34($sp)` at 8014A148; without it that word is a nop.
 *   func_80149318 copies x and z only and func_801470F8 reads x and z
 *   only, so nothing reads the store.
 * Scored 264/264 FULL MATCH. */
void func_8014A040(Actor *a, Quat *out, Vec3f *n) {
    Quat ax;
    Quat r;
    Vec3f v;

    if (n->y == -1.0f) {
        D_801ED3E0.w = func_801496C8(6.283185308 - a->unk78.y);
        ax.w = 3.1415927f;
        ax.xyz.x = 1.0f;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        D_801ED3E0.w = a->unk78.y;
        func_80149318(&v, n);
        v.y = 0.0f;
        func_80149604(&v);
        func_801470F8(&ax.xyz, &v);
        ax.w = func_80147114(n->y);
    }
    func_80148C3C(out, &D_801ED3E0);
    func_80148C3C(&r, &ax);
    func_801488C0(out, &r, out);
}

/* Initialise a sprite object (ObjB, the 0x74-byte record of
 * src/code_8014A5C0.c): bind the named image, place it at (x, y) with depth
 * `depth`, scales 0x400 (= 1.0), then run func_8014A5C0's setup and set the
 * alpha byte to 0xFF and the sprite's unk3C.
 *
 * ROM, 43 words:
 *   8014A460 frame 0x28 ; $s3 = 5th arg (0x38($sp)), $s4 = 6th (0x3C($sp))
 *   8014A478 $s0 = o ; $a0 = name ; $s1 = x ; $s2 = y
 *   8014A490 jal func_80139CA0                    handle = func_80139CA0(name)
 *   8014A498 addiu $a0,$s0,8 ; $a1 = $v0 ; jal func_8014FCF8 ; $a2 = 0
 *   8014A4A8 $a0 = o ; li $v0,0x400
 *   8014A4B0 mtc1/cvt.s.w x ; swc1 0xC            o->unk0C = x
 *   8014A4BC mtc1/cvt.s.w y
 *   8014A4C4 sw $zero,0x70                        o->unk70 = 0
 *   8014A4C8 sw $v0,0x1C ; sw $v0,0x18            o->unk1C = o->unk18 = 0x400
 *   8014A4D0 swc1 0x10                            o->unk10 = y
 *   8014A4D4 jal func_8014A5C0 ; sh $s3,0x14      o->unk14 = depth (slot)
 *   8014A4DC sb 0xFF,0x23 ; sh $s4,0x3C
 *
 * WHY THIS SOURCE:
 * - STATEMENT ORDER IS PINNED: unk70, unk1C, unk18, unk0C, unk10, unk14.
 *   cc1's scheduler interleaves the two int->float conversions with the
 *   integer stores, and only this source order reproduces the ROM's
 *   interleave. Measured (c=unk0C t=unk10 z=unk70 a=unk1C b=unk18
 *   d=unk14): czabtd 40/43, czabdt 40/43, czbatd 38/43, czatbd 38/43,
 *   cabztd 37/43, cztbad 35/43, cztabd 34/43, ctzabd 33/43, ctdzab 33/43,
 *   zabctd 43/43.
 * - depth and arg5 are s32 parameters (lw from the caller's stack slots,
 *   then sh): declaring them s16 makes cc1 read the low halves -- measured
 *   41/43.
 * - x and y are ints converted on store (cvt.s.w) into the f32 unk0C/unk10.
 * - ObjB below mirrors src/code_8014A5C0.c's layout and member names; it
 *   adds unk3C (inside that file's Sprite unk28, its +0x14) and unk70 (that
 *   file's pad70) at the same offsets, which only this file touches.
 * Scored 43/43 FULL MATCH. */
void func_8014A460(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5) {
    func_8014FCF8(&o->unk08, func_80139CA0(name), 0);
    o->unk70 = 0;
    o->unk1C = 0x400;
    o->unk18 = 0x400;
    o->unk0C = x;
    o->unk10 = y;
    o->unk14 = depth;
    func_8014A5C0(o);
    o->unk23 = 0xFF;
    o->unk3C = arg5;
}

/* func_8014A460 followed by func_8014AB20(o), which links the object into
 * code_8014A5C0's depth-sorted list.
 *
 * ROM, 45 words: identical to func_8014A460 through 8014A584, then
 *   8014A588 $a0 = o (set up before the last two stores, which go through
 *            $a0: sb 0xFF,0x23($a0) and, in the jal's slot, sh $s4,0x3C($a0))
 *   8014A594 jal func_8014AB20
 *
 * WHY THIS SOURCE: func_8014A460's body (same pinned store order, same
 * s32 parameters) plus the call. func_8014AB20 is __inline in
 * code_8014A5C0.c, but that file still emits its out-of-line copy, which
 * is what this jal reaches; here it is a plain extern call. Scored 45/45
 * FULL MATCH. */
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5) {
    func_8014FCF8(&o->unk08, func_80139CA0(name), 0);
    o->unk70 = 0;
    o->unk1C = 0x400;
    o->unk18 = 0x400;
    o->unk0C = x;
    o->unk10 = y;
    o->unk14 = depth;
    func_8014A5C0(o);
    o->unk23 = 0xFF;
    o->unk3C = arg5;
    func_8014AB20(o);
}
