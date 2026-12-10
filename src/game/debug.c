#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "levplat.h"
#include "libsn.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "prof.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802978E8,
 * 0x80297BF4), in the order include/debug.h declares them (address
 * order; COMM_IN_ORDER keeps it). OWNER BY POSITION ONLY (owner ruling:
 * acceptable between seam records): the block lies between
 * src/game/prof.c's profiler tables (ending 0x802978E0) and
 * src/game/landload.c's block (0x80297C00), and this is the only object
 * with text between them; it reads the camera and the cheat switches, and
 * game.c binds most of the pictures. Every gap is the global
 * ladder's (the word at 0x80297914 pads the picture record to 8). The eight
 * bytes at 0x802978E0 in front, which the ladder would have filled with the
 * camera, are not claimed. notes/DATA_HIGH_EXTENTS.md has the extent. */
Cam D_802978E8;
Texture *gTexRestart;
Texture *gTexBubble;
Texture *gTexShadow;
Texture *gTexAiWake;
Texture *gTexBlastRing;
Texture gFadeTex[1];
Texture *gTexGlovePrint;
Actor D_80297940[3];
u32 gCheatsOn;
Texture *gTexAiRipple;


typedef struct Rec {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ u8 pad08[0x14];
} Rec;

typedef struct Ent {
    /* 0x00 */ u8 pad00[0x38];
} Ent;

typedef struct Slot {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 pad04[0x4C];
} Slot;

extern u16 D_80092030[];

/* --- debugControls (debug/free camera) --- */
/* Two adjacent debug-key flags. The guard below reads both as one word; the
 * arms read them individually. A single u32 declaration does NOT reproduce
 * the arms: cc1 emits lui 0xFF / and / beql for (x & 0x00FF0000), never the
 * ROM's lbu at +1. So these are two u8 objects and the guard is a deliberate
 * word read of the pair. */

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFCB0,
 * 0x801EFCC0), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence).
 *
 * UNKNOWN. A word nothing in the ROM references, holding 1. Defined as
 * bytes because the variables behind it depend on them; the type is not
 * known. It is this object's by position: the block begins on the 16-byte
 * boundary after fill, and the next three words are this object's alone. */
u8 D_801EFCB0[4] = { 0, 0, 0, 1 };
/* The platform the debug camera is following (debugControls), the bias
 * texBlur's blur adds to each averaged byte, and the number of the
 * next screenshot ("c:\n64%04d.bmp"). */
Plat *gDebugWarpPlat = NULL;
s32 gBlurBias = 2;
s32 gScreenShotCount = 0;

extern Rec D_801EAA48[];
extern Slot gActBehFlags[];
extern char D_802846F8[];
extern Ent gLevels[];

extern u32 strlen(const char *s);
extern void colourPuffRing(Vec3f *v);
extern void ballHit(void);

extern void cheatCodeDraw(void);
extern s32 sprintf(void *buf, void *fmt, ...);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void debugControls(void);
void takeScreenShot(void);
void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2);
void func_80181FC4(MdlNode *node);
void func_80182018(Actor *actor);

/* The head of this object's .rodata run (rcsid run 34, ROM 0x99D0..0x9BA0): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_801089D0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Per-frame entry point for this object: run the script update, then service
 * the two subsystems, then re-derive the listener position at D_8028FA00 --
 * 100 units straight out along z, pitched by -D_8028F958 and yawed by
 * D_8028F95C, offset from the camera at D_8028F914. Skipped entirely while
 * D_8028FB6C or gWorldFrozen is set. The 100.0f is this function's own pooled
 * literal (D_801089F4 in run 34). */
