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
 * LOWER boundary 0x8011AB30 -- FILL, the ".idata$5" tail described as namescr.c's upper seam.
 *
 * UPPER boundary 0x8011C720 -- LANGUAGE, corroborated by FLUSH. 0x8011C720 is the start of the RSP boot
 * microcode, the SDK's rspboot (src/rsp/rspboot.s, armips; glover.yaml's
 * `o` segment rsp/rspboot): it programs the RSP's coprocessor-0 registers
 * (SP_MEM_ADDR, SP_DRAM_ADDR, SP_RD_LEN, SP_DMA_BUSY, SP_SEMAPHORE), ends
 * in `break 0`, and jumps to IMEM addresses. cc1 cannot emit mtc0 or
 * break, so it cannot be part of this or any C object. Independently,
 * gfxTaskSetMicrocode in the already-matching main.c stores
 * &rspbootTextStart into an OSTask with &rspbootTextEnd -
 * &rspbootTextStart as its length, so both of its ends are named by
 * matching C.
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
 * dispatched from levelCodeUpdate's `switch (gGameState[0].level - 0xD)`:
 * atBonus is case 1 (scene 0xE), func_8011AB30 case 6 (scene 0x13),
 * func_8011BB3C case 0x15 (scene 0x22). func_8011BBD0 and func_8011BCB8 are
 * the shared enter/leave pair those handlers call.
 *
 * TWO AGGREGATES ARE RECOVERED HERE, and both are codegen results rather
 * than inferences from adjacency:
 *
 *   - The camera object, `Camera gCamera` (include/camera.h, where
 *     src/game/camera.c's evidence for its base is). What THIS object
 *     contributes: func_8011BB3C forms 0x8028FA00 as
 *     "addiu $a3,$s0,-0x17C" off a register holding 0x8028FB7C, and
 *     func_8011BBD0 forms the same address as "addiu $a3,$a3,-0xF8" off a
 *     register holding 0x8028FAF8. cse's use_related_value can only relate
 *     two values that share a symbol base -- it has no way to subtract one
 *     global's address from another's -- so 0x8028FA00, 0x8028FAF4,
 *     0x8028FAF8 and 0x8028FB7C are one object. This file took 0x8028FA00
 *     for that object's start and called it `Aud`; it is +0x38 of the
 *     camera object, the position of the actor record at its +4.
 *     0x8028FAC8 and 0x8028FAD0 fall inside the span, so the `Hud` that two
 *     files declared as an object of its own at 0x8028FAC8 is this object's
 *     members unk100 and unk108. func_8011C36C forces that from this side:
 *     with the pair declared separately, sched1 pulls both stores past the
 *     12-byte copy into unk134, and the 0x46 block comes out in the wrong
 *     order (206/237). As members of one object they stay put and it is
 *     237/237.
 *
 *   - `Actor` at 0x802902D8. func_8011C36C forms 0x8029030C as
 *     "addiu $a0,$a2,-0x54" off &D_80290360 and 0x802902D8 as
 *     "addiu $a0,$s0,-0x34" off &D_8029030C; func_8011BD60 forms 0x8029030C
 *     and 0x80290330 as -0x88 and -0x64 off &D_80290394. Same argument: one
 *     object, and it starts at or below 0x802902D8. This EXTENDS the
 *     0x80290300..0x802903B3 object src/game/ball.c calls `Blk` down by
 *     0x28 bytes; that file's own derivation (+0xC/+0x30 off 0x80290300 in
 *     bulletSnowballEnd, -0xA4/-0x80 off 0x802903B0 in func_801B13CC) is
 *     consistent with the larger extent, it just never saw a reference
 *     below 0x80290300.
 *
 * A FLOAT CONSTANT PASSED IN A GPR IS NOT POOLED. func_8011C36C's
 * "lui $a2,0x3F33 / ori $a2,0x3333" is the f32 0.7f reaching vec3Combine's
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
 * platFind's parameter is s32, and that is read off this object rather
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
 * guide records for sfxApplyVolume's loop counter.
 *
 * All seven functions in this translation unit are C.
 */
/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "main.h"
#include "maths.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "sound.h"

