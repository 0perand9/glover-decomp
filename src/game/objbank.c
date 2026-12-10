/* The head of this object's .rodata run (run 25): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, as the two `#ident`
 * lines it came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "PR/os_message.h"
#include "actor.h"
#include "anim.h"
#include "assets.h"
#include "ball.h"
#include "bullet.h"
#include "draw.h"
#include "game.h"
#include "jalloc.h"
#include "landload.h"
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
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "PR/gbi.h"

/* THIS OBJECT'S INITIALISED GLOBAL: its .data, the one word at 0x801ED670
 * (glover.yaml; notes/DATA_HIGH_EXTENTS.md). The counter mdlRelocate
 * numbers the copies it names with (sprintf of "OFTC%d");
 * src/game/game.c resets it. include/variables.h declares it. */
s32 gOftcCount = 0;

/* THIS OBJECT'S UNINITIALISED GLOBAL (the part shown): the five object
 * banks, vram [0x8028F828, 0x8028F878) (notes/DATA_HIGH_EXTENTS.md). The
 * object's block starts on the 16-byte line at 0x8028F820; what fills the
 * eight bytes in front of the table nothing references, and they are not
 * defined. include/variables.h declares the table. */
ObjBank gObjBanks[5];

/* RUN 25'S OBJECT, WHOLE: vram [0x80150110, 0x80155B84), 15 functions.
 *
 * This file replaces src/code_8014FE88.c, whose declared head 0x8014FE88 is
 * 8 mod 16 and was one of the two UNALIGNED object starts
 * notes/TU_MAP.md condemns. Object starts in this ROM are 16-byte aligned
 * without exception -- 16 for 16 across every record-confirmed seam -- so
 * 0x8014FE88 could not have been one. texAnimatePalettes has moved into
 * src/game/texbank.c, which is run 24's object and carries the full
 * derivation; the summary is that the rcsid partition puts the 24/25 seam in
 * (0x8014FE4C, 0x80150A64], 0x80150110 is the only 16-aligned function start
 * in that window, and gPalAnimTex/gPalAnimTexCount are referenced by
 * texBanksInit/F510/FE88 and by nothing at or above 0x80150110, so the
 * three of them are one object.
 *
 * THE UPPER SEAM is record-proved and unchanged: the 12 bytes
 * "14000000 03000000 0A000000" at 0x80155B84 pad this object up to
 * 0x80155B90, where run 26's object (src/game/collide.c) begins.
 *
 * OPT LEVEL: -O0, measured for this object: `addu $fp,$sp,$zero`
 * (0x03A0F021) occurs 15 times in [0x80150110, 0x80155B90), once at the
 * head of each of the fifteen functions, and not once in
 * [0x80155B90, 0x8015C350) above it. That contrast is what proves the upper
 * seam; it says nothing about the lower one, because run 24's object is -O0
 * as well.
 *
 * BY FILL CLASS THIS SEAM IS ONLY A BET, and check_boundaries.py says so: it
 * reports SLOT, because texAnimatePalettes ends flush on the 16-byte line and the
 * lone zero word at 0x8015010C is its jr $ra's delay slot, not padding. No
 * fill was emitted here at all. Expect that row to keep reading SLOT; the
 * partition, the alignment rule and the closure argument are what make the
 * boundary a proof.
 *
 * RODATA: the declared subsegment (ROM 0x7908..0x7D60) is renamed with this
 * file. It remains a partial claim on run 25 -- the run's literals begin at
 * 0x78B4, not 0x7908 -- and is left that way deliberately.
 */




typedef struct Obj {
    s32 unk00;
    u8  name[0x10];
    S1 *unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    MdlSpr *unk2C;
    s32 unk30;
    struct Obj *unk34;
    struct Obj *unk38;
} Obj;












extern u8 D_802846F8[];

#define EMIT_80153588(vi, fld)                              \
    sp2C = sp28 + sp34->fld;                       \
    sp4C = sp50 + sp34->fld;                       \
    gVtxHead[vi].v.ob[0] = sp2C->x;              \
    gVtxHead[vi].v.ob[1] = sp2C->y;              \
    gVtxHead[vi].v.ob[2] = sp2C->z;              \
    gVtxHead[vi].v.flag = 0;                     \
    gVtxHead[vi].v.tc[0] = sp24->u;              \
    gVtxHead[vi].v.tc[1] = (sp24++)->v;          \
    gVtxHead[vi].v.cn[0] = sp4C->r;              \
    gVtxHead[vi].v.cn[1] = sp4C->g;              \
    gVtxHead[vi].v.cn[2] = sp4C->b;              \
    gVtxHead[vi].v.cn[3] = D_801EC879;