void func_80180A80(void) {
    Vec3f sp10;

    debugControls();
    pauseMenuUpdate();
    cheatCodeDraw();
    if (gCheatsOn & 0x20) {
        func_8011BCB8();
    }
    if (gCamera.unk1A4 == 0 && gWorldFrozen == 0) {
        sp10.x = 0.0f;
        sp10.y = 0.0f;
        sp10.z = 100.0f;
        vec3RotateAxis(&sp10, &sp10, -gCamEye.rot.x, 0);
        vec3RotateY(&sp10, &sp10, gCamEye.rot.y);
        gCamera.lookAt.pos.x = gCamEye.pos.x + sp10.x;
        gCamera.lookAt.pos.y = gCamEye.pos.y + sp10.y;
        gCamera.lookAt.pos.z = gCamEye.pos.z + sp10.z;
    }
}

/* Debug/free-camera update, called once per frame from func_80180A80. Three
 * things are stacked in it: a "cycle to the next/previous object" selector
 * over the D_802904D4 circular list, two identical camera-follow blocks over
 * the two camera objects (then the eye/target re-base), and a long run of
 * one-line debug-key handlers. Every spelling below that looks odd was
 * measured against the alternative; see the comment at each one. Its
 * literals (the string at 0x801089F8 and the late_rodata run 0x80108A20..
 * 0x80108A9C: 1.0f x2, 10.0 x11, 10.0f, 0.2f, -0.2f, 20.0f, 3.0f x2, 2.0f x2)
 * are emitted by cc1 from the literals in the body, in that order. */
