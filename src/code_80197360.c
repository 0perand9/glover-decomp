/*
 * code_80197360 -- vram 0x80197360-0x8019A990, 22 functions, 13872 bytes.
 *
 * Object 6 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 42, ROM 0xB480..0xB830
 * (vram 0x8010A480..0x8010A830).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A4A4 is referenced by func_80197360 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x80197360.  PAD -- two zero words below it; see code_80191120.
 *
 * UPPER SEAM 0x8019A990.  FILL -- 8 bytes at 0x8019A988, the words 0000C800 00000000, i.e.
  "sll $t9, $zero, 0" and a zero. splat labelled them "func_8019A988"
  because spimdisasm could disassemble them, but there is no jr $ra in
  them and a compiled function always returns, so they are fill, not a
  function. find_boundaries misses this one too (see code_8018B310).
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
 * WHAT IT IS.  The enemy AI's instruction layer: the loader that reads an
 * enemy's three programs out of the level stream (func_80197360 and the
 * NMEADD* wrappers), the per-frame interpreter (func_80198C20: poll the
 * conditional program with func_80198A58 / func_80198310, execute the
 * current instruction with func_8019787C, then run the routine of the
 * enemy's kind), and twelve of those per-kind routines; the
 * rest are src/code_8019A990.c's.  All 22 functions are C.  What the object
 * added to the method is in notes/code_80197360_NOTES.md.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* A positional sound's handle block, as src/code_801779C0.c has it (that file
 * defines the functions that fill and release one). */
typedef struct SfxSlot {
    /* 0x00 */ s32   handle;
    /* 0x04 */ s32   unk04;
    /* 0x08 */ s32   vol;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ s16   unk12;
    /* 0x14 */ Vec3f *unk14;
    /* 0x18 */ f32   unk18;
} SfxSlot; /* 0x1C */

/* An axis-aligned box, min corner plus extents: what func_80148F10 tests a
 * point against (src/code_80147000.c's Box). */
typedef struct Box {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f size;
} Box;

/* One enemy-AI instruction: 0x48 bytes, allocated under the name "Instruct"
 * and filled from the level stream by func_80197360, which is what gives the
 * extents of the members (it reads +0x04 as 4 or 12 bytes by opcode, +0x10 as
 * 12, +0x1C, +0x28, +0x30 and +0x3C as 4 and +0x2C as 2).
 *
 * Two members are read both ways, which is why they are unions:
 *  - +0x04 is a vector for the opcodes that move (func_8019787C hands its
 *    address to the Vec3f functions, e.g. func_80148CC8 at 0x80197AE0, and
 *    func_8019A2C8 reads +0x08 and +0x0C as floats) and one integer for the
 *    others (lw 0x4, tested, added to, taken modulo; lbu 0x7 for its low
 *    byte);
 *  - +0x1C goes to func_80193298 and func_801936CC as their float argument
 *    (lw into $a2, and both callees open with mtc1 $a2) and is an integer in
 *    opcodes 7, 10, 16 and 23 (compared with an s16, andi 0x4000, lbu 0x1F). */
typedef struct Instr {
    /* 0x00 */ s16 unk00;  /* opcode              */
    /* 0x02 */ s16 unk02;  /* first operand       */
    /* 0x04 */ union {
                   s32   i;
                   Vec3f v;
               } unk04;
    /* 0x10 */ Vec3f unk10;
    /* 0x1C */ union {
                   s32 i;
                   f32 f;
               } unk1C;
    /* 0x20 */ u8  pad20[0x8];
    /* 0x28 */ u32 unk28;  /* flags */
    /* 0x2C */ s16 unk2C;  /* condition (func_80198310's switch) */
    /* 0x2E */ u8  pad2E[0x2];
    /* 0x30 */ f32 unk30;
    /* 0x34 */ u8  pad34[0x8];
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8  pad40[0x8];
} Instr; /* 0x48, align 4 */

/* The AI half of an enemy: everything behind the Actor that opens the 0x300
 * record (0xE4 + 0x21C).  It is a struct of its own because the ROM takes its
 * address: the NMEADD* wrappers base everything on &D_802993E8[slot].ai
 * (0x802994CC, offsets 0x4C..0x16A), and func_8019A2C8 and func_80198A58 keep
 * `o + 0xE4` in a register of its own and read the same member both ways
 * (0x25C($s0) and 0x178($s1)).
 *
 * `instr` is the current instruction, copied by value out of the running
 * program (func_80197794).  Three programs follow as tables of pointers to
 * freshly allocated instructions, with their fill counts as three adjacent
 * s16; unk16C points at whichever table is running, unk170 is the live step
 * in it, unk178 a per-step frame counter and unk196 a mirror of the current
 * instruction's operand. */
typedef struct NmeCfg {
    /* 0x000 */ Instr  instr;
    /* 0x048 */ s32    unk048;
    /* 0x04C */ Instr *normal[0x1E];
    /* 0x0C4 */ Instr *conditional[0xA];
    /* 0x0EC */ Instr *attack[0x1E];
    /* 0x164 */ s16    unk164;
    /* 0x166 */ s16    numNormal;
    /* 0x168 */ s16    numConditional;
    /* 0x16A */ s16    numAttack;
    /* 0x16C */ Instr **unk16C; /* the running program                 */
    /* 0x170 */ u8     unk170;  /* live step index                     */
    /* 0x171 */ u8     unk171;
    /* 0x172 */ u8     pad172;
    /* 0x173 */ u8     unk173;  /* a loop count: opcode 21 sets it, opcode 20 counts it down */
    /* 0x174 */ s32    unk174;
    /* 0x178 */ s32    unk178;  /* per-step timer, cleared on advance  */
    /* 0x17C */ u8     pad17C[0x188 - 0x17C];
    /* 0x188 */ s32    unk188;
    /* 0x18C */ u8     pad18C[0x194 - 0x18C];
    /* 0x194 */ s16    unk194;  /* pause: counts down; negative waits for the animation */
    /* 0x196 */ s16    unk196;  /* mirror of current instr operand     */
    /* 0x198 */ u8     pad198[0x19E - 0x198];
    /* 0x19E */ s16    unk19E;  /* bobbing: period, and */
    /* 0x1A0 */ f32    unk1A0;  /* amplitude            */
    /* 0x1A4 */ u8     pad1A4[0x1AC - 0x1A4];
    /* 0x1AC */ Box    unk1AC;
    /* 0x1C4 */ u8     pad1C4[0x1E4 - 0x1C4];
    /* 0x1E4 */ SfxSlot unk1E4;
    /* 0x200 */ u8     pad200[0x21C - 0x200];
} NmeCfg; /* 0x21C */

/* The sub-objects of an Actor that this file looks inside (structs.h declares
 * the tags; each file defines the members it needs). */
struct ActBeh {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ u8  pad10[0x8];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  pad1C[0x14];
    /* 0x30 */ f32 unk30;
};

/* The padding is words because the struct is word-aligned: func_8019993C and
 * func_801990D4 test unk188 == 1 && unk189 == 0 as one masked word compare
 * (lw 0x188 / and 0xFFFF0000 / == 0x01000000), and fold merges two member
 * tests that way only into a mode the struct's alignment allows. */
struct ActStats {
    /* 0x00 */ u8  pad00[0x9];
    /* 0x09 */ u8  unk09;
};

struct ActCol {
    /* 0x000 */ s32 pad000[0x1F];
    /* 0x07C */ Vec3f unk7C;
    /* 0x088 */ s32 pad088[0x3];
    /* 0x094 */ f32 unk94;
    /* 0x098 */ s32 pad098;
    /* 0x09C */ u16 unk9C;
    /* 0x09E */ u16 unk9E;
    /* 0x0A0 */ s32 pad0A0[0x3A];
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  unk189;
};

/* One entry of an animation's clip table (12 bytes; only the first frame is
 * read here). */
struct AnimClip {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ u8  pad02[0xA];
};

struct ActAnim {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ u8  pad10[0x38];
    /* 0x48 */ struct AnimClip *unk48;
    /* 0x4C */ f32 unk4C;
};

/* What func_801A9054 hands back (src/code_8011AB30.c's Part). */
typedef struct Part {
    /* 0x00 */ u8    pad00[0x60];
    /* 0x60 */ Vec3f unk60;
} Part;

/* One enemy: the 0x300-byte records of D_802993E8[].  The other files that
 * touch them (code_80182090.c, code_80191120.c, code_8019A990.c,
 * code_801B7B40.c) each carry a partial view under this name; offsets
 * agree. */
typedef struct Unk300 {
    /* 0x000 */ Actor  actor;
    /* 0x0E4 */ NmeCfg ai;
} Unk300; /* 0x300 */

extern Unk300 D_802993E8[];
extern Actor  D_802902D8;
extern Actor  D_8029F978;
/* The object at 0x8029F468, as far as this file reads it; the layout and the
 * evidence for its extent are at src/code_80165340.c's Unk164. */
typedef struct Unk164 {
    /* 0x000 */ s32 unk00;
    /* 0x004 */ struct Unk300 *unk04;
    /* 0x008 */ u8  pad08[0x17];
    /* 0x01F */ s8  unk1F;
    /* 0x020 */ u8  pad020[0xE4];
    /* 0x104 */ s32 unk104;
} Unk164;
extern Unk164 D_8029F468;
/* The object at 0x8028FBD8, likewise: src/code_80165340.c's Unk5AC. */
typedef struct Unk5AC {
    /* 0x000 */ u8  pad000[0x1E];
    /* 0x01E */ s16 unk1E;
    /* 0x020 */ u8  pad020[0x4D0];
    /* 0x4F0 */ Actor *unk4F0;
} Unk5AC;
extern Unk5AC D_8028FBD8;
extern Vec3f  D_802978F4;
extern Vec3f  D_801ED3C4;
/* The screen shake src/code_801B7B40.c runs (its Quake); unk00 is the
 * countdown, nonzero while one is running. */