#define GVTXW0(n) ((((((n) * 3) << 10) | ((((n) * 3) << 4) - 1)) & 0xFFFF) | 0x04000000)
#define TRI1(v0, v1, v2) (((((v0) * 2) & 0xFF) << 16) | ((((v1) * 2) & 0xFF) << 8) | (((v2) * 2) & 0xFF))
#define EMIT(vi, fld)                              \
    sp2C = sp28 + sp34->fld;                       \
    gVtxHead[vi].v.ob[0] = sp2C->x;              \
    gVtxHead[vi].v.ob[1] = sp2C->y;              \
    gVtxHead[vi].v.ob[2] = sp2C->z;              \
    gVtxHead[vi].v.flag = 0;                     \
    gVtxHead[vi].v.tc[0] = sp24->u;              \
    gVtxHead[vi].v.tc[1] = (sp24++)->v;          \
    gVtxHead[vi].v.cn[0] = sp4C->r;              \
    gVtxHead[vi].v.cn[1] = sp4C->g;              \
    gVtxHead[vi].v.cn[2] = sp4C->b;              \
    gVtxHead[vi].v.cn[3] = D_801EC879;

extern Vtx *gVtxHead;

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern Gfx *gDisplayListHead;

extern u8 D_80106864[];



extern void osInvalDCache(void *addr, s32 len);
extern void osWritebackDCache(void *addr, s32 len);
extern void func_801D1C50(void *mb, s32 pri, s32 dir, void *devAddr, void *dramAddr, u32 size, void *mq);


/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern void memcpy(void *dst, void *src, s32 len);

extern s32 sprintf(void *buf, void *fmt, ...);
extern f32 func_801C4030(f32 arg0);




















/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void dlRelocate(u8 *arg0, s32 arg1, Obj *arg2);
void mdlRelocate(Obj *arg0, s32 arg1);
f32 meshRadius(Unk80151EC0 *arg0);
Unk80152220 *mdlFindNode(Unk80152220 *arg0, s32 arg1);
void meshDraw(MdlNode *arg0);
void func_80153588(MdlNode *arg0);
void texLoad(Texture *arg0);

s32 objReloc(s32 arg0, s32 arg1) {
    s32 v;

    v = arg0 & 0xFFFFFF;
    v = v + arg1;
    return v;
}


/* Relocates a model's display list in place: each G_VTX address, and each
 * G_SETTIMG operand, a texture key, replaced by the texture's pixels (ahead
 * of a G_SETTILE) or its palette (ahead of a G_RDPTILESYNC, the TLUT load).
 * For the models "gball", "cball", "GShinL", "GShinR" and the first
 * "gbl_bt" the operand's address is kept in a global as well. */
void dlRelocate(u8 *arg0, s32 arg1, Obj *arg2) {
    u8 *p;
    s32 t;
    s32 *pp;
    S3 *q;

    p = arg0;
    for (;;) {
        if (p[0] == 0xB8) {
            return;
        }
        switch (p[0]) {
        case 0x04:
            pp = (s32 *) (p + 4);
            t = *pp;
            t = objReloc(t, arg1);
            *pp = t;
            p = p + 8;
            break;
        case 0xFD:
            if (p[8] == 0xF5) {
                pp = (s32 *) (p + 4);
                t = *pp;
                texFind(&q, t, 1);
                if (q != 0) {
                    *pp = q->unk1C;
                }
                p = p + 0x38;
                if (arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029F438 = pp;
                } else if (arg2->name[0] == 'c' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029F45C = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'L' && arg2->name[6] == 0) {
                    D_8028FBB0[0] = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'R' && arg2->name[6] == 0) {
                    D_8028FBB0[1] = pp;
                } else if (D_8029F968 == 0 && arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'l' && arg2->name[3] == '_' && arg2->name[4] == 'b' && arg2->name[5] == 't' && arg2->name[6] == 0) {
                    D_8029F968 = pp;
                }
            } else if (p[8] == 0xE8) {
                pp = (s32 *) (p + 4);
                t = *pp;
                texFind(&q, t, 1);
                if (q != 0) {
                    *pp = q->unk20;
                }
                p = p + 0x30;
                if (arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029F96C = pp;
                } else if (arg2->name[0] == 'c' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029FA5C = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'L' && arg2->name[6] == 0) {
                    D_802902D0[0] = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'R' && arg2->name[6] == 0) {
                    D_802902D0[1] = pp;
                } else if (D_8029F5D0 == 0 && arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'l' && arg2->name[3] == '_' && arg2->name[4] == 'b' && arg2->name[5] == 't' && arg2->name[6] == 0) {
                    D_8029F5D0 = pp;
                }
            } else {
                p = p + 0x10;
            }
            break;
        default:
            p = p + 8;
            break;
        }
    }
}




