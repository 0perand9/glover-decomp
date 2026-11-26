#include "common.h"

/* RUN 2'S OBJECT: vram [0x8010E0D0, 0x80110518), 24 functions, 5192 bytes.
 * The LOWEST C object in the ROM -- everything below it is SN's hand-written
 * host-comms and exception plumbing.
 *
 * notes/MAIN_CARVE.md investigated this region and DECLINED it, naming
 * 0x8010E0D0 as "the best available seam for run 2's object ... That is a
 * bet, so it is not declared." It is no longer a bet. The mechanism is
 * LANGUAGE -- the one already accepted for main_asmblob_8011C720 higher up:
 * cc1 cannot emit these instructions, so a blob containing them cannot share
 * a translation unit with C.
 *
 * MEASURED ON BOTH SIDES, by whole-word decoding of every instruction:
 *
 *                              below the seam      this object
 *     COP0 (mfc0/mtc0/tlb)           51                 0
 *     cache                           2                 0
 *     break                           1                 0
 *     ld / sd (64-bit)              121                 0
 *     $k0 or $k1 as an operand      217                 0
 *
 * 392 below, zero here. cc1 -mabi=32 emits none of them: $k0/$k1 are
 * reserved for the exception handler and are never allocatable, ld/sd are
 * not generated for 32-bit scalars, and mfc0/mtc0/cache/break have no C
 * spelling at all. The function immediately below the seam settles it by
 * itself -- it ends `ld $t0,0x208($k0)` at 0x8010E0BC and
 * `sd $t0,0x110($k0)` at 0x8010E0C4, restoring saved registers through the
 * kernel-reserved base register.
 *
 * The four apparent $k0/$k1 uses the same scan reports inside this object
 * were checked and are FALSE POSITIVES of a crude decoder: 0x8010EF40,
 * 0x8010EF44, 0x8010F08C and 0x8010F090 are swc1/lwc1 on $f27 and $f26,
 * where the rt field holds an FP register number, not a GPR. Recorded
 * because the same scan will report them again.
 *
 * THE SEAM IS UNIQUE, and that is what turns the language partition into an
 * address. The language argument puts it above 0x8010DFD4, the last mfc0.
 * The rcsid partition puts it at or below 0x8010E1C8: run 2 is the only run
 * this text references, and 0x8010E1C8 is its first referencing instruction.
 * Between 0x8010DFD4 and 0x8010E0D0 there is no function boundary at all --
 * the COP0-register dump runs through its jr $ra at 0x8010E0C8 -- and the
 * only function starts in (0x8010E0D0, 0x8010E1C8] are 0x8010E0D8 (8 mod 16)
 * and 0x8010E174 (4 mod 16), both excluded because object starts in this ROM
 * are 16-byte aligned without exception. One admissible address.
 *
 * By fill class the seam is FLUSH, and that is deliberately not what is
 * relied on.
 *
 * func_8010E0D0 AND func_8010E558 ARE C BECAUSE splat MADE THEM C, not
 * because anything was reverse-engineered: each is `jr $ra` + nop, an
 * eight-byte empty stub, and spimdisasm recognises that shape and emits
 * `void f(void) {}`. Neither had a label before this carve -- both are the
 * target of no jal, so spimdisasm folded their two words into the end of the
 * function above. Declaring the segment at 0x8010E0D0 is what made the first
 * one a symbol, the same way the segment boundary alone recovered
 * func_80155B90 and func_80139C40.
 *
 * OPT LEVEL: -O2, measured -- not one `addu $fp,$sp,$zero` in the range.
 * Assembler at -O1.
 *
 * NO SPLAT MIS-SPLIT: all 22 of the remaining labels are preceded by
 * jr $ra + delay slot and each contains a jr $ra of its own.
 *
 * RODATA: run 2, ROM 0x10A0..0x1220 (vram 0x801000A0..0x80100220), CLAIMED in
 * glover.yaml as a `.rodata` subsegment cut pair to pair. Strings are cc1's
 * (identical literals merged per file, emitted in the chunk of the first
 * function that names them); every float and double was pooled by the period
 * assembler from a `li.s`/`li.d` in first-use order with no merging, which is
 * why four of the six doubles sit at 4 mod 8 and why 1.0f appears four times.
 * So the C writes plain literals, and functions that share a string have to
 * come out of assembly in text order.
 */