/* THIS OBJECT'S .bss, vram 0x801F7D40..0x801F7D8C (notes/code_8011AB30_DATA.md),
 * defined above include/levplat.h because two of it are static, which a header
 * cannot declare ahead of the definition, and its order is the order of
 * first declaration. include/levplat.h declares the nine globals.
 *
 * sCarnivalEyeOffset and sCarnivalVec are static: each is a 12-byte Vec3f at 4 mod 8
 * directly behind another, which only a static's alignment allows
 * (notes/BSS_ALIGNMENT.md); this file alone uses them. */
static Vec3f sCarnivalLookAt;
static Vec3f sCarnivalEyeOffset;
static Vec3f sCarnivalEye;
static Vec3f sCarnivalVec;
static s32 sCarnivalFireTimer;
static s32 sCarnivalExitTimer;
static f32 sCarnivalShake;
static s32 sAtBonusFallFrames;
static s32 sSpBtweenFrames;
s32 D_801F7D84;
s32 D_801F7D88;
#include "levplat.h"

/* One stop of a path, as far as this file reads it: the float at +4, which
 * atBonus sets to the platform's y (src/game/platform.c and
 * src/game/landload.c have the stop whole; +4 is the y of its position).
 * This file had used `Node`, its view of the "Plat_Push" block, for both. */

extern u8    *D_801F0118[];
extern f32    D_801EE1F8;
extern f32    D_801EE248;
extern f32    D_801EE298;
extern u8     D_802999E8[];
extern f32    D_80299A40[];

/* THIS OBJECT'S .data, vram 0x801E6730..0x801E6784 (ROM 0xE7730..0xE7784),
 * in the ROM's order: 16-aligned and flush against namescr.c's last
 * word below (no debris there; the seam is the 16-byte boundary and the two
 * objects' references, which do not overlap), "streambuf_it" debris above.
 * notes/code_8011AB30_DATA.md. */
static f32 sCarnivalYawDiv = 2000.0f;
static f32 sCarnivalPitchDiv = 2000.0f;
static f32 sCarnivalRecoil = -4.0f;
static f32 sCarnivalRecoilReturn = 0.8f;
static f32 sCarnivalEyeLag = 0.9f;
static s32 sCarnivalFireDelay = 5;
static s32 sCarnivalShakeRange = 4;
static f32 sCarnivalTurnSoundGain = 5000.0f;
/* UNKNOWN: two zero bytes nothing references; an s16 at 0x801E6752 behind
 * the float would otherwise sit at 0x801E6750. */
static s16 D_801E6750 = 0;
static s16 sCarnivalTurnSound = 304;
static f32 sAtBonusBeltDamping = 0.9f;
static f32 sAtBonusRaftDamping = 0.9f;
static f32 sAtBonusPush = 10.0f;
/* UNKNOWN: a word nothing references; its bytes are 4.0f, which is why it
 * is an f32 here (as input.c's D_801EC790). */
static f32 D_801E6760 = 4.0f;
static s32 sAtBonusEyeMaxZ = 100;
static s32 sAtBonusPlayerMaxZ = 100;
static s32 sAtBonusLookMaxZ = 0;
static s32 sAtBonusEyeMinZ = -3700;
static s32 sAtBonusPlayerMinZ = -4100;
static s32 sAtBonusLookMinZ = -3865;
static f32 sSpBtweenKick = 17.0f;
static f32 sSpBtweenRangeSq = 900.0f;

s32   crcString(u8 *arg0);

