#include "common.h"
#include "structs.h"
#include "functions.h"

/* The object's .bss, 0x801F6040..0x801F652C (notes/code_8010E0D0_DATA.md),
 * in address order. Defined above include/variables.h, which declares five of
 * these and would otherwise fix their order first (notes/BSS_ALIGNMENT.md). */
/* The menu's light. */
LightNode D_801F6040;
/* The backdrop node the logo screens draw (code_8011C7F0 loads it too). */
ObjC *D_801F6098;
f32 D_801F60A0[4];
/* UNKNOWN: 0x78 bytes nothing references. */
u8 D_801F60B0[0x78];
s32 D_801F6128[5];
s32 D_801F613C;
/* UNKNOWN: 0x1D0 bytes nothing references (four ObjB's size). */
u8 D_801F6140[0x1D0];
/* Two highlight sprites whose colour (unk20..unk23) func_8010EB14 pulses.
 * The instruction stream addresses only those bytes; that they are ObjB is
 * read off the spacing (0x78: 0x74 on the global ladder, and the second ends
 * at D_801F63FC) and the member. */
ObjB D_801F6310;
ObjB D_801F6388;
s32 D_801F63FC;
s32 D_801F6400;
/* UNKNOWN: 0x28 bytes nothing references; the four in front are the
 * ladder's padding. */
u8 D_801F6408[0x28];
f32 D_801F6430[4];
/* The two fade sprites, "fade1.bmp" and "fade2.bmp". */
ObjB D_801F6440[2];
s32 D_801F6528;

#include "variables.h"

/* RUN 2'S OBJECT: vram [0x8010E0D0, 0x80110518), 24 functions, 5192 bytes.
 * The LOWEST C object in the ROM -- everything below it is SN's hand-written
 * host-comms and exception plumbing.
 *
 * ALL 24 FUNCTIONS ARE C. It is the front end: the two "fade" sprites that
 * slide across the screen between states (func_8010E2F4..func_8010E6AC), the
 * boot logo screens (func_8010E86C), the teardown (func_8010EBE8), the
 * foreground actors that swing in and out (func_8010EEF8..func_8010F94C), and
 * the menu state machine with its handler table (func_8010F9C0..end).
 *
 * Four things found here that are not this object's alone:
 *
 *   - `if (c) { ...; return 1; } rest; return 0;` and its mirror image do NOT
 *     lay out in source order. jump.c's "if (foo) bar; else break;" rewrite
 *     (gcc-2.7.2.3 jump.c:1800) swaps the two ranges whenever the second ends
 *     in an unconditional jump, which a `return` is, so the block
 *     the ROM has LAST is the one the source wrote FIRST. func_8010E0D8 and
 *     func_8010E174 are `if (!c) { short; return 0; } long; return 1;` and
 *     the ROM has the short arm at the bottom. A result variable also gives
 *     that layout but costs $v0 for the block's constants (func_8010E174).
 *   - func_8010E2B4 and func_8010E2F4 are non-static `__inline`: each exists
 *     at its own address and open-coded in a later function. The tell is
 *     addressing -- out of line the two sprites are $s0 and $s0 + 0x74, in
 *     the copies they are two separate `la`s.
 *   - An address held in a hoisted register says which SYMBOL the access was
 *     spelled against. func_8010F520 reads the word at 0x801F6138 as
 *     0x10($s2), $s2 being &D_801F6128[0]; a separate extern cannot become
 *     that, so the word is D_801F6128[4] everywhere in this file.
 *   - tools/try_match.sh reported func_8010E2F4 as a full match with two
 *     store chains in the wrong order: the six `sb` differ only in their
 *     relocation addends, which it masks. The linked verify caught it.
 *     notes/code_8010E0D0/rcmp.py resolves D_/func_ relocations against the
 *     ROM before comparing and was used for everything after that.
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

/* The actor and its graphics chain as src/code_8011C7F0.c spells them (that
 * file's Actor is src/code_801425D0.c's, at its offsets). padCC runs to 0xE4,
 * the size func_8010EEF8 allocates and the stride code_801425D0 measured. */

/* Only the link of src/code_8014A5C0.c's 0x38-byte Spr is reached here. */

/* The scene-object bank table and the two allocation arrays, exactly as
 * src/code_8011C7F0.c declares them for func_8011CAF8. */

/* One front-end state: up to seven handlers run in turn, and a menu of up to
 * ten items. 0xEC is the ROM's index multiply ((n*15*4 - n)*4) and the items'
 * 0x14 stride its (n*5)*4; func_801100B8 reaches cur, count and the items
 * through the State it is handed. Item unk00 is the kind (1..3 selectable, 3
 * skipped by up/down, 4 the terminator), unk04/unk08 the cursor position and
 * unk10 the state to enter. */