typedef struct Quake {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ s32 unk10;
} Quake;
extern Quake  D_802AA708;
/* A per-frame count func_8019787C keeps and func_80198C20 clears; only this
 * object touches it. */
extern s32    D_8029F100;
extern s32    sprintf(void *buf, void *fmt, ...);
void func_801831FC(void *dst, u8 **pp, s32 n);
s32 func_80198310(Unk300 *o, Instr *in);
void func_8016049C(Actor *arg0, f32 arg1, f32 arg2);
void func_801785E0(SfxSlot *s, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4);
void func_80178704(SfxSlot *s);
void func_80195D50(Unk300 *o);
s32 func_801A2944(f32 x, Actor *a);
Part *func_801A9054(void *arg0, s32 arg1, s32 arg2);
void func_80133998(void *arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
void func_801B70F8(Vec3f *arg0, s32 arg1, f32 arg2, f32 arg3);
void *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
void func_801A02A0(Vec3f *p, s32 a, f32 b, f32 c);
void func_801B10B8(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);
f32 func_80147460(f32 y, f32 x);
void func_80147B10(Quat *a, Quat *b, f32 c, Quat *d);
void func_801499EC(Vec3f *dst, Vec3f *src, Quat *q);
void func_801B2B58(Actor *a, f32 b, f32 c);
s32 func_80148F10(Box *b, Vec3f *p);
s32 func_80160E00(Actor *a, Actor *b, f32 c);
s32 func_80133E24(Unk300 *o, f32 arg1);
f32 sqrtf(f32 x);
s32 func_80193FC8(Unk300 *o, u32 flags);
s32 func_80193298(Unk300 *o, Vec3f *v, f32 f, u32 flags);
s32 func_80193B14(Unk300 *o, Vec3f *pos);
s32 func_801936CC(Unk300 *o, Vec3f *v, f32 f, u32 flags);
void func_80193D60(Unk300 *o);
void func_80193988(Unk300 *o);
s32 func_8019418C(Unk300 *o);
void func_80194D30(Unk300 *o, Vec3f *v, s32 arg2, u32 flags);
void func_80194354(Unk300 *o);
void func_801948C8(Unk300 *o);
void func_80194754(Unk300 *o);
void func_8019321C(Unk300 *o);
void func_80194548(Unk300 *o);
void func_80133B9C(Unk300 *o);
void func_80173F6C(s32 arg0);
void func_80194CC8(Unk300 *o);

/* The per-kind enemy routines func_80198C20 dispatches to: the ones below it
 * in this file, then src/code_8019A990.c's. */
void func_8019787C(Unk300 *o);
void func_801982F0(Unk300 *o);
void func_80198F60(Unk300 *o);
void func_80199008(Unk300 *o);
void func_801990D4(Unk300 *o);
void func_801992E0(Actor *a);
void func_80199500(Unk300 *o);
void func_80199758(Unk300 *o);
void func_8019993C(Unk300 *o);
void func_80199A9C(Unk300 *o);
void func_8019A018(Unk300 *o);
void func_8019A2C8(Actor *a);
void func_8019A668(Unk300 *o);
void func_8019A990(Unk300 *o);
void func_8019B078(Unk300 *o);
void func_8019B3DC(Unk300 *o);
void func_8019B658(Unk300 *o);
void func_8019B7AC(Unk300 *o);
void func_8019B968(Unk300 *o);
void func_8019BF64(Unk300 *o);
void func_8019C020(Unk300 *o);
void func_8019C52C(Unk300 *o);
void func_8019D294(Unk300 *o);
void func_8019D58C(Unk300 *o);
void func_8019DB7C(Unk300 *o);
void func_8019DCE4(Unk300 *o);
void func_8019DEE8(Unk300 *o);
void func_8019E248(Unk300 *o);
void func_8019E538(Unk300 *o);
void func_8019E7E8(Unk300 *o);
void func_8019F0B8(Unk300 *o);
void func_8019F9F4(Unk300 *o);
void func_801A0444(Unk300 *o);
void func_801A1558(Unk300 *o);
void func_801A21B8(Unk300 *o);
void func_801A297C(Unk300 *o);
void func_801A29F0(Unk300 *o);
void func_801A40F4(Unk300 *o);
void func_801A446C(Unk300 *o);
void func_801A44F8(Unk300 *o);
void func_801A6170(Unk300 *o);

/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 42, ROM 0xB480..0xB830,
 * declared as a ".rodata, code_80197360" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.  Strings, jump tables (with the
 * `.align 3` pad in front of each) and the pooled constants all come from
 * cc1 and fixup_asm now; the order of the functions in this file is the order
 * of the bytes.
 *
 * Two words of the run are nobody's literal and are carried as pragmas: the
 * unreferenced 0x24-byte "$Revision:" pair at its head, below, which nothing
 * points at and which therefore has to lead the file's rodata by hand, and
 * one word of debris at its end (at the foot of the file). */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A480.s")

/* NMEInitInstruction -- read one AI instruction from the level stream into a
 * fresh "Instruct" record and store its address in *dest.  The opcode and the
 * operand come first (two s16); what follows them depends on the opcode (4 or
 * 12 bytes at +0x04, and for opcode 3 twelve more at +0x10); every
 * instruction ends with the same five fields.
 *
 * What the ROM decided:
 *  - The opcode tests are five if/else-if arms of || chains, in this order;
 *    cc1 pairs the terms off as written (0 with 0x16 as two sltiu and an or,
 *    1 with 2 as a range, ...).  The third and fourth arms, and the first and
 *    fifth, come out as the same code; they are separate tests in the ROM, so
 *    they were separate arms.
 *  - The five trailing reads are written in every arm.  The ROM has them
 *    once, directly behind the LAST arm's own read, with the error block
 *    after them at the very end of the function, and the other arms jump
 *    into the middle of the last one (0x801974F8, 0x801974FC): that is
 *    cross-jumping merging identical arm tails.  Written once behind the
 *    chain, with the error arm returning, the error block is laid out ahead
 *    of them and the arms are merged differently (135/146 LCS; with a flag
 *    instead of the return, 137).  A `goto` from the last else to an error
 *    block at the end of the function is byte-identical to this; the ROM
 *    cannot tell the two apart.
 *  - `name` is never written.  The ROM passes sp+0x10 to sprintf for the %s
 *    with nothing having stored there, and the frame holds 0x100 bytes for
 *    it below the two halfwords.  It is the original's bug, kept. */
void func_80197360(void *stream, Instr **dest) {
    char name[0x100];
    s16 op;
    s16 arg;

    func_801831FC(&op, stream, 2);
    func_801831FC(&arg, stream, 2);
    *dest = func_8013FCDC(0x48, 1, "Instruct");
    (*dest)->unk02 = arg;
    (*dest)->unk00 = op;
    if (op == 0 || op == 0x16 || op == 1 || op == 2 || op == 9 || op == 0xD) {
        func_801831FC(&(*dest)->unk04, stream, 0xC);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->unk30, stream, 4);
        func_801831FC(&(*dest)->unk3C, stream, 4);
        func_801831FC(&(*dest)->unk28, stream, 4);
        func_801831FC(&(*dest)->unk2C, stream, 2);
    } else if (op == 3) {
        func_801831FC(&(*dest)->unk04, stream, 0xC);
        func_801831FC(&(*dest)->unk10, stream, 0xC);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->unk30, stream, 4);
        func_801831FC(&(*dest)->unk3C, stream, 4);
        func_801831FC(&(*dest)->unk28, stream, 4);
        func_801831FC(&(*dest)->unk2C, stream, 2);
    } else if (op == 4 || op == 5 || op == 6 || op == 7 || op == 0xC || op == 0xF || op == 0xE ||
               op == 0x10 || op == 0x12 || op == 0x13 || op == 0x14 || op == 0x15 || op == 0x18) {
        func_801831FC(&(*dest)->unk04, stream, 4);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->unk30, stream, 4);
        func_801831FC(&(*dest)->unk3C, stream, 4);
        func_801831FC(&(*dest)->unk28, stream, 4);
        func_801831FC(&(*dest)->unk2C, stream, 2);
    } else if (op == 8 || op == 0x11) {
        func_801831FC(&(*dest)->unk04, stream, 4);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->unk30, stream, 4);
        func_801831FC(&(*dest)->unk3C, stream, 4);
        func_801831FC(&(*dest)->unk28, stream, 4);
        func_801831FC(&(*dest)->unk2C, stream, 2);
    } else if (op == 0xA || op == 0xB || op == 0x17) {
        func_801831FC(&(*dest)->unk04, stream, 0xC);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->unk30, stream, 4);
        func_801831FC(&(*dest)->unk3C, stream, 4);
        func_801831FC(&(*dest)->unk28, stream, 4);
        func_801831FC(&(*dest)->unk2C, stream, 2);
    } else {
        func_80139D70(sprintf(D_8025D578, "NMEInitInstruction:error, unrecognised instruction %s\n", name));
    }
}


/* NMEADDNORMAL -- append one parsed instruction to the slot's "normal" table.
 * &slot->normal[n] is formed as s0 + (n*4 + 0x4C): the ROM scales the s16
 * count by 4 and adds the 0x4C array offset BEFORE adding the base, which is
 * exactly the fold of &base->normal[n] (p + (i*4 + K)).  ++numNormal reads the
 * s16 with lhu (only the low 16 bits reach the sh store), stores it back, then
 * sign-extends the same register (sll16/sra16) for the signed >= test.
 *
 * "Error: too many instructions\n" is written out in all three wrappers: cc1
 * merges identical string constants within a file and emits the one copy with
 * the first function that uses it, which is where the ROM has it (0x8010A4E8,
 * ahead of "NMEADDNORMAL"). */
