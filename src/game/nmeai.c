/*
 * nmeai.c -- the enemy instruction layer: NMEInitInstruction and the
 * NMEADD* wrappers read an enemy's three programs (normal, conditional,
 * attack) out of the level stream; nmeRunAi runs one enemy's frame: the pause,
 * the conditional program (nmeCheckConditionals, nmeConditionsMet), the
 * current instruction (nmeExecInstruction, opcodes NME_OP_*), then the routine
 * of the enemy's type. Twelve of those routines are here, the rest in
 * nmetype.c.
 *
 * Records: Instr, NmeAi (include/nmeai.h). Entry points: nmeAddNormal,
 * nmeAddConditional, nmeAddAttack (the level loader), nmeSetStep, nmeRunAi
 * (nme.c's nmeUpdate), nmeExecInstruction, nmeEndAttack.
 *
 * Object 6 of main1f's fourteen (notes/MAIN1F_CARVE.md): vram
 * 0x80197360-0x8019A990, rcsid run 42, -O2. The matching notes that stood in
 * this file's comments are in notes/matching/nmeai.md.
 */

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
#include "jalloc.h"
#include "landload.h"
#include "main.h"
#include "maths.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "wind.h"
#include "worldobj.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* This object's .bss: the steps nmeExecInstruction has chained this frame
 * (nmeRunAi clears it). A word aligns to 4 as a global or a static. */
static s32 sNmeChainedSteps;
extern s32    sprintf(void *buf, void *fmt, ...);
static s32 nmeConditionsMet(Nme *o, Instr *in);
void quatTurnToward(Quat *a, Quat *b, f32 c, Quat *d);
f32 sqrtf(f32 x);

/* The per-kind enemy routines nmeRunAi dispatches to: the ones below it
 * in this file, then src/game/nmetype.c's. */
static void nmeUpdateMallet(Nme *o);
static void nmeUpdateYoofow(Nme *o);
static void nmeUpdateMike(Nme *o);
static void nmeUpdateChester(Actor *a);
static void nmeUpdateThrice(Nme *o);
static void nmeUpdateKeg(Nme *o);
static void nmeUpdateDennis(Nme *o);
static void nmeUpdateBugle(Nme *o);
static void nmeUpdateGeneralw(Nme *o);
static void nmeUpdateLionfish(Actor *a);
static void nmeUpdateWilly(Nme *o);

/* The head of this object's .rodata run (rcsid run 42): the unreferenced
 * "$Revision:" pair, written as the two #ident lines it came from; it must
 * stay ahead of everything that emits rodata. The run is owned by this file,
 * so constants are plain C literals (notes/MAIN1F_CARVE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* landload.c's typed readers, over the extern landRead: they cannot come
 * from landload.h, which landload.c includes ahead of landRead's body. */
static inline void landReadS16(s16 *dst, u8 **pp) {
    landRead(dst, pp, sizeof(s16));
}

static inline void landReadS32(s32 *dst, u8 **pp) {
    landRead(dst, pp, sizeof(s32));
}

static inline void landReadU32(u32 *dst, u8 **pp) {
    landRead(dst, pp, sizeof(u32));
}

static inline void landReadF32(f32 *dst, u8 **pp) {
    landRead(dst, pp, sizeof(f32));
}

static inline void landReadVec3f(Vec3f *dst, u8 **pp) {
    landRead(dst, pp, sizeof(Vec3f));
}

/* Reads one instruction from the level stream into a new "Instruct" record at
 * *dest: the opcode and duration, then the operands the opcode takes, then
 * the five common fields (written in every arm: the ROM's merged tails).
 * `name` is never written and is printed anyway: the original's bug, kept
 * (notes/matching/nmeai.md). */
static void NMEInitInstruction(void *stream, Instr **dest) {
    char name[0x100];
    s16 op;
    s16 duration;

    landReadS16(&op, stream);
    landReadS16(&duration, stream);
    *dest = jalloc(sizeof(Instr), 1, "Instruct");
    (*dest)->duration = duration;
    (*dest)->op = op;
    if (op == NME_OP_MOVE_TO || op == NME_OP_MOVE_DIR || op == NME_OP_MOVE_TO_XZ || op == NME_OP_TURN_TOWARD ||
        op == NME_OP_FOLLOW_PLAYER || op == NME_OP_ORBIT) {
        landReadVec3f(&(*dest)->unk04.v, stream);
        landReadF32(&(*dest)->unk1C.f, stream);
        landReadF32(&(*dest)->condMin, stream);
        landReadF32(&(*dest)->condMax, stream);
        landReadU32(&(*dest)->flags, stream);
        landReadS16(&(*dest)->cond, stream);
    } else if (op == NME_OP_WANDER) {
        landReadVec3f(&(*dest)->unk04.box.pos, stream);
        landReadVec3f(&(*dest)->unk04.box.size, stream);
        landRead(&(*dest)->unk1C, stream, 4);
        landReadF32(&(*dest)->condMin, stream);
        landReadF32(&(*dest)->condMax, stream);
        landReadU32(&(*dest)->flags, stream);
        landReadS16(&(*dest)->cond, stream);
    } else if (op == NME_OP_ANIM_DUST || op == NME_OP_ACTION || op == NME_OP_ACTION_NOWAIT || op == NME_OP_PLAY_ANIM ||
               op == NME_OP_FLEE_PLAYER || op == NME_OP_START_ATTACK || op == NME_OP_SET_COOLDOWN ||
               op == NME_OP_END_ATTACK || op == NME_OP_GOTO || op == NME_OP_NOP || op == NME_OP_LOOP ||
               op == NME_OP_SET_LOOP || op == NME_OP_KILL) {
        landReadS32(&(*dest)->unk04.i, stream);
        landReadS32(&(*dest)->unk1C.i, stream);
        landReadF32(&(*dest)->condMin, stream);
        landReadF32(&(*dest)->condMax, stream);
        landReadU32(&(*dest)->flags, stream);
        landReadS16(&(*dest)->cond, stream);
    } else if (op == NME_OP_FACE_PLAYER || op == NME_OP_CHARGE) {
        landRead(&(*dest)->unk04, stream, 4);
        landRead(&(*dest)->unk1C, stream, 4);
        landReadF32(&(*dest)->condMin, stream);
        landReadF32(&(*dest)->condMax, stream);
        landReadU32(&(*dest)->flags, stream);
        landReadS16(&(*dest)->cond, stream);
    } else if (op == NME_OP_GRAB || op == NME_OP_THROW || op == NME_OP_JUMP) {
        landReadVec3f(&(*dest)->unk04.v, stream);
        landReadS32(&(*dest)->unk1C.i, stream);
        landReadF32(&(*dest)->condMin, stream);
        landReadF32(&(*dest)->condMax, stream);
        landReadU32(&(*dest)->flags, stream);
        landReadS16(&(*dest)->cond, stream);
    } else {
        debugPrint(sprintf(gDebugBuf, "NMEInitInstruction:error, unrecognised instruction %s\n", name));
    }
}

