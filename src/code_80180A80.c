#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

/* One node of the level script's path/link tree. func_80181FC4 walks it. */
typedef struct PathNode {
    /* 0x00 */ u8 pad00[0x32];
    /* 0x32 */ u16 flags;
    /* 0x34 */ struct PathNode *unk34;
    /* 0x38 */ struct PathNode *unk38;
} PathNode;

typedef struct Holder {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ PathNode *unk0C;
} Holder;

typedef struct Actor {
    /* 0x00 */ u8 pad00[0xC8];
    /* 0xC8 */ Holder *unkC8;
} Actor;

/* A 0x36-byte BMP file header, written out verbatim; func_80181B4C only ever
 * copies the template at D_80108AA0 into a local and writes it to the file. */
typedef struct BmpHdr {
    u8 b[0x36];
} BmpHdr;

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

extern u16 D_80092030[];
extern BmpHdr D_80108AA0;
extern char D_80108AD8[];
extern char D_80108AE0[];
extern char D_80108AF4[];
extern char D_80108B08[];
extern char D_80108B18[];
extern char D_80108B20[];
extern char D_80108B40[];
extern s32 D_80297BEC;
extern s32 D_8028FB6C;
extern u8 D_801EC7D2;
extern f32 D_8028F958;
extern f32 D_8028F95C;
extern Vec3f D_8028F914;
extern Vec3f D_8028FA00;
extern u8 D_801EC7A8;
extern s32 D_801EFCB8;
extern s32 D_801EFCBC;
extern u8 D_8025D578[];

/* --- func_80180B78 (debug/free camera) --- */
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
extern Vec3f D_801ED3C4;
extern f32 D_801ED680;

extern Rec D_801EAA48[];
extern s16 D_801EAB24;
extern u8 D_801EFCA0;
extern Vec3f D_802978E8;
extern Vec3f D_802978F4;
extern s32 D_80290428;
extern Group D_802991A0;
extern u8 D_80202218;
extern u8 D_801FAACA[];
extern Obj *D_8029F9A4;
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

extern u32 strlen(const char *s);
extern void func_80177A14(u8 arg0);
extern void func_80189BE8(Group *g, s32 id, f32 du, f32 dv);
extern void func_801B760C(Vec3f *v);
extern s32 func_8015C4C8(void);
extern void func_801963AC(void);
extern void func_80141720(u8 **p);
extern void func_8011CCF0(void);
extern void func_801AEC14(void);

extern void func_8012643C(void);
extern void func_801BC43C(void);
extern void func_8011BCB8(void);
extern void func_8014915C(Vec3f *dst, Vec3f *src, f32 arg2, s32 arg3);
extern void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
extern void func_80155A44(char *s);
extern void func_80155AE4(char *s);
extern s32 func_8010D4DC(char *name, s32 mode);
extern void func_8010D728(s32 fd, void *buf, s32 n);
extern void func_8010D5FC(s32 fd);
extern void func_80139D70(s32 arg0);
extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_8015CB44(void);
extern void func_8015C840(Actor *actor);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_80180B78(void);
void func_80181A40(u8 *buf, u32 count, u32 stride);
void func_80181B4C(void);
void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2);
void func_80181FC4(PathNode *node);
void func_80182018(Actor *actor);

/* The head of this object's .rodata run (rcsid run 34, ROM 0x99D0..0x9BA0):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration and drops it
 * wherever its own ordering falls -- here it lands *after* func_80180A80,
 * whose migrated literal D_801089F4 sits 0x24 bytes later in the ROM. It has
 * to lead the file's rodata by hand or every later literal in the run is
 * emitted 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_801089D0.s")

/* Per-frame entry point for this object: run the script update, then service
 * the two subsystems, then re-derive the listener position at D_8028FA00 --
 * 100 units straight out along z, pitched by -D_8028F958 and yawed by
 * D_8028F95C, offset from the camera at D_8028F914. Skipped entirely while
 * D_8028FB6C or D_801EC7D2 is set. The 100.0f is this function's own pooled
 * literal (D_801089F4 in run 34). */
