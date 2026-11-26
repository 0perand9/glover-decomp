/*
 * code_801A8E30 -- vram 0x801A8E30-0x801AE510, 43 functions, 22240 bytes.
 *
 * Object 9 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 45, ROM 0xC200..0xC570
 * (vram 0x8010B200..0x8010B570).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B224 is referenced by func_801A9054 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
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
 * The five functions decompiled before the carve still name their pooled f32s
 * as externs (D_8010B38C, D_8010B544, ...).  That links and is byte-exact, but
 * it is not what the original source said, and it costs a hand-written
 * standalone pragma plus a force_not_migration:True entry per literal to keep
 * the bytes in the run.  Writing the literal in the function is the better
 * spelling now that it is available; the externs are left alone only because
 * each change has to be re-verified.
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

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

/* THE TWO RECORD TYPES IN THIS OBJECT, and why there are two.
 *
 * Every function between func_801AA74C and func_801ACBD0 is reached only
 * through a table of 0xC0-byte per-kind records in .data around 0x801F1168 --
 * none of them is the target of a `jal` anywhere in the ROM.  Slot 0 of that
 * record (offset +0) and slot 1 (offset +4) hold two different handlers, and
 * they do NOT take the same argument type:
 *
 *   slot 0   func_801AAC30 rec+0, func_801AABD0 rec+1, func_801AAB10 rec+2,
 *            func_801AAC00 rec+5, func_801AAA98 rec+6, func_801AA8A8 rec+7,
 *            func_801AA8D4 rec+8, func_801AA74C rec+9, func_801AADDC rec+10,
 *            func_801AAB3C rec-9, func_801AAB88 rec-2, func_801AACD4 rec-5,
 *            func_801AAD50 rec-16/-10/-4, func_801AADFC rec-8
 *   slot 1   func_801AB58C rec+0, func_801AB0AC rec+1, func_801AB404 rec+4,
 *            func_801AB140 rec+5, func_801AB2F0 rec+7, func_801AAFC8 rec+8,
 *            func_801AB0A4 rec+9, func_801AB88C rec+10, func_801ABD38 rec-3,
 *            func_801AC2F4 rec-5, func_801AC398 rec-6, func_801AC518 rec-7,
 *            func_801ACBD0 rec-8
 *
 * The two slots' handlers disagree about where the position vector is by
 * exactly 8 bytes.  func_801AAA98 (slot 0) hands arg0+0x34 to func_80178134,
 * which passes it straight to func_80148EBC; func_80148EBC reads +0x0, +0x4
 * and +0x8 off both its arguments, so that IS a Vec3.  func_801AB2F0 (slot 1)
 * hands arg0+0x3C to the same two functions.  Both cannot be the Vec3 of one
 * struct -- and 8 is the size of the list links, which func_801A8E54 puts at
 * +0x00/+0x04 of the record it links into D_8029F210, whose kind byte
 * func_801AB2F0 also reads at +0x161.
 *
 * So: Obj is the list node, Body is the record starting 8 bytes in, slot 0
 * takes a Body * and slot 1 takes an Obj *.  Everything else falls out and
 * cross-checks: Obj+0x2C (func_801AB2F0, func_801AC2F4) is Body+0x24
 * (func_801AAD50); Obj+0x40 (func_801AC2F4) is Body+0x38, the y of the
 * position; Obj+0x60/+0x68 (func_801AAFC8) are Body+0x58/+0x60, the x and z
 * of one 12-byte vector; Obj+0xDC (func_801AB2F0) is Body+0xD4.
 *
 * The codegen cannot distinguish Body * from Obj * on its own -- both are
 * pointers and the offsets just shift -- so this is recovered from the table
 * and from func_80148EBC's own body, not from a score. */
/* Body.ctl points at this: func_801AB2F0 decrements +0x00 and func_801AE0CC
 * indexes a table by +0x02. */
typedef struct Ctl {
    /* 0x00 */ s8 unk00;
    /* 0x01 */ u8 unk01;
    /* 0x02 */ s8 unk02;
} Ctl;

/* The 0x38-byte sub-record, two per Body.  func_801A8EF8 walks them as an
 * array -- "addiu $s1,$s1,0x38" off Obj+0xEC with a per-kind count -- and
 * func_801AA8D4 initialises sub[0].unk2C/unk2E and sub[1].unk2C/unk2E with
 * the same two expressions, which is what fixes the element size and the
 * field offsets inside it. */
