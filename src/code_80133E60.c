#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 17'S OBJECT: vram [0x80133E60, 0x80139C34), 9 functions, 24020 bytes.
 *
 * This is one of the two seams notes/MAIN_CARVE.md investigated and DECLINED,
 * on the ground that "the two internal seams have NO fill at all" and each was
 * a ~78% FLUSH bet. That is still true of the fill; what has changed is that a
 * second mechanism is available.
 *
 * THE LOWER SEAM IS PROVED BY OPTIMISATION LEVEL, measured for both objects:
 *
 *   `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer setup)
 *   occurs NINE times in [0x80133E60, 0x80139C34) -- at 0x80133E6C,
 *   0x8013408C, 0x80135578, 0x80136418, 0x801364E4, 0x80136714, 0x80139914,
 *   0x801399F4, 0x80139AD8 -- and NOT ONCE in [0x80133900, 0x80133E60).
 *
 * The nine are one per function, each inside its function's prologue. Below
 * the seam there is no frame pointer at all, and the two clearest cases
 * exclude -O0 outright rather than merely failing to show it: func_80133900's
 * FIRST instruction is `addu $a3,$a0,$zero`, with no stack adjustment
 * anywhere, and func_80133B90 is three instructions long
 * (lw 0xDC($a0) / jr $ra / move). At -O0 this cc1 allocates a frame and
 * spills every parameter to it before use, so neither shape is reachable at
 * -O0. A different optimisation level cannot be the same translation unit.
 *
 * BY FILL CLASS THE SEAM IS STILL FLUSH and nothing changes that:
 * func_80133E24's jr $ra is at 0x80133E58, its delay slot at 0x80133E5C, and
 * 0x80133E60 is `addiu $sp,$sp,-0x30` with no padding between. The fill
 * oracle is simply silent here; the opt-level argument is what makes the
 * boundary a proof, exactly as for code_8017F25C's head.
 *
 * THE UPPER SEAM IS FILL-PROVED: twelve non-zero bytes
 * "30C02E69 64617461 24340000" -- ASCII ".idata$4" -- at 0x80139C34, after
 * func_80139ACC's jr $ra at 0x80139C2C and its delay slot. Carved as
 * asm/main2z2; the object above it is src/code_80139C40.c.
 *
 * THE RCSID PARTITION AGREES, derived independently: run 17's 140 references
 * span instructions 0x8013647C..0x80139C0C, every one inside this range, and
 * run 16's single reference (-1.0f at 0x80105934) is at 0x80133D9C, below the
 * seam. No function references two runs.
 *
 * SPLAT MIS-SPLITS THIS OBJECT 9 -> 22. The extents are declared in
 * linker_scripts/symbol_addrs.txt; every merged address was checked three
 * ways and the function count is confirmed by the nine frame setups.
 *
 * RODATA: the object owns run 17, ROM 0x6940..0x6B9C (glover.yaml). It is
 * the period assembler's li.s/li.d pool and nothing else, per function in
 * first-use order, so the functions below write their constants as plain
 * literals and must stay in text order.
 */

/* The head of the run: the unreferenced "$Revision:" pair every source file
 * in this ROM emits. Nothing points at it, so splat cannot place it by
 * migration; it has to lead the file's rodata by hand or every later literal
 * in the run is emitted 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/D_80105940.s")

/* The actor sub-objects this file reaches (tags from include/structs.h; only
 * the members this file touches are named, at the widths its loads and
 * stores have). */
typedef struct ActStats {                      /* Actor.unkD4 */
    /* 0x00 */ u8  unk00[4];
    /* 0x04 */ s16 unk04;      /* lh 0x4($v0) at 0x80136424 */
} Stats;

typedef struct ActBeh {                        /* Actor.unkD0 */
    /* 0x00 */ u8  pad00[0x25];
    /* 0x25 */ u8  unk25;
    /* 0x26 */ u8  pad26[2];
    /* 0x28 */ f32 unk28;
} Beh;

typedef struct ActCol {                        /* Actor.unkD8 */
    /* 0x000 */ u8  pad000[0x70];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ f32 unk074;
} Col;

/* The camera object at 0x8028F9C8, member for member as src/code_80162BE0.c
 * declares it (that file has the evidence for the base and for the actor
 * record at +4). One member is added: the word at +0x17C, inside what that
 * file carries as `u8 unk178[0x10]`, which func_801364D0 clears with
 * `sw $zero` (0x80136684). */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ f32   unk0E8;
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;
    /* 0x0F4 */ f32   unk0F4;
    /* 0x0F8 */ s32   unk0F8;
    /* 0x0FC */ s32   unk0FC;
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ Vec3f *unk104;
    /* 0x108 */ Vec3f *unk108;
    /* 0x10C */ Vec3f *unk10C;
    /* 0x110 */ Vec3f unk110;
    /* 0x11C */ s32   unk11C;
    /* 0x120 */ Vec3f unk120;
    /* 0x12C */ s32   unk12C;
    /* 0x130 */ s32   unk130;
    /* 0x134 */ Vec3f unk134;
    /* 0x140 */ Vec3f unk140;
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ f32   unk150;
    /* 0x154 */ f32   unk154;
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   unk15C;
    /* 0x160 */ f32   unk160;
    /* 0x164 */ f32   unk164;
    /* 0x168 */ f32   unk168;
    /* 0x16C */ f32   unk16C;
    /* 0x170 */ f32   unk170;
    /* 0x174 */ f32   unk174;
    /* 0x178 */ u8    unk178[4];
    /* 0x17C */ s32   unk17C;
    /* 0x180 */ u8    unk180[8];
    /* 0x188 */ f32   unk188[4];
    /* 0x198 */ f32   unk198;
    /* 0x19C */ f32   unk19C;
    /* 0x1A0 */ s32   unk1A0;
    /* 0x1A4 */ s32   unk1A4;
    /* 0x1A8 */ s32   unk1A8;
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ s32   unk1B0;
    /* 0x1B4 */ s32   unk1B4;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   unk1BC;
    /* 0x1C0 */ f32   unk1C0;
    /* 0x1C4 */ f32   unk1C4;
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;

/* One controller's state, 0x190 bytes: the stride is the ROM's own index
 * expansion, ((i * 3) << 3 + i) << 4. Four other files have a private view of
 * this record (src/code_80165340.c the fullest); the members named here agree
 * with theirs where they overlap, and each is at the width this object's
 * loads and stores have.
 * unk0E0 is an array: func_80133E60 forms &D_801FAA90[i].unk0E0 (0x801FAB70)
 * and adds j * 4 to it for j = 0..13, which also puts unk118 right behind it.
 * src/code_80165340.c names one word of it, at +0xE8. */
typedef struct Pad190 {
    /* 0x000 */ s16 stickX;
    /* 0x002 */ s16 stickY;
    /* 0x004 */ f32 unk004;
    /* 0x008 */ u8  pad008[0x12];
    /* 0x01A */ u8  unk01A;
    /* 0x01B */ u8  unk01B;
    /* 0x01C */ u8  unk01C;
    /* 0x01D */ u8  unk01D;
    /* 0x01E */ u8  pad01E[0x18];
    /* 0x036 */ u8  unk036;
    /* 0x037 */ u8  unk037;
    /* 0x038 */ u8  unk038;
    /* 0x039 */ u8  unk039;
    /* 0x03A */ u8  pad03A[0xA6];
    /* 0x0E0 */ s32 unk0E0[14];
    /* 0x118 */ s32 unk118;
    /* 0x11C */ u8  pad11C[0x74];
} Pad190; /* 0x190 */

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

/* libultra's controller status (src/libultra/io keeps its own copy in
 * controller.h, as src/code_8013FBC0.c does for OSContPad). This object shows
 * the 4-byte stride and the lbu at +3. */
typedef struct {
    /* 0x0 */ u16 type;
    /* 0x2 */ u8  status;
    /* 0x3 */ u8  errno;
} OSContStatus; /* 0x4 */

extern u8 D_801EC749;
extern f32 D_801EC788;
extern f32 D_801EEB84;
extern f32 D_801F1A94;
extern u8 D_801FA9F0[];
extern OSContStatus D_801FAA08[];
extern f32 D_801FAA1C;
extern u8 D_801FAA20[];
extern Pad190 D_801FAA90[];
extern u8 D_801FB264[];
extern u8 D_801FB268[];
extern Camera D_8028F9C8;
/* The word 4 bytes past the last member src/code_80162BE0.c's Camera names
 * (unk1CC at 0x8028FB94). No instruction this object has relates it to the
 * camera object, so it is declared on its own. */
extern s32 D_8028FB98;
extern Actor D_802902D8;

f32 sqrtf(f32);
void func_80132DFC(s16 arg0);
void osCreateMesgQueue(void *mq, void *msg, s32 count);
void osSetEventMesg(s32 e, void *mq, void *msg);
s32 osContInit(void *mq, u8 *bitpattern, OSContStatus *status);
void func_80167604(s32 a);


/* Controller start-up: the SI message queue and its event, osContInit, a
 * second queue (the one the EEPROM layer in src/code_80132940.c uses), then
 * the per-port state. Every port's fourteen counters at +0xE0 start at
 * 999999, and each port that is plugged in and answering is marked present.
 *
 * The ports are walked from 3 down to 0, so `ret` ends as the LOWEST port
 * present, or -1 for none. The test that follows is `if (ret)`, which is true
 * for -1 as well (lw 0x1C($fp) / beqz at 0x8013402C): D_801EC749 is set only
 * when port 0 has a controller, cleared otherwise, and the function returns 0
 * on every path.
 *
 * `unused` is the frame's: the locals the code touches end at 0x1F($fp) and
 * the frame is 0x30, eight bytes more than those four locals make. Nothing
 * reads or writes 0x20..0x27($fp), so the source declared one more local
 * behind `ret` and did not use it; its type is not recoverable (anything from
 * one to eight bytes gives the same frame). */
s32 func_80133E60(void) {
    s32 i;
    s32 j;
    u8 pattern;
    s32 ret = -1;
    s32 unused;

    osCreateMesgQueue(D_801FA9F0, D_801FB264, 1);
    osSetEventMesg(5, D_801FA9F0, (void *)1);
    osContInit(D_801FA9F0, &pattern, D_801FAA08);
    osCreateMesgQueue(D_801FB268, D_801FAA20, 8);
    osSetEventMesg(5, D_801FB268, NULL);
    func_80132DFC(10000);
    for (i = 3; i >= 0; i--) {
        for (j = 0; j < 14; j++) {
            D_801FAA90[i].unk0E0[j] = 999999;
        }
        if (((pattern >> i) & 1) && !(D_801FAA08[i].errno & 8)) {
            D_801FAA90[i].unk118 = 1;
            ret = i;
        }
    }
    if (ret) {
        D_801EC749 = 0;
        ret = 0;
    } else {
        D_801EC749 = 1;
    }
    return ret;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_8013407C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_80135568.s")

/* Leaves the first-person view: the player's mode goes back to 0 if it was 1,
 * the view flag D_801EC740 and the camera's unk1A4 are cleared, and the
 * scene's eye gets its ordinary radius back.
 * The two radius members are one chained assignment: 0x74 is stored first,
 * 0x70 second, from one load of the constant. */
void func_8013640C(void) {
    if (D_802902D8.unkD4->unk04 == 1) {
        func_80167604(0);
    }
    D_801EC740 = 0;
    D_8028FB98 = 0;
    D_8028F9C8.unk1A4 = 0;
    D_8028F8E0.unk84.y = D_8028F8E0.unk78[1];
    D_8028F8E0.unkD0->unk25 = 1;
    D_801F1A94 = 0.002f;
    D_8028F8E0.unkD8->unk070 = D_8028F8E0.unkD8->unk074 = 5.0f;
    D_801FAA1C = D_8028F8E0.unk78[1];
}

/* Enters the first-person view: the camera's look-at point is put in front of
 * the scene's eye, D_801EC788 away scaled by the zoom D_801EEB84 clamped to
 * [0.5, 1], along the eye's pitch and yaw.
 * The clamp is the MIN(MAX()) pair and everything in it is double: the ROM
 * converts D_801EC788 once into $f20, holds it there across the three tests
 * and multiplies in each arm (fold distributes the product over the
 * conditional and saves the shared operand; the arm for 1.0 folds to a plain
 * move, 0x801365AC). */
void func_801364D0(void) {
    Vec3f sp10;

    sp10.z = D_801EC788 * MIN(MAX(0.5, D_801EEB84), 1.0);
    sp10.x = sp10.y = 0.0f;
    func_8014915C(&sp10, &sp10, -D_8028F8E0.unk78[0], 0);
    func_801490AC(&sp10, &sp10, D_8028F8E0.unk78[1]);
    D_8028F9C8.unk004.unk34.x = D_8028F8E0.unk34.x + sp10.x;
    D_8028F9C8.unk004.unk34.y = D_8028F8E0.unk34.y + sp10.y;
    D_8028F9C8.unk004.unk34.z = D_8028F8E0.unk34.z + sp10.z;
    D_801EC740 = 1;
    D_8028F9C8.unk1A4 = 1;
    D_8028F8E0.unkD0->unk25 = 0;
    D_8028F8E0.unkD0->unk28 = 0.05f;
    D_8028F9C8.unk17C = 0;
    D_8028F9C8.unk174 = 1.0f;
    D_801F1A94 = 0.003f;
    D_8028F8E0.unkD8->unk070 = D_8028F8E0.unkD8->unk074 = 40.0f;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_801366E8.s")

/* Whether any of three of the port's buttons is down (func_801399EC: was
 * pressed this frame). The explicit `else` is the ROM's: the `return 1` is
 * followed by a second jump to the epilogue (0x801399C4), the one an if/else
 * emits to step over its else part.
 * The parameter is a u8: it is copied to a byte slot of the function's own,
 * 0x0($fp), and read back with lbu. */
s32 func_8013990C(u8 pad) {
    if (D_801FAA90[pad].unk01A || D_801FAA90[pad].unk01B || D_801FAA90[pad].unk01D) {
        return 1;
    } else {
        return 0;
    }
}

s32 func_801399EC(u8 pad) {
    if (D_801FAA90[pad].unk036 || D_801FAA90[pad].unk037 || D_801FAA90[pad].unk039) {
        return 1;
    } else {
        return 0;
    }
}

/* Caps an actor's horizontal speed: above arg1 the x and z velocity are
 * scaled back to arg1 if arg2 <= arg1, and eased by 0.9 a call otherwise.
 * The velocity is reached as (&a->unk58)->x: the ROM forms a + 0x58 in a
 * register and loads 0x0 / 0x8 off it, eight times over. `a->unk58.x` folds
 * to lwc1 0x58($v0) and is 78 instructions for the ROM's 90 (measured), so
 * the source took the vector's address -- through a macro or a cast, which
 * the ROM cannot tell apart. Each product is written out (`x = x * k`): the
 * address is formed once for the store and again for the load. */
void func_80139ACC(Actor *a, f32 arg1, f32 arg2) {
    f32 len;

    len = sqrtf((&a->unk58)->x * (&a->unk58)->x + (&a->unk58)->z * (&a->unk58)->z);
    if (len > arg1) {
        if (arg2 <= arg1) {
            (&a->unk58)->x = (&a->unk58)->x * (arg1 / len);
            (&a->unk58)->z = (&a->unk58)->z * (arg1 / len);
        } else {
            (&a->unk58)->x = (&a->unk58)->x * 0.9;
            (&a->unk58)->z = (&a->unk58)->z * 0.9;
        }
    }
}
