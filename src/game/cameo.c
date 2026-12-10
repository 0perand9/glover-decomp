/*
 * cameo.c -- cameos: the scripted sequences a level file declares.
 *
 * The level parser (landload.c) links each "Cameo" record into gCameos
 * (cameoLink); cameoStart arms one, and every frame cameoUpdateAll runs the
 * armed ones: cameoUpdate starts the instructions ("CameoInst") whose
 * trigger is met and cameoRunInst carries each out by its opcode (CameoOp).
 * Also here: the two attract levels' starts and frames, setPresent /
 * presentUpdate (LEVEL_PRESENT) and setFlythru / flythruUpdate
 * (LEVEL_FLYTHRU).
 *
 * Records: CameoList gCameos (Seq nodes, CameoInst steps).
 * Entry points: cameoListInit, cameoLink, cameoStart, cameoUpdateAll,
 * setPresent, setFlythru, presentUpdate, flythruUpdate.
 *
 * How it was carved and matched: notes/matching/cameo.md.
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "collide.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "worldobj.h"

/* The head of this object's .rodata run (notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

extern struct ScreenSpr D_801F92F8;
/* Two text tables: a line per language at 0x801EAB30, and a three-line
 * message at 0x801EAB3C (gMsgPause, src/game/game.c, follows it). */
extern char *gMsgPressStart[];
extern char *gMsgNoController[];
extern void *D_801ED62C;
extern void *D_801ED630;
extern void *D_801ED634;

/* This object's .data: one word, used by game.c and landload.c, not here.
 * Ownership is by position only (owner ruling 2026-12-09, second set;
 * notes/matching/cameo.md). */
Hit *gCamColSphs = 0;

/* This object's .bss, in the order include/cameo.h declares it (the .bss
 * rule): the camera's followed pointers as a camera step found them, the
 * two camera spheres main.c and landload.c use, the position a camera step
 * moves, and the cameo list. */
Vec3f *gCameoSavedCamFollow;
Vec3f *gCameoSavedCamFollowVel;
Hit gCamColSphEye;
Hit gCamColSphLook;
Vec3f gCameoCamPos;
CameoList gCameos;

#define ABS(x) ((x) > 0 ? (x) : -(x))
/* A vector copied through two addresses (cameoRunInst's attach step needs
 * it: notes/matching/cameo.md). */
#define VCOPY(d, s) { *(d) = *(s); }

f32 sinf(f32 x);
f32 cosf(f32 x);
f32 sqrtf(f32 x);
f32 findFloor(Vec3f *pos, struct ObjPlane **arg1, void **arg2, struct ActCol *col);