/* NMEADDNORMAL: appends one instruction to the last enemy's normal program
 * (30 at most). The message string is written in all three wrappers; cc1
 * emits one copy. */
void nmeAddNormal(void *stream) {
    NmeAi *slot = &gNmes[gNmeCount - 1].ai;
    NMEInitInstruction(stream, &slot->normal[slot->numNormal]);
    if (++slot->numNormal >= 0x1F) {
        debugPrint(sprintf(gDebugBuf, "Error: too many instructions\n"));
        debugCrash((s32)"NMEADDNORMAL");
    }
}

/* NMEADDCONDITIONAL -- identical shape, table at +0xC4, count at +0x168,
 * capacity 0xB. */
void nmeAddConditional(void *stream) {
    NmeAi *slot = &gNmes[gNmeCount - 1].ai;
    NMEInitInstruction(stream, &slot->conditional[slot->numConditional]);
    if (++slot->numConditional >= 0xB) {
        debugPrint(sprintf(gDebugBuf, "Error: too many instructions\n"));
        debugCrash((s32)"NMEADDCONDITIONAL");
    }
}

/* NMEADDATTACK -- table at +0xEC, count at +0x16A, capacity 0x1F. */
void nmeAddAttack(void *stream) {
    NmeAi *slot = &gNmes[gNmeCount - 1].ai;
    NMEInitInstruction(stream, &slot->attack[slot->numAttack]);
    if (++slot->numAttack >= 0x1F) {
        debugPrint(sprintf(gDebugBuf, "Error: too many instructions\n"));
        debugCrash((s32)"NMEADDATTACK");
    }
}

/* Makes step i of the running program current: unless noSkip, skips forward
 * past steps whose condition fails; copies the instruction into ai.instr and
 * starts its timer. Non-static __inline: nmeCheckConditionals and
 * nmeExecInstruction open-code it. `i` is an s16 parameter and `ai` a
 * variable because the open-coded copies need them (notes/matching/nmeai.md). */
__inline void nmeSetStep(Nme *o, s16 i, s32 noSkip) {
    NmeAi *ai = &o->ai;
    if (o->ai.instr.op == NME_OP_ORBIT) {
        o->actor.targetRot.x = 0.0f;
    }
    if (noSkip == 0) {
        while (nmeConditionsMet(o, ai->program[i]) == 0) {
            i++;
        }
    }
    ai->step = i;
    ai->instr = *ai->program[i];
    ai->stepTime = 0;
    ai->stepLeft = ai->instr.duration;
}

/* One frame of the current instruction: the attack clock, the bob, flags
 * 0x100000/0x200000/0x400000 facing the player, the ball or the nearer, then
 * the opcode. `done` says the instruction is over and `next` is the step to
 * run then; a positive duration counts down (flag 0x8000 restarts it while
 * its condition holds). A finished step hands over (out of the conditional
 * program first) and the next is run at once, up to four deep a frame
 * (sNmeChainedSteps). The three pointers, the declaration order and the
 * "over" block written in every arm are the ROM's (notes/matching/nmeai.md). */
