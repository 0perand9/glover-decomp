/*
 * vram 0x8012ACC0-0x8012C2B0 (0x15F0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 10: 0x80101890-0x80101998, owned (glover.yaml,
 * `[0x2890, .rodata, code_8012ACC0]`). First literal 0x801018B8 (= pair +
 * 0x28: the jump table is 8-aligned behind a zero word), last one
 * referenced from this text range 0x80101994. Nothing outside
 * 0x8012ACC0-0x8012C2B0 references into the run, and no function in this
 * object references outside it. The eight bytes from 0x80101998 to the next
 * object's pair are not this object's; they stay in main_rdata1b.
 *
 * LOWER boundary 0x8012ACC0 -- FILL, the "INK 4.20" banner described as code_8011C7F0.c's upper seam.
 *
 * UPPER boundary 0x8012C2B0 -- FILL. jr $ra at 0x8012C2A0, delay slot 0x8012C2A4, then two words at
 * 0x8012C2A8 -- 0x01000000 0x03002E74, the second of which is not an
 * instruction and ends in ".t", a section-name fragment.
 * Corroborated by optimisation level: the object above is -O0 (see
 * code_8012C2B0.c) and this one is -O2, and a different optimisation
 * level cannot be the same object.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair, written as the two `#ident` lines it came from (see
 * src/code_8011C7F0.c and notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

extern struct ObjB D_801F92F8;
/* Two text tables: a line per language at 0x801EAB30, and a three-line
 * message at 0x801EAB3C (D_801EAB48, src/code_8011C7F0.c, follows it). */
extern char *D_801EAB30[];
extern char *D_801EAB3C[];
extern void *D_801ED62C;
extern void *D_801ED630;
extern void *D_801ED634;

/* The weather emitter's state, src/code_801B7B40.c's record. */

/* THIS OBJECT'S DATA, defined here (notes/code_8012ACC0_DATA.md).
 *
 * .data, vram 0x801E76B0, one word between two runs of linker debris
 * ("AEXW4eve" below, "@@Z?_Clocpt" above), so the whole of an object's
 * .data; this object is the only one with text between code_8011C7F0 and
 * code_8012C2B0. Its code does not use it: code_8011C7F0 and code_80182090
 * do (the joints of the model being followed). Declared in variables.h.
 * OWNERSHIP IS BY POSITION ONLY: nothing in this object references the word,
 * and it is this object's only because no other object can sit between those
 * two debris runs (accepted by owner ruling, 2026-12-09, second set). */
Hit *D_801E76B0 = 0;

/* .bss, vram 0x801F95C0..0x801F968C, in the order include/variables.h
 * declares it (the .bss rule): the camera's two followed pointers as case 1
 * found them; two joints code_80139D70 and code_80182090 use; a position of
 * the file's own for the camera to follow; and the sequence list six files
 * use. All six are globals on the ladder (notes/BSS_ALIGNMENT.md): the
 * second joint, the position and the list each sit on 8 behind an end at 4
 * mod 8. */
Vec3f *gCameoSavedCamFollow;
Vec3f *gCameoSavedCamFollowVel;
Hit D_801F95C8;
Hit D_801F95F0;
Vec3f gCameoCamPos;
CameoList gCameos;

#define ABS(x) ((x) > 0 ? (x) : -(x))
/* A vector copied through two addresses (src/code_8019A990.c's macro; see
 * cameoRunInst's case 4 for the site that needs it). */
#define VCOPY(d, s) { *(d) = *(s); }

f32 sinf(f32 x);
f32 cosf(f32 x);
f32 sqrtf(f32 x);
f32 func_8015B524(Vec3f *pos, struct ObjPlane **arg1, void **arg2, struct ActCol *col);