void powerUpStart(s16 arg0, s32 arg1);
void pclBurst(Vec3f *pos, s32 arg1, s32 arg2);
void screenObjAdd(struct ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

static void cameoUpdate(Seq *seq);
static void cameoRunInst(Seq *seq, CameoInst *step);

void cameoListInit(void) {
    gCameos.head.next = gCameos.head.prev = &gCameos.head;
    gCameos.count = 0;
}

/* Links a parsed cameo onto the list. The count is a member of the list's
 * record (owner ruling 2026-12-01, notes/matching/cameo.md). */
void cameoLink(Seq *seq) {
    if (seq->next == NULL) {
        seq->next = &gCameos.head;
        seq->prev = gCameos.head.prev;
        seq->prev->next = seq;
        seq->next->prev = seq;
        gCameos.count++;
    }
}

/* Arms the list's cameo number `index` and resets its steps, starting those
 * whose trigger is -1. Not on the hub when coming back from the cave or the
 * assault course. */
void cameoStart(s32 index) {
    Seq *seq;
    s32 i;

    if (gGameState[0].level == LEVEL_HUB_1 && (gGameState[0].prevLevel == LEVEL_CAVE || gGameState[0].prevLevel == LEVEL_ASSAULT_COURSE)) {
        return;
    }
    if (gControlMode == 0) {
        lookViewExit();
    }
    seq = gCameos.head.next;
    for (i = 0; i < index; i++) {
        seq = seq->next;
    }
    seq->frame = 1;
    for (i = 0; i < seq->count; i++) {
        seq->insts[i]->frame = 0;
        if (seq->insts[i]->trigger == -1) {
            seq->insts[i]->frame = 1;
        }
    }
}

/* Each frame: runs every armed cameo; gGameState[0].cameoActive says whether
 * any is running. */
void cameoUpdateAll(void) {
    Seq *seq;
    s32 running;

    running = 0;
    for (seq = gCameos.head.next; seq != &gCameos.head; seq = seq->next) {
        if (seq->frame != 0) {
            cameoUpdate(seq);
            running++;
        }
    }
    if (running != 0) {
        gGameState[0].cameoActive = 1;
    } else {
        gGameState[0].cameoActive = 0;
    }
}

/* One frame of a cameo: runs its started steps; a step that finishes starts
 * the steps it triggers (another step done, or the cameo's frame as -frame);
 * the cameo stops when nothing ran. */
static void cameoUpdate(Seq *seq) {
    s32 i;
    s32 j;
    s32 trigger;
    s32 running;

    running = 0;
    for (i = 0; i < seq->count; i++) {
        seq->insts[i]->done = 0;
        if (seq->insts[i]->frame != 0) {
            cameoRunInst(seq, seq->insts[i]);
            if (seq->insts[i]->done == 0) {
                running++;
            } else if (gGameState[0].level != LEVEL_SPACE_BOSS_2) {
                for (j = 0; j < seq->count; j++) {
                    trigger = seq->insts[j]->trigger;
                    if ((trigger < -1 && trigger == -seq->frame) || (trigger >= 0 && seq->insts[trigger]->done != 0)) {
                        seq->insts[j]->frame = 1;
                        running++;
                    }
                }
            }
        }
    }
    for (j = 0; j < seq->count; j++) {
        trigger = seq->insts[j]->trigger;
        if ((trigger < -1 && trigger == -seq->frame) || (trigger >= 0 && seq->insts[trigger]->done != 0)) {
            seq->insts[j]->frame = 1;
            running++;
        }
    }
    if (running == 0) {
        seq->frame = 0;
    } else {
        seq->frame++;
        playerLockInput(2);
    }
}

/* Runs one started step of a cameo, by its opcode (CameoOp). `target` says
 * who it acts on: 0 the player, n enemy n - 1; -1 the step's own position
 * (CAMERA) or the eye (MOVE, TURN); -2 the camera's target; -4..-7 the set
 * pieces of MOVE (-6 starts the warp). Then the bookkeeping every step
 * shares: a step is done when its frame reaches its length, or when its
 * length is below -1 and names a step that is done; a length of -1 leaves
 * that to the opcode. What the ROM decided: notes/matching/cameo.md. */
static void cameoRunInst(Seq *seq, CameoInst *step) {
    Vec3f d;
    void *floorObj;
    Actor *actor;
    Vec3f *pos;
    Pcl *pcl;
    s32 i;
    f32 dist;

    switch (step->op) {
    case CAMEO_OP_LIGHTNING:
        gWeather.unk0F = step->arg.s.unk00 + randInt(step->arg.s.unk02);
        sfxPlay(0xF8, 200, 0x80, 0x80);
        break;
    case CAMEO_OP_ANIMATE:
        if (step->target == 0) {
            actor = &gPlayerActor;
            gPlayer.stateLock = 2;
        } else {
            actor = &gNmes[step->target - 1].actor;
        }
        if (step->frame == 1) {
            actor->anim->loop = 0;
            animPlay(actor, step->arg.s.unk00, step->arg.s.unk02, 0, step->speed);
            if (step->length == 0) {
                step->done = 1;
            }
        } else if (step->length == -1) {
            if (actor->anim->ended != 0) {
                step->done = 1;
            }
        }
        break;
    case CAMEO_OP_CAMERA:
        gCamera.unk1B4 = 0;
        switch (step->target) {
        case -1:
            gCameoSavedCamFollow = gCamera.follow;
            gCameoSavedCamFollowVel = gCamera.lead;
            gCamera.follow = &step->arg.v;
            gCamera.lead = &gVec3Zero;
            break;
        case 0:
            gCamera.follow = &gPlayerActor.pos;
            gCamera.lead = &gPlayerActor.vel;
            break;
        default:
            gCamera.follow = &gNmes[step->target - 1].actor.pos;
            gCamera.lead = &gNmes[step->target - 1].actor.vel;
            if (step->arg.f != 0.0f) {
                gCamera.lookAt.pos = *gCamera.follow;
            }
            break;
        }
        break;
    case CAMEO_OP_TURN:
        if (step->target == -1) {
            d.x = sinf(gCamEye.rot.y - 1.570796327) * step->arg.f;
            d.y = 0.0f;
            d.z = cosf(gCamEye.rot.y - 1.570796327) * step->arg.f;
            gCamEye.vel.x += d.x;
            gCamEye.vel.y += d.y;
            gCamEye.vel.z += d.z;
        } else {
            if (step->target == 0) {
                actor = &gPlayerActor;
            } else {
                actor = &gNmes[step->target - 1].actor;
            }
            if (step->arg.f >= 0.0f) {
                actor->targetRot.y = step->arg.f;
            } else {
                actor->targetRot.x = -step->arg.f;
            }
            if (step->length == -1) {
                if (actor->rot.y == actor->targetRot.y) {
                    step->done = 1;
                }
            }
        }
        break;
    case CAMEO_OP_FLAG_ENEMY:
        gNmes[step->target - 1].ai.flags |= 0x100;
        break;
    case CAMEO_OP_MOVE:
        switch (step->target) {
        case -7:
            pos = &gNmes[1].actor.pos;
            pclSpawn(0xF, &step->arg.v, &gVec3Zero, 0, 0);
            pclBurst(&step->arg.v, 5, 0x13);
            for (i = 0; i < 10; i++) {
                d.x = randInt(11) - 5;
                d.z = randInt(11) - 5;
                d.y = randInt(6) + 3;
                pcl = pclSpawn(0x10, &step->arg.v, &d, 0, 0);
                if (pcl != NULL) {
                    pcl->act.timer = 5;
                    pcl->act.beh->damping = 0.6f;
                    pcl->act.damping = 0.6f;
                }
            }
            break;
        case -6:
            gWarpTimer = 1;
            gGameState[0].exitObj = NULL;
            return;
        case -5:
            gNmes[(s32)step->arg.f - 1].actor.flags &= ~0x11;
            gPlayer.unk3C0.owner = &gNmes[(s32)step->arg.f - 1].actor;
            gNmes[(s32)step->arg.f - 1].actor.anim->frame = 184.0f;
            gNmes[(s32)step->arg.f - 1].actor.anim->speed = 0.0f;
            gNmes[(s32)step->arg.f - 1].actor.anim->seg = 5;
            pos = &gPlayer.unk3C0.pos;
            break;
        case -4:
            gNmes[(s32)step->arg.f - 1].actor.flags |= 0x11;
            gPlayer.unk3C0.owner = &gPlayerActor;
            pos = &gPlayer.unk3C0.pos;
            pclBurst(pos, 5, 0x13);
            break;
        case -2:
            gCamera.unk1B4 = 0;
            if (step->frame == 1) {
                gCameoCamPos = *gCamera.follow;
                gCamera.lead = &gVec3Zero;
                gCamera.follow = &gCameoCamPos;
            }
            pos = &gCameoCamPos;
            break;
        case -1:
            pos = &gCamEye.pos;
            gCamera.unk1A4 = 2;
            break;
        case 0:
            pos = &gPlayerActor.pos;
            break;
        default:
            pos = &gNmes[step->target - 1].actor.pos;
            break;
        }
        if (ABS(step->arg.v.x - 0.1) > 0.05) {
            d.x = step->arg.v.x - pos->x;
            d.y = step->arg.v.y - pos->y;
            d.z = step->arg.v.z - pos->z;
        } else {
            d.x = d.z = 0.0f;
            d.y = step->arg.v.y - pos->y;
        }
        dist = VEC_LEN(&d);
        if (dist <= step->speed) {
            if (ABS(step->arg.v.x - 0.1) > 0.05) {
                *pos = step->arg.v;
            } else {
                pos->y = step->arg.v.y;
            }
            if (step->length == -1) {
                step->done = 1;
                if (step->target == -1) {
                    gCamera.unk1A4 = 1;
                }
            }
        } else {
            vec3AccScaled(pos, &d, step->speed / dist);
        }
        if (step->target == -2) {
            vecXZCopy(&gCamera.lookAt.pos, &gCameoCamPos);
            gCamera.lookAt.pos.y = gCamera.unk0EC = gCamera.follow->y + gCamera.unk0E8;
            if (gGameState[0].level == LEVEL_SPACE_BOSS_2) {
                gCamera.lookAt.pos = gCameoCamPos;
            }
        }
        camFaceLookAt();
        if (step->target > 0) {
            actor = &gNmes[step->target - 1].actor;
            if (actor->flags & 0x100) {
                actor->shadow->groundDist = findFloor(&actor->pos, &actor->shadow->ground, &floorObj, actor->col);
            }
        }
        break;
    case CAMEO_OP_ATTACH:
        if (step->arg.s.unk00 == 0) {
            actor = &gPlayerActor;
        } else {
            actor = &gNmes[step->arg.s.unk00 - 1].actor;
        }
        switch (step->target) {
        case -2:
            if (step->frame == 1) {
                gCameoCamPos = *gCamera.follow;
                gCamera.lead = &gVec3Zero;
                gCamera.follow = &gCameoCamPos;
            }
            pos = &gCameoCamPos;
            break;
        case -1:
            pos = &gCamEye.pos;
            gCamera.unk1A4 = 2;
            break;
        case 0:
            pos = &gPlayerActor.pos;
            gPlayerActor.owner = actor;
            gPlayer.unk502 = 0;
            break;
        default:
            pos = &gNmes[step->target - 1].actor.pos;
            gNmes[step->target - 1].actor.owner = actor;
            break;
        }
        VCOPY(pos, &actor->col->spheres[step->arg.s.unk02].unk00);
        break;
    }
    if (step->frame == step->length || (step->length < -1 && seq->insts[-step->length]->done != 0)) {
        step->done = 1;
        if (step->op == CAMEO_OP_CAMERA) {
            if (step->target == -1) {
                gCamera.follow = gCameoSavedCamFollow;
                gCamera.lead = gCameoSavedCamFollowVel;
            }
            gCamera.unk1B4 = 1;
        } else if (step->op == CAMEO_OP_MOVE && step->target == -1) {
            gCamera.unk1A4 = 1;
        } else if (step->op == CAMEO_OP_MOVE && step->target == -2) {
            gCamera.unk1B4 = 1;
        } else if (step->op == CAMEO_OP_ATTACH) {
        } else if (step->op == CAMEO_OP_FLAG_ENEMY) {
            gNmes[step->target - 1].ai.flags &= ~0x100;
        }
    }
    if (step->length != 0) {
        step->frame++;
    } else {
        step->frame = 0;
    }
    if (step->done != 0) {
        step->frame = 0;
    }
}

/* A front-end state: starts LEVEL_PRESENT in the scratch save slot 6, as a
 * demo playback ("setpresent"). */
s32 setPresent(void) {
    stopDrawing("setpresent");
    textSetFont(0);
    gGameState[0].exitFlags = 0;
    D_80201004 = 0;
    gModeFrames = 0;
    initLevelSystems();
    gSaveSlotIndex = 6;
    gameInitNew();
    gDemoMode = 2;
    stNewLevel(LEVEL_PRESENT);
    musicPlay(0x3B);
    screenFadeIn();
    gPauseBlocked = 1;
    gCamera.unk1B4 = 0;
    return 1;
}

/* LEVEL_PRESENT's frame (levelCodeUpdate): in the player's states 0x13 and
 * 0x14 the ball appears at the player and is powered up; frame 100 starts
 * power-up 7, frame 199 moves the player under the eye. */
void presentUpdate(void) {
    gCamera.unk1B4 = 0;
    if (gPlayerActor.stats != NULL) {
        if (gPlayerActor.stats->state == 0x13 && gPlayer.stateFrames == 8) {
            D_801EFCFC = 0;
            gBall.pos.x = gPlayerActor.pos.x;
            gBall.pos.y = gPlayerActor.pos.y - 0.5;
            gBall.pos.z = gPlayerActor.pos.z;
            gBall.flags |= 0x19;
            playerSetState(0x14);
            pclBurst(&gPlayerActor.pos, 6, 0x13);
            pclBurst(&gBall.pos, 8, 0x15);
        } else if (gPlayerActor.stats->state == 0x14 && gPlayer.stateFrames == 10) {
            powerUpStart(-1, -1);
            gBall.col->spheres[0].unk1C = 15.0f;
        }
    }
    if (gModeFrames == 199) {
        vecXZCopy(&gPlayerActor.pos, &gCamEye.pos);
    } else if (gModeFrames == 100) {
        powerUpStart(7, -1);
        gBall.col->spheres[0].unk1C = 15.0f;
    }
}

/* Starts LEVEL_FLYTHRU, the attract fly-through, with the title bitmap and
 * "PRESS START" (or the no-controller message) ("setflythru"). */
void setFlythru(void) {
    stopDrawing("setflythru");
    textSetFont(0);
    gGameState[0].exitFlags = 0;
    D_80201004 = 0;
    gModeFrames = 0;
    initLevelSystems();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    gSaveSlotIndex = 6;
    stNewLevel(LEVEL_FLYTHRU);
    screenObjAdd(&D_801F92F8, "glover.bmp", 0xA5, 0x28, 2, 0);
    if (gPad0Present == 1) {
        D_801ED62C = textPrint(0xA0, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, gMsgPressStart[gGameState[0].language], 1);
    } else {
        D_801ED62C = textPrint(0xA0, 0x96, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, gMsgNoController[0], 1);
        if (D_80000300 == 0) {
            D_801ED630 = textPrint(0xA0, 0xB4, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, gMsgNoController[1], 1);
            D_801ED634 = textPrint(0xA0, 0xD2, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, gMsgNoController[2], 1);
        }
    }
    screenFadeIn();
    gPauseBlocked = 1;
}

/* LEVEL_FLYTHRU's frame (levelCodeUpdate): holds enemy 0 between 20 and 40
 * above its floor, and leaves to the front end on a press or at frame
 * 0x929. */
void flythruUpdate(void) {
    gCamera.follow = &gNmes[0].actor.pos;
    if (gNmes[0].actor.shadow->groundDist < 20.0f && gNmes[0].actor.shadow->groundDist != -1.0f) {
        gNmes[0].actor.vel.y += 0.75;
    }
    if (gNmes[0].actor.shadow->groundDist > 40.0f) {
        gNmes[0].actor.vel.y -= 0.2;
    }
    if (gPad0Present != 0) {
        if ((padABStartPressed(gPadPort) != 0 && gGameState[0].starFade == 0 && gGameState[0].fade == 0) || gModeFrames == 0x929) {
            sfxPlay(0x3B, 100, 0x80, 0xBE);
            D_801EE8E4.x /= 2.0f;
            D_801EE8E4.z /= 2.0f;
            levelExitRequest(EXIT_QUIT, 1, 1);
        }
    }
}
