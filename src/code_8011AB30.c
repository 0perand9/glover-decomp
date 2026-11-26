/*
 * vram 0x8011AB30-0x8011C720 (0x1BF0 bytes, 7 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 8: 0x80100C30-0x80100DC0. First literal 0x80100C54 (= pair +
 * 0x24), last one referenced from this text range 0x80100DBC. Nothing
 * outside 0x8011AB30-0x8011C720 references into the run, and no function in
 * this object references outside it. CLAIMED in glover.yaml as a `.rodata`
 * subsegment at ROM 0x1C30..0x1DC0, which is what unblocked the five
 * functions below: every one of them pools a literal, and a literal has
 * nowhere to live while the run sits in main_rdata.
 *
 * LOWER boundary 0x8011AB30 -- FILL, the ".idata$5" tail described as code_80118B70.c's upper seam.
 *
 * UPPER boundary 0x8011C720 -- LANGUAGE, corroborated by FLUSH. 0x8011C720 is the start of the RSP boot
 * microcode, carved in glover.yaml as main_asmblob_8011C720: it programs
 * the RSP's coprocessor-0 registers (DMA_CACHE, DMA_DRAM,
 * DMA_READ_LENGTH, DMA_BUSY, SP_RESERVED), ends in `break 0`, and jumps to
 * IMEM addresses. cc1 cannot emit mtc0 or break, so that blob cannot be
 * part of this or any C object. Independently, func_8013A018 in the
 * already-matching code_80139D70.c stores &D_8011C720 into an OSTask with
 * &D_8011C7F0 - &D_8011C720 as its length, so both of the blob's ends are
 * named by matching C.
 * The last function of THIS object ends flush: jr $ra at 0x8011C718, delay
 * slot 0x8011C71C, no fill. Taken alone that would be a ~78%% bet; the
 * language argument is what makes it a proof.
 * NOTE: find_boundaries.py reports 0x8011C780 here instead, which is
 * INSIDE the microcode blob. It is a false positive -- see
 * notes/MAIN_CARVE.md.
 *
 * THE ASSEMBLER MUST STAY AT -O1, and that is measured here rather than
 * inherited from a neighbour: all seven functions end with an unfilled
 * `jr $ra` delay slot, which gas -O2 fills with the stack adjustment.
 * func_8011BCB8 reads 39/42 at gas -O2 and is byte-exact at -O1. The
 * Makefile pins it.
 *
 * WHAT THE OBJECT IS. Three of its functions are per-scene tick handlers
 * dispatched from func_8012C5E0's `switch (D_801E7531 - 0xD)`:
 * func_8011BDE0 is case 1 (scene 0xE), func_8011AB30 case 6 (scene 0x13),
 * func_8011BB3C case 0x15 (scene 0x22). func_8011BBD0 and func_8011BCB8 are
 * the shared enter/leave pair those handlers call.
 *
 * TWO AGGREGATES ARE RECOVERED HERE, and both are codegen results rather
 * than inferences from adjacency:
 *
 *   - `Aud` at 0x8028FA00. func_8011BB3C forms &D_8028FA00 as
 *     "addiu $a3,$s0,-0x17C" off a register holding &D_8028FB7C, and
 *     func_8011BBD0 forms the same address as "addiu $a3,$a3,-0xF8" off a
 *     register holding &D_8028FAF8. cse's use_related_value can only relate
 *     two values that share a symbol base -- it has no way to subtract one
 *     global's address from another's -- so 0x8028FA00, 0x8028FAF4,
 *     0x8028FAF8 and 0x8028FB7C are one object. CONSEQUENCE, and it is a
 *     divergence worth flagging: 0x8028FAC8 and 0x8028FAD0 fall INSIDE that
 *     span, so the `Hud` that src/code_801AE510.c declares as its own object
 *     at 0x8028FAC8 has to be this object's members at +0xC8 and +0xD0.
 *     They are named unk0C8/unk0D0 below. The two spellings assemble
 *     identically wherever a member is referenced once per block, which is
 *     why code_801AE510.c still matches -- but they cannot both be what the
 *     original source said, and the next function to reach 0x8028FAC8 twice
 *     in one block will decide it. func_8011C36C forces the same merge from
 *     the other side: with the pair declared separately, sched1 pulls both
 *     Hud stores past the 12-byte copy into D_8028FA00.unk0FC, and the
 *     0x46 block comes out in the wrong order (206/237). As members of one
 *     object they stay put and it is 237/237.
 *
 *   - `Scene` at 0x802902D8. func_8011C36C forms 0x8029030C as
 *     "addiu $a0,$a2,-0x54" off &D_80290360 and 0x802902D8 as
 *     "addiu $a0,$s0,-0x34" off &D_8029030C; func_8011BD60 forms 0x8029030C
 *     and 0x80290330 as -0x88 and -0x64 off &D_80290394. Same argument: one
 *     object, and it starts at or below 0x802902D8. This EXTENDS the
 *     0x80290300..0x802903B3 object src/code_801AE510.c calls `Blk` down by
 *     0x28 bytes; that file's own derivation (+0xC/+0x30 off 0x80290300 in
 *     func_801AAC30, -0xA4/-0x80 off 0x802903B0 in func_801B13CC) is
 *     consistent with the larger extent, it just never saw a reference
 *     below 0x80290300.
 *
 * A FLOAT CONSTANT PASSED IN A GPR IS NOT POOLED. func_8011C36C's
 * "lui $a2,0x3F33 / ori $a2,0x3333" is the f32 0.7f reaching func_80149398's
 * third parameter: plain o32 puts only the first two FP arguments in
 * $f12/$f14, and the first two here are pointers, so every later f32 travels
 * in a GPR and cc1 materialises it with lui/ori instead of allocating a pool
 * entry. That is why the ROM's run has no 0x3F333333 in it.
 *
 * DUPLICATED CONSTANTS INSIDE THE RUN ARE EXPECTED. 15.0f appears at both
 * 0x80100DA0 and 0x80100DA4 and 4.0f at both 0x80100D9C and 0x80100DB8, all
 * four inside func_8011C36C's own pool. That is the period assembler pooling
 * one entry per `li.s` macro in first-use order, which fixup_asm reproduces,
 * so the C writes plain literals and does not try to share them.
 *
 * func_8017DBA0's parameter is s32, and that is read off this object rather
 * than assumed: func_8011AB30 passes a loop counter to it and the ROM has a
 * bare "addu $a0,$s0,$zero" with no sll/sra pair, which an s16 parameter
 * would cost. func_8011C36C only ever passes constants, so it cannot see the
 * difference and does not constrain it.
 *
 * func_8011AB30 IS THE SCENE-0x13 TICK, 1027 words, and the last thing it
 * needed was a variable it does NOT declare. The particle base angle
 * `(f64)(f32)(rand() / 10)` lives in $f20 across the first particle loop, and
 * the ROM does the int->f32 step in $f20 as well. Written with its own local
 * that is impossible: the f32 is block-local, local-alloc runs before
 * global-alloc and hands it $f0 (`.lreg`: ";; Register 82 in 32."), while the
 * double is a global allocno global-alloc later puts in $f20. Reusing `speed`
 * -- dead since the sound block, and already a global allocno holding $f20 --
 * makes the whole chain one quantity and the function byte-exact. Three
 * separate spellings of a dedicated local were measured and none of them can
 * reach it; this is the same "reuse the existing variable" allocation the
 * guide records for func_8012A850's loop counter.
 *
 * All seven functions in this translation unit are C.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Quat { f32 unk00; f32 unk04; f32 unk08; f32 unk0C; } Quat;

typedef struct Mode { u8 unk00[4]; s16 unk04; u8 unk06[3]; u8 unk09; } Mode;

typedef struct View {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8  pad04[0x34];
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8  pad40[4];
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48;
} View;

typedef struct Node {
    /* 0x00 */ u8  unk00[4];
    /* 0x04 */ f32 unk04;
} Node;

