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
Vec3f *D_801F95C0;
Vec3f *D_801F95C4;
Hit D_801F95C8;
Hit D_801F95F0;
Vec3f D_801F9618;
SeqList D_801F9628;

#define ABS(x) ((x) > 0 ? (x) : -(x))
/* A vector copied through two addresses (src/code_8019A990.c's macro; see
 * func_8012B048's case 4 for the site that needs it). */
#define VCOPY(d, s) { *(d) = *(s); }

f32 sinf(f32 x);
f32 cosf(f32 x);
f32 sqrtf(f32 x);
f32 func_8015B524(Vec3f *pos, struct ObjPlane **arg1, void **arg2, struct ActCol *col);

void func_8018C700(s16 arg0, s32 arg1);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
void func_8014A50C(struct ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

void func_8012AE8C(Seq *seq);
void func_8012B048(Seq *seq, SeqStep *step);

void func_8012ACC0(void) {
    D_801F9628.head.next = D_801F9628.head.prev = &D_801F9628.head;
    D_801F9628.count = 0;
}

/* The count is a member of the list's record (SeqList, include/structs.h):
 * the ROM keeps its lw/addiu/sw behind the `seq->next->prev = seq` store,
 * which sched1 hoists above that store for a scalar of its own (12/19).
 * Landed by owner ruling 2026-12-01. */
void func_8012ACE4(Seq *seq) {
    if (seq->next == NULL) {
        seq->next = &D_801F9628.head;
        seq->prev = D_801F9628.head.prev;
        seq->prev->next = seq;
        seq->next->prev = seq;
        D_801F9628.count++;
    }
}

void func_8012AD30(s32 arg0) {
    Seq *seq;
    s32 i;

    if (D_801E7530[0].unk01 == 0 && (D_801E7530[0].unk02 == 8 || D_801E7530[0].unk02 == 9)) {
        return;
    }
    if (D_801EC740 == 0) {
        func_801364D0();
    }
    seq = D_801F9628.head.next;
    for (i = 0; i < arg0; i++) {
        seq = seq->next;
    }
    seq->unk08 = 1;
    for (i = 0; i < seq->unk0C; i++) {
        seq->unk10[i]->unk02 = 0;
        if (seq->unk10[i]->unk06 == -1) {
            seq->unk10[i]->unk02 = 1;
        }
    }
}

void func_8012AE00(void) {
    Seq *seq;
    s32 n;

    n = 0;
    for (seq = D_801F9628.head.next; seq != &D_801F9628.head; seq = seq->next) {
        if (seq->unk08 != 0) {
            func_8012AE8C(seq);
            n++;
        }
    }
    if (n != 0) {
        D_801E7530[0].unk12 = 1;
    } else {
        D_801E7530[0].unk12 = 0;
    }
}

void func_8012AE8C(Seq *seq) {
    s32 i;
    s32 j;
    s32 k;
    s32 n;

    n = 0;
    for (i = 0; i < seq->unk0C; i++) {
        seq->unk10[i]->unk08 = 0;
        if (seq->unk10[i]->unk02 != 0) {
            func_8012B048(seq, seq->unk10[i]);
            if (seq->unk10[i]->unk08 == 0) {
                n++;
            } else if (D_801E7530[0].unk01 != 0x28) {
                for (j = 0; j < seq->unk0C; j++) {
                    k = seq->unk10[j]->unk06;
                    if ((k < -1 && k == -seq->unk08) || (k >= 0 && seq->unk10[k]->unk08 != 0)) {
                        seq->unk10[j]->unk02 = 1;
                        n++;
                    }
                }
            }
        }
    }
    for (j = 0; j < seq->unk0C; j++) {
        k = seq->unk10[j]->unk06;
        if ((k < -1 && k == -seq->unk08) || (k >= 0 && seq->unk10[k]->unk08 != 0)) {
            seq->unk10[j]->unk02 = 1;
            n++;
        }
    }
    if (n == 0) {
        seq->unk08 = 0;
    } else {
        seq->unk08++;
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
void func_8012B048(Seq *seq, SeqStep *step) {
    Vec3f d;
    void *plat;
    Actor *actor;
    Vec3f *pos;
    Pcl *p;
    s32 i;
    f32 dist;

    switch (step->unk00) {
    case 6:
        D_802AAFD8.unk0F = step->unk0C.s.unk00 + func_80147000(step->unk0C.s.unk02);
        func_801793DC(0xF8, 200, 0x80, 0x80);
        break;
    case 0:
        if (step->unk0A == 0) {
            actor = &D_802902D8;
            D_8028FBD8.unk00 = 2;
        } else {
            actor = &D_802996E8[step->unk0A - 1].actor;
        }
        if (step->unk02 == 1) {
            actor->unkDC->unk08 = 0;
            func_80133998(actor, step->unk0C.s.unk00, step->unk0C.s.unk02, 0, step->unk18);
            if (step->unk04 == 0) {
                step->unk08 = 1;
            }
        } else if (step->unk04 == -1) {
            if (actor->unkDC->unk04 != 0) {
                step->unk08 = 1;
            }
        }
        break;
    case 1:
        D_8028F9C8.unk1B4 = 0;
        switch (step->unk0A) {
        case -1:
            D_801F95C0 = D_8028F9C8.unk100;
            D_801F95C4 = D_8028F9C8.unk108;
            D_8028F9C8.unk100 = &step->unk0C.v;
            D_8028F9C8.unk108 = &D_801ED3C4;
            break;
        case 0:
            D_8028F9C8.unk100 = &D_802902D8.unk34;
            D_8028F9C8.unk108 = &D_802902D8.unk58;
            break;
        default:
            D_8028F9C8.unk100 = &D_802996E8[step->unk0A - 1].actor.unk34;
            D_8028F9C8.unk108 = &D_802996E8[step->unk0A - 1].actor.unk58;
            if (step->unk0C.f != 0.0f) {
                D_8028F9C8.unk004.unk34 = *D_8028F9C8.unk100;
            }
            break;
        }
        break;
    case 3:
        if (step->unk0A == -1) {
            d.x = sinf(D_8028F8E0.unk78.y - 1.570796327) * step->unk0C.f;
            d.y = 0.0f;
            d.z = cosf(D_8028F8E0.unk78.y - 1.570796327) * step->unk0C.f;
            D_8028F8E0.unk58.x += d.x;
            D_8028F8E0.unk58.y += d.y;
            D_8028F8E0.unk58.z += d.z;
        } else {
            if (step->unk0A == 0) {
                actor = &D_802902D8;
            } else {
                actor = &D_802996E8[step->unk0A - 1].actor;
            }
            if (step->unk0C.f >= 0.0f) {
                actor->unk84.y = step->unk0C.f;
            } else {
                actor->unk84.x = -step->unk0C.f;
            }
            if (step->unk04 == -1) {
                if (actor->unk78.y == actor->unk84.y) {
                    step->unk08 = 1;
                }
            }
        }
        break;
    case 5:
        D_802996E8[step->unk0A - 1].ai.unk198 |= 0x100;
        break;
    case 2:
        switch (step->unk0A) {
        case -7:
            pos = &D_802996E8[1].actor.unk34;
            func_801B66D4(0xF, &step->unk0C.v, &D_801ED3C4, 0, 0);
            func_801B7764(&step->unk0C.v, 5, 0x13);
            for (i = 0; i < 10; i++) {
                d.x = func_80147000(11) - 5;
                d.z = func_80147000(11) - 5;
                d.y = func_80147000(6) + 3;
                p = func_801B66D4(0x10, &step->unk0C.v, &d, 0, 0);
                if (p != NULL) {
                    p->act.unk24 = 5;
                    p->act.unkD0->unk18 = 0.6f;
                    p->act.unk70 = 0.6f;
                }
            }
            break;
        case -6:
            D_801E7620 = 1;
            D_801E7530[0].unk58 = NULL;
            return;
        case -5:
            D_802996E8[(s32)step->unk0C.f - 1].actor.unk28 &= ~0x11;
            D_8028FBD8.unk3C0.unk2C = &D_802996E8[(s32)step->unk0C.f - 1].actor;
            D_802996E8[(s32)step->unk0C.f - 1].actor.unkDC->unk4C = 184.0f;
            D_802996E8[(s32)step->unk0C.f - 1].actor.unkDC->unk0C = 0.0f;
            D_802996E8[(s32)step->unk0C.f - 1].actor.unkDC->unk02 = 5;
            pos = &D_8028FBD8.unk3C0.unk34;
            break;
        case -4:
            D_802996E8[(s32)step->unk0C.f - 1].actor.unk28 |= 0x11;
            D_8028FBD8.unk3C0.unk2C = &D_802902D8;
            pos = &D_8028FBD8.unk3C0.unk34;
            func_801B7764(pos, 5, 0x13);
            break;
        case -2:
            D_8028F9C8.unk1B4 = 0;
            if (step->unk02 == 1) {
                D_801F9618 = *D_8028F9C8.unk100;
                D_8028F9C8.unk108 = &D_801ED3C4;
                D_8028F9C8.unk100 = &D_801F9618;
            }
            pos = &D_801F9618;
            break;
        case -1:
            pos = &D_8028F8E0.unk34;
            D_8028F9C8.unk1A4 = 2;
            break;
        case 0:
            pos = &D_802902D8.unk34;
            break;
        default:
            pos = &D_802996E8[step->unk0A - 1].actor.unk34;
            break;
        }
        if (ABS(step->unk0C.v.x - 0.1) > 0.05) {
            d.x = step->unk0C.v.x - pos->x;
            d.y = step->unk0C.v.y - pos->y;
            d.z = step->unk0C.v.z - pos->z;
        } else {
            d.x = d.z = 0.0f;
            d.y = step->unk0C.v.y - pos->y;
        }
        dist = VEC_LEN(&d);
        if (dist <= step->unk18) {
            if (ABS(step->unk0C.v.x - 0.1) > 0.05) {
                *pos = step->unk0C.v;
            } else {
                pos->y = step->unk0C.v.y;
            }
            if (step->unk04 == -1) {
                step->unk08 = 1;
                if (step->unk0A == -1) {
                    D_8028F9C8.unk1A4 = 1;
                }
            }
        } else {
            func_80148D0C(pos, &d, step->unk18 / dist);
        }
        if (step->unk0A == -2) {
            func_80149318(&D_8028F9C8.unk004.unk34, &D_801F9618);
            D_8028F9C8.unk004.unk34.y = D_8028F9C8.unk0EC = D_8028F9C8.unk100->y + D_8028F9C8.unk0E8;
            if (D_801E7530[0].unk01 == 0x28) {
                D_8028F9C8.unk004.unk34 = D_801F9618;
            }
        }
        func_80165230();
        if (step->unk0A > 0) {
            actor = &D_802996E8[step->unk0A - 1].actor;
            if (actor->unk28 & 0x100) {
                actor->unkCC->unk00 = func_8015B524(&actor->unk34, &actor->unkCC->unk04, &plat, actor->unkD8);
            }
        }
        break;
    case 4:
        if (step->unk0C.s.unk00 == 0) {
            actor = &D_802902D8;
        } else {
            actor = &D_802996E8[step->unk0C.s.unk00 - 1].actor;
        }
        switch (step->unk0A) {
        case -2:
            if (step->unk02 == 1) {
                D_801F9618 = *D_8028F9C8.unk100;
                D_8028F9C8.unk108 = &D_801ED3C4;
                D_8028F9C8.unk100 = &D_801F9618;
            }
            pos = &D_801F9618;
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
            pos = &D_802996E8[step->unk0A - 1].actor.unk34;
            D_802996E8[step->unk0A - 1].actor.unk2C = actor;
            break;
        }
        VCOPY(pos, &actor->unkD8->unk058[step->unk0C.s.unk02].unk00);
        break;
    }
    if (step->unk02 == step->unk04 || (step->unk04 < -1 && seq->unk10[-step->unk04]->unk08 != 0)) {
        step->unk08 = 1;
        if (step->unk00 == 1) {
            if (step->unk0A == -1) {
                D_8028F9C8.unk100 = D_801F95C0;
                D_8028F9C8.unk108 = D_801F95C4;
            }
            D_8028F9C8.unk1B4 = 1;
        } else if (step->unk00 == 2 && step->unk0A == -1) {
            D_8028F9C8.unk1A4 = 1;
        } else if (step->unk00 == 2 && step->unk0A == -2) {
            D_8028F9C8.unk1B4 = 1;
        } else if (step->unk00 == 4) {
        } else if (step->unk00 == 5) {
            D_802996E8[step->unk0A - 1].ai.unk198 &= ~0x100;
        }
    }
    if (step->unk04 != 0) {
        step->unk02++;
    } else {
        step->unk02 = 0;
    }
    if (step->unk08 != 0) {
        step->unk02 = 0;
    }
}

s32 func_8012BCA8(void) {
    func_80155A44("setpresent");
    func_80145680(0);
    D_801E7530[0].unk54 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    func_8011FD80();
    D_801EAB24 = 6;
    func_8011F9F4();
    D_801EC7F0 = 2;
    func_8011FF40(0x2B);
    func_80177A14(0x3B);
    func_8014D548();
    D_801EC748 = 1;
    D_8028F9C8.unk1B4 = 0;
    return 1;
}

void func_8012BD44(void) {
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
        func_80149318(&D_802902D8.unk34, &D_8028F8E0.unk34);
    } else if (D_802004E0 == 100) {
        func_8018C700(7, -1);
        D_8029F978.unkD8->unk058[0].unk1C = 15.0f;
    }
}

void func_8012BEE0(void) {
    func_80155A44("setflythru");
    func_80145680(0);
    D_801E7530[0].unk54 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    func_8011FD80();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    D_801EAB24 = 6;
    func_8011FF40(0x2C);
    func_8014A50C(&D_801F92F8, "glover.bmp", 0xA5, 0x28, 2, 0);
    if (D_801EC749 == 1) {
        D_801ED62C = func_801469E4(0xA0, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, D_801EAB30[D_801E7530[0].unk56], 1);
    } else {
        D_801ED62C = func_801469E4(0xA0, 0x96, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[0], 1);
        if (D_80000300 == 0) {
            D_801ED630 = func_801469E4(0xA0, 0xB4, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[1], 1);
            D_801ED634 = func_801469E4(0xA0, 0xD2, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[2], 1);
        }
    }
    func_8014D548();
    D_801EC748 = 1;
}

void func_8012C124(void) {
    D_8028F9C8.unk100 = &D_802996E8[0].actor.unk34;
    if (D_802996E8[0].actor.unkCC->unk00 < 20.0f && D_802996E8[0].actor.unkCC->unk00 != -1.0f) {
        D_802996E8[0].actor.unk58.y += 0.75;
    }
    if (D_802996E8[0].actor.unkCC->unk00 > 40.0f) {
        D_802996E8[0].actor.unk58.y -= 0.2;
    }
    if (D_801EC749 != 0) {
        if ((func_801399EC(D_80202218) != 0 && D_801E7530[0].unk5C == 0 && D_801E7530[0].unk0C == 0) || D_802004E0 == 0x929) {
            func_801793DC(0x3B, 100, 0x80, 0xBE);
            D_801EE8E4.x /= 2.0f;
            D_801EE8E4.z /= 2.0f;
            func_80128DF8(0xF, 1, 1);
        }
    }
}