void nmeExecInstruction(Nme *o) {
    s32 done = 0;
    u8 step = o->ai.step;
    u8 next;
    NmeAi *ai = &o->ai;
    Instr *in = &ai->instr;
    Vec3f d;

    if (o->ai.attackTime != 0) {
        o->ai.attackTime++;
    }
    if (o->ai.bobPeriod != 0) {
        o->actor.vel.y += sineWave(o->ai.bobPeriod, 0.0f, gModeFrames) * o->ai.bobAmp;
    }
    if (o->ai.instr.flags & INSTR_FLAG_FACE_GLOVER) {
        d.x = gPlayerActor.pos.x - o->actor.pos.x;
        d.y = gPlayerActor.pos.y - o->actor.pos.y;
        d.z = gPlayerActor.pos.z - o->actor.pos.z;
        o->actor.targetRot.y = angleWrap(atan2Table(d.x, d.z));
    }
    if (o->ai.instr.flags & INSTR_FLAG_FACE_BALL) {
        d.x = gBall.pos.x - o->actor.pos.x;
        d.y = gBall.pos.y - o->actor.pos.y;
        d.z = gBall.pos.z - o->actor.pos.z;
        o->actor.targetRot.y = angleWrap(atan2Table(d.x, d.z));
    }
    if (o->ai.instr.flags & INSTR_FLAG_FACE_NEARER) {
        if (vec3DistSq(&gPlayerActor.pos, &o->actor.pos) <
            vec3DistSq(&gBall.pos, &o->actor.pos)) {
            d.x = gPlayerActor.pos.x - o->actor.pos.x;
            d.y = gPlayerActor.pos.y - o->actor.pos.y;
            d.z = gPlayerActor.pos.z - o->actor.pos.z;
        } else {
            d.x = gBall.pos.x - o->actor.pos.x;
            d.y = gBall.pos.y - o->actor.pos.y;
            d.z = gBall.pos.z - o->actor.pos.z;
        }
        o->actor.targetRot.y = angleWrap(atan2Table(d.x, d.z));
    }
    switch (in->op) {
    case NME_OP_MOVE_DIR:
        vec3AddScaled(&d, &o->actor.pos, &in->unk04.v, 10.0f);
        if (nmeTurnToward(o, &d) == 1 || (in->flags & 0x1000)) {
            nmeMoveTo(o, &d, 0.0f, in->flags);
        }
        break;
    case NME_OP_MOVE_TO:
        if (nmeMoveTo(o, &in->unk04.v, in->unk1C.f, in->flags) == 1) {
            next = ai->step + 1;
            done = 1;
            if (!(in->flags & 0x4000)) {
                animPlay(&o->actor, 0xE, 0, 0, 0.0f);
            }
        }
        break;
    case NME_OP_MOVE_TO_XZ:
        if (ai->stepTime == 0) {
            if (in->flags & 0x40000) {
                animPlay(&o->actor, 0xD, 0, 0, 0.0f);
                animPlay(&o->actor, 9, 1, 1, 0.0f);
            } else if (!(in->flags & 0x4000)) {
                animPlay(&o->actor, 0xD, 0, 0, 0.0f);
                animPlay(&o->actor, 0xF, 1, 1, 0.0f);
            }
        }
        if ((in->flags & 0x80000) && o->actor.anim->seg == 0xD) {
            break;
        }
        if (nmeMoveToXZ(o, &in->unk04.v, in->unk1C.f, in->flags) == 1) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_TURN_TOWARD:
        if (nmeTurnToward(o, &in->unk04.v) == 1) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_WANDER:
        nmeWander(o);
        break;
    case NME_OP_ANIM_DUST:
        nmeAnimDust(o);
        if (ai->stepLeft < 0 && o->actor.anim->ended != 0) {
            if (o->actor.anim->ended == 6 || !(in->unk04.i & 4)) {
                next = ai->step + 1;
                done = 1;
            }
        }
        break;
    case NME_OP_KILL:
        nmeKill(o);
        return;
    case NME_OP_ACTION:
        nmeTypeAction(o);
        if (ai->stepLeft == -1 && o->actor.anim->ended != 0) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_PLAY_ANIM:
        if (ai->stepTime == 0) {
            if (ai->instr.flags & 4) {
                animClearQueue(&o->actor);
            }
            if (ai->instr.unk04.i >= 0) {
                if (ai->instr.flags & 2) {
                    o->actor.anim->loop = 0;
                }
                animPlay(&o->actor, in->unk04.i + 10, ai->instr.flags & 1, (ai->instr.flags >> 1) & 1,
                              0.0f);
            } else {
                if (ai->instr.flags & 2) {
                    o->actor.anim->loop = 0;
                }
                animPlay(&o->actor, in->unk1C.i, ai->instr.flags & 1, (ai->instr.flags >> 1) & 1,
                              0.0f);
            }
        }
        if (ai->stepLeft < 0 && o->actor.anim->ended != 0 &&
            o->actor.anim->ended == o->actor.anim->seg + 1) {
            if (in->unk04.i < 0) {
                if (o->actor.anim->seg == in->unk1C.i) {
                    next = ai->step + 1;
                    done = 1;
                }
            } else if (o->actor.anim->seg == in->unk04.i + 10) {
                next = ai->step + 1;
                done = 1;
            }
        }
        break;
    case NME_OP_ACTION_NOWAIT:
        nmeTypeAction(o);
        next = ai->step + 1;
        done = 1;
        break;
    case NME_OP_FACE_PLAYER:
        if (nmeFacePlayer(o, ai->instr.flags) == 1 && ai->stepLeft < 0) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_FOLLOW_PLAYER:
        if (nmeFollowPlayer(o) == 1) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_GRAB:
        nmeGrab(o, &in->unk04.v, in->unk1C.i, in->flags);
        next = ai->step + 1;
        done = 1;
        break;
    case NME_OP_THROW:
        if (ai->stepTime == 0) {
            if (in->flags & INSTR_FLAG_AT_BALL) {
                if (gBall.owner == &o->actor) {
                    ballRelease(5);
                }
                vec3RotateY(&d, &in->unk04.v, o->actor.rot.y);
                d.x *= 0.5;
                d.z *= 0.5;
                gBall.vel = d;
            }
            if (in->flags & INSTR_FLAG_AT_GLOVER) {
                if (gPlayerActor.owner == &o->actor) {
                    playerRelease(5);
                }
                vec3RotateY(&d, &in->unk04.v, o->actor.rot.y);
                gPlayerActor.vel = d;
                gPlayerActor.flags |= 0x1002000;
                gPlayerActor.targetRot.x = 1.570796327f;
            }
        }
        if (ai->stepLeft != -1 || o->actor.anim->ended != 0) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_FLEE_PLAYER:
        nmeFleePlayer(o);
        break;
    case NME_OP_ORBIT:
        nmeOrbit(o);
        break;
    case NME_OP_JUMP:
        nmeJump(o);
        if (ai->stepTime >= 0xB) {
            if (o->actor.anim->seg == 8 && o->actor.anim->ended != 0) {
                next = ai->step + 1;
                done = 1;
            } else if (o->actor.stats->waterState != WATER_OUT || o->actor.col->onGround != 0) {
                if (!(in->unk1C.i & 0x4000)) {
                    animPlay(&o->actor, 8, 0, 0, 0.0f);
                } else {
                    next = ai->step + 1;
                    done = 1;
                }
            }
        }
        break;
    case NME_OP_START_ATTACK:
        nmeStartAttack(o);
        done = 1;
        next = 0;
        break;
    case NME_OP_END_ATTACK:
        if (ai->stepTime == 0 && !(in->flags & 0x4000)) {
            animPlay(&o->actor, 3, 0, in->unk1C.i & 0xFF, 0.0f);
        }
        if (ai->stepLeft == 0 || (ai->stepLeft < 0 && o->actor.anim->ended != 0)) {
            nmeEndAttack(o);
            next = ai->step;
            done = 1;
        }
        break;
    case NME_OP_SET_COOLDOWN:
        next = ai->step + 1;
        done = 1;
        ai->cooldown = in->unk04.i;
        break;
    case NME_OP_CHARGE:
        nmeCharge(o);
        break;
    case NME_OP_GOTO:
        next = in->unk04.i;
        done = 1;
        break;
    case NME_OP_LOOP:
        if (ai->loopCount != 0) {
            done = 1;
            ai->loopCount--;
            next = in->unk04.i;
        } else {
            done = 1;
            next = step + 1;
        }
        break;
    case NME_OP_SET_LOOP:
        done = 1;
        next = step + 1;
        ai->loopCount = in->unk04.i;
        break;
    case NME_OP_NOP:
        break;
    }
    ai->stepTime++;
    if (ai->cooldown > 0) {
        ai->cooldown--;
    } else if (ai->cooldown < 0) {
        ai->cooldown++;
    }
    if (ai->stepLeft > 0 && !done) {
        ai->stepLeft--;
        if (ai->stepLeft == 0) {
            if (!(in->flags & INSTR_FLAG_REPEAT) || nmeConditionsMet(o, in) == 0) {
                done = 1;
                next = step + 1;
                if (in->op == NME_OP_END_ATTACK) {
                    nmeEndAttack(o);
                    next = ai->step;
                }
            } else {
                o->ai.stepLeft = ai->instr.duration;
            }
        }
    }
    if (done == 1) {
        if (ai->inConditional == 1) {
            ai->step = ai->returnStep;
            ai->program = ai->normal;
            ai->inConditional = 0;
            if (in->op != NME_OP_GOTO) {
                next = ai->step;
            }
        }
        nmeSetStep(o, next, 0);
        if (sNmeChainedSteps < 4) {
            sNmeChainedSteps++;
            nmeExecInstruction(o);
        }
    }
}

void nmeEndAttack(Nme *o) {
    o->ai.attackTime = 0;
    o->ai.program = o->ai.normal;
    o->ai.cooldown = o->ai.instr.unk04.i;
    o->ai.step = o->ai.returnStep;
}

/* NMECONDITIONSMET: whether an instruction may run. Refusals first (opcode 15
 * while the cooldown runs, a grab of what it already holds, a follow out of
 * its bounds, ...), then the condition Instr.cond: distances to the ball, the
 * player or the nearer within [condMin, condMax), facing tests, frame
 * periods, holders, the box, chance. Case 8 falls into case 9; the cases are
 * in the ROM's order (notes/matching/nmeai.md). */