void mdlRelocate(Obj *arg0, s32 arg1) {
    s32 sp;
    s32 i;
    u8 buf[16];

    sp = (s32) arg0->unk14;
    if (sp != 0) {
        arg0->unk14 = (S1 *) objReloc((s32) arg0->unk14, arg1);
        arg0->unk14->unk04 = objReloc(arg0->unk14->unk04, arg1);
        if (arg0->unk14->unk00 != 0) {
            arg0->unk14->unk08 = objReloc(arg0->unk14->unk08, arg1);
            if (arg0->unk14->unk0C != 0) {
                arg0->unk14->unk0C = objReloc(arg0->unk14->unk0C, arg1);
            }
            if (arg0->unk14->unk10 != 0) {
                arg0->unk14->unk10 = objReloc(arg0->unk14->unk10, arg1);
                sprintf(buf, "OFTC%d", gOftcCount++);
                arg0->unk14->unk14 = jalloc(arg0->unk14->unk00 * 12, 1, buf);
                memcpy((void *) arg0->unk14->unk14, (void *) arg0->unk14->unk10, arg0->unk14->unk00 * 12);
            }
            if (arg0->unk14->unk1C != 0) {
                arg0->unk14->unk1C = objReloc(arg0->unk14->unk1C, arg1);
            }
            if (arg0->unk14->unk20 != 0) {
                arg0->unk14->unk20 = (s32 *) objReloc((s32) arg0->unk14->unk20, arg1);
                for (i = 0; i < arg0->unk14->unk00; i++) {
                    texFind(&arg0->unk14->unk20[i], arg0->unk14->unk20[i], 1);
                }
            }
        }
        if (arg0->unk14->unk18 != 0) {
            arg0->unk14->unk18 = objReloc(arg0->unk14->unk18, arg1);
        }
    }
    sp = (s32) arg0->unk2C;
    if (sp != 0) {
        arg0->unk2C = (MdlSpr *) objReloc((s32) arg0->unk2C, arg1);
        for (i = 0; i < arg0->unk28; i++) {
            texFind(&arg0->unk2C[i], arg0->unk2C[i].unk00, 1);
        }
    }
    sp = arg0->unk18;
    if (sp != 0) {
        arg0->unk18 = objReloc(arg0->unk18, arg1);
    }
    sp = arg0->unk1C;
    if (sp != 0) {
        arg0->unk1C = objReloc(arg0->unk1C, arg1);
    }
    sp = arg0->unk20;
    if (sp != 0) {
        arg0->unk20 = objReloc(arg0->unk20, arg1);
    }
    sp = arg0->unk24;
    if (sp != 0) {
        arg0->unk24 = objReloc(arg0->unk24, arg1);
    }
    sp = (s32) arg0->unk34;
    if (sp != 0) {
        arg0->unk34 = (Obj *) objReloc((s32) arg0->unk34, arg1);
    }
    sp = (s32) arg0->unk38;
    if (sp != 0) {
        arg0->unk38 = (Obj *) objReloc((s32) arg0->unk38, arg1);
    }
    if (arg0->unk18 != 0) {
        dlRelocate(arg0->unk18, arg1, arg0);
    }
    if (arg0->unk34 != 0) {
        mdlRelocate(arg0->unk34, arg1);
    }
    if (arg0->unk38 != 0) {
        mdlRelocate(arg0->unk38, arg1);
    }
}