typedef struct Sub2 {
    /* 0x00 */ u8 unk00[0x14];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ u8 unk18[0xD];
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ u16 unk28;
    /* 0x2A */ u16 unk2A;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ s16 unk30;
    /* 0x32 */ u8 unk32[6];
} Sub2;

typedef struct Body {
    /* 0x000 */ u8 unk000[0x18];
    /* 0x018 */ s16 unk018;
    /* 0x01A */ u8 unk01A[2];
    /* 0x01C */ s16 unk01C;
    /* 0x01E */ u8 unk01E[2];
    /* 0x020 */ u32 unk020;
    /* 0x024 */ s16 unk024;
    /* 0x026 */ u8 unk026[2];
    /* 0x028 */ u32 flags;
    /* 0x02C */ u8 unk02C[4];
    /* 0x030 */ f32 radius;
    /* 0x034 */ Vec3 pos;
    /* 0x040 */ Vec3 unk040;
    /* 0x04C */ u8 unk04C[0xC];
    /* 0x058 */ Vec3 vel;
    /* 0x064 */ u8 unk064[4];
    /* 0x068 */ f32 unk068;
    /* 0x06C */ u8 unk06C[0x60];
    /* 0x0CC */ Ctl *ctl;
    /* 0x0D0 */ u8 unk0D0[4];
    /* 0x0D4 */ s8 *unk0D4;
    /* 0x0D8 */ struct Owner *unk0D8;
    /* 0x0DC */ u8 unk0DC[2];
    /* 0x0DE */ s16 unk0DE;
    /* 0x0E0 */ u8 unk0E0[4];
    /* 0x0E4 */ Sub2 sub[2];
    /* 0x154 */ s16 unk154;
    /* 0x156 */ u8 unk156[3];
    /* 0x159 */ u8 kind;
    /* 0x15A */ u8 unk15A[2];
    /* 0x15C */ void *unk15C;
    /* 0x160 */ u8 unk160[4];
    /* 0x164 */ s32 unk164;
    /* 0x168 */ u8 unk168[0x14];
} Body;

typedef struct Obj {
    /* 0x000 */ struct Obj *prev;
    /* 0x004 */ struct Obj *next;
    /* 0x008 */ Body body;
} Obj;

typedef struct Owner {
    /* 0x000 */ u8 unk000[0x188];
    /* 0x188 */ u8 unk188;
    /* 0x189 */ u8 unk189;
} Owner;

/* Circular doubly-linked registry with an embedded sentinel, the shape the
 * whole main1f region is built out of -- (Obj *)&D_8029F210 is itself a usable
 * node, so the list is never null-checked.
 *
 * count is a member and not a free-standing global, and here that is settled
 * by codegen rather than by analogy: func_801A8E54 increments it, and the
 * member declaration reaches 41/41 while "extern s32 D_8029F394;" reaches
 * 33/41 -- as a non-struct scalar the load floats above the four link stores
 * made through the Obj pointer, which is exactly the MEM_IN_STRUCT_P rule. */
typedef struct ListM {
    /* 0x000 */ Obj sentinel;
    /* 0x184 */ s32 count;
} ListM;

/* One field of a 0xC0-byte per-kind record indexed by Body.kind: the ROM's
 * index is kind * 0xC0 (sll 1 / addu / sll 6). Spelling it as
 * "extern f32 D_801F03B8[]" indexed [kind * 48] gives the same three
 * instructions but allocates 8 bytes of frame vars nothing reads, which is
 * 8 bytes more than func_801AAFC8's frame. */
typedef struct Kind {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8 unk04[0xBC];
} Kind;

/* The SAME 0xC0-byte per-kind record as Kind, but named off its true base
 * D_801F0344 so the s16 count at the record's offset 0 can be read.  The f32
 * the other functions reach through D_801F03B8 is this record at +0x74
 * (0x801F03B8 - 0x801F0344 = 0x74).  func_801A8EF8 indexes it by
 * Body.kind * 0xC0 (sll 1 / addu / sll 6) exactly as Kind is indexed. */
typedef struct KindCount {
    /* 0x00 */ s16 count;
    /* 0x02 */ u8 pad[0xBE];
} KindCount;