void func_80180A80(void) {
    Vec3f sp10;

    func_80180B78();
    func_8012643C();
    func_801BC43C();
    if (D_80297BEC & 0x20) {
        func_8011BCB8();
    }
    if (D_8028FB6C == 0 && D_801EC7D2 == 0) {
        sp10.x = 0.0f;
        sp10.y = 0.0f;
        sp10.z = 100.0f;
        func_8014915C(&sp10, &sp10, -D_8028F958, 0);
        func_801490AC(&sp10, &sp10, D_8028F95C);
        D_8028FA00.x = D_8028F914.x + sp10.x;
        D_8028FA00.y = D_8028F914.y + sp10.y;
        D_8028FA00.z = D_8028F914.z + sp10.z;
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
        (&D_8028F914)[1] = D_8028F914;
        (&D_8028FA00)[1] = D_8028FA00;
        D_8028F914.x -= sp10.x;
        D_8028F914.y -= sp10.y;
        D_8028F914.z -= sp10.z;
        D_8028FA00.x -= sp10.x;
        D_8028FA00.y -= sp10.y;
        D_8028FA00.z -= sp10.z;
        D_8028F914.x += D_8029030C.x;
        D_8028F914.y += D_8029030C.y;
        D_8028F914.z += D_8029030C.z;
        D_8028FA00.x += D_8029030C.x;
        D_8028FA00.y += D_8029030C.y;
        D_8028FA00.z += D_8029030C.z;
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
                    cam = &D_8029F978;
                    cam->unk34 = D_8029030C;
                    cam->unk34.y += cam->unk30 + 20.0f;
                    cam->unk58.x = cam->unk58.y = cam->unk58.z = 0.0f;
                    cam->unk40 = cam->unk34;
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

void func_80181A40(u8 *buf, u32 count, u32 stride) {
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
                     D_801EFCB8;
        }
    }
}

/* func_80181B4C's eight strings. It is already C and names them as externs, so
 * migration cannot attach them to any .s and they have to be emitted from here,
 * between func_80181A40 (which pools nothing) and func_80181B4C itself, in
 * ascending rodata address order. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AA0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B08.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B20.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B40.s")

void func_80181B4C(void) {
    char name[16];
    u8 line[320 * 4];
    BmpHdr hdr;
    u16 *fb;
    s32 fd;
    s32 x;
    s32 y;
    s32 i;
    u16 c;
    s32 t;

    fb = D_80092030;
    hdr = D_80108AA0;
    func_80155A44(D_80108AD8);
    D_801EC7A8 = 1;
    func_80139D70(sprintf(D_8025D578, D_80108AE0));
    func_80139D70(sprintf(D_8025D578, D_80108AF4));
    sprintf(name, D_80108B08, D_801EFCBC++);
    fd = func_8010D4DC(name, 0);
    if (fd == -1) {
        func_80155AE4(D_80108B18);
        func_80139D70(sprintf(D_8025D578, D_80108B20));
        return;
    }
    func_8010D728(fd, &hdr, 0x36);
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
        func_8010D728(fd, line, 0x3C0);
    }
    func_8010D5FC(fd);
    D_801EC7A8 = 0;
    func_80155AE4(D_80108B40);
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

/* Run 34's trailing alignment pad, ROM 0x9B9C (vram 0x80108B9C, one zero
 * word). WHY IT IS NEEDED: func_80181DC8's 17-entry pool ends at 0x80108B9C
 * and run 35's object starts its .rodata at the 16-aligned 0x80108BA0. The
 * original linker produced the gap from the next object's 16-byte section
 * alignment; splat's script has SUBALIGN(1), which discards that, so while
 * this function was GLOBAL_ASM the zero word came from its migrated .s and
 * now that it is C nothing emits it -- without this the whole ROM above it
 * shifts down 4 bytes (measured: D_80108BA0 linked at 0x80108B9C).
 * An `.align 4` in .rdata is CONTENT, not an attribute, so gas lays the fill
 * into the section and it survives SUBALIGN(1) -- the same mechanism as
 * fixup_asm's --pad-rodata16 (devmgr.c, sirawdma.c), but kept inside this
 * file so the landing needs no Makefile change. (Measured equivalent: removing
 * this and adding `build/src/code_80180A80.c.o: FIXUPFLAGS := --pad-rodata16`
 * to the Makefile also verifies.) WHY HERE: it must sit AFTER
 * func_80181DC8, the last function in the object that pools anything (the
 * two below pool nothing), so the pad follows that pool; the object's rodata
 * starts at 0x801089D0, 16-aligned, so aligning the running offset to 16 is
 * exactly aligning the address to 0x80108BA0. */
asm(".rdata\n\t.align\t4\n\t.text");

void func_80181FC4(PathNode *node) {
    node->flags |= 2;
    if (node->unk34 != NULL) {
        func_80181FC4(node->unk34);
    }
    if (node->unk38 != NULL) {
        func_80181FC4(node->unk38);
    }
}

void func_80182018(Actor *actor) {
    PathNode *node;

    func_8015CB44();
    if (actor->unkC8 != NULL) {
        node = actor->unkC8->unk0C;
        node->flags |= 2;
        if (node->unk34 != NULL) {
            func_80181FC4(node->unk34);
        }
        if (node->unk38 != NULL) {
            func_80181FC4(node->unk38);
        }
    }
    func_8015C840(actor);
}