void debugControls(void) {
    Vec3f sp10;
    Plat *p;
    Actor *cam;
    s32 count;
    s32 found;
    s32 mode;
    s32 i;
    f32 t;

    if (*(u32 *)&gPads[4].pressed[10] & 0xFFFF0000) {
        count = 0;
        found = 0;
        for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
            /* Written as a branch; cc1 if-converts it to andi/sltu/addu.
             * "count += (p->unk14 & 0x80) == 0" cannot reach that: see
             * do_store_flag in gcc-2.7.2.3 expr.c, which rewrites any
             * (x & pow2) == 0 used as a value into ((x >> n) ^ 1) & 1. */
            if (!(p->flags & 0x80)) {
                count++;
            }
            if (p == gDebugWarpPlat) {
                found = 1;
            }
        }
        if (count == 0) {
            return;
        }
        /* The loop above leaves p at the list head, which is where the walks
         * below start when the current selection is not in the list. */
        sp10 = gPlayerActor.pos;
        if (gPads[4].pressed[11]) {
            if (found) {
                for (p = gPlatList.sentinel.unk00; p != gDebugWarpPlat; p = p->unk00) {
                    ;
                }
            }
            while (p == &gPlatList.sentinel || (p->flags & 0x80) ||
                   (p == gDebugWarpPlat && count >= 2)) {
                p = p->unk00;
            }
        } else if (gPads[4].pressed[10]) {
            if (found) {
                for (p = gPlatList.sentinel.unk00; p != gDebugWarpPlat; p = p->unk04) {
                    ;
                }
            }
            while (p == &gPlatList.sentinel || (p->flags & 0x80) ||
                   (p == gDebugWarpPlat && count >= 2)) {
                p = p->unk04;
            }
        }
        gDebugWarpPlat = p;
        mode = gPlayerActor.stats->state;
        if (mode == 3 || mode == 14) {
            cam = &gBall;
            gBall.pos = gDebugWarpPlat->act.pos;
            if (gDebugWarpPlat->str != NULL) {
                if (1.0f < gDebugWarpPlat->str->a.y) {
                    t = gDebugWarpPlat->str->a.y;
                } else {
                    t = 1.0f;
                }
                cam->pos.y += cam->radius + gDebugWarpPlat->halfExt.y * gDebugWarpPlat->act.scale.y / t;
            } else {
                gBall.pos.y += gBall.radius + gDebugWarpPlat->halfExt.y;
            }
            cam->prevPos = cam->pos;
            cam->vel = D_801ED3C4;
            cam->vel.y -= gGravity;
            if (!(gDebugWarpPlat->flags & 4)) {
                /* Chained: the first store goes through a pointer, which
                 * wipes cse's memory table, so two statements reload
                 * cam->unkD8. */
                cam->col->plats[0] = cam->col->plats[1] = gDebugWarpPlat;
            }
        }
        cam = &gPlayerActor;
        gPlayerActor.pos = gDebugWarpPlat->act.pos;
        if (gDebugWarpPlat->str != NULL) {
            if (1.0f < gDebugWarpPlat->str->a.y) {
                t = gDebugWarpPlat->str->a.y;
            } else {
                t = 1.0f;
            }
            cam->pos.y += cam->radius + gDebugWarpPlat->halfExt.y * gDebugWarpPlat->act.scale.y / t;
        } else {
            gPlayerActor.pos.y += gPlayerActor.radius + gDebugWarpPlat->halfExt.y;
        }
        cam->prevPos = cam->pos;
        cam->vel = D_801ED3C4;
        cam->vel.y -= gGravity;
        if (!(gDebugWarpPlat->flags & 4)) {
            cam->col->plats[0] = cam->col->plats[1] = gDebugWarpPlat;
        }
        /* Save the previous eye/target, then apply the delta the level moved
         * by. The "previous" copy of each vector lives in the 12 bytes right
         * after it (0x8028F920 / 0x8028FA0C), and the copy MUST be spelled
         * as element [1] of the same object, not as a store to a separately
         * named D_8028F920 / D_8028FA0C:
         *
         * cc1 emits each copy as one movstrsi_internal insn of priority 1,
         * and sched1 places it wherever the ready list empties. What pins it
         * is a memory dependence, and sched.c's memrefs_conflict_p only sees
         * one when both MEMs canonicalise to the SAME symbol (a BLKmode MEM
         * has size 0, so any same-base access conflicts). Written as
         * (&D_8028F914)[1], the copy's store is D_8028F914+12, so it
         * true-depends on every later load of D_8028F914.x/.y/.z and anti-
         * depends on every store: the first copy is forced to the head of
         * the block and the second lands just before the first D_8028FA00
         * load -- exactly the ROM. With a separate destination symbol the
         * copies float into the first FP stall (measured: 852/946).
         *
         * The same spelling also keeps the ROM's symbolic %hi/%lo operands:
         * the copy's destination is the first D_8028F914-based address cse
         * sees, so it rewrites every later access (the copy's source and all
         * six member accesses) as (that pseudo + k) via its related-value
         * table, and combine then folds each of those back to a constant
         * address (read off cc1 -da: x.i.combine). With the source spelled
         * first instead -- a separate D_8028F920 destination -- the source's
         * pseudo is exactly &D_8028F914, .x shares it as a plain register,
         * and the ROM's symbolic .x load becomes 0($reg). */
        (&gCamEye.pos)[1] = gCamEye.pos;
        (&gCamera.lookAt.pos)[1] = gCamera.lookAt.pos;
        gCamEye.pos.x -= sp10.x;
        gCamEye.pos.y -= sp10.y;
        gCamEye.pos.z -= sp10.z;
        gCamera.lookAt.pos.x -= sp10.x;
        gCamera.lookAt.pos.y -= sp10.y;
        gCamera.lookAt.pos.z -= sp10.z;
        gCamEye.pos.x += gPlayerActor.pos.x;
        gCamEye.pos.y += gPlayerActor.pos.y;
        gCamEye.pos.z += gPlayerActor.pos.z;
        gCamera.lookAt.pos.x += gPlayerActor.pos.x;
        gCamera.lookAt.pos.y += gPlayerActor.pos.y;
        gCamera.lookAt.pos.z += gPlayerActor.pos.z;
    }
    if (gPads[4].pressed[4]) {
        D_801EAA48[gSaveSlotIndex].unk00 = D_801EAA48[gSaveSlotIndex].unk04 = -1;
    }
    if (gPads[4].pressed[2]) {
        gProfDisplay = (gProfDisplay + 1) % 3;
    }
    if (gPads[4].down[2]) {
        if (gPads[4].stickX >= 0x10) {
            D_802978E8.unk0C.x += 10.0;
        }
        if (gPads[4].stickX < -0xF) {
            D_802978E8.unk0C.x -= 10.0;
        }
        if (gPads[4].stickY >= 0x10) {
            D_802978E8.unk0C.z += 10.0;
        }
        if (gPads[4].stickY < -0xF) {
            D_802978E8.unk0C.z -= 10.0;
        }
        if (gPads[4].down[1]) {
            D_802978E8.unk0C.y += 10.0;
        }
        if (gPads[4].down[0]) {
            D_802978E8.unk0C.y -= 10.0;
        }
    } else {
        if (gPads[4].stickX > 0) {
            D_802978E8.unk00.x += 10.0;
        }
        if (gPads[4].stickX < 0) {
            D_802978E8.unk00.x -= 10.0;
        }
        if (gPads[4].stickY > 0) {
            D_802978E8.unk00.z -= 10.0;
        }
        if (gPads[4].stickY < 0) {
            D_802978E8.unk00.z += 10.0;
        }
        if (gPads[4].down[1]) {
            D_802978E8.unk00.y += 10.0;
        }
        if (gPads[4].down[0]) {
            D_802978E8.unk00.y -= 10.0;
        }
    }
    D_802978E8.unk0C.x = (D_802978E8.unk0C.x < 10.0f) ? 10.0f : D_802978E8.unk0C.x;
    D_802978E8.unk0C.y = (D_802978E8.unk0C.y < 10.0f) ? 10.0f : D_802978E8.unk0C.y;
    D_802978E8.unk0C.z = (D_802978E8.unk0C.z < 10.0f) ? 10.0f : D_802978E8.unk0C.z;
    if (gPads[4].pressed[6]) {
        musicPlay((gMusicSong - 1) % 61);
    }
    if (gPads[4].down[7]) {
        lightTurnBy(&gLights, 0, 0.0f, 0.2f);
        lightTurnBy(&gLights, 1, 0.0f, 0.2f);
    }
    if (gPads[4].pressed[7]) {
        musicPlay((gMusicSong + 1) % 61);
    }
    if (gPads[4].down[8]) {
        colourPuffRing(&gPlayerActor.pos);
    }
    if (gPads[4].down[9]) {
        lightTurnBy(&gLights, 0, -0.2f, 0.0f);
        lightTurnBy(&gLights, 1, -0.2f, 0.0f);
    }
    if (gCheatsOn & 2) {
        if (gPads[gPadPort].pressed[4] != 0) {
            if (playerHoldsBall() == 0) {
                if (gBall.owner != (Plat *)&gPlayerActor) {
                    nmeReleaseBall();
                    /* Every access here goes through one pointer to the
                     * free camera, including the two 12-byte copies. Same
                     * mechanism as the eye/target block above: with all
                     * addresses (cam + k) the copies conflict with the
                     * scalar loads/stores of unk34.y and unk58 in sched1, so
                     * the first copy stays at the head of the block and the
                     * second after the unk34.y store, as in the ROM; and
                     * cse/combine fold each (cam + k) to a constant (the
                     * constant pointer propagates), so every access
                     * keeps its own symbolic %hi/%lo and each copy gets its
                     * own la. Spelled through the named globals
                     * (D_8029F9AC, D_8029F9B0, D_8029F9D0.., D_8029F9B8) the
                     * symbols differ, sched sees no dependence and the
                     * second copy is hoisted above the D_8029F9B0 store
                     * (87/124); spelling only some of them through the
                     * struct makes cse share one address register between
                     * the two copies. */
                    cam = &gBall;
                    cam->pos = gPlayerActor.pos;
                    cam->pos.y += cam->radius + 20.0f;
                    cam->vel.x = cam->vel.y = cam->vel.z = 0.0f;
                    cam->prevPos = cam->pos;
                    D_801EFCFC = 0;
                    gBall.flags = gActBehFlags[gBallState.kind].unk00;
                }
            }
        }
    }
    if (gPads[4].pressed[5]) {
        if (gPhysicsOn == 0) {
            gPhysicsOn = 1;
            gPlayerActor.beh->accel /= 3.0f;
        } else {
            gPhysicsOn = 0;
            gPlayerActor.beh->accel *= 3.0f;
        }
    }
    cam = (gPlayerActor.stats->state == 3) ? &gBall : &gPlayerActor;
    if (gPads[4].down[0]) {
        if (gPads[4].pressed[1]) {
            if (gDemoMode == 1) {
                /* This store is what makes the cursor `s16 *`: the ROM loads
                 * the constant with `li $v0,-1`, and through a u16 pointer
                 * cc1 gives `li $v0,0xFFFF` (measured, one word). */
                *gDemoCursor = -1;
                gDemoCursor++;
                sprintf(D_802846F8, "c:\\n64\\oddballs\\incbins\\records\\%s.moo",
                        &gLevels[gGameState[0].level]);
                for (i = 0; i < strlen(D_802846F8); i++) {
                    if (D_802846F8[i] == ' ') {
                        D_802846F8[i] = '_';
                    }
                }
                D_801FAA18 = PCopen(D_802846F8, 0);
                /* Same local as the loop counter above. With a second local
                 * the ROM's registers are unreachable: the counter and
                 * loop.c's giv swap $s0/$s1 and the count lands in $a2.
                 * Measured -- see probe_func80180B78_loop.py. */
                i = (u8 *)gDemoCursor - (u8 *)gDemoRecord;
                if (i & 0xF) {
                    /* Must be "+=". Written "i = i + 0x10 - i % 0x10" fold
                     * cancels the i against the one inside the expansion of
                     * %, giving (i/16)*16 + 16 and no subu pair. */
                    i += 0x10 - i % 0x10;
                }
                *(s32 *)gDemoRecord = i;
                PCwrite(D_801FAA18, gDemoRecord, i);
                PCclose(D_801FAA18);
                jfree(&gDemoRecord);
                gDemoMode = 0;
            }
            gGameState[0].mode = 1;
            gPalAnimTexCount = 0;
            levelQuit();
            return;
        }
    }
    if (gPads[4].down[12]) {
        cam->vel.y += 2.0f;
        if (cam == &gPlayerActor) {
            gPlayerActor.stats->state = 1;
        }
    }
    if (gPads[4].down[13]) {
        cam->vel.y -= 2.0f;
    }
    if (gPads[4].pressed[3]) {
        ballHit();
    }
}