void func_801975A8(void *stream) {
    NmeCfg *slot = &D_802993E8[D_801F0198].ai;
    func_80197360(stream, &slot->normal[slot->numNormal]);
    if (++slot->numNormal >= 0x1F) {
        func_80139D70(sprintf(D_8025D578, "Error: too many instructions\n"));
        func_80139D94((s32)"NMEADDNORMAL");
    }
}

/* NMEADDCONDITIONAL -- identical shape, table at +0xC4, count at +0x168,
 * capacity 0xB. */
void func_8019764C(void *stream) {
    NmeCfg *slot = &D_802993E8[D_801F0198].ai;
    func_80197360(stream, &slot->conditional[slot->numConditional]);
    if (++slot->numConditional >= 0xB) {
        func_80139D70(sprintf(D_8025D578, "Error: too many instructions\n"));
        func_80139D94((s32)"NMEADDCONDITIONAL");
    }
}

/* NMEADDATTACK -- table at +0xEC, count at +0x16A, capacity 0x1F. */
void func_801976F0(void *stream) {
    NmeCfg *slot = &D_802993E8[D_801F0198].ai;
    func_80197360(stream, &slot->attack[slot->numAttack]);
    if (++slot->numAttack >= 0x1F) {
        func_80139D70(sprintf(D_8025D578, "Error: too many instructions\n"));
        func_80139D94((s32)"NMEADDATTACK");
    }
}

/* Select and load the enemy's current program step.  i is a starting step
 * index, arg2 a "force" flag.  When the mode halfword at +0xE4 is 0xD the
 * per-object counter at +0x84 is reset.  Unless forced (arg2 != 0) the index
 * walks forward over func_80198310 until it reports a step that is now live
 * (returns nonzero), then the chosen index is cached at +0x170.  The step's
 * 0x48-byte instruction record is copied into ai.instr by value: both
 * sides are 4-aligned Instr, so cc1 emits the aligned lw/sw word-copy loop (no
 * (src|dst)&3 runtime check and no lwl/lwr path).  The step timer at +0x178 is
 * zeroed and the just-copied operand (instr.unk02) is mirrored to +0x196.
 *
 * The step index is an s16 PARAMETER, held as a halfword that is extended at
 * each use (sll16/sra16 ahead of the subscript) and not once on entry.  Out of
 * line that cannot be told from an s32 parameter copied to an s16 local; the
 * copy open-coded in func_80198A58 can: it receives the caller's s16 counter
 * as it stands (addu $a0,$s3,$zero), where an s32 parameter is handed the
 * counter sign-extended, from a register of its own (109/114 LCS there).
 * The copy is written as a struct assignment, not memcpy, so the record's
 * alignment is carried from the Instr type and the compiler does not fall
 * back to the byte-wise unaligned helper.
 *
 * Non-static __inline: the function exists at its own address and open-coded
 * in func_80198A58.
 *
 * `c` is required: the ROM keeps o + 0xE4 in a register of its own ($s1) and
 * reaches the AI members off it (0x16C, 0x170, ...) while the opcode test and
 * the Actor member go through `o` (0xE4($s2), 0x84($s2)).  Written with
 * o->ai.x throughout there is one base register and the function is three
 * words shorter (40/58 LCS). */
__inline void func_80197794(Unk300 *o, s16 i, s32 arg2) {
    NmeCfg *c = &o->ai;
    if (o->ai.instr.unk00 == 0xD) {
        o->actor.unk84.x = 0.0f;
    }
    if (arg2 == 0) {
        while (func_80198310(o, c->unk16C[i]) == 0) {
            i++;
        }
    }
    c->unk170 = i;
    c->instr = *c->unk16C[i];
    c->unk178 = 0;
    c->unk196 = c->instr.unk02;
}

/* Execute the enemy's current instruction for one frame.
 *
 * Before the opcode: the reaction clock (unk174) runs once started, the bob
 * (unk19E / unk1A0) is added to the vertical speed, and flags 0x100000 /
 * 0x200000 / 0x400000 turn the enemy to face the player, the ball, or the
 * nearer of the two.  Then the opcode (unk00, 0..24): most arms call the
 * routine that does the moving and decide whether the instruction is over;
 * `done` says so and `next` is the step to run next -- the following one
 * (c->unk170 + 1), a jump target (opcodes 18, 20), the start (15) or the step
 * the "normal" program was left at (16).  After the switch the step timer
 * counts up, the pause (unk164) runs towards zero, and a positive operand
 * (unk196) counts down the instruction's life: when it runs out the
 * instruction ends, unless flag 0x8000 is set and its condition still holds,
 * in which case the count starts again.  A finished instruction hands over to
 * step `next` (func_80197794, open-coded here), dropping back out of the
 * conditional program first if one was running, and the new instruction is
 * executed at once, up to four deep per frame (D_8029F100).
 *
 * What the ROM decided:
 *  - Three pointers: `o` ($s2), `c` = &o->ai ($s1) and `in` = &c->instr
 *    ($s3, a copy of $s1 made in the first delay slot).  Which one each access
 *    goes through is the ROM's: the head reads everything through `o`
 *    (0x254, 0x258, 0x282, 0x10C($s2)), the opcodes read the instruction
 *    through `in`, and opcodes 7 and 8 read its flags and unk04 through `c`
 *    as well (0x28($s1), 0x4($s1) beside 0x4($s3), 0x1C($s3)).
 *  - The declarations are in this order.  sched1 keeps the first block's
 *    loads in source order, and the ROM has step, then unk174, then c, then
 *    in (lbu $fp / lw / addiu $s1 / addu $s3); with c and in declared first
 *    the block comes out c, unk174, in, step (666/669 LCS).
 *  - "The instruction is over" is written out in every arm that ends one.
 *    The ROM has one copy, at 0x80198008 behind opcode 23's code, which is
 *    where cross-jumping leaves the LAST of a set of identical tails; and it
 *    needs them to be many: done and next are in $s4/$s5, ahead of the
 *    address temporaries in $s6/$s7, which takes the two dozen references the
 *    copies give them (with one shared block reached by goto they have 13
 *    each and drop behind: 501/669 LCS).
 *  - Opcode 23's last test is `if (!(...)) call; else <over>`: the copy that
 *    survives has to be an else arm.  Only then does it start at a label
 *    that existed before cross-jumping, which is what lets opcodes 1, 2 and 9
 *    share their `== 1` test as well (0x80197C18); the other way round the
 *    function is ten words longer (679).
 *  - Opcode 20 sets done in each arm, first thing.  That is one more
 *    reference to done than next has, and it is what puts done in $s4 and
 *    next in $s5: the two are otherwise level (25 references each, done
 *    live a little longer) and come out the other way round, 640/669 with
 *    every difference a swapped $s4/$s5.  reorg then lifts the two identical
 *    `li $s4,1` into the delay slot of the test (0x801980D0).  Set once
 *    ahead of the test is the 640; set last in each arm, the arm is merged
 *    with opcode 18 (666 words); the same thing done to the countdown block
 *    instead gives the right registers and one word too many (670).
 *  - In the hand-over, c->unk170 is restored BEFORE the two word stores.
 *    The ROM reads it back from memory two instructions later (lbu
 *    0x170($s1) at 0x801981E4); with the byte store last cse forwards the
 *    stored value, the read is gone (668 words), and `in` then outlives `c`,
 *    which makes cse2 swap which of the two is the copy.
 *  - Opcode 7's flags reach func_80133998 as two arguments, bit 0 and bit 1
 *    (andi / srl / andi off one load in $a3).
 *  - func_801936CC takes the flags as a fourth argument: they are loaded into
 *    $a3 for the 0x80000 test at 0x80197BDC and left there for the call. */