/* The block whose base address func_801AAC30 keeps in one register.  Its
 * extent, 0x80290300..0x802903B3, is established in src/code_801AE510.c:
 * func_801AAC30 reaches +0xC and +0x30 off 0x80290300 and func_801B13CC
 * reaches the same two addresses as -0xA4 and -0x80 off 0x802903B0.  +0xC is
 * a Vec3: func_801AAA98 hands it to func_80148EBC. */
typedef struct Blk {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[8];
    /* 0x00C */ Vec3 unk00C;
    /* 0x018 */ u8 unk018[0x18];
    /* 0x030 */ u8 unk030[0x18];
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8 unk04C[4];
    /* 0x050 */ f32 unk050;
    /* 0x054 */ f32 unk054;
    /* 0x058 */ u8 unk058[0x4C];
    /* 0x0A4 */ void *unk0A4;
    /* 0x0A8 */ u8 unk0A8[4];
    /* 0x0AC */ void *unk0AC;
    /* 0x0B0 */ u8 *unk0B0;
} Blk;

/* Not two bare pointers: func_801B13CC reads and writes unk00 and the ROM
 * materialises the address into a register, which a bare scalar never does.
 * See the note in src/code_801AE510.c. */
typedef struct Hud {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ u8 *unk08;
} Hud;

/* The 0x300-stride table func_801AE0CC indexes by Body.ctl->unk02.  The
 * subs[] array is at +0x2C8 and its element size 0x1C comes from the loop's
 * own "addiu $s0,$s0,0x1C". */
typedef struct Sub {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8 unk0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u8 unk18[4];
} Sub;

typedef struct Stage {
    /* 0x000 */ u8 unk000[0x20];
    /* 0x020 */ s16 unk020;
    /* 0x022 */ u8 unk022[0x2A6];
    /* 0x2C8 */ Sub subs[2];
} Stage;

/* Only unk02C is reached from this object; the full record, its base at
 * 0x8029F978 and why it is not 0x8029F9A0 are in src/code_801AE510.c. */
typedef struct World {
    /* 0x000 */ u8 unk000[0x28];
    /* 0x028 */ u32 flags;
    /* 0x02C */ void *unk02C;
    /* 0x030 */ u8 unk030[0xA4];
} World;

/* The registry code_801B4010 owns; func_801AC2F4 walks it. */
typedef struct NodeJ {
    /* 0x00 */ struct NodeJ *prev;
    /* 0x04 */ struct NodeJ *next;
    /* 0x08 */ u8 unk08[0x34];
} NodeJ;

typedef struct ListJ {
    /* 0x00 */ NodeJ sentinel;
    /* 0x3C */ s32 count;
} ListJ;

extern ListM D_8029F210;
extern ListJ D_80299250;
extern Blk D_80290300;
extern Kind D_801F03B8[];

extern KindCount D_801F0344[];
extern World D_8029F978;
extern Stage D_802996E8[];
extern Body *D_802900C8;
extern u16 D_80290118[];
extern s32 D_8029019C[];
extern s32 D_801F19B4;
extern s32 D_802900E8;
extern u8 D_8028FBFB;
extern Hud D_8028FAC8;
extern s32 D_8029F970;
extern s32 D_8029F43C;
extern s32 D_8029F460;
extern s16 D_8029011E;
extern s32 D_801F19B8;
extern s32 D_801F19BC;
extern s8 D_801E7531;
extern f32 D_801F1A78;
extern f32 D_801F1A50;
extern f32 D_801F1A54;
extern f32 D_8010B38C;
extern f32 D_8010B3A8;
extern f32 D_8010B544;
extern u8 D_801ED3C4[];
extern u8 D_802902D8[];

void func_80173F6C(s32 arg0);
void func_801743A8(s32 arg0, s32 arg1);
s32 func_80147000(s32 arg0);
f32 func_80148EBC(Vec3 *a, Vec3 *b);
void func_80176AFC(void);
void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
void func_801B7344(Vec3 *arg0, s32 arg1, f32 arg2);
void func_801B7494(Vec3 *arg0, s32 arg1, f32 arg2);
void func_801B7764(Vec3 *arg0, s32 arg1, s32 arg2);
Obj *func_801B66D4(s32 arg0, Vec3 *arg1, u8 *arg2, s32 arg3, s32 arg4);
s32 func_801B5F74(Body *arg0, NodeJ *arg1, s32 arg2);
void func_80148D50(Vec3 *a, Vec3 *b, f32 t);
void func_80167604(s32 arg0);
void func_8018D39C(s32 arg0);
void func_8018E260(s32 arg0);
void func_80195D50(Stage *arg0);
void func_801785E0(Sub *arg0, s16 arg1, s16 arg2, s32 arg3, s32 arg4);
void func_8014915C(Vec3 *dst, Vec3 *src, f32 arg2, s32 arg3);
void func_80189E78(Vec3 *arg0, Vec3 *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6,
                   s32 arg7, f32 arg8, f32 arg9);