void texBlur(u8 *buf, u32 count, u32 stride) {
    u32 i;
    u32 j;
    u32 k;
    u32 size;
    u32 last;

    k = 0;
    for (i = 0; i < count; i++) {
        size = count * stride;
        last = size - 1;
        for (j = 0; j < count; j++, k++) {
            buf[k] = ((u32)(buf[(k + 1) % size] + buf[(k + last) % size] +
                            buf[(k + stride) % size] +
                            buf[(k - stride + size) % size]) >> 2) +
                     gBlurBias;
        }
    }
}

/* Screen-shot dump: writes the 320x240 framebuffer at D_80092030 to
 * c:\n64NNNN.bmp on the development host as a 24-bit BMP, bottom row first.
 * The function owns its rodata (0x80108AA0..0x80108B44 of run 34): cc1 emits
 * the header's initialiser image first, 0x36 bytes padded to 0x38 by the next
 * string's alignment, then the seven strings in order of use. `fb` is
 * initialised ahead of `hdr` because the ROM loads the framebuffer address
 * between the header copy's alignment test and the copy itself (0x80181B68);
 * with `hdr` first the load lands after the whole copy. */
void takeScreenShot(void) {
    char name[16];
    u8 line[320 * 4];
    u16 *fb = D_80092030;
    u8 hdr[0x36] = {
        'B', 'M',               /* bfType */
        0x36, 0x84, 0x03, 0x00, /* bfSize: 0x38436 = 0x36 + 320 * 240 * 3 */
        0x00, 0x00, 0x00, 0x00, /* bfReserved1, bfReserved2 */
        0x36, 0x00, 0x00, 0x00, /* bfOffBits */
        0x28, 0x00, 0x00, 0x00, /* biSize */
        0x40, 0x01, 0x00, 0x00, /* biWidth: 320 */
        0xF0, 0x00, 0x00, 0x00, /* biHeight: 240 */
        0x01, 0x00,             /* biPlanes */
        0x18, 0x00,             /* biBitCount: 24 */
        0x00, 0x00, 0x00, 0x00, /* biCompression */
        0x00, 0x84, 0x03, 0x00  /* biSizeImage: 0x38400 */
    };
    s32 fd;
    s32 x;
    s32 y;
    s32 i;
    u16 c;
    s32 t;

    stopDrawing("scchot");
    gGfxFreeze = 1;
    debugPrint(sprintf(gDebugBuf, "==================\n"));
    debugPrint(sprintf(gDebugBuf, "Taking screen shot\n"));
    sprintf(name, "c:\\n64%04d.bmp", gScreenShotCount++);
    fd = PCopen(name, 0);
    if (fd == -1) {
        startDrawing("scsho");
        debugPrint(sprintf(gDebugBuf, "FILEERROR:could not open file:\n"));
        return;
    }
    PCwrite(fd, hdr, 0x36);
    y = 239;
    while (y >= 0) {
        for (x = 0, i = 0; x < 320; x++) {
            c = fb[y * 320 + x];
            t = (c >> 1) << 3;
            line[i] = t;
            i++;
            t = (c >> 6) << 3;
            line[i] = t;
            i++;
            t = (c >> 11) << 3;
            line[i] = t;
            i++;
        }
        y--;
        PCwrite(fd, line, 0x3C0);
    }
    PCclose(fd);
    gGfxFreeze = 0;
    startDrawing("bum");
}