void func_8019787C(Unk300 *o) {
    s32 done = 0;
    u8 step = o->ai.unk170;
    u8 next;
    NmeCfg *c = &o->ai;
    Instr *in = &c->instr;
    Vec3f d;

    if (o->ai.unk174 != 0) {
        o->ai.unk174++;
    }
    if (o->ai.unk19E != 0) {
        o->actor.unk58.y += func_80149724(o->ai.unk19E, 0.0f, D_802004E0) * o->ai.unk1A0;
    }
    if (o->ai.instr.unk28 & 0x100000) {
        d.x = D_802902D8.unk34.x - o->actor.unk34.x;
        d.y = D_802902D8.unk34.y - o->actor.unk34.y;
        d.z = D_802902D8.unk34.z - o->actor.unk34.z;
        o->actor.unk84.y = func_801496C8(func_80147460(d.x, d.z));
    }
    if (o->ai.instr.unk28 & 0x200000) {
        d.x = D_8029F978.unk34.x - o->actor.unk34.x;
        d.y = D_8029F978.unk34.y - o->actor.unk34.y;
        d.z = D_8029F978.unk34.z - o->actor.unk34.z;
        o->actor.unk84.y = func_801496C8(func_80147460(d.x, d.z));
    }
    if (o->ai.instr.unk28 & 0x400000) {
        if (func_80148EBC(&D_802902D8.unk34, &o->actor.unk34) <
            func_80148EBC(&D_8029F978.unk34, &o->actor.unk34)) {
            d.x = D_802902D8.unk34.x - o->actor.unk34.x;
            d.y = D_802902D8.unk34.y - o->actor.unk34.y;
            d.z = D_802902D8.unk34.z - o->actor.unk34.z;
        } else {
            d.x = D_8029F978.unk34.x - o->actor.unk34.x;
            d.y = D_8029F978.unk34.y - o->actor.unk34.y;
            d.z = D_8029F978.unk34.z - o->actor.unk34.z;
        }
        o->actor.unk84.y = func_801496C8(func_80147460(d.x, d.z));
    }
    switch (in->unk00) {
    case 22:
        func_80148CC8(&d, &o->actor.unk34, &in->unk04.v, 10.0f);
        if (func_80193B14(o, &d) == 1 || (in->unk28 & 0x1000)) {
            func_80193298(o, &d, 0.0f, in->unk28);
        }
        break;
    case 0:
        if (func_80193298(o, &in->unk04.v, in->unk1C.f, in->unk28) == 1) {
            next = c->unk170 + 1;
            done = 1;
            if (!(in->unk28 & 0x4000)) {
                func_80133998(o, 0xE, 0, 0, 0.0f);
            }
        }
        break;
    case 1:
        if (c->unk178 == 0) {
            if (in->unk28 & 0x40000) {
                func_80133998(o, 0xD, 0, 0, 0.0f);
                func_80133998(o, 9, 1, 1, 0.0f);
            } else if (!(in->unk28 & 0x4000)) {
                func_80133998(o, 0xD, 0, 0, 0.0f);
                func_80133998(o, 0xF, 1, 1, 0.0f);
            }
        }
        if ((in->unk28 & 0x80000) && o->actor.unkDC->unk02 == 0xD) {
            break;
        }
        if (func_801936CC(o, &in->unk04.v, in->unk1C.f, in->unk28) == 1) {
            next = c->unk170 + 1;
            done = 1;
        }
        break;
    case 2:
        if (func_80193B14(o, &in->unk04.v) == 1) {
            next = c->unk170 + 1;
            done = 1;
        }
        break;
    case 3:
        func_80193D60(o);
        break;
    case 4:
        func_80193988(o);
        if (c->unk196 < 0 && o->actor.unkDC->unk04 != 0) {
            if (o->actor.unkDC->unk04 == 6 || !(in->unk04.i & 4)) {
                next = c->unk170 + 1;
                done = 1;
            }
        }
        break;
    case 24:
        func_80195D50(o);
        return;
    case 5:
        func_80194CC8(o);
        if (c->unk196 == -1 && o->actor.unkDC->unk04 != 0) {
            next = c->unk170 + 1;
            done = 1;
        }
        break;
    case 7:
        if (c->unk178 == 0) {
            if (c->instr.unk28 & 4) {
                func_80133B9C(o);
            }
            if (c->instr.unk04.i >= 0) {
                if (c->instr.unk28 & 2) {
                    o->actor.unkDC->unk08 = 0;
                }
                func_80133998(o, in->unk04.i + 10, c->instr.unk28 & 1, (c->instr.unk28 >> 1) & 1,
                              0.0f);
            } else {
                if (c->instr.unk28 & 2) {
                    o->actor.unkDC->unk08 = 0;
                }
                func_80133998(o, in->unk1C.i, c->instr.unk28 & 1, (c->instr.unk28 >> 1) & 1,
                              0.0f);
            }
        }
        if (c->unk196 < 0 && o->actor.unkDC->unk04 != 0 &&
            o->actor.unkDC->unk04 == o->actor.unkDC->unk02 + 1) {
            if (in->unk04.i < 0) {
                if (o->actor.unkDC->unk02 == in->unk1C.i) {
                    next = c->unk170 + 1;
                    done = 1;
                }
            } else if (o->actor.unkDC->unk02 == in->unk04.i + 10) {
                next = c->unk170 + 1;
                done = 1;
            }
        }
        break;
    case 6:
        func_80194CC8(o);
        next = c->unk170 + 1;
        done = 1;
        break;
    case 8:
        if (func_80193FC8(o, c->instr.unk28) == 1 && c->unk196 < 0) {
            next = c->unk170 + 1;
            done = 1;
        }
        break;
    case 9:
        if (func_8019418C(o) == 1) {
            next = c->unk170 + 1;
            done = 1;
        }
        break;
    case 10:
        func_80194D30(o, &in->unk04.v, in->unk1C.i, in->unk28);
        next = c->unk170 + 1;
        done = 1;
        break;
    case 11:
        if (c->unk178 == 0) {
            if (in->unk28 & 0x80) {
                if (D_8029F978.unk2C == &o->actor) {
                    func_801B1344(5);
                }
                func_801490AC(&d, &in->unk04.v, o->actor.unk78[1]);
                d.x *= 0.5;
                d.z *= 0.5;
                D_8029F978.unk58 = d;
            }
            if (in->unk28 & 0x40) {
                if (D_802902D8.unk2C == &o->actor) {
                    func_80173F6C(5);
                }
                func_801490AC(&d, &in->unk04.v, o->actor.unk78[1]);
                D_802902D8.unk58 = d;
                D_802902D8.unk28 |= 0x1002000;
                D_802902D8.unk84.x = 1.570796327f;
            }
        }
        if (c->unk196 != -1 || o->actor.unkDC->unk04 != 0) {
            next = c->unk170 + 1;
            done = 1;
        }
        break;
    case 12:
        func_80194354(o);
        break;
    case 13:
        func_801948C8(o);
        break;
    case 23:
        func_80194754(o);
        if (c->unk178 >= 0xB) {
            if (o->actor.unkDC->unk02 == 8 && o->actor.unkDC->unk04 != 0) {
                next = c->unk170 + 1;
                done = 1;
            } else if (o->actor.unkD4->unk09 != 0 || o->actor.unkD8->unk188 != 0) {
                if (!(in->unk1C.i & 0x4000)) {
                    func_80133998(o, 8, 0, 0, 0.0f);
                } else {
                    next = c->unk170 + 1;
                    done = 1;
                }
            }
        }
        break;
    case 15:
        func_8019321C(o);
        done = 1;
        next = 0;
        break;
    case 16:
        if (c->unk178 == 0 && !(in->unk28 & 0x4000)) {
            func_80133998(o, 3, 0, in->unk1C.i & 0xFF, 0.0f);
        }
        if (c->unk196 == 0 || (c->unk196 < 0 && o->actor.unkDC->unk04 != 0)) {
            func_801982F0(o);
            next = c->unk170;
            done = 1;
        }
        break;
    case 14:
        next = c->unk170 + 1;
        done = 1;
        c->unk164 = in->unk04.i;
        break;
    case 17:
        func_80194548(o);
        break;
    case 18:
        next = in->unk04.i;
        done = 1;
        break;
    case 20:
        if (c->unk173 != 0) {
            done = 1;
            c->unk173--;
            next = in->unk04.i;
        } else {
            done = 1;
            next = step + 1;
        }
        break;
    case 21:
        done = 1;
        next = step + 1;
        c->unk173 = in->unk04.i;
        break;
    case 19:
        break;
    }
    c->unk178++;
    if (c->unk164 > 0) {
        c->unk164--;
    } else if (c->unk164 < 0) {
        c->unk164++;
    }
    if (c->unk196 > 0 && !done) {
        c->unk196--;
        if (c->unk196 == 0) {
            if (!(in->unk28 & 0x8000) || func_80198310(o, in) == 0) {
                done = 1;
                next = step + 1;
                if (in->unk00 == 0x10) {
                    func_801982F0(o);
                    next = c->unk170;
                }
            } else {
                o->ai.unk196 = c->instr.unk02;
            }
        }
    }
    if (done == 1) {
        if (c->unk048 == 1) {
            c->unk170 = c->unk171;
            c->unk16C = c->normal;
            c->unk048 = 0;
            if (in->unk00 != 0x12) {
                next = c->unk170;
            }
        }
        func_80197794(o, next, 0);
        if (D_8029F100 < 4) {
            D_8029F100++;
            func_8019787C(o);
        }
    }
}


void func_801982F0(Unk300 *o) {
    o->ai.unk174 = 0;
    o->ai.unk16C = o->ai.normal;
    o->ai.unk164 = o->ai.instr.unk04.i;
    o->ai.unk170 = o->ai.unk171;
}

/* NMECONDITIONSMET -- is this instruction's condition met?  Returns 1 or 0.
 *
 * Refusals first: a kind-0x12 enemy never takes opcode 15 while
 * D_8029F468.unk1F is 6 or its unk104 is set; opcode 10 is refused for
 * whichever of the ball (flag 0x80) and the player (flag 0x40) the enemy is
 * already attached to; opcode 15 while unk164 is positive; opcode 9 when the
 * target named by flags 0x40 / 0x80 / 0x100 (player, ball, the nearer) is
 * outside the enemy's box; and flag 0x10000 once the animation is two steps
 * past the first frame of its clip.  Then the condition itself, unk2C: the
 * distance (cases 0, 2, 4) or the second distance of func_80148DB0 (1, 3, 5)
 * to the ball, the player or the nearer of the two inside [unk30, unk3C); a
 * line-of-sight style test (6, 7, 8); a frame-count period (8 falling into
 * 9, 10); and so on.
 *
 * What the ROM decided:
 *  - `a` is a variable of its own (addu $s6,$s1,$zero at 0x80198378): the
 *    position, unk78[0] and func_80160E00's first argument go through it
 *    ($s6); the kind, the AI members, unkDC and case 19's position through
 *    `o` ($s1).
 *  - &D_8029F978.unk34 and &D_802902D8.unk34 are written out at every use.
 *    $s4 and $s5 are cse's, not variables: the second box test (0x80198514)
 *    forms the ball's address afresh, being the first use behind a label.
 *    `near` is the Actor; cse writes it as $s5 - 0x34 / $s4 - 0x34.
 *  - `t` is one function-scope float shared by cases 9 and 22 ($f4 in both).
 *    With the conversions written into the comparisons they use $f0
 *    (458/466 LCS).
 *  - case 10 reads a->unk78[0] before in->unk30.
 *  - case 8 has no break: it falls into case 9 (0x8019883C -> 0x80198840).
 *  - the case blocks are in the ROM's order.  Case 20's `return 1` is merged
 *    into case 7's tail and case 21 into the final `return 0`, so their place
 *    in the source is not shown; they are put where their code is.
 *  - case 9's 0.01 is loaded directly behind the remainder's mfhi
 *    (0x80198880); see pass 2a in tools/fixup_asm.py. */
