/* func_801648E0 -- src/code_80162BE0.c, 536/536 words, NEEDS A RULING.
 *
 * Byte-exact two ways: standalone (notes/code_8010E0D0/rcmp.py, relocations
 * resolved, pool compared with the ROM's 0x801076A8..0x801076FC) and LINKED:
 * with this body in src/code_80162BE0.c in place of the pragma, and
 * `D_801EEBC9 = 0x801EEBC9;` added to linker_scripts/hardcoded_syms.txt,
 * `make verify` printed "OK  build matches baserom byte-for-byte" (coverage
 * 34.16%).  It was then taken out again; the pragma is what is committed.
 *
 * WHY IT IS NOT LANDED.  Two constructs, both required by the ROM:
 *
 * 1. `sp50` is read on a path where nothing assigned it.
 *    The ROM: the only stores to 0x50/0x54/0x58($sp) are at 0x80164C10..18
 *    (the copy `sp50 = sp60`), inside the block guarded by `bnez $v0` on
 *    unk14C at 0x80164AF4, whose target 0x80164C1C is the instruction AFTER
 *    the copy.  The only reads are at 0x80164D68/74/80, guarded by
 *    unk1AC == 1 alone (0x80164D5C).  So unk1AC == 1 with unk14C != 0 at
 *    0x80164AF0 reads three stack words the function never wrote.
 *    It cannot happen at run time as far as the ROM shows: unk14C == 1
 *    returns at 0x80164964, and the five stores to 0x8028FB14 anywhere in
 *    .text (0x8012DA30, 0x8012F230, 0x801643D0, 0x8018F650, 0x8018F6A8) write
 *    0 or 1.  (Stores by absolute address only; one through a pointer would
 *    not show in that scan.)
 *    Every spelling that assigns sp50 on that path was built:
 *
 *      as below                                              536/536
 *      sp50 zeroed beside sp40 and sp60                      539 words built
 *      `else { sp50.x = sp50.y = sp50.z = 0.0f; }`           542 words built
 *      the copy moved behind the unk14C block                535/536: the
 *          branch at 0x80164AF4 then targets the copy (offset 0x43) and the
 *          ROM's skips it (0x49)
 *      the sum guarded by `unk1AC == 1 && unk14C == 0`       540 words built
 *      `if (unk14C != 1)` for `== 0`                         537 words built
 *      no sp50, the sum taken from sp60                      530 words built
 *
 *    flow does not delete a store to a frame aggregate, so an initialisation
 *    in the source is three instructions in the ROM; they are not there.
 *
 * 2. `Vec3f sp30` is declared and never used.
 *    The ROM's frame has six 16-byte aggregate slots at 0x10..0x60 and
 *    touches five; nothing reads or writes 0x30..0x3F($sp).  Without the
 *    declaration every slot above moves down (461/536).  A BLK local's size
 *    is recoverable only modulo 8 and its type not at all: Vec3f is the
 *    type of its five neighbours and nothing more.
 *
 * Neither is a lever in the sense of the contract's rule 2 (remove either
 * and the ROM's own instructions change, not just the score), but both are
 * on the list it forbids without the owner's eye on the code.
 *
 * Other things the ROM decided, for whoever lands it:
 *  - 0x801EEBC8 and 0x801EEBC9 are two u8 globals: each is read, decremented
 *    and written back by absolute address (0x801649A0/D4, 0x80164A00/18).  As
 *    `u8 D_801EEBC8[2]` the first becomes `la $a0` + two 0($a0) (520/536).
 *    Splat labels only the first, hence the hardcoded_syms line.
 *  - `d` (the turn left to make) and `h` (the height over the ground) are
 *    locals of their own, not the function's `a`: reusing `a` puts them in
 *    $f20, the ROM has $f4 and $f6 (520/536).
 *  - the four early returns are four `if`s; the two controller tests are
 *    separate, in the ROM's order (unk025, then unk024).
 *  - unk12C is tested twice (0x801648E4, 0x80164990).
 *
 * WHAT IT DOES.  Lets the player swing the scene's eye round the look-at
 * point with the two shoulder buttons (D_801FAA90[pad].unk024/unk025): a
 * sideways push of 16 units, plus, while unk1AC is set, a push that takes
 * the eye's bearing from the look-at point back to unk158.  The push is
 * turned along the walls the eye touches (the sum of its contact planes'
 * normals) or dropped if it runs straight into them, in which case the
 * button is held off for 20 calls (D_801EEBC8/9 count them down).
 *
 * Declarations it needs beyond those in src/code_80162BE0.c at 481a279
 * (Camera with unk14C as s32 and unk1C8 as s16, which is committed):
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* --- as in src/code_80162BE0.c --- */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ u8    pad0E8[0x18];
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ u8    pad104[0x28];
    /* 0x12C */ s32   unk12C;
    /* 0x130 */ s32   unk130;
    /* 0x134 */ u8    pad134[0x18];
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ u8    pad150[8];
    /* 0x158 */ f32   unk158;
    /* 0x15C */ u8    pad15C[0x50];
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ u8    pad1B0[0x18];
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;
typedef struct Plane {
    /* 0x00 */ Vec3f unk00;
} Plane;
typedef struct ActCol {
    /* 0x000 */ Plane *unk000[4];
} Col;
extern Actor  D_8028F8E0;
extern Camera D_8028F9C8;
extern Actor  D_802902D8;
f32 sqrtf(f32);
f32 func_80147460(f32 y, f32 x);

