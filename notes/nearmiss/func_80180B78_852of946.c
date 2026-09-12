/* func_80180B78 -- candidate, 852/946 words, length exact. NOT byte-exact,
 * so this does not land; the pragma in src/code_80180A80.c stays.
 *
 * Debug/free-camera update, called once per frame from func_80180A80. Three
 * things are stacked in it: a "cycle to the next/previous object" selector
 * over the D_802904D4 circular list, two identical camera-follow blocks over
 * the two camera objects, and a long run of one-line debug-key handlers.
 *
 * Every spelling below that looks odd was measured against the alternative;
 * see the comment at each one, the probe scripts beside this file, and the
 * summary of what is still wrong at the bottom.
 */
#include "common.h"

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct ObjDef {
    /* 0x00 */ u8 pad00[0x4];
    /* 0x04 */ f32 unk04;
} ObjDef;

typedef struct Obj {
    /* 0x000 */ struct Obj *next;
    /* 0x004 */ struct Obj *prev;
    /* 0x008 */ u8 pad08[0x4];
    /* 0x00C */ f32 unk0C;
    /* 0x010 */ u8 pad10[0x4];
    /* 0x014 */ u32 unk14;
    /* 0x018 */ u8 pad18[0x18];
    /* 0x030 */ ObjDef *unk30;
    /* 0x034 */ u8 pad34[0x80];
    /* 0x0B4 */ Vec3f unkB4;
    /* 0x0C0 */ u8 padC0[0x80];
    /* 0x140 */ f32 unk140;
} Obj;

typedef struct ObjList {
    /* 0x00 */ Obj *next;
    /* 0x04 */ Obj *prev;
} ObjList;

typedef struct CamTarget {
    /* 0x000 */ u8 pad000[0x178];
    /* 0x178 */ Obj *unk178;
    /* 0x17C */ Obj *unk17C;
} CamTarget;

typedef struct Cam {
    /* 0x00 */ u8 pad00[0x30];
    /* 0x30 */ f32 unk30;
    /* 0x34 */ Vec3f unk34;
    /* 0x40 */ Vec3f unk40;
    /* 0x4C */ u8 pad4C[0xC];
    /* 0x58 */ Vec3f unk58;
    /* 0x64 */ u8 pad64[0x74];
    /* 0xD8 */ CamTarget *unkD8;
} Cam;

typedef struct Mode {
    /* 0x00 */ u8 pad00[0x4];
    /* 0x04 */ s16 unk04;
} Mode;

typedef struct Speed {
    /* 0x00 */ u8 pad00[0x4];
    /* 0x04 */ f32 unk04;
} Speed;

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

typedef struct Group {
    /* 0x00 */ u8 pad00[0x4];
} Group;

/* Two adjacent debug-key flags. The guard below reads both as one word; the
 * arms read them individually. A single u32 declaration does NOT reproduce
 * the arms: cc1 emits lui 0xFF / and / beql for (x & 0x00FF0000), never the
 * ROM's lbu at +1. So these are two u8 objects and the guard is a deliberate
 * word read of the pair. */
extern u8 D_801FB110;
extern u8 D_801FB111;
extern s16 D_801FB0D0;
extern s16 D_801FB0D2;
extern u8 D_801FB0EA;
extern u8 D_801FB0EB;
extern u8 D_801FB0EC;
extern u8 D_801FB0F1;
extern u8 D_801FB0F2;
extern u8 D_801FB0F3;
extern u8 D_801FB0F6;
extern u8 D_801FB0F7;
extern u8 D_801FB107;
extern u8 D_801FB108;
extern u8 D_801FB109;
extern u8 D_801FB10A;
extern u8 D_801FB10B;
extern u8 D_801FB10C;
extern u8 D_801FB10D;
extern u8 *D_801FB260;

extern ObjList D_802904D4;
extern Obj *D_801EFCB4;
extern Vec3f D_8029030C;
extern Mode *D_802903AC;
extern Speed *D_802903A8;
extern Cam D_8029F978;
extern Cam D_802902D8;
extern Vec3f D_8029F9AC;
extern f32 D_8029F9A8;
extern f32 D_8029F9B0;
extern f32 D_80290308;
extern f32 D_80290310;
extern f32 D_80290314;
extern Vec3f D_801ED3C4;
extern f32 D_801ED680;
/* The camera eye and target are three f32 scalars each, not a Vec3f. Each is
 * referenced twice in one extended basic block below, and with Vec3f members
 * cse shares the offset-0 address pseudo with the struct copy's base and
 * emits la+0($r) where the ROM has the symbolic form. func_80180A80 does not
 * contradict this: it touches each component once, where both spellings give
 * the same code. */
