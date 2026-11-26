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
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Only the seven fields func_801982F0 touches are recovered; everything else
 * is padding. unk250 is set to point at the object's own unk130 block. */
typedef struct ObjK {
    /* 0x000 */ u8 unk000[0xE8];
    /* 0x0E8 */ s32 unkE8;
    /* 0x0EC */ u8 unkEC[0x44];
    /* 0x130 */ u8 unk130[0x118];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8 unk24A[6];
    /* 0x250 */ void *unk250;
    /* 0x254 */ u8 unk254;
    /* 0x255 */ u8 unk255;
    /* 0x256 */ u8 unk256[2];
    /* 0x258 */ s32 unk258;
} ObjK;

/* The enemy-AI configuration slot.  D_802994CC is the game's per-slot config
 * array, addressed as D_802994CC[D_801F0198] where D_801F0198 is the slot
 * currently being configured.  The ROM forms the element address with
 * sll1 / addu / sll8 -- i.e. index * (3 * 256) = index * 0x300 -- so the
 * stride is 0x300 and NmeCfg must be exactly 0x300 bytes.  (It is the same
 * 0x300 object as Unk300 but viewed from its +0xE4 field, which is where the
 * array base D_802994CC points; see notes/MAIN1F_CARVE.md "Objects 5 and 7".)
 *
 * Three parallel instruction tables live at +0x4C / +0xC4 / +0xEC, each an
 * array of pointers to freshly allocated instruction records, and their fill
 * counts are three adjacent s16 at +0x166 / +0x168 / +0x16A.
 *
 * Head of the slot (+0x00..+0x48) is the "current instruction" scratch record
 * that func_80197794 copies the selected program step into; it is a 0x48-byte,
 * 4-aligned blob whose first two halfwords (unk00 = opcode, unk02 = operand)
 * are the only members the code names.  The program-pointer table whose entries
 * are copied in is at +0x16C, the live step index is cached at +0x170, a
 * per-step timer/accumulator is cleared at +0x178, and the operand is mirrored
 * to +0x196.  Everything between is still padding. */
typedef struct Instr {
    /* 0x00 */ s16 unk00;  /* opcode              */
    /* 0x02 */ s16 unk02;  /* first operand       */
    /* 0x04 */ s32 w[0x11];
} Instr; /* 0x48, align 4 */
typedef struct NmeCfg {
    /* 0x000 */ Instr instr;
    /* 0x048 */ u8    pad048[0x4C - 0x48];
    /* 0x04C */ void *normal[0x1E];
    /* 0x0C4 */ void *conditional[0xA];
    /* 0x0EC */ void *attack[0x1E];
    /* 0x164 */ u8    pad164[0x2];
    /* 0x166 */ s16   numNormal;
    /* 0x168 */ s16   numConditional;
    /* 0x16A */ s16   numAttack;
    /* 0x16C */ void **unk16C;  /* program-step pointer table          */
    /* 0x170 */ u8    unk170;   /* cached live step index              */
    /* 0x171 */ u8    unk171;
    /* 0x172 */ u8    pad172[0x178 - 0x172];
    /* 0x178 */ s32   unk178;   /* per-step timer, cleared on advance  */
    /* 0x17C */ u8    pad17C[0x196 - 0x17C];
    /* 0x196 */ s16   unk196;   /* mirror of current instr operand     */
    /* 0x198 */ u8    pad198[0x300 - 0x198];
} NmeCfg;

/* The whole 0x300 enemy object, addressed from its base (D_802994CC points at
 * the +0xE4 field of this, which is where NmeCfg begins -- see above).  Only
 * the two members func_80197794 reaches below the NmeCfg window are named: a
 * mode/opcode halfword at +0xE4 (the same halfword as the config's
 * instr.unk00) and a counter at +0x84 it clears when that mode is 0xD. */
typedef struct Unk300 {
    /* 0x000 */ u8  pad000[0x84];
    /* 0x084 */ s32 unk084;
    /* 0x088 */ u8  pad088[0xE4 - 0x88];
    /* 0x0E4 */ s16 unkE4;
    /* 0x0E6 */ u8  pad0E6[0x300 - 0xE6];
} Unk300;

extern NmeCfg D_802994CC[];
/* "Error: too many instructions\n" -- a literal shared by all three of the
 * NMEADD* wrappers, so it is this object's single standalone D_8010A4E8 pool
 * entry (its own #pragma below) and must be referenced as an extern, never
 * respelled as a C literal (that would pool one private copy per function). */
extern u8     D_8010A4E8[];
extern s32    sprintf(void *buf, void *fmt, ...);
/* Parses one AI instruction out of the byte stream into *dest; the wrappers
 * pass their own stream argument straight through (a0 is never touched in the
 * ROM between entry and the call). */
extern void   func_80197360(void *stream, void *dest);
/* Tests one program-step pointer against the object's current state and
 * returns zero while the step is not yet reached; func_80197794 spins over it
 * to skip already-satisfied steps.  Takes the whole object, not the config
 * window, because it inspects fields below +0xE4. */
