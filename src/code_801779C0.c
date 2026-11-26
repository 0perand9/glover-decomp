#include "common.h"

/* Object 0x801779C0-0x80179810, rodata run 30 (pair 0x80108570), 17
 * functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.
 *
 * Lower seam: FILL, the single NON-ZERO word 0x00000300 at 0x801779BC.
 * func_8017797C's jr $ra is at 0x801779B4 and its delay slot is the zero word
 * at 0x801779B8, so the slot is already spent; cc1's nop is always
 * 0x00000000, so a non-zero word above a spent delay slot is linker fill.
 * Upper seam: FILL, "24360000 00000000" at 0x80179808 -- a boundary
 * find_boundaries.py cannot see, because 0x24360000 decodes as
 * `addiu $s6,$at,0` and its is_code() therefore discards the fill.
 * notes/MAIN1D_CARVE.md has both derivations.
 */

/* The head of this object's .rodata run (rcsid run 30, ROM 0x9570..0x9780):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration; it has to lead
 * the file's rodata by hand or every later literal in the run is emitted 0x24
 * bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/D_80108570.s")

/* Circular doubly-linked registry with an embedded sentinel -- the idiom
 * notes/MAIN1F_CARVE.md documents, of which this is another instance.  The
 * node layout is NOT guessed: the already-matching src/code_801B7B40.c
 * declares this very sentinel as `extern NodeP D_802903C0;` with prev at
 * +0x00, next at +0x04 and sizeof 0x4C, and notes there that it is "a fourth
 * sentinel of the same node type, this one not adjacent to a count that any
 * function here touches".  This object is the one that touches the count, and
 * the count sits at 0x8029040C = 0x802903C0 + 0x4C, i.e. exactly one node
 * past the sentinel. */
typedef struct Vec3 {
    f32 x, y, z;
} Vec3;

/* One playing (or playable) positional sound.  src/code_8011AB30.c declares
 * the same 0x1C-byte object as SfxSlot with handle, unk04, vol and unk10 at
 * these offsets; this object is the one that owns it, and its functions name
 * the rest: the sound id, the position the sound is attenuated from, and a
 * per-slot range.  `vol` is the level last handed to the player, unk04 the
 * level the slot is asking for. */
typedef struct SfxSlot {
    /* 0x00 */ s32   handle;
    /* 0x04 */ s32   unk04;
    /* 0x08 */ s32   vol;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ s16   unk12;
    /* 0x14 */ Vec3 *unk14;
    /* 0x18 */ f32   unk18;
} SfxSlot; /* 0x1C */

typedef struct NodeP {
    /* 0x00 */ struct NodeP *prev;
    /* 0x04 */ struct NodeP *next;
    /* 0x08 */ SfxSlot slot;
    /* 0x24 */ u8  unk24[0x26];
    /* 0x4A */ s16 id;
} NodeP; /* 0x4C */

/* The count MUST be a member of the same object as the sentinel, and here the
 * ROM proves it rather than merely permitting it.  func_801779C0 references
 * the count twice in one basic block and the ROM forms its address as
 * `lui`/`addiu` into $v1 and then uses `0($v1)` twice -- the `la` + offset
 * shape that cc1 emits for a struct member referenced two or more times in an
 * extended basic block.  A bare `extern s32 D_8029040C;` is excluded: it
 * gives `lw $2,SYM` / `addiu` / `sw $2,SYM`, which is the same FIVE words but
 * a different five instructions (two lui/%lo macro pairs instead of one
 * address computation).  The measured cc1 rule is tabulated in
 * notes/TU_MAP.md under code_8014A5C0. */
typedef struct ListR {
    /* 0x00 */ NodeP sentinel;
    /* 0x4C */ s32   count;
} ListR;

extern ListR D_802903C0;
extern Vec3  D_801ED3C4;
extern s32   D_801EF480;
extern s32   D_801EF488;
extern u16   D_801EF48C;

/* One entry of a cue table: a sound to start when the music clock reaches
 * (unk00, unk02) and to stop when it reaches (unk04, unk06).  A negative
 * unk00 ends the table. */
typedef struct Cue {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ u8  unk0A;
    /* 0x0B */ u8  unk0B;
    /* 0x0C */ s32 handle;
} Cue; /* 0x10 */

extern Cue  *D_801EF490;
extern Cue   D_801EF494[];
extern s32   D_802004E0;