extern f32 D_8028F914;
extern f32 D_8028F918;
extern f32 D_8028F91C;
extern Vec3f D_8028F920;
extern f32 D_8028FA00;
extern f32 D_8028FA04;
extern f32 D_8028FA08;
extern Vec3f D_8028FA0C;

extern Rec D_801EAA48[];
extern s16 D_801EAB24;
extern u8 D_801EFCA0;
extern Vec3f D_802978E8;
extern Vec3f D_802978F4;
extern s32 D_80290428;
extern Group D_802991A0;
extern s32 D_80297BEC;
extern u8 D_80202218;
extern u8 D_801FAACA[];
extern Obj *D_8029F9A4;
extern Vec3f D_8029F9B8;
extern f32 D_8029F9D0;
extern f32 D_8029F9D4;
extern f32 D_8029F9D8;
extern s8 D_8029F487;
extern Slot D_801ED934[];
extern s32 D_801EFCFC;
extern s32 D_8029F9A0;
extern u8 D_801EEB60;
extern s32 D_801EC7F0;
extern char D_802846F8[];
extern s8 D_801E7531;
extern Ent D_801E6910[];
extern u8 *D_801EC768;
extern s32 D_801FAA18;
extern u8 D_801E7530;
extern s32 D_8028F814;

extern s32 sprintf(void *buf, void *fmt, ...);
extern u32 strlen(const char *s);
extern void func_80177A14(u8 arg0);
extern void func_80189BE8(Group *g, s32 id, f32 du, f32 dv);
extern void func_801B760C(Vec3f *v);
extern s32 func_8015C4C8(void);
extern void func_801963AC(void);
extern s32 func_8010D4DC(char *name, s32 mode);
extern void func_8010D728(s32 fd, void *buf, s32 n);
extern void func_8010D5FC(s32 fd);
extern void func_80141720(u8 **p);
extern void func_8011CCF0(void);
extern void func_801AEC14(void);

