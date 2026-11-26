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

/* The streamed music.  D_80290410 is the base of the audio heap's song
 * area and D_80290428 the number of the song loaded there; both are bare
 * scalars (D_80290428 is read and written in one block here as two separate
 * `lui`/`%lo` macros).
 *
 * D_80290420 is NOT two scalars.  The ROM forms `la $s0, 0x80290424` and
 * reads 0($s0) three times across two calls, and does the same for
 * 0x80290420 around func_80141DD8 -- the address-in-a-register shape cc1
 * gives only to a member of an aggregate.  Measured: with `extern u8
 * *D_80290420; extern s32 D_80290424;` every one of those sites is a
 * symbolic `lw $a0, SYM`, $s0 is never used and the function is 408/456.
 * The two words also share one 8-byte slot of .bss between objects that
 * each occupy a slot of their own (0x80290410, 0x80290418, 0x80290428), so
 * the object is this pair and nothing wider is claimed for it.
 * src/code_8017F25C.c declares 0x80290424 as `extern void *D_80290424;`;
 * its one reference cannot tell the two forms apart. */
typedef struct Song {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 handle;
} Song;

extern u8   *D_80290410;
extern void *D_80290418;
extern Song  D_80290420;
extern s32   D_80290428;
extern u8    D_8025D578[];
extern s32   D_80000300;

/* The songs in the ROM, as the cart-domain addresses of their first bytes;
 * each ends where the next begins.  D_B04DA9A0..D_B04E3EE0 is the sample
 * bank, whose length is the offset of the song area in the heap. */
extern u8 D_B04DA9A0[], D_B04E3EE0[], D_B06F8720[], D_B06FB420[];
extern u8 D_B06FE820[], D_B0701460[], D_B0706220[], D_B070C5E0[];
extern u8 D_B07126C0[], D_B07187E0[], D_B071D800[], D_B07245A0[];
extern u8 D_B07282E0[], D_B072DDC0[], D_B07318E0[], D_B07356A0[];
extern u8 D_B07371E0[], D_B073B320[], D_B073E7A0[], D_B07437C0[];
extern u8 D_B0747080[], D_B074C440[], D_B074F5C0[], D_B0752EC0[];
extern u8 D_B0756920[], D_B0758340[], D_B0758CE0[], D_B075C440[];
extern u8 D_B07630A0[], D_B0763DA0[], D_B0765980[], D_B07669C0[];
extern u8 D_B07683A0[], D_B0768D40[], D_B076A8A0[], D_B076D5A0[];
extern u8 D_B076D820[], D_B076DB00[], D_B076DF20[], D_B076E440[];
extern u8 D_B076E700[], D_B076EA80[], D_B076EDC0[], D_B076F0E0[];
extern u8 D_B076F340[], D_B076F540[], D_B076F7C0[], D_B076FB00[];
extern u8 D_B076FD80[], D_B076FF00[], D_B0770200[], D_B0770540[];
extern u8 D_B0770900[], D_B0770CA0[], D_B0771020[], D_B0771340[];
extern u8 D_B07717E0[], D_B0771A60[], D_B0771D60[], D_B0772040[];
extern u8 D_B0775580[], D_B0777420[], D_B077BBE0[];

s32  sprintf(void *buf, void *fmt, ...);
void func_80139D70(s32 arg0);
void func_80141DD8(s32 arg0, void *arg1, void *arg2);
s32  func_801C0C1C(s32 arg0);
void func_801C0C70(s32 arg0, s32 arg1);
void func_801C0E3C(s32 arg0, s32 arg1);
s32  func_801C0EE0(void *arg0, void *arg1);

/* Changes the music to song arg0 (1..60; 0 just stops it): fades and stops
 * the current one, waits for the player to let go of it, reads the new
 * song's bytes out of the ROM over the old and starts it.
 *
 * The 60 arms only pick a ROM range; the load and the start are written
 * once, after the switch.  The ROM's arms are `la $a1` / `la $a2` / `j` to
 * one tail, i.e. two locals that the tail passes on, and their order in
 * the text -- 28..33, 1..27, 42..45, 34..41, 46..60 -- is the order of the
 * case labels in the source, kept here.  Song 0x1A plays at a different
 * tempo when osTvType (0x80000300) is PAL. */