static s32 nmeConditionsMet(Nme *o, Instr *in) {
    Actor *a = &o->actor;
    Actor *near;
    f32 dBall;
    f32 dPlayer;
    f32 dNear;
    f32 hBall;
    f32 hPlayer;
    f32 hNear;
    f32 t;

    if (o->actor.kind == NME_ROBES && in->op == NME_OP_START_ATTACK &&
        (gBallState.kind == BALL_KIND_CBALL || gBallState.extraSphereFrames != 0)) {
        return 0;
    }
    if (in->op == NME_OP_GRAB && gBallState.holder == o && (in->flags & INSTR_FLAG_AT_BALL)) {
        return 0;
    }
    if (in->op == NME_OP_GRAB && gPlayer.ridden == &o->actor && (in->flags & INSTR_FLAG_AT_GLOVER)) {
        return 0;
    }
    if (in->op == NME_OP_START_ATTACK && o->ai.cooldown > 0) {
        return 0;
    }
    dBall = vec3Dist(&gBall.pos, &a->pos);
    dPlayer = vec3Dist(&gPlayerActor.pos, &a->pos);
    near = (dBall < dPlayer) ? &gBall : &gPlayerActor;
    dNear = MIN(dBall, dPlayer);
    hBall = vecXZDist(&gBall.pos, &a->pos);
    hPlayer = vecXZDist(&gPlayerActor.pos, &a->pos);
    hNear = MIN(hBall, hPlayer);
    if (in->op == NME_OP_FOLLOW_PLAYER && o->ai.bounds.size.x > 0.0f) {
        if ((in->flags & INSTR_FLAG_AT_GLOVER) && !boxContains(&o->ai.bounds, &gPlayerActor.pos)) {
            return 0;
        }
        if ((in->flags & INSTR_FLAG_AT_BALL) && !boxContains(&o->ai.bounds, &gBall.pos)) {
            return 0;
        }
        if ((in->flags & INSTR_FLAG_AT_NEARER) && !boxContains(&o->ai.bounds, &near->pos)) {
            return 0;
        }
    }
    if (in->flags & 0x10000) {
        if (o->actor.anim->segs[o->actor.anim->seg].first + o->actor.anim->speed * 2 <
            o->actor.anim->frame) {
            return 0;
        }
    }
    switch (in->cond) {
    case NME_COND_GLOVER_NEAR:
        if (gPlayer.ridden == NULL && gPlayer.deathTimer == 0 && in->condMin <= dPlayer && dPlayer < in->condMax) {
            return 1;
        }
        break;
    case NME_COND_GLOVER_NEAR_XZ:
        if (gPlayer.ridden == NULL && gPlayer.deathTimer == 0 && in->condMin <= hPlayer && hPlayer < in->condMax) {
            return 1;
        }
        break;
    case NME_COND_BALL_NEAR:
        if (gBallState.holder == NULL && gBallState.lostTimer == 0 && in->condMin <= dBall && dBall < in->condMax) {
            return 1;
        }
        break;
    case NME_COND_BALL_NEAR_XZ:
        if (gBallState.holder == NULL && gBallState.lostTimer == 0 && in->condMin <= hBall && hBall < in->condMax) {
            return 1;
        }
        break;
    case NME_COND_NEARER_NEAR:
        if ((near == &gPlayerActor && gPlayer.ridden != &o->actor && gPlayer.deathTimer == 0) ||
            (near == &gBall && gBallState.holder != o && gBallState.lostTimer == 0)) {
            if (in->condMin <= dNear && dNear < in->condMax) {
                return 1;
            }
        }
        break;
    case NME_COND_NEARER_NEAR_XZ:
        if ((near == &gPlayerActor && gPlayer.ridden != &o->actor && gPlayer.deathTimer == 0) ||
            (near == &gBall && gBallState.holder != o && gBallState.lostTimer == 0)) {
            if (in->condMin <= hNear && hNear < in->condMax) {
                return 1;
            }
        }
        break;
    case NME_COND_FACES_BALL:
        if (actorFacesActor(a, &gBall, in->condMin) == 1) {
            return 1;
        }
        break;
    case NME_COND_FACES_GLOVER:
        if (actorFacesActor(a, &gPlayerActor, in->condMin) == 1) {
            return 1;
        }
        break;
    case NME_COND_ALWAYS:
        return 1;
    case NME_COND_NOT_FACING_EVERY:
        if (actorFacesActor(a, near, in->condMin) == 1) {
            return 0;
        }
    case NME_COND_EVERY:
        t = gModeFrames % (s32)in->condMin;
        if (t < 0.01) {
            return 1;
        }
        break;
    case NME_COND_PITCH_EVERY:
        if (a->rot.x > in->condMin && a->rot.x < in->condMax) {
            if (gModeFrames % in->unk04.i == 0) {
                return 1;
            }
        }
        break;
    case NME_COND_PLAYER_HAS_BALL:
        return playerHoldsBall();
    case NME_COND_PLAYER_NO_BALL:
        return playerHoldsBall() == 0;
    case NME_COND_HOLDS_BALL:
        return &o->actor == gBall.owner;
    case NME_COND_NOT_HOLDS_BALL:
        return &o->actor != gBall.owner;
    case NME_COND_HOLDS_GLOVER:
        return &o->actor == gPlayerActor.owner;
    case NME_COND_NOT_HOLDS_GLOVER:
        return &o->actor != gPlayerActor.owner;
    case NME_COND_BALL_AT_ZERO:
        if (dBall == 0.0f) {
            return 1;
        }
        break;
    case NME_COND_GLOVER_AT_ZERO:
        if (dPlayer == 0.0f) {
            return 1;
        }
        break;
    case NME_COND_OUT_OF_BOUNDS:
        if (!boxContains(&o->ai.bounds, &o->actor.pos)) {
            return 1;
        }
        break;
    case NME_COND_CHANCE:
        t = randInt(1000);
        if (t <= in->condMin) {
            return 1;
        }
        break;
    default:
        debugCrash((s32)"NMECONDITIONSMET");
    case NME_COND_NEVER:
        break;
    }
    return 0;
}

/* Tries the conditional program: the first entry that is not running and
 * whose condition holds either fires a one-off reaction (flag 0x800, by
 * opcode) or takes over as the running program. Returns 1 when one took over
 * (notes/matching/nmeai.md). */