typedef struct Tile Tile;
typedef struct Src Src;

/* The actor and its graphics chain as src/code_8011C7F0.c spells them (that
 * file's Actor is src/code_801425D0.c's, at its offsets). padCC runs to 0xE4,
 * the size func_8010EEF8 allocates and the stride code_801425D0 measured. */
typedef struct GfxC {
    /* 0x00 */ s16   unk00;
    /* 0x02 */ u8    pad02[0x1E];
    /* 0x20 */ Src **unk20;
} GfxC;

typedef struct GfxB {
    /* 0x00 */ u8    pad00[0x14];
    /* 0x14 */ GfxC *unk14;
    /* 0x18 */ u8    pad18[0x1A];
    /* 0x32 */ u16   unk32;
} GfxB;

typedef struct GfxA {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ GfxB *unk0C;
} GfxA;

typedef struct Vec4f { f32 x; f32 y; f32 z; f32 w; } Vec4f;

typedef struct Actor {
    /* 0x00 */ u8    pad00[0x26];
    /* 0x26 */ s16   unk26;
    /* 0x28 */ u8    pad28[0xC];
    /* 0x34 */ f32   unk34;
    /* 0x38 */ f32   unk38;
    /* 0x3C */ f32   unk3C;
    /* 0x40 */ u8    pad40[0x38];
    /* 0x78 */ f32   unk78[3];
    /* 0x84 */ u8    pad84[0x18];
    /* 0x9C */ Vec4f unk9C;
    /* 0xAC */ u8    padAC[0x10];
    /* 0xBC */ f32   unkBC;
    /* 0xC0 */ f32   unkC0;
    /* 0xC4 */ f32   unkC4;
    /* 0xC8 */ GfxA *unkC8;
    /* 0xCC */ u8    padCC[0x18];
} Actor; /* 0xE4 */