void func_80177A14(u8 arg0) {
    u8 *start;
    u8 *end;

    func_801C0E3C(D_80290420.handle, 0);
    func_801C0C70(D_80290420.handle, 0x50);
    if (arg0 == D_80290428) {
        return;
    }
    D_80290428 = arg0;
    func_801C0B70(D_80290420.handle, 1);
    while (func_801C0C1C(D_80290420.handle)) {
    }
    if (arg0 == 0) {
        return;
    }
    switch (arg0) {
    case 28:
        start = D_B07630A0;
        end = D_B0763DA0;
        break;
    case 29:
        start = D_B0763DA0;
        end = D_B0765980;
        break;
    case 30:
        start = D_B0765980;
        end = D_B07669C0;
        break;
    case 31:
        start = D_B07669C0;
        end = D_B07683A0;
        break;
    case 32:
        start = D_B07683A0;
        end = D_B0768D40;
        break;
    case 33:
        start = D_B0768D40;
        end = D_B076A8A0;
        break;
    case 1:
        start = D_B06F8720;
        end = D_B06FB420;
        break;
    case 2:
        start = D_B06FB420;
        end = D_B06FE820;
        break;
    case 3:
        start = D_B06FE820;
        end = D_B0701460;
        break;
    case 4:
        start = D_B0701460;
        end = D_B0706220;
        break;
    case 5:
        start = D_B0706220;
        end = D_B070C5E0;
        break;
    case 6:
        start = D_B070C5E0;
        end = D_B07126C0;
        break;
    case 7:
        start = D_B07126C0;
        end = D_B07187E0;
        break;
    case 8:
        start = D_B075C440;
        end = D_B07630A0;
        break;
    case 9:
        start = D_B07187E0;
        end = D_B071D800;
        break;
    case 10:
        start = D_B071D800;
        end = D_B07245A0;
        break;
    case 11:
        start = D_B0758CE0;
        end = D_B075C440;
        break;
    case 12:
        start = D_B07245A0;
        end = D_B07282E0;
        break;
    case 13:
        start = D_B07282E0;
        end = D_B072DDC0;
        break;
    case 14:
        start = D_B072DDC0;
        end = D_B07318E0;
        break;
    case 15:
        start = D_B07318E0;
        end = D_B07356A0;
        break;
    case 16:
        start = D_B07356A0;
        end = D_B07371E0;
        break;
    case 17:
        start = D_B07371E0;
        end = D_B073B320;
        break;
    case 18:
        start = D_B073B320;
        end = D_B073E7A0;
        break;
    case 19:
        start = D_B073E7A0;
        end = D_B07437C0;
        break;
    case 20:
        start = D_B07437C0;
        end = D_B0747080;
        break;
    case 21:
        start = D_B0747080;
        end = D_B074C440;
        break;
    case 22:
        start = D_B074C440;
        end = D_B074F5C0;
        break;
    case 23:
        start = D_B074F5C0;
        end = D_B0752EC0;
        break;
    case 24:
        start = D_B0752EC0;
        end = D_B0756920;
        break;
    case 25:
        start = D_B076A8A0;
        end = D_B076D5A0;
        break;
    case 26:
        start = D_B0756920;
        end = D_B0758340;
        break;
    case 27:
        start = D_B0758340;
        end = D_B0758CE0;
        break;
    case 42:
        start = D_B076FB00;
        end = D_B076FD80;
        break;
    case 43:
        start = D_B076FD80;
        end = D_B076FF00;
        break;
    case 44:
        start = D_B076FF00;
        end = D_B0770200;
        break;
    case 45:
        start = D_B0770200;
        end = D_B0770540;
        break;
    case 34:
        start = D_B0770540;
        end = D_B0770900;
        break;
    case 35:
        start = D_B0770900;
        end = D_B0770CA0;
        break;
    case 36:
        start = D_B0770CA0;
        end = D_B0771020;
        break;
    case 37:
        start = D_B0771020;
        end = D_B0771340;
        break;
    case 38:
        start = D_B0771340;
        end = D_B07717E0;
        break;
    case 39:
        start = D_B07717E0;
        end = D_B0771A60;
        break;
    case 40:
        start = D_B0771A60;
        end = D_B0771D60;
        break;
    case 41:
        start = D_B0771D60;
        end = D_B0772040;
        break;
    case 46:
        start = D_B076D5A0;
        end = D_B076D820;
        break;
    case 47:
        start = D_B076D820;
        end = D_B076DB00;
        break;
    case 48:
        start = D_B076DB00;
        end = D_B076DF20;
        break;
    case 49:
        start = D_B076DF20;
        end = D_B076E440;
        break;
    case 50:
        start = D_B076F0E0;
        end = D_B076F340;
        break;
    case 51:
        start = D_B076F340;
        end = D_B076F540;
        break;
    case 52:
        start = D_B076F540;
        end = D_B076F7C0;
        break;
    case 53:
        start = D_B076F7C0;
        end = D_B076FB00;
        break;
    case 54:
        start = D_B076E440;
        end = D_B076E700;
        break;
    case 55:
        start = D_B076E700;
        end = D_B076EA80;
        break;
    case 56:
        start = D_B076EA80;
        end = D_B076EDC0;
        break;
    case 57:
        start = D_B076EDC0;
        end = D_B076F0E0;
        break;
    case 58:
        start = D_B0772040;
        end = D_B0775580;
        break;
    case 59:
        start = D_B0775580;
        end = D_B0777420;
        break;
    case 60:
        start = D_B0777420;
        end = D_B077BBE0;
        break;
    default:
        func_80139D70(sprintf(D_8025D578, "Error, so song specified\n"));
        return;
    }
    D_80290420.data = D_80290410 + (D_B04E3EE0 - D_B04DA9A0);
    func_80141DD8((s32)D_80290420.data, start, end);
    D_80290420.handle = func_801C0EE0(D_80290418, D_80290420.data);
    while (!func_801C0C1C(D_80290420.handle)) {
    }
    func_801C0C70(D_80290420.handle, 0x50);
    if (arg0 == 0x1A && D_80000300 == 0) {
        func_801C0DAC(D_80290420.handle, 0x6A);
    }
}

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