void func_8011AB30(void) {
    Plat *gun;
    Plat *plat;
    Bullet *bullet;
    Pcl *pcl;
    ActCol *col;
    PlatSpin *spin;
    s32 i;
    s32 n;
    f32 t;
    f32 speed;
    s32 vol;

    gun = platFind(1);
    n = 0;
    if (gModeFrames == 0) {
        gCamEye.flags = gCamEye.flags & ~0x10;
        D_801F7D88 = 0;
        sCarnivalExitTimer = 0;
        D_801F7D84 = 0;
        sCarnivalFireTimer = 0;
        gun->spin->angle.x = 5.9f;
        gPlayerActor.owner = &gBall;
        animPlay(&gPlayerActor, 0xF, 0, 0, 0.0f);
        sCarnivalEyeOffset.x = 0.0f;
        sCarnivalShake = 0.0f;
        sCarnivalEyeOffset.y = 40.0f;
        sCarnivalEyeOffset.z = -60.0f;
    }
    gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
    for (i = 0x46; i < 0x50; i++) {
        plat = platFind(i);
        if (plat->path->target == 1 ||
            (plat->path->reached == 1 && plat->act.speed == 0.0f)) {
            n = n + 1;
        }
    }
    for (i = 0x5A; i < 0x64; i++) {
        plat = platFind(i);
        if (plat->path->target == 1 ||
            (plat->path->reached == 1 && plat->act.speed == 0.0f)) {
            n = n + 1;
        }
    }
    for (i = 0x6E; i < 0x78; i++) {
        plat = platFind(i);
        if (plat->path->target == 1 ||
            (plat->path->reached == 1 && plat->act.speed == 0.0f)) {
            n = n + 1;
        }
    }
    if (D_801F7D88 != n) {
        D_801F7D88 = (n < D_801F7D88) ? D_801F7D88 - 1 : D_801F7D88 + 1;
    }
    if (D_801F7D88 == 0x1E) {
        if (sCarnivalExitTimer == 0) {
            sCarnivalExitTimer = 0x3C;
        } else {
            sCarnivalExitTimer = sCarnivalExitTimer - 1;
            if (sCarnivalExitTimer == 0) {
                levelExitRequest(5, 1, 1);
            }
        }
    } else {
        sCarnivalExitTimer = 0;
    }
    if (gGameState[0].cameoActive != 0) {
        gCamera.unk174 = 0.0f;
        gCamera.unk178 = 5;
    }
    gPlayerActor.flags = 0;
    gPlayerActor.stats->state = 0x29;
    gun->act.flags = gun->act.flags | 0x4000;
    gun->spin->prevAngle.y = gun->spin->angle.y;
    gun->spin->prevAngle.x = gun->spin->angle.x;
    if (gWorldFrozen == 0) {
        if (gCameos.head.next == NULL || gCameos.head.next->frame == 0) {
            gun->spin->angle.y = angleWrap(
                gun->spin->angle.y -
                (f32)gPads[gPadPort].stickX / sCarnivalYawDiv);
            t = gun->spin->angle.x +
                (f32)gPads[gPadPort].stickY / sCarnivalPitchDiv;
            if (t < 5.4977871445 || t < 6.282185308) {
                if (t < 5.4977871445) {
                    t = 5.4977871445;
                }
                gun->spin->angle.x = t;
            } else {
                t = 6.282185308;
                gun->spin->angle.x = t;
            }
        }
    }
    speed = angleDist(gun->spin->prevAngle.y, gun->spin->angle.y);
    speed = (speed > angleDist(gun->spin->prevAngle.x, gun->spin->angle.x))
                ? speed
                : angleDist(gun->spin->prevAngle.x, gun->spin->angle.x);
    if (speed != 0.0f) {
        if (gPlayer.sfx[0].handle == 0) {
            sfxSlotStart(gPlayer.sfx, sCarnivalTurnSound, 0, &gPlayerActor.pos, 0x80);
        }
        gPlayer.sfx[0].level = (speed * sCarnivalTurnSoundGain < 100.0f)
                                  ? (s32)(speed * sCarnivalTurnSoundGain)
                                  : 100;
        gPlayer.sfx[0].pitch = (s32)(speed * 1000.0f + 128.0f);
    } else if (gPlayer.sfx[0].handle != 0) {
        gPlayer.sfx[0].level = gPlayer.sfx[0].level - 5;
        if (gPlayer.sfx[0].level <= 0) {
            sfxSlotStop(gPlayer.sfx);
        }
    }
    if (gun->spin->angle.x != gun->spin->prevAngle.x ||
        gun->spin->angle.y != gun->spin->prevAngle.y) {
        sCarnivalShake = ((f32)randInt((sCarnivalShakeRange << 1) | 1) -
                      (f32)sCarnivalShakeRange) / 10.0;
    } else {
        sCarnivalShake = sCarnivalShake / 2.0f;
    }
    plat = platFind(2);
    plat->spin->angle.y = gun->spin->angle.y;
    sCarnivalVec.x = -12.0f;
    sCarnivalVec.y = -5.0f;
    sCarnivalVec.z = -2.0f;
    vec3RotateY(&plat->act.pos, &sCarnivalVec, plat->spin->angle.y);
    plat = platFind(3);
    plat->spin->angle.y = gun->spin->angle.y;
    sCarnivalVec.x = 12.0f;
    sCarnivalVec.y = -5.0f;
    sCarnivalVec.z = -2.0f;
    vec3RotateY(&plat->act.pos, &sCarnivalVec, plat->spin->angle.y);
    eulerToQuat(&gun->act.orient, &gun->spin->angle.x);
    gPlayerActor.orient = gun->act.orient;
    sCarnivalVec.x = 0.0f;
    sCarnivalVec.z = 0.0f;
    sCarnivalVec.y = 13.0f;
    vec3RotateQuat(&sCarnivalVec, &sCarnivalVec, &gPlayerActor.orient);
    gPlayerActor.pos.x = sCarnivalVec.x + gun->act.pos.x;
    gPlayerActor.pos.y = sCarnivalVec.y + gun->act.pos.y;
    gPlayerActor.pos.z = sCarnivalVec.z + gun->act.pos.z;
    if (gCameos.head.next->frame != 0) {
        return;
    }
    sCarnivalLookAt.x = sCarnivalLookAt.y = 0.0f;
    sCarnivalLookAt.z = 40.0f;
    vec3RotateQuat(&sCarnivalLookAt, &sCarnivalLookAt, &gPlayerActor.orient);
    vec3RotateQuat(&sCarnivalEye, &sCarnivalEyeOffset, &gPlayerActor.orient);
    sCarnivalLookAt.x = sCarnivalLookAt.x + gPlayerActor.pos.x;
    sCarnivalLookAt.y = sCarnivalLookAt.y + gPlayerActor.pos.y;
    sCarnivalLookAt.z = sCarnivalLookAt.z + gPlayerActor.pos.z;
    sCarnivalEye.x = sCarnivalEye.x + gPlayerActor.pos.x;
    sCarnivalEye.y = sCarnivalEye.y + gPlayerActor.pos.y;
    sCarnivalEye.z = sCarnivalEye.z + gPlayerActor.pos.z;
    vec3Combine(&gCamEye.pos, &gCamEye.pos, sCarnivalEyeLag, &sCarnivalEye,
                  1.0f - sCarnivalEyeLag);
    camFixedShot(gCamEye.pos.x, gCamEye.pos.y, gCamEye.pos.z, &sCarnivalLookAt,
                  &D_801ED3C4, 0xA, 0);
    if (gWorldFrozen != 0) {
        return;
    }
    if (gCameos.head.next != NULL && gCameos.head.next->frame != 0) {
        return;
    }
    if (sCarnivalFireTimer != 0) {
        sCarnivalFireTimer = sCarnivalFireTimer - 1;
    }
    gun->act.pos.x = gun->act.pos.x * sCarnivalRecoilReturn;
    gun->act.pos.y = gun->act.pos.y * sCarnivalRecoilReturn;
    gun->act.pos.z = gun->act.pos.z * sCarnivalRecoilReturn;
    if (gBullets.count < 8 && sCarnivalFireTimer == 0 &&
        gPads[gPadPort].pressed[0] != 0) {
        sCarnivalVec.x = sCarnivalVec.y = 0.0f;
        sCarnivalVec.z = sCarnivalRecoil;
        vec3RotateQuat(&sCarnivalVec, &sCarnivalVec, &gPlayerActor.orient);
        gun->act.pos.x = gun->act.pos.x + sCarnivalVec.x;
        gun->act.pos.y = gun->act.pos.y + sCarnivalVec.y;
        D_801F7D84 = D_801F7D84 + 1;
        sCarnivalFireTimer = sCarnivalFireDelay;
        gun->act.pos.z = gun->act.pos.z + sCarnivalVec.z;
        bullet = bulletFire(&gPlayerActor, 0x16, 0);
        if (bullet != NULL) {
            switch (randInt(0xF)) {
            case 0:
                objFind(&bullet->act.model, crcString(D_801F0118[0]),
                              D_801F0118[0], 1);
                col = bullet->act.col;
                bullet->act.radius = D_801EE1F8;
                col->spheres[0].unk18 = D_801EE1F8;
                bullet->act.spin.w = 0.6f;
                sfxPlayAt(0x19, &bullet->act.pos, 0x50,
                              (s16)(randInt(0x18) + 0x74));
                break;
            case 1:
                objFind(&bullet->act.model, crcString(D_801F0118[1]),
                              D_801F0118[1], 1);
                col = bullet->act.col;
                bullet->act.radius = D_801EE248;
                col->spheres[0].unk18 = D_801EE248;
                sfxPlayAt(0x13, &bullet->act.pos, 0x50,
                              (s16)(randInt(0x18) + 0x74));
                break;
            case 2:
                objFind(&bullet->act.model, crcString(D_801F0118[2]),
                              D_801F0118[2], 1);
                col = bullet->act.col;
                bullet->act.radius = D_801EE298;
                col->spheres[0].unk18 = D_801EE298;
                sfxPlayAt(0x15, &bullet->act.pos, 0x50,
                              (s16)(randInt(0x18) + 0x74));
                break;
            }
            sfxPlayAt(0x1B, &bullet->act.pos, 0x50,
                          (s16)(randInt(0x18) + 0x74));
            pclSpawn(0xF, &bullet->act.pos, &D_801ED3C4, 0, 0);
            speed = randInt(0x3E) / 10;
            for (i = 0; i < 5; i++) {
                sCarnivalVec.x = sCarnivalVec.z = 0.0f;
                sCarnivalVec.y = 8.0f;
                vec3RotateAxis(&sCarnivalVec, &sCarnivalVec,
                              speed + (f64)(i * 2) * 3.141592654 / 5.0, 2);
                vec3RotateQuat(&sCarnivalVec, &sCarnivalVec, &gPlayerActor.orient);
                sCarnivalEye.x = sCarnivalVec.x + bullet->act.pos.x;
                sCarnivalEye.y = sCarnivalVec.y + bullet->act.pos.y;
                sCarnivalEye.z = sCarnivalVec.z + bullet->act.pos.z;
                pcl = pclSpawn(0x10, &sCarnivalEye, &sCarnivalVec, 0, 0);
                if (pcl != NULL) {
                    pcl->act.timer = 5;
                    pcl->act.beh->damping = 0.6f;
                    pcl->act.damping = 0.6f;
                }
            }
            for (i = 0; i < 0xA; i++) {
                sCarnivalVec = bullet->act.vel;
                sCarnivalVec.x = sCarnivalVec.x + (f32)(randInt(0xF) - 7);
                sCarnivalVec.y = sCarnivalVec.y + (f32)(randInt(0xF) - 7);
                sCarnivalVec.z = sCarnivalVec.z + (f32)(randInt(0xF) - 7);
                if (i < 5) {
                    pcl = pclSpawn(0x10, &bullet->act.pos, &sCarnivalVec, 0, 0);
                    if (pcl != NULL) {
                        pcl->act.timer = 8;
                        pcl->act.beh->damping = 0.6f;
                        pcl->act.damping = 0.6f;
                    }
                } else {
                    pcl = pclSpawn(0x13, &bullet->act.pos, &sCarnivalVec, 0, 0);
                    if (pcl != NULL) {
                        pcl->act.flags = pcl->act.flags & ~0x800000;
                        pcl->act.beh->damping = 0.6f;
                        pcl->act.damping = 0.6f;
                    }
                }
            }
        }
    }
    spin = platFind(0x3C)->spin;
    t = (f32)gModeFrames / 30000.0f;
    t = (t < 0.025) ? t * 0.55 + 0.015 : 0.02875;
    spin->speed = t;
    spin = platFind(0x9D)->spin;
    t = (f32)gModeFrames / 30000.0f;
    t = (t < 0.025) ? -(t + 0.015) * 0.66 : -0.0264;
    spin->speed = t;
    spin = platFind(0x81)->spin;
    t = (f32)gModeFrames / 30000.0f;
    t = (t < 0.025) ? (t + 0.015) * 0.7 : 0.028;
    spin->speed = t;
    gun->act.pos.y = gun->act.pos.y + sCarnivalShake;
    sCarnivalVec.x = 0.0f;
    sCarnivalVec.y = 13.0f;
    sCarnivalVec.z = 0.0f;
    vec3RotateQuat(&sCarnivalVec, &sCarnivalVec, &gPlayerActor.orient);
    gPlayerActor.pos.x = sCarnivalVec.x + gun->act.pos.x;
    gPlayerActor.pos.y = sCarnivalVec.y + gun->act.pos.y;
    gPlayerActor.pos.z = sCarnivalVec.z + gun->act.pos.z;
}