s32 func_80198310(Unk300 *o, Instr *in) {
    Actor *a = &o->actor;
    Actor *near;
    f32 dBall;
    f32 dPlayer;
    f32 dNear;
    f32 hBall;
    f32 hPlayer;
    f32 hNear;
    f32 t;

    if (o->actor.unk20 == 0x12 && in->unk00 == 0xF &&
        (D_8029F468.unk1F == 6 || D_8029F468.unk104 != 0)) {
        return 0;
    }
    if (in->unk00 == 0xA && D_8029F468.unk04 == o && (in->unk28 & 0x80)) {
        return 0;
    }
    if (in->unk00 == 0xA && D_8028FBD8.unk4F0 == &o->actor && (in->unk28 & 0x40)) {
        return 0;
    }
    if (in->unk00 == 0xF && o->ai.unk164 > 0) {
        return 0;
    }
    dBall = func_80148E48(&D_8029F978.unk34, &a->unk34);
    dPlayer = func_80148E48(&D_802902D8.unk34, &a->unk34);
    near = (dBall < dPlayer) ? &D_8029F978 : &D_802902D8;
    dNear = MIN(dBall, dPlayer);
    hBall = func_80148DB0(&D_8029F978.unk34, &a->unk34);
    hPlayer = func_80148DB0(&D_802902D8.unk34, &a->unk34);
    hNear = MIN(hBall, hPlayer);
    if (in->unk00 == 9 && o->ai.unk1AC.size.x > 0.0f) {
        if ((in->unk28 & 0x40) && !func_80148F10(&o->ai.unk1AC, &D_802902D8.unk34)) {
            return 0;
        }
        if ((in->unk28 & 0x80) && !func_80148F10(&o->ai.unk1AC, &D_8029F978.unk34)) {
            return 0;
        }
        if ((in->unk28 & 0x100) && !func_80148F10(&o->ai.unk1AC, &near->unk34)) {
            return 0;
        }
    }
    if (in->unk28 & 0x10000) {
        if (o->actor.unkDC->unk48[o->actor.unkDC->unk02].unk00 + o->actor.unkDC->unk0C * 2 <
            o->actor.unkDC->unk4C) {
            return 0;
        }
    }
    switch (in->unk2C) {
    case 2:
        if (D_8028FBD8.unk4F0 == NULL && D_8028FBD8.unk1E == 0 && in->unk30 <= dPlayer && dPlayer < in->unk3C) {
            return 1;
        }
        break;
    case 3:
        if (D_8028FBD8.unk4F0 == NULL && D_8028FBD8.unk1E == 0 && in->unk30 <= hPlayer && hPlayer < in->unk3C) {
            return 1;
        }
        break;
    case 0:
        if (D_8029F468.unk04 == NULL && D_8029F468.unk00 == 0 && in->unk30 <= dBall && dBall < in->unk3C) {
            return 1;
        }
        break;
    case 1:
        if (D_8029F468.unk04 == NULL && D_8029F468.unk00 == 0 && in->unk30 <= hBall && hBall < in->unk3C) {
            return 1;
        }
        break;
    case 4:
        if ((near == &D_802902D8 && D_8028FBD8.unk4F0 != &o->actor && D_8028FBD8.unk1E == 0) ||
            (near == &D_8029F978 && D_8029F468.unk04 != o && D_8029F468.unk00 == 0)) {
            if (in->unk30 <= dNear && dNear < in->unk3C) {
                return 1;
            }
        }
        break;
    case 5:
        if ((near == &D_802902D8 && D_8028FBD8.unk4F0 != &o->actor && D_8028FBD8.unk1E == 0) ||
            (near == &D_8029F978 && D_8029F468.unk04 != o && D_8029F468.unk00 == 0)) {
            if (in->unk30 <= hNear && hNear < in->unk3C) {
                return 1;
            }
        }
        break;
    case 6:
        if (func_80160E00(a, &D_8029F978, in->unk30) == 1) {
            return 1;
        }
        break;
    case 7:
        if (func_80160E00(a, &D_802902D8, in->unk30) == 1) {
            return 1;
        }
        break;
    case 20:
        return 1;
    case 8:
        if (func_80160E00(a, near, in->unk30) == 1) {
            return 0;
        }
    case 9:
        t = D_802004E0 % (s32)in->unk30;
        if (t < 0.01) {
            return 1;
        }
        break;
    case 10:
        if (a->unk78[0] > in->unk30 && a->unk78[0] < in->unk3C) {
            if (D_802004E0 % in->unk04.i == 0) {
                return 1;
            }
        }
        break;
    case 11:
        return func_8015C4C8();
    case 12:
        return func_8015C4C8() == 0;
    case 13:
        return &o->actor == D_8029F978.unk2C;
    case 14:
        return &o->actor != D_8029F978.unk2C;
    case 15:
        return &o->actor == D_802902D8.unk2C;
    case 16:
        return &o->actor != D_802902D8.unk2C;
    case 17:
        if (dBall == 0.0f) {
            return 1;
        }
        break;
    case 18:
        if (dPlayer == 0.0f) {
            return 1;
        }
        break;
    case 19:
        if (!func_80148F10(&o->ai.unk1AC, &o->actor.unk34)) {
            return 1;
        }
        break;
    case 22:
        t = func_80147000(1000);
        if (t <= in->unk30) {
            return 1;
        }
        break;
    default:
        func_80139D94((s32)"NMECONDITIONSMET");
    case 21:
        break;
    }
    return 0;
}


/* Run the enemy's "conditional" program: the first entry that is not the
 * step already running and whose condition (func_80198310) reports 1 either
 * fires a one-off reaction (flag 0x800: by opcode) or takes over, in which
 * case the interrupted step is remembered in unk171 unless a conditional was
 * already running, the conditional table becomes the running program and the
 * step is loaded.  Returns 1 when a conditional took over.
 *
 * What the ROM decided:
 *  - cases 5 and 6 are two cases with the same body.  The ROM's decision tree
 *    has 6 at its root with 5 and 8 below it; `case 5: case 6:` is one range
 *    node (slti 5 / slti 7) and 99/114.
 *  - func_80193FC8 is passed the instruction's flag word: the word is loaded
 *    into $a1 ahead of the 0x800 test and is still there at the call, and
 *    func_80193FC8 (assembly, code_80191120) tests $a1 & 0x40 in its first
 *    instruction.  func_80194CC8 (C, same file) takes the enemy alone.
 *  - the tail is func_80197794(o, i, 1), open-coded. */
s32 func_80198A58(Unk300 *o) {
    NmeCfg *c = &o->ai;
    s16 i;
    s32 r;

    for (i = 0; i < c->numConditional; i++) {
        if (c->unk16C[c->unk170] != c->conditional[i]) {
            r = func_80198310(o, c->conditional[i]);
            if (r == 1) {
                if (c->conditional[i]->unk28 & 0x800) {
                    switch (c->conditional[i]->unk00) {
                    case 5:
                        func_80194CC8(o);
                        break;
                    case 6:
                        func_80194CC8(o);
                        break;
                    case 8:
                        func_80193FC8(o, c->conditional[i]->unk28);
                        break;
                    }
                } else {
                    if (c->unk048 == 0) {
                        c->unk171 = c->unk170;
                    }
                    c->unk048 = r;
                    c->unk16C = c->conditional;
                    c->unk170 = i;
                    func_80197794(o, i, 1);
                    return 1;
                }
            }
        }
    }
    return 0;
}


/* One enemy's frame.  Nothing runs for an enemy with no program.  A pause
 * (ai.unk194) counts down when positive and, when negative, lasts until the
 * animation finishes; otherwise the conditional program is polled (unless a
 * reaction is latched in unk174 or unk164 is negative) and the current
 * instruction is executed (func_8019787C).  Then, for a live enemy
 * (actor.unk22 == 1), the routine of its kind (actor.unk20, 7..54).
 *
 * The case blocks are in the ROM's block order, which is not the table's;
 * cc1 lays a switch out in source order.  Kinds that share a routine are
 * adjacent labels on one block.  The 0x8010A62C word ahead of the table is
 * the pad of cc1's own `.align 3`. */
void func_80198C20(Unk300 *o) {
    if (o->ai.numNormal != 0) {
        if (o->ai.unk194 > 0) {
            o->ai.unk194--;
        } else if (o->ai.unk194 < 0) {
            if (o->actor.unkDC->unk04 != 0) {
                o->ai.unk194 = 0;
            }
        } else {
            D_8029F100 = 0;
            if (o->ai.unk174 == 0 && o->ai.unk164 >= 0) {
                func_80198A58(o);
            }
            func_8019787C(o);
        }
        if (o->actor.unk22 == 1) {
            switch (o->actor.unk20) {
        case 31:
            func_801A6170(o);
            break;
        case 53:
            func_801A446C(o);
            break;
        case 42:
            func_801A29F0(o);
            break;
        case 15:
            func_801A297C(o);
            break;
        case 40:
            func_801A1558(o);
            break;
        case 41:
            func_801A21B8(o);
            break;
        case 34:
            func_8019A668(o);
            break;
        case 35:
            func_8019E7E8(o);
            break;
        case 36:
            func_8019F0B8(o);
            break;
        case 37:
            func_8019F9F4(o);
            break;
        case 38:
            func_801A0444(o);
            break;
        case 39:
            func_801A44F8(o);
            break;
        case 19:
            func_8019E538(o);
            break;
        case 23:
            func_8019DEE8(o);
            break;
        case 33:
            func_801A40F4(o);
            break;
        case 7:
            func_8019DCE4(o);
            break;
        case 54:
            func_8019DB7C(o);
            break;
        case 30:
            func_8019D58C(o);
            break;
        case 21:
            func_8019D294(o);
            break;
        case 25:
            func_8019C020(o);
            break;
        case 27:
            func_8019B968(o);
            break;
        case 26:
            func_8019E248(o);
            break;
        case 24:
            func_80199008(o);
            break;
        case 12:
            func_8019A2C8(&o->actor);
            break;
        case 18:
            func_8019C52C(o);
            break;
        case 11:
            func_8019A018(o);
            break;
        case 28:
            func_80199A9C(o);
            break;
        case 29:
            func_8019993C(o);
            break;
        case 14:
            func_80199758(o);
            break;
        case 16:
            func_8019A990(o);
            break;
        case 22:
            func_8019B078(o);
            break;
        case 8:
            func_8019B3DC(o);
            break;
        case 9:
            func_8019B7AC(o);
            break;
        case 17:
            func_80199500(o);
            break;
        case 45:
            func_8019B658(o);
            break;
        case 50:
            func_8019BF64(o);
            break;
        case 13:
            func_801992E0(&o->actor);
            break;
        case 20:
            func_801990D4(o);
            break;
        case 10:
            func_80198F60(o);
            break;
            }
        }
    }
}