void func_8018C700(s16 arg0, s32 arg1);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
void func_8014A50C(struct ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

void cameoUpdate(Seq *seq);
void cameoRunInst(Seq *seq, CameoInst *step);

void cameoListInit(void) {
    gCameos.head.next = gCameos.head.prev = &gCameos.head;
    gCameos.count = 0;
}

/* The count is a member of the list's record (CameoList, include/structs.h):
 * the ROM keeps its lw/addiu/sw behind the `seq->next->prev = seq` store,
 * which sched1 hoists above that store for a scalar of its own (12/19).
 * Landed by owner ruling 2026-12-01. */
void cameoLink(Seq *seq) {
    if (seq->next == NULL) {
        seq->next = &gCameos.head;
        seq->prev = gCameos.head.prev;
        seq->prev->next = seq;
        seq->next->prev = seq;
        gCameos.count++;
    }
}

void cameoStart(s32 arg0) {
    Seq *seq;
    s32 i;

    if (gGameState[0].level == 0 && (gGameState[0].prevLevel == 8 || gGameState[0].prevLevel == 9)) {
        return;
    }
    if (D_801EC740 == 0) {
        func_801364D0();
    }
    seq = gCameos.head.next;
    for (i = 0; i < arg0; i++) {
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

void cameoUpdateAll(void) {
    Seq *seq;
    s32 n;

    n = 0;
    for (seq = gCameos.head.next; seq != &gCameos.head; seq = seq->next) {
        if (seq->frame != 0) {
            cameoUpdate(seq);
            n++;
        }
    }
    if (n != 0) {
        gGameState[0].cameoActive = 1;
    } else {
        gGameState[0].cameoActive = 0;
    }
}

void cameoUpdate(Seq *seq) {
    s32 i;
    s32 j;
    s32 k;
    s32 n;

    n = 0;
    for (i = 0; i < seq->count; i++) {
        seq->insts[i]->done = 0;
        if (seq->insts[i]->frame != 0) {
            cameoRunInst(seq, seq->insts[i]);
            if (seq->insts[i]->done == 0) {
                n++;
            } else if (gGameState[0].level != 0x28) {
                for (j = 0; j < seq->count; j++) {
                    k = seq->insts[j]->trigger;
                    if ((k < -1 && k == -seq->frame) || (k >= 0 && seq->insts[k]->done != 0)) {
                        seq->insts[j]->frame = 1;
                        n++;
                    }
                }
            }
        }
    }
    for (j = 0; j < seq->count; j++) {
        k = seq->insts[j]->trigger;
        if ((k < -1 && k == -seq->frame) || (k >= 0 && seq->insts[k]->done != 0)) {
            seq->insts[j]->frame = 1;
            n++;
        }
    }
    if (n == 0) {
        seq->frame = 0;
    } else {
        seq->frame++;
        func_80173CE8(2);
    }
}

/* Runs one armed step of a sequence (a cutscene script), by its opcode:
 *   0  play an animation on an actor (0 is D_802902D8, n the enemy n - 1);
 *   1  point the camera at an actor, or (-1) at the step's own position;
 *   2  move something towards the step's position at unk18 a frame: an
 *      enemy, D_802902D8 (0), the eye (-1), the camera's target (-2), or
 *      one of the set pieces -4..-7;
 *   3  turn an actor, or (-1) push the eye along its own heading;
 *   4  put something at one of an actor's collision spheres and tie it to
 *      that actor;
 *   5  set an enemy's flag 0x100 for the step's duration;
 *   6  lightning: the weather record's flash count, and a sound.
 * Then the bookkeeping every step shares: a step is done (unk08) when its
 * frame count unk02 reaches its length unk04, or when unk04 is below -1 and
 * names a step that is done; unk04 == -1 leaves that to the opcode.
 *
 * What the ROM decided:
 *  - the blocks are in the ROM in the order 6, 0, 1, 3, 5, 2, 4, and case
 *    2's inner ones -7, -6, -5, -4, -2, -1, 0, default: cc1 lays switch
 *    blocks out in source order.
 *  - case 4's copy takes the sphere's ADDRESS (VCOPY): the ROM adds the base
 *    to the scaled index, index first (addu $v0,$v0,$a0 at 0x8012BB3C);
 *    assigned as a member, `*pos = ...->unk58[n].unk00`, the base comes
 *    first and the sum lands in the base's register (783/792).
 *    func_8016A058 (code_80165340.c) has the same access, written the same
 *    way.
 *  - the tail's `== 4` arm is empty in the ROM too: 0x8012BC18 compares the
 *    opcode with 4 and leaves, and only then with 5.
 *  - `step->unk02++` is the then-arm and the reset the else-arm: the ROM
 *    branches on unk04 == 0 with the reset in an annulled slot (beql at
 *    0x8012BC5C), which reorg takes from the arm the branch jumps to.
 *  - the two ABS tests are doubles (0.1 and 0.05 are unsuffixed), and the
 *    ROM pools 0.05 once per arm of each: the comparison distributed over
 *    ABS's two arms. */
void cameoRunInst(Seq *seq, CameoInst *step) {
    Vec3f d;
    void *plat;
    Actor *actor;
    Vec3f *pos;
    Pcl *p;
    s32 i;
    f32 dist;

    switch (step->op) {
    case 6:
        D_802AAFD8.unk0F = step->arg.s.unk00 + randInt(step->arg.s.unk02);
        func_801793DC(0xF8, 200, 0x80, 0x80);
        break;
    case 0:
        if (step->target == 0) {
            actor = &D_802902D8;
            D_8028FBD8.unk00 = 2;
        } else {
            actor = &D_802996E8[step->target - 1].actor;
        }
        if (step->frame == 1) {
            actor->unkDC->unk08 = 0;
            func_80133998(actor, step->arg.s.unk00, step->arg.s.unk02, 0, step->speed);
            if (step->length == 0) {
                step->done = 1;
            }
        } else if (step->length == -1) {
            if (actor->unkDC->unk04 != 0) {
                step->done = 1;
            }
        }
        break;
    case 1:
        D_8028F9C8.unk1B4 = 0;
        switch (step->target) {
        case -1:
            gCameoSavedCamFollow = D_8028F9C8.unk100;
            gCameoSavedCamFollowVel = D_8028F9C8.unk108;
            D_8028F9C8.unk100 = &step->arg.v;
            D_8028F9C8.unk108 = &D_801ED3C4;
            break;
        case 0:
            D_8028F9C8.unk100 = &D_802902D8.unk34;
            D_8028F9C8.unk108 = &D_802902D8.unk58;
            break;
        default:
            D_8028F9C8.unk100 = &D_802996E8[step->target - 1].actor.unk34;
            D_8028F9C8.unk108 = &D_802996E8[step->target - 1].actor.unk58;
            if (step->arg.f != 0.0f) {
                D_8028F9C8.unk004.unk34 = *D_8028F9C8.unk100;
            }
            break;
        }
        break;
    case 3:
        if (step->target == -1) {
            d.x = sinf(D_8028F8E0.unk78.y - 1.570796327) * step->arg.f;
            d.y = 0.0f;
            d.z = cosf(D_8028F8E0.unk78.y - 1.570796327) * step->arg.f;
            D_8028F8E0.unk58.x += d.x;
            D_8028F8E0.unk58.y += d.y;
            D_8028F8E0.unk58.z += d.z;
        } else {
            if (step->target == 0) {
                actor = &D_802902D8;
            } else {
                actor = &D_802996E8[step->target - 1].actor;
            }
            if (step->arg.f >= 0.0f) {
                actor->unk84.y = step->arg.f;
            } else {
                actor->unk84.x = -step->arg.f;
            }
            if (step->length == -1) {
                if (actor->unk78.y == actor->unk84.y) {
                    step->done = 1;
                }
            }
        }
        break;
    case 5:
        D_802996E8[step->target - 1].ai.unk198 |= 0x100;
        break;
    case 2:
        switch (step->target) {
        case -7:
            pos = &D_802996E8[1].actor.unk34;
            func_801B66D4(0xF, &step->arg.v, &D_801ED3C4, 0, 0);
            func_801B7764(&step->arg.v, 5, 0x13);
            for (i = 0; i < 10; i++) {
                d.x = randInt(11) - 5;
                d.z = randInt(11) - 5;
                d.y = randInt(6) + 3;
                p = func_801B66D4(0x10, &step->arg.v, &d, 0, 0);
                if (p != NULL) {
                    p->act.unk24 = 5;
                    p->act.unkD0->unk18 = 0.6f;
                    p->act.unk70 = 0.6f;
                }
            }
            break;
        case -6:
            gWarpTimer = 1;
            gGameState[0].exitObj = NULL;
            return;
        case -5:
            D_802996E8[(s32)step->arg.f - 1].actor.unk28 &= ~0x11;
            D_8028FBD8.unk3C0.unk2C = &D_802996E8[(s32)step->arg.f - 1].actor;
            D_802996E8[(s32)step->arg.f - 1].actor.unkDC->unk4C = 184.0f;
            D_802996E8[(s32)step->arg.f - 1].actor.unkDC->unk0C = 0.0f;
            D_802996E8[(s32)step->arg.f - 1].actor.unkDC->unk02 = 5;
            pos = &D_8028FBD8.unk3C0.unk34;
            break;
        case -4:
            D_802996E8[(s32)step->arg.f - 1].actor.unk28 |= 0x11;
            D_8028FBD8.unk3C0.unk2C = &D_802902D8;
            pos = &D_8028FBD8.unk3C0.unk34;
            func_801B7764(pos, 5, 0x13);
            break;
        case -2:
            D_8028F9C8.unk1B4 = 0;
            if (step->frame == 1) {
                gCameoCamPos = *D_8028F9C8.unk100;
                D_8028F9C8.unk108 = &D_801ED3C4;
                D_8028F9C8.unk100 = &gCameoCamPos;
            }
            pos = &gCameoCamPos;
            break;
        case -1:
            pos = &D_8028F8E0.unk34;
            D_8028F9C8.unk1A4 = 2;
            break;
        case 0:
            pos = &D_802902D8.unk34;
            break;
        default:
            pos = &D_802996E8[step->target - 1].actor.unk34;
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
                    D_8028F9C8.unk1A4 = 1;
                }
            }
        } else {
            vec3AccScaled(pos, &d, step->speed / dist);
        }
        if (step->target == -2) {
            vecXZCopy(&D_8028F9C8.unk004.unk34, &gCameoCamPos);
            D_8028F9C8.unk004.unk34.y = D_8028F9C8.unk0EC = D_8028F9C8.unk100->y + D_8028F9C8.unk0E8;
            if (gGameState[0].level == 0x28) {
                D_8028F9C8.unk004.unk34 = gCameoCamPos;
            }
        }
        func_80165230();
        if (step->target > 0) {
            actor = &D_802996E8[step->target - 1].actor;
            if (actor->unk28 & 0x100) {
                actor->unkCC->unk00 = func_8015B524(&actor->unk34, &actor->unkCC->unk04, &plat, actor->unkD8);
            }
        }
        break;
    case 4:
        if (step->arg.s.unk00 == 0) {
            actor = &D_802902D8;
        } else {
            actor = &D_802996E8[step->arg.s.unk00 - 1].actor;
        }
        switch (step->target) {
        case -2:
            if (step->frame == 1) {
                gCameoCamPos = *D_8028F9C8.unk100;
                D_8028F9C8.unk108 = &D_801ED3C4;
                D_8028F9C8.unk100 = &gCameoCamPos;
            }
            pos = &gCameoCamPos;
            break;
        case -1:
            pos = &D_8028F8E0.unk34;
            D_8028F9C8.unk1A4 = 2;
            break;
        case 0:
            pos = &D_802902D8.unk34;
            D_802902D8.unk2C = actor;
            D_8028FBD8.unk502 = 0;
            break;
        default:
            pos = &D_802996E8[step->target - 1].actor.unk34;
            D_802996E8[step->target - 1].actor.unk2C = actor;
            break;
        }
        VCOPY(pos, &actor->unkD8->unk058[step->arg.s.unk02].unk00);
        break;
    }
    if (step->frame == step->length || (step->length < -1 && seq->insts[-step->length]->done != 0)) {
        step->done = 1;
        if (step->op == 1) {
            if (step->target == -1) {
                D_8028F9C8.unk100 = gCameoSavedCamFollow;
                D_8028F9C8.unk108 = gCameoSavedCamFollowVel;
            }
            D_8028F9C8.unk1B4 = 1;
        } else if (step->op == 2 && step->target == -1) {
            D_8028F9C8.unk1A4 = 1;
        } else if (step->op == 2 && step->target == -2) {
            D_8028F9C8.unk1B4 = 1;
        } else if (step->op == 4) {
        } else if (step->op == 5) {
            D_802996E8[step->target - 1].ai.unk198 &= ~0x100;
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

s32 setPresent(void) {
    stopDrawing("setpresent");
    textSetFont(0);
    gGameState[0].exitFlags = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    initLevelSystems();
    gSaveSlotIndex = 6;
    gameInitNew();
    D_801EC7F0 = 2;
    stNewLevel(0x2B);
    func_80177A14(0x3B);
    func_8014D548();
    D_801EC748 = 1;
    D_8028F9C8.unk1B4 = 0;
    return 1;
}

void presentUpdate(void) {
    D_8028F9C8.unk1B4 = 0;
    if (D_802902D8.unkD4 != NULL) {
        if (D_802902D8.unkD4->unk04 == 0x13 && D_8028FBD8.unk12 == 8) {
            D_801EFCFC = 0;
            D_8029F978.unk34.x = D_802902D8.unk34.x;
            D_8029F978.unk34.y = D_802902D8.unk34.y - 0.5;
            D_8029F978.unk34.z = D_802902D8.unk34.z;
            D_8029F978.unk28 |= 0x19;
            func_80167604(0x14);
            func_801B7764(&D_802902D8.unk34, 6, 0x13);
            func_801B7764(&D_8029F978.unk34, 8, 0x15);
        } else if (D_802902D8.unkD4->unk04 == 0x14 && D_8028FBD8.unk12 == 10) {
            func_8018C700(-1, -1);
            D_8029F978.unkD8->unk058[0].unk1C = 15.0f;
        }
    }
    if (D_802004E0 == 199) {
        vecXZCopy(&D_802902D8.unk34, &D_8028F8E0.unk34);
    } else if (D_802004E0 == 100) {
        func_8018C700(7, -1);
        D_8029F978.unkD8->unk058[0].unk1C = 15.0f;
    }
}

void setFlythru(void) {
    stopDrawing("setflythru");
    textSetFont(0);
    gGameState[0].exitFlags = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    initLevelSystems();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    gSaveSlotIndex = 6;
    stNewLevel(0x2C);
    func_8014A50C(&D_801F92F8, "glover.bmp", 0xA5, 0x28, 2, 0);
    if (D_801EC749 == 1) {
        D_801ED62C = textPrint(0xA0, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, D_801EAB30[gGameState[0].language], 1);
    } else {
        D_801ED62C = textPrint(0xA0, 0x96, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[0], 1);
        if (D_80000300 == 0) {
            D_801ED630 = textPrint(0xA0, 0xB4, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[1], 1);
            D_801ED634 = textPrint(0xA0, 0xD2, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[2], 1);
        }
    }
    func_8014D548();
    D_801EC748 = 1;
}

void flythruUpdate(void) {
    D_8028F9C8.unk100 = &D_802996E8[0].actor.unk34;
    if (D_802996E8[0].actor.unkCC->unk00 < 20.0f && D_802996E8[0].actor.unkCC->unk00 != -1.0f) {
        D_802996E8[0].actor.unk58.y += 0.75;
    }
    if (D_802996E8[0].actor.unkCC->unk00 > 40.0f) {
        D_802996E8[0].actor.unk58.y -= 0.2;
    }
    if (D_801EC749 != 0) {
        if ((func_801399EC(D_80202218) != 0 && gGameState[0].starFade == 0 && gGameState[0].fade == 0) || D_802004E0 == 0x929) {
            func_801793DC(0x3B, 100, 0x80, 0xBE);
            D_801EE8E4.x /= 2.0f;
            D_801EE8E4.z /= 2.0f;
            levelExitRequest(0xF, 1, 1);
        }
    }
}