/* The fade's direction (-1, 0, +1) and speed, its "busy" flag, and whether
 * the sprites are loaded. */
extern f32    D_801E64C4;
extern s32    D_801E64CC;
extern State  D_801E58BC[];
extern u32    D_801E64B8;
extern u32    D_801E64BC;
extern s32    D_801E58B0;
/* Per-actor rest x, rest y and a rest rotation term, eight slots each (the
 * three arrays are 0x20 apart), and the swing amplitudes and speeds. The
 * rotation term is read from unk78[1] and written back, displaced, to
 * unk78[0]: +0x7C and +0x78 in the ROM. */
extern f32    D_801E652C[];
extern f32    D_801E654C[];
extern f32    D_801E656C[];
/* Per-slot kind, start tick and bounce factor (initialised data), and the
 * divisor that turns an amplitude into the rotation term. */
extern s32    D_801E64FC[];
extern f32    D_801E64E8[];
extern f32    D_801E658C;
extern s32    D_801E64F8;
/* The logo screens' tick counter (unsigned: every test on it is sltiu) and
 * which screen is up. */
extern u32    D_801E64D4;
extern s16    D_801E64D8;
/* The menu cursor sprite. */
extern ObjB   D_801F9208;
extern Fog    D_801ED400;
/* osTvType. */
extern Unk801F1B24 D_801F1B24[];
/* The stick's repeat delay. */
extern s16    D_801E6590;
/* The cursor's target scale and x offset, and the integer position it is
 * easing towards (also written by func_80112F80 in the next object). */
extern f32    D_801E5890;
extern u8     D_80092030[];
extern u8     D_800B7830[];