void func_8011BB3C(void) {
    gCamera.unk1B4 = 0;
    func_8011BCB8();
    if (gBallState.lostTimer != 0) {
        if (gCamera.mode == 0) {
            if (gCamera.shotTimer == 0) {
                camFixedShot(gCamEye.pos.x, gCamEye.pos.y, gCamEye.pos.z,
                              &gCamera.lookAt.pos, &D_801ED3C4, 0x3C, 0);
            }
        }
    }
}

/* The 5.8 is a bare double: the ROM has cvt.d.s / add.d / cvt.s.d around it,
 * where the f suffix would give add.s and a 4-byte constant. */
void func_8011BBD0(void) {
    if (gBallState.lostTimer != 0) {
        if (gCamera.mode == 0) {
            if (gCamera.shotTimer == 0) {
                camFixedShot(gCamEye.pos.x, gCamEye.pos.y, gCamEye.pos.z,
                              &gCamera.lookAt.pos, &D_801ED3C4, 0x3C, 0);
            }
        }
    }
    if (gBallState.lostTimer != 0) {
        gCamEye.pos.z = gCamEye.pos.z + 5.8;
    }
    func_8011BCB8();
    if (gBall.pos.z > 3750.0f) {
        levelExitRequest(5, 1, 1);
    }
}