f32 sqrtf(f32 x);
void func_8014ACB4(Sub2 *arg0);
void func_80178704(u8 *arg0);
void func_801490AC(Vec3 *arg0, Vec3 *arg1, f32 arg2);
void func_8014D61C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_801BA0E0(Vec3 *arg0, f32 arg1, f32 arg2, s32 arg3, f32 arg4, f32 arg5);
void func_801B9974(Vec3 *arg0, s32 arg1, f32 arg2, f32 arg3, s32 arg4, s32 arg5);
void func_801625F0(Body *arg0, s32 arg1);
void func_80141720(Obj **arg0);

/* arg3 is an f32, and o32 puts the fourth argument in $a3 as a word, which is
 * why the ROM materialises the constant with lui (plus ori when the low half
 * is non-zero) instead of loading it from a pool. Getting the prototype lost
 * makes cc1 pass a double instead: two swc1 to the stack and a pooled
 * constant, 0/11. */
void func_801B70F8(Vec3 *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_801B362C(Body *arg0, s32 arg1, s32 arg2, f32 arg3);

Obj *func_801AA5BC(s32 arg0);
void func_801A96A8(Obj *arg0, s32 arg1, s32 arg2);
void func_801AA8D4(Body *b);
void func_801A8EF8(Obj *n);

/* Same forced chained assignment as func_801A6820; see the note there. */
void func_801A8E30(void) {
    D_8029F210.sentinel.prev = D_8029F210.sentinel.next = &D_8029F210.sentinel;
    D_8029F210.count = 0;
}

/* Appends ahead of the tail and then bumps one of two per-kind tallies. The
 * two equality tests per arm are both evaluated -- cc1's simple_operand_p
 * turns the "||" into a non-short-circuit TRUTH_OR, which is where the pair of
 * xori/sltiu/or comes from.
 *
 * Declared non-static __inline because func_801AA8D4 has this whole body
 * open-coded, link stores and both tallies, and the out-of-line copy still has
 * to exist at 0x801A8E54 for the rest of the game to call.  Same construct and
 * same reason as func_80189040 in src/code_80188F90.c. */
__inline void func_801A8E54(Obj *n) {
    Obj *tail = D_8029F210.sentinel.prev;

    n->next = tail;
    n->prev = tail->prev;
    tail->prev->next = n;
    tail->prev = n;
    D_8029F210.count++;
    if (n->body.kind == 0xB || n->body.kind == 0x19) {
        D_801F19B8++;
    } else if (n->body.kind == 0xC || n->body.kind == 0x1C) {
        D_801F19BC++;
    }
}

/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 45, ROM
 * 0xC200..0xC570): the unreferenced 0x24-byte "$Revision:" pair every source
 * file in this ROM emits.  Nothing points at it, so rodata migration cannot
 * place it and splat drops it wherever its own ordering falls.  It has to lead
 * the file's rodata by hand or every later literal in the run is emitted 0x24
 * bytes early.  Everything below is in ascending rodata order for the same
 * reason: within an owned block the order of the units in this .c IS the order
 * of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B200.s")