typedef struct SaveSlot {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03[1];
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  unk11;
    /* 0x12 */ u8  unk12;
    /* 0x13 */ u8  unk13;
    /* 0x14 */ u8  pad14[4];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

/* One front-end state: up to seven handlers run in turn, and a menu of up to
 * ten items. 0xEC is the ROM's index multiply ((n*15*4 - n)*4) and the items'
 * 0x14 stride its (n*5)*4; func_801100B8 reaches cur, count and the items
 * through the State it is handed. Item unk00 is the kind (1..3 selectable, 3
 * skipped by up/down, 4 the terminator), unk04/unk08 the cursor position and
 * unk10 the state to enter. */
typedef struct MenuItem {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
} MenuItem; /* 0x14 */

typedef struct State {
    /* 0x00 */ s32 (*funcs[7])(s32 *, struct State *);
    /* 0x1C */ s32 cur;
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
} State; /* 0xEC */

/* The 0x60-byte record src/code_8014A5C0.c and src/code_8011C7F0.c index as
 * `Sub D_801E7530[]`; unk00 is the game mode and unk01 the level. */
typedef struct Sub {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ s8  unk02;
    /* 0x03 */ s8  unk03;
    /* 0x04 */ u8  unk04;
    /* 0x05 */ u8  unk05[7];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  pad11[3];
    /* 0x14 */ s32 pad14[0x10];
    /* 0x54 */ u8  unk54;
    /* 0x55 */ u8  pad55[7];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub; /* 0x60 */

/* Sprite and ObjB are the layouts src/code_8014A5C0.c recovered and
 * src/code_80147000.c and src/code_8011C7F0.c copy; only the members this
 * object reaches are named. */
typedef struct Sprite {
    /* 0x00 */ u8    pad00[0x34];
    /* 0x34 */ Tile *unk34;
    /* 0x38 */ u8    pad38[0xC];
} Sprite; /* 0x44 */

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ void  *unk08;
    /* 0x0C */ f32    unk0C;
    /* 0x10 */ f32    unk10;
    /* 0x14 */ s16    unk14;
    /* 0x16 */ s16    unk16;
    /* 0x18 */ s32    unk18;
    /* 0x1C */ s32    unk1C;
    /* 0x20 */ u8     unk20;
    /* 0x21 */ u8     unk21;
    /* 0x22 */ u8     unk22;
    /* 0x23 */ u8     unk23;
    /* 0x24 */ Tile  *unk24;
    /* 0x28 */ Sprite unk28;
    /* 0x6C */ s32    unk6C;
    /* 0x70 */ void  *unk70;
} ObjB; /* 0x74 */

/* The current/target halfword pair src/code_8011C7F0.c recovered. */
typedef struct Fade {
    /* 0x00 */ s16 cur;
    /* 0x02 */ s16 target;
} Fade;

/* The two fade sprites, "fade1.bmp" and "fade2.bmp". */
extern ObjB   D_801F6440[];
extern Fade   D_801E753C;
extern s32    D_801F6528;
/* The fade's direction (-1, 0, +1) and speed, its "busy" flag, and whether
 * the sprites are loaded. */
extern s32    D_801E64C0;
extern f32    D_801E64C4;
extern s32    D_801E64C8;
extern s32    D_801E64CC;
extern s32    D_801E589C;
extern s32    D_801E5894;
extern f32    D_801E58A0;
extern State  D_801E58BC[];
extern s32    D_801F6138;
extern s32    D_801F613C;
extern s16    D_801E7658;
extern u32    D_801E64B8;
extern u32    D_801E64BC;
extern s32    D_801EC860;
extern Actor *D_80269F40[];
extern s32    D_801E58A4;
extern s32    D_801E58B0;
extern s32    D_801E58B4;
extern s32    D_802004E0;
extern Sub    D_801E7530[];
extern u8     D_801EC7A7;
extern s32    D_801E58A8;
extern s32    D_801E747C;
extern s32    D_801E6608;
/* Per-actor rest x, rest y and rest yaw, eight slots each (the three arrays
 * are 0x20 apart), and the four swing amplitudes, speeds and active flags. */
extern f32    D_801E652C[];
extern f32    D_801E654C[];
extern f32    D_801E656C[];
extern f32    D_801F60A0[];
extern f32    D_801F6430[];
extern s32    D_801F6128[];
extern s32    D_801E64F8;
/* The 0x1C-byte save slot src/code_80132940.c recovered, with the members
 * src/code_8011C7F0.c added. */
extern SaveSlot D_801EAA44[];
extern s16    D_801EAB24;
extern u8     D_80092030[];
extern u8     D_800B7830[];
/* Two RGBA byte quads 0x78 apart, written only here and read by nothing that
 * names them, so the records they sit in are not recoverable from the ROM.
 * Left as the eight bytes the instruction stream addresses: a u8[4] at each
 * address compiles to the same 53 words, so the codegen does not say more. */
extern u8     D_801F6330;
extern u8     D_801F6331;
extern u8     D_801F6332;
extern u8     D_801F6333;
extern u8     D_801F63A8;
extern u8     D_801F63A9;
extern u8     D_801F63AA;
extern u8     D_801F63AB;

int  abs(int x);
void func_8011FF08(ObjB *node);
void func_801625F0(Actor *arg0, s32 arg1);
void func_80141720(void *p);
void func_8012A738(u8 r, u8 g, u8 b);
void func_80122F9C(void);
void func_8012C2B0(u8 *dst, u8 c, s32 n);
s32  func_80147000(u32 n);
void func_80155A44(char *name);
void func_8011FB8C(void);
void func_8011FF40(s32 level);
void func_8011D88C(s32 arg0);
void func_8011F9F4(void);
void func_8013FBC0(void *base, s32 size);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_801C066C(s32 arg0, s32 arg1);
void func_8010E558(void);
s32  func_8010FC10(s32 *arg0);
void func_8010EBE8(void);
void func_8010FB80(s32 arg0);

/* The head of this object's .rodata run (rcsid run 2, ROM 0x10A0..0x1220):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration; it has to lead
 * the file's rodata by hand or every later literal in the run is emitted 0x24
 * bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/D_801000A0.s")

void func_8010E0D0(void) {
}

/* Leaves the fade screen once D_801E64C8 is set: black background, both fades
 * to 300, both framebuffers cleared, then on to game mode 0xF. Written as an
 * early return: jump.c's "if (foo) bar; else break;" rewrite then swaps the
 * two ranges, which is the ROM's layout with the short arm last. The opposite
 * spelling puts the short arm first. func_8010E174 below has the same shape
 * and cannot be spelled with a result variable instead (its constants would
 * take $v0); this one could, and follows its sibling. Two statements for the
 * Fade pair, in this order: a chained assignment stores .target first. */
s32 func_8010E0D8(void) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    func_8012A738(0, 0, 0);
    D_801E753C.cur = 300;
    D_801E753C.target = 300;
    func_80122F9C();
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010FB80(0xF);
    return 1;
}