typedef struct Anim {
    /* 0x00 */ Node *unk00;
    /* 0x04 */ Node *unk04;
    /* 0x08 */ u8    unk08[0x48];
    /* 0x50 */ s16   unk50;
    /* 0x52 */ u8    unk52[4];
    /* 0x56 */ u8    unk56;
    /* 0x57 */ u8    unk57;
    /* 0x58 */ f32   unk58;
} Anim;

typedef struct Obj {
    /* 0x000 */ struct Obj *next;
    /* 0x004 */ u8    unk004[0x10];
    /* 0x014 */ u32   unk014;
    /* 0x018 */ u8    unk018[4];
    /* 0x01C */ f32   unk01C;
    /* 0x020 */ struct Obj *unk020;
    /* 0x024 */ u8    unk024[8];
    /* 0x02C */ View *unk02C;
    /* 0x030 */ u8    unk030[8];
    /* 0x038 */ Anim *unk038;
    /* 0x03C */ u8    unk03C[4];
    /* 0x040 */ Node *unk040;
    /* 0x044 */ u8    unk044[0x28];
    /* 0x06C */ s16   unk06C;
    /* 0x06E */ u8    unk06E[2];
    /* 0x070 */ u8    unk070[0x10];
    /* 0x080 */ u8    unk080[0x20];
    /* 0x0A0 */ s16   unk0A0;
    /* 0x0A2 */ u8    unk0A2[6];
    /* 0x0A8 */ u32   unk0A8;
    /* 0x0AC */ u8    unk0AC[8];
    /* 0x0B4 */ Vec3  unk0B4;
    /* 0x0C0 */ u8    unk0C0[0x20];
    /* 0x0E0 */ f32   unk0E0;
    /* 0x0E4 */ u8    unk0E4[0xC];
    /* 0x0F0 */ f32   unk0F0;
    /* 0x0F4 */ f32   unk0F4;
    /* 0x0F8 */ u8    unk0F8[0x24];
    /* 0x11C */ Quat  unk11C;
} Obj;

typedef struct Ctl {
    /* 0x000 */ s32  unk000;
    /* 0x004 */ u8   unk004[0x174];
    /* 0x178 */ Obj *unk178;
} Ctl;

typedef struct Mat {
    /* 0x00 */ u8  unk00[0x18];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  unk1C[0x54];
    /* 0x70 */ f32 unk70;
} Mat;

typedef struct Skel { u8 unk00[4]; } Skel;

typedef struct Part {
    /* 0x000 */ u8    unk000[0x38];
    /* 0x038 */ f32   unk038;
    /* 0x03C */ Vec3  unk03C;
    /* 0x048 */ u8    unk048[0x18];
    /* 0x060 */ Vec3  unk060;
    /* 0x06C */ u8    unk06C[0x54];
    /* 0x0C0 */ f32   unk0C0;
    /* 0x0C4 */ u8    unk0C4[0xC];
    /* 0x0D0 */ Skel *unk0D0;
    /* 0x0D4 */ u8    unk0D4[0xC];
    /* 0x0E0 */ Mat  *unk0E0;
} Part;

typedef struct Pcl {
    /* 0x000 */ u8   unk000[0x24];
    /* 0x024 */ s16  unk024;
    /* 0x026 */ u8   unk026[2];
    /* 0x028 */ u32  unk028;
    /* 0x02C */ u8   unk02C[0x44];
    /* 0x070 */ f32  unk070;
    /* 0x074 */ u8   unk074[0x5C];
    /* 0x0D0 */ Mat *unk0D0;
} Pcl;