/* `gPlayerActor.unk0BC.x = ... = ... = 0.0f` is one chain, not three
 * statements: the ROM stores .z first and .x last, which is the
 * right-to-left order a chained assignment gives, and it hoists the zero
 * into one register. */
void func_8011BCB8(void) {
    gPlayerActor.alpha = 0;
    gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
    if (gControlMode == 1) {
        if (gPlayer.inputLock == 0) {
            gCamera.follow = &gBall.pos;
            gCamera.lead = &gBall.vel;
            gControlMode = 2;
        }
    }
    if (gBall.owner != &gPlayerActor) {
        playerSetState(3);
    }
}

/* The chain comes FIRST, and that is not cosmetic. Its head's address is
 * what cse anchors on: the ROM materialises &gPlayerActor.unk0BC into $v1 and
 * derives both of the addresses below it as -0x88 and -0x64. Written after
 * the two assignments, cse anchors on unk034 instead and the function comes
 * out 1/32. */
void func_8011BD60(void) {
    gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.05f;
    gPlayerActor.alpha = 0xFF;
    gCamera.follow = &gPlayerActor.pos;
    gCamera.lead = &gPlayerActor.vel;
    if (gControlMode == 0) {
        lookViewExit();
    }
    gControlMode = 1;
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
 * The third argument of platPlace is f32, which is what makes the two
 * calls in the second arm reuse the hoisted 0.0f as `mfc1 $a2,$f20` while
 * the first arm, in the other branch, folds its own copy to `move $a2,$0`.
 * src/game/landload.c defines the function that way already.
 *
 * The second loop reads unk06C directly rather than through a variable: a
 * variable would survive in a callee-saved register, and the ROM re-loads
 * into $v0 both times. The first loop does need one -- its value has to
 * outlive the jalloc call that follows it. */
void atBonus(void) {
    Plat *n;
    Plat *p;
    Plat *under;
    Vec3f pos;
    s32 kind;
    s32 pushKind;

    if (gPlayerActor.stats->unk09 == 3 && (gGameState[0].exitFlags & 1) == 0) {
        sAtBonusFallFrames = sAtBonusFallFrames + 1;
        if (sAtBonusFallFrames >= 0x15) {
            levelExitRequest(5, 0, 0);
        }
    }
    if (gCamEye.pos.z >= (f32)sAtBonusEyeMaxZ) {
        gCamEye.pos.z = (f32)sAtBonusEyeMaxZ;
    } else if (gCamEye.pos.z <= (f32)sAtBonusEyeMinZ) {
        gCamEye.pos.z = (f32)sAtBonusEyeMinZ;
    }
    if (gCamera.lookAt.pos.z >= (f32)sAtBonusLookMaxZ) {
        gCamera.lookAt.pos.z = (f32)sAtBonusLookMaxZ;
        gCamera.unk174 = 0.0f;
        gCamera.unk178 = 2;
    }
    if (gCamera.lookAt.pos.z <= (f32)sAtBonusLookMinZ) {
        gCamera.lookAt.pos.z = (f32)sAtBonusLookMinZ;
        gCamera.unk174 = 0.0f;
        gCamera.unk178 = 2;
    }
    if (gPlayerActor.pos.z > (f32)sAtBonusPlayerMaxZ ||
        gPlayerActor.pos.z < (f32)sAtBonusPlayerMinZ) {
        levelExitRequest(5, 0, 0);
    }
    if (gPlayer.otherGlove != 0) {
        gPlayer.unk540[2] = gPlayer.unk540[2] + 1;
    }
    gCamera.unk1B4 = 0;
    if (gPlayerActor.col->planes[0] != 0 && gPlayerActor.vel.y < 0.0f) {
        gPlayerActor.vel.x = gPlayerActor.vel.x * 0.6;
        gPlayerActor.vel.z = gPlayerActor.vel.z * 0.6;
    }
    if (gModeFrames == 0) {
        sAtBonusFallFrames = 0;
        stopDrawing("atbonus");
        n = gPlatList.sentinel.unk00;
        if (n != &gPlatList.sentinel) {
            do {
                if (n->id == 1 || n->id == 2) {
                    n->flags = n->flags & ~PLAT_FLAG_STATIC;
                    pos = n->act.pos;
                    pushKind = 1;
                    kind = n->id;
                    if (kind == pushKind) {
                        n->push = jalloc(8, 1, "Plat_Push");
                        ((u8 *)n->push)[1] = kind;
                        platPlace(n, &pos, 0.0f);
                        n->maxSpeed = 1000.0f;
                    } else if (kind == 2) {
                        p = jalloc(0x180, 1, "Plat");
                        p->act.kind = 0x3B;
                        p->flags = p->flags | PLAT_FLAG_NO_MODEL;
                        actorAllocParts(&p->act, 0);
                        p->act.damping = 1.0f;
                        platAdd(p);
                        p->id = 3;
                        p->maxSpeed = 1000.0f;
                        platAddPathPoint(p, pos.x, pos.y, 600.0f, 0);
                        platAddPathPoint(p, pos.x, pos.y, -4900.0f, 0);
                        p->path->accel = 0.001f;
                        n->parent = p;
                        platAddPathPoint(n, 0.0f, 0.0f, 0.0f, -0x64);
                        platAddPathPoint(n, 0.0f, -30.0f, 0.0f, 0x41);
                        platPlace(p, &pos, 0.0f);
                        platPlace(n, &D_801ED3C4, 0.0f);
                        n->id = 0;
                        n->path->accel = 0.015f;
                        n->maxSpeed = 3.0f;
                    }
                }
                n = n->unk00;
            } while (n != &gPlatList.sentinel);
        }
        startDrawing("atbonus");
    }
    under = gPlayerActor.col->plats[0];
    if (under != NULL && under->parent != NULL && under->parent->id == 3 &&
        under->path->wait < -99) {
        under->path->wait = 0x19;
    }
    n = gPlatList.sentinel.unk00;
    if (n != &gPlatList.sentinel) {
        do {
            if (n->id == 1) {
                n->act.vel.z = 1.0f / sAtBonusBeltDamping;
                if (n->act.pos.z > 200.0f) {
                    n->act.pos.z = -4500.0f;
                }
                n->push->unk04 = sAtBonusPush;
                n->act.damping = sAtBonusBeltDamping;
            }
            if (n->id == 3) {
                n->path->stops[0]->pos.y = n->act.pos.y;
                n->path->stops[1]->pos.y = n->act.pos.y;
                n->act.vel.z = -2.0f / sAtBonusRaftDamping;
                if (n->act.pos.z < -4500.0f) {
                    n->act.pos.z = 200.0f;
                }
                n->act.damping = sAtBonusRaftDamping;
            }
            n = n->unk00;
        } while (n != &gPlatList.sentinel);
    }
}

/* D_80299A40 is &D_802999E8[0x58] reached through its own symbol, which is
 * why the two arms each materialise the address instead of sharing one: two
 * references in opposite arms of an if/else do not merge. Declared as a bare
 * f32 it emits lui/lwc1 %lo instead and the arms come out 31 words short. */
void func_8011C36C(void) {
    Plat *cannon;
    Plat *follower;
    Bullet *bullet;
    Vec3f seat;

    cannon = platFind(4);
    follower = platFind(5);
    if (gModeFrames < 0x82) {
        gCamera.lookAt.pos.x = -8.1f;
        gCamera.lookAt.pos.y = 22.7f;
        gCamera.lookAt.pos.z = 268.0f;
        if (gModeFrames == 1) {
            gCamEye.pos = gCamera.glideTo;
        }
    }
    gCamEye.flags = gCamEye.flags & ~0x10;
    if (gPlayerActor.stats->state == 0x29) {
        sSpBtweenFrames = sSpBtweenFrames + 1;
        if (cannon->act.pos.z > -100.0f) {
            cannon->act.pos.z = cannon->act.pos.z - (cannon->act.pos.z + 100.0f) / 4.0f;
        }
        if (sSpBtweenFrames == 0x1E || sSpBtweenFrames == 0x3C) {
            bullet = bulletFire(&gPlayerActor, 0x19, 0);
            cannon->act.pos.z = cannon->act.pos.z + sSpBtweenKick;
            if (sSpBtweenFrames == 0x1E) {
                D_80299A40[0] = D_80299A40[0] + 15.0f;
            } else {
                D_80299A40[0] = D_80299A40[0] - 15.0f;
            }
            if (bullet != NULL) {
                bullet->act.pos.z = bullet->act.pos.z - 50.0f;
                bullet->act.vel.y = bullet->act.vel.y + 5.0f;
            }
        }
        if (sSpBtweenFrames >= 0x46) {
            if (sSpBtweenFrames == 0x46) {
                nmeSetStep(D_802999E8, 4, 1);
                gCamera.follow = D_802999E8 + 0x34;
                gCamera.lead = D_802999E8 + 0x58;
                gCamera.glideTo = gCamEye.pos;
            }
            gCamera.mode = 1;
        }
        gPlayerActor.targetRot.y = 3.1415927f;
        seat = cannon->act.pos;
        seat.y = seat.y + 17.0f;
        seat.z = seat.z + 4.0f;
        if (sSpBtweenFrames >= 0x1E) {
            gPlayerActor.pos.z = cannon->act.pos.z + 4.0f;
        } else {
            vec3Combine(&gPlayerActor.pos, &gPlayerActor.pos, 0.7f, &seat,
                          0.3f);
        }
    } else if (vec3DistSq(&gPlayerActor.pos, &cannon->act.pos) < sSpBtweenRangeSq) {
        sSpBtweenFrames = 0;
        gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
        gPlayerActor.stats->state = 0x29;
        animPlay(&gPlayerActor, 0x3E, 0, 0, 0.0f);
        gPlayerActor.flags = gPlayerActor.flags & ~0x11;
    }
    follower->act.pos.z = cannon->act.pos.z;
}