void objBankLoad(s32 arg0) {
    s32 sp10;
    u8 *sp14;
    u8 *sp18;
    s32 sp1C;
    s16 i;
    s16 j;
    s32 sp24;
    Unk80150EA4Obj *sp28;

    i = -1;
    j = 0;
    switch (arg0) {
    case 71:
        sp14 = D_B03CB680;
        sp18 = D_B03CFB40;
        sprintf(D_802846F8, "TWEEN");
        break;
    case 0:
        sp14 = D_B047D680;
        sp18 = D_B047DA80;
        sprintf(D_802846F8, "SYSTEM");
        break;
    case 67:
        sp14 = D_B0402540;
        sp18 = D_B040A540;
        sprintf(D_802846F8, "WAYROOM");
        break;
    case 66:
        sp14 = D_B046B180;
        sp18 = D_B047D680;
        sprintf(D_802846F8, "OUTRO");
        break;
    case 68:
        sp14 = D_B047DA80;
        sp18 = D_B0485880;
        sprintf(D_802846F8, "PRESENTATION");
        break;
    case 69:
        sp14 = D_B0485880;
        sp18 = D_B0492500;
        sprintf(D_802846F8, "FLYTHRU");
        break;
    case 65:
        sp14 = D_B03E15C0;
        sp18 = D_B0402540;
        sprintf(D_802846F8, "INTRO");
        break;
    case 64:
        sp14 = D_B037A100;
        sp18 = D_B037EF00;
        sprintf(D_802846F8, "HUB_SHARED");
        break;
    case 2:
        sp14 = D_B037EF00;
        sp18 = D_B038BC40;
        sprintf(D_802846F8, "HUB_PART1");
        break;
    case 3:
        sp14 = D_B040A540;
        sp18 = D_B0417340;
        sprintf(D_802846F8, "HUB_PART2");
        break;
    case 4:
        sp14 = D_B0417340;
        sp18 = D_B04239C0;
        sprintf(D_802846F8, "HUB_PART3");
        break;
    case 5:
        sp14 = D_B04239C0;
        sp18 = D_B0430040;
        sprintf(D_802846F8, "HUB_PART4");
        break;
    case 6:
        sp14 = D_B0430040;
        sp18 = D_B043C6C0;
        sprintf(D_802846F8, "HUB_PART5");
        break;
    case 7:
        sp14 = D_B043C6C0;
        sp18 = D_B0448D00;
        sprintf(D_802846F8, "HUB_PART6");
        break;
    case 8:
        sp14 = D_B0448D00;
        sp18 = D_B0455640;
        sprintf(D_802846F8, "HUB_PART7");
        break;
    case 9:
        sp14 = D_B0455640;
        sp18 = D_B0462040;
        sprintf(D_802846F8, "HUB_PART8");
        break;
    case 10:
        sp14 = D_B03DB380;
        sp18 = D_B03E15C0;
        sprintf(D_802846F8, "CAVE");
        break;
    case 11:
        sp14 = D_B0462040;
        sp18 = D_B0465DC0;
        sprintf(D_802846F8, "ASSAULT COURSE");
        break;
    case 1:
        sp14 = D_B02607C0;
        sp18 = D_B0282600;
        sprintf(D_802846F8, "GENERIC");
        break;
    case 12:
        sp14 = D_B0282600;
        sp18 = D_B0287700;
        sprintf(D_802846F8, "ATLANTIS_SHARED");
        break;
    case 13:
        sp14 = D_B0287700;
        sp18 = D_B028C700;
        sprintf(D_802846F8, "ATLANTIS_L1");
        break;
    case 14:
        sp14 = D_B028C700;
        sp18 = D_B0293680;
        sprintf(D_802846F8, "ATLANTIS_L2");
        break;
    case 15:
        sp14 = D_B0293680;
        sp18 = D_B02A0200;
        sprintf(D_802846F8, "ATLANTIS_L3A");
        break;
    case 17:
        sp14 = D_B02A0200;
        sp18 = D_B02B0440;
        sprintf(D_802846F8, "ATLANTIS_BOSS");
        break;
    case 18:
        sp14 = D_B02B0440;
        sp18 = D_B02B1B40;
        sprintf(D_802846F8, "ATLANTIS_BONUS");
        break;
    case 19:
        sp14 = D_B02B1B40;
        sp18 = D_B02B92C0;
        sprintf(D_802846F8, "CARNIVAL_SHARED");
        break;
    case 20:
        sp14 = D_B02B92C0;
        sp18 = D_B02C5980;
        sprintf(D_802846F8, "CARNIVAL_L1");
        break;
    case 21:
        sp14 = D_B02C5980;
        sp18 = D_B02CCA00;
        sprintf(D_802846F8, "CARNIVAL_L2A");
        break;
    case 23:
        sp14 = D_B02CCA00;
        sp18 = D_B02D6980;
        sprintf(D_802846F8, "CARNIVAL_L3A");
        break;
    case 25:
        sp14 = D_B02D6980;
        sp18 = D_B02E6540;
        sprintf(D_802846F8, "CARNIVAL_BOSS");
        break;
    case 26:
        sp14 = D_B02E6540;
        sp18 = D_B02E8BC0;
        sprintf(D_802846F8, "CARNIVAL_BONUS");
        break;
    case 38:
        sp14 = D_B02E8BC0;
        sp18 = D_B02EE880;
        sprintf(D_802846F8, "PIRATES_SHARED");
        break;
    case 39:
        sp14 = D_B02EE880;
        sp18 = D_B02F8580;
        sprintf(D_802846F8, "PIRATES_L1");
        break;
    case 40:
        sp14 = D_B02F8580;
        sp18 = D_B0304800;
        sprintf(D_802846F8, "PIRATES_L2A");
        break;
    case 43:
        sp14 = D_B038BC40;
        sp18 = D_B0396D80;
        sprintf(D_802846F8, "PIRATES_L3B");
        break;
    case 44:
        sp14 = D_B0304800;
        sp18 = D_B0314A40;
        sprintf(D_802846F8, "PIRATES_BOSS");
        break;
    case 45:
        sp14 = D_B0314A40;
        sp18 = D_B0316400;
        sprintf(D_802846F8, "PIRATES_BONUS");
        break;
    case 46:
        sp14 = D_B0316400;
        sp18 = D_B0320C80;
        sprintf(D_802846F8, "PREHISTORIC_SHARED");
        break;
    case 47:
        sp14 = D_B0320C80;
        sp18 = D_B0327DC0;
        sprintf(D_802846F8, "PREHISTORIC_L1A");
        break;
    case 49:
        sp14 = D_B0327DC0;
        sp18 = D_B0330840;
        sprintf(D_802846F8, "PREHISTORIC_L2A");
        break;
    case 52:
        sp14 = D_B0396D80;
        sp18 = D_B039E280;
        sprintf(D_802846F8, "PREHISTORIC_L3B");
        break;
    case 53:
        sp14 = D_B0330840;
        sp18 = D_B0337D80;
        sprintf(D_802846F8, "PREHISTORIC_BOSS");
        break;
    case 54:
        sp14 = D_B0337D80;
        sp18 = D_B033C5C0;
        sprintf(D_802846F8, "PREHISTORIC_BONUS");
        break;
    case 55:
        sp14 = D_B033C5C0;
        sp18 = D_B03458C0;
        sprintf(D_802846F8, "FORTRESS_SHARED");
        break;
    case 56:
        sp14 = D_B03458C0;
        sp18 = D_B0351400;
        sprintf(D_802846F8, "FORTRESS_L1A");
        break;
    case 58:
        sp14 = D_B0351400;
        sp18 = D_B035DDC0;
        sprintf(D_802846F8, "FORTRESS_L2A");
        break;
    case 61:
        sp14 = D_B035DDC0;
        sp18 = D_B0369000;
        sprintf(D_802846F8, "FORTRESS_L3B");
        break;
    case 63:
        sp14 = D_B0369000;
        sp18 = D_B036CBC0;
        sprintf(D_802846F8, "FORTRESS_BONUS");
        break;
    case 62:
        sp14 = D_B036CBC0;
        sp18 = D_B037A100;
        sprintf(D_802846F8, "FORTRESS_BOSS");
        break;
    case 27:
        sp14 = D_B03D3D80;
        sp18 = D_B03DB380;
        sprintf(D_802846F8, "OOTW_SHARED");
        break;
    case 29:
        sp14 = D_B039E280;
        sp18 = D_B03AB800;
        sprintf(D_802846F8, "OOTW_L2A");
        break;
    case 30:
        sp14 = D_B03AB800;
        sp18 = D_B03B4540;
        sprintf(D_802846F8, "OOTW_L2B");
        break;
    case 31:
        sp14 = D_B03B4540;
        sp18 = D_B03BF440;
        sprintf(D_802846F8, "OOTW_L3");
        break;
    case 33:
        sp14 = D_B03BF440;
        sp18 = D_B03CB680;
        sprintf(D_802846F8, "OOTW_BOSS1");
        break;
    case 35:
        sp14 = D_B03CFB40;
        sp18 = D_B03D3D80;
        sprintf(D_802846F8, "OOTW_BONUS");
        break;
    case 70:
        sp14 = D_B0465DC0;
        sp18 = D_B046B180;
        sprintf(D_802846F8, "TITLE_BANK");
        break;
    default:
        debugPrint(sprintf(gDebugBuf, "ERROR: no object bank specified....
"));
        for (;;) {
        }
        break;
    }
    sp1C = sp18 - sp14;
    sp10 = jalloc(DMAGetSize(sp14, sp18), 0, "ObjBank");
    DMAMemory(sp10, sp14, sp18);
    if (sp10 != 0) {
        debugPrint(sprintf(gDebugBuf, "Loaded object bank %s (size %d)
", D_802846F8, sp1C));
    } else {
        debugPrint(sprintf(gDebugBuf, "Unable to load object bank %s
", D_802846F8));
        return;
    }
    for (;;) {
        if (gObjBanks[++i].data == 0) {
            break;
        }
    }
    if (i >= 5) {
        debugPrint(sprintf(gDebugBuf, "ERROR:too many object banks
"));
        return;
    }
    gObjBanks[i].data = sp10;
    gObjBanks[i].entries = (ObjBankEntry *) sp10;
    j = 0;
    for (;;) {
        if (gObjBanks[i].entries[j].obj == 0) {
            break;
        }
        sp24 = (s32) gObjBanks[i].entries[j].obj;
        gObjBanks[i].entries[j].obj = (ActSkel *) objReloc(sp24, sp10);
        sp28 = (Unk80150EA4Obj *) gObjBanks[i].entries[j].obj;
        sp28->unk0C = objReloc(sp28->unk0C, sp10);
        if (sp28->unk18 != 0) {
            sp28->unk18 = objReloc(sp28->unk18, sp10);
            if (((Unk80150EA4Obj *) sp28->unk18)->unk48 != 0) {
                ((Unk80150EA4Obj *) sp28->unk18)->unk48 = objReloc(((Unk80150EA4Obj *) sp28->unk18)->unk48, sp10);
            }
        }
        mdlRelocate(sp28->unk0C, sp10);
        j++;
    }
    gObjBanks[i].count = j;
    if (arg0 == 0) {
        fadeCreate();
    }
}






f32 meshRadius(Unk80151EC0 *arg0) {
    s32 i;
    f32 max;
    f32 len;
    Vec3f *v;

    max = 0.0f;
    for (i = 0; i < arg0->nVerts; i++) {
        v = arg0->verts + i;
        len = func_801C4030((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
        if (len > max) {
            max = len;
        }
    }
    return max;
}



void objFind(ActSkel **out, s32 key, u8 *name, s32 verbose) {
    s32 i;
    s32 j;
    s32 x;

    for (i = 0; i < 5; i++) {
        if (gObjBanks[i].data != 0) {
            x = gObjBanks[i].unk00;
            for (j = 0; j < gObjBanks[i].count; j++) {
                if (gObjBanks[i].entries[j].id == key) {
                    *out = gObjBanks[i].entries[j].obj;
                    return;
                }
            }
        }
    }
    *out = NULL;
    if (name != 0) {
        if (verbose != 0) {
            debugPrint(sprintf(gDebugBuf, "Object '%s' not found\n", name));
            sprintf(gGameState[0].errorText, "LEVEL UNPLAYABLE - %s MISSING", name);
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "Whoops, object '%X' not found!\n", key));
        if (verbose != 0) {
            sprintf(gGameState[0].errorText, "LEVEL UNPLAYABLE - OBJECT MISSING");
        }
    }
    if (verbose != 0) {
        stopDrawing("fondobj");
        gGameState[0].mode = 0xD;
    }
    return;
}



Unk80152220 *mdlFindNode(Unk80152220 *arg0, s32 arg1) {
    Unk80152220 *node = NULL;

    node = arg0;
    if (node->unk00 == arg1) {
        return node;
    }
    if (arg0->child != NULL) {
        node = mdlFindNode(arg0->child, arg1);
        if ((node != NULL) && (node->unk00 == arg1)) {
            return node;
        }
    }
    if (arg0->next != NULL) {
        node = mdlFindNode(arg0->next, arg1);
        if ((node != NULL) && (node->unk00 == arg1)) {
            return node;
        }
    }
    return NULL;
}


void objFindNode(void **out, s32 arg1) {
    s32 i;
    s32 j;
    void *x;
    void *r;

    for (i = 0; i < 5; i++) {
        if (gObjBanks[i].data != 0) {
            for (j = 0; j < gObjBanks[i].count; j++) {
                x = gObjBanks[i].entries[j].obj->root;
                r = mdlFindNode(x, arg1);
                if (r != 0) {
                    *out = r;
                    return;
                }
            }
        }
    }
    *out = NULL;
    debugPrint(sprintf(gDebugBuf, "Whoops, object '%X' not found!\n", arg1));
}


s32 loadLandscape(s32 count) {
    u8 *p;
    s32 ret;
    s32 i;
    DmaWord size;

    p = D_B0492500;
    for (i = 0; i < count; i++) {
        osInvalDCache(&size, 4);
        osWritebackDCache(&size, 4);
        func_801D1C50(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, 0, 1);
        p = p + size.v;
        if (p >= D_B04D5890) {
            stopDrawing("loadlandscape");
            gGameState[0].mode = 0xD;
            sprintf(gGameState[0].errorText, "LEVEL UNPLAYABLE - NO LEV FILE");
            return 0;
        }
    }
    osInvalDCache(&size, 4);
    osWritebackDCache(&size, 4);
    func_801D1C50(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
    osRecvMesg(&gDmaMesgQ, 0, 1);
    ret = jalloc(DMAGetSize(p, p + size.v), 1, "LandData");
    DMAMemory(ret, p, p + size.v);
    return ret;
}



s32 loadRecord(s32 count) {
    u8 *p;
    s32 ret;
    s32 i;
    DmaWord size;

    p = D_B077BBE0;
    for (i = 0; i < count; i++) {
        osInvalDCache(&size, 4);
        osWritebackDCache(&size, 4);
        func_801D1C50(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, 0, 1);
        p = p + size.v;
        if (p >= D_B077DE20) {
            stopDrawing("loadrecord");
            gGameState[0].mode = 0xD;
            sprintf(gGameState[0].errorText, "LEVEL UNPLAYABLE - NO MOO FILE");
            return 0;
        }
    }
    osInvalDCache(&size, 4);
    osWritebackDCache(&size, 4);
    func_801D1C50(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
    osRecvMesg(&gDmaMesgQ, 0, 1);
    p = p + 4;
    ret = jalloc(size.v, 1, "RecKey");
    DMAMemory(ret, p, p + size.v);
    return ret;
}



void meshDraw(MdlNode *arg0) {
    s32 sp10;
    s32 sp14;
    s32 sp18;
    s32 sp1C;
    MdlMesh *sp20;
    Uv *sp24;
    Vec3f *sp28;
    Vec3f *sp2C;
    Tri *sp30;
    Tri *sp34;
    Vtx *sp38;
    s32 sp3C;
    s32 sp40;
    s32 sp44;
    s32 sp48;
    RGBA *sp4C;
    RGBA *sp50;
    Gfx *sp54;

    sp18 = 0;
    sp20 = arg0->mesh;
    sp24 = sp20->uvs;
    sp28 = sp20->verts;
    sp30 = sp20->tris;
    sp3C = sp20->count / 10;
    sp40 = sp20->count % 10;
    sp48 = 0;
    sp50 = sp20->unk0C;
    sp54 = gDisplayListHead++;
    sp54->w0 = 0xE7000000;
    sp54->w1 = 0;

    sp10 = 0;
    for (;;) {
        if (sp10 >= sp3C) {
            break;
        }
        sp38 = gVtxHead;
        sp14 = 0;
        for (;;) {
            if (sp14 >= 10) {
                break;
            }
            sp34 = sp30 + sp18;
            sp4C = sp50 + sp18;
            EMIT(0, v[0])
            EMIT(1, v[1])
            EMIT(2, v[2])
            sp18++;
            gVtxHead = gVtxHead + 3;
            sp14++;
        }
        sp54 = gDisplayListHead++;
        sp54->w0 = GVTXW0(10);
        sp54->w1 = (u32)sp38;
        sp1C = 0;
        for (;;) {
            if (sp1C >= 10) {
                break;
            }
            if (sp48 != *(arg0->mesh->textures + (sp1C + sp18) - 10)) {
                sp48 = *(arg0->mesh->textures + (sp1C + sp18) - 10);
                sp54 = gDisplayListHead++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp1C * 3 + 2, sp1C * 3, sp1C * 3 + 1);
            sp1C++;
        }
        sp10++;
    }

    sp38 = gVtxHead;
    sp14 = 0;
    for (;;) {
        if (sp14 >= sp40) {
            break;
        }
        sp34 = sp30 + sp18;
        sp4C = sp50 + sp18;
        EMIT(0, v[0])
        EMIT(1, v[1])
        EMIT(2, v[2])
        sp18++;
        gVtxHead = gVtxHead + 3;
        sp14++;
    }

    if (sp40 != 0) {
        sp18 = sp18 - sp40;
        sp54 = gDisplayListHead++;
        sp54->w0 = GVTXW0(sp40);
        sp54->w1 = (u32)sp38;
        sp44 = 0;
        sp10 = 0;
        for (;;) {
            if (sp10 >= sp40) {
                break;
            }
            if (sp48 != arg0->mesh->textures[sp18]) {
                sp48 = arg0->mesh->textures[sp18];
                sp54 = gDisplayListHead++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp44++, sp44++, sp44++);
            sp18++;
            sp10++;
        }
    }
}





/* meshDraw with the mesh's second colour set (+0x18) and a pipe sync after
 * each vertex load and at the end; mdlDrawNode uses it for nodes with flag 1.
 * What the second set is (colours or normals) the code does not show. */
void func_80153588(MdlNode *arg0) {
    s32 sp10;
    s32 sp14;
    s32 sp18;
    s32 sp1C;
    MdlMesh *sp20;
    Uv *sp24;
    Vec3f *sp28;
    Vec3f *sp2C;
    Tri *sp30;
    Tri *sp34;
    Vtx *sp38;
    s32 sp3C;
    s32 sp40;
    s32 sp44;
    s32 sp48;
    RGBA *sp4C;
    RGBA *sp50;
    Gfx *sp54;

    sp18 = 0;
    sp20 = arg0->mesh;
    sp24 = sp20->uvs;
    sp28 = sp20->verts;
    sp30 = sp20->tris;
    sp3C = sp20->count / 10;
    sp40 = sp20->count % 10;
    sp48 = 0;
    sp50 = sp20->colours2;
    sp54 = gDisplayListHead++;
    sp54->w0 = 0xE7000000;
    sp54->w1 = 0;

    sp10 = 0;
    for (;;) {
        if (sp10 >= sp3C) {
            break;
        }
        sp38 = gVtxHead;
        sp14 = 0;
        for (;;) {
            if (sp14 >= 10) {
                break;
            }
            sp34 = sp30 + sp18;
            EMIT_80153588(0, v[0])
            EMIT_80153588(1, v[1])
            EMIT_80153588(2, v[2])
            sp18++;
            gVtxHead = gVtxHead + 3;
            sp14++;
        }
        sp54 = gDisplayListHead++;
        sp54->w0 = GVTXW0(10);
        sp54->w1 = (u32)sp38;
        sp54 = gDisplayListHead++;
        sp54->w0 = 0xE7000000;
        sp54->w1 = 0;
        sp1C = 0;
        for (;;) {
            if (sp1C >= 10) {
                break;
            }
            if (sp48 != *(arg0->mesh->textures + (sp1C + sp18) - 10)) {
                sp48 = *(arg0->mesh->textures + (sp1C + sp18) - 10);
                sp54 = gDisplayListHead++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp1C * 3 + 2, sp1C * 3, sp1C * 3 + 1);
            sp1C++;
        }
        sp10++;
    }

    sp38 = gVtxHead;
    sp14 = 0;
    for (;;) {
        if (sp14 >= sp40) {
            break;
        }
        sp34 = sp30 + sp18;
        EMIT_80153588(0, v[0])
        EMIT_80153588(1, v[1])
        EMIT_80153588(2, v[2])
        sp18++;
        gVtxHead = gVtxHead + 3;
        sp14++;
    }

    if (sp40 != 0) {
        sp18 = sp18 - sp40;
        sp54 = gDisplayListHead++;
        sp54->w0 = GVTXW0(sp40);
        sp54->w1 = (u32)sp38;
        sp44 = 0;
        sp10 = 0;
        for (;;) {
            if (sp10 >= sp40) {
                break;
            }
            if (sp48 != arg0->mesh->textures[sp18]) {
                sp48 = arg0->mesh->textures[sp18];
                sp54 = gDisplayListHead++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp44++, sp44++, sp44++);
            sp18++;
            sp10++;
        }
    }
    sp54 = gDisplayListHead++;
    sp54->w0 = 0xE7000000;
    sp54->w1 = 0;
}





/* gDPLoadTextureBlock by the texture's pixel size, a 16-bit block load or an
 * 8- or 4-bit one behind a gDPLoadTLUT of its palette; the tile mirrors in s
 * and t while D_801EC7EC is set. */
void texLoad(Texture *arg0) {
    Gfx *gfx;

    if (arg0 == 0) {
        return;
    }
    switch (arg0->siz) {

    case 2:
        gfx = gDisplayListHead++;
        gfx->w0 = 0xBA000E02;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (1 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(arg0->width * arg0->height - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->width * 2 / 8) - 1) / MAX(1, arg0->width * 2 / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF5000000 | ((arg0->fmt & 7) << 21) | 0x00100000 | (((arg0->width * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (1 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->width - 1) << 2) & 0xFFF) << 12 | (((arg0->height - 1) << 2) & 0xFFF);
        } else {
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (0 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(arg0->width * arg0->height - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->width * 2 / 8) - 1) / MAX(1, arg0->width * 2 / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF5000000 | ((arg0->fmt & 7) << 21) | 0x00100000 | (((arg0->width * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (0 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->width - 1) << 2) & 0xFFF) << 12 | (((arg0->height - 1) << 2) & 0xFFF);
        }
        break;
    case 1:
        gfx = gDisplayListHead++;
        gfx->w0 = 0xBA000E02;
        gfx->w1 = 0x8000;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xFD100000;
        gfx->w1 = arg0->palette;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xE8000000;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xF5000100;
        gfx->w1 = 0x07000000;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xE6000000;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xF0000000;
        gfx->w1 = 0x073FC000;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xE7000000;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (1 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->width * arg0->height + 1) >> 1) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->width / 8) - 1) / MAX(1, arg0->width / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF5000000 | ((arg0->fmt & 7) << 21) | 0x00080000 | (((arg0->width + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (1 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->width - 1) << 2) & 0xFFF) << 12 | (((arg0->height - 1) << 2) & 0xFFF);
        } else {
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (0 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->width * arg0->height + 1) >> 1) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->width / 8) - 1) / MAX(1, arg0->width / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF5000000 | ((arg0->fmt & 7) << 21) | 0x00080000 | (((arg0->width + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (0 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->width - 1) << 2) & 0xFFF) << 12 | (((arg0->height - 1) << 2) & 0xFFF);
        }
        break;
    case 0:
        gfx = gDisplayListHead++;
        gfx->w0 = 0xBA000E02;
        gfx->w1 = 0x8000;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xFD100000;
        gfx->w1 = arg0->palette;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xE8000000;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xF5000100;
        gfx->w1 = 0x07000000;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xE6000000;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xF0000000;
        gfx->w1 = 0x0703C000;
        gfx = gDisplayListHead++;
        gfx->w0 = 0xE7000000;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (1 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->width * arg0->height + 3) >> 2) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->width / 16) - 1) / MAX(1, arg0->width / 16)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF5000000 | ((arg0->fmt & 7) << 21) | 0x00000000 | (((arg0->width / 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (1 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->width - 1) << 2) & 0xFFF) << 12 | (((arg0->height - 1) << 2) & 0xFFF);
        } else {
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = ((arg0->fmt & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (0 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->width * arg0->height + 3) >> 2) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->width / 16) - 1) / MAX(1, arg0->width / 16)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF5000000 | ((arg0->fmt & 7) << 21) | 0x00000000 | (((arg0->width / 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((arg0->maskt & 0xF) << 14) | 0 | (0 << 8) | ((arg0->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->width - 1) << 2) & 0xFFF) << 12 | (((arg0->height - 1) << 2) & 0xFFF);
        }
        break;
    }
}


void stopDrawing(s32 arg0) {
    if (gDrawRequest == 1) {
        debugPrint(sprintf(gDebugBuf, "Stop Drawing Requested from '%s'\n", arg0));
    }
    gDrawRequest = 0;
    for (;;) {
        if (gDrawActive != 1) {
            break;
        }
    }
    gDrawStopped = 1;
}


void startDrawing(s32 arg0) {
    if (gDrawRequest == 0) {
        debugPrint(sprintf(gDebugBuf, "Start Drawing Requested from '%s'\n", arg0));
    }
    gDrawRequest = 1;
    for (;;) {
        if (gDrawActive != 0) {
            break;
        }
    }
    gDrawStopped = 0;
    D_801EC7A7 = 0;
}