/* The mixer's handle/volume record, 0x1C bytes, already recovered in
 * src/code_8011C7F0.c: handle at +0x00, vol at +0x08, embedded at seven
 * offsets in five owners. This function names two more of its fields --
 * unk04 and unk10 -- which that file carries as pad04/pad0C. */
typedef struct SfxSlot {
    /* 0x00 */ s32 handle;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 vol;
    /* 0x0C */ u8  pad0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8  pad12[0xA];
} SfxSlot; /* 0x1C */

typedef struct Cut {
    /* 0x00 */ u8  unk00[8];
    /* 0x08 */ s32 unk08;
} Cut;

typedef struct World {
    /* 0x000 */ u8   unk000[0x34];
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8   unk040[0x18];
    /* 0x058 */ Vec3 unk058;
} World;

typedef struct Scene {
    /* 0x000 */ u8     unk000[0x26];
    /* 0x026 */ s16    unk026;
    /* 0x028 */ u32    flags;
    /* 0x02C */ World *unk02C;
    /* 0x030 */ u8     unk030[4];
    /* 0x034 */ Vec3   unk034;
    /* 0x040 */ u8     unk040[0x18];
    /* 0x058 */ Vec3   unk058;
    /* 0x064 */ u8     unk064[0x24];
    /* 0x088 */ f32    unk088;
    /* 0x08C */ u8     unk08C[0x10];
    /* 0x09C */ Quat   unk09C;
    /* 0x0AC */ u8     unk0AC[0x10];
    /* 0x0BC */ Vec3   unk0BC;
    /* 0x0C8 */ u8     unk0C8[0xC];
    /* 0x0D4 */ Mode  *unk0D4;
    /* 0x0D8 */ Ctl   *unk0D8;
} Scene;

typedef struct Aud {
    /* 0x000 */ Vec3  pos;
    /* 0x00C */ u8    pad00C[0xBC];
    /* 0x0C8 */ u8   *unk0C8;
    /* 0x0CC */ u8    pad0CC[4];
    /* 0x0D0 */ u8   *unk0D0;
    /* 0x0D4 */ u8    pad0D4[0x20];
    /* 0x0F4 */ s32   unk0F4;
    /* 0x0F8 */ s32   unk0F8;
    /* 0x0FC */ Vec3  unk0FC;
    /* 0x108 */ u8    pad108[0x34];
    /* 0x13C */ f32   unk13C;       /* f32: func_8016A058 stores it with swc1 at 0x8016DC70 */
    /* 0x140 */ s16   unk140;
    /* 0x142 */ u8    pad142[0x3A];
    /* 0x17C */ s32   unk17C;
} Aud;

typedef struct Pad190 {
    /* 0x000 */ s16 stickX;
    /* 0x002 */ s16 stickY;
    /* 0x004 */ u8  pad004[0x32];
    /* 0x036 */ u8  unk036;
    /* 0x037 */ u8  pad037[0x159];
} Pad190; /* 0x190 */

extern Scene  D_802902D8;
extern Aud    D_8028FA00;
extern World  D_8029F978;
extern SfxSlot D_8029014C[2];
extern Vec3   D_8028F914;
extern Vec3   D_801ED3C4;
extern Vec3   D_801F7D40;
extern Vec3   D_801F7D4C;
extern Vec3   D_801F7D58;
extern Vec3   D_801F7D64;
extern Pad190 D_801FAA90[];
extern Cut   *D_801F9628;
extern u8    *D_801F0118[];
extern u32    D_8028F908[];
extern s32    D_802004E0;
extern s32    D_801F7D70;
extern s32    D_801F7D74;
extern s32    D_801F7D84;
extern s32    D_801F7D88;
extern f32    D_801F7D78;
/* 0x8029F394 is ListM.count, not a free-standing scalar: src/code_801A8E30.c
 * settled that by codegen (41/41 as a member, 33/41 as a bare extern). It
 * matters here too -- as a non-struct scalar the load floats above the three
 * varying struct stores into cam->unk0B4 and reorg then steals the third one
 * into the `beqz` delay slot, where the ROM has a nop. MEM_IN_STRUCT_P. */
typedef struct ListM {
    /* 0x000 */ u8  sentinel[0x184];
    /* 0x184 */ s32 count;
} ListM;
extern ListM  D_8029F210;
extern s32    D_801E6744;
extern s32    D_801E6748;
extern s16    D_801E6752;
extern s16    D_801E7542;
extern u8     D_801EC7D2;
extern u8     D_80202218;
extern f32    D_801E6730;
extern f32    D_801E6734;
extern f32    D_801E6738;
extern f32    D_801E673C;
extern f32    D_801E6740;
extern f32    D_801E674C;
extern f32    D_801EE1F8;
extern f32    D_801EE248;
extern f32    D_801EE298;
extern s32    D_8029F468;
extern s32    D_801EC740;
extern s16    D_8028FBF4;
extern u8    *D_8029F9A4;
extern u8     D_802999E8[];
extern f32    D_80299A40[];
extern s32    D_801F7D80;
extern f32    D_801E677C;
extern f32    D_801E6780;
extern Obj    D_802904D4;
extern s32    D_801F7D7C;
extern u8     D_801E7584;
extern s32    D_801E6764;
extern s32    D_801E6768;
extern s32    D_801E676C;
extern s32    D_801E6770;
extern s32    D_801E6774;
extern s32    D_801E6778;
extern f32    D_801E6754;
extern f32    D_801E6758;
extern f32    D_801E675C;
extern s16    D_8029011C;
extern s16    D_8029011E;