void func_80180B78(void) {
    Vec3f sp10;
    Obj *p;
    Cam *cam;
    s32 count;
    s32 found;
    s32 mode;
    s32 i;
    f32 t;

    if (*(u32 *)&D_801FB110 & 0xFFFF0000) {
        count = 0;
        found = 0;
        for (p = D_802904D4.next; p != (Obj *)&D_802904D4; p = p->next) {
            /* Written as a branch; cc1 if-converts it to andi/sltu/addu.
             * "count += (p->unk14 & 0x80) == 0" cannot reach that: see
             * do_store_flag in gcc-2.7.2.3 expr.c, which rewrites any
             * (x & pow2) == 0 used as a value into ((x >> n) ^ 1) & 1. */
            if (!(p->unk14 & 0x80)) {
                count++;
            }
            if (p == D_801EFCB4) {
                found = 1;
            }
        }
        if (count == 0) {
            return;
        }
        /* The loop above leaves p at the list head, which is where the walks
         * below start when the current selection is not in the list. */
        sp10 = D_8029030C;
        if (D_801FB111) {
            if (found) {
                for (p = D_802904D4.next; p != D_801EFCB4; p = p->next) {
                    ;
                }
            }
            while (p == (Obj *)&D_802904D4 || (p->unk14 & 0x80) ||
                   (p == D_801EFCB4 && count >= 2)) {
                p = p->next;
            }
        } else if (D_801FB110) {
            if (found) {
                for (p = D_802904D4.next; p != D_801EFCB4; p = p->prev) {
                    ;
                }
            }
            while (p == (Obj *)&D_802904D4 || (p->unk14 & 0x80) ||
                   (p == D_801EFCB4 && count >= 2)) {
                p = p->prev;
            }
        }
        D_801EFCB4 = p;
        mode = D_802903AC->unk04;
        if (mode == 3 || mode == 14) {
            cam = &D_8029F978;
            D_8029F9AC = D_801EFCB4->unkB4;
            if (D_801EFCB4->unk30 != NULL) {
                if (1.0f < D_801EFCB4->unk30->unk04) {
                    t = D_801EFCB4->unk30->unk04;
                } else {
                    t = 1.0f;
                }
                cam->unk34.y += cam->unk30 + D_801EFCB4->unk0C * D_801EFCB4->unk140 / t;
            } else {
                D_8029F9B0 += D_8029F9A8 + D_801EFCB4->unk0C;
            }
            cam->unk40 = cam->unk34;
            cam->unk58 = D_801ED3C4;
            cam->unk58.y -= D_801ED680;
            if (!(D_801EFCB4->unk14 & 4)) {
                /* Chained: the first store goes through a pointer, which
                 * wipes cse's memory table, so two statements reload
                 * cam->unkD8. */
                cam->unkD8->unk178 = cam->unkD8->unk17C = D_801EFCB4;
            }
        }
        cam = &D_802902D8;
        D_8029030C = D_801EFCB4->unkB4;
        if (D_801EFCB4->unk30 != NULL) {
            if (1.0f < D_801EFCB4->unk30->unk04) {
                t = D_801EFCB4->unk30->unk04;
            } else {
                t = 1.0f;
            }
            cam->unk34.y += cam->unk30 + D_801EFCB4->unk0C * D_801EFCB4->unk140 / t;
        } else {
            D_80290310 += D_80290308 + D_801EFCB4->unk0C;
        }
        cam->unk40 = cam->unk34;
        cam->unk58 = D_801ED3C4;
        cam->unk58.y -= D_801ED680;
        if (!(D_801EFCB4->unk14 & 4)) {
            cam->unkD8->unk178 = cam->unkD8->unk17C = D_801EFCB4;
        }
        /* Save the previous eye/target, then apply the delta the level moved
         * by. These two 12-byte copies are the unsolved part of this
         * function: cc1 makes each one a single movstrsi_internal insn of
         * priority 1 and sched1 plants it in the first FP-queue stall it
         * finds, instead of at the head of the block where the ROM has it.
         * Six statement orderings were measured; this is the best. */
        D_8028F920 = *(Vec3f *)&D_8028F914;
        D_8028FA0C = *(Vec3f *)&D_8028FA00;
        D_8028F914 -= sp10.x;
        D_8028F918 -= sp10.y;
        D_8028F91C -= sp10.z;
        D_8028FA00 -= sp10.x;
        D_8028FA04 -= sp10.y;
        D_8028FA08 -= sp10.z;
        D_8028F914 += D_8029030C.x;
        D_8028F918 += D_8029030C.y;
        D_8028F91C += D_8029030C.z;
        D_8028FA00 += D_8029030C.x;
        D_8028FA04 += D_8029030C.y;
        D_8028FA08 += D_8029030C.z;
    }
    if (D_801FB10A) {
        D_801EAA48[D_801EAB24].unk00 = D_801EAA48[D_801EAB24].unk04 = -1;
    }
    if (D_801FB108) {
        D_801EFCA0 = (D_801EFCA0 + 1) % 3;
    }
    if (D_801FB0EC) {
        if (D_801FB0D0 >= 0x10) {
            D_802978F4.x += 10.0;
        }
        if (D_801FB0D0 < -0xF) {
            D_802978F4.x -= 10.0;
        }
        if (D_801FB0D2 >= 0x10) {
            D_802978F4.z += 10.0;
        }
        if (D_801FB0D2 < -0xF) {
            D_802978F4.z -= 10.0;
        }
        if (D_801FB0EB) {
            D_802978F4.y += 10.0;
        }
        if (D_801FB0EA) {
            D_802978F4.y -= 10.0;
        }
    } else {
        if (D_801FB0D0 > 0) {
            D_802978E8.x += 10.0;
        }
        if (D_801FB0D0 < 0) {
            D_802978E8.x -= 10.0;
        }
        if (D_801FB0D2 > 0) {
            D_802978E8.z -= 10.0;
        }
        if (D_801FB0D2 < 0) {
            D_802978E8.z += 10.0;
        }
        if (D_801FB0EB) {
            D_802978E8.y += 10.0;
        }
        if (D_801FB0EA) {
            D_802978E8.y -= 10.0;
        }
    }
    D_802978F4.x = (D_802978F4.x < 10.0f) ? 10.0f : D_802978F4.x;
    D_802978F4.y = (D_802978F4.y < 10.0f) ? 10.0f : D_802978F4.y;
    D_802978F4.z = (D_802978F4.z < 10.0f) ? 10.0f : D_802978F4.z;
    if (D_801FB10C) {
        func_80177A14((D_80290428 - 1) % 61);
    }
    if (D_801FB0F1) {
        func_80189BE8(&D_802991A0, 0, 0.0f, 0.2f);
        func_80189BE8(&D_802991A0, 1, 0.0f, 0.2f);
    }
    if (D_801FB10D) {
        func_80177A14((D_80290428 + 1) % 61);
    }
    if (D_801FB0F2) {
        func_801B760C(&D_8029030C);
    }
    if (D_801FB0F3) {
        func_80189BE8(&D_802991A0, 0, -0.2f, 0.0f);
        func_80189BE8(&D_802991A0, 1, -0.2f, 0.0f);
    }
    if (D_80297BEC & 2) {
        if (D_801FAACA[D_80202218 * 400] != 0) {
            if (func_8015C4C8() == 0) {
                if (D_8029F9A4 != (Obj *)&D_802902D8) {
                    func_801963AC();
                    D_8029F9AC = D_8029030C;
                    D_8029F9B0 += D_8029F9A8 + 20.0f;
                    D_8029F9D0 = D_8029F9D4 = D_8029F9D8 = 0.0f;
                    /* 0x8029F9AC again, spelled through the camera struct.
                     * The ROM materialises that address into two different
                     * registers inside this one basic block, so the two
                     * references cannot be the same expression: cse merges
                     * them and the copy loses its own la. Same pattern as
                     * func_80188A5C in tools/MATCHING_GUIDE.md. */
                    D_8029F978.unk40 = D_8029F978.unk34;
                    D_801EFCFC = 0;
                    D_8029F9A0 = D_801ED934[D_8029F487].unk00;
                }
            }
        }
    }
    if (D_801FB10B) {
        if (D_801EEB60 == 0) {
            D_801EEB60 = 1;
            D_802903A8->unk04 /= 3.0f;
        } else {
            D_801EEB60 = 0;
            D_802903A8->unk04 *= 3.0f;
        }
    }
    cam = (D_802903AC->unk04 == 3) ? &D_8029F978 : &D_802902D8;
    if (D_801FB0EA) {
        if (D_801FB107) {
            if (D_801EC7F0 == 1) {
                *(s16 *)D_801FB260 = -1;
                D_801FB260 += 2;
                sprintf(D_802846F8, "c:\\n64\\oddballs\\incbins\\records\\%s.moo",
                        &D_801E6910[D_801E7531]);
                for (i = 0; i < strlen(D_802846F8); i++) {
                    if (D_802846F8[i] == ' ') {
                        D_802846F8[i] = '_';
                    }
                }
                D_801FAA18 = func_8010D4DC(D_802846F8, 0);
                /* Same local as the loop counter above. With a second local
                 * the ROM's registers are unreachable: the counter and
                 * loop.c's giv swap $s0/$s1 and the count lands in $a2.
                 * Measured -- see probe_func80180B78_loop.py. */
                i = D_801FB260 - D_801EC768;
                if (i & 0xF) {
                    /* Must be "+=". Written "i = i + 0x10 - i % 0x10" fold
                     * cancels the i against the one inside the expansion of
                     * %, giving (i/16)*16 + 16 and no subu pair. */
                    i += 0x10 - i % 0x10;
                }
                *(s32 *)D_801EC768 = i;
                func_8010D728(D_801FAA18, D_801EC768, i);
                func_8010D5FC(D_801FAA18);
                func_80141720(&D_801EC768);
                D_801EC7F0 = 0;
            }
            D_801E7530 = 1;
            D_8028F814 = 0;
            func_8011CCF0();
            return;
        }
    }
    if (D_801FB0F6) {
        cam->unk58.y += 2.0f;
        if (cam == &D_802902D8) {
            D_802903AC->unk04 = 1;
        }
    }
    if (D_801FB0F7) {
        cam->unk58.y -= 2.0f;
    }
    if (D_801FB109) {
        func_801AEC14();
    }
}