/* Per-frame sound for one enemy kind.  While its instruction is opcode 1 the
 * positional sound in ai.unk1E4 is started on frame 8 of the step; under any
 * other opcode it is released; and a one-shot is played as the animation
 * passes frame 88.
 *
 * The second test re-reads the opcode from memory and compares it with the
 * register the first read left ($s1) instead of the literal: cse knows that
 * register holds 1 on the path through the call.  An if/else has no second
 * read at all (39 words, 32/42 LCS). */
void func_80198F60(Unk300 *o) {
    if (o->ai.instr.unk00 == 1 && o->ai.unk178 == 8) {
        func_801785E0(&o->ai.unk1E4, 6, 0x3C, &o->actor.unk34, 0x80);
    }
    if (o->ai.instr.unk00 != 1 && o->ai.unk1E4.handle != 0) {
        func_80178704(&o->ai.unk1E4);
    }
    if (func_801A2944(88.0f, &o->actor)) {
        func_80178134(7, &o->actor.unk34, 0x64, 0x64);
    }
}


/* While the enemy's animation is clip 0 and its step timer has passed 25:
 * every tenth frame, a sound and a particle whose upward speed grows with the
 * time over.  The frame count is converted int -> f32 -> f64 for the divide
 * (cvt.s.w, cvt.d.s) and the quotient is narrowed again before the add
 * (add.s), which is the two casts. */
void func_80199008(Unk300 *o) {
    Part *p;

    if (o->actor.unkDC->unk02 == 0 && o->ai.unk178 >= 0x1A && D_802004E0 % 10 == 0) {
        func_80178134(0x54, &o->actor.unk34, 0x3C, 0x80);
        p = func_801A9054(o, 8, 0);
        p->unk60.y += (f32)((f32)(o->ai.unk178 - 0x19) / 2.5);
    }
}


/* A walking enemy, driven by its animation.  Clip 15 (once its unk08 is
 * clear) and clip 6 steer it, the second at twice the turn rate; clip 10
 * halves the horizontal velocity; clip 5 copies unk78[1] to unk84.y.  Touching
 * ground raises dust, a tremor (func_801B9974) and a thud.  Footsteps: clip 15
 * at frames 42 and 60, clip 5 at 25 and 35.
 *
 * `a` is a variable of its own: the ROM copies $s1 to $s0 at the top of the
 * function for the one statement that goes through it (0x7C($s0), 0x88($s0));
 * through `o` those are 0x7C($s1) and the copy is a nop (128/131).  $s0 is
 * free again after that statement and cse puts &o->actor.unk34 in it for the
 * three calls of the landing block. */