void  func_80128DF8(s32 arg0, s32 arg1, s32 arg2);
void  func_80133998(void *arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
s32   func_80139CA0(u8 *arg0);
f32   func_8014944C(f32 arg0, f32 arg1);
void  func_801490AC(Vec3 *dst, Vec3 *src, f32 angle);
void  func_8014915C(Vec3 *dst, Vec3 *src, f32 arg2, s32 arg3);
void  func_80149398(Vec3 *arg0, Vec3 *arg1, f32 arg2, Vec3 *arg3, f32 arg4);
f32   func_801496C8(f32 arg0);
void  func_801499A0(Vec3 *dst, Vec3 *src, Quat *q);
s32   func_80147000(s32 arg0);
void  func_80151FD0(Skel **dst, s32 handle, u8 *name, s32 arg3);
void  func_8015C350(Quat *arg0, f32 *arg1);
void  func_80162EAC(f32 arg0, f32 arg1, f32 arg2, Vec3 *arg3, Vec3 *arg4,
                    s32 arg5, s32 arg6);
void  func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
void  func_801785E0(void *arg0, s32 arg1, s32 arg2, Vec3 *arg3, s32 arg4);
void  func_80178704(SfxSlot *arg0);
Obj  *func_8017DBA0(s32 arg0);
Part *func_801A9054(void *arg0, s32 arg1, s32 arg2);
Pcl  *func_801B66D4(s32 arg0, Vec3 *arg1, Vec3 *arg2, s32 arg3, s32 arg4);
void  func_80167604(s32 arg0);
void  func_80197794(u8 *arg0, s32 arg1, s32 arg2);
f32   func_80148EBC(Vec3 *arg0, Vec3 *arg1);
void  func_801364D0(void);
void  func_8011BCB8(void);
void  func_80155A44(char *arg0);
void  func_80155AE4(char *arg0);
void *func_8013FCDC(s32 arg0, s32 arg1, char *arg2);
void  func_8018315C(Obj *arg0, Vec3 *arg1, f32 arg2);
void  func_80142700(u8 *arg0, s32 arg1);
void  func_80179ECC(Obj *arg0);
void  func_80182F64(Obj *arg0, f32 arg1, f32 arg2, f32 arg3, s32 arg4);

void func_8011AB30(void) {
    Obj *cam;
    Obj *o;
    Part *p;
    Pcl *q;
    Mat *m;
    View *v;
    s32 i;
    s32 n;
    f32 t;
    f32 speed;
    s32 vol;

    cam = func_8017DBA0(1);
    n = 0;
    if (D_802004E0 == 0) {
        D_8028F908[0] = D_8028F908[0] & ~0x10;
        D_801F7D88 = 0;
        D_801F7D74 = 0;
        D_801F7D84 = 0;
        D_801F7D70 = 0;
        cam->unk02C->unk38 = 5.9f;
        D_802902D8.unk02C = &D_8029F978;
        func_80133998(&D_802902D8, 0xF, 0, 0, 0.0f);
        D_801F7D4C.x = 0.0f;
        D_801F7D78 = 0.0f;
        D_801F7D4C.y = 40.0f;
        D_801F7D4C.z = -60.0f;
    }
    D_802902D8.unk058.x = D_802902D8.unk058.y = D_802902D8.unk058.z = 0.0f;
    for (i = 0x46; i < 0x50; i++) {
        o = func_8017DBA0(i);
        if (o->unk038->unk56 == 1 ||
            (o->unk038->unk57 == 1 && o->unk0F4 == 0.0f)) {
            n = n + 1;
        }
    }
    for (i = 0x5A; i < 0x64; i++) {
        o = func_8017DBA0(i);
        if (o->unk038->unk56 == 1 ||
            (o->unk038->unk57 == 1 && o->unk0F4 == 0.0f)) {
            n = n + 1;
        }
    }
    for (i = 0x6E; i < 0x78; i++) {
        o = func_8017DBA0(i);
        if (o->unk038->unk56 == 1 ||
            (o->unk038->unk57 == 1 && o->unk0F4 == 0.0f)) {
            n = n + 1;
        }
    }
    if (D_801F7D88 != n) {
        D_801F7D88 = (n < D_801F7D88) ? D_801F7D88 - 1 : D_801F7D88 + 1;
    }
    if (D_801F7D88 == 0x1E) {
        if (D_801F7D74 == 0) {
            D_801F7D74 = 0x3C;
        } else {
            D_801F7D74 = D_801F7D74 - 1;
            if (D_801F7D74 == 0) {
                func_80128DF8(5, 1, 1);
            }
        }
    } else {
        D_801F7D74 = 0;
    }
    if (D_801E7542 != 0) {
        D_8028FA00.unk13C = 0.0f;
        D_8028FA00.unk140 = 5;
    }
    D_802902D8.flags = 0;
    D_802902D8.unk0D4->unk04 = 0x29;
    cam->unk0A8 = cam->unk0A8 | 0x4000;
    cam->unk02C->unk48 = cam->unk02C->unk3C;
    cam->unk02C->unk44 = cam->unk02C->unk38;
    if (D_801EC7D2 == 0) {
        if (D_801F9628 == NULL || D_801F9628->unk08 == 0) {
            cam->unk02C->unk3C = func_801496C8(
                cam->unk02C->unk3C -
                (f32)D_801FAA90[D_80202218].stickX / D_801E6730);
            t = cam->unk02C->unk38 +
                (f32)D_801FAA90[D_80202218].stickY / D_801E6734;
            if (t < 5.4977871445 || t < 6.282185308) {
                if (t < 5.4977871445) {
                    t = 5.4977871445;
                }
                cam->unk02C->unk38 = t;
            } else {
                t = 6.282185308;
                cam->unk02C->unk38 = t;
            }
        }
    }
    speed = func_8014944C(cam->unk02C->unk48, cam->unk02C->unk3C);
    speed = (speed > func_8014944C(cam->unk02C->unk44, cam->unk02C->unk38))
                ? speed
                : func_8014944C(cam->unk02C->unk44, cam->unk02C->unk38);
    if (speed != 0.0f) {
        if (D_8029014C[0].handle == 0) {
            func_801785E0(D_8029014C, D_801E6752, 0, &D_802902D8.unk034, 0x80);
        }
        D_8029014C[0].unk04 = (speed * D_801E674C < 100.0f)
                                  ? (s32)(speed * D_801E674C)
                                  : 100;
        D_8029014C[0].unk10 = (s32)(speed * 1000.0f + 128.0f);
    } else if (D_8029014C[0].handle != 0) {
        D_8029014C[0].unk04 = D_8029014C[0].unk04 - 5;
        if (D_8029014C[0].unk04 <= 0) {
            func_80178704(D_8029014C);
        }
    }
    if (cam->unk02C->unk38 != cam->unk02C->unk44 ||
        cam->unk02C->unk3C != cam->unk02C->unk48) {
        D_801F7D78 = ((f32)func_80147000((D_801E6748 << 1) | 1) -
                      (f32)D_801E6748) / 10.0;
    } else {
        D_801F7D78 = D_801F7D78 / 2.0f;
    }
    o = func_8017DBA0(2);
    o->unk02C->unk3C = cam->unk02C->unk3C;
    D_801F7D64.x = -12.0f;
    D_801F7D64.y = -5.0f;
    D_801F7D64.z = -2.0f;
    func_801490AC(&o->unk0B4, &D_801F7D64, o->unk02C->unk3C);
    o = func_8017DBA0(3);
    o->unk02C->unk3C = cam->unk02C->unk3C;
    D_801F7D64.x = 12.0f;
    D_801F7D64.y = -5.0f;
    D_801F7D64.z = -2.0f;
    func_801490AC(&o->unk0B4, &D_801F7D64, o->unk02C->unk3C);
    func_8015C350(&cam->unk11C, &cam->unk02C->unk38);
    D_802902D8.unk09C = cam->unk11C;
    D_801F7D64.x = 0.0f;
    D_801F7D64.z = 0.0f;
    D_801F7D64.y = 13.0f;
    func_801499A0(&D_801F7D64, &D_801F7D64, &D_802902D8.unk09C);
    D_802902D8.unk034.x = D_801F7D64.x + cam->unk0B4.x;
    D_802902D8.unk034.y = D_801F7D64.y + cam->unk0B4.y;
    D_802902D8.unk034.z = D_801F7D64.z + cam->unk0B4.z;
    if (D_801F9628->unk08 != 0) {
        return;
    }
    D_801F7D40.x = D_801F7D40.y = 0.0f;
    D_801F7D40.z = 40.0f;
    func_801499A0(&D_801F7D40, &D_801F7D40, &D_802902D8.unk09C);
    func_801499A0(&D_801F7D58, &D_801F7D4C, &D_802902D8.unk09C);
    D_801F7D40.x = D_801F7D40.x + D_802902D8.unk034.x;
    D_801F7D40.y = D_801F7D40.y + D_802902D8.unk034.y;
    D_801F7D40.z = D_801F7D40.z + D_802902D8.unk034.z;
    D_801F7D58.x = D_801F7D58.x + D_802902D8.unk034.x;
    D_801F7D58.y = D_801F7D58.y + D_802902D8.unk034.y;
    D_801F7D58.z = D_801F7D58.z + D_802902D8.unk034.z;
    func_80149398(&D_8028F914, &D_8028F914, D_801E6740, &D_801F7D58,
                  1.0f - D_801E6740);
    func_80162EAC(D_8028F914.x, D_8028F914.y, D_8028F914.z, &D_801F7D40,
                  &D_801ED3C4, 0xA, 0);
    if (D_801EC7D2 != 0) {
        return;
    }
    if (D_801F9628 != NULL && D_801F9628->unk08 != 0) {
        return;
    }
    if (D_801F7D70 != 0) {
        D_801F7D70 = D_801F7D70 - 1;
    }
    cam->unk0B4.x = cam->unk0B4.x * D_801E673C;
    cam->unk0B4.y = cam->unk0B4.y * D_801E673C;
    cam->unk0B4.z = cam->unk0B4.z * D_801E673C;
    if (D_8029F210.count < 8 && D_801F7D70 == 0 &&
        D_801FAA90[D_80202218].unk036 != 0) {
        D_801F7D64.x = D_801F7D64.y = 0.0f;
        D_801F7D64.z = D_801E6738;
        func_801499A0(&D_801F7D64, &D_801F7D64, &D_802902D8.unk09C);
        cam->unk0B4.x = cam->unk0B4.x + D_801F7D64.x;
        cam->unk0B4.y = cam->unk0B4.y + D_801F7D64.y;
        D_801F7D84 = D_801F7D84 + 1;
        D_801F7D70 = D_801E6744;
        cam->unk0B4.z = cam->unk0B4.z + D_801F7D64.z;
        p = func_801A9054(&D_802902D8, 0x16, 0);
        if (p != NULL) {
            switch (func_80147000(0xF)) {
            case 0:
                func_80151FD0(&p->unk0D0, func_80139CA0(D_801F0118[0]),
                              D_801F0118[0], 1);
                m = p->unk0E0;
                p->unk038 = D_801EE1F8;
                m->unk70 = D_801EE1F8;
                p->unk0C0 = 0.6f;
                func_80178134(0x19, &p->unk03C, 0x50,
                              (s16)(func_80147000(0x18) + 0x74));
                break;
            case 1:
                func_80151FD0(&p->unk0D0, func_80139CA0(D_801F0118[1]),
                              D_801F0118[1], 1);
                m = p->unk0E0;
                p->unk038 = D_801EE248;
                m->unk70 = D_801EE248;
                func_80178134(0x13, &p->unk03C, 0x50,
                              (s16)(func_80147000(0x18) + 0x74));
                break;
            case 2:
                func_80151FD0(&p->unk0D0, func_80139CA0(D_801F0118[2]),
                              D_801F0118[2], 1);
                m = p->unk0E0;
                p->unk038 = D_801EE298;
                m->unk70 = D_801EE298;
                func_80178134(0x15, &p->unk03C, 0x50,
                              (s16)(func_80147000(0x18) + 0x74));
                break;
            }
            func_80178134(0x1B, &p->unk03C, 0x50,
                          (s16)(func_80147000(0x18) + 0x74));
            func_801B66D4(0xF, &p->unk03C, &D_801ED3C4, 0, 0);
            speed = func_80147000(0x3E) / 10;
            for (i = 0; i < 5; i++) {
                D_801F7D64.x = D_801F7D64.z = 0.0f;
                D_801F7D64.y = 8.0f;
                func_8014915C(&D_801F7D64, &D_801F7D64,
                              speed + (f64)(i * 2) * 3.141592654 / 5.0, 2);
                func_801499A0(&D_801F7D64, &D_801F7D64, &D_802902D8.unk09C);
                D_801F7D58.x = D_801F7D64.x + p->unk03C.x;
                D_801F7D58.y = D_801F7D64.y + p->unk03C.y;
                D_801F7D58.z = D_801F7D64.z + p->unk03C.z;
                q = func_801B66D4(0x10, &D_801F7D58, &D_801F7D64, 0, 0);
                if (q != NULL) {
                    q->unk024 = 5;
                    q->unk0D0->unk18 = 0.6f;
                    q->unk070 = 0.6f;
                }
            }
            for (i = 0; i < 0xA; i++) {
                D_801F7D64 = p->unk060;
                D_801F7D64.x = D_801F7D64.x + (f32)(func_80147000(0xF) - 7);
                D_801F7D64.y = D_801F7D64.y + (f32)(func_80147000(0xF) - 7);
                D_801F7D64.z = D_801F7D64.z + (f32)(func_80147000(0xF) - 7);
                if (i < 5) {
                    q = func_801B66D4(0x10, &p->unk03C, &D_801F7D64, 0, 0);
                    if (q != NULL) {
                        q->unk024 = 8;
                        q->unk0D0->unk18 = 0.6f;
                        q->unk070 = 0.6f;
                    }
                } else {
                    q = func_801B66D4(0x13, &p->unk03C, &D_801F7D64, 0, 0);
                    if (q != NULL) {
                        q->unk028 = q->unk028 & ~0x800000;
                        q->unk0D0->unk18 = 0.6f;
                        q->unk070 = 0.6f;
                    }
                }
            }
        }
    }
    v = func_8017DBA0(0x3C)->unk02C;
    t = (f32)D_802004E0 / 30000.0f;
    t = (t < 0.025) ? t * 0.55 + 0.015 : 0.02875;
    v->unk00 = t;
    v = func_8017DBA0(0x9D)->unk02C;
    t = (f32)D_802004E0 / 30000.0f;
    t = (t < 0.025) ? -(t + 0.015) * 0.66 : -0.0264;
    v->unk00 = t;
    v = func_8017DBA0(0x81)->unk02C;
    t = (f32)D_802004E0 / 30000.0f;
    t = (t < 0.025) ? (t + 0.015) * 0.7 : 0.028;
    v->unk00 = t;
    cam->unk0B4.y = cam->unk0B4.y + D_801F7D78;
    D_801F7D64.x = 0.0f;
    D_801F7D64.y = 13.0f;
    D_801F7D64.z = 0.0f;
    func_801499A0(&D_801F7D64, &D_801F7D64, &D_802902D8.unk09C);
    D_802902D8.unk034.x = D_801F7D64.x + cam->unk0B4.x;
    D_802902D8.unk034.y = D_801F7D64.y + cam->unk0B4.y;
    D_802902D8.unk034.z = D_801F7D64.z + cam->unk0B4.z;
}

void func_8011BB3C(void) {
    D_8028FA00.unk17C = 0;
    func_8011BCB8();
    if (D_8029F468 != 0) {
        if (D_8028FA00.unk0F8 == 0) {
            if (D_8028FA00.unk0F4 == 0) {
                func_80162EAC(D_8028F914.x, D_8028F914.y, D_8028F914.z,
                              &D_8028FA00.pos, &D_801ED3C4, 0x3C, 0);
            }
        }
    }
}

/* The 5.8 is a bare double: the ROM has cvt.d.s / add.d / cvt.s.d around it,
 * where the f suffix would give add.s and a 4-byte constant. */
void func_8011BBD0(void) {
    if (D_8029F468 != 0) {
        if (D_8028FA00.unk0F8 == 0) {
            if (D_8028FA00.unk0F4 == 0) {
                func_80162EAC(D_8028F914.x, D_8028F914.y, D_8028F914.z,
                              &D_8028FA00.pos, &D_801ED3C4, 0x3C, 0);
            }
        }
    }
    if (D_8029F468 != 0) {
        D_8028F914.z = D_8028F914.z + 5.8;
    }
    func_8011BCB8();
    if (D_8029F978.unk034.z > 3750.0f) {
        func_80128DF8(5, 1, 1);
    }
}

/* `D_802902D8.unk0BC.x = ... = ... = 0.0f` is one chain, not three
 * statements: the ROM stores .z first and .x last, which is the
 * right-to-left order a chained assignment gives, and it hoists the zero
 * into one register. */
void func_8011BCB8(void) {
    D_802902D8.unk026 = 0;
    D_802902D8.unk0BC.x = D_802902D8.unk0BC.y = D_802902D8.unk0BC.z = 0.0f;
    if (D_801EC740 == 1) {
        if (D_8028FBF4 == 0) {
            D_8028FA00.unk0C8 = (u8 *)&D_8029F978.unk034;
            D_8028FA00.unk0D0 = (u8 *)&D_8029F978.unk058;
            D_801EC740 = 2;
        }
    }
    if (D_8029F9A4 != (u8 *)&D_802902D8) {
        func_80167604(3);
    }
}

/* The chain comes FIRST, and that is not cosmetic. Its head's address is
 * what cse anchors on: the ROM materialises &D_802902D8.unk0BC into $v1 and
 * derives both of the addresses below it as -0x88 and -0x64. Written after
 * the two assignments, cse anchors on unk034 instead and the function comes
 * out 1/32. */
void func_8011BD60(void) {
    D_802902D8.unk0BC.x = D_802902D8.unk0BC.y = D_802902D8.unk0BC.z = 0.05f;
    D_802902D8.unk026 = 0xFF;
    D_8028FA00.unk0C8 = (u8 *)&D_802902D8.unk034;
    D_8028FA00.unk0D0 = (u8 *)&D_802902D8.unk058;
    if (D_801EC740 == 0) {
        func_801364D0();
    }
    D_801EC740 = 1;
}

/* `pushKind` is a real local, not a lever. The ROM compares against $s3 --
 * a callee-saved register loaded with 1 in the loop preheader and paid for
 * with a save/restore pair in the frame -- and no compiler spends that on a
 * bare comparison literal. Written `kind == 1`, loop.c reports the constant
 * as `regno N (life 1), move-insn savings 1 not desirable` and leaves it in
 * the loop: threshold * savings * lifetime must reach insn_count (109 here)
 * and life 1 cannot. A local assigned a few statements earlier gives it
 * life 4, which clears the bar and produces the preheader `addiu $s3,1`.
 * The alternative mechanism is excluded three ways -- plain `kind == 1`, a
 * switch, and an s16 `kind` all fail to emit $s3 at all. What is recovered
 * is that a local existed and held 1; its original name is not recoverable,
 * and `pushKind` names the role the comparison gives it.
 *
 * The third argument of func_8018315C is f32, which is what makes the two
 * calls in the second arm reuse the hoisted 0.0f as `mfc1 $a2,$f20` while
 * the first arm, in the other branch, folds its own copy to `move $a2,$0`.
 * src/code_80182090.c defines the function that way already.
 *
 * The second loop reads unk06C directly rather than through a variable: a
 * variable would survive in a callee-saved register, and the ROM re-loads
 * into $v0 both times. The first loop does need one -- its value has to
 * outlive the func_8013FCDC call that follows it. */
void func_8011BDE0(void) {
    Obj *n;
    Obj *p;
    Obj *q;
    Vec3 sp18;
    s32 kind;
    s32 pushKind;

    if (D_802902D8.unk0D4->unk09 == 3 && (D_801E7584 & 1) == 0) {
        D_801F7D7C = D_801F7D7C + 1;
        if (D_801F7D7C >= 0x15) {
            func_80128DF8(5, 0, 0);
        }
    }
    if (D_8028F914.z >= (f32)D_801E6764) {
        D_8028F914.z = (f32)D_801E6764;
    } else if (D_8028F914.z <= (f32)D_801E6770) {
        D_8028F914.z = (f32)D_801E6770;
    }
    if (D_8028FA00.pos.z >= (f32)D_801E676C) {
        D_8028FA00.pos.z = (f32)D_801E676C;
        D_8028FA00.unk13C = 0.0f;
        D_8028FA00.unk140 = 2;
    }
    if (D_8028FA00.pos.z <= (f32)D_801E6778) {
        D_8028FA00.pos.z = (f32)D_801E6778;
        D_8028FA00.unk13C = 0.0f;
        D_8028FA00.unk140 = 2;
    }
    if (D_802902D8.unk034.z > (f32)D_801E6768 ||
        D_802902D8.unk034.z < (f32)D_801E6774) {
        func_80128DF8(5, 0, 0);
    }
    if (D_8029011E != 0) {
        D_8029011C = D_8029011C + 1;
    }
    D_8028FA00.unk17C = 0;
    if (D_802902D8.unk0D8->unk000 != 0 && D_802902D8.unk058.y < 0.0f) {
        D_802902D8.unk058.x = D_802902D8.unk058.x * 0.6;
        D_802902D8.unk058.z = D_802902D8.unk058.z * 0.6;
    }
    if (D_802004E0 == 0) {
        D_801F7D7C = 0;
        func_80155A44("atbonus");
        n = D_802904D4.next;
        if (n != &D_802904D4) {
            do {
                if (n->unk06C == 1 || n->unk06C == 2) {
                    n->unk014 = n->unk014 & ~0x20000;
                    sp18 = n->unk0B4;
                    pushKind = 1;
                    kind = n->unk06C;
                    if (kind == pushKind) {
                        n->unk040 = func_8013FCDC(8, 1, "Plat_Push");
                        ((u8 *)n->unk040)[1] = kind;
                        func_8018315C(n, &sp18, 0.0f);
                        n->unk01C = 1000.0f;
                    } else if (kind == 2) {
                        p = func_8013FCDC(0x180, 1, "Plat");
                        p->unk0A0 = 0x3B;
                        p->unk014 = p->unk014 | 0x80;
                        func_80142700(p->unk080, 0);
                        p->unk0F0 = 1.0f;
                        func_80179ECC(p);
                        p->unk06C = 3;
                        p->unk01C = 1000.0f;
                        func_80182F64(p, sp18.x, sp18.y, 600.0f, 0);
                        func_80182F64(p, sp18.x, sp18.y, -4900.0f, 0);
                        p->unk038->unk58 = 0.001f;
                        n->unk020 = p;
                        func_80182F64(n, 0.0f, 0.0f, 0.0f, -0x64);
                        func_80182F64(n, 0.0f, -30.0f, 0.0f, 0x41);
                        func_8018315C(p, &sp18, 0.0f);
                        func_8018315C(n, &D_801ED3C4, 0.0f);
                        n->unk06C = 0;
                        n->unk038->unk58 = 0.015f;
                        n->unk01C = 3.0f;
                    }
                }
                n = n->next;
            } while (n != &D_802904D4);
        }
        func_80155AE4("atbonus");
    }
    q = D_802902D8.unk0D8->unk178;
    if (q != NULL && q->unk020 != NULL && q->unk020->unk06C == 3 &&
        q->unk038->unk50 < -99) {
        q->unk038->unk50 = 0x19;
    }
    n = D_802904D4.next;
    if (n != &D_802904D4) {
        do {
            if (n->unk06C == 1) {
                n->unk0E0 = 1.0f / D_801E6754;
                if (n->unk0B4.z > 200.0f) {
                    n->unk0B4.z = -4500.0f;
                }
                n->unk040->unk04 = D_801E675C;
                n->unk0F0 = D_801E6754;
            }
            if (n->unk06C == 3) {
                n->unk038->unk00->unk04 = n->unk0B4.y;
                n->unk038->unk04->unk04 = n->unk0B4.y;
                n->unk0E0 = -2.0f / D_801E6758;
                if (n->unk0B4.z < -4500.0f) {
                    n->unk0B4.z = 200.0f;
                }
                n->unk0F0 = D_801E6758;
            }
            n = n->next;
        } while (n != &D_802904D4);
    }
}

/* D_80299A40 is &D_802999E8[0x58] reached through its own symbol, which is
 * why the two arms each materialise the address instead of sharing one: two
 * references in opposite arms of an if/else do not merge. Declared as a bare
 * f32 it emits lui/lwc1 %lo instead and the arms come out 31 words short. */
void func_8011C36C(void) {
    Obj *o;
    Obj *p;
    Part *q;
    Vec3 sp18;

    o = func_8017DBA0(4);
    p = func_8017DBA0(5);
    if (D_802004E0 < 0x82) {
        D_8028FA00.pos.x = -8.1f;
        D_8028FA00.pos.y = 22.7f;
        D_8028FA00.pos.z = 268.0f;
        if (D_802004E0 == 1) {
            D_8028F914 = D_8028FA00.unk0FC;
        }
    }
    D_8028F908[0] = D_8028F908[0] & ~0x10;
    if (D_802902D8.unk0D4->unk04 == 0x29) {
        D_801F7D80 = D_801F7D80 + 1;
        if (o->unk0B4.z > -100.0f) {
            o->unk0B4.z = o->unk0B4.z - (o->unk0B4.z + 100.0f) / 4.0f;
        }
        if (D_801F7D80 == 0x1E || D_801F7D80 == 0x3C) {
            q = func_801A9054(&D_802902D8, 0x19, 0);
            o->unk0B4.z = o->unk0B4.z + D_801E677C;
            if (D_801F7D80 == 0x1E) {
                D_80299A40[0] = D_80299A40[0] + 15.0f;
            } else {
                D_80299A40[0] = D_80299A40[0] - 15.0f;
            }
            if (q != NULL) {
                q->unk03C.z = q->unk03C.z - 50.0f;
                q->unk060.y = q->unk060.y + 5.0f;
            }
        }
        if (D_801F7D80 >= 0x46) {
            if (D_801F7D80 == 0x46) {
                func_80197794(D_802999E8, 4, 1);
                D_8028FA00.unk0C8 = D_802999E8 + 0x34;
                D_8028FA00.unk0D0 = D_802999E8 + 0x58;
                D_8028FA00.unk0FC = D_8028F914;
            }
            D_8028FA00.unk0F8 = 1;
        }
        D_802902D8.unk088 = 3.1415927f;
        sp18 = o->unk0B4;
        sp18.y = sp18.y + 17.0f;
        sp18.z = sp18.z + 4.0f;
        if (D_801F7D80 >= 0x1E) {
            D_802902D8.unk034.z = o->unk0B4.z + 4.0f;
        } else {
            func_80149398(&D_802902D8.unk034, &D_802902D8.unk034, 0.7f, &sp18,
                          0.3f);
        }
    } else if (func_80148EBC(&D_802902D8.unk034, &o->unk0B4) < D_801E6780) {
        D_801F7D80 = 0;
        D_802902D8.unk058.x = D_802902D8.unk058.y = D_802902D8.unk058.z = 0.0f;
        D_802902D8.unk0D4->unk04 = 0x29;
        func_80133998(&D_802902D8, 0x3E, 0, 0, 0.0f);
        D_802902D8.flags = D_802902D8.flags & ~0x11;
    }
    p->unk0B4.z = o->unk0B4.z;
}