/* As func_8010E0D8, into the practice level: slot 6 of the save table is
 * cleared and made current. cse folds the index of the first D_801EAA44
 * reference to the 6 just stored; the second, across the call, reloads it. */
s32 func_8010E174(void) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    D_801E589C = 1;
    func_8012A738(0, 0, 0);
    D_801E753C.cur = 300;
    D_801E753C.target = 300;
    func_80122F9C();
    func_80155A44("practice");
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010EBE8();
    D_801EAB24 = 6;
    func_8013FBC0(&D_801EAA44[D_801EAB24], 0x1C);
    D_801EAA44[D_801EAB24].unk11 = 1;
    func_8011F9F4();
    func_8011FF40(9);
    D_801E58B4 = 1;
    D_801E58A4 = 0xD;
    D_801E58A8 = 0;
    D_801E747C = 0;
    D_801E6608 = 0x1F;
    return 1;
}

/* Drops both fade sprites' tiles. */
void func_8010E2B4(void) {
    func_8011FF08(&D_801F6440[0]);
    func_8011FF08(&D_801F6440[1]);
    D_801E64CC = 0;
}

/* Loads the two fade sprites and parks them off screen, left and right.
 * __inline and not static: the ROM has this body out of line here AND
 * open-coded in func_8010E400 and func_8010E560, where the two sprite
 * addresses are separate `la`s instead of $s0 and $s0 + 0x74 -- an inlined
 * body is replayed from saved RTL and never gets the address pseudo cse
 * relates the pair through. The colour bytes are one chain, like the two
 * scale chains: it stores right to left, which is the ROM's [1] b, g, r then
 * [0] b, g, r (two chains in [0], [1] order store [0] first; the harness
 * cannot see that, the link can). */
__inline void func_8010E2F4(void) {
    func_8014A50C(&D_801F6440[0], "fade1.bmp", 0xA0, 0x78, 0, 1);
    func_8014A50C(&D_801F6440[1], "fade2.bmp", 0xA0, 0x78, 0, 1);
    D_801F6440[0].unk0C = -250.0f;
    D_801F6440[1].unk0C = 550.0f;
    D_801F6440[0].unk1C = D_801F6440[1].unk1C = 0x2454;
    D_801F6440[0].unk18 = D_801F6440[1].unk18 = 0x32C8;
    D_801F6440[0].unk20 = D_801F6440[0].unk21 = D_801F6440[0].unk22 =
        D_801F6440[1].unk20 = D_801F6440[1].unk21 = D_801F6440[1].unk22 = 0;
    D_801F6440[0].unk6C = 0;
    D_801F6440[1].unk6C = 0;
    D_801E64C0 = 0;
    D_801E64CC = 1;
}