extern s32    func_80198310(Unk300 *o, void *instr);

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 42, ROM 0xB480..0xB830,
 * declared as a ".rodata, code_80197360" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The pragma below carries the unreferenced 0x24-byte "$Revision:" pair at the
 * head of the run.  Nothing points at it, so rodata migration cannot place it
 * and splat drops it wherever its own ordering falls; it has to lead the
 * file's rodata by hand or every literal in the run lands 0x24 bytes early.
 * Every standalone D_* pragma in this file is an unreferenced or shared pool
 * entry, and they are listed ASCENDING BY RODATA ADDRESS along with the
 * function pragmas -- inside an owned block the order of the units in this .c
 * is the order of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A480.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80197360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A4E8.s")

/* NMEADDNORMAL -- append one parsed instruction to the slot's "normal" table.
 * &slot->normal[n] is formed as s0 + (n*4 + 0x4C): the ROM scales the s16
 * count by 4 and adds the 0x4C array offset BEFORE adding the base, which is
 * exactly the fold of &base->normal[n] (p + (i*4 + K)).  ++numNormal reads the
 * s16 with lhu (only the low 16 bits reach the sh store), stores it back, then
 * sign-extends the same register (sll16/sra16) for the signed >= test.  The
 * overflow message string is this function's own pooled literal. */
void func_801975A8(void *stream) {
    NmeCfg *slot = &D_802994CC[D_801F0198];
    func_80197360(stream, &slot->normal[slot->numNormal]);
    if (++slot->numNormal >= 0x1F) {
        func_80139D70(sprintf(D_8025D578, D_8010A4E8));
        func_80139D94((s32)"NMEADDNORMAL");
    }
}

/* NMEADDCONDITIONAL -- identical shape, table at +0xC4, count at +0x168,
 * capacity 0xB. */
void func_8019764C(void *stream) {
    NmeCfg *slot = &D_802994CC[D_801F0198];
    func_80197360(stream, &slot->conditional[slot->numConditional]);
    if (++slot->numConditional >= 0xB) {
        func_80139D70(sprintf(D_8025D578, D_8010A4E8));
        func_80139D94((s32)"NMEADDCONDITIONAL");
    }
}

/* NMEADDATTACK -- table at +0xEC, count at +0x16A, capacity 0x1F.  Byte-exact
 * as C (41/41) but held as asm: its pooled string "NMEADDATTACK" abuts the
 * 8-byte-aligned .late_rodata jump table jtbl_8010A540, which belongs to the
 * still-asm func_8019787C.  splat migrated the 4 alignment-pad bytes into this
 * function's .rodata chunk; cc1 cannot reproduce them while func_8019787C is
 * asm (no .align 3 is emitted ahead of the table).  Lands together with
 * func_8019787C. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801976F0.s")

/* One zero word at 0x8010A53C: the pad cc1's `.align 3` ahead of
 * func_8019787C's jump table (0x8010A540) produces.  It is nobody's literal,
 * so it is a unit of its own while that function is assembly (a pragma'd .s
 * carries no alignment); it goes when func_8019787C becomes C. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A53C.s")

/* Select and load the enemy's current program step.  arg1 is a starting step
 * index, arg2 a "force" flag.  When the mode halfword at +0xE4 is 0xD the
 * per-object counter at +0x84 is reset.  Unless forced (arg2 != 0) the index
 * walks forward over func_80198310 until it reports a step that is now live
 * (returns nonzero), then the chosen index is cached at +0x170.  The step's
 * 0x48-byte instruction record is copied into the config head by value: both
 * sides are 4-aligned Instr, so cc1 emits the aligned lw/sw word-copy loop (no
 * (src|dst)&3 runtime check and no lwl/lwr path).  The step timer at +0x178 is
 * zeroed and the just-copied operand (instr.unk02) is mirrored to +0x196.
 *
 * `i` is a true s16: arg1 lands in it via the s16 widening of the parameter,
 * and the loop counter is held as a sign-extended halfword, which is why the
 * index feeding c->unk16C[i] is produced with sll16/sra16 rather than a bare
 * register.  The copy is written as a struct assignment, not memcpy, so the
 * record's alignment is carried from the Instr type and the compiler does not
 * fall back to the byte-wise unaligned helper. */
void func_80197794(Unk300 *o, s32 arg1, s32 arg2) {
    NmeCfg *c = (NmeCfg *)&o->unkE4;
    s16 i = arg1;
    if (o->unkE4 == 0xD) {
        o->unk084 = 0;
    }
    if (arg2 == 0) {
        while (func_80198310(o, c->unk16C[i]) == 0) {
            i++;
        }
    }
    c->unk170 = i;
    c->instr = *(Instr *)c->unk16C[i];
    c->unk178 = 0;
    c->unk196 = c->instr.unk02;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019787C.s")

void func_801982F0(ObjK *o) {
    o->unk258 = 0;
    o->unk250 = o->unk130;
    o->unk248 = o->unkE8;
    o->unk254 = o->unk255;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A5A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A5A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A5AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198310.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A620.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A628.s")

/* The same for func_80198C20's jump table at 0x8010A630: one zero word at
 * 0x8010A62C, behind func_80198310's 0.01.  Goes when func_80198C20 is C. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A62C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198C20.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80198F60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199008.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801990D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_801992E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199500.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199758.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019993C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_80199A9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A018.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A2C8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A47C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/func_8019A668.s")

/* 0x8010A82C, the last word of the run: 00083C44, linker debris between this
 * object's last literal (func_8019A668's 90.0f) and the next object's
 * "$Revision:" pair.  Not this object's data; it is carried here because the
 * object's .rodata subsegment in glover.yaml runs to that pair. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80197360/D_8010A82C.s")