/* Unlinks a node from the D_8029F210 registry: the exact inverse of the inline
 * append func_801A8E54 above, built from the same two-tally kind test.  The
 * leading "n->prev != NULL" guard is the ROM's `lw $v0,0($a0); beqz` -- a node
 * already unlinked has prev cleared (this function clears it at the end), so
 * the guard skips the whole body for one.
 *
 * Why the byte-correct spelling:
 *   - The kind decrements are character-for-character the same construct as
 *     func_801A8E54's increments: cc1's simple_operand_p turns the "||" into a
 *     non-short-circuit TRUTH_OR, so both equality tests are evaluated and the
 *     second xori rides in the delay slot of the first arm's branch.
 *   - D_8029F210.count-- is a struct member read-modify-write, so cc1
 *     materialises the address once (`la $a0,%lo(D_8029F394)`) and does lw/sw
 *     off it -- the "two or more refs to one member address" row of the
 *     addressing table.  A bare scalar would emit lui/%hi twice.
 *   - The loop bound D_801F0344[n->body.kind].count is re-read every iteration
 *     (the ROM reloads n, re-reads kind, recomputes the kind*0xC0 index and
 *     the lh each pass), which is a `for (i=0; i<...count; i++)` with the count
 *     expression in the condition, not hoisted.
 *   - func_80141720 takes &n, which is what forces the parameter to the stack
 *     slot at 0x28($sp) -- the `sw $a0,0x28($sp)` in the opening beqz's delay
 *     slot and every later `lw ...,0x28($sp)` reload.
 *   - n->prev = NULL is the `sw $zero,0x0($v0)` reorg pulls into the final
 *     jal's delay slot. */