/* What is still wrong, and why. Measured per jal-delimited segment with
 * probe_func80180B78_segdiff.py:
 *
 *   seg 0   565/622   the block at 0x80181024 above. Same 77 instructions as
 *                     the ROM; the two struct copies sit in the middle of the
 *                     arithmetic instead of at the head.
 *   seg 9    87/124   the same thing for the copy at 0x801816AC: the
 *                     0x8029F9B8 <- 0x8029F9AC copy is hoisted above the
 *                     store to 0x8029F9B0.
 *   the other 16 segments are byte-exact.
 *
 * The mechanism, read off cc1 -da's x.i.sched trace: every FP temporary in
 * these blocks is a single-assignment pseudo, so adjust_priority promotes its
 * defining insn to LAUNCH_PRIORITY (0x7f000001) the moment it becomes ready.
 * The movstrsi copies stay at priority 1 and are taken only when the ready
 * list empties, which happens at an FP-queue stall in the middle of the
 * block. The one source-visible lever on that promotion is reg_n_sets, and
 * the ROM holds all six subtraction results live at once in six different FP
 * registers, which proves each one is its own pseudo. So the promotion cannot
 * be suppressed from the source.
 *
 * The other route would be a memory dependence pinning the copy, and that is
 * closed too: sched.c's true_dependence/anti_dependence fall through to
 * memrefs_conflict_p, which needs both MEMs to share a SYMBOL_REF. A copy
 * operand and a scalar store are different symbols by construction, and the
 * spellings that do share one (eight combinations, probe_func80180B78_seg9.py)
 * all score worse, because making the store a struct member costs it the
 * symbolic addressing the ROM has.
 *
 * Same class as func_80142A10 and func_801857D4: right instruction multiset,
 * right registers, emission order decided by sched1.
 */
