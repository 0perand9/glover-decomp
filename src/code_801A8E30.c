/*
 * code_801A8E30 -- vram 0x801A8E30-0x801AE510, 43 functions, 22240 bytes.
 *
 * Object 9 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 45, ROM 0xC200..0xC568
 * (vram 0x8010B200..0x8010B568; the eight bytes up to the next run's pair
 * are linker fill, a subsegment of their own in glover.yaml).
 * notes/TU_MAP.md's stamp oracle says a file's literals begin at its
 * "$Revision:" pair + 0x24, and 0x8010B224 is referenced by bulletFire --
 * the first rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801A8E30.  FILL -- " . `.ida" at 0x801A8E28.
 *
 * UPPER SEAM 0x801AE510.  FILL -- 8 bytes at 0x801AE508, the words 00000800 00000700. The second
  is "sll $zero, $zero, 28", which writes $zero with a nonzero shift
  amount; cc1 does not emit that. No jr $ra in the pair.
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
 * RODATA IS NOW OWNED.  Run 45 is declared as a ".rodata, code_801A8E30"
 * subsegment in glover.yaml, so this object emits its own pool and a function
 * here writes its floating constants as ORDINARY C LITERALS -- 40.0f, 10.0 --
 * which fixup_asm appends to the function's pool in first-use order with no
 * alignment, exactly as the period assembler did.  Never as an extern and
 * never as a const global: that makes the constant a MEM instead of a
 * CONST_DOUBLE and moves it to a different callee-saved FP register.
 *
 * The functions decompiled before the carve used to name their pooled f32s
 * as externs (D_8010B38C, D_8010B3A8, D_8010B544), each with a standalone
 * pragma to keep its bytes in the run.  They now write the literal -- 1600.0f
 * in bulletCannonEnd, -8.0f in bulletBoulderUpdate, 5.0f in func_801AE2E8 -- and the
 * pool entry falls at the same address by itself.
 *
 * WHAT THE CARVE FIXED, corrected from the pre-carve note in this header.
 * That note said a pooled double "cannot be referenced at all: every one of
 * them sits at an address 4 mod 8 ... 113 distinct pooled doubles and NOT ONE
 * has a label at its own address".  The 113 is right and the conclusion was
 * right, but the diagnosis was half wrong.  Measured over both objects:
 *
 *   - 113 distinct doubles are loaded, each by the lwc1 pair GNU as expands
 *     l.d into on MIPS I (odd register from base+0, even from base+4);
 *   - 57 are 8-aligned, spimdisasm types them correctly, and they DO carry a
 *     label at their own address -- the ROM spells those %lo(D_X) /
 *     %lo(D_X + 0x4), one symbol, and an extern could have named them;
 *   - 56 are 4 mod 8, and only those are unnameable.  From the pair
 *     %lo(X+4) / %lo(X+8) spimdisasm types the 8-aligned word at X as an f64,
 *     swallowing the real double's high word, so nothing lands on the
 *     double's own address.  16 of the still-pragma'd functions load one.
 *
 * The 4-mod-8 alignment is still MATCHING_GUIDE.md's tell that the period
 * ASSEMBLER pooled the value from a plain source literal; so is the complete
 * absence of deduplication: the double 0.5 appears FIVE times in runs 45 and
 * 46 (0x8010B548, 0x8010B558, 0x8010B754, 0x8010B854, 0x8010BA1C), and 77 of
 * the 201 distinct words in the two runs occur more than once.
 * notes/MAIN1F_CARVE.md has the mechanism and the traps.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* THE TWO RECORD TYPES IN THIS OBJECT, and why there are two.
 *
 * Every function between bulletBoltEnd and bulletStingUpdate is reached only
 * through a table of 0xC0-byte per-kind records in .data around 0x801F1168 --
 * none of them is the target of a `jal` anywhere in the ROM.  Slot 0 of that
 * record (offset +0) and slot 1 (offset +4) hold two different handlers, and
 * they do NOT take the same argument type:
 *
 *   slot 0   bulletSnowballEnd rec+0, bulletBoulderEnd rec+1, bulletPre1toothEnd rec+2,
 *            bulletFireballEnd rec+5, bulletCannonEnd rec+6, bulletGball25End rec+7,
 *            bulletMissileEnd rec+8, bulletBoltEnd rec+9, bulletSpiderbombEnd rec+10,
 *            func_801AAB3C rec-9, bulletKlospieEnd rec-2, func_801AACD4 rec-5,
 *            func_801AAD50 rec-16/-10/-4, bulletStingEnd rec-8
 *   slot 1   bulletSnowballUpdate rec+0, bulletBoulderUpdate rec+1, bulletGball22Update rec+4,
 *            bulletFireballUpdate rec+5, bulletGball25Update rec+7, bulletMissileUpdate rec+8,
 *            bulletBoltUpdate rec+9, bulletSpiderbombUpdate rec+10, bulletBombUpdate rec-3,
 *            func_801AC2F4 rec-5, bulletBubble1Update rec-6, bulletBubble2Update rec-7,
 *            bulletStingUpdate rec-8
 *
 * The two slots' handlers disagree about where the position vector is by
 * exactly 8 bytes.  bulletCannonEnd (slot 0) hands arg0+0x34 to func_80178134,
 * which passes it straight to vec3DistSq; vec3DistSq reads +0x0, +0x4
 * and +0x8 off both its arguments, so that IS a Vec3f.  bulletGball25Update (slot 1)
 * hands arg0+0x3C to the same two functions.  Both cannot be the Vec3f of one
 * struct -- and 8 is the size of the list links, which bulletLink puts at
 * +0x00/+0x04 of the record it links into gBullets, whose kind byte
 * bulletGball25Update also reads at +0x161.
 *
 * So: the list node is a Bullet (include/structs.h), the record starting 8
 * bytes in is its Actor, slot 0 takes an Actor * and slot 1 takes a Bullet *.
 * (This file called them Obj and Body before the node's allocation was read:
 * bulletNew asks for 0x184 bytes as "Bullet" and constructs an actor at
 * +8.)  Everything else falls out and cross-checks: node+0x2C (bulletGball25Update,
 * func_801AC2F4) is the actor's +0x24; node+0x40 (func_801AC2F4) is the
 * actor's +0x38, the y of the position; node+0x60/+0x68 (bulletMissileUpdate) are
 * the actor's +0x58/+0x60, the x and z of one 12-byte vector; node+0xDC
 * (bulletGball25Update) is the actor's +0xD4.
 *
 * The codegen cannot distinguish Actor * from Bullet * on its own -- both are
 * pointers and the offsets just shift -- so this is recovered from the table
 * and from vec3DistSq's own body, not from a score. */


/* The registry code_801B4010 owns; func_801AC2F4 walks it. */

/* One colour of the palette at D_801F19C0, 8-byte stride, as
 * code_8014A5C0.c has it: a player's bullet is tinted by entry unk163 + 1. */

/* The particle textures (src/code_801B6370.c), as far as this table needs
 * them: records of 0x10 bytes, whose head is a WidgetSub. */
extern Unk801F1B24 D_801F1B24[];
/* The particle kinds' sprite descriptions (src/code_801B6370.c). */
extern WidgetDesc D_801F1D84[];

/* The kinds' per-frame and on-hit routines, defined below. */
void bulletBoltEnd(Actor *b);
void bulletGball25End(Actor *b);
void bulletMissileEnd(Actor *b);
void bulletCannonEnd(Actor *b);
void bulletPre1toothEnd(Actor *b);
void func_801AAB3C(Actor *b);
void bulletKlospieEnd(Actor *b);
void bulletBoulderEnd(Actor *b);
void bulletFireballEnd(Actor *b);
void bulletSnowballEnd(Actor *b);
void func_801AACD4(Actor *b);
void func_801AAD50(Actor *b);
void bulletSpiderbombEnd(Actor *b);
void bulletStingEnd(Actor *b);
s32 bulletMissileUpdate(Bullet *o);
s32 bulletBoltUpdate(void);
s32 bulletBoulderUpdate(Bullet *o);
s32 bulletFireballUpdate(Bullet *o);
s32 bulletGball25Update(Bullet *self);
s32 bulletGball22Update(Bullet *self);
s32 bulletSnowballUpdate(Bullet *o);
s32 bulletSpiderbombUpdate(Bullet *b);
s32 bulletBombUpdate(Bullet *b);
s32 func_801AC2F4(Bullet *o);
s32 bulletBubble1Update(Bullet *b);
s32 bulletBubble2Update(Bullet *b);
s32 bulletStingUpdate(Bullet *b);

/* THIS OBJECT'S UNINITIALISED GLOBAL: its .bss, the bullet list at
 * [0x8029F210, 0x8029F398) (notes/DATA_HIGH_EXTENTS.md; include/variables.h
 * declares it). */
BulletList gBullets;

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F0280,
 * 0x801F1A88), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout.
 *
 * The bullets' sprite descriptions, which the kinds' KindSpr point at.
 * Eleven: 0x801F0330, the kinds, follows directly. Each names one of the
 * particle textures through a cast (the record's address is what the ROM
 * holds; its head is a WidgetSub). src/code_80191120.c reaches [4] and
 * src/code_8012C5E0.c [10] under names of their own
 * (linker_scripts/hardcoded_syms.txt). */
WidgetDesc D_801F0280[11] = {
    { (WidgetSub *)&D_801F1B24[7], 0, 4, 255, 255, 56, 16, 0, 0 },
    { (WidgetSub *)&D_801F1B24[8], 0, 3, 255, 160, 192, 192, 1, 0 },
    { (WidgetSub *)&D_801F1B24[11], 0, 3, 255, 200, 160, 160, 1, 0 },
    { (WidgetSub *)&D_801F1B24[1], 16, 2, 200, 32, 128, 128, 1, 0 },
    { (WidgetSub *)&D_801F1B24[16], 0, 4, 255, 255, 48, 48, 0, 0 },
    { (WidgetSub *)&D_801F1B24[17], 0, 5, 160, 160, 16, 48, 1, 0 },
    { (WidgetSub *)&D_801F1B24[1], 64, 2, 190, 100, 128, 128, 1, 0 },
    { (WidgetSub *)&D_801F1B24[20], 0, 5, 140, 20, 25, 120, 1, 0 },
    { (WidgetSub *)&D_801F1B24[21], 32, 2, 200, 30, 40, 80, 1, 0 },
    { (WidgetSub *)&D_801F1B24[25], 0, 0, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&D_801F1B24[32], 0, 1, 160, 160, 32, 32, 1, 0 },
};
/* The thirty bullet kinds (see BulletKind above). unk00 is the model's file name
 * where the kind has one (unk10, its skeleton, is loaded from it at run
 * time); bulletBoltUpdate takes no argument and sits in an on-hit slot, so it is
 * converted to the slot's type. Record 29's first sprite is the particle
 * kinds' entry 22 (src/code_801B6370.c's table): the one pointer here out of
 * this object, a raw word in the old blob. This file's own code reaches five
 * members as free-standing names (D_801F0DA0 is [13].unkB0, D_801F0F0C
 * [15].unk9C, D_801F1760 [26].unkB0, D_801F18CE [28].unk9E, D_801F1998
 * [29].unkA8); they are offsets in linker_scripts/hardcoded_syms.txt. */