/* func_80181DC8 -- per-channel colour curve on three u8s passed by pointer
 * (ROM 0x80181DC8..0x80181FC0, 127 words, leaf, no frame). Channels 1 and 3
 * darken (t / (k*(1 - t/255) + 1)), channel 2 brightens
 * (t + k*(1 - t/255)*t); each result is clamped to 255.0f and written back.
 *
 * WHAT CLOSED IT (103/127 -> 127/127). The 24-word residual of the old
 * candidate (notes/nearmiss/func_80181DC8_103of127.c) was FP register numbers
 * only: the ROM keeps the `1/255 -> product -> 1.0f-product` chain in $f6 in
 * all three channels, and channel 2's input float in $f2 where 1 and 3 use
 * $f4. Two source facts produce exactly that, and both are VALUES-LIVING-
 * ACROSS-BLOCKS (allocation-class) effects, not arithmetic spellings:
 *
 *  1. ONE f32 `x` SHARED BY ALL THREE CHANNELS, built up in three statements
 *     `x = 1.0f/255.0f; x = fN * x; x = 1.0f - x;`. Because `x` is a user
 *     variable set in three different basic blocks it is a GLOBAL pseudo
 *     (local-alloc reg_qty == -1). Consequences, in order:
 *       - the 1/255 literal is loaded straight into `x` (lwc1 $f6 at
 *         0x80181DD0/E74/F10) instead of into its own constant pseudo;
 *       - at the sub.s (0x80181DE8/E90/F2C) local-alloc's combine_regs cannot
 *         tie the dying `1.0f` pseudo to the output, because the output is not
 *         a fresh local (reg_qty != -2) -- so `1.0f` stays its own short-lived
 *         local quantity and takes $f0 (lwc1 $f0 at 0x80181DE4/E8C/F28), which
 *         is what the ROM has;
 *       - global-alloc then gives `x` the first FP register free across ALL
 *         its three live ranges; those overlap locals in $f0 (the 1.0f), the
 *         input float ($f4 / $f2) and the pooled double ($f2:$f3 / $f4:$f5),
 *         so the first free one is $f6.
 *     MEASURED ALTERNATES: `x = fN * (1.0f/255.0f); x = 1.0f - x;` (shared x,
 *     two statements) 121/127 -- the literal becomes its own local pseudo and
 *     lands in $f0 (mul.s $f6,$f4,$f0); per-channel x0/x1/x2 112/127 -- each x
 *     is a block local again, the sub.s ties and the chain falls back to
 *     $f0/$f2; no `x` at all (the old single expression) 103/127.
 *     `x *= fN;` and `x = x * fN;` are byte-identical to `x = fN * x;` (127).
 *
 *  2. A DISTINCT f32 INPUT PER CHANNEL (f0, f1, f2), separate from the shared
 *     result `t`. gcc 2.7 does no live-range splitting, so a single input
 *     pseudo would get a single hard register; the ROM's input sits in $f4
 *     (mtc1 at 0x80181DD4, 0x80181F18) but in $f2 in channel 2 (mtc1 $v0,$f2 at
 *     0x80181E7C) -- only a block-local quantity per channel, allocated against
 *     that block's own neighbours, can do that. `t` on the other hand spans
 *     each clamp branch, is global, and is $f4 in all three channels (the
 *     cvt.s.d $f4 at 0x80181E20/EBC/F64), so it stays ONE shared variable.
 *     MEASURED: one shared input `f` for all channels 68/127; per-channel inputs
 *     without the `x` change of point 1, 115/127.
 *
 * The rest of the shape is unchanged from the old candidate and was already
 * exact: all three u8s are read before any is written (lbu at 0x80181DC8,
 * and 0x80181E28/E2C scheduled into channel 1's clamp -- the writes may alias
 * the reads, so this read-all/compute/write-all order is forced); the u8
 * locals are QImode pseudos (channels 2/3 re-extend them, `andi ..,0xFF` at
 * 0x80181E78/F14, while channel 1 folds the zero-extend into its lbu); the
 * literals are plain decimals because the ROM pool is assembler-pooled from
 * li.s/li.d (4-mod-8 doubles, undeduplicated repeats: see
 * notes/nearmiss/README_func_80181DC8.md); the `+ 1.0` and the 0.086/0.04/
 * 0.06 are doubles, so each channel computes in double and converts back
 * (cvt.s.d at 0x80181E20/EBC/F64); the three 2147483648.0f pool entries are
 * gcc's own float->unsigned guard for the `r = t` style u8 stores
 * (0x80181E38..E6C etc.), not source constants. The clamps are `if`
 * statements (bc1tl/bc1f at 0x80181E30/EC8/F70); a ternary scored 19/127. */