int  abs(int x);
void func_8011FF08(ObjB *node);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_801C066C(s32 arg0, s32 arg1);
void func_8014AA20(ObjC *node);
s32  func_80139CA0(char *name);
void func_80162694(void *arg0);
void func_801890EC(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void func_80188FD8(LightNode *n);
void func_801B6370(void);
void func_8010E558(void);
s32  func_8010FC10(s32 *arg0);
void func_8010EBE8(void);
void func_8010FB80(s32 arg0);

/* The head of this object's .rodata run (rcsid run 2, ROM 0x10A0..0x1220): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/code_80133E60.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_801000A0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void func_8010E0D0(void) {
}

/* Leaves the fade screen once D_801E64C8 is set: black background, both fades
 * to 300, both framebuffers cleared, then on to game mode 0xF. Written as an
 * early return: jump.c's "if (foo) bar; else break;" rewrite then swaps the
 * two ranges, which is the ROM's layout with the short arm last. The opposite
 * spelling puts the short arm first. func_8010E174 below has the same shape
 * and cannot be spelled with a result variable instead (its constants would
 * take $v0); this one could, and follows its sibling. Two statements for the
 * fade pair (unk0C, unk0E), in this order: a chained assignment stores the
 * target first. */
s32 func_8010E0D8(MenuInput *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
    func_80122F9C();
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010FB80(0xF);
    return 1;
}

/* As func_8010E0D8, into the practice level: slot 6 of the save table is
 * cleared and made current. cse folds the index of the first D_801EAA44
 * reference to the 6 just stored; the second, across the call, reloads it. */
s32 func_8010E174(MenuInput *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    D_801E589C = 1;
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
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

/* Drops both fade sprites' tiles. __inline and not static for the same
 * reason as func_8010E2F4 below: func_8010EBE8 contains an open-coded copy. */
__inline void func_8010E2B4(void) {
    func_8011FF08(&D_801F6440[0]);
    func_8011FF08(&D_801F6440[1]);
    D_801E64CC = 0;
}

/* Loads the two fade sprites and parks them off screen, left and right.
 * __inline and not static: the ROM has this body out of line here AND
 * open-coded in func_8010E400 and func_8010E560, where the two sprite
 * addresses are separate `la`s instead of $s0 and $s0 + 0x74. One source,
 * both shapes: MATCHING_GUIDE's note on expand_inline_function is the likely
 * mechanism, the measurement is that all three copies match from this body.
 * The colour bytes are one chain, like the two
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

/* The boot logo screens, one call a tick, returning 1 when done. Tick 1
 * builds the backdrop -- the N64 logo, or the licence screen straight away
 * when osTvType is non-zero -- which fades in over ticks 2..69. A press after
 * tick 125 swaps in the licence screen, a second after tick 250 leaves.
 *
 * Forced by the ROM, each with the alternative measured:
 *  - `goto done`: the non-zero osTvType path enters the one copy of the
 *    teardown directly. A flag tested by the second `if` is not threaded away
 *    (174 words), and writing the teardown twice leaves two copies of both
 *    loops (189), because cross-jumping stops at a label.
 *  - the tick window is two nested tests: `>= 2 && < 70` folds to one range
 *    check (addiu -2 / sltiu 68).
 *  - the alpha step re-reads the member in each arm; cross-jumping merges the
 *    two byte stores and the shared QImode load is what leaves the ROM's
 *    `andi`. A u8 local is promoted to SImode and has none.
 *  - the ternary names "n64.bmp" first: that is the pool order, and the
 *    opposite test sense flips the `bnez` to `beqz`. */
s32 func_8010E86C(MenuInput *arg0, State *arg1) {
    s32 i;

    if (D_801E64D4 == 0) {
        func_8014F510(0);
        D_801EC7DA = 30000;
    }
    if (D_801E64D4 == 1) {
        D_801F6098 = func_8013FCDC(0x70, 1, "Backdrop");
        D_801F6098->unk6C = D_801F6098->unk6D = D_801F6098->unk6E = 0xFF;
        D_801F6098->unk6F = 0;
        D_801F6098->unk4C = 10;
        func_8014AA20(D_801F6098);
        func_8014FCF8(&D_801F6098->unk48,
                      func_80139CA0((D_80000300 == 0) ? "n64.bmp" : "licence.bmp"), 1);
        D_801F6098->unk58 = 0x400;
        D_801F6098->unk5A = 0x400;
        D_801ED400.r = 0;
        D_801ED400.g = 0;
        D_801ED400.b = 0;
    }
    if (D_801E64D4 >= 2) {
        if (D_801E64D4 < 70) {
            if (D_801F6098->unk6F < 0xFF) {
                if (D_801F6098->unk6F + 10 < 0x100) {
                    D_801F6098->unk6F += 10;
                } else {
                    D_801F6098->unk6F = 0xFF;
                }
            }
        }
    }
    D_801E64D4++;
    if (D_801E64D4 == 125 || D_801E64D4 == 250) {
        func_8014D4D0();
    }
    if (D_801E64D4 > 125 && func_8014D5E0() != 0 && D_801E64D8 == 0) {
        if (D_80000300 != 0) {
            goto done;
        }
        D_801E64D8 = 1;
        func_8014FCF8(&D_801F6098->unk48, func_80139CA0("licence.bmp"), 1);
        func_8014D548();
    }
    if (D_801E64D4 > 250 && func_8014D5E0() != 0 && D_801E64D8 == 1) {
done:
        for (i = 0; i < 5; i++) {
            func_80141720(&D_8028F7DC[i].unk00);
        }
        for (i = 0; i < 38; i++) {
            func_80141720(&D_801F1B24[i].unk00);
        }
        func_8011C810();
        return 1;
    }
    return 0;
}

/* Pulses the two highlight colours: D_801E64B8 is the alpha, chasing the
 * random target D_801E64BC by -6 / +5 a tick; a new target is drawn once it
 * is within 6. Both are unsigned (sltu), and each test re-reads the alpha the
 * previous one may have stored. */
s32 func_8010EB14(void) {
    D_801F6310.unk20 = 0;
    D_801F6310.unk21 = 0xFF;
    D_801F6310.unk22 = 0;
    D_801F6310.unk23 = D_801E64B8;
    D_801F6388.unk20 = 0;
    D_801F6388.unk21 = 0xFF;
    D_801F6388.unk22 = 0xE6;
    D_801F6388.unk23 = ~D_801E64B8;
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

/* Tears the front end down: sprites, backdrop, the foreground actors, every
 * bank's allocations and both sprite lists, then hands the upper region back
 * to the heap. The second half is src/code_8011C7F0.c's func_8011CAF8 nearly
 * statement for statement and is spelled as that file spells it. The first
 * three calls after func_80145D88 are func_8010E2B4 open-coded: its two
 * sprite addresses are separate `la`s here, $s0 and $s0 + 0x74 out of line. */
void func_8010EBE8(void) {
    s32 i;
    s32 j;
    ObjB *b;
    ObjB *bnext;
    Spr *a;
    Spr *anext;

    D_801EFC92 = 3;
    D_801ED3BC = 1.0f;
    func_80155A44("killtitle");
    func_80145D88();
    func_8010E2B4();
    func_8011FF08(&D_801F9208);
    func_80141720(&D_801F6098);
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
    func_80122F9C();
    func_8010F94C();
    D_801E7530[0].unk00 = 4;
    D_801E58B4 = 1;
    D_801E58A4 = 1;
    D_801E58A8 = 7;
    D_801E747C = 0;
    D_801E6608 = 0x1F;
    D_8028F9C8.unk12C = 0;
    D_802004E0 = 0;
    func_80141874();
    func_8014A9D8();
    func_8014ABEC();
    func_8015C758();
    func_8014A9FC();
    func_80188F90();
    func_801779F0();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < D_8028F828[i].unk08; j++) {
            func_80162694(D_8028F828[i].unk0C[j].unk04->unk0C);
        }
        func_80141720(&D_8028F828[i].unk04);
        D_8028F828[i].unk08 = 0;
    }
    for (i = 0; i < 5; i++) {
        func_80141720(&D_8028F7DC[i].unk00);
    }
    for (i = 0; i < 38; i++) {
        func_80141720(&D_801F1B24[i].unk00);
    }
    for (b = D_8028D9C0.sentinel.next; b != &D_8028D9C0.sentinel; b = bnext) {
        bnext = b->next;
        func_8011FF08(b);
        b->next = NULL;
        func_80141720(&b);
    }
    func_8014A9D8();
    for (a = D_802892D8.sentinel.next; a != &D_802892D8.sentinel; a = anext) {
        anext = a->next;
        func_80141720(&a);
    }
    func_8011C810();
    func_8011FD80();
    func_80141874();
    func_801456DC();
    func_801627AC(&D_8028F8E0);
    func_801627AC(&D_8028F9C8.unk004);
    func_8013FC38(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);
    func_80150EA4(0);
    func_80162BE0();
}

/* Creates one foreground actor from model `name`: position, Euler rotation,
 * scale, and an alpha that also sets flag 2 on the model unless it is 0xFF.
 * Every actor's quaternion is then rebuilt from its rotation. Each access
 * goes back through D_80269F40[D_801EC860], as the ROM reloads it. */
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz,
                   f32 sx, f32 sy, f32 sz, s32 alpha) {
    s32 i;

    D_80269F40[D_801EC860] = func_8013FCDC(0xE4, 1, "FGObj");
    func_80142928(D_80269F40[D_801EC860], name, x, y, z, 0);
    D_80269F40[D_801EC860]->unkBC.x = sx;
    D_80269F40[D_801EC860]->unkBC.y = sy;
    D_80269F40[D_801EC860]->unkBC.z = sz;
    D_80269F40[D_801EC860]->unk78.x = rx;
    D_80269F40[D_801EC860]->unk78.y = ry;
    D_80269F40[D_801EC860]->unk78.z = rz;
    if (alpha != 0xFF) {
        D_80269F40[D_801EC860]->unkC8->unk0C->flags.h.h32 |= 2;
    }
    D_80269F40[D_801EC860]->unk26 = alpha;
    D_801EC860++;
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
}