/* --- new for this function --- */
/* One controller's state, 0x190 bytes (src/code_80165340.c has more of it).
 * unk024/unk025 are the two buttons; unk06A/unk06B are set to hold them off. */
typedef struct Pad190 {
    /* 0x000 */ u8  pad000[0x24];
    /* 0x024 */ u8  unk024;
    /* 0x025 */ u8  unk025;
    /* 0x026 */ u8  pad026[0x44];
    /* 0x06A */ u8  unk06A;
    /* 0x06B */ u8  unk06B;
    /* 0x06C */ u8  pad06C[0x124];
} Pad190;
extern Pad190 D_801FAA90[];
extern u8     D_801EEBC8;
extern u8     D_801EEBC9;
extern Actor  D_8029F978;
f32  sinf(f32);
f32  cosf(f32);
void func_801492D4(Vec3f *v);
f32  func_8015B524(Vec3f *arg0, void **arg1, void **arg2, struct ActCol *arg3);

void func_801648E0(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    Vec3f sp40;
    Vec3f sp50;
    Vec3f sp60;
    void *sp70;
    void *sp74;
    s32 n;
    s32 i;
    f32 a;
    f32 d;
    f32 h;

    n = 0;
    if (D_8028F9C8.unk12C != 0 && (D_8028F9C8.unk1CC & 1)) {
        D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
        D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
    }
    if (D_8028F9C8.unk14C == 1) {
        return;
    }
    if (D_8028F9C8.unk130 == 1) {
        return;
    }
    if (D_801EC740 == 0) {
        return;
    }
    if (D_8028F9C8.unk12C != 0) {
        return;
    }
    sp40.x = sp40.y = sp40.z = 0.0f;
    sp60.x = sp60.y = sp60.z = 0.0f;
    if (D_801EEBC8 != 0) {
        D_801EEBC8--;
        D_801FAA90[D_80202218].unk06A = 1;
    }
    if (D_801EEBC9 != 0) {
        D_801EEBC9--;
        D_801FAA90[D_80202218].unk06B = 1;
    }
    if (D_8028F9C8.unk1AC == 1) {
        if (D_801FAA90[D_80202218].unk025 != 0 || D_801FAA90[D_80202218].unk024 != 0) {
            sp60.x = D_8028F9C8.unk100->x - D_8028F8E0.unk34.x;
            sp60.y = D_8028F9C8.unk100->y - D_8028F8E0.unk34.y;
            sp60.z = D_8028F9C8.unk100->z - D_8028F8E0.unk34.z;
            D_8028F9C8.unk158 = func_801496C8(func_80147460(sp60.x, sp60.z));
        }
        if (D_8028F9C8.unk14C == 0) {
            sp60.x = D_8028F9C8.unk100->x - D_8028F8E0.unk34.x;
            sp60.y = D_8028F9C8.unk100->y - D_8028F8E0.unk34.y;
            sp60.z = D_8028F9C8.unk100->z - D_8028F8E0.unk34.z;
            d = func_801494CC(func_801496C8(func_80147460(sp60.x, sp60.z)), D_8028F9C8.unk158);
            sp60.x = sp60.y = sp60.z = 0.0f;
            if (d > 0.0f) {
                sp60.z = d * 10.0f * 4.0f;
                func_801490AC(&sp60, &sp60, func_801496C8(D_8028F8E0.unk78[1] + 1.570796327));
            } else {
                sp60.z = -d * 10.0f * 4.0f;
                func_801490AC(&sp60, &sp60, func_801496C8(D_8028F8E0.unk78[1] - 1.570796327));
            }
            sp50 = sp60;
        }
    }
    if (D_8028F9C8.unk1C8 == 0) {
        if (D_801FAA90[D_80202218].unk025 != 0) {
            sp10.x = sinf(D_8028F8E0.unk78[1] - 1.570796327) * 4.0 * 4.0;
            sp10.y = 0.0f;
            sp10.z = cosf(D_8028F8E0.unk78[1] - 1.570796327) * 4.0 * 4.0;
            sp40 = sp10;
        } else if (D_801FAA90[D_80202218].unk024 != 0) {
            sp10.x = sinf(D_8028F8E0.unk78[1] + 1.570796327) * 4.0 * 4.0;
            sp10.y = 0.0f;
            sp10.z = cosf(D_8028F8E0.unk78[1] + 1.570796327) * 4.0 * 4.0;
            sp40 = sp10;
        }
    }
    if (D_8028F9C8.unk1AC == 1) {
        sp40.x += sp50.x;
        sp40.y += sp50.y;
        sp40.z += sp50.z;
    }
    sp20.x = sp20.y = sp20.z = 0.0f;
    for (i = 0; i < 4; i++) {
        if (D_8028F8E0.unkD8->unk000[i] == NULL) {
            break;
        }
        sp20.x += D_8028F8E0.unkD8->unk000[i]->unk00.x;
        sp20.y += D_8028F8E0.unkD8->unk000[i]->unk00.y;
        sp20.z += D_8028F8E0.unkD8->unk000[i]->unk00.z;
        n++;
    }
    if (n != 0) {
        func_80149568(&sp20);
        func_801492D4(&sp20);
        sp10 = sp40;
        func_80149568(&sp10);
        a = func_801496C8(func_80147114(sp10.x * sp20.x + sp10.y * sp20.y + sp10.z * sp20.z));
        if (a > 1.0f) {
            a = sqrtf(sp40.x * sp40.x + sp40.y * sp40.y + sp40.z * sp40.z);
            sp20.x *= a * 1.3;
            sp20.y *= a * 1.3;
            sp20.z *= a * 1.3;
            sp40.x -= sp20.x;
            sp40.y -= sp20.y;
            sp40.z -= sp20.z;
            func_80149568(&sp40);
            sp40.x *= a;
            sp40.y *= a;
            sp40.z *= a;
        } else {
            D_8028F8E0.unk58.x = D_8028F8E0.unk58.y = D_8028F8E0.unk58.z = 0.0f;
            if (a > 0.0f) {
                if (D_801FAA90[D_80202218].unk024 != 0) {
                    D_801EEBC8 = 20;
                    D_801FAA90[D_80202218].unk06A = 1;
                }
                if (D_801FAA90[D_80202218].unk025 != 0) {
                    D_801EEBC9 = 20;
                    D_801FAA90[D_80202218].unk06B = 1;
                }
                return;
            }
        }
    }
    D_8028F8E0.unk58.x += sp40.x;
    D_8028F8E0.unk58.y += sp40.y;
    D_8028F8E0.unk58.z += sp40.z;
    if (n != 0) {
        h = func_8015B524(&D_8028F8E0.unk34, &sp70, &sp74, D_8028F8E0.unkD8);
        if (h < 30.0f && h >= 0.0f) {
            D_8028F8E0.unk34.y += 30.0f - h;
            D_8028F8E0.unk58.y /= 2.0f;
        }
    }
}