void func_801990D4(Unk300 *o) {
    Actor *a = &o->actor;

    if (o->actor.unkDC->unk02 == 0xF && o->actor.unkDC->unk08 == 0) {
        func_8016049C(&o->actor, o->actor.unkD0->unk04, o->actor.unkD0->unk0C);
    }
    if (o->actor.unkDC->unk02 == 6) {
        func_8016049C(&o->actor, o->actor.unkD0->unk04 * 2, o->actor.unkD0->unk0C);
    }
    if (o->actor.unkDC->unk02 == 0xA) {
        o->actor.unk58.x *= 0.5;
        o->actor.unk58.z *= 0.5;
    } else if (o->actor.unkDC->unk02 == 5) {
        a->unk84.y = a->unk78[1];
    }
    if (o->actor.unkD8->unk188 == 1 && o->actor.unkD8->unk189 == 0) {
        func_801B70F8(&o->actor.unk34, 3, 0.0f, 2.0f);
        func_801B9974(&o->actor.unk34, 6, 2000.0f, 500.0f, 1, 2);
        func_80178134(0x36, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 0xF) {
        if (func_80133E24(o, 42.0f)) {
            func_80178134(0x34, &o->actor.unk34, 0x64, 0x80);
        }
        if (func_80133E24(o, 60.0f)) {
            func_80178134(0x35, &o->actor.unk34, 0x64, 0x80);
        }
    }
    if (o->actor.unkDC->unk02 == 5) {
        if (func_80133E24(o, 25.0f)) {
            func_80178134(0x34, &o->actor.unk34, 0x32, 0x80);
        }
        if (func_80133E24(o, 35.0f)) {
            func_80178134(0x35, &o->actor.unk34, 0x32, 0x80);
        }
    }
}


/* A jumping enemy.  Flags above bit 16 are rebuilt every frame: 0x60000 while
 * it is off the ground and throughout clip 12.  Sounds: the take-off on frame
 * 2 of clip 6's step, six footfalls of clip 15 (frames 127 to 157, every
 * six), frame 2 of an opcode-0x17 step, clip 8's landing.  Under opcode 0x17
 * unk84.x climbs by 0.08 a frame; on the ground it is zero, and on the frame
 * of landing there is dust and unk78[0] drops by one.
 *
 * Two variables hold the object, as in func_8019A2C8: the parameter in $s0
 * and a copy in $s1.  cse turns every read through the copy inside the first
 * extended basic block back into the original, so what the ROM shows of the
 * split is the code behind the first label: the AI members, the sound
 * positions and func_801A2944's argument go through $s1, the Actor's own
 * members (unk28, unkD8, unk78, unk84, the dust position, and unkDC in the
 * clip-15 test at 0x80199370) through $s0. */
void func_801992E0(Actor *a) {
    Unk300 *o = (Unk300 *)a;

    a->unk28 &= 0x1FFFF;
    if (a->unkD8->unk188 == 0) {
        a->unk28 |= 0x60000;
    }
    if (a->unkDC->unk02 == 0xC) {
        a->unk28 |= 0x60000;
    } else if (a->unkDC->unk02 == 6 && o->ai.unk178 == 2) {
        func_80178134(0x4D, &o->actor.unk34, 0x64, 0x3C);
    } else if (a->unkDC->unk02 == 0xF) {
        if (func_801A2944(127.0f, &o->actor) || func_801A2944(133.0f, &o->actor) ||
            func_801A2944(139.0f, &o->actor) || func_801A2944(145.0f, &o->actor) ||
            func_801A2944(151.0f, &o->actor) || func_801A2944(157.0f, &o->actor)) {
            func_80178134(0x4C, &o->actor.unk34, 0x32, 0x80);
        }
    }
    if (o->ai.instr.unk00 == 0x17) {
        if (o->ai.unk178 == 2) {
            func_80178134(0x76, &o->actor.unk34, 0x32, 0x80);
        }
        a->unk84.x += 0.08;
    }
    if (a->unkD8->unk188 != 0) {
        a->unk84.x = 0.0f;
        if (a->unkD8->unk189 == 0) {
            if (o->actor.unkDC->unk02 == 8) {
                func_80178134(0x4B, &o->actor.unk34, 0x64, 0x80);
            }
            func_801B70F8(&a->unk34, 3, 0.0f, 2.0f);
            a->unk78[0] -= 1.0f;
        }
    }
}


/* A spitting enemy.  A one-shot on frames 18 and 27 of an opcode-4 step.
 * Under opcode 7 it fires on frame 54 (operand 0) or frame 9 (operand 1): from
 * a point under its collision record's unk7C, a puff, two particles thrown
 * at 5 units sideways and 10..14 up and turned to a random heading, a tremor,
 * a sound and func_801A02A0.
 *
 * `c` is a variable (o + 0xE4 in $s0, with the first test still through `o`:
 * 0xE4($s2), 0x25C($s2)).  The two throws are written out twice; this cc1
 * does not unroll.  func_801B70F8's third parameter is an f32: the 0.0f that
 * goes into vel.z and into func_801A02A0 lives in $f20, and the ROM passes
 * that register (mfc1 $a2,$f20) where an integer 0 would be $zero. */
void func_80199500(Unk300 *o) {
    NmeCfg *c = &o->ai;
    s32 fire = 0;
    Vec3f pos;
    Vec3f vel;

    if (o->ai.instr.unk00 == 4 && (o->ai.unk178 == 0x12 || o->ai.unk178 == 0x1B)) {
        func_80178134(0x33, &o->actor.unk34, 0x64, 0x80);
    }
    if (c->instr.unk00 == 7 && c->instr.unk04.i == 0 && c->unk178 == 0x36) {
        fire = 1;
    }
    if (c->instr.unk00 == 7 && c->instr.unk04.i == 1 && c->unk178 == 9) {
        fire = 1;
    }
    if (fire) {
        pos = o->actor.unkD8->unk7C;
        pos.y -= o->actor.unkD8->unk94 - 2.0f;
        func_801B70F8(&pos, 6, 0.0f, 0.5f);
        vel.x = 5.0f;
        vel.y = func_80147000(5) + 10;
        vel.z = 0.0f;
        func_801490AC(&vel, &vel, func_80147000(6));
        func_801B66D4(2, &pos, &vel, 0, 0);
        vel.x = 5.0f;
        vel.y = func_80147000(5) + 10;
        vel.z = 0.0f;
        func_801490AC(&vel, &vel, func_80147000(6));
        func_801B66D4(2, &pos, &vel, 0, 0);
        func_801B9974(&o->actor.unk34, 6, 800.0f, 600.0f, 1, 0xA);
        func_80178134(0x32, &o->actor.unk34, 0x64, 0x80);
        func_801A02A0(&pos, 0xA, 0.0f, 0.2f);
    }
}


/* Per-frame sounds and steering for one enemy kind.  One-shots as animation
 * clips 5 and 10 pass frames 157 and 191; a positional loop in ai.unk1E4
 * started with clip 11, and afterwards kept running only while the collision
 * record's unk188 is set.  Under opcode 7 with operand unk04 == 1 the enemy is
 * steered (func_8016049C) and its animation's unk0C follows its speed (0.3 of
 * the velocity's length); after 200 frames of that step func_80195D50 is
 * called. */
void func_80199758(Unk300 *o) {
    if (o->actor.unkDC->unk02 == 5 && func_801A2944(157.0f, &o->actor)) {
        func_80178134(0x49, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 0xA && func_801A2944(191.0f, &o->actor)) {
        func_80178134(0x49, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 0xB && o->ai.unk1E4.handle == 0) {
        func_801785E0(&o->ai.unk1E4, 0x4A, 0x64, &o->actor.unk34, 0x80);
    }
    if (o->ai.unk1E4.unk04 != 0) {
        if (o->ai.unk1E4.handle != 0) {
            if (o->actor.unkD8->unk188 == 0) {
                func_80178704(&o->ai.unk1E4);
            }
        } else if (o->actor.unkD8->unk188 != 0) {
            func_801785E0(&o->ai.unk1E4, 0x4A, 0x64, &o->actor.unk34, 0x80);
        }
    }
    if (o->ai.instr.unk00 == 7 && o->ai.instr.unk04.i == 1) {
        func_8016049C(&o->actor, 0.85f, o->actor.unkD0->unk08);
        o->actor.unkDC->unk0C = sqrtf(o->actor.unk58.x * o->actor.unk58.x +
                                      o->actor.unk58.y * o->actor.unk58.y +
                                      o->actor.unk58.z * o->actor.unk58.z) * 0.3;
        if (o->ai.unk178 >= 0xC9) {
            func_80195D50(o);
        }
    }
}


/* Landing.  When the enemy's collision record says it touched ground this
 * frame (unk188 == 1, unk189 == 0): a thud and dust if it was falling faster
 * than 5 units a frame, then a bounce off the ground along its own normalised
 * velocity, scaled by a tenth of the vertical speed.  Either way the 0x01000000
 * flag follows whether the player is standing on it (D_802902D8.unk2C).
 *
 * The -5.0f of both tests is one load into $f20, kept across the calls. */
void func_8019993C(Unk300 *o) {
    Vec3f dir;
    f64 d;

    if (o->actor.unkD8->unk188 == 1 && o->actor.unkD8->unk189 == 0) {
        if (o->actor.unk68 < -5.0f) {
            func_80178134(0x14, &o->actor.unk34, 0x64, 0x80);
        }
        func_80133998(o, 5, 1, 0, 0.0f);
        if (o->actor.unk68 < -5.0f) {
            func_801B70F8(&o->actor.unk34, 4, 0.0f, 2.0f);
        }
        dir = o->actor.unk58;
        func_80149568(&dir);
        d = o->actor.unk58.y * 0.1;
        func_801B10B8(&o->actor, &dir, (d > 0.0) ? d : -d, o->actor.unkD0->unk30);
    }
    if (D_802902D8.unk2C == &o->actor) {
        o->actor.unk28 |= 0x01000000;
    } else {
        o->actor.unk28 &= ~0x01000000;
    }
}


/* A hovering enemy that the ball (D_8029F978) can ride.  A voice at random
 * about once in four of every 64th frame; while the ball sits on it and
 * D_8029F468.unk1F is 1, it sinks by a third of D_801ED680 a frame.
 *
 * With a reaction latched (ai.unk174): steps 2 and 3 run a positional loop and
 * halve the ball's horizontal speed, the other steps fade the loop out; steps
 * 1 to 3 aim it at the ball (yaw, and pitch less 0.3) and turn it there, and
 * under opcode 7 also brake it to 0.6 and push the ball along the line between
 * them, harder as the step goes on (up to 3); step 4 levels it out again,
 * from frame 5, by turning towards its own heading about the vertical.
 * Otherwise the loop fades out, the spin axis (unkAC) wanders by a random
 * twentieth and is renormalised, and a ball resting on it slower than 0.3 is
 * carried round (func_801B2B58).
 *
 * The ball's members are spelled off D_8029F978, the Actor other files
 * declare: the ROM forms &D_8029F978 itself from them (addiu $a0,$s2,-0x34
 * off &unk34 at 0x80199D94, addiu $a0,$s2,-0x2C off &unk2C at 0x80199FF0).
 * The clamp is MIN(3.0f, t), in that operand order (c.lt.s $f6,$f4). */
void func_80199A9C(Unk300 *o) {
    Vec3f d;
    Quat q;
    Quat axis;
    f32 t;

    if ((D_802004E0 & 0x3F) == 0x3F && func_80147000(0x14) < 5) {
        func_80178134(0x19, &o->actor.unk34, 0x64, 0x80);
    }
    if (D_8029F978.unk2C == &o->actor && D_8029F468.unk1F == 1) {
        o->actor.unk58.y -= D_801ED680 / 3.0f;
    }
    if (o->ai.unk174 != 0) {
        if (o->ai.unk170 >= 2 && o->ai.unk170 <= 3) {
            if (o->ai.unk1E4.handle == 0) {
                func_801785E0(&o->ai.unk1E4, 0x1A, 0x64, &o->actor.unk34, 0x80);
            }
            D_8029F978.unk58.x *= 0.5;
            D_8029F978.unk58.z *= 0.5;
        } else if (o->ai.unk1E4.handle != 0) {
            o->ai.unk1E4.unk04 -= 5;
            if (o->ai.unk1E4.unk04 <= 0) {
                func_80178704(&o->ai.unk1E4);
            }
        }
        if (o->ai.unk170 >= 1 && o->ai.unk170 <= 3) {
            d.x = D_8029F978.unk34.x - o->actor.unk34.x;
            d.y = D_8029F978.unk34.y - o->actor.unk34.y;
            d.z = D_8029F978.unk34.z - o->actor.unk34.z;
            o->actor.unk78[1] = func_801496C8(func_80147460(d.x, d.z));
            o->actor.unk78[0] =
                func_801496C8(-func_80147460(d.y, sqrtf(d.x * d.x + d.z * d.z)) - 0.3);
            o->actor.unk78[2] = 0.0f;
            func_8015C350(&q, o->actor.unk78);
            if (o->ai.instr.unk00 == 7) {
                o->actor.unk58.x *= 0.6;
                o->actor.unk58.y *= 0.6;
                o->actor.unk58.z *= 0.6;
                func_80149568(&d);
                t = (f32)o->ai.unk178 * 2.0 / 19.0 + 1.0;
                t = MIN(3.0f, t);
                func_801B10B8(&D_8029F978, &d, -t, 1.0f - t / 6.0f);
                func_80147B10(&o->actor.unk9C, &q, 0.3f, &o->actor.unk9C);
            } else {
                func_80147B10(&o->actor.unk9C, &q, 0.1f, &o->actor.unk9C);
            }
            o->actor.unkAC.w = 0.0f;
        } else if (o->ai.unk170 == 4) {
            o->actor.unkAC.w = 0.0f;
            if (o->ai.unk178 >= 5) {
                d.x = 0.0f;
                d.y = 0.0f;
                d.z = 1.0f;
                func_801499A0(&d, &d, &o->actor.unk9C);
                axis.x = 0.0f;
                axis.y = 1.0f;
                axis.z = 0.0f;
                axis.w = func_80147460(d.x, d.z);
                func_80148C3C(&q, &axis);
                func_80147B10(&o->actor.unk9C, &q, 0.5f, &o->actor.unk9C);
            }
        }
    } else {
        if (o->ai.unk1E4.handle != 0) {
            o->ai.unk1E4.unk04 -= 5;
            if (o->ai.unk1E4.unk04 <= 0) {
                func_80178704(&o->ai.unk1E4);
            }
        }
        d.x = func_80147000(0x15) - 10;
        d.y = func_80147000(0x15) - 10;
        d.z = func_80147000(0x15) - 10;
        func_80149568(&d);
        d.x *= 0.05;
        d.y *= 0.05;
        d.z *= 0.05;
        o->actor.unkAC.x += d.x;
        o->actor.unkAC.y += d.y;
        o->actor.unkAC.z += d.z;
        func_80149568((Vec3f *)&o->actor.unkAC);
        o->actor.unkAC.w = 0.035f;
        if (D_8029F978.unk2C == &o->actor) {
            if (sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x +
                      D_8029F978.unk58.z * D_8029F978.unk58.z) < 0.3) {
                d.x = 0.0f;
                d.y = o->actor.unk30;
                d.z = 0.0f;
                func_801499EC(&d, &d, &o->actor.unkAC);
                func_801B2B58(&D_8029F978, d.x, d.z);
            }
        }
    }
}


/* A stomping enemy.  Bit 8 of its collision record's unk9E is set every frame
 * and cleared again while an opcode-7 (operand 0) step has its animation
 * between frames 10 and 30, when D_802978F4 is also forced to (30, 30, 30).
 * Sounds: one of two at random every third frame of clip 15, one as the
 * animation passes frame 46.  For one animation step starting at frame 24:
 * a sound, a puff under the collision point and two thrown particles, as in
 * func_80199500.
 *
 * The three stores are one chained assignment: they come out z, y, x from the
 * register the 30.0f of the compare is already in.  D_802978F4 is declared as
 * src/code_80180A80.c declares it; src/code_8011C7F0.c reaches the same three
 * words as members 0xC..0x14 of the object at 0x802978E8, and nothing here
 * tells the two apart (three symbolic stores either way). */
void func_8019A018(Unk300 *o) {
    NmeCfg *c = &o->ai;
    Vec3f pos;
    Vec3f vel;

    o->actor.unkD8->unk9E |= 8;
    if (o->actor.unkDC->unk02 == 0xF && D_802004E0 % 3 == 0) {
        func_80178134(func_80147000(2) == 0 ? 9 : 8, &o->actor.unk34, 0x46, 0x80);
    }
    if (c->instr.unk00 == 7 && c->instr.unk04.i == 0) {
        if (o->actor.unkDC->unk4C > 10.0f && o->actor.unkDC->unk4C < 30.0f) {
            D_802978F4.x = D_802978F4.y = D_802978F4.z = 30.0f;
            o->actor.unkD8->unk9E &= ~8;
        }
        if (func_801A2944(46.0f, &o->actor)) {
            func_80178134(0x7B, &o->actor.unk34, 0x64, 0x80);
        }
        if (o->actor.unkDC->unk4C >= 24.0f && o->actor.unkDC->unk4C < o->actor.unkDC->unk0C + 24.0f) {
            func_80178134(0xB, &o->actor.unk34, 0x64, 0x80);
            pos = o->actor.unkD8->unk7C;
            pos.y -= o->actor.unkD8->unk94;
            func_801B70F8(&pos, 4, 2.0f, 2.0f);
            vel.x = 5.0f;
            vel.y = func_80147000(5) + 10;
            vel.z = 0.0f;
            func_801490AC(&vel, &vel, func_80147000(6));
            func_801B66D4(2, &pos, &vel, 0, 0);
            vel.x = 5.0f;
            vel.y = func_80147000(5) + 10;
            vel.z = 0.0f;
            func_801490AC(&vel, &vel, func_80147000(6));
            func_801B66D4(2, &pos, &vel, 0, 0);
        }
    }
}


/* Opcode 0x17, a timed hop, driven by the step timer.  Frame 1: velocity cut
 * to 0.3.  Frame 9: vertical speed from the instruction (unk08).  From frame
 * 9 on, flag 0x200000 is clear until frame 14 and set after; until frame 18
 * the enemy is lifted by a third of D_801ED680 a frame and steered
 * (func_8016049C) by the instruction's unk0C; on frame 35 an animation is
 * started; before 35 it brakes on the ground plane, from 35 on it sinks by 4
 * a frame.
 *
 * What the ROM decided about the spelling:
 *  - The parameter is not the variable the body uses.  It stays in $a0, is
 *    read twice (o + 0xE4 is formed from $a0, ahead of the copy to $s0) and
 *    is still there, never reloaded, as func_8016049C's first argument, while
 *    everything else goes through the copy in $s0.  func_8016049C takes an
 *    Actor *, so the parameter is the Actor and `o` the enemy it opens.
 *    With one variable the call reloads $a0 from $s0 (104/109 LCS).
 *  - `c` is assigned before `o` (addiu $s1,$a0,0xE4 precedes addu $s0,$a0).
 *  - `in` is a variable of its own: a copy of $s1 is made into $a1 at the top
 *    of the function and the one read through it is 0xC($a1).  Without it the
 *    read is 0xC($s1) and the copy is gone (105/109 LCS).
 *  - The timer is read through `o` in the first half (0x25C($s0)) and
 *    through `c` in the second (0x178($s1)). */
void func_8019A2C8(Actor *a) {
    NmeCfg *c = &((Unk300 *)a)->ai;
    Unk300 *o = (Unk300 *)a;
    Instr *in = &c->instr;

    if (o->ai.instr.unk00 == 0x17) {
        if (o->ai.unk178 == 1) {
            o->actor.unk58.x *= 0.3;
            o->actor.unk58.y *= 0.3;
            o->actor.unk58.z *= 0.3;
        }
        if (o->ai.unk178 == 9) {
            o->actor.unk58.y = o->ai.instr.unk04.v.y;
        }
        if (o->ai.unk178 >= 9) {
            if (o->ai.unk178 < 0xE) {
                o->actor.unk28 &= ~0x200000;
            } else {
                o->actor.unk28 |= 0x200000;
            }
            if (c->unk178 < 0x12) {
                o->actor.unk58.y += D_801ED680 / 3.0f;
                func_8016049C(a, in->unk04.v.z, 20.0f);
            } else {
                if (c->unk178 == 0x23) {
                    func_80133998(o, 8, 0, 0, 0.0f);
                }
                if (c->unk178 < 0x23) {
                    o->actor.unk58.x *= 0.2;
                    o->actor.unk58.z *= 0.2;
                    o->actor.unk58.y = 0.0f;
                }
                if (c->unk178 >= 0x23) {
                    o->actor.unk58.y -= 4.0f;
                }
            }
        }
    }
}


/* A hopping enemy, driven by its animation.  A one-shot as clip 5 passes
 * frame 35; on the ground (collision unk188) the horizontal velocity is
 * halved every frame.  When the clip has finished (unk04): clip 5 repeats
 * while the hop counter ai.unk188 lasts and then gives way to clip 10; clip 10
 * launches the hop (clip 7, 8 units a frame upwards, a sound, a steer); and
 * clip 7 ends on landing with clip 8, clip 5 queued behind it, three more
 * hops on the counter and the heading advanced by 1.2 through func_801496C8.
 * The case blocks are in the ROM's order, 5, 10, 7. */
void func_8019A47C(Unk300 *o) {
    if (o->actor.unkDC->unk02 == 5 && func_801A2944(35.0f, &o->actor)) {
        func_80178134(0xDA, &o->actor.unk34, 0x32, 0x76);
    }
    if (o->actor.unkD8->unk188 != 0) {
        o->actor.unk58.x *= 0.5;
        o->actor.unk58.z *= 0.5;
    }
    if (o->actor.unkDC->unk04 != 0) {
        switch (o->actor.unkDC->unk02) {
        case 5:
            if (o->ai.unk188 != 0) {
                o->ai.unk188--;
                func_80133998(o, 5, 0, 0, 0.0f);
            } else {
                func_80133998(o, 0xA, 0, 0, 0.0f);
            }
            break;
        case 10:
            func_80133998(o, 7, 0, 0, 0.0f);
            o->actor.unk58.y = 8.0f;
            func_80178134(0x68, &o->actor.unk34, 0x32, 0x6E);
            func_8016049C(&o->actor, 4.0f, 50.0f);
            break;
        case 7:
            if (o->actor.unkD8->unk188 != 0) {
                func_80133998(o, 8, 0, 0, 0.0f);
                func_80133998(o, 5, 0, 1, 0.0f);
                o->ai.unk188 = 3;
                o->actor.unk84.y = func_801496C8(o->actor.unk84.y + 1.2);
            }
            break;
        }
    }
}


/* A burrowing enemy.  Footstep and voice one-shots by animation clip and
 * frame (the case blocks are in the ROM's order: 15, 9, 5, 12); clip 9 gets
 * its own pair of steering parameters in the behaviour record and every other
 * clip the defaults; clip 12 throws up a particle at a random spot under the
 * enemy from frame 48 on and sets unk70 to 0.96, where the other clips take
 * unk70 from the behaviour record; and clip 5 shakes the screen around the
 * player between frames 83 and 90 unless a shake is already running.
 *
 * The two arms of the steering if/else store the same two members in opposite
 * orders (0x8 then 0xC, 0xC then 0x8); that is the ROM's order in each. */
void func_8019A668(Unk300 *o) {
    Vec3f pos;

    switch (o->actor.unkDC->unk02) {
    case 15:
        if (func_801A2944(1.0f, &o->actor)) {
            func_80178134(0x2E, &o->actor.unk34, 0xA, 0x80);
        } else if (func_801A2944(14.0f, &o->actor)) {
            func_80178134(0x2F, &o->actor.unk34, 0xA, 0x80);
        }
        break;
    case 9:
        if (func_801A2944(28.0f, &o->actor) || func_801A2944(36.0f, &o->actor)) {
            func_80178134(0x2E, &o->actor.unk34, 0xA, 0x80);
        } else if (func_801A2944(32.0f, &o->actor) || func_801A2944(40.0f, &o->actor)) {
            func_80178134(0x2F, &o->actor.unk34, 0xA, 0x80);
        }
        break;
    case 5:
        if (func_801A2944(84.0f, &o->actor)) {
            func_80178134(0x2C, &o->actor.unk34, 0xFF, 0x80);
        }
        break;
    case 12:
        if (func_801A2944(56.0f, &o->actor)) {
            func_80178134(0x2D, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    }
    if (o->actor.unkDC->unk02 == 9) {
        o->actor.unkD0->unk08 = 160.0f;
        o->actor.unkD0->unk0C = 8.0f;
    } else {
        o->actor.unkD0->unk0C = 2.0f;
        o->actor.unkD0->unk08 = 40.0f;
    }
    if (o->actor.unkDC->unk02 == 0xC) {
        if (o->actor.unkDC->unk4C > 48.0f) {
            pos.x = o->actor.unk34.x + func_80147000(5) - 2.0f;
            pos.y = o->actor.unk34.y - o->actor.unk30 + 3.0f;
            pos.z = o->actor.unk34.z + func_80147000(5) - 2.0f;
            func_801B66D4(0, &pos, &D_801ED3C4, 0, 0);
        }
        o->actor.unk70 = 0.96f;
    } else {
        o->actor.unk70 = o->actor.unkD0->unk18;
    }
    if (o->actor.unkDC->unk02 == 5 && o->actor.unkDC->unk4C > 83.0f && o->actor.unkDC->unk4C < 90.0f &&
        D_802AA708.unk00 == 0) {
        func_801B9974(&D_802902D8.unk34, 0x32, 700.0f, 350.0f, 1, 2);
    }
}


/* 0x8010A82C, the last word of the run: 00083C44, linker debris between this
 * object's last literal (func_8019A668's 90.0f) and the next object's
 * "$Revision:" pair.  Not this object's data; it is carried here because the
 * object's .rodata subsegment in glover.yaml runs to that pair. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A82C.s")