s32  func_801C08E4(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_801C0B70(s32 arg0, s32 arg1);
void func_801C0D40(s32 arg0, f32 arg1);
void func_801C0DAC(s32 arg0, s32 arg1);

void func_801779C0(NodeP *n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
    D_802903C0.count--;
}

/* The chained sentinel assignment, and the ROM fixes its direction.  Writing
 * `prev = next = &sentinel` evaluates `next` first, so the store to +0x04
 * precedes the store to +0x00 -- which is the ROM's order.  Spelling it the
 * other way round (`next = prev = ...`) reverses the two stores.
 *
 * The empty jr $ra delay slot is not a puzzle here and needs no device: the
 * last instruction is the second half of the `sw $zero, D_8029040C` macro,
 * whose cc1 length is 2, and MIPS's define_delay requires length == 1.  A
 * two-word absolute store can never be pulled into a delay slot. */
void func_801779F0(void) {
    D_802903C0.sentinel.prev = D_802903C0.sentinel.next = &D_802903C0.sentinel;
    D_802903C0.count = 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80177A14.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178134.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_801783A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_801785E0.s")

/* Stops a slot's sound, if it has one, and clears the slot.  D_801EF488 is
 * the count of slots holding a handle, and is a bare scalar: every one of its
 * read-modify-writes in this object is the two-macro `lw SYM` / `sw SYM`
 * form.
 *
 * __inline, not static: this body exists out of line here and is also
 * open-coded inside func_80178E04 below, field for field.  The two callers
 * that sit ABOVE this definition (func_801785E0, and func_80178B6C through
 * its own inlined copy of func_801785E0) reach it with a jal. */
__inline void func_80178704(SfxSlot *s) {
    if (s->handle != 0) {
        func_801C0B70(s->handle, 0);
        D_801EF488--;
    }
    s->vol = s->unk04;
    s->unk04 = 0;
    s->handle = 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178760.s")

/* Sets the distance beyond which a positional sound is not started. */
void func_80178A48(s32 arg0) {
    D_801EF480 = arg0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178B6C.s")

/* Silences every registered sound and detaches it from its position.  The
 * guard is in the source: without it the three clearing stores of
 * func_80178704 would run for every node, and the ROM skips them (beql) when
 * the node has no handle. */
void func_80178E04(void) {
    NodeP *n;

    for (n = D_802903C0.sentinel.prev; n != &D_802903C0.sentinel; n = n->prev) {
        if (n->slot.handle != 0) {
            func_80178704(&n->slot);
        }
        n->slot.unk14 = &D_801ED3C4;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80178E98.s")

/* Starts sound arg0 at volume arg1 and pitch arg2, panned to arg3 (0x80 is
 * centre), and returns the player's handle.  The u8 parameters are the
 * ROM's `andi 0xFF` on each; the pan offset is divided in double, by a bare
 * 10.0.
 *
 * __inline for the same reason as func_80178704: func_80179524 carries an
 * open-coded copy of this body. */
__inline s32 func_801793DC(s32 arg0, u8 arg1, u8 arg2, u8 arg3) {
    s32 h;

    h = func_801C08E4(arg0, arg1, arg2, 0, -1);
    func_801C0D40(h, (f32)(arg3 - 0x80) / 10.0);
    func_801C0DAC(h, arg3);
    return h;
}

/* Installs a cue table (see func_80179524) and rewinds its counter. */
void func_80179468(Cue *arg0) {
    D_801EF48C = 0;
    D_801EF490 = arg0;
}

/* Whether the music clock D_802004E0 has reached position (arg0, arg1).  The
 * built-in table D_801EF494 counts in whole units offset by 4; any other
 * table counts 20 to the unit plus 0.8 per sub-unit.
 *
 * Two things the ROM decides.  The result is `return 1` / `return 0`, not
 * the value of the comparison: the ROM branches and loads 0 or 1 where an
 * `==` used as a value would be xor/sltiu, and it loads D_802004E0 once in
 * each arm with the two compares cross-jumped into one tail.  And the
 * product is narrowed to f32 before the add (cvt.s.d, then add.s), with
 * arg1 converted through f32 first (cvt.s.w, cvt.d.s).
 *
 * __inline: func_80179524 carries two open-coded copies. */
__inline s32 func_80179480(s16 arg0, s16 arg1) {
    s16 t;

    if (D_801EF490 == D_801EF494) {
        if (D_802004E0 == arg0 + 4) {
            return 1;
        }
    } else {
        t = arg0 * 20;
        t = t + (f32)((f32)arg1 * 0.8);
        if (D_802004E0 == t) {
            return 1;
        }
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801779C0/func_80179524.s")