/* Records the first n foreground actors' rest position (x, y) and rotation
 * term, then resets the four swing slots: amplitude 300, speed 4, stage 1. */
void func_8010F0B8(s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        D_801E652C[i] = D_80269F40[i]->unk34.x;
        D_801E654C[i] = D_80269F40[i]->unk34.y;
        D_801E656C[i] = D_80269F40[i]->unk78.y;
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
        D_801E652C[i] = D_80269F40[i]->unk34.x;
        D_801E654C[i] = D_80269F40[i]->unk34.y;
        D_801E656C[i] = D_80269F40[i]->unk78.y;
        D_801F6430[i] = 3.0f;
    }
}

/* The foreground actors swinging in, once a tick: each takes its alpha from
 * slot 0's amplitude, is displaced from its rest position along the axis and
 * sign its kind (D_801E650C) names -- 0/1 plus/minus in y, 2/3 minus/plus in x
 * at 1.6 times the amplitude -- with unk78[0] displaced to match, and has its
 * amplitude grown by a speed that itself grows 0.8 a tick, up to 500.
 *
 * The alpha is one conditional expression assigned to the member: the ROM
 * loads the actor pointer before the first test and stores in every arm. As
 * if/else statements it is 190 words. 111.0f in the first test and 110.0f in
 * the others are the ROM's two literals. D_801F6128[4] is discussed at its
 * declaration. 1.6 and 0.8 are doubles. */