void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 r;
    u8 g;
    u8 b;
    f32 t;  /* result, global: $f4 in every channel (see point 2 above) */
    f32 f0; /* per-channel input floats, block locals: $f4 / $f2 / $f4 */
    f32 f1;
    f32 f2;
    f32 x;  /* shared 1-t/255 chain, global: $f6 (see point 1 above) */

    /* 0x80181DC8 lbu; the other two lbu's (0x80181E28/E2C) are hoisted by
     * sched into channel 1's compare/branch window. */
    r = *arg0;
    g = *arg1;
    b = *arg2;

    /* Channel 1: darken by 0.086. */
    f0 = r;                        /* 0x80181DD4 mtc1 $v0,$f4; DD8 cvt.s.w */
    x = 1.0f / 255.0f;             /* 0x80181DCC/DD0 lwc1 $f6 (pool B44) */
    x = f0 * x;                    /* 0x80181DDC mul.s $f6,$f4,$f6 */
    x = 1.0f - x;                  /* 0x80181DE4 lwc1 $f0 1.0f; DE8 sub.s $f6,$f0,$f6 */
    t = f0 / (x * 0.086 + 1.0);    /* DF8 cvt.d.s; DFC mul.d; E0C add.d; E10 cvt.d.s $f4; E14 div.d; E20 cvt.s.d */
    if (t > 255.0f) {              /* 0x80181E24 c.lt.s; E30 bc1tl */
        t = 255.0f;                /* 0x80181E34 mov.s (likely-slot) */
    }
    r = t;                         /* 0x80181E38..E6C float->unsigned, result in $v1, kept in $t1 (ECC) */

    /* Channel 2: brighten by 0.04. */
    f1 = g;                        /* 0x80181E78 andi; E7C mtc1 $v0,$f2; E80 cvt.s.w */
    x = 1.0f / 255.0f;             /* 0x80181E74 lwc1 $f6 (pool B64) */
    x = f1 * x;                    /* 0x80181E84 mul.s $f6,$f2,$f6 */
    x = 1.0f - x;                  /* 0x80181E8C lwc1 $f0; E90 sub.s $f6,$f0,$f6 */
    t = x * 0.04 * f1 + f1;        /* EA0 cvt.d.s; EA4 mul.d; EA8 cvt.d.s $f2,$f2; EAC mul.d; EB0 add.d; EBC cvt.s.d */
    if (t > 255.0f) {              /* 0x80181EC0 c.lt.s; EC8 bc1f */
        t = 255.0f;                /* 0x80181ED0 mov.s */
    }
    g = t;                         /* 0x80181ED4..F08, kept in $a3 (F74) */

    /* Channel 3: darken by 0.06. */
    f2 = b;                        /* 0x80181F14 andi; F18 mtc1 $v0,$f4; F1C cvt.s.w */
    x = 1.0f / 255.0f;             /* 0x80181F10 lwc1 $f6 (pool B7C) */
    x = f2 * x;                    /* 0x80181F20 mul.s $f6,$f4,$f6 */
    x = 1.0f - x;                  /* 0x80181F28 lwc1 $f0; F2C sub.s $f6,$f0,$f6 */
    t = f2 / (x * 0.06 + 1.0);     /* F3C cvt.d.s; F40 mul.d; F50 add.d; F54 cvt.d.s $f4; F58 div.d; F64 cvt.s.d */
    if (t > 255.0f) {              /* 0x80181F68 c.lt.s; F70 bc1f */
        t = 255.0f;                /* 0x80181F78 mov.s */
    }
    b = t;                         /* 0x80181F7C..FB0, result in $v1 */

    *arg0 = r;                     /* 0x80181FA0 / FB4 sb $t1 (duplicated into both conversion paths) */
    *arg1 = g;                     /* 0x80181FB8 sb $a3 */
    *arg2 = b;                     /* 0x80181FC0 sb $v1 in jr's delay slot */
}

/* `inline`: func_80182018 below holds one expansion of this (the flag set
 * and the two tests, 0x80182040 on, with the recursion still by `jal`).
 * It was written out by hand there; as the call it is, the object is also
 * the same bytes at -O3 with the keyword deleted, which the hand-written
 * copy was not (-O3 expanded each of its two calls once more). */
inline void func_80181FC4(MdlNode *node) {
    node->flags.h.h32 |= 2;
    if (node->child != NULL) {
        func_80181FC4(node->child);
    }
    if (node->next != NULL) {
        func_80181FC4(node->next);
    }
}

void func_80182018(Actor *actor) {
    actorUnlink(actor);
    if (actor->model != NULL) {
        func_80181FC4(actor->model->root);
    }
    actorLink(actor);
}