void func_801A8EF8(Obj *n) {
    s32 i;

    if (n->prev != NULL) {
        if (n->body.kind == 0xB || n->body.kind == 0x19) {
            D_801F19B8--;
        } else if (n->body.kind == 0xC || n->body.kind == 0x1C) {
            D_801F19BC--;
        }
        n->next->prev = n->prev;
        n->prev->next = n->next;
        D_8029F210.count--;
        for (i = 0; i < D_801F0344[n->body.kind].count; i++) {
            func_8014ACB4(&n->body.sub[i]);
        }
        func_80178704(n->body.unk160);
        func_801625F0(&n->body, -1);
        n->prev = NULL;
        func_80141720(&n);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A9054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A96A8.s")

/* "Bullet\0\0" at 0x8010B364 plus the first half of the 0.7 double at
 * 0x8010B36C.  Nothing in .text references either -- the name is reached
 * through the per-kind record table in .data -- so both are standalone. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B364.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B368.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA5BC.s")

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
void func_801AA74C(Body *b) {
    Vec3 sp28;
    s32 i;
    s32 a;
    s32 c;

    func_80178134(0x3E, &b->pos, 100, 160);
    for (i = 0; i < 5; i++) {
        sp28.x = 0.0f;
        sp28.z = 0.0f;
        sp28.y = 40.0f;
        func_8014915C(&sp28, &sp28, (f32) func_80147000(0x40) / 10.0, 2);
        sp28.x += b->pos.x;
        sp28.y += b->pos.y;
        sp28.z += b->pos.z;
        a = (func_80147000(0x60) - 0x60) & 0xFF;
        c = (func_80147000(0x60) - 0x60) & 0xFF;
        func_80189E78(&b->pos, &sp28, a, c, (func_80147000(0x60) - 0x60) & 0xFF, 8, 2, 0x16,
                      6.0f, 1.0f);
    }
}

void func_801AA8A8(Body *b) {
    func_801B70F8(&b->pos, 3, 0, 5.0f);
}

/* Spawns two of kind 4 at the caller's position and links each in.  This is
 * the function that CONFIRMS the Body/Obj split independently of the vtable:
 * it copies arg0+0x34/0x38/0x3C into ret+0x3C/0x40/0x44, i.e. a Body's
 * position into an Obj's, and the 8-byte shift is visible in one instruction
 * stream.  The three velocity stores at ret+0x60/0x64/0x68 likewise pin
 * Body.vel to a 12-byte vector rather than two f32s with a hole. */
void func_801AA8D4(Body *b) {
    s32 i;

    func_80178134(0x6A, &b->pos, 100, 128);
    for (i = 0; i < 2; i++) {
        Obj *o = func_801AA5BC(4);

        o->body.pos = b->pos;
        o->body.vel.x = func_80147000(7) - 3;
        o->body.vel.y = func_80147000(7) - 3;
        o->body.vel.z = func_80147000(7) - 3;
        func_801A96A8(o, 0, 0);
        func_801A8E54(o);
        o->body.sub[0].unk2C = func_80147000(0x100) + 0xC4;
        o->body.sub[0].unk2E = func_80147000(0x38) + 0xDC;
        o->body.sub[1].unk2C = func_80147000(0x100) + 0xC4;
        o->body.sub[1].unk2E = func_80147000(0x38) + 0xDC;
        o->body.flags = o->body.flags & ~0x20000;
    }
}

void func_801AAA98(Body *b) {
    Vec3 *pos = &b->pos;

    func_80178134(0x6A, pos, 100, 128);
    func_801B7344(pos, 5, 1.0f);
    if (func_80148EBC(&D_80290300.unk00C, pos) < D_8010B38C) {
        func_801743A8(2, 1);
    }
}

void func_801AAB10(Body *b) {
    func_801B362C(b, D_8029F970, 5, 1.0f);
}

void func_801AAB3C(Body *b) {
    Vec3 *pos = &b->pos;

    func_80178134(22, pos, 100, 128);
    func_80178134(31, pos, 50, 128);
}

void func_801AAB88(Body *b) {
    Vec3 *pos = &b->pos;

    func_801B7764(pos, 5, 19);
    func_80178134(31, pos, 100, 128);
}

void func_801AABD0(Body *b) {
    func_801B362C(b, D_8029F43C, 10, 1.8f);
}

/* Character-identical to func_801AABD0; they really are two functions. */
void func_801AAC00(Body *b) {
    func_801B362C(b, D_8029F43C, 10, 1.8f);
}

/* blk is a real local: the ROM keeps &D_80290300 in one register and reaches
 * flags, +0xC and +0x30 off it. Spelling the three references straight off the
 * symbol folds each %lo back into its own instruction and comes out one word
 * long, because combine only declines the fold when a single pseudo has more
 * than one use -- and three references to three different members are three
 * pseudos with one use each. */
void func_801AAC30(Body *b) {
    Blk *blk;

    if (D_802900C8 == b) {
        func_80173F6C(1);
        blk = &D_80290300;
        D_8028FAC8.unk00 = (u8 *)&blk->unk00C;
        D_8028FAC8.unk08 = blk->unk030;
        blk->flags = blk->flags & ~0x4000;
        func_801743A8(2, 1);
    }
    func_801B362C(b, D_8029F460, 10, 1.8f);
    func_80178134(0x88, &b->pos, 0xFF, 0x28);
}

void func_801AACD4(Body *b) {
    if (func_80147000(10) < 5) {
        if (D_801E7531 == 13) {
            if (func_80147000(10) < 5) {
                func_80178134(2, &b->pos, 0x50, 0x96);
            }
        }
        func_801B7494(&b->pos, 1, 2.0f);
    }
}

void func_801AAD50(Body *b) {
    Obj *p = func_801B66D4(0xB, &b->unk040, D_801ED3C4, 0, 0);

    if (p != NULL) {
        p->body.sub[0].unk25 = 2;
        p->body.sub[0].unk14 = p->body.sub[0].unk14 * 3;
        p->body.sub[0].unk16 = p->body.sub[0].unk16 * 3;
        p->body.unk01C = 0;
        p->body.unk0DE = 0;
        p->body.sub[0].unk2A = p->body.sub[0].unk2A * 3;
        p->body.sub[0].unk28 = p->body.sub[0].unk28 * 3;
    }
}

void func_801AADDC(Body *b) {
    func_801AA8D4(b);
}

/* func_801AAA98's own pooled 0.2f.  That function is already C and names the
 * constant as an extern, so there is no .s for the bytes to ride along in and
 * migration would drop them: linker_scripts/symbol_addrs.txt blocks migration
 * and they come in here, at the address they occupy in the run. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B38C.s")

/* Spawns a burst of six randomised effects at this body's position, then fires
 * off a fixed sequence of follow-up effects/sounds.
 *
 * Pooled-constant note: every float here is written as a literal, never as an
 * extern.  The .text match depends on it -- the SN compiler loads a literal and
 * a named `extern const f32` into different FP registers, so naming these would
 * desync the whole function.  fixup_asm emits them into .late_rodata, and they
 * land at D_8010B390 (the double 10.0), D_8010B398 (4.0f), D_8010B39C (10.0f),
 * D_8010B3A0 (25.0f) and D_8010B3A4 (0.2f) -- exactly the run addresses the old
 * func_801AADFC.s carried.  The emission order is first-reference order, which
 * is why the division's double 10.0 must be computed *before* the 4.0f/10.0f
 * vector init below (see the `t` temp): referencing 10.0(double) first puts it
 * at the front of the pool, matching the original layout [double][4.0][10.0].
 * That same reordering is what lets the compiler rotate the loop and emit the
 * `bnel` branch-likely back-edge the original uses. */
void func_801AADFC(Body *b) {
    Vec3 sp18;
    s32 i;
    u8 *o;

    for (i = 0; i < 6; i++) {
        /* (f32) cast forces int->single (cvt.s.w); dividing by the *double*
         * 10.0 then promotes single->double (cvt.d.s) and the result is cut
         * back to float (cvt.s.d) for the arg.  Writing `/ 10.0f` or dropping
         * the (f32) cast would collapse this to a single cvt and not match. */
        f32 t = (f32) func_80147000(0x3F) / 10.0;
        sp18.x = 4.0f;
        sp18.y = 10.0f;
        sp18.z = 0.0f;
        func_801490AC(&sp18, &sp18, t);
        o = (u8 *) func_801B66D4(2, &b->pos, (u8 *) &sp18, 0, 0);
        if (o != NULL) {
            /* 0xFF and 0x64 recur every iteration past a call, so the compiler
             * hoists them into callee-saved $s3/$s1 as loop invariants. */
            o[0x105] = 0xFF;
            o[0x106] = 0x64;
            o[0x107] = 0;
        }
    }
    func_8014D61C(0xFF, 0xC8, 0x32, 0xC8, -0x14);
    func_80178134(0x6A, &b->pos, 0xFF, 0x80);
    /* D_801F1A50/54 are float globals passed in GPRs (mfc1) because arg0 is a
     * pointer: the O32 ABI then routes all later FP args through integer regs.
     * The 25.0f/0.2f go on the stack; 500.0f/250.0f below are lui-built since
     * their low 16 bits are zero. */
    func_801BA0E0(&b->pos, D_801F1A50, D_801F1A54, *(s32 *) b->unk02C, 25.0f, 0.2f);
    func_801B9974(&b->pos, 0xE, 500.0f, 250.0f, 1, 3);
    func_801B66D4(0xE, &b->pos, D_801ED3C4, 0, 0);
    func_801B66D4(0xF, &b->pos, D_801ED3C4, 0, 0);
}

s32 func_801AAFC8(Obj *o) {
    f32 len;

    if (o->body.unk15C == NULL) {
        len = sqrtf(o->body.vel.x * o->body.vel.x +
                    o->body.vel.z * o->body.vel.z);
        if (len != 0.0f) {
            o->body.vel.x = o->body.vel.x *
                ((len + D_801F03B8[o->body.kind].unk00) / len);
            o->body.vel.z = o->body.vel.z *
                ((len + D_801F03B8[o->body.kind].unk00) / len);
        }
    }
    return 0;
}

s32 func_801AB0A4(void) {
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
s32 func_801AB0AC(Obj *o) {
    if (o->body.unk0D8->unk188 != 0) {
        s32 hot = o->body.unk164 + 40;

        if (hot > 120) {
            hot = 120;
        }
        o->body.unk164 = hot;
    } else {
        s32 cool = o->body.unk164 - 10;

        if (cool < 0) {
            cool = 0;
        }
        o->body.unk164 = cool;
    }
    if (o->body.unk154 >= 21) {
        if (o->body.unk0D8->unk188 != 0) {
            if (o->body.unk0D8->unk189 == 0) {
                if (o->body.unk068 <= D_8010B3A8) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* func_801AB0AC's own pooled literal -- same case as D_8010B38C above. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B3A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB140.s")

/* The reach is squared INLINE rather than through a local. A local holding
 * "self radius + n radius" is live across the func_80148EBC call, so it takes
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
s32 func_801AB2F0(Obj *self) {
    Obj *n;

    for (n = D_8029F210.sentinel.prev; n != &D_8029F210.sentinel;
         n = n->prev) {
        if (n->body.kind == 0x1A || n->body.kind == 0x1C) {
            if (func_80148EBC(&self->body.pos, &n->body.pos) <=
                (self->body.radius + n->body.radius) *
                    (self->body.radius + n->body.radius)) {
                s8 *c = n->body.unk0D4;

                if (*c != 0) {
                    (*c)--;
                    func_80148D50(&n->body.vel, &self->body.vel, 0.9f);
                    func_80178134(0x77, &self->body.pos, 100, 128);
                    return 1;
                }
                func_8018E260(500);
                n->body.unk024 = 1;
                return 1;
            }
        }
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB404.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB58C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB88C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ABD38.s")

s32 func_801AC2F4(Obj *o) {
    NodeJ *p;

    if (D_801E7531 == 13) {
        if (o->body.pos.y < D_801F1A78) {
            o->body.unk024 = 1;
        }
    }
    for (p = D_80299250.sentinel.prev; p != &D_80299250.sentinel; p = p->prev) {
        if (func_801B5F74(&o->body, p, 0) != 0) {
            return 1;
        }
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AC398.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AC518.s")

/* Twelve bytes at 0x8010B4EC that no %hi/%lo pair in .text names: the low half
 * of the 1.5 double this pool put at 0x8010B4E4 (4 mod 8, so spimdisasm
 * attributes only its high word to the function that loads it) followed by the
 * 8.0 double at 0x8010B4F0.  Unreferenced pool entries have to be carried by
 * hand or the run comes out short. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B4EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ACBD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ACDFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AD764.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ADAF8.s")

/* func_801AE2E8's own pooled literal -- same case as D_8010B38C above: the
 * function is C, so migration has nowhere to put the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/D_8010B544.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ADDC4.s")

/* The i == 4 test is spelled inverted -- `if (i != 4) { table } else { call }`
 * -- because the ROM reaches the call arm by a TAKEN branch and falls through
 * into the table arm with an explicit `j` past it. The natural
 * `if (i == 4) { call } else { table }` puts the table store into a `bnel`
 * annulled slot instead: 57/65, same length and same multiset. */
void func_801ADFC8(s16 arg0) {
    s32 i;

    D_80290118[arg0] = D_80290118[arg0] + D_801F19B4;
    if (arg0 == 2) {
        if (D_8029F978.unk02C == D_802902D8) {
            func_80167604(9);
            D_8028FBFB = 0;
            D_8029F978.unk02C = NULL;
        }
        for (i = 0; i < 15; i++) {
            if (D_8029019C[i] >= 41) {
                if (i < 7 || i > 12) {
                    if (i != 4) {
                        D_8029019C[i] = 40;
                    } else {
                        func_8018D39C(4);
                        D_802900E8 = 0;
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
 * `Sub *` local, and that is an instruction-count argument: the ROM gives each
 * field its own lui/addu/load off a shared index register, which is what five
 * references to five DIFFERENT members produce (five pseudos with one use
 * each, so combine folds every %lo back into its own instruction).  A single
 * `Sub *s = &...subs[i]` is one pseudo with five uses, no fold, one base
 * register -- nine words shorter than the ROM. */
void func_801AE0CC(Obj *o, s16 arg1) {
    s32 i;

    switch (arg1) {
    case 0:
        if (D_802996E8[o->body.ctl->unk02].unk020 != 0x20) {
            for (i = 0; i < 2; i++) {
                if (D_802996E8[o->body.ctl->unk02].subs[i].unk08 != 0) {
                    func_801785E0(&D_802996E8[o->body.ctl->unk02].subs[i],
                                  D_802996E8[o->body.ctl->unk02].subs[i].unk12,
                                  D_802996E8[o->body.ctl->unk02].subs[i].unk08,
                                  D_802996E8[o->body.ctl->unk02].subs[i].unk14,
                                  D_802996E8[o->body.ctl->unk02].subs[i].unk10);
                }
            }
        }
        break;
    case 1:
        func_80195D50(&D_802996E8[o->body.ctl->unk02]);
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
        if (D_8029011E != 0) {
            func_80176AFC();
        }
    }
}

/* n->body.unk15C is loaded once and compared against both addresses, which are
 * hoisted into $s4/$s3 because the loop contains a call. */
void func_801AE244(void) {
    Obj *n;
    Obj *next;

    for (n = D_8029F210.sentinel.prev; n != &D_8029F210.sentinel; n = next) {
        next = n->prev;
        if (n->body.unk15C == D_802902D8 || n->body.unk15C == &D_8029F978 ||
            D_801E7531 == 0x1C) {
            func_801A8EF8(n);
        }
    }
}

void func_801AE2E8(s16 arg0, Vec3 *arg1, u8 *arg2) {
    Obj *p = func_801B66D4(arg0, arg1, arg2, 0, 0);

    if (p != NULL) {
        p->body.sub[0].unk30 = 0xF;
        p->body.sub[0].unk2E = 0xF;
        p->body.unk020 = p->body.unk020 | 1;
        p->body.radius = p->body.radius - D_8010B544;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AE348.s")