BulletKind gBulletKinds[30] = {
    /*  0 */ { "", NULL, 2, { 0 }, { { &D_801F0280[1], 255, 128, 0, 0 }, { &D_801F0280[2], 255, 255, 255, 0 } },
             { { 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 11.0f, 8.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             1.0f, 0.04f, 10, 24, 1, 0, 0.01f, 0.0f, 5000, 0, 1, { 0 }, 0x0, 15.0f, 1.0f, 7.0f, 0x11,
             NULL, NULL },
    /*  1 */ { "", NULL, 2, { 0 }, { { &D_801F0280[1], 0, 160, 255, 0 }, { &D_801F0280[2], 255, 255, 255, 0 } },
             { { -1.0f, 8.0f, 1.0f }, { 1.0f, 8.0f, 1.0f }, { -1.0f, 8.0f, -1.0f }, { 1.0f, 8.0f, -1.0f } },
             { { 10.0f, 7.0f, 5.0f }, { -10.0f, 7.0f, 5.0f }, { 10.0f, 7.0f, -5.0f }, { -10.0f, 7.0f, -5.0f } },
             0.5f, 0.02f, 12, 24, 4, 0, 0.01f, 0.0f, 5000, 40, 2, { 0 }, 0x0, 10.0f, 1.0f, 7.0f, 0x12,
             NULL, NULL },
    /*  2 */ { "", NULL, 2, { 0 }, { { &D_801F0280[1], 255, 0, 200, 0 }, { &D_801F0280[2], 255, 255, 255, 0 } },
             { { 0.0f, 0.0f, 12.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 7.0f, 7.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.4f, 0.02f, 10, 24, 1, 0, 0.01f, 10.0f, 100, 0, 4, { 0 }, 0x98, 15.0f, 1.0f, 7.0f, 0x11,
             func_801AAD50, NULL },
    /*  3 */ { "", NULL, 1, { 0 }, { { &D_801F0280[0], 255, 255, 255, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 5.0f }, { 0.0f, 0.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { -7.0f, -4.0f, 0.0f }, { 7.0f, -4.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 2, 0, 0.0f, 0.0f, 6, 0, 0, { 0 }, 0x20000, 30.0f, 1.0f, 7.0f, 0xD,
             NULL, NULL },
    /*  4 */ { "", NULL, 2, { 0 }, { { &D_801F0280[7], 255, 200, 0, 0 }, { &D_801F0280[8], 255, 255, 255, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 3.0f, 0.0f, 16, 0, 16, { 0 }, 0x60000, 50.0f, 1.0f, 5.0f, 0x1,
             NULL, NULL },
    /*  5 */ { "", NULL, 1, { 0 }, { { &D_801F0280[3], 255, 255, 255, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 1.0f, 0.0f, 0, 0, 0, { 0 }, 0x60000, 15.0f, 1.0f, 5.0f, 0x1,
             NULL, NULL },
    /*  6 */ { "", NULL, 2, { 0 }, { { &D_801F0280[7], 255, 180, 0, 0 }, { &D_801F0280[8], 255, 255, 255, 0 } },
             { { 0.0f, -3.0f, 9.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 2.0f, -8.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 3.0f, 0.0f, 16, 0, 16, { 0 }, 0x60000, 15.0f, 1.0f, 5.0f, 0x5,
             NULL, NULL },
    /*  7 */ { "", NULL, 2, { 0 }, { { &D_801F0280[1], 50, 255, 50, 0 }, { &D_801F0280[2], 255, 255, 255, 0 } },
             { { 0.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, -14.0f, 28.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.2f, 0.02f, 10, 24, 1, 0, 0.01f, 10.0f, 70, 0, 2, { 0 }, 0x20000, 5.0f, 1.0f, 7.0f, 0x11,
             NULL, NULL },
    /*  8 */ { "", NULL, 1, { 0 }, { { &D_801F0280[0], 255, 255, 255, 0 }, { &D_801F0280[2], 255, 255, 255, 0 } },
             { { 0.0f, -16.0f, 12.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 22.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 11, 24, 1, 0, 3.0f, 0.0f, 30, 0, 0, { 0 }, 0x60090, 10.0f, 1.0f, 5.0f, 0x1,
             func_801AAD50, NULL },
    /*  9 */ { "", NULL, 1, { 0 }, { { &D_801F0280[4], 255, 255, 255, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 10.0f, 8.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { -7.0f, -14.0f, -12.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 17, 1, 0, 3.0f, 0.0f, 60, 0, 0, { 0 }, 0x20191, 30.0f, 0.95f, 5.0f, 0x2,
             func_801AAB3C, NULL },
    /* 10 */ { "sting.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, -12.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, -8.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 3.0f, 0.0f, 60, 0, 0, { 0 }, 0x60010, 30.0f, 1.0f, 1.0f, 0x1,
             bulletStingEnd, bulletStingUpdate },
    /* 11 */ { "bubble2.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.5f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, -5.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.4f, 0.04f, 24, 24, 1, 0, 5.0f, 10.0f, 250, 0, 2, { 0 }, 0x118, 1.5f, 0.9f, 27.0f, 0x21,
             NULL, bulletBubble2Update },
    /* 12 */ { "bubble1.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.5f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, -5.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.2f, 0.04f, 24, 24, 1, 0, 3.0f, 0.0f, 1000, 0, 0, { 0 }, 0x110, 2.5f, 1.0f, 13.0f, 0x21,
             NULL, bulletBubble1Update },
    /* 13 */ { "", NULL, 1, { 0 }, { { &D_801F0280[5], 255, 255, 255, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, -1.0f, 12.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.1f, 0.1f, 24, 24, 1, 0, 4.0f, 6.0f, 1000, 0, 2, { 0 }, 0x80000C1, 30.0f, 0.95f, 5.0f, 0x6,
             func_801AACD4, func_801AC2F4 },
    /* 14 */ { "cancerclaw.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 2.0f, 0.0f, 0.0f }, { 3.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 1, 24, 2, 0, 4.0f, 0.0f, 1000, 0, 0, { 0 }, 0x60090, 30.0f, 1.0f, 10.0f, 0x45,
             func_801AAD50, NULL },
    /* 15 */ { "bomb.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 8.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 3.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 20.0f, 0.0f, 200, 0, 0, { 0 }, 0x19, 30.0f, 0.98f, 10.0f, 0x42,
             NULL, bulletBombUpdate },
    /* 16 */ { "klospie.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 8.0f, 14.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 17, 1, 0, 2.0f, 0.0f, 200, 0, 0, { 0 }, 0x20099, 30.0f, 0.96f, 20.0f, 0x42,
             bulletKlospieEnd, NULL },
    /* 17 */ { "", NULL, 1, { 0 }, { { &D_801F0280[6], 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 3.0f, 0.0f, 0, 0, 0, { 0 }, 0x0, 15.0f, 0.95f, 5.0f, 0x1,
             NULL, NULL },
    /* 18 */ { "snowball.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 999999.0f, 0.0f, 500, 0, 0, { 0 }, 0x8000139, 50.0f, 1.0f, 17.0f, 0x1,
             bulletSnowballEnd, bulletSnowballUpdate },
    /* 19 */ { "boulder.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 100000.0f, 0.0f, 500, 0, 0, { 0 }, 0x88080139, 50.0f, 1.0f, 17.0f, 0x1,
             bulletBoulderEnd, bulletBoulderUpdate },
    /* 20 */ { "pre1tooth.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 100000.0f, 0.0f, 500, 0, 0, { 0 }, 0xC0199, 50.0f, 1.0f, 17.0f, 0x1,
             bulletPre1toothEnd, NULL },
    /* 21 */ { "", NULL, 1, { 0 }, { { &D_801F0280[9], 255, 255, 255, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 100000.0f, 0.0f, 500, 0, 0, { 0 }, 0x260109, 50.0f, 0.9f, 9.0f, 0x1,
             NULL, NULL },
    /* 22 */ { "gball.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 30.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, -24.0f, 14.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 10.0f, 0.0f, 60, 0, 0, { 0 }, 0x4031, 50.0f, 1.0f, 9.0f, 0x1,
             NULL, bulletGball22Update },
    /* 23 */ { "fireball.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 22.0f, 30.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 8.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 100000.0f, 0.0f, 500, 0, 0, { 0 }, 0x8180139, 50.0f, 1.0f, 25.0f, 0x1,
             bulletFireballEnd, bulletFireballUpdate },
    /* 24 */ { "cannon.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 3.0f, 0.0f, 100, 0, 0, { 0 }, 0x8004199, 50.0f, 1.0f, 12.0f, 0x1,
             bulletCannonEnd, NULL },
    /* 25 */ { "gball.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 10.0f, 95.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 10.0f, 14.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.0f, 0.0f, 24, 24, 1, 0, 10.0f, 0.0f, 60, 0, 0, { 0 }, 0x1004039, 50.0f, 1.0f, 36.0f, 0x1,
             bulletGball25End, bulletGball25Update },
    /* 26 */ { "missile.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 4.0f, 0.0f, 100.0f }, { 5.0f, 0.0f, 100.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.6f, 0.02f, 12, 24, 2, 0, 0.0001f, 0.0f, 80, 0, 2, { 0 }, 0x20080, 50.0f, 1.0f, 46.0f, 0x41,
             bulletMissileEnd, bulletMissileUpdate },
    /* 27 */ { "bolt.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, -20.0f, 80.0f }, { 0.0f, -20.0f, 80.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, 30.0f, 20.0f }, { 0.0f, 30.0f, 20.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             2.0f, 0.05f, 24, 24, 2, 0, 10.0f, 0.0f, 40, 0, 2, { 0 }, 0x20000, 90.0f, 1.0f, 36.0f, 0x1,
             bulletBoltEnd, (s32 (*)(Bullet *))bulletBoltUpdate },
    /* 28 */ { "spiderbomb.ndo", NULL, 0, { 0 }, { { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } },
             { { 0.0f, -8.0f, 0.0f }, { -18.0f, -8.0f, 0.0f }, { 18.0f, -8.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, -8.0f, 0.0f }, { 0.0f, -8.0f, 0.0f }, { 0.0f, -8.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             0.5f, 0.01f, 24, 24, 3, 0, 20.0f, 0.0f, 400, -50, 2, { 0 }, 0x11, 30.0f, 0.98f, 30.0f, 0x22,
             bulletSpiderbombEnd, bulletSpiderbombUpdate },
    /* 29 */ { "", NULL, 1, { 0 }, { { &D_801F1D84[22], 255, 0, 0, 0 }, { NULL, 255, 255, 255, 0 } },
             { { 0.0f, 0.0f, 15.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             { { 0.0f, -0.5f, -4.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
             8.0f, 0.8f, 24, 24, 1, 0, 0.01f, 10.0f, 400, 500, 4, { 0 }, 0x18, 15.0f, 1.0f, 2.0f, 0x21,
             NULL, NULL },
};
/* The bullet range check's scale (bulletFindTarget) and its partner, which
 * src/code_80165340.c reads as a name of its own; the damage a hit does
 * (bulletHit, gloverAddEffectTime). include/variables.h declares D_801F19B0. */
s16 D_801F19B0 = 10;
s16 D_801F19B2 = 4;
s32 gEffectTime = 600;
/* include/variables.h declares both. */
s32 D_801F19B8 = 0;
s32 D_801F19BC = 0;
/* The palette, two colours an entry; a player's bullet is tinted by entry
 * unk163 + 1. Seventeen by extent. The fourth byte of each colour is 0xFF in
 * every entry: an alpha, which the shared Rgb (include/structs.h) carries as
 * padding. */
Rgb D_801F19C0[17] = {
    { 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0xDC, 0x00, 0xFF },
    { 0xFF, 0x00, 0xC8, 0xFF, 0xFF, 0xC8, 0xDC, 0xFF },
    { 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xC8, 0xDC, 0xFF },
    { 0x28, 0xFF, 0x28, 0xFF, 0xFF, 0xC8, 0xDC, 0xFF },
    { 0xFF, 0x64, 0x64, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
    { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
    { 0x20, 0x20, 0x20, 0xFF, 0x40, 0x40, 0x80, 0xFF },
    { 0xFF, 0x00, 0xC8, 0xFF, 0xFF, 0x80, 0x00, 0xFF },
    { 0x80, 0x80, 0x80, 0xFF, 0xFF, 0xFF, 0xC8, 0xFF },
    { 0xFF, 0xC8, 0x00, 0xFF, 0xFF, 0xDC, 0x80, 0xFF },
    { 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0xFF, 0xFF },
    { 0x32, 0xFF, 0x32, 0xFF, 0xA0, 0xFF, 0xFF, 0xFF },
    { 0xE6, 0x00, 0x00, 0xFF, 0xFF, 0x20, 0x20, 0xFF },
    { 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x64, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
};
/* UNKNOWN. Four zero bytes nothing in the ROM references. Defined as bytes
 * because D_801F1A4C's address depends on them; the type is not known. */
u8 D_801F1A48[4] = { 0, 0, 0, 0 };
/* Tuning words, each read by one function: bulletSetup (1A4C),
 * bulletStingEnd (1A50, 1A54), bulletSpiderbombUpdate (1A58..1A60), bulletBombUpdate
 * (1A64..1A74; src/code_8011C7F0.c and src/code_80191120.c read 1A6C too,
 * and include/variables.h declares it), func_801AC2F4 (1A78), bulletBubble1Update
 * (1A7C), bulletBubble2Update (1A80, 1A84). */
f32 D_801F1A4C = 6.0f;
f32 D_801F1A50 = 50.0f;
f32 D_801F1A54 = 100.0f;
f32 D_801F1A58 = 4.0f;
f32 D_801F1A5C = 10.0f;
f32 D_801F1A60 = 2.0f;
f32 D_801F1A64 = 2000.0f;
f32 D_801F1A68 = 40.0f;
f32 D_801F1A6C = 100.0f;
f32 D_801F1A70 = 100.0f;
f32 D_801F1A74 = 30.0f;
f32 D_801F1A78 = 0.0f;
f32 D_801F1A7C = 0.2777778f;
f32 D_801F1A80 = 0.08f;
f32 D_801F1A84 = 0.75f;

extern f32 D_801F1998;

void func_801B7344(Vec3f *arg0, s32 arg1, f32 arg2);
void func_801B7494(Vec3f *arg0, s32 arg1, f32 arg2);
void func_801B7764(Vec3f *arg0, s32 arg1, s32 arg2);
s32 func_801B5F74(Actor *arg0, NodeJ *arg1, s32 arg2);
void func_8018D39C(s32 arg0);
void func_8018C700(s16 arg0, s32 arg1);
void func_8018E260(s32 arg0);
void func_8018DF4C(void);
void func_8018DFAC(Vec3f *pos, s16 arg1, s16 arg2);
f32 sqrtf(f32 x);

/* arg3 is an f32, and o32 puts the fourth argument in $a3 as a word, which is
 * why the ROM materialises the constant with lui (plus ori when the low half
 * is non-zero) instead of loading it from a pool. Getting the prototype lost
 * makes cc1 pass a double instead: two swc1 to the stack and a pooled
 * constant, 0/11. */
void func_801B70F8(Vec3f *arg0, s32 arg1, f32 arg2, f32 arg3);
void func_801B10B8(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);

void bulletMissileEnd(Actor *b);
void bulletFindTarget(Bullet *b, Vec3f *pos);
void bulletHit(Bullet *b, Actor *t);
/* Still assembly (code_8015C350.c); code_80139D70.c hands it the three
 * actors. */
void func_8015D020(Actor *a);
void nmeAddEffectTime(Actor *arg0, s16 arg1, s16 arg2);
void gloverAddEffectTime(s16 arg0);
void func_801B0DDC(void);
void func_801AEC14(void);
extern s16 D_801F18CE;
f32 atan2Table(f32 y, f32 x);
void func_801C0D40(s32 arg0, f32 arg1);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
extern Src *D_80297910;

/* Same forced chained assignment as func_801A6820; see the note there. */
void bulletListInit(void) {
    gBullets.sentinel.prev = gBullets.sentinel.next = &gBullets.sentinel;
    gBullets.count = 0;
}

/* Appends ahead of the tail and then bumps one of two per-kind tallies. The
 * two equality tests per arm are both evaluated -- cc1's simple_operand_p
 * turns the "||" into a non-short-circuit TRUTH_OR, which is where the pair of
 * xori/sltiu/or comes from.
 *
 * Declared non-static __inline because bulletMissileEnd has this whole body
 * open-coded, link stores and both tallies, and the out-of-line copy still has
 * to exist at 0x801A8E54 for the rest of the game to call.  Same construct and
 * same reason as func_80189040 in src/code_80188F90.c. */
__inline void bulletLink(Bullet *n) {
    Bullet *tail = gBullets.sentinel.prev;

    n->next = tail;
    n->prev = tail->prev;
    tail->prev->next = n;
    tail->prev = n;
    gBullets.count++;
    if (n->kind == 0xB || n->kind == 0x19) {
        D_801F19B8++;
    } else if (n->kind == 0xC || n->kind == 0x1C) {
        D_801F19BC++;
    }
}

/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 45, ROM
 * 0xC200..0xC570): the unreferenced 0x24-byte "$Revision:" pair every source
 * file in this ROM emits, written as the two `#ident` lines it came from.
 * cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata:
 * within an owned block the order of the units in this .c IS the order of
 * the bytes. Until this was done the pair was a GLOBAL_ASM pragma for
 * D_8010B200. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Unlinks a node from the gBullets registry: the exact inverse of the inline
 * append bulletLink above, built from the same two-tally kind test.  The
 * leading "n->prev != NULL" guard is the ROM's `lw $v0,0($a0); beqz` -- a node
 * already unlinked has prev cleared (this function clears it at the end), so
 * the guard skips the whole body for one.
 *
 * Why the byte-correct spelling:
 *   - The kind decrements are character-for-character the same construct as
 *     bulletLink's increments: cc1's simple_operand_p turns the "||" into a
 *     non-short-circuit TRUTH_OR, so both equality tests are evaluated and the
 *     second xori rides in the delay slot of the first arm's branch.
 *   - gBullets.count-- is a struct member read-modify-write, so cc1
 *     materialises the address once (`la $a0,%lo(D_8029F394)`) and does lw/sw
 *     off it -- the "two or more refs to one member address" row of the
 *     addressing table.  A bare scalar would emit lui/%hi twice.
 *   - The loop bound gBulletKinds[n->kind].count is re-read every iteration
 *     (the ROM reloads n, re-reads kind, recomputes the kind*0xC0 index and
 *     the lh each pass), which is a `for (i=0; i<...count; i++)` with the count
 *     expression in the condition, not hoisted.
 *   - jfree takes &n, which is what forces the parameter to the stack
 *     slot at 0x28($sp) -- the `sw $a0,0x28($sp)` in the opening beqz's delay
 *     slot and every later `lw ...,0x28($sp)` reload.
 *   - n->prev = NULL is the `sw $zero,0x0($v0)` reorg pulls into the final
 *     jal's delay slot. */
void bulletFree(Bullet *n) {
    s32 i;

    if (n->prev != NULL) {
        if (n->kind == 0xB || n->kind == 0x19) {
            D_801F19B8--;
        } else if (n->kind == 0xC || n->kind == 0x1C) {
            D_801F19BC--;
        }
        n->next->prev = n->prev;
        n->prev->next = n->next;
        gBullets.count--;
        for (i = 0; i < gBulletKinds[n->kind].count; i++) {
            func_8014ACB4(&n->sub[i]);
        }
        func_80178704(&n->sfx);
        func_801625F0(&n->act, -1);
        n->prev = NULL;
        jfree(&n);
    }
}

/* Fires bullets of one kind from src and returns the last one made.  A kind
 * carries up to four muzzles: unk28[] the velocities, unk58[] the offsets,
 * unk92 how many.  An enemy (an actor whose unkD4->unk02 names one) fires
 * all of them at once in mode 2 (ai.unk1A4), otherwise the one ai.unk1A5
 * counts, which mode 1 steps round the kind's unk92; anything else fires the
 * first, or every one when the kind is 1.  The second flag word, unkB4, says
 * how velocity and position are made: 2 turns the velocity by the actor's
 * heading, 1 by its orientation, 4 scatters it, 8 adds the actor's own; 0x40
 * puts the bullet on one of the actor's collision spheres (the offset's x is
 * the sphere's number) instead of scaling the offset by the actor's size.
 * arg2 puts the muzzle flash, bulletFlash, on the first bullet.  The append
 * at the end is bulletLink inlined.
 *
 * What the ROM decided:
 *  - `cur` is read ahead of the mode test: lbu 0x289 at 0x801A90E4 stands in
 *    front of lbu 0x288 and the branch on it, and the value is extended
 *    there too (andi, in the branch's slot).  With `first = ...unk1A5` in
 *    the else arm the load is behind the branch (370 of 405, LCS).
 *  - the count in the first block is gBulletKinds[kind].shots and not
 *    k->unk92: the ROM indexes the symbol by kind * 0xC0 (0x801A9100,
 *    0x801A9154), and where kind is known to be 1 cse folds the whole
 *    address to 0x801F0482 (k->unk92: 364 of 405, LCS).
 *  - `first = 0;` is written in both arms of the last else-if.  One
 *    statement ahead of an if/else on the count leaves a one-insn arm, and
 *    jump.c then loads the 1 ahead of the test and drops the else
 *    (jump.c:699; 382 of 405, LCS); the ROM keeps both arms and has the
 *    zero in the test's delay slot, which is reorg merging the two copies.
 *  - the sphere is `(unk058 + n)->unk00`: the ROM adds the base to the scaled
 *    index (addu $v0,$v0,$a0 at 0x801A9360); `unk058[n].unk00` adds them the
 *    other way round and takes other registers (399/405).
 *  - bulletFindTarget is handed the actor's position as a second argument
 *    (addiu $a1,$s1,0x34 at 0x801A951C), as it is by bulletUpdateAll; it does
 *    not read it. */
Bullet *bulletFire(Actor *src, s16 kind, s16 arg2) {
    Vec3f off;
    BulletKind *k = &gBulletKinds[kind];
    Bullet *b;
    s32 first;
    s32 count;
    s32 i;
    s32 cur;

    if (src->unkD4 != NULL && src->unkD4->unk02 != -1) {
        cur = gNmes[src->unkD4->unk02].ai.shotIndex;
        if (gNmes[src->unkD4->unk02].ai.shotMode == 2) {
            count = gBulletKinds[kind].shots;
            first = 0;
        } else {
            first = cur;
            count = first + 1;
            if (gNmes[src->unkD4->unk02].ai.shotMode == 1) {
                gNmes[src->unkD4->unk02].ai.shotIndex++;
                if (gNmes[src->unkD4->unk02].ai.shotIndex >= gBulletKinds[kind].shots) {
                    gNmes[src->unkD4->unk02].ai.shotIndex = 0;
                }
            }
        }
    } else if (kind == 1) {
        first = 0;
        count = gBulletKinds[kind].shots;
    } else {
        first = 0;
        count = 1;
    }
    for (i = first; i < count; i++) {
        b = bulletNew(kind);
        b->act.unk2C = src;
        if (src == &gPlayerActor) {
            b->effect = gPlayerStats[23];
            b->unk163 = gPlayerStats[24];
            gPlayerStats[23] = 0xF;
            b->unk15E = gPlayer.unk556;
        } else {
            b->effect = 0xF;
        }
        if (k->fireFlags & 2) {
            vec3RotateY(&b->act.unk58, &k->vel[i], src->unk78.y);
        } else if (k->fireFlags & 1) {
            vec3RotateQuat(&b->act.unk58, &k->vel[i], &src->unk9C);
        } else {
            b->act.unk58 = k->vel[i];
        }
        if (k->fireFlags & 4) {
            b->act.unk58.x += (randInt(11) - 5) / 20.0f;
            b->act.unk58.y += (randInt(11) - 5) / 20.0f;
            b->act.unk58.z += (randInt(11) - 5) / 20.0f;
        }
        if (k->fireFlags & 0x40) {
            off.x = 0.0f;
            off.y = 0.0f;
            off.z = k->offset[i].z;
            vec3RotateQuat(&off, &off, &src->unk9C);
            b->act.unk34 = (src->unkD8->unk058 + (s32)k->offset[i].x)->unk00;
            b->act.unk34.x += off.x;
            b->act.unk34.y += off.y;
            b->act.unk34.z += off.z;
        } else {
            if (src == &gPlayerActor && gPlayerActor.unkD4->unk04 == 0x2A) {
                off.x = 0.0f;
                off.y = 2.0f;
                off.z = 8.0f;
                vec3RotateQuat(&off, &off, &src->unk9C);
            } else {
                vec3RotateQuat(&off, &k->offset[i], &src->unk9C);
            }
            off.x *= src->unkBC.x / 0.05;
            off.y *= src->unkBC.x / 0.05;
            off.z *= src->unkBC.x / 0.05;
            b->act.unk34.x = src->unk34.x + off.x;
            b->act.unk34.y = src->unk34.y + off.y;
            b->act.unk34.z = src->unk34.z + off.z;
        }
        b->act.unk34.x += b->act.unk58.x;
        b->act.unk34.y += b->act.unk58.y;
        b->act.unk34.z += b->act.unk58.z;
        if (k->fireFlags & 8) {
            b->act.unk58.x += src->unk58.x;
            b->act.unk58.y += src->unk58.y;
            b->act.unk58.z += src->unk58.z;
        }
        bulletSetup(b, src, i);
        bulletFindTarget(b, &src->unk34);
        if (src == &gPlayerActor && b->unk163 != 0xF) {
            b->sub[0].unk1D = D_801F19C0[b->unk163 + 1].r;
            b->sub[0].unk1E = D_801F19C0[b->unk163 + 1].g;
            b->sub[0].unk1F = D_801F19C0[b->unk163 + 1].b;
        }
        if (arg2 != 0 && i == first) {
            bulletFlash(&b->act.unk34);
        }
        bulletLink(b);
    }
    return b;
}


/* The object at 0x801EFE48: 0x168 bytes of mixed words up to the next thing
 * anything names (0x801EFFB0), opening with a float.  Only that float is read
 * here, and as a member: bulletSetup forms the address once and loads
 * through it three times (lui/addiu at 0x801A9B28, lwc1 0x0($v0) x3), where a
 * scalar of its own is loaded by name each time. */
typedef struct Unk801EFE48 {
    /* 0x000 */ f32 unk00;
    /* 0x004 */ u8  unk04[0x164];
} Unk801EFE48; /* 0x168 */

extern Unk801EFE48 D_801EFE48;
/* The behaviour records code_80191120.c indexes; an enemy's kind picks one.
 * Kinds 0x16 and 0x19 take a copy of the first. */
extern f32 D_801F1760;

/* Dresses a new bullet.  A kind with no sprites (count 0) is a model: it
 * gets the kind's skeleton and whatever its kind needs -- size and
 * orientation from the actor that fired it (src), a spin (unkAC), a
 * behaviour record, a sound -- and the two flags 0x14000.  A kind with
 * sprites gets each one bound to the kind's animation and colour, centred on
 * its picture, placed on the bullet and chained behind the one before.
 * BulletKind 0x1A also throws three kind-4 bullets of its own, which is the one
 * place this calls itself.
 *
 * The case order is the ROM's block order, which is the source's (0x1A
 * first, 0x15 last); 0x19 falls into 0x16, 0x1C into 0xF and 0x12 into 0x13,
 * each of which then asks which of the two it is.
 *
 * What the ROM decided:
 *  - where one float goes to several members, the stores are separate
 *    statements when the ROM stores x, y, z and reloads the base in between
 *    (cases 0x17, 0x13, 0x15, 0xB's unkD0), and a chain when it stores in
 *    reverse through one base: `unk0C = unk08 = 1000.0f` (0x801A9C94).
 *  - case 0x16's scale goes through `s`: one computation, three stores in
 *    x, y, z order.
 *  - cases 0x17 and 0x13 end in the same four statements, written in both;
 *    jump2 merges them from the quaternion copy on (0x801AA318), which is
 *    why 0.43f is in the pool once and 14.0f twice.  Likewise the last
 *    store of cases 0xF and 0x15 (0x801AA3D4).
 *  - case 0x1B sets unkD0->unk1C twice, either side of the spin.
 *  - arg2 is only read by case 0xE (0x801A9EE8), which turns the bullet
 *    half round when it is 0. */
void bulletSetup(Bullet *b, Actor *src, s16 arg2) {
    Vec3f d;
    Quat q;
    Quat r;
    Bullet *o;
    s32 i;
    f32 s;

    if (gBulletKinds[b->kind].count == 0) {
        b->act.unkC8 = gBulletKinds[b->kind].model;
        switch (b->kind) {
        case 0x1A:
            func_801785E0(&b->sfx, 0x24, 0x46, &b->act.unk34, 100);
            b->act.unkBC = src->unkBC;
            b->act.unkBC.x *= 4.0f;
            b->act.unkBC.y *= 4.0f;
            b->act.unkBC.z *= 4.0f;
            vecXZSub(&d, &gPlayerActor.unk34, &b->act.unk34);
            if (randInt(0x18) < (gNmes[0].actor.unkD4->unk00 - 1) * 3) {
                b->act.unk58.y = -2.0f;
                if (d.x > 0.0f) {
                    d.x += 400.0f;
                } else {
                    d.x -= 400.0f;
                }
                b->age = -1;
            }
            vecXZNormalize(&d);
            D_801ED3E0.w = angleWrap(atan2Table(d.x, d.z));
            axisAngleToQuat(&b->act.unk9C, &D_801ED3E0);
            D_801ED3E0.w = angleWrap(D_801ED3E0.w + 3.141592654);
            vec3RotateY(&b->act.unk58, &b->act.unk58, D_801ED3E0.w);
            b->act.unk30 = D_801F1760;
            b->act.unkAC.xyz.x = d.x;
            b->act.unkAC.xyz.y = 0.0f;
            b->act.unkAC.xyz.z = d.z;
            b->act.unkAC.w = 0.2f;
            b->act.unkD0->unk1C = 1.0f;
            for (i = 0; i < 3; i++) {
                o = bulletNew(4);
                o->act.unk34 = b->act.unk34;
                o->act.unk58 = b->act.unk58;
                o->act.unk58.x += randInt(21) - 10;
                o->act.unk58.y += randInt(21) - 10;
                bulletSetup(o, 0, 0);
                bulletLink(o);
                o->sub[0].unk24.desc.unk08 = randInt(0x100) + 0x138;
                o->sub[0].unk24.desc.unk0A = randInt(0x38) + 0x164;
                o->sub[1].unk24.desc.unk08 = randInt(0x100) + 0x138;
                o->sub[1].unk24.desc.unk0A = randInt(0x38) + 0x164;
                o->act.unk28 = o->act.unk28 & ~0x20000;
            }
            break;
        case 0x1B:
            b->act.unkBC = src->unkBC;
            b->act.unkBC.x *= D_801F1A4C;
            b->act.unkBC.y *= D_801F1A4C;
            b->act.unkBC.z *= D_801F1A4C;
            vecXZSub(&d, &b->act.unk34, &gPlayerActor.unk34);
            vecXZNormalize(&d);
            D_801ED3E0.w = angleWrap(atan2Table(d.x, d.z));
            axisAngleToQuat(&b->act.unk9C, &D_801ED3E0);
            b->act.unkD0->unk1C = 1.0f;
            b->act.unkAC.xyz.x = d.x;
            b->act.unkAC.xyz.y = 0.0f;
            b->act.unkAC.xyz.z = d.z;
            b->act.unkAC.w = 1.0f;
            b->act.unkD0->unk1C = 1.0f;
            break;
        case 0x18:
            b->act.unkBC.x = D_801EFE48.unk00;
            b->act.unkBC.y = D_801EFE48.unk00;
            b->act.unkBC.z = D_801EFE48.unk00;
            func_80162B60(&b->act);
            b->act.unk9C = D_801ED3D0;
            b->act.unkAC.w = 2.0f;
            b->act.unkD0->unk1C = D_801ED8F0[0].unk1C;
            break;
        case 0x19:
            func_80178134(0x1B, &b->act.unk34, 0x50, randInt(0x18) + 0x74);
        case 0x16:
            s = b->act.unkD8->unk058[0].unk18 * 0.05 / 9.0;
            b->act.unkBC.x = s;
            b->act.unkBC.y = s;
            b->act.unkBC.z = s;
            func_80162B60(&b->act);
            b->act.unkAC.w = 2.0f;
            axisAngleToQuat(&b->act.unk9C, &b->act.unkAC);
            b->act.unk20 = 2;
            b->act.unkAC.w = 1.0f;
            *b->act.unkD0 = D_801ED8F0[0];
            if (b->kind == 0x16) {
                b->act.unk70 = b->act.unkD0->unk18;
            } else {
                b->act.unkD0->unk0C = b->act.unkD0->unk08 = 1000.0f;
            }
            break;
        case 0x10:
            b->act.unk9C = src->unk9C;
            b->act.unkBC = src->unkBC;
            break;
        case 0x1C:
            b->act.unk58.y += (f32)randInt(0x18) / 3.0;
            b->act.unkD4->unk00 = 2;
            b->age = randInt(8) * 3;
            vecXZSub(&d, &b->act.unk34, &gPlayerActor.unk34);
            vecXZNormalize(&d);
            D_801ED3E0.w = angleWrap(atan2Table(d.x, d.z) + 1.570796327);
            axisAngleToQuat(&b->act.unk9C, &D_801ED3E0);
        case 0xF:
            func_80142700(&b->act, 4);
            func_80133900(&b->act);
            if (b->kind == 0xF) {
                func_80133998(&b->act, 0, 1, 0, 0.0f);
                b->act.unk9C = src->unk9C;
            } else {
                b->act.unkDC->unk4C = 1.0f;
            }
            b->act.unkD0->unk20 = 0.7f;
            b->act.unkBC = src->unkBC;
            b->act.unkBC.x *= 4.0f;
            b->act.unkBC.y *= 4.0f;
            b->act.unkBC.z *= 4.0f;
            break;
        case 0xA:
            b->act.unk9C = src->unk9C;
            b->act.unkD0->unk20 = 0.0f;
            b->act.unkBC = src->unkBC;
            break;
        case 0xE:
            b->act.unk9C = src->unk9C;
            b->act.unkD0->unk20 = 0.0f;
            b->act.unkBC = src->unkBC;
            if (arg2 == 0) {
                q.xyz.x = 0.0f;
                q.xyz.y = 0.0f;
                q.xyz.z = 1.0f;
                q.w = 3.1415927f;
                axisAngleToQuat(&r, &q);
                quatMul(&q, &b->act.unk9C, &r);
                b->act.unk9C = q;
            }
            break;
        case 0xB:
            b->act.unkD4->unk00 = 3;
            b->act.unkD0->unk20 = 1.0f;
            b->act.unkD0->unk30 = 0.3f;
            b->act.unkD0->unk34 = 3.0f;
            b->act.unkD0->unk38 = 0.01f;
            b->act.unkD0->unk3C = -40.0f;
            b->act.unkD0->unk40 = 0.95f;
            b->act.unkBC = src->unkBC;
            b->act.unkBC.x *= 0.3;
            b->act.unkBC.y *= 0.3;
            b->act.unkBC.z *= 0.3;
            b->act.unk9C = D_801ED3D0;
            func_801B10B8(&b->act, &D_801ED3E0.xyz, 0.1f, b->act.unkD0->unk30);
            b->act.unkD8->unk058[0].unk18 = b->act.unkD8->unk058[0].unk1C / 8.0f;
            b->act.unkD0->unk4C = 0.5f;
            b->act.unkCC->unk0C = 0;
            b->act.unkCC->unk0D = 0xB4;
            b->act.unkD0->unk1C = 1.0f;
            b->act.unkAC.xyz.x = 1.0f;
            b->act.unkAC.xyz.y = 0.0f;
            b->act.unkAC.xyz.z = 0.0f;
            b->act.unkAC.w = 0.1f;
            b->act.unk2C = &gPlayerActor;
            break;
        case 0xC:
            b->act.unkD0->unk20 = 1.0f;
            b->act.unkD0->unk30 = 0.4f;
            b->act.unkD0->unk34 = 3.0f;
            b->act.unkD0->unk38 = 0.01f;
            b->act.unkD0->unk3C = -40.0f;
            b->act.unkD0->unk40 = 1.0f;
            b->act.unkBC = src->unkBC;
            b->act.unkBC.x *= 0.3;
            b->act.unkBC.y *= 0.3;
            b->act.unkBC.z *= 0.3;
            b->act.unk9C = D_801ED3D0;
            d.x = randInt(5) + 1;
            d.y = randInt(11) - 5;
            d.z = randInt(11) - 5;
            vec3Normalize(&d);
            func_801B10B8(&b->act, &d, 0.07f, b->act.unkD0->unk30);
            b->act.unkD8->unk058[0].unk18 = b->act.unkD8->unk058[0].unk1C / 6.0f;
            b->act.unkD0->unk4C = 0.2f;
            b->act.unkCC->unk0C = 0;
            b->act.unkCC->unk0D = 0xB4;
            b->act.unkD0->unk1C = 1.0f;
            b->act.unkAC.xyz.x = 1.0f;
            b->act.unkAC.xyz.y = 0.0f;
            b->act.unkAC.xyz.z = 0.0f;
            b->act.unkAC.w = 0.1f;
            break;
        case 0x17:
            b->act.unkD0->unk20 = 0.0f;
            b->act.unkD0->unk14 = 0.99f;
            b->act.unk9C = D_801ED3D0;
            b->act.unkBC.x = 0.43f;
            b->act.unkBC.y = 0.43f;
            b->act.unkBC.z = 0.43f;
            b->act.unkCC->unk08 = 14.0f;
            break;
        case 0x12:
            func_801785E0(&b->sfx, 0x67, 0x78, &b->act.unk34, 0x50);
        case 0x13:
            if (b->kind == 0x13) {
                func_801785E0(&b->sfx, 0x4A, 0x78, &b->act.unk34, 0x3C);
            }
            b->act.unkD0->unk20 = -1.0f;
            b->act.unkD0->unk14 = 0.99f;
            b->act.unk9C = D_801ED3D0;
            b->act.unkBC.x = 0.43f;
            b->act.unkBC.y = 0.43f;
            b->act.unkBC.z = 0.43f;
            b->act.unkCC->unk08 = 14.0f;
            break;
        case 0x14:
            b->act.unk9C = D_801ED3D0;
            b->act.unkCC->unk08 = 20.0f;
            break;
        case 0x15:
            b->act.unk9C = D_801ED3D0;
            b->act.unkBC.x = 0.05f;
            b->act.unkBC.y = 0.05f;
            b->act.unkBC.z = 0.05f;
            break;
        }
        b->act.unk28 |= 0x14000;
    } else {
        if (b->act.unk28 & 0x200000) {
            b->act.unkD0->unk2C = 1.5f;
        }
        for (i = 0; i < gBulletKinds[b->kind].count; i++) {
            func_8014B7F0(&b->sub[i], gBulletKinds[b->kind].spr[i].desc, b->act.unk24);
            b->sub[i].unk22 = -b->sub[i].unk08->unk0C / 2;
            b->sub[i].unk23 = -b->sub[i].unk08->unk0E / 2;
            b->sub[i].unk0C = b->act.unk34;
            b->sub[i].unk1D = gBulletKinds[b->kind].spr[i].r;
            b->sub[i].unk1E = gBulletKinds[b->kind].spr[i].g;
            b->sub[i].unk1F = gBulletKinds[b->kind].spr[i].b;
            if (i == 0) {
                func_8014AC1C(&b->sub[0], NULL);
            } else {
                func_8014AC1C(&b->sub[i], &b->sub[i - 1]);
            }
        }
    }
}


Bullet *bulletNew(s16 kind) {
    BulletKind *k = &gBulletKinds[kind];
    s32 flags;
    Bullet *b;

    flags = 0x11;
    if (k->flags & 0x18) {
        flags |= 0x2;
    }
    if (k->flags & 0x100) {
        flags |= 0x8;
    }
    b = jalloc(0x184, 1, "Bullet");
    func_80142700(&b->act, flags);
    if (k->flags & 0x100) {
        b->act.unkCC->unk08 = k->radius * 0.7;
        b->act.unkCC->unk0C = 0;
        b->act.unkCC->unk0D = 0xFF;
        b->act.unkCC->unk0E = 0x28;
    }
    b->age = 0;
    b->kind = kind;
    b->act.unk24 = k->life;
    b->act.unkD0->unk00 = k->unk94;
    b->act.unk20 = 4;
    b->act.unk28 = k->flags;
    b->homing = k->homing;
    b->act.unkD0->unk08 = k->unkA8;
    if (b->act.unkD8 != NULL) {
        b->act.unkD8->unk058[0].unk18 = b->act.unkD8->unk058[0].unk1C = b->act.unk30 = k->radius;
    }
    b->act.unk70 = k->unkAC;
    b->act.unkD0->unk18 = k->unkAC;
    b->act.unkD0->unk20 = 1.0f;
    b->act.unkD4->unk02 = -1;
    b->act.unk22 = 1;
    return b;
}

/* From here to bulletStingUpdate: the per-kind routines of gBulletKinds, each
 * named after the model of the kind whose onEnd/onUpdate it is (two kinds load
 * "gball.ndo": 22 and 25). */

/* THE FIRST FUNCTION HERE TO USE THE OWNED RODATA RUN, and the proof that the
 * carve works.  Its four literals are written as ordinary C -- 40.0f, the
 * DOUBLE 10.0, 6.0f, 1.0f -- and fixup_asm appends them to this function's
 * pool ahead of its .ent in first-use order with no alignment, which is what
 * the period assembler did: they land at 0x8010B378, 0x8010B37C, 0x8010B384
 * and 0x8010B388, so the 10.0 sits at 4 mod 8 exactly as the ROM has it.  Not
 * one of them could be an extern -- the 10.0 has no symbol at its own address
 * for the same reason 55 other doubles in these two runs do not.
 *
 * Two recoveries in the shape.  The offset is (f32)rand / 10.0 and NOT
 * rand / 10.0: the ROM converts int -> float -> double (mtc1, cvt.s.w,
 * cvt.d.s) before the div.d, where a direct int/double would be one cvt.d.w.
 * And the members are stored x, z, y: the 40.0f store is the one reorg pulls
 * into the jal's delay slot, which it can only do if that store is the last
 * instruction of the block, so y was assigned last in the source. */
void bulletBoltEnd(Actor *b) {
    Vec3f sp28;
    s32 i;
    s32 a;
    s32 c;

    func_80178134(0x3E, &b->unk34, 100, 160);
    for (i = 0; i < 5; i++) {
        sp28.x = 0.0f;
        sp28.z = 0.0f;
        sp28.y = 40.0f;
        vec3RotateAxis(&sp28, &sp28, (f32) randInt(0x40) / 10.0, 2);
        sp28.x += b->unk34.x;
        sp28.y += b->unk34.y;
        sp28.z += b->unk34.z;
        a = (randInt(0x60) - 0x60) & 0xFF;
        c = (randInt(0x60) - 0x60) & 0xFF;
        func_80189E78(&b->unk34, &sp28, a, c, (randInt(0x60) - 0x60) & 0xFF, 8, 2, 0x16,
                      6.0f, 1.0f);
    }
}

void bulletGball25End(Actor *b) {
    func_801B70F8(&b->unk34, 3, 0, 5.0f);
}

/* Spawns two of kind 4 at the caller's position and links each in.  This is
 * the function that CONFIRMS the Actor/Bullet split independently of the
 * vtable: it copies arg0+0x34/0x38/0x3C into ret+0x3C/0x40/0x44, i.e. an
 * actor's position into a bullet's, and the 8-byte shift is visible in one
 * instruction stream.  The three velocity stores at ret+0x60/0x64/0x68
 * likewise show the velocity to be a 12-byte vector. */
void bulletMissileEnd(Actor *b) {
    s32 i;

    func_80178134(0x6A, &b->unk34, 100, 128);
    for (i = 0; i < 2; i++) {
        Bullet *o = bulletNew(4);

        o->act.unk34 = b->unk34;
        o->act.unk58.x = randInt(7) - 3;
        o->act.unk58.y = randInt(7) - 3;
        o->act.unk58.z = randInt(7) - 3;
        bulletSetup(o, 0, 0);
        bulletLink(o);
        o->sub[0].unk24.desc.unk08 = randInt(0x100) + 0xC4;
        o->sub[0].unk24.desc.unk0A = randInt(0x38) + 0xDC;
        o->sub[1].unk24.desc.unk08 = randInt(0x100) + 0xC4;
        o->sub[1].unk24.desc.unk0A = randInt(0x38) + 0xDC;
        o->act.unk28 = o->act.unk28 & ~0x20000;
    }
}

void bulletCannonEnd(Actor *b) {
    Vec3f *pos = &b->unk34;

    func_80178134(0x6A, pos, 100, 128);
    func_801B7344(pos, 5, 1.0f);
    if (vec3DistSq(&D_80290300.unk00C, pos) < 1600.0f) {
        playerDamage(2, 1);
    }
}

void bulletPre1toothEnd(Actor *b) {
    func_801B362C(b, D_8029F970, 5, 1.0f);
}

void func_801AAB3C(Actor *b) {
    Vec3f *pos = &b->unk34;

    func_80178134(22, pos, 100, 128);
    func_80178134(31, pos, 50, 128);
}

void bulletKlospieEnd(Actor *b) {
    Vec3f *pos = &b->unk34;

    func_801B7764(pos, 5, 19);
    func_80178134(31, pos, 100, 128);
}

void bulletBoulderEnd(Actor *b) {
    func_801B362C(b, D_8029F43C, 10, 1.8f);
}

/* Character-identical to bulletBoulderEnd; they really are two functions. */
void bulletFireballEnd(Actor *b) {
    func_801B362C(b, D_8029F43C, 10, 1.8f);
}

/* blk is a real local: the ROM keeps &D_80290300 in one register and reaches
 * flags, +0xC and +0x30 off it. Spelling the three references straight off the
 * symbol folds each %lo back into its own instruction and comes out one word
 * long, because combine only declines the fold when a single pseudo has more
 * than one use -- and three references to three different members are three
 * pseudos with one use each. */
void bulletSnowballEnd(Actor *b) {
    Blk *blk;

    if (gPlayer.ridden == b) {
        func_80173F6C(1);
        blk = &D_80290300;
        D_8028F9C8.unk100 = &blk->unk00C;
        D_8028F9C8.unk108 = blk->unk030;
        blk->flags = blk->flags & ~0x4000;
        playerDamage(2, 1);
    }
    func_801B362C(b, D_8029F460, 10, 1.8f);
    func_80178134(0x88, &b->unk34, 0xFF, 0x28);
}

void func_801AACD4(Actor *b) {
    if (randInt(10) < 5) {
        if (gGameState[0].level == 13) {
            if (randInt(10) < 5) {
                func_80178134(2, &b->unk34, 0x50, 0x96);
            }
        }
        func_801B7494(&b->unk34, 1, 2.0f);
    }
}

void func_801AAD50(Actor *b) {
    Pcl *p = func_801B66D4(0xB, &b->unk40, &D_801ED3C4, 0, 0);

    if (p != NULL) {
        p->unkE8.unk24.desc.unk05 = 2;
        p->unkE8.unk18 = p->unkE8.unk18 * 3;
        p->unkE8.unk1A = p->unkE8.unk1A * 3;
        p->act.unk24 = 0;
        p->unkE6 = 0;
        p->unkE8.unk24.desc.unk0A = p->unkE8.unk24.desc.unk0A * 3;
        p->unkE8.unk24.desc.unk08 = p->unkE8.unk24.desc.unk08 * 3;
    }
}

void bulletSpiderbombEnd(Actor *b) {
    bulletMissileEnd(b);
}

/* Spawns a burst of six randomised effects at this body's position, then fires
 * off a fixed sequence of follow-up effects/sounds.
 *
 * Pooled-constant note: every float here is written as a literal, never as an
 * extern.  The .text match depends on it -- the SN compiler loads a literal and
 * a named `extern const f32` into different FP registers, so naming these would
 * desync the whole function.  fixup_asm emits them into .late_rodata, and they
 * land at D_8010B390 (the double 10.0), D_8010B398 (4.0f), D_8010B39C (10.0f),
 * D_8010B3A0 (25.0f) and D_8010B3A4 (0.2f) -- exactly the run addresses the old
 * bulletStingEnd.s carried.  The emission order is first-reference order, which
 * is why the division's double 10.0 must be computed *before* the 4.0f/10.0f
 * vector init below (see the `t` temp): referencing 10.0(double) first puts it
 * at the front of the pool, matching the original layout [double][4.0][10.0].
 * That same reordering is what lets the compiler rotate the loop and emit the
 * `bnel` branch-likely back-edge the original uses. */
void bulletStingEnd(Actor *b) {
    Vec3f sp18;
    s32 i;
    Pcl *o;

    for (i = 0; i < 6; i++) {
        /* (f32) cast forces int->single (cvt.s.w); dividing by the *double*
         * 10.0 then promotes single->double (cvt.d.s) and the result is cut
         * back to float (cvt.s.d) for the arg.  Writing `/ 10.0f` or dropping
         * the (f32) cast would collapse this to a single cvt and not match. */
        f32 t = (f32) randInt(0x3F) / 10.0;
        sp18.x = 4.0f;
        sp18.y = 10.0f;
        sp18.z = 0.0f;
        vec3RotateY(&sp18, &sp18, t);
        o = func_801B66D4(2, &b->unk34, &sp18, 0, 0);
        if (o != NULL) {
            /* 0xFF and 0x64 recur every iteration past a call, so the compiler
             * hoists them into callee-saved $s3/$s1 as loop invariants. */
            o->unkE8.unk1D = 0xFF;
            o->unkE8.unk1E = 0x64;
            o->unkE8.unk1F = 0;
        }
    }
    func_8014D61C(0xFF, 0xC8, 0x32, 0xC8, -0x14);
    func_80178134(0x6A, &b->unk34, 0xFF, 0x80);
    /* D_801F1A50/54 are float globals passed in GPRs (mfc1) because arg0 is a
     * pointer: the O32 ABI then routes all later FP args through integer regs.
     * The 25.0f/0.2f go on the stack; 500.0f/250.0f below are lui-built since
     * their low 16 bits are zero. */
    func_801BA0E0(&b->unk34, D_801F1A50, D_801F1A54, (Nme *) b->unk2C, 25.0f, 0.2f);
    func_801B9974(&b->unk34, 0xE, 500.0f, 250.0f, 1, 3);
    func_801B66D4(0xE, &b->unk34, &D_801ED3C4, 0, 0);
    func_801B66D4(0xF, &b->unk34, &D_801ED3C4, 0, 0);
}

s32 bulletMissileUpdate(Bullet *o) {
    f32 len;

    if (o->target == NULL) {
        len = sqrtf(o->act.unk58.x * o->act.unk58.x +
                    o->act.unk58.z * o->act.unk58.z);
        if (len != 0.0f) {
            o->act.unk58.x = o->act.unk58.x *
                ((len + gBulletKinds[o->kind].accel) / len);
            o->act.unk58.z = o->act.unk58.z *
                ((len + gBulletKinds[o->kind].accel) / len);
        }
    }
    return 0;
}

s32 bulletBoltUpdate(void) {
    return 0;
}

/* Two block-scoped locals, not one function-scoped one: a single `s32` spanning
 * both arms is a global-alloc quantity, local-alloc's combine_regs never fires,
 * and the else arm loses the ROM's in-place `addiu $v1,$v1,-0xA` (35/37).
 *
 * `if (v < 0) { v = 0; }` is what produces the branchless nor/sra/and; six
 * spellings were measured and the ternaries that reach the same three
 * instructions are indistinguishable from it, while `(v < 0) ? 0 : v` gives a
 * branch and two stores and `if (v <= 0)` gives slt/subu/and. */
s32 bulletBoulderUpdate(Bullet *o) {
    if (o->act.unkD8->unk188 != 0) {
        s32 hot = o->sfx.unk04 + 40;

        if (hot > 120) {
            hot = 120;
        }
        o->sfx.unk04 = hot;
    } else {
        s32 cool = o->sfx.unk04 - 10;

        if (cool < 0) {
            cool = 0;
        }
        o->sfx.unk04 = cool;
    }
    if (o->age >= 21) {
        if (o->act.unkD8->unk188 != 0) {
            if (o->act.unkD8->unk189 == 0) {
                if (o->act.unk64.y <= -8.0f) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Slot-1 handler of kind 5: on every other frame (gModeFrames is the frame
 * counter bulletBubble1Update also reads) it drops a kind-6 bullet at its own
 * position, falling with a random sideways drift, and makes the sound 0xC6
 * while it rests on something.
 *
 * The append is bulletLink inlined, as in bulletMissileEnd. The tail is the
 * three-deep test bulletBoulderUpdate and bulletSnowballUpdate end with, minus their
 * velocity test, and it has to be spelled their way: `if (...) return 1;
 * return 0;`. jump.c (2.7.2, line 699) turns `if (tests) x = 1; else x = 0;` into
 * `x = 0; if (tests) x = 1;` only when the then-arm is a single insn, which
 * puts the ROM's `addu $v0,$zero,$zero` ahead of the first test (reorg then
 * takes it for that branch's delay slot) and so keeps the tests' temporaries
 * out of $v0. Written `return o->act.unkD8->unk189 == 0;` behind two early
 * returns the 0 is loaded once per early return: same length, 102/108. */
s32 bulletFireballUpdate(Bullet *o) {
    if (!(gModeFrames & 1)) {
        Bullet *n = bulletNew(6);

        n->act.unk34 = o->act.unk34;
        bulletSetup(n, 0, 0);
        bulletLink(n);
        n->act.unk58.x = randInt(10) - 5.0f;
        n->act.unk58.y = -1.0f;
        n->act.unk58.z = 0.0f;
        n->sub[0].unk24.desc.unk08 = n->sub[0].unk24.desc.unk08 * 7;
        n->sub[1].unk24.desc.unk08 = n->sub[1].unk24.desc.unk08 * 7;
    }
    if (o->act.unkD8->unk188 != 0) {
        if (o->act.unkD8->unk189 == 0) {
            func_80178134(0xC6, &o->act.unk34, 0x64, 0x80);
        }
    }
    if (o->age >= 21) {
        if (o->act.unkD8->unk188 != 0) {
            if (o->act.unkD8->unk189 == 0) {
                return 1;
            }
        }
    }
    return 0;
}


/* The reach is squared INLINE rather than through a local. A local holding
 * "self radius + n radius" is live across the vec3DistSq call, so it takes
 * a callee-saved $f20 and the function grows the two swc1/lwc1 that save it:
 * 9/69 flat, 60/69 LCS. Written out (or through an SQ() macro, which expands
 * to the same thing) the sum is computed after the call in $f2, where the ROM
 * has it.
 *
 * `c->unk00--` and not `c->unk00 = c->unk00 - 1`. The two differ only in
 * where the decrement is emitted: `= x - 1` makes the result a
 * single-assignment pseudo, sched1's adjust_priority promotes its defining
 * insn to LAUNCH_PRIORITY and plants it immediately before its consumer -- so
 * it comes out AFTER the two call-argument addiu instead of before them, and
 * three words rotate. Same instructions, same registers, 66/69. */
s32 bulletGball25Update(Bullet *self) {
    Bullet *n;

    for (n = gBullets.sentinel.prev; n != &gBullets.sentinel;
         n = n->prev) {
        if (n->kind == 0x1A || n->kind == 0x1C) {
            if (vec3DistSq(&self->act.unk34, &n->act.unk34) <=
                (self->act.unk30 + n->act.unk30) *
                    (self->act.unk30 + n->act.unk30)) {
                ActStats *c = n->act.unkD4;

                if (c->unk00 != 0) {
                    c->unk00--;
                    vecXZAccScaled(&n->act.unk58, &self->act.unk58, 0.9f);
                    func_80178134(0x77, &self->act.unk34, 100, 128);
                    return 1;
                }
                func_8018E260(500);
                n->act.unk24 = 1;
                return 1;
            }
        }
    }
    return 0;
}

s32 bulletGball22Update(Bullet *self) {
    GaribGp *g;
    Garib *p;

    if (self->act.unk34.y < -80.0f) {
        return 1;
    }
    for (g = D_802993A0.sentinel.next; g != &D_802993A0.sentinel; g = g->next) {
        for (p = g->list.sentinel.next; p != &g->list.sentinel; p = p->next) {
            if (p->unk0D != 0) {
                if (vec3DistSq(&self->act.unk34, &p->unk18.unk0C) <
                    (self->act.unk30 + 10.0f) * (self->act.unk30 + 10.0f)) {
                    if (p->unk0E == 2) {
                        func_8018DF4C();
                        func_8018E260(500);
                        p->unk0D = 0;
                        func_8014ACB4(&p->unk18);
                        func_801B66D4(5, &p->unk18.unk0C, &D_801ED3C4, 0, 0);
                        func_801B66D4(0x1B, &p->unk18.unk0C, &D_801ED3C4, 0, 0);
                    } else {
                        func_8018DFAC(&p->unk18.unk0C, 0x80, 0x8C);
                        func_8018E260(10);
                        p->unk0D = 0;
                        func_8014ACB4(&p->unk18);
                        func_801B66D4(5, &p->unk18.unk0C, &D_801ED3C4, 0, 0);
                        func_801B66D4(0x17, &p->unk18.unk0C, &D_801ED3C4, 0, 0);
                    }
                }
            }
        }
    }
    return 0;
}

s32 bulletSnowballUpdate(Bullet *o) {
    if (o->act.unkD8->unk188 != 0) {
        s32 hot = o->sfx.unk04 + 40;

        if (hot > 120) {
            hot = 120;
        }
        o->sfx.unk04 = hot;
    } else {
        s32 cool = o->sfx.unk04 - 10;

        if (cool < 0) {
            cool = 0;
        }
        o->sfx.unk04 = cool;
    }
    if (gPlayer.ridden != &o->act && (o->act.unk28 & 0x4000000)) {
        if (D_8029F978.unk2C == &gPlayerActor && randInt(100) < 50) {
            o->act.unk28 |= 0x40000000;
            func_801B13CC();
        } else {
            if (D_8029F468.unk15C == 0.0f && !(D_80297BEC & 0x80) &&
                D_8029F468.unk1F != 6) {
                func_8018C700(0xB, 1);
            }
            D_8029F978.unkD8->unk058[0].unk1C = (D_8029F978.unkD8->unk058[0].unk1C + 3.0f < 18.0f)
                                           ? D_8029F978.unkD8->unk058[0].unk1C + 3.0f : 18.0f;
            D_8029F978.unk64.x = D_8029F978.unk64.y = D_8029F978.unk64.z =
                D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
            return 1;
        }
    }
    if (gPlayer.ridden == NULL && (o->act.unk28 & 0x40000000)) {
        gPlayer.rideOffset.x = 0.0f;
        gPlayer.rideOffset.y = 0.0f;
        gPlayer.rideOffset.z = 13.0f;
        gPlayerActor.unk2C = &o->act;
        gPlayer.unk16 = 3;
        gPlayer.unk502 = 0;
        gPlayer.unk23 = 0;
        gPlayer.rideSphere = -1;
        gPlayer.ridden = &o->act;
        func_80133998(&gPlayerActor, 0x2C, 0, 0, 0);
        D_8028F9C8.unk100 = &o->act.unk34;
        D_8028F9C8.unk108 = &o->act.unk58;
    }
    if (gPlayer.ridden == &o->act) {
        gPlayerActor.unkD4->unk04 = 0x29;
        gPlayerActor.unkDC->unk02 = 0x2C;
        gPlayerActor.unkDC->unk08 = 0;
        gPlayerActor.unk9C = o->act.unk9C;
        gPlayerActor.unk28 = (gPlayerActor.unk28 | 0x4000) & ~0x10;
    }
    if (o->age >= 21) {
        if (o->act.unkD8->unk188 != 0) {
            if (o->act.unkD8->unk189 == 0) {
                if (o->act.unk64.y <= -8.0f) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

s32 bulletSpiderbombUpdate(Bullet *b) {
    Vec3f dir;
    f32 speed;
    Bullet *o;

    if (b->act.unkD8->unk000[0] != NULL && b->act.unkD8->unk054[0] == 0) {
        func_80178134(0xBE, &b->act.unk34, MIN(ABS(b->act.unk64.y * 8.0f), 100),
                      randInt(60) + 50);
    }
    if (b->act.unkDC->unk0C == 0.0f) {
        vecXZSub(&dir, &b->act.unk34, &gPlayerActor.unk34);
        vecXZNormalize(&dir);
        D_801ED3E0.w = angleWrap(atan2Table(dir.x, dir.z) + 1.570796327);
        axisAngleToQuat(&b->act.unk9C, &D_801ED3E0);
        if (-D_801F18CE < b->age) {
            func_80133998(&b->act, 0, 1, 0, 0.0f);
            func_801785E0(&b->sfx, 0x2B, 0x14, &b->act.unk34, 0xF0);
        }
    } else {
        speed = sqrtf(b->act.unk58.x * b->act.unk58.x + b->act.unk58.z * b->act.unk58.z);
        b->act.unkDC->unk0C = speed / D_801F1A58;
        func_801C0D40(b->sfx.handle, speed * D_801F1A5C < 159.0f ?
                                         (speed * D_801F1A5C - 32.0f) / 10.0 : 12.7f);
        b->sfx.unk04 = MIN(speed * D_801F1A60 + 20.0f, 60);
    }
    if (b->act.unkD4->unk00 < 2) {
        if (b->act.unkD4->unk00 == 0 || randInt(20) < 7) {
            o = bulletNew(0x11);
            o->act.unk34 = b->act.unk34;
            o->act.unk34.y += 25.0f;
            o->act.unk58.x = b->act.unk58.x + (randInt(4) - 2);
            o->act.unk58.z = b->act.unk58.z + (randInt(4) - 2);
            o->act.unk58.y = b->act.unk58.y + 7.0f;
            bulletSetup(o, 0, 0);
            o->sub[0].unk18 = o->sub[0].unk1A = o->sub[0].unk24.desc.unk08 = o->sub[0].unk24.desc.unk0A =
                randInt(0x38) + 0x9C;
            o->sub[0].unk24.desc.unk04 = 0x20;
            bulletLink(o);
        }
    }
    if (vecXZDist(&b->act.unk34, &gPlayerActor.unk34) < gPlayerActor.unk30) {
        func_801B9894(10, 50, 25, 1, 2);
        playerDamage(0, 1);
        return 1;
    }
    return 0;
}

extern s16 D_801F0F0C;
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* RULING NEEDED: the red channel is a variable.  `r`, `g` and `bl` are the
 * colour func_8014D61C is called with, set as a triple in each arm of the
 * inner if; `r` is 0xFF in both.
 *
 * What the ROM shows: $a0 is loaded with 0xFF BEFORE the label the two arms
 * merge at (`addiu $a0,$zero,0xFF` at 0x801ABE4C, in the delay slot of the
 * non-likely bc1f that picks g/bl, live on both arms; nothing else sets $a0
 * before the jal at 0x801ABEEC), and the merged tail sign-extends $a1 and $a2
 * (sll/sra 16 at 0x801ABEC8..D4), so g and bl are s16 variables converted at
 * ONE call.  A literal argument of that one call is loaded where the call is
 * expanded, behind the label, and no pass moves it up (the label has two
 * predecessors, so it starts a block for cse and sched alike, and reorg's
 * thread for the bc1f ends at it).  The 0xFF ahead of the merge is therefore
 * a pseudo live across it: a variable.
 *
 * What the ROM does not show: where it was assigned.  Two spellings are
 * 367/367 -- this one, the whole triple at the head of BOTH arms (reorg
 * fills the slot from the else arm and try_merge_delay_insns deletes the
 * then-arm's copy), and a single `r = 0xFF;` ahead of the inner if.  This is
 * the one that holds no literal pre-loaded ahead of a branch.  Measured
 * against (words of 367): literal 0xFF at the one call with g and bl
 * variables 336; the call written in each arm 331 (LCS), with or without
 * locals; one call with g and bl as two ?: on the test 337 (LCS).  The three
 * are s16: as s32, $a0 gets a sign-extension the ROM does not have (336).
 * Revisited 2026-12-09: this is the argument of the ruling on func_801835F4's
 * `alpha` (a constant in one register across a merge can only be one pseudo,
 * so a variable), with the alternative mechanism excluded by the 336 row; the
 * triple in each arm is the spelling of the two that keeps r, g and bl alike.
 * Demonstrated, for a ruling (notes/BLANKET_REVISIT.md).
 *
 * func_8014D61C's first three parameters are s16 (code_8014A5C0.c): this is
 * the one caller in the ROM that passes them variables, and it sign-extends
 * them where a u8 parameter would be masked with `andi 0xFF`.
 *
 * Other recoveries, all measured:
 *  - `if (gGameState[0].level != 40) { ...both pushes... }` and NOT an early
 *    `return 0`: with the early return, cse's extended block after the MAX
 *    join is fresh, so the player's unk70 / unk34.y accesses come out as
 *    absolute addresses (lui pairs) where the ROM has 0x3C($s0)/0x4($s0) off
 *    &gPlayerActor.unk34 (276/367 -> 367/367);
 *  - the clamp is MAX(5.0f, y): the ROM stores unconditionally after a bc1tl
 *    that picks 5.0f (an `if` gives a conditional store);
 *  - unkBC.x += D_801F1A64 * 2 / ... : fold turns *2 into the add.s
 *    $f2,$f2,$f2 at 0x801ABF24;
 *  - unk0C's clamp is `x < 0.6 ? 0.6 : x` in double: the compare is against
 *    the double 0.6 and fold pushes the float conversion into the arms, which
 *    is where the single 0.6f at 0x8010B458 comes from. */
s32 bulletBombUpdate(Bullet *b) {
    Vec3f d1;
    Vec3f d2;
    f32 dist1;
    f32 dist2;
    s16 r;
    s16 g;
    s16 bl;

    if (b->act.unk24 <= D_801F1A6C) {
        if (b->act.unk24 == D_801F1A6C) {
            func_80178134(0x63, &b->act.unk34, 0xFF, 0x80);
            func_801B9974(&b->act.unk34, 0x32, 3000.0f, 0.0f, 1, 6);
            b->act.unkBC.x = b->act.unkBC.y = b->act.unkBC.z = 0.0f;
            b->act.unkC8 = D_8029F0F0;
            b->act.unk28 &= ~0x19;
        }
        if (D_801F1A6C / 2.0f < b->act.unk24) {
            if (D_801F1A6C * 7.0f / 8.0f < b->act.unk24) {
                r = 0xFF;
                g = 0xFF;
                bl = 0xFF;
            } else {
                r = 0xFF;
                g = b->act.unk24 * 8 / (D_801F1A6C * 7.0f) * 255.0f;
                bl = (b->act.unk24 - D_801F1A6C / 2.0f) * 16.0f / (D_801F1A6C * 7.0f) * 255.0f;
            }
            func_8014D61C(r, g, bl, b->act.unk24 / D_801F1A6C * 255.0f, -30);
        }
        if (gGameState[0].level == 40) {
            b->act.unkBC.x += D_801F1A64 * 2 / (D_801F1A6C * D_801F1A70 - b->act.unk24);
            b->act.unk24--;
        } else {
            b->act.unkBC.x += D_801F1A64 / (D_801F1A6C * D_801F1A70 - b->act.unk24);
        }
        b->act.unkBC.y = b->act.unkBC.x * 0.9;
        b->act.unkBC.z = b->act.unkBC.x;
        b->act.unk26 = b->act.unk24 / D_801F1A6C * 100.0f;
        b->act.unk78.y = angleWrap(b->act.unk78.y + 0.2);
        func_8015C350(&b->act.unk9C, &b->act.unk78.x);
        if (gGameState[0].level != 40) {
        d1.x = gPlayerActor.unk34.x - b->act.unk34.x;
        d1.y = gPlayerActor.unk34.y - b->act.unk34.y;
        d1.z = gPlayerActor.unk34.z - b->act.unk34.z;
        dist1 = sqrtf(d1.x * d1.x + d1.z * d1.z);
        d2.x = D_8029F978.unk34.x - b->act.unk34.x;
        d2.y = D_8029F978.unk34.y - b->act.unk34.y;
        d2.z = D_8029F978.unk34.z - b->act.unk34.z;
        dist2 = sqrtf(d2.x * d2.x + d2.z * d2.z);
        if (gPlayer.deathTimer == 0 && dist1 <= b->act.unkBC.x * D_801F1A68) {
            if (D_801F1A74 <= b->act.unk26) {
                playerDie(0);
            }
            vec3AccScaled(&gPlayerActor.unk58, &d1, 14.0f / dist1);
            gPlayerActor.unk58.y = MAX(5.0f, gPlayerActor.unk58.y);
            gPlayerActor.unk28 |= 0x1002010;
            gPlayerActor.unk70 = D_8028FBCC;
            gPlayerActor.unk34.y += 1.0f;
        }
        if (dist2 <= b->act.unkBC.x * D_801F1A68) {
            if (D_801F1A74 <= b->act.unk26) {
                func_801B0DDC();
            }
            vec3AccScaled(&D_8029F978.unk58, &d2, 7.0f / dist2);
            D_8029F978.unk58.y = MAX(5.0f, D_8029F978.unk58.y);
        }
        }
    } else {
        b->act.unkDC->unk0C = ((D_801F0F0C - b->act.unk24) * 0.03 < 0.6) ?
                                  0.6 : (D_801F0F0C - b->act.unk24) * 0.03;
        if (nmeAnimPassed(10.0f, &b->act) != 0) {
            func_80178134(0xB6, &b->act.unk34, 0xFF, 0x80);
        }
    }
    return 0;
}

s32 func_801AC2F4(Bullet *o) {
    NodeJ *p;

    if (gGameState[0].level == 13) {
        if (o->act.unk34.y < D_801F1A78) {
            o->act.unk24 = 1;
        }
    }
    for (p = D_80299250.sentinel.prev; p != &D_80299250.sentinel; p = p->prev) {
        if (func_801B5F74(&o->act, p, 0) != 0) {
            return 1;
        }
    }
    return 0;
}

s32 bulletBubble1Update(Bullet *b) {
    f32 bob;
    f32 s;

    bob = sineWave(12.0f, 0.0f, gModeFrames) / 20.0f;
    if (bob > 0.0f) {
        bob = bob * 1.2;
    }
    b->act.unk58.y += bob;
    vec3RotateY(&b->act.unk58, &b->act.unk58, (f32)(randInt(21) - 10) / 100.0f);
    b->act.unk58.x *= gBulletKinds[b->kind].accel + 1.0f;
    b->act.unk58.z *= gBulletKinds[b->kind].accel + 1.0f;
    if (b->act.unkBC.x != D_801F1A7C) {
        s = b->act.unkD8->unk058[0].unk18 * D_801F1A7C / b->act.unkD8->unk058[0].unk1C;
        b->act.unkBC.x = b->act.unkBC.y = b->act.unkBC.z = s;
        b->act.unkCC->unk08 = b->act.unk30 * 0.85;
    }
    return 0;
}

/* Slot-1 handler of record -7: a drifting sphere bigger than Glover
 * (gPlayerActor), which takes him in.  Bit 0 of gPlayer.unk55C says one of
 * them holds him.  While that is set the sphere just rises on
 * sineWave's wave, wanders and speeds up like bulletBubble1Update's;
 * otherwise it homes on him (unk164).  Above y = 320 it is done (returns 1).
 * Then, if it is the bigger of the two and nothing holds him yet:
 *  - his centre well inside it (closer than its radius less half his): it
 *    takes him -- sets the bit, mixes the two velocities (vecXZCombine),
 *    pushes him out to its own surface (func_80155B90) and, once he rests on
 *    something, hands him its own rise.  In his state 0x13 with
 *    gPlayer.stateFrames == 1 he knocks it down instead and costs it one of its
 *    unkD4->unk00; at none it is marked (unk24 = 1).
 *  - the two merely touching: they are drawn together, the sphere at 1.5
 *    along the line to him plus his velocity, he stopped dead on that line
 *    in state 0x12 and nudged along it otherwise; a ball he is holding is
 *    let go (playerSetState(9)).
 *
 * The radius test is `b > his`: the ROM loads the bullet's first
 * (0x801AC74C) and compares the other way round. */
s32 bulletBubble2Update(Bullet *b) {
    Vec3f d;
    f32 bob;
    f32 s;
    f32 dist;

    b->act.unk26 = 100;
    if (gPlayer.unk55C & 1) {
        b->target = NULL;
        bob = sineWave(12.0f, 0.0f, gModeFrames) / 10.0f;
        if (bob > 0.0f) {
            bob = bob * 2.5;
        }
        b->act.unk58.y += bob;
        if (sqrtf(b->act.unk58.x * b->act.unk58.x + b->act.unk58.z * b->act.unk58.z) == 0.0f) {
            b->act.unk58.x = 0.1f;
        }
        vec3RotateY(&b->act.unk58, &b->act.unk58, (f32)(randInt(21) - 10) / 100.0f);
        b->act.unk58.x *= gBulletKinds[b->kind].accel + 1.0f;
        b->act.unk58.z *= gBulletKinds[b->kind].accel + 1.0f;
    } else {
        b->target = &gPlayerActor;
    }
    if (b->act.unk34.y > 320.0f) {
        return 1;
    }
    if (b->act.unkBC.x != D_801F1A84) {
        s = b->act.unkD8->unk058[0].unk18 * D_801F1A84 / b->act.unkD8->unk058[0].unk1C;
        b->act.unkBC.x = b->act.unkBC.y = b->act.unkBC.z = s;
        b->act.unkCC->unk08 = b->act.unk30 * 0.85;
    }
    if (b->act.unkD4->unk18.f < D_801F1A80) {
        b->act.unkD4->unk18.f = D_801F1A80;
    }
    if (b->act.unk30 > gPlayerActor.unk30 && !(gPlayer.unk55C & 1)) {
        dist = vec3Dist(&b->act.unk34, &gPlayerActor.unk34);
        if (dist < b->act.unk30 - gPlayerActor.unk30 / 2.0f) {
            b->target = NULL;
            if (b->act.unkD8->unk18A != 0) {
                b->act.unk58.y = b->act.unk34.y - b->act.unk40.y;
            }
            gPlayer.unk504 = 2;
            gPlayer.unk55C |= 1;
            if (b->homing & 2) {
                b->homing &= ~2;
                b->act.unk58.y = 0.0f;
            }
            vecXZCombine(&b->act.unk58, &b->act.unk58, 0.9f, &gPlayerActor.unk58, 0.1f);
            func_80155B90(&gPlayerActor, &b->act.unk34, b->act.unk30);
            if (gPlayerActor.unkD8->unk188 != 0) {
                vecXZCopy(&gPlayerActor.unk58, &b->act.unk58);
                gPlayerActor.unk58.x *= 0.6;
                gPlayerActor.unk58.z *= 0.6;
                gPlayerActor.unk58.y = b->act.unk58.y;
            }
            if (gPlayerActor.unkD4->unk04 == 0x13 && gPlayer.stateFrames == 1) {
                func_801B10B8(&b->act, &D_801ED3E0.xyz, 3.0f, b->act.unkD0->unk30);
                b->act.unkD4->unk1C = b->act.unkD0->unk3C * -3.141592654 / 10.0;
                b->act.unk26 = 200;
                b->act.unk28 |= 0x1000000;
                b->act.unk58.y -= 5.0f;
                if (--b->act.unkD4->unk00 == 0) {
                    b->act.unk24 = 1;
                }
            } else if (!(b->act.unk28 & 0x1000000) || b->act.unk58.y >= -0.5) {
                b->act.unk28 &= ~0x1000000;
                bob = sineWave(12.0f, 0.0f, gModeFrames) / 10.0f;
                if (bob > 0.0f) {
                    bob = bob * 2.5;
                }
                b->act.unk58.y += bob;
            }
        } else if (dist < b->act.unk30 + gPlayerActor.unk30) {
            if (gPlayerActor.unkD4->unk04 == 0x12 || gPlayerActor.unkD4->unk04 == 0x13) {
                gPlayer.unk55C |= 1;
            }
            if (D_8029F978.unk2C == &gPlayerActor && gPlayer.unk23 == 0) {
                playerSetState(9);
            }
            d.x = gPlayerActor.unk34.x - b->act.unk34.x;
            d.y = gPlayerActor.unk34.y - b->act.unk34.y;
            d.z = gPlayerActor.unk34.z - b->act.unk34.z;
            vec3Normalize(&d);
            d.x *= 1.5;
            d.y *= 1.5;
            d.z *= 1.5;
            b->act.unk58.x = d.x + gPlayerActor.unk58.x;
            b->act.unk58.y = d.y + gPlayerActor.unk58.y;
            b->act.unk58.z = d.z + gPlayerActor.unk58.z;
            vec3Negate(&d);
            if (gPlayerActor.unkD4->unk04 == 0x12) {
                gPlayerActor.unk58 = d;
            } else {
                vecXZAccScaled(&gPlayerActor.unk58, &d, 0.2f);
            }
        }
    }
    return 0;
}


/* vel's initializer is the twelve bytes at 0x8010B4EC: cc1 puts it in this
 * function's .rdata chunk, ahead of its float pool, and copies it with three
 * lw/sw. While the function was assembly they needed a standalone pragma. */
s32 bulletStingUpdate(Bullet *b) {
    Vec3f vel = { 0.0f, 4.0f, 0.0f };
    Vec3f pos;

    if (b->act.unkD8->unk000[0] != NULL) {
        b->act.unk58.x = b->act.unk58.y = b->act.unk58.z = 0.0f;
        if (!(b->act.unk28 & 0x1000000)) {
            b->act.unkD0->unk1C = 1.06f;
            b->act.unk24 = 20;
            b->act.unk28 |= 0x1000000;
            b->act.unkAC.xyz.x = randInt(21) - 10;
            b->act.unkAC.xyz.y = randInt(21) - 10;
            b->act.unkAC.xyz.z = randInt(21) - 10;
            vec3Normalize(&b->act.unkAC.xyz);
            b->act.unkAC.w = 0.2f;
        } else {
            b->act.unkAC.w = -b->act.unkAC.w;
        }
        vel.x = randInt(5) - 2;
        vel.z = randInt(5) - 2;
        vel.y = 6.0f;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 9.0f;
        vec3RotateQuat(&pos, &pos, &b->act.unk9C);
        pos.x += b->act.unk34.x;
        pos.y += b->act.unk34.y;
        pos.z += b->act.unk34.z;
        func_801B66D4(1, &pos, &vel, 0, 0);
    } else {
        vel = b->act.unk58;
        vel.x = vel.x * 0.7;
        vel.y = vel.y * 0.7;
        vel.z = vel.z * 0.7;
        func_801B66D4(1, &b->act.unk34, &vel, 0, 0);
    }
    return 0;
}

/* The bullets' frame: for every bullet, its sound, its kind's slot-1 handler
 * (a non-zero return starts its end), the boxes of code_801B4010's registry
 * it is inside (flag 0x200000, func_801B5F74), its fuse (unk24 counts down
 * to the slot-0 handler, the kind's end effect unk91 and removal), its move
 * (func_8015D020), what it touches -- the actor func_8015D020 left in
 * unk2C, gPlayerActor or D_8029F978 by flags -- its sprites, its trail (the
 * kind's unk90, tinted by unk162) and finally the steering towards unk164.
 *
 * The steering: `d` is the way to the target, which for kind 0x1D is a bare
 * position (bulletFindTarget stores one there).  Inside the two radii the
 * bullet hits (bulletHit).  Kinds flagged 0x20 are simply pushed along
 * `d`.  The rest turn their heading towards the target's by at most the
 * kind's unk8C a frame (times the bullet's age under flag 0x10), keep their
 * horizontal speed plus the kind's unk88, and climb or dive by unk88 a frame
 * according to whether the height they would still gain or lose while
 * braking at that rate, (a + |vy|) * vy / 2a, falls short of the target's.
 *
 * What the ROM decided:
 *  - the three removals and the two hits are written out where they happen;
 *    jump2 merges them (0x801AD194, 0x801AD440).
 *  - `if (kind == 0x1A) ... else if (kind == 0x1B) ...` with the same body
 *    twice: one `||` of the two is folded into a range test, as the ROM has
 *    for the same shape in bulletBubble2Update (593 of 602, LCS); here it tests
 *    26, then 27, and jump2 merges the bodies.
 *  - the turn is clamped with MIN inside the one argument: fold spreads the
 *    subtraction over the ?:, so each arm computes its angle straight into
 *    $f12 and there are two calls for jump2 to merge, not four.  It is also
 *    what keeps the loop at 576 insns for loop.c: at 582, the four-call
 *    spelling, &D_8029F978.unk34 is no longer worth a register (measured:
 *    moved at 577, not at 581), and the ROM has it in $s5.
 *  - `stop` is the product in one statement: fold spreads `* vy` over the
 *    ?: of ABS as well, saving vy once ahead of the test, and jump2 merges
 *    the two multiplies behind the arms.  A local for vy, or the sum in a
 *    statement of its own, loads or orders them differently.
 *  - `t` is one variable for sqrtf's argument and for the kind's unk88 at
 *    the end: the second lives in $f12 (0x801AD66C), the register the first
 *    is tied to by sqrtf's out-of-line call, where a temporary of its own
 *    would take $f4.  Likewise `turn` is reused for the climb: it is in $f22
 *    both times, and a variable of its own takes $f2.
 *  - d is set x, z, y for kind 2, as bulletBoltEnd sets its vector: the ROM
 *    stores z ahead of y and has x in the call's delay slot.  z, x, y and
 *    z, y, x give the same bytes; the four orders and chains with y ahead
 *    of z do not (600/602).
 *  - func_801AE2E8 is handed the bullet's unk163 as a fourth argument
 *    (lb $a3 at 0x801AD2F8), as every caller in the ROM hands it one; it
 *    does not read it. */
void bulletUpdateAll(void) {
    Vec3f d;
    Bullet *b;
    Bullet *next;
    NodeJ *p;
    Actor *held;
    Pcl *o;
    s32 i;
    f32 turn;
    f32 speed;
    f32 want;
    f32 cur;
    f32 diff;
    f32 t;
    f32 stop;

    for (b = gBullets.sentinel.prev; b != &gBullets.sentinel; b = next) {
        next = b->prev;
        if (b->sfx.unk04 != 0) {
            func_80178760(&b->sfx);
        }
        if (gBulletKinds[b->kind].onUpdate != NULL) {
            if (gBulletKinds[b->kind].onUpdate(b) != 0) {
                b->act.unk24 = 1;
            }
        }
        if (b->act.unk28 & 0x200000) {
            b->act.unkD4->unk09 = 0;
            for (p = D_80299250.sentinel.prev; p != &D_80299250.sentinel; p = p->prev) {
                if (boxContains(&p->box, &b->act.unk34) != 0) {
                    func_801B5F74(&b->act, p, 1);
                }
            }
        }
        if (b->act.unk24 > 0) {
            b->act.unk24--;
            if (b->act.unk24 <= 0) {
                if (gBulletKinds[b->kind].onEnd != NULL) {
                    gBulletKinds[b->kind].onEnd(&b->act);
                }
                if (gBulletKinds[b->kind].endPtcl != 0x18) {
                    func_801B66D4(gBulletKinds[b->kind].endPtcl, &b->act.unk34, &D_801ED3C4, 0, 0);
                }
                bulletFree(b);
                continue;
            }
        }
        if (b->act.unkC8 == NULL && b->sub[0].unk08 == NULL) {
            if (gBulletKinds[b->kind].onEnd != NULL) {
                gBulletKinds[b->kind].onEnd(&b->act);
            }
            bulletFree(b);
            continue;
        }
        held = b->act.unk2C;
        b->act.unk28 &= ~0x44000000;
        func_8015D020(&b->act);
        if (held != b->act.unk2C) {
            bulletHit(b, b->act.unk2C);
            continue;
        }
        if (gGameState[0].level != 40 && !(b->act.unk28 & 8)) {
            if (b->act.unk28 & 0x20000) {
                if (vec3DistSq(&gPlayerActor.unk34, &b->act.unk34) <=
                    (gPlayerActor.unk30 + b->act.unk30) * (gPlayerActor.unk30 + b->act.unk30)) {
                    if (b->homing & 0x10) {
                        gPlayer.unk560 = 40;
                    }
                    playerDamage(0, 1);
                    if (b->kind == 0x1A) {
                        b->act.unk24 = 1;
                    }
                }
            }
            if (b->act.unk28 & 0x140000) {
                if (vec3DistSq(&D_8029F978.unk34, &b->act.unk34) <=
                    (gPlayerActor.unk30 + b->act.unk30) * (D_8029F978.unk30 + b->act.unk30)) {
                    if (b->act.unk28 & 0x100000) {
                        func_801B0DDC();
                    } else {
                        func_801AEC14();
                    }
                }
            }
        }
        for (i = 0; i < gBulletKinds[b->kind].count; i++) {
            b->sub[i].unk0C = b->act.unk34;
        }
        if (b->act.unk22 == 0) {
            bulletFree(b);
            continue;
        }
        b->age++;
        if (gBulletKinds[b->kind].trailPtcl != 0x18) {
            o = func_801B66D4(gBulletKinds[b->kind].trailPtcl, &b->act.unk40, &D_801ED3C4, 0, 0);
            if (o != NULL) {
                o->unkE8.unk1D = D_801F19C0[b->effect + 1].r2;
                o->unkE8.unk1E = D_801F19C0[b->effect + 1].g2;
                o->unkE8.unk1F = D_801F19C0[b->effect + 1].b2;
                if (b->kind == 0x1A) {
                    o->unkE8.unk18 = o->unkE8.unk18 * 5;
                    o->unkE8.unk1A = o->unkE8.unk1A * 5;
                    o->unkE8.unk24.desc.unk08 = o->unkE8.unk24.desc.unk08 * 5;
                    o->unkE8.unk24.desc.unk0A = o->unkE8.unk24.desc.unk0A * 5;
                }
            }
        }
        if (b->homing & 8) {
            bulletFindTarget(b, &b->act.unk34);
        }
        if (b->kind == 2) {
            d.x = 4.0f;
            d.z = 0.0f;
            d.y = 0.0f;
            vec3RotateY(&d, &d, randInt(7));
            func_801AE2E8(10, &b->act.unk40, &d, b->unk163);
        }
        if (b->target == NULL) {
            continue;
        }
        if (b->kind == 0x1D) {
            d.x = ((Vec3f *)b->target)->x - b->act.unk34.x;
            d.y = ((Vec3f *)b->target)->y - b->act.unk34.y;
            d.z = ((Vec3f *)b->target)->z - b->act.unk34.z;
        } else {
            d.x = b->target->unk34.x - b->act.unk34.x;
            d.y = b->target->unk34.y - b->act.unk34.y;
            d.z = b->target->unk34.z - b->act.unk34.z;
        }
        if (b->kind == 0x1A) {
            d.y += 150.0f;
        } else if (b->kind == 0x1B) {
            d.y += 150.0f;
        }
        if (!(b->act.unk28 & 8) && b->age > gBulletKinds[b->kind].minHitAge &&
            d.x * d.x + d.y * d.y + d.z * d.z <=
                (b->target->unk30 + b->act.unk30) * (b->target->unk30 + b->act.unk30)) {
            bulletHit(b, b->target);
            continue;
        }
        if (b->age < -gBulletKinds[b->kind].minHitAge) {
            continue;
        }
        if (gBulletKinds[b->kind].fireFlags & 0x20) {
            vec3Normalize(&d);
            vec3AccScaled(&b->act.unk58, &d, gBulletKinds[b->kind].accel);
            continue;
        }
        if (gBulletKinds[b->kind].fireFlags & 0x10) {
            turn = gBulletKinds[b->kind].turnRate * b->age;
        } else {
            turn = gBulletKinds[b->kind].turnRate;
        }
        t = b->act.unk58.x * b->act.unk58.x + b->act.unk58.z * b->act.unk58.z;
        speed = sqrtf(t);
        want = angleWrap(atan2Table(d.x, d.z));
        if (speed != 0.0f) {
            b->act.unk58.x *= 1.0f / speed;
            b->act.unk58.z *= 1.0f / speed;
            cur = angleWrap(atan2Table(b->act.unk58.x, b->act.unk58.z));
        } else {
            cur = want;
        }
        diff = angleDiff(cur, want);
        if (diff > 0.0f) {
            cur = angleWrap(cur - MIN(turn, diff));
        } else if (diff < 0.0f) {
            cur = angleWrap(cur + MIN(turn, -diff));
        }
        b->act.unk58.x = sinf(cur);
        b->act.unk58.z = cosf(cur);
        stop = (gBulletKinds[b->kind].accel + ABS(b->act.unk58.y)) * b->act.unk58.y;
        t = gBulletKinds[b->kind].accel;
        stop = stop / (t * 2.0f);
        if (stop < d.y) {
            turn = t;
        } else {
            turn = -t;
        }
        if (b->age >= 0) {
            b->act.unk58.y += turn;
            b->act.unk58.x *= speed + gBulletKinds[b->kind].accel;
            b->act.unk58.z *= speed + gBulletKinds[b->kind].accel;
        }
    }
}


/* A bullet hitting t.  The footprint's unk8A is computed AFTER the unk0C,
 * unk38 and unk30 stores: each is a store through a varying struct address,
 * which makes cse forget the 150 just stored to unk2F, so the ROM re-reads it
 * (sb/lbu 0x2F at 0x801AD858) instead of folding the division to 18.
 * gEffectTime is an s32 (gloverAddEffectTime reads it with lw); passing it to
 * nmeAddEffectTime's s16 parameter is what narrows the load to `lh` of its low
 * half, 0x801F19B6.  nmeAddEffectTime sign-extends that argument itself. */
void bulletHit(Bullet *b, Actor *t) {
    Ptcl *p;

    if (t == &gPlayerActor) {
        if (b->act.unk28 & 0x20000) {
            if (b->kind == 0x1A) {
                b->act.unk24 = 1;
                func_801B9894(10, 50, 25, 1, 2);
            } else if (b->kind == 0x1B) {
                if (D_801FA750 != 0) {
                    func_80178134(0x58, &b->act.unk34, 70, 250);
                    vec3Negate(&b->act.unk58);
                    b->target = NULL;
                    p = jalloc(0x90, 1, "Footprint");
                    func_801A6844(p, &b->act.unk34, NULL, 5.0f, 8.0f, D_80297910, 5, 0x800);
                    p->unk2F = 150;
                    p->unk0C = NULL;
                    p->unk38 = 0.0f;
                    p->unk30 = 0;
                    p->unk8A = (f32)p->unk2F / 8.0;
                    p->unk20.x = 0.0f;
                    p->unk20.y = 0.0f;
                    p->unk20.z = -1.0f;
                    vec3RotateQuat(&p->unk20, &p->unk20, &gPlayerActor.unk9C);
                    func_801A69F8(p);
                    if (D_80269F40[0] != NULL) {
                        D_80269F40[0]->unk26 = 200;
                    }
                    return;
                } else {
                    b->act.unk24 = 1;
                    b->act.unk58.x = b->act.unk58.y = b->act.unk58.z = 0.0f;
                    func_801B9894(10, 50, 25, 1, 2);
                }
            }
            playerDamage(0, 1);
        }
    } else if (t == &D_8029F978) {
        if (b->act.unk28 & 0x100000) {
            func_801B0DDC();
        } else if (b->act.unk28 & 0x40000) {
            func_801AEC14();
        }
    }
    if (gBulletKinds[b->kind].onEnd != NULL) {
        gBulletKinds[b->kind].onEnd(&b->act);
    }
    switch (b->effect) {
    case 1:
        if (t->unkD4 != NULL && t->unkD4->unk02 != -1) {
            nmeAddEffectTime(t, 1, 50);
        } else if (t == &gPlayerActor) {
            gloverAddEffectTime(b->effect);
        }
        break;
    case 0:
    case 2:
        if (t->unkD4 != NULL && t->unkD4->unk02 != -1) {
            nmeAddEffectTime(t, b->effect, gEffectTime);
        } else if (t == &gPlayerActor) {
            gloverAddEffectTime(b->effect);
        }
        break;
    case 15:
        break;
    default:
        if (t != &D_8029F978 || D_801EFCFC == 0) {
            func_8018C700(b->effect, b->unk15E);
        }
        break;
    }
    if (b->kind != 0xB) {
        bulletFree(b);
    }
}

/* Picks the bullet's target. For a kind-0x1D bullet unk164 ends up holding a
 * POSITION, not an actor: the nearest enemy's is turned into &actor->unk34
 * (`addiu 0x34` on the stored pointer at 0x801ADCDC) and a group element's
 * &spr.unk0C is stored as is (0x801ADD44). */
void bulletFindTarget(Bullet *b, Vec3f *pos) {
    f32 best;
    f32 d;
    s32 i;
    GaribGp *g;
    Garib *p;

    if (b->homing & 1) {
        b->target = &D_8029F978;
    } else if (b->homing & 2) {
        if (b->kind != 0x1A || b->age == 0) {
            b->target = &gPlayerActor;
        }
    } else if (b->homing & 4) {
        best = 1000000000.0f;
        b->target = NULL;
        for (i = 0; i < gNmeCount; i++) {
            if ((gNmes[i].actor.unk20 < 0x2C && b->kind != 0x1D) ||
                (b->kind == 0x1D && gNmes[i].actor.unk30 <= D_801EEC14[0])) {
                if (gNmes[i].actor.unk22 != 0 && gNmes[i].actor.unk22 != 2 &&
                    gNmes[i].ai.effectTime[0] == 0 && gNmes[i].ai.effectTime[2] == 0) {
                    d = vec3DistSq(&gNmes[i].actor.unk34, &gPlayerActor.unk34);
                    if (d < best) {
                        best = d;
                        b->target = &gNmes[i].actor;
                    }
                }
            }
        }
        if (b->kind == 0x1D) {
            if ((D_801F19B0 * D_801F1998) * (D_801F19B0 * D_801F1998) < best) {
                b->target = NULL;
            } else {
                b->target = (Actor *)&b->target->unk34;
            }
            for (g = D_802993A0.sentinel.next; g != &D_802993A0.sentinel; g = g->next) {
                for (p = g->list.sentinel.next; p != &g->list.sentinel; p = p->next) {
                    if (p->unk0D != 0) {
                        d = vec3DistSq(&p->unk18.unk0C, &gPlayerActor.unk34);
                        if (d < best) {
                            best = d;
                            b->target = (Actor *)&p->unk18.unk0C;
                        }
                    }
                }
            }
            if ((D_801F19B0 * D_801F1998) * (D_801F19B0 * D_801F1998) < best) {
                b->target = NULL;
            }
        }
    }
}

/* A hit of kind idx on the enemy whose actor is t: adds delta to that enemy's
 * tally and acts on it.  BulletKind 0 stops its two sounds.  BulletKind 2 copies the
 * unk48 of the actor's behaviour record into the unk1C of one of its
 * collision spheres (the first for actor kinds 0x21 and 0x26; the last in
 * level 0x17) and clears the tally
 * -- except that in level 0x17 an actor that is not kind 0x28 stands for
 * enemy 0: it gets the copy only once enemies 1 and 2 have a zero tally, and
 * until then its own tally is pinned at 50.
 *
 * 0x8029999C, which the ROM forms once and keeps in $a1, is
 * &gNmes[0].ai.effectTime; the loop's 0x802999B0 is &gNmes[0].sfx,
 * which cse derives from it (`addiu $s3,$a1,0x14`).  The loop is
 * nmeEffectEnd's, member for member.
 *
 * The clearing store is written in both arms that reach it, and with [idx],
 * not [2].  The ROM's `addu $v0,$v0,$a1 / sh $zero,0x4($v0)` reuses the base
 * register of the += at the top, which cse can only do along a path it
 * follows from there: one shared statement behind the if/else sits after a
 * label with two predecessors, starts a new cse block and forms its address
 * afresh (122/129).  Along that path cse also knows idx == 2 from the
 * switch's own `bne`, so the index folds to the displacement 4.  The store
 * of 50 has the same spelling and comes out with the full index arithmetic
 * (`sll 16 / sra 15`) because its block is entered from two tests.  jump2
 * then merges the two identical tails.
 *
 * `case 1: break;` is the middle node of the three-node tree the ROM tests
 * (`beq 1`, `slti 2`, then 2 and 0), as in nmeEffectEnd below -- here all
 * three values are the ROM's. */
void nmeAddEffectTime(Actor *t, s16 idx, s16 delta) {
    s32 i;

    if (t->unk20 != 0x1F) {
        gNmes[t->unkD4->unk02].ai.effectTime[idx] += delta;
        switch (idx) {
        case 2:
            if (gGameState[0].level == 0x17) {
                if (t->unk20 == 0x28) {
                    t->unkD8->unk058[7].unk1C = t->unkD0->unk48;
                    gNmes[t->unkD4->unk02].ai.effectTime[idx] = 0;
                } else if (gNmes[1].ai.effectTime[2] == 0 && gNmes[2].ai.effectTime[2] == 0) {
                    gNmes[0].actor.unkD8->unk058[7].unk1C = gNmes[0].actor.unkD0->unk48;
                    gNmes[0].ai.effectTime[2] = 0;
                } else {
                    gNmes[t->unkD4->unk02].ai.effectTime[idx] = 50;
                }
            } else if (t->unk20 == 0x21 || t->unk20 == 0x26) {
                t->unkD8->unk058[0].unk1C = t->unkD0->unk48;
                gNmes[t->unkD4->unk02].ai.effectTime[idx] = 0;
            }
            break;
        case 0:
            for (i = 0; i < 2; i++) {
                if (gNmes[t->unkD4->unk02].sfx[i].handle != 0) {
                    func_80178704(&gNmes[t->unkD4->unk02].sfx[i]);
                }
            }
            break;
        case 1:
            break;
        }
    }
}


/* The i == 4 test is spelled inverted -- `if (i != 4) { table } else { call }`
 * -- because the ROM reaches the call arm by a TAKEN branch and falls through
 * into the table arm with an explicit `j` past it. The natural
 * `if (i == 4) { call } else { table }` puts the table store into a `bnel`
 * annulled slot instead: 57/65, same length and same multiset. */
void gloverAddEffectTime(s16 arg0) {
    s32 i;

    gPlayer.unk540[arg0] += gEffectTime;
    if (arg0 == 2) {
        if (D_8029F978.unk2C == &gPlayerActor) {
            playerSetState(9);
            gPlayer.unk23 = 0;
            D_8029F978.unk2C = NULL;
        }
        for (i = 0; i < 15; i++) {
            if (gPlayerStats[i + 5] >= 41) {
                if (i < 7 || i > 12) {
                    if (i != 4) {
                        gPlayerStats[i + 5] = 40;
                    } else {
                        func_8018D39C(4);
                        gPlayer.unk510 = 0;
                    }
                }
            }
        }
    }
}

/* THE THIRD CASE LABEL IS RECOVERED; ITS VALUE IS NOT.  gcc 2.7's
 * balance_case_nodes only splits a case list when it holds MORE than two nodes
 * (stmt.c, `if (i > 2)`), so a switch with just `case 0` and `case 1` emits a
 * linear tree -- `beq x,0` then `beq x,1` -- and cannot produce the ROM's
 * `beq x,1`, then a `x > 1` bound test, then `bne x,0` falling into case 0.
 * That shape needs three nodes with 1 as the middle one, and the third node's
 * body must be EMPTY, because the emitted code has no third body and the
 * third equality test has collapsed into the default.  Both of those are
 * facts about the source.
 *
 * What the codegen cannot tell you is the third label's VALUE: the root's
 * high bound is 1 for any v > 1, so the bound test is `slti x,2` either way
 * and the case's own test is deleted because its label is the default's.
 * Measured: `case 2` and `case 5` both give 78/78.  2 is the smallest
 * consistent choice, not a recovered constant.
 *
 * The five field references are written out rather than going through a
 * `SfxSlot *` local, and that is an instruction-count argument: the ROM gives each
 * field its own lui/addu/load off a shared index register, which is what five
 * references to five DIFFERENT members produce (five pseudos with one use
 * each, so combine folds every %lo back into its own instruction).  A single
 * `SfxSlot *s = &...sfx[i]` is one pseudo with five uses, no fold, one base
 * register -- nine words shorter than the ROM. */
void nmeEffectEnd(Nme *o, s16 arg1) {
    s32 i;

    switch (arg1) {
    case 0:
        if (gNmes[o->actor.unkD4->unk02].actor.unk20 != 0x20) {
            for (i = 0; i < 2; i++) {
                if (gNmes[o->actor.unkD4->unk02].sfx[i].vol != 0) {
                    func_801785E0(&gNmes[o->actor.unkD4->unk02].sfx[i],
                                  gNmes[o->actor.unkD4->unk02].sfx[i].unk12,
                                  gNmes[o->actor.unkD4->unk02].sfx[i].vol,
                                  gNmes[o->actor.unkD4->unk02].sfx[i].unk14,
                                  gNmes[o->actor.unkD4->unk02].sfx[i].unk10);
                }
            }
        }
        break;
    case 1:
        nmeKill(&gNmes[o->actor.unkD4->unk02]);
        break;
    case 2:
        break;
    }
}

/* The parameter really is s16 here -- the ROM sign-extends it with sll/sra
 * before the compare. Contrast func_801B5458, where an s16 parameter is
 * excluded because the sign extension would steal a delay slot. */
void func_801AE204(s16 arg0) {
    if (arg0 == 2) {
        if (gPlayer.otherGlove != 0) {
            playerRestoreGlove();
        }
    }
}

/* n->unk164 is loaded once and compared against both addresses, which are
 * hoisted into $s4/$s3 because the loop contains a call. */
void bulletFreeHoming(void) {
    Bullet *n;
    Bullet *next;

    for (n = gBullets.sentinel.prev; n != &gBullets.sentinel; n = next) {
        next = n->prev;
        if (n->target == &gPlayerActor || n->target == &D_8029F978 ||
            gGameState[0].level == 0x1C) {
            bulletFree(n);
        }
    }
}

/* A particle of kind arg0 with a short life, sunk by 5.  arg3 is not read,
 * and it is a parameter all the same: all four callers in the ROM load $a3
 * for it (bulletUpdateAll here, lb at 0x801AD2F8; playerCompanionsUpdate twice and
 * func_801AEE04 with `addiu $a3,$a3,-0x3E8` ahead of the jal).  s32 is the
 * type playerCompanionsUpdate's calls were measured with: code_80165340.c is
 * byte-identical with this prototype in scope and with the unprototyped
 * declaration it kept while this one had three parameters. */
void func_801AE2E8(s16 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3) {
    Pcl *p = func_801B66D4(arg0, arg1, arg2, 0, 0);

    if (p != NULL) {
        p->unkE8.unk24.unk10 = 0xF;
        p->unkE8.unk24.desc.unk0E = 0xF;
        p->act.unk28 = p->act.unk28 | 1;
        p->act.unk34.y = p->act.unk34.y - 5.0f;
    }
}

void bulletFlash(Vec3f *pos) {
    Pcl *p;

    p = func_801B66D4(9, pos, &D_801ED3C4, 0, 0);
    if (p != NULL) {
        p->unkE8.unk1D = 0;
        p->unkE8.unk1E = 0xA0;
        p->unkE8.unk1F = 0xFF;
        p->unkE8.unk18 = p->unkE8.unk18 * 4;
        p->unkE8.unk1A = p->unkE8.unk1A * 4;
        p->unkE8.unk24.desc.unk0A = p->unkE8.unk24.desc.unk0A * 0.5;
        p->unkE8.unk24.desc.unk05 = 5;
        p->act.unk24 = 12;
        p->unkE6 = 12;
        p->unkE8.unk24.unk10 = 6;
        p->unkE8.unk24.desc.unk0E = 6;
        p->unkE8.unk24.desc.unk08 = p->unkE8.unk24.desc.unk08 * 4;
    }
    p = func_801B66D4(0xB, pos, &D_801ED3C4, (s32)&p->unkE8, 0);
    if (p != NULL) {
        p->unkE8.unk18 = p->unkE8.unk18 * 4;
        p->unkE8.unk1A = p->unkE8.unk1A * 4;
        p->unkE8.unk24.desc.unk0A = p->unkE8.unk24.desc.unk0A * 0.5;
        p->unkE8.unk24.desc.unk05 = 5;
        p->act.unk24 = 12;
        p->unkE6 = 12;
        p->unkE8.unk24.unk10 = 6;
        p->unkE8.unk24.desc.unk0E = 6;
        p->unkE8.unk24.desc.unk08 = p->unkE8.unk24.desc.unk08 * 4;
    }
}