void func_8010F23C(s32 n) {
    s32 i;

    D_801E5898 = 0;
    for (i = 0; i < n; i++) {
        D_80269F40[i]->unk26 = (D_801F6128[4] < 2)
            ? (((111.0f - D_801F60A0[0]) * 255.0f / 110.0f > 255.0f) ? 0xFF
               : (((110.0f - D_801F60A0[0]) * 255.0f / 110.0f < 0.0f) ? 0
                  : (110.0f - D_801F60A0[0]) * 255.0f / 110.0f))
            : 0xFF;
        switch (D_801E650C[i]) {
        case 0:
            D_80269F40[i]->unk34.y = D_801E654C[i] + D_801F60A0[i];
            D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
            break;
        case 1:
            D_80269F40[i]->unk34.y = D_801E654C[i] - D_801F60A0[i];
            D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
            break;
        case 2:
            D_80269F40[i]->unk34.x = D_801E652C[i] - D_801F60A0[i] * 1.6;
            D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
            break;
        case 3:
            D_80269F40[i]->unk34.x = D_801E652C[i] + D_801F60A0[i] * 1.6;
            D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
            break;
        }
        if (D_801F60A0[i] < 500.0f) {
            D_801F60A0[i] += D_801F6430[i];
            D_801F6430[i] += 0.8;
        }
    }
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
}

/* The same actors swinging back out: as func_8010F23C (at 1.2 times the
 * amplitude), but each slot waits for its own start tick (D_801E64FC against
 * the D_801E64F8 counter), shrinks its amplitude, and on reaching 1 reverses
 * its speed scaled by D_801E64E8 and moves to the next stage -- a bounce. At
 * stage 3 the actor is put back at rest; the `j` loop that does it indexes
 * with `i`, as the ROM does (its five pointers are copies of the outer
 * loop's and none of them advances). D_801E5898 reports the last slot done.
 *
 * `D_801E64F8 > D_801E64FC[i]` is spelled in the ROM's load order; the other
 * way round the two loads swap. */
void func_8010F520(s32 n) {
    s32 i;
    s32 j;

    if (D_801F6128[n - 1] >= 3) {
        D_801E5898 = 1;
    } else {
        D_801E5898 = 0;
    }
    for (i = 0; i < n; i++) {
        if (D_801F6128[i] < 4) {
            D_80269F40[i]->unk26 = (D_801F6128[4] < 2)
                ? (((111.0f - D_801F60A0[0]) * 255.0f / 110.0f > 255.0f) ? 0xFF
                   : (((110.0f - D_801F60A0[0]) * 255.0f / 110.0f < 0.0f) ? 0
                      : (110.0f - D_801F60A0[0]) * 255.0f / 110.0f))
                : 0xFF;
            switch (D_801E650C[i]) {
            case 0:
                D_80269F40[i]->unk34.y = D_801E654C[i] + D_801F60A0[i];
                D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
                break;
            case 1:
                D_80269F40[i]->unk34.y = D_801E654C[i] - D_801F60A0[i];
                D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
                break;
            case 2:
                D_80269F40[i]->unk34.x = D_801E652C[i] - D_801F60A0[i] * 1.2;
                D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
                break;
            case 3:
                D_80269F40[i]->unk34.x = D_801E652C[i] + D_801F60A0[i] * 1.2;
                D_80269F40[i]->unk78.x = D_801E656C[i] + D_801F60A0[i] / D_801E658C;
                break;
            }
            if (D_801E64F8 > D_801E64FC[i]) {
                D_801F60A0[i] -= D_801F6430[i];
                if (D_801F60A0[i] < 0.0f) {
                    D_801F60A0[i] = 0.0f;
                }
                D_801F6430[i] += 0.8;
                if (D_801F60A0[i] < 1.0f) {
                    D_801F6430[i] *= -D_801E64E8[i];
                    D_801F6128[i]++;
                }
                if (D_801F6128[i] >= 3) {
                    for (j = 0; j < n; j++) {
                        D_80269F40[i]->unk34.x = D_801E652C[i];
                        D_80269F40[i]->unk34.y = D_801E654C[i];
                        D_80269F40[i]->unk78.x = D_801E656C[i];
                        D_801F60A0[i] = 0.0f;
                    }
                }
            }
        }
    }
    D_801E64F8++;
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
}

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
 * in $a1 and indexes funcs[] off that same register.
 *
 * The count is stored before D_801F6128[4] is cleared. Written the other way
 * round the clear is emitted ahead of the index multiply and the `.count`
 * load, 81/92; the ROM has it after them. (With the word declared as a scalar
 * of its own the opposite statement order is the one that matches -- a scalar
 * store sinks below that load and an array element's does not, presumably
 * MEM_IN_STRUCT_P; not confirmed in a dump. func_8010F520 rules the scalar
 * declaration out.) */