static s32 nmeCheckConditionals(Nme *o) {
    NmeAi *ai = &o->ai;
    s16 i;
    s32 r;

    for (i = 0; i < ai->numConditional; i++) {
        if (ai->program[ai->step] != ai->conditional[i]) {
            r = nmeConditionsMet(o, ai->conditional[i]);
            if (r == 1) {
                if (ai->conditional[i]->flags & INSTR_FLAG_IN_PLACE) {
                    switch (ai->conditional[i]->op) {
                    case NME_OP_ACTION:
                        nmeTypeAction(o);
                        break;
                    case NME_OP_ACTION_NOWAIT:
                        nmeTypeAction(o);
                        break;
                    case NME_OP_FACE_PLAYER:
                        nmeFacePlayer(o, ai->conditional[i]->flags);
                        break;
                    }
                } else {
                    if (ai->inConditional == 0) {
                        ai->returnStep = ai->step;
                    }
                    ai->inConditional = r;
                    ai->program = ai->conditional;
                    ai->step = i;
                    nmeSetStep(o, i, 1);
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* One enemy's AI frame (from nmeUpdate): nothing without a program; the
 * pause; the conditionals (unless attacking or cooling down) and
 * nmeExecInstruction; then, for a live enemy, the routine of its type. The
 * cases are in the ROM's block order. */
void nmeRunAi(Nme *o) {
    if (o->ai.numNormal != 0) {
        if (o->ai.pause > 0) {
            o->ai.pause--;
        } else if (o->ai.pause < 0) {
            if (o->actor.anim->ended != 0) {
                o->ai.pause = 0;
            }
        } else {
            sNmeChainedSteps = 0;
            if (o->ai.attackTime == 0 && o->ai.cooldown >= 0) {
                nmeCheckConditionals(o);
            }
            nmeExecInstruction(o);
        }
        if (o->actor.liveState == 1) {
            switch (o->actor.kind) {
        case NME_HUBCHICKEN:
            nmeUpdateHubChicken(o);
            break;
        case NME_BAT:
            nmeUpdateBat(o);
            break;
        case NME_EVILGLOVE:
            nmeUpdateEvilGlove(o);
            break;
        case NME_REGGIE:
            nmeUpdateReggie(o);
            break;
        case NME_SPANK:
            nmeUpdateSpank(o);
            break;
        case NME_BABYSPK:
            nmeUpdateBabySpk(o);
            break;
        case NME_WILLY:
            nmeUpdateWilly(o);
            break;
        case NME_JOFF:
            nmeUpdateJoff(o);
            break;
        case NME_CANCER:
            nmeUpdateCancer(o);
            break;
        case NME_KIRK:
            nmeUpdateKirk(o);
            break;
        case NME_ROBOT:
            nmeUpdateRobot(o);
            break;
        case NME_EVILROBOT:
            nmeUpdateEvilRobot(o);
            break;
        case NME_FUMBLE:
            nmeUpdateFumble(o);
            break;
        case NME_TRACEY:
            nmeUpdateTracey(o);
            break;
        case NME_KLOSET:
            nmeUpdateKloset(o);
            break;
        case NME_BOVVA:
            nmeUpdateBovva(o);
            break;
        case NME_FROG:
            nmeUpdateFrog(o);
            break;
        case NME_CHUCK:
            nmeUpdateChuck(o);
            break;
        case NME_RAPTOR:
            nmeUpdateRaptor(o);
            break;
        case NME_OPEC:
            nmeUpdateOpec(o);
            break;
        case NME_SUCKER:
            nmeUpdateSucker(o);
            break;
        case NME_CYMON:
            nmeUpdateCymon(o);
            break;
        case NME_YOOFOW:
            nmeUpdateYoofow(o);
            break;
        case NME_LIONFISH:
            nmeUpdateLionfish(&o->actor);
            break;
        case NME_ROBES:
            nmeUpdateRobes(o);
            break;
        case NME_GENERALW:
            nmeUpdateGeneralw(o);
            break;
        case NME_BUGLE:
            nmeUpdateBugle(o);
            break;
        case NME_DENNIS:
            nmeUpdateDennis(o);
            break;
        case NME_KEG:
            nmeUpdateKeg(o);
            break;
        case NME_SWISH:
            nmeUpdateSwish(o);
            break;
        case NME_CRUMPET:
            nmeUpdateCrumpet(o);
            break;
        case NME_CANNON:
            nmeUpdateCannon(o);
            break;
        case NME_SAMTEX:
            nmeUpdateSamtex(o);
            break;
        case NME_THRICE:
            nmeUpdateThrice(o);
            break;
        case NME_MALCOM:
            nmeUpdateMalcom(o);
            break;
        case NME_CHOPSTIK:
            nmeUpdateChopstik(o);
            break;
        case NME_CHESTER:
            nmeUpdateChester(&o->actor);
            break;
        case NME_MIKE:
            nmeUpdateMike(o);
            break;
        case NME_MALLET:
            nmeUpdateMallet(o);
            break;
            }
        }
    }
}

/* NME_MALLET: a positional sound while it walks (NME_OP_MOVE_TO_XZ), released
 * otherwise, and a one-shot as the animation passes frame 88. The second
 * opcode test re-reads the opcode, as the ROM does. */
static void nmeUpdateMallet(Nme *o) {
    if (o->ai.instr.op == NME_OP_MOVE_TO_XZ && o->ai.stepTime == 8) {
        sfxSlotStart(&o->sfx[0], 6, 0x3C, &o->actor.pos, 0x80);
    }
    if (o->ai.instr.op != NME_OP_MOVE_TO_XZ && o->sfx[0].handle != 0) {
        sfxSlotStop(&o->sfx[0]);
    }
    if (nmeAnimPassed(88.0f, &o->actor)) {
        sfxPlayAt(7, &o->actor.pos, 0x64, 0x64);
    }
}

/* NME_YOOFOW: in clip 0 after frame 25 of the step, every tenth frame a sound
 * and bullet kind 8 thrown upwards harder as the step goes on. */
static void nmeUpdateYoofow(Nme *o) {
    Bullet *b;

    if (o->actor.anim->seg == 0 && o->ai.stepTime >= 0x1A && gModeFrames % 10 == 0) {
        sfxPlayAt(0x54, &o->actor.pos, 0x3C, 0x80);
        b = bulletFire(&o->actor, 8, 0);
        b->act.vel.y += (f32)((f32)(o->ai.stepTime - 0x19) / 2.5);
    }
}

/* NME_MIKE: steered by its animation clips (15 and 6 walk, 10 brakes, 5 holds
 * its heading); landing raises dust, a tremor and a thud; footsteps in clips
 * 15 and 5. `a` is a variable because the ROM copies the pointer for one
 * statement. */
static void nmeUpdateMike(Nme *o) {
    Actor *a = &o->actor;

    if (o->actor.anim->seg == 0xF && o->actor.anim->loop == 0) {
        actorAccelForward(&o->actor, o->actor.beh->accel, o->actor.beh->moveSpeed);
    }
    if (o->actor.anim->seg == 6) {
        actorAccelForward(&o->actor, o->actor.beh->accel * 2, o->actor.beh->moveSpeed);
    }
    if (o->actor.anim->seg == 0xA) {
        o->actor.vel.x *= 0.5;
        o->actor.vel.z *= 0.5;
    } else if (o->actor.anim->seg == 5) {
        a->targetRot.y = a->rot.y;
    }
    if (o->actor.col->onGround == 1 && o->actor.col->wasOnGround == 0) {
        pclRingScaled(&o->actor.pos, 3, 0.0f, 2.0f);
        quakeStartAt(&o->actor.pos, 6, 2000.0f, 500.0f, 1, 2);
        sfxPlayAt(0x36, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 0xF) {
        if (animAtFrame(&o->actor, 42.0f)) {
            sfxPlayAt(0x34, &o->actor.pos, 0x64, 0x80);
        }
        if (animAtFrame(&o->actor, 60.0f)) {
            sfxPlayAt(0x35, &o->actor.pos, 0x64, 0x80);
        }
    }
    if (o->actor.anim->seg == 5) {
        if (animAtFrame(&o->actor, 25.0f)) {
            sfxPlayAt(0x34, &o->actor.pos, 0x32, 0x80);
        }
        if (animAtFrame(&o->actor, 35.0f)) {
            sfxPlayAt(0x35, &o->actor.pos, 0x32, 0x80);
        }
    }
}

/* NME_CHESTER: a jumper. Flags above bit 16 are rebuilt every frame; sounds
 * on take-off, the footfalls of clip 15, the jump and the landing, which also
 * raises dust. The parameter and the Nme pointer are two variables, as the
 * ROM keeps both (notes/matching/nmeai.md). */
static void nmeUpdateChester(Actor *a) {
    Nme *o = (Nme *)a;

    a->flags &= 0x1FFFF;
    if (a->col->onGround == 0) {
        a->flags |= ACTOR_FLAG_HURTS_PLAYER | ACTOR_FLAG_HITS_BALL;
    }
    if (a->anim->seg == 0xC) {
        a->flags |= ACTOR_FLAG_HURTS_PLAYER | ACTOR_FLAG_HITS_BALL;
    } else if (a->anim->seg == 6 && o->ai.stepTime == 2) {
        sfxPlayAt(0x4D, &o->actor.pos, 0x64, 0x3C);
    } else if (a->anim->seg == 0xF) {
        if (nmeAnimPassed(127.0f, &o->actor) || nmeAnimPassed(133.0f, &o->actor) ||
            nmeAnimPassed(139.0f, &o->actor) || nmeAnimPassed(145.0f, &o->actor) ||
            nmeAnimPassed(151.0f, &o->actor) || nmeAnimPassed(157.0f, &o->actor)) {
            sfxPlayAt(0x4C, &o->actor.pos, 0x32, 0x80);
        }
    }
    if (o->ai.instr.op == NME_OP_JUMP) {
        if (o->ai.stepTime == 2) {
            sfxPlayAt(0x76, &o->actor.pos, 0x32, 0x80);
        }
        a->targetRot.x += 0.08;
    }
    if (a->col->onGround != 0) {
        a->targetRot.x = 0.0f;
        if (a->col->wasOnGround == 0) {
            if (o->actor.anim->seg == 8) {
                sfxPlayAt(0x4B, &o->actor.pos, 0x64, 0x80);
            }
            pclRingScaled(&a->pos, 3, 0.0f, 2.0f);
            a->rot.x -= 1.0f;
        }
    }
}

/* NME_THRICE: sounds on frames 18 and 27 of NME_OP_ANIM_DUST; under
 * NME_OP_PLAY_ANIM it fires on frame 54 (operand 0) or 9 (operand 1): dust,
 * two thrown particles, a tremor, a sound and nmeSpawnRing. */
static void nmeUpdateThrice(Nme *o) {
    NmeAi *ai = &o->ai;
    s32 fire = 0;
    Vec3f pos;
    Vec3f vel;

    if (o->ai.instr.op == NME_OP_ANIM_DUST && (o->ai.stepTime == 0x12 || o->ai.stepTime == 0x1B)) {
        sfxPlayAt(0x33, &o->actor.pos, 0x64, 0x80);
    }
    if (ai->instr.op == NME_OP_PLAY_ANIM && ai->instr.unk04.i == 0 && ai->stepTime == 0x36) {
        fire = 1;
    }
    if (ai->instr.op == NME_OP_PLAY_ANIM && ai->instr.unk04.i == 1 && ai->stepTime == 9) {
        fire = 1;
    }
    if (fire) {
        pos = o->actor.col->spheres[1].unk00;
        pos.y -= o->actor.col->spheres[1].unk18 - 2.0f;
        pclRingScaled(&pos, 6, 0.0f, 0.5f);
        vel.x = 5.0f;
        vel.y = randInt(5) + 10;
        vel.z = 0.0f;
        vec3RotateY(&vel, &vel, randInt(6));
        pclSpawn(PCL_PLAT, &pos, &vel, 0, 0);
        vel.x = 5.0f;
        vel.y = randInt(5) + 10;
        vel.z = 0.0f;
        vec3RotateY(&vel, &vel, randInt(6));
        pclSpawn(PCL_PLAT, &pos, &vel, 0, 0);
        quakeStartAt(&o->actor.pos, 6, 800.0f, 600.0f, 1, 0xA);
        sfxPlayAt(0x32, &o->actor.pos, 0x64, 0x80);
        nmeSpawnRing(&pos, 0xA, 0.0f, 0.2f);
    }
}

/* NME_KEG: one-shots in clips 5 and 10, a rolling sound while it touches the
 * ground, and under NME_OP_PLAY_ANIM with operand 1 it rolls, its animation
 * speed following its speed, until nmeKill after 200 frames. */
static void nmeUpdateKeg(Nme *o) {
    if (o->actor.anim->seg == 5 && nmeAnimPassed(157.0f, &o->actor)) {
        sfxPlayAt(0x49, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 0xA && nmeAnimPassed(191.0f, &o->actor)) {
        sfxPlayAt(0x49, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 0xB && o->sfx[0].handle == 0) {
        sfxSlotStart(&o->sfx[0], 0x4A, 0x64, &o->actor.pos, 0x80);
    }
    if (o->sfx[0].level != 0) {
        if (o->sfx[0].handle != 0) {
            if (o->actor.col->onGround == 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        } else if (o->actor.col->onGround != 0) {
            sfxSlotStart(&o->sfx[0], 0x4A, 0x64, &o->actor.pos, 0x80);
        }
    }
    if (o->ai.instr.op == NME_OP_PLAY_ANIM && o->ai.instr.unk04.i == 1) {
        actorAccelForward(&o->actor, 0.85f, o->actor.beh->maxSpeed);
        o->actor.anim->speed = sqrtf(o->actor.vel.x * o->actor.vel.x +
                                      o->actor.vel.y * o->actor.vel.y +
                                      o->actor.vel.z * o->actor.vel.z) * 0.3;
        if (o->ai.stepTime >= 0xC9) {
            nmeKill(o);
        }
    }
}

/* NME_DENNIS: landing (faster than 5 down: a thud and dust) squashes it along
 * its velocity; it carries flag 0x01000000 while Glover stands on it. */
static void nmeUpdateDennis(Nme *o) {
    Vec3f dir;
    f64 speed;

    if (o->actor.col->onGround == 1 && o->actor.col->wasOnGround == 0) {
        if (o->actor.prevVel.y < -5.0f) {
            sfxPlayAt(0x14, &o->actor.pos, 0x64, 0x80);
        }
        animPlay(&o->actor, 5, 1, 0, 0.0f);
        if (o->actor.prevVel.y < -5.0f) {
            pclRingScaled(&o->actor.pos, 4, 0.0f, 2.0f);
        }
        dir = o->actor.vel;
        vec3Normalize(&dir);
        speed = o->actor.vel.y * 0.1;
        actorSquash(&o->actor, &dir, (speed > 0.0) ? speed : -speed, o->actor.beh->squashMax);
    }
    if (gPlayerActor.owner == &o->actor) {
        o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
    } else {
        o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
    }
}

/* NME_BUGLE: a hovering enemy the ball can ride. While attacking (steps 1 to
 * 4) it aims at the ball and pushes it along the line between them, with a
 * looping sound; otherwise its spin axis wanders and a slow ball on it is
 * rolled round. The ball's members are spelled off gBall, as the ROM forms
 * them. */
static void nmeUpdateBugle(Nme *o) {
    Vec3f d;
    Quat q;
    Quat axis;
    f32 t;

    if ((gModeFrames & 0x3F) == 0x3F && randInt(0x14) < 5) {
        sfxPlayAt(0x19, &o->actor.pos, 0x64, 0x80);
    }
    if (gBall.owner == &o->actor && gBallState.kind == BALL_KIND_BOWLING) {
        o->actor.vel.y -= gGravity / 3.0f;
    }
    if (o->ai.attackTime != 0) {
        if (o->ai.step >= 2 && o->ai.step <= 3) {
            if (o->sfx[0].handle == 0) {
                sfxSlotStart(&o->sfx[0], 0x1A, 0x64, &o->actor.pos, 0x80);
            }
            gBall.vel.x *= 0.5;
            gBall.vel.z *= 0.5;
        } else if (o->sfx[0].handle != 0) {
            o->sfx[0].level -= 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
        if (o->ai.step >= 1 && o->ai.step <= 3) {
            d.x = gBall.pos.x - o->actor.pos.x;
            d.y = gBall.pos.y - o->actor.pos.y;
            d.z = gBall.pos.z - o->actor.pos.z;
            o->actor.rot.y = angleWrap(atan2Table(d.x, d.z));
            o->actor.rot.x =
                angleWrap(-atan2Table(d.y, sqrtf(d.x * d.x + d.z * d.z)) - 0.3);
            o->actor.rot.z = 0.0f;
            eulerToQuat(&q, &o->actor.rot.x);
            if (o->ai.instr.op == NME_OP_PLAY_ANIM) {
                o->actor.vel.x *= 0.6;
                o->actor.vel.y *= 0.6;
                o->actor.vel.z *= 0.6;
                vec3Normalize(&d);
                t = (f32)o->ai.stepTime * 2.0 / 19.0 + 1.0;
                t = MIN(3.0f, t);
                actorSquash(&gBall, &d, -t, 1.0f - t / 6.0f);
                quatTurnToward(&o->actor.orient, &q, 0.3f, &o->actor.orient);
            } else {
                quatTurnToward(&o->actor.orient, &q, 0.1f, &o->actor.orient);
            }
            o->actor.spin.w = 0.0f;
        } else if (o->ai.step == 4) {
            o->actor.spin.w = 0.0f;
            if (o->ai.stepTime >= 5) {
                d.x = 0.0f;
                d.y = 0.0f;
                d.z = 1.0f;
                vec3RotateQuat(&d, &d, &o->actor.orient);
                axis.xyz.x = 0.0f;
                axis.xyz.y = 1.0f;
                axis.xyz.z = 0.0f;
                axis.w = atan2Table(d.x, d.z);
                axisAngleToQuat(&q, &axis);
                quatTurnToward(&o->actor.orient, &q, 0.5f, &o->actor.orient);
            }
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].level -= 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
        d.x = randInt(0x15) - 10;
        d.y = randInt(0x15) - 10;
        d.z = randInt(0x15) - 10;
        vec3Normalize(&d);
        d.x *= 0.05;
        d.y *= 0.05;
        d.z *= 0.05;
        o->actor.spin.xyz.x += d.x;
        o->actor.spin.xyz.y += d.y;
        o->actor.spin.xyz.z += d.z;
        vec3Normalize(&o->actor.spin.xyz);
        o->actor.spin.w = 0.035f;
        if (gBall.owner == &o->actor) {
            if (sqrtf(gBall.vel.x * gBall.vel.x +
                      gBall.vel.z * gBall.vel.z) < 0.3) {
                d.x = 0.0f;
                d.y = o->actor.radius;
                d.z = 0.0f;
                vec3RotateAxisAngle(&d, &d, &o->actor.spin);
                actorRoll(&gBall, d.x, d.z);
            }
        }
    }
}

/* NME_GENERALW: footstep sounds in clip 15; its stomp (NME_OP_PLAY_ANIM,
 * operand 0) sets D_802978E8.unk0C to (30, 30, 30) between frames 10 and 30,
 * and at frame 24 raises dust and two thrown particles. */
static void nmeUpdateGeneralw(Nme *o) {
    NmeAi *ai = &o->ai;
    Vec3f pos;
    Vec3f vel;

    o->actor.col->spheres[1].flags |= HIT_SOFT;
    if (o->actor.anim->seg == 0xF && gModeFrames % 3 == 0) {
        sfxPlayAt(randInt(2) == 0 ? 9 : 8, &o->actor.pos, 0x46, 0x80);
    }
    if (ai->instr.op == NME_OP_PLAY_ANIM && ai->instr.unk04.i == 0) {
        if (o->actor.anim->frame > 10.0f && o->actor.anim->frame < 30.0f) {
            D_802978E8.unk0C.x = D_802978E8.unk0C.y = D_802978E8.unk0C.z = 30.0f;
            o->actor.col->spheres[1].flags &= ~HIT_SOFT;
        }
        if (nmeAnimPassed(46.0f, &o->actor)) {
            sfxPlayAt(0x7B, &o->actor.pos, 0x64, 0x80);
        }
        if (o->actor.anim->frame >= 24.0f && o->actor.anim->frame < o->actor.anim->speed + 24.0f) {
            sfxPlayAt(0xB, &o->actor.pos, 0x64, 0x80);
            pos = o->actor.col->spheres[1].unk00;
            pos.y -= o->actor.col->spheres[1].unk18;
            pclRingScaled(&pos, 4, 2.0f, 2.0f);
            vel.x = 5.0f;
            vel.y = randInt(5) + 10;
            vel.z = 0.0f;
            vec3RotateY(&vel, &vel, randInt(6));
            pclSpawn(PCL_PLAT, &pos, &vel, 0, 0);
            vel.x = 5.0f;
            vel.y = randInt(5) + 10;
            vel.z = 0.0f;
            vec3RotateY(&vel, &vel, randInt(6));
            pclSpawn(PCL_PLAT, &pos, &vel, 0, 0);
        }
    }
}

/* NME_LIONFISH: its timed hop under NME_OP_JUMP: braked on frame 1, launched
 * on frame 9, lifted and steered until frame 18, then braked or sinking, with
 * an animation on frame 35. The parameter is the Actor and `o`, `ai` and `in`
 * are copies, as the ROM's registers show (notes/matching/nmeai.md). */
static void nmeUpdateLionfish(Actor *a) {
    NmeAi *ai = &((Nme *)a)->ai;
    Nme *o = (Nme *)a;
    Instr *in = &ai->instr;

    if (o->ai.instr.op == NME_OP_JUMP) {
        if (o->ai.stepTime == 1) {
            o->actor.vel.x *= 0.3;
            o->actor.vel.y *= 0.3;
            o->actor.vel.z *= 0.3;
        }
        if (o->ai.stepTime == 9) {
            o->actor.vel.y = o->ai.instr.unk04.v.y;
        }
        if (o->ai.stepTime >= 9) {
            if (o->ai.stepTime < 0xE) {
                o->actor.flags &= ~0x200000;
            } else {
                o->actor.flags |= 0x200000;
            }
            if (ai->stepTime < 0x12) {
                o->actor.vel.y += gGravity / 3.0f;
                actorAccelForward(a, in->unk04.v.z, 20.0f);
            } else {
                if (ai->stepTime == 0x23) {
                    animPlay(&o->actor, 8, 0, 0, 0.0f);
                }
                if (ai->stepTime < 0x23) {
                    o->actor.vel.x *= 0.2;
                    o->actor.vel.z *= 0.2;
                    o->actor.vel.y = 0.0f;
                }
                if (ai->stepTime >= 0x23) {
                    o->actor.vel.y -= 4.0f;
                }
            }
        }
    }
}

/* NME_NMEFROG (run by nmeUpdateFrogged): it hops: clip 5 repeats while the
 * hop counter lasts, clip 10 launches the hop, clip 7 lands and queues three
 * more. */
void nmeUpdateNmefrog(Nme *o) {
    if (o->actor.anim->seg == 5 && nmeAnimPassed(35.0f, &o->actor)) {
        sfxPlayAt(0xDA, &o->actor.pos, 0x32, 0x76);
    }
    if (o->actor.col->onGround != 0) {
        o->actor.vel.x *= 0.5;
        o->actor.vel.z *= 0.5;
    }
    if (o->actor.anim->ended != 0) {
        switch (o->actor.anim->seg) {
        case 5:
            if (o->ai.unk188 != 0) {
                o->ai.unk188--;
                animPlay(&o->actor, 5, 0, 0, 0.0f);
            } else {
                animPlay(&o->actor, 0xA, 0, 0, 0.0f);
            }
            break;
        case 10:
            animPlay(&o->actor, 7, 0, 0, 0.0f);
            o->actor.vel.y = 8.0f;
            sfxPlayAt(0x68, &o->actor.pos, 0x32, 0x6E);
            actorAccelForward(&o->actor, 4.0f, 50.0f);
            break;
        case 7:
            if (o->actor.col->onGround != 0) {
                animPlay(&o->actor, 8, 0, 0, 0.0f);
                animPlay(&o->actor, 5, 0, 1, 0.0f);
                o->ai.unk188 = 3;
                o->actor.targetRot.y = angleWrap(o->actor.targetRot.y + 1.2);
            }
            break;
        }
    }
}

/* NME_WILLY: sounds by clip and frame; clip 9 moves faster; clip 12 throws up
 * particles under it; clip 5 shakes the screen around Glover between frames
 * 83 and 90. */
static void nmeUpdateWilly(Nme *o) {
    Vec3f pos;

    switch (o->actor.anim->seg) {
    case 15:
        if (nmeAnimPassed(1.0f, &o->actor)) {
            sfxPlayAt(0x2E, &o->actor.pos, 0xA, 0x80);
        } else if (nmeAnimPassed(14.0f, &o->actor)) {
            sfxPlayAt(0x2F, &o->actor.pos, 0xA, 0x80);
        }
        break;
    case 9:
        if (nmeAnimPassed(28.0f, &o->actor) || nmeAnimPassed(36.0f, &o->actor)) {
            sfxPlayAt(0x2E, &o->actor.pos, 0xA, 0x80);
        } else if (nmeAnimPassed(32.0f, &o->actor) || nmeAnimPassed(40.0f, &o->actor)) {
            sfxPlayAt(0x2F, &o->actor.pos, 0xA, 0x80);
        }
        break;
    case 5:
        if (nmeAnimPassed(84.0f, &o->actor)) {
            sfxPlayAt(0x2C, &o->actor.pos, 0xFF, 0x80);
        }
        break;
    case 12:
        if (nmeAnimPassed(56.0f, &o->actor)) {
            sfxPlayAt(0x2D, &o->actor.pos, 0x64, 0x80);
        }
        break;
    }
    if (o->actor.anim->seg == 9) {
        o->actor.beh->maxSpeed = 160.0f;
        o->actor.beh->moveSpeed = 8.0f;
    } else {
        o->actor.beh->moveSpeed = 2.0f;
        o->actor.beh->maxSpeed = 40.0f;
    }
    if (o->actor.anim->seg == 0xC) {
        if (o->actor.anim->frame > 48.0f) {
            pos.x = o->actor.pos.x + randInt(5) - 2.0f;
            pos.y = o->actor.pos.y - o->actor.radius + 3.0f;
            pos.z = o->actor.pos.z + randInt(5) - 2.0f;
            pclSpawn(PCL_SMOKE, &pos, &gVec3Zero, 0, 0);
        }
        o->actor.damping = 0.96f;
    } else {
        o->actor.damping = o->actor.beh->damping;
    }
    if (o->actor.anim->seg == 5 && o->actor.anim->frame > 83.0f && o->actor.anim->frame < 90.0f &&
        gQuake.timer == 0) {
        quakeStartAt(&gPlayerActor.pos, 0x32, 700.0f, 350.0f, 1, 2);
    }
}