/* Starts the fade sprites closing in: direction +1, speed 1.2, opaque. */
void func_8010E400(void) {
    if (D_801E64CC == 0) {
        func_8010E2F4();
    }
    D_801F6440[0].unk0C = -220.0f;
    D_801F6440[1].unk0C = 520.0f;
    D_801E64C0 = 1;
    D_801E64C4 = 1.2f;
    D_801F6528 = 0xFF;
}

void func_8010E558(void) {
}

/* Starts the fade sprites opening out from the centre: direction -1, speed
 * 1.5. */
void func_8010E560(void) {
    if (D_801E64CC == 0) {
        func_8010E2F4();
    }
    D_801F6440[0].unk0C = 178.0f;
    D_801F6440[1].unk0C = 122.0f;
    D_801E64C0 = -1;
    D_801E64C4 = 1.5f;
}

/* Moves the fade sprites: both at y 520 (120 once D_801E5894 is set), x
 * stepping apart or together by a speed that grows 16% a tick. D_801E64C8 is
 * set while the move has finished. Closing in also steps D_801E7658 down by
 * 1000 a tick into func_801C066C(2, ...) and, until x reaches 160, the alpha
 * at D_801F6528 down by 10.
 *
 * The y stores are written in both arms: cross-jumping merges them below the
 * join, which is where the ROM has them, and the join is what makes it reload
 * D_801E5894. One assignment from a selected value becomes a branchless
 * load-520 / bnez / load-120 and keeps the flag in a register (108 words).
 * 1.16 is a double. */