void func_8010F9C0(MenuInput *arg0) {
    D_801F613C = D_801E58BC[D_801E58B4].count;
    D_801F6128[4] = 0;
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

/* The front-end menu, once a tick. Tick 0 sets the scene up -- light, ambient,
 * fog and, for every state but 0, the "backgr.bmp" backdrop -- and the rest
 * turns the pad into an input code for the state machine: 0/1 stick down/up
 * (with a six-tick repeat delay), 4 select, 5 back, 6 nothing.
 *
 * Forced by the ROM, each with the alternative measured:
 *  - `input` is assigned 6 twice, by its initialiser and again after the
 *    setup block: both `sw` are in the ROM, and dropping the initialiser
 *    loses the first (267 words).
 *  - the fog colour is three statements in the backdrop arm (stores r, g, b)
 *    and one chain in the other (stores b, g, r). Spelled alike the two arms
 *    cross-jump into one copy (262 words).
 *  - `enable = 1` is written once, after the join. Written at the end of both
 *    arms it shares an address register with the `enable = 0` above, which
 *    costs $s1 and a larger frame. */
void func_8010FC84(void) {
    MenuInput input = { 6 };

    if (D_801E747C == 0) {
        func_80155A44("domenu");
        D_801E58B0 = 0;
        D_801EFC92 = 2;
        func_8011FD80();
        D_8028F9C8.unk100 = &D_801ED3C4;
        D_801ED400.enable = 0;
        D_801ED400.r = 0;
        D_801ED400.g = 0;
        D_801ED400.b = 0;
        func_8012C2B0(D_80092030, 0, 0x25800);
        func_8012C2B0(D_800B7830, 0, 0x25800);
        func_8014D548();
        func_801890EC(&D_801F6040, 0xFF, 0xC8, 0xFF, 0xFF, 0xC8, 0xFF, 4.0f, 1.0f, 0.0f);
        D_801F6040.next = NULL;
        func_80188FD8(&D_801F6040);
        func_801891E4(&D_802991A0, 100, 80, 80);
        func_8012A738(0, 0, 0);
        D_801E7530[0].unk0C = 0xFF;
        D_801E7530[0].unk0E = 300;
        if (D_801E58B4 != 0) {
            if (D_801E58B8 == 0) {
                func_8014F510(0);
                func_80150EA4(70);
            }
            D_801E58B8 = 0;
            func_801B6370();
            func_80177A14(60);
            func_8011C810();
            D_801F6098 = func_8013FCDC(0x70, 1, "Backdrop");
            D_801F6098->unk6C = D_801F6098->unk6D = D_801F6098->unk6E = D_801F6098->unk6F = 0xFF;
            func_8014AA20(D_801F6098);
            func_8014FCF8(&D_801F6098->unk48, func_80139CA0("backgr.bmp"), 1);
            D_801F6098->unk58 = 0x400;
            D_801F6098->unk5A = 0x400;
            D_801ED400.r = 0;
            D_801ED400.g = 0;
            D_801ED400.b = 0;
        } else {
            D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        }
        D_801ED400.enable = 1;
        D_801ED400.min = 990;
        D_801ED400.max = 1000;
        D_801EC7DA = 2500;
        D_801E7530[0].unk0C = 0;
        D_801E7530[0].unk0E = 0;
        func_80145680(1);
        func_80155AE4("domenu");
    }
    input.code = 6;
    D_801E747C++;
    if (D_801E5898 != 0) {
        if (D_801FAA90[D_80202218].unk036[0] != 0 || D_801FAA90[D_80202218].unk036[3] != 0) {
            input.code = 4;
        }
    }
    if (D_801E5898 != 0) {
        if (D_801FAA90[D_80202218].unk036[1] != 0) {
            if (D_801E58B4 != 1) {
                input.code = 5;
            }
        }
    }
    if (D_801E6590 == 0) {
        if (D_801FAA90[D_80202218].stickY != 0) {
            if (abs(D_801FAA90[D_80202218].stickY) > 40) {
                D_801E6590 = 6;
            }
            if (D_801FAA90[D_80202218].stickY > 40) {
                input.code = 1;
            } else if (D_801FAA90[D_80202218].stickY < -40) {
                input.code = 0;
            }
        }
    } else {
        D_801E6590--;
    }
    func_80125040();
    func_8010F9C0(&input);
    func_8010E6AC();
}

/* The menu handler: eases the cursor sprite a third of the way to the current
 * item each tick, steps its scale towards D_801E5890 by 120, and then acts on
 * the input code -- 0/1 move down/up over the kind-3 items, 2/3 step to the
 * next/previous item if it is selectable, 4 select, 5 back.
 *
 * Read off the opcodes: the item's x goes through the unsigned int-to-float
 * path (cvt.d.w, bgez, add 4294967296.0) and its y through cvt.s.w, and `cur`
 * is compared with sltu, so unk04 and cur are u32. Each range test on the
 * item kind is two nested ifs; `> 0 && < 4` folds to addiu -1 / sltiu 3. The
 * jump table has seven slots, so input 6 has a case of its own. Case 3's
 * wrap stores `count`, not count - 1, as the ROM does. */
s32 func_801100B8(MenuInput *input, State *state) {
    D_801F63FC = (f32)state->items[state->cur].unk04 + D_801E6598;
    D_801F6400 = state->items[state->cur].unk08;
    D_801F9208.unk0C -= (D_801F9208.unk0C - (f32)D_801F63FC) / 3.0f;
    D_801F9208.unk10 -= (D_801F9208.unk10 - (f32)D_801F6400) / 3.0f;
    if ((f32)D_801F9208.unk18 < D_801E5890) {
        D_801F9208.unk18 += 120;
        D_801F9208.unk1C += 120;
    }
    if ((f32)D_801F9208.unk18 > D_801E5890) {
        D_801F9208.unk18 -= 120;
        D_801F9208.unk1C -= 120;
    }
    if (D_801F9208.unk18 < 350) {
        D_801E5890 = 1024.0f;
    }
    if (D_801F9208.unk18 > 909) {
        D_801F9208.unk18 = 0x400;
        D_801F9208.unk1C = 0x400;
    }
    switch (input->code) {
    case 0:
        if ((u32)state->cur < D_801F613C - 1) {
            func_801793DC(0xD4, 100, 0x80, 0x80);
        }
        state->cur++;
        while (state->items[state->cur].unk00 == 3) {
            state->cur++;
        }
        if (state->items[state->cur].unk00 == 4) {
            state->cur--;
        }
        break;
    case 1:
        if ((u32)state->cur > D_801F6128[4]) {
            func_801793DC(0xD4, 100, 0x80, 0x80);
        }
        if (state->cur == 0) {
            state->cur = 1;
        }
        state->cur--;
        while (state->items[state->cur].unk00 == 3) {
            state->cur--;
        }
        break;
    case 2:
        if (state->items[state->cur + 1].unk00 > 0) {
            if (state->items[state->cur + 1].unk00 < 4) {
                state->cur++;
                if (state->items[state->cur].unk00 == 4) {
                    state->cur = 0;
                }
            }
        }
        return 1;
    case 3:
        if (state->cur == 0) {
            if (state->items[state->count - 1].unk00 > 0) {
                if (state->items[state->count - 1].unk00 < 4) {
                    state->cur = state->count;
                }
            }
        } else {
            if (state->items[state->cur - 1].unk00 > 0) {
                if (state->items[state->cur - 1].unk00 < 4) {
                    state->cur--;
                }
            }
        }
        return 1;
    case 4:
        if (state->items[state->cur].unk10 != 0xD) {
            D_801E58A4 = state->items[state->cur].unk10;
            D_801E6608 = 0x1F;
        }
        func_801793DC(0xD8, 100, 0x80, 0x80);
        D_801F9208.unk18 = 700;
        D_801F9208.unk1C = 700;
        D_801E5890 = 300.0f;
        return 1;
    case 5:
        D_801E58A4 = 1;
        func_801793DC(0xD9, 100, 0x80, 0x80);
        return 1;
    case 6:
        break;
    }
    return 0;
}

/* THIS OBJECT'S .data, vram 0x801E5890..0x801E659C (ROM 0xE6890..0xE759C),
 * defined here in the ROM's order, below every function it names
 * (notes/code_8010E0D0_DATA.md). It starts behind asm/main.s's memory map
 * (D_801E5840, 0x50 bytes); "@@8" debris at 0x801E659C ends it. The other
 * files' screen functions the state table names are declared here without a
 * prototype, as this codebase declares a function it calls through a
 * different signature (owner ruling 2026-12-01): each table slot is called
 * as (MenuInput *, State *). This file's own handlers in the table
 * (func_8010E86C, func_8010E174, func_8010E0D8) take those two arguments:
 * they were declared (void), and with the parameters they are
 * byte-identical (-O2, unused).
 * Pieces nothing references are marked UNKNOWN where they stand. */
/* The one handler whose definition genuinely differs from the slot it sits
 * in: func_80112830 (state 1, slot 0) returns nothing. Its initialiser draws
 * gcc's "incompatible pointer type" warning; the ROM cannot show whether the
 * original cast it, so it is not cast here. */
void func_80112830();
s32 func_801128C8();
s32 func_80112F58();
s32 func_80112F80();
s32 func_80112E18();
s32 func_80112338();
s32 func_80110598();
s32 func_801126C4();
s32 func_80118590();
s32 func_80118580();
s32 func_801170DC();
s32 func_80117020();
s32 func_801151C8();
s32 func_80115CE4();
s32 func_80115144();
s32 func_80118B70();
s32 func_801198D0();
s32 func_8011A6EC();
s32 func_80114C5C();
s32 func_80114CC0();
s32 func_80114F64();
s32 func_801145A4();
s32 func_8011A85C();
s32 func_8011A900();
s32 func_80118D54();
s32 func_801190BC();
s32 func_8011A99C();
s32 func_8012BCA8();
void func_80110520();

f32 D_801E5890 = 1.0f;
s32 D_801E5894 = 1;
s32 D_801E5898 = 0;
s32 D_801E589C = 0;
f32 D_801E58A0 = 0.0f;
s32 D_801E58A4 = 13;
s32 D_801E58A8 = 0;
/* UNKNOWN: a word nothing references; its bytes are 0.3f. */
f32 D_801E58AC = 0.3f;
s32 D_801E58B0 = 0;
s32 D_801E58B4 = 0;
s32 D_801E58B8 = 1;

/* The front end's thirteen screens (State, include/structs.h): the handlers
 * the dispatcher calls by slot, the cursor, the item count and the items.
 * 36 words of it were raw code addresses in the ROM's data; they are the
 * functions named here. */
State D_801E58BC[13] = {
    { { func_8010E86C, func_8012BCA8, 0, 0, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 100, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { func_80112830, func_801128C8, func_80112F58, func_80112F80, 0, 0, func_80112E18 },
      0, 5,
      {
          { 0, 50, 230, 0, 9 },
          { 0, 145, 48, 0, 2 },
          { 0, 120, 93, 0, 11 },
          { 0, 122, 135, 0, 3 },
          { 0, 110, 180, 0, 12 },
          { 4, 0, 0, 0, 0 },
      } },
    { { func_80112338, 0, 0, func_80110598, 0, 0, func_801126C4 },
      0, 4,
      {
          { 0, 95, 60, func_8010E0D0, 13 },
          { 0, 80, 120, 0, 8 },
          { 0, 80, 149, 0, 5 },
          { 0, 78, 184, func_80110520, 13 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, func_80118590, func_80118580, func_801170DC, 0, 0, func_80117020 },
      0, 4,
      {
          { 0, 116, 70, func_8010E0D0, 13 },
          { 0, 116, 103, func_8010E0D0, 13 },
          { 0, 116, 157, func_8010E0D0, 6 },
          { 0, 107, 185, 0, 4 },
          { 4, 0, 0, 0, 0 },
      } },
    { { func_801151C8, func_80115CE4, 0, func_80115144, 0, 0, 0 },
      0, 1,
      {
          { 0, 160, 200, 0, 3 },
          { 4, 0, 0, 0, 0 },
      } },
    { { func_80118B70, func_801198D0, func_8011A6EC, 0, 0, 0, 0 },
      0, 2,
      {
          { 0, 100, 100, 0, 8 },
          { 0, 100, 130, 0, 8 },
          { 4, 0, 0, 0, 0 },
      } },
    { { func_80114C5C, func_80114CC0, func_80114F64, 0, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 300, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, func_801145A4, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 100, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, func_8011A85C, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 300, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, func_8011A900, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 300, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, 0, func_80118D54, func_801190BC, func_8011A99C, 0, 0 },
      0, 2,
      {
          { 0, 75, 93, 0, 1 },
          { 0, 57, 132, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, func_8010E174, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 300, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
    { { 0, 0, 0, func_8010E0D8, 0, 0, 0 },
      0, 1,
      {
          { 0, 100, 300, 0, 1 },
          { 4, 0, 0, 0, 0 },
      } },
};

u32 D_801E64B8 = 0;
u32 D_801E64BC = 0xFF;
s32 D_801E64C0 = 0;
f32 D_801E64C4 = 1.0f;
s32 D_801E64C8 = 1;
s32 D_801E64CC = 0;
/* UNKNOWN: a word nothing references; its bytes are 0.5f. */
f32 D_801E64D0 = 0.5f;
u32 D_801E64D4 = 0;
s16 D_801E64D8 = 0;
/* UNKNOWN: three words nothing references, each 1.0f by its bytes. */
f32 D_801E64DC[3] = { 1.0f, 1.0f, 1.0f };
f32 D_801E64E8[4] = { 0.35f, 0.3f, 0.25f, 0.2f };
s32 D_801E64F8 = 0;
s32 D_801E64FC[4] = { 0, 8, 16, 24 };
s32 D_801E650C[8] = { 1, 2, 0, 3, 0, 0, 0, 0 };
f32 D_801E652C[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
f32 D_801E654C[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
f32 D_801E656C[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
f32 D_801E658C = 10.0f;
s16 D_801E6590 = 0;
/* UNKNOWN: a word nothing references, between the s16 above and the float
 * below, which would otherwise sit at 0x801E6594. */
s32 D_801E6594 = 0;
f32 D_801E6598 = 0.0f;