void func_8010E6AC(void) {
    if (D_801E64CC != 0) {
        if (D_801E5894 == 0) {
            D_801F6440[0].unk10 = 520.0f;
            D_801F6440[1].unk10 = 520.0f;
        } else {
            D_801F6440[0].unk10 = 120.0f;
            D_801F6440[1].unk10 = 120.0f;
        }
        D_801E64C8 = 1;
        if (D_801E64C0 == -1) {
            if (D_801F6440[0].unk0C > -250.0f) {
                D_801E64C8 = 0;
            }
        } else {
            if (D_801E5894 != 0) {
                if (D_801E7658 > 0) {
                    D_801E7658 -= 1000;
                }
                if (D_801E7658 < 0) {
                    D_801E7658 = 0;
                }
                func_801C066C(2, D_801E7658);
            }
            if (D_801F6440[0].unk0C < 160.0f) {
                if (D_801F6528 > 0) {
                    D_801F6528 -= 10;
                }
                if (D_801F6528 < 0) {
                    D_801F6528 = 0;
                }
                D_801E64C8 = 0;
            }
        }
        if (D_801E64C8 == 0) {
            D_801F6440[0].unk0C += D_801E64C4 * D_801E64C0;
            D_801F6440[1].unk0C -= D_801E64C4 * D_801E64C0;
            D_801E64C4 *= 1.16;
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E86C.s")

/* Pulses the two highlight colours: D_801E64B8 is the alpha, chasing the
 * random target D_801E64BC by -6 / +5 a tick; a new target is drawn once it
 * is within 6. Both are unsigned (sltu), and each test re-reads the alpha the
 * previous one may have stored. */
s32 func_8010EB14(void) {
    D_801F6330 = 0;
    D_801F6331 = 0xFF;
    D_801F6332 = 0;
    D_801F6333 = D_801E64B8;
    D_801F63A8 = 0;
    D_801F63A9 = 0xFF;
    D_801F63AA = 0xE6;
    D_801F63AB = ~D_801E64B8;
    if (D_801E64BC < D_801E64B8) {
        D_801E64B8 -= 6;
    }
    if (D_801E64B8 < D_801E64BC) {
        D_801E64B8 += 5;
    }
    if (abs(D_801E64B8 - D_801E64BC) < 6) {
        D_801E64BC = func_80147000(0xFF);
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010EBE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010EEF8.s")

/* Records the first n foreground actors' rest position (x, y) and yaw, then
 * resets the four swing slots: amplitude 300, speed 4, active. */
void func_8010F0B8(s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        D_801E652C[i] = D_80269F40[i]->unk34;
        D_801E654C[i] = D_80269F40[i]->unk38;
        D_801E656C[i] = D_80269F40[i]->unk78[1];
    }
    D_801F60A0[0] = 300.0f;
    D_801F60A0[1] = 300.0f;
    D_801F60A0[2] = 300.0f;
    D_801F60A0[3] = 300.0f;
    D_801F6430[0] = 4.0f;
    D_801F6430[1] = 4.0f;
    D_801F6430[2] = 4.0f;
    D_801F6430[3] = 4.0f;
    D_801F6128[0] = 1;
    D_801F6128[1] = 1;
    D_801F6128[2] = 1;
    D_801F6128[3] = 1;
    D_801E64F8 = 0;
}

/* As func_8010F0B8's loop, with every actor's swing speed reset to 3. */
void func_8010F1AC(s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        D_801E652C[i] = D_80269F40[i]->unk34;
        D_801E654C[i] = D_80269F40[i]->unk38;
        D_801E656C[i] = D_80269F40[i]->unk78[1];
        D_801F6430[i] = 3.0f;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F23C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F520.s")

/* Frees every foreground actor func_8010EEF8 created. */
void func_8010F94C(void) {
    s32 i;

    for (i = 0; i < D_801EC860; i++) {
        func_801625F0(D_80269F40[i], -1);
        func_80141720(&D_80269F40[i]);
    }
    D_801EC860 = 0;
}

/* One tick of the front-end state machine: D_801E58B4 picks the State,
 * D_801E58A8 the handler within it. Empty handler slots are stepped over, and
 * a handler returning non-zero advances to the next. The handler is passed
 * the State as well as the input code -- the ROM builds the State's address
 * in $a1 and indexes funcs[] off that same register. */
void func_8010F9C0(s32 *arg0) {
    D_801F6138 = 0;
    D_801F613C = D_801E58BC[D_801E58B4].count;
    if (D_801E58A8 >= 7) {
        D_801E58A8 = 0;
    }
    while (D_801E58BC[D_801E58B4].funcs[D_801E58A8] == NULL) {
        func_8010FC10(&D_801E58A8);
    }
    if (D_801E58BC[D_801E58B4].funcs[D_801E58A8](arg0, &D_801E58BC[D_801E58B4]) != 0) {
        func_8010FC10(&D_801E58A8);
    }
    D_801E58A0 += 1.0f;
}

/* Continue-game entry: tears the front end down and starts the saved level. */
void func_8010FB30(void) {
    D_801EC7A7 = 0;
    func_8010EBE8();
    func_80155A44("actcontgame");
    func_8011FB8C();
    func_8011FF40(D_801E7530[0].unk01);
}

/* Leaves the front end for game mode arg0. The profiling tag is named twice,
 * around the teardown; one literal, so cse keeps its address in $s0. */
void func_8010FB80(s32 arg0) {
    func_80155A44("cheatstart");
    func_8010EBE8();
    func_80155A44("cheatstart");
    D_801E7530[0].unk00 = arg0;
    func_8011D88C(1);
    D_801E58B4 = 1;
    D_801E58A4 = 0xD;
    D_801E58A8 = 0;
    D_801E747C = 0;
    D_801E6608 = 0x1F;
}

/* Advances a sub-state counter; running off the end of the seven-entry
 * handler table queues state 0xD and remembers the state being left. The load
 * and the increment are two statements on one variable -- `v = *arg0 + 1`
 * puts the load in $v0 and the sum in $a2 -- and the two exclusions are
 * nested ifs, since `&&` folds them into one xori/sltu/and test. */
s32 func_8010FC10(s32 *arg0) {
    s32 v;
    s32 prev;

    v = *arg0;
    v++;
    if (v >= 7) {
        prev = D_801E58A4;
        D_801E58A4 = 0xD;
        D_801E58B4 = prev;
        v = 0;
        if (D_802004E0 >= 0xB) {
            if (prev != 0xA) {
                if (prev != 6) {
                    D_801E58B0 = 0x14;
                }
            }
        }
    }
    *arg0 = v;
    return v;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010FC84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_801100B8.s")
