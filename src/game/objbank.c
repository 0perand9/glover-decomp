/*
 * Object banks, models and their drawing. An object bank is one ROM range
 * of models ("ObjBank"), DMA'd whole and relocated in place: every node of
 * every model (mdlRelocate), its display list (dlRelocate) and its textures
 * (texFind). Up to OBJ_BANK_SLOTS are loaded at a time (gObjBanks); objFind
 * looks a model up by the crcString of its name. Also here: the level file
 * and record loaders (loadLandscape "LandData", loadRecord "RecKey"), the
 * mesh drawers (meshDraw, meshDrawColour2), the texture loader texLoad, and
 * stopDrawing / startDrawing, the handshake with the graphics thread.
 *
 * Object boundaries and measurements: notes/matching/objbank.md.
 */
/* run 25 opens with this pair: it stays ahead of everything that emits rodata */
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

/* This object's .data: the counter mdlRelocate numbers its "OFTC%d" copies
 * with (game.c resets it). */
s32 gOftcCount = 0;

/* This object's .bss (the part shown): the bank slots. */
ObjBank gObjBanks[OBJ_BANK_SLOTS];

/* A model node as the relocation code sees it (all words). */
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

#define GVTXW0(n) ((((((n) * 3) << 10) | ((((n) * 3) << 4) - 1)) & 0xFFFF) | (G_VTX << 24))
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

extern void osInvalDCache(void *addr, s32 len);
extern void osWritebackDCache(void *addr, s32 len);
extern void osPiStartDma(void *mb, s32 pri, s32 dir, void *devAddr, void *dramAddr, u32 size, void *mq);


/* Not <string.h>'s prototype, which this cc1 would expand inline
 * (notes/matching/objbank.md). */
extern void memcpy(void *dst, void *src, s32 len);

extern s32 sprintf(void *buf, void *fmt, ...);
extern f32 sqrtf(f32 arg0);

static void dlRelocate(u8 *dl, s32 base, Obj *node);
static void mdlRelocate(Obj *node, s32 base);
static f32 meshRadius(Unk80151EC0 *mesh);

/* A bank offset (the low 24 bits) made a pointer into the bank at `base`. */
static s32 objReloc(s32 offset, s32 base) {
    s32 v;

    v = offset & 0xFFFFFF;
    v = v + base;
    return v;
}


/* Relocates a model's display list in place: each G_VTX address, and each
 * G_SETTIMG operand, a texture key, replaced by the texture's pixels (ahead
 * of a G_SETTILE) or its palette (ahead of a G_RDPTILESYNC, the TLUT load).
 * For the models "gball", "cball", "GShinL", "GShinR" and the first
 * "gbl_bt" the operand's address is kept in a global as well. */
static void dlRelocate(u8 *dl, s32 base, Obj *node) {
    u8 *p;
    s32 t;
    s32 *pp;
    Texture *q;

    p = dl;
    for (;;) {
        if (p[0] == 0xB8) {
            return;
        }
        switch (p[0]) {
        case 0x04:
            pp = (s32 *) (p + 4);
            t = *pp;
            t = objReloc(t, base);
            *pp = t;
            p = p + 8;
            break;
        case 0xFD:
            if (p[8] == 0xF5) {
                pp = (s32 *) (p + 4);
                t = *pp;
                texFind(&q, t, 1);
                if (q != 0) {
                    *pp = q->pixels;
                }
                p = p + 0x38;
                if (node->name[0] == 'g' && node->name[1] == 'b' && node->name[2] == 'a' && node->name[3] == 'l' && node->name[4] == 'l' && node->name[5] == 0) {
                    D_8029F438 = pp;
                } else if (node->name[0] == 'c' && node->name[1] == 'b' && node->name[2] == 'a' && node->name[3] == 'l' && node->name[4] == 'l' && node->name[5] == 0) {
                    D_8029F45C = pp;
                } else if (node->name[0] == 'G' && node->name[1] == 'S' && node->name[2] == 'h' && node->name[3] == 'i' && node->name[4] == 'n' && node->name[5] == 'L' && node->name[6] == 0) {
                    D_8028FBB0[0] = pp;
                } else if (node->name[0] == 'G' && node->name[1] == 'S' && node->name[2] == 'h' && node->name[3] == 'i' && node->name[4] == 'n' && node->name[5] == 'R' && node->name[6] == 0) {
                    D_8028FBB0[1] = pp;
                } else if (D_8029F968 == 0 && node->name[0] == 'g' && node->name[1] == 'b' && node->name[2] == 'l' && node->name[3] == '_' && node->name[4] == 'b' && node->name[5] == 't' && node->name[6] == 0) {
                    D_8029F968 = pp;
                }
            } else if (p[8] == 0xE8) {
                pp = (s32 *) (p + 4);
                t = *pp;
                texFind(&q, t, 1);
                if (q != 0) {
                    *pp = q->palette;
                }
                p = p + 0x30;
                if (node->name[0] == 'g' && node->name[1] == 'b' && node->name[2] == 'a' && node->name[3] == 'l' && node->name[4] == 'l' && node->name[5] == 0) {
                    D_8029F96C = pp;
                } else if (node->name[0] == 'c' && node->name[1] == 'b' && node->name[2] == 'a' && node->name[3] == 'l' && node->name[4] == 'l' && node->name[5] == 0) {
                    D_8029FA5C = pp;
                } else if (node->name[0] == 'G' && node->name[1] == 'S' && node->name[2] == 'h' && node->name[3] == 'i' && node->name[4] == 'n' && node->name[5] == 'L' && node->name[6] == 0) {
                    D_802902D0[0] = pp;
                } else if (node->name[0] == 'G' && node->name[1] == 'S' && node->name[2] == 'h' && node->name[3] == 'i' && node->name[4] == 'n' && node->name[5] == 'R' && node->name[6] == 0) {
                    D_802902D0[1] = pp;
                } else if (D_8029F5D0 == 0 && node->name[0] == 'g' && node->name[1] == 'b' && node->name[2] == 'l' && node->name[3] == '_' && node->name[4] == 'b' && node->name[5] == 't' && node->name[6] == 0) {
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

/* Relocate one model node and, recursively, its children and siblings. */
static void mdlRelocate(Obj *node, s32 base) {
    s32 sp;
    s32 i;
    u8 buf[16];

    sp = (s32) node->unk14;
    if (sp != 0) {
        node->unk14 = (S1 *) objReloc((s32) node->unk14, base);
        node->unk14->unk04 = objReloc(node->unk14->unk04, base);
        if (node->unk14->unk00 != 0) {
            node->unk14->unk08 = objReloc(node->unk14->unk08, base);
            if (node->unk14->unk0C != 0) {
                node->unk14->unk0C = objReloc(node->unk14->unk0C, base);
            }
            if (node->unk14->unk10 != 0) {
                node->unk14->unk10 = objReloc(node->unk14->unk10, base);
                sprintf(buf, "OFTC%d", gOftcCount++);
                node->unk14->unk14 = jalloc(node->unk14->unk00 * 12, 1, buf);
                memcpy((void *) node->unk14->unk14, (void *) node->unk14->unk10, node->unk14->unk00 * 12);
            }
            if (node->unk14->unk1C != 0) {
                node->unk14->unk1C = objReloc(node->unk14->unk1C, base);
            }
            if (node->unk14->unk20 != 0) {
                node->unk14->unk20 = (Texture **) objReloc((s32) node->unk14->unk20, base);
                for (i = 0; i < node->unk14->unk00; i++) {
                    texFind(&node->unk14->unk20[i], (s32) node->unk14->unk20[i], 1);
                }
            }
        }
        if (node->unk14->unk18 != 0) {
            node->unk14->unk18 = objReloc(node->unk14->unk18, base);
        }
    }
    sp = (s32) node->unk2C;
    if (sp != 0) {
        node->unk2C = (MdlSpr *) objReloc((s32) node->unk2C, base);
        for (i = 0; i < node->unk28; i++) {
            texFind(&node->unk2C[i].unk00, (s32) node->unk2C[i].unk00, 1);
        }
    }
    sp = node->unk18;
    if (sp != 0) {
        node->unk18 = objReloc(node->unk18, base);
    }
    sp = node->unk1C;
    if (sp != 0) {
        node->unk1C = objReloc(node->unk1C, base);
    }
    sp = node->unk20;
    if (sp != 0) {
        node->unk20 = objReloc(node->unk20, base);
    }
    sp = node->unk24;
    if (sp != 0) {
        node->unk24 = objReloc(node->unk24, base);
    }
    sp = (s32) node->unk34;
    if (sp != 0) {
        node->unk34 = (Obj *) objReloc((s32) node->unk34, base);
    }
    sp = (s32) node->unk38;
    if (sp != 0) {
        node->unk38 = (Obj *) objReloc((s32) node->unk38, base);
    }
    if (node->unk18 != 0) {
        dlRelocate(node->unk18, base, node);
    }
    if (node->unk34 != 0) {
        mdlRelocate(node->unk34, base);
    }
    if (node->unk38 != 0) {
        mdlRelocate(node->unk38, base);
    }
}

/* DMA object bank `bank` into a free slot and relocate its models. */
void objBankLoad(s32 bank) {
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
    switch (bank) {
    case OBJ_BANK_TWEEN:
        sp14 = D_B03CB680;
        sp18 = D_B03CFB40;
        sprintf(D_802846F8, "TWEEN");
        break;
    case OBJ_BANK_SYSTEM:
        sp14 = D_B047D680;
        sp18 = D_B047DA80;
        sprintf(D_802846F8, "SYSTEM");
        break;
    case OBJ_BANK_WAYROOM:
        sp14 = D_B0402540;
        sp18 = D_B040A540;
        sprintf(D_802846F8, "WAYROOM");
        break;
    case OBJ_BANK_OUTRO:
        sp14 = D_B046B180;
        sp18 = D_B047D680;
        sprintf(D_802846F8, "OUTRO");
        break;
    case OBJ_BANK_PRESENTATION:
        sp14 = D_B047DA80;
        sp18 = D_B0485880;
        sprintf(D_802846F8, "PRESENTATION");
        break;
    case OBJ_BANK_FLYTHRU:
        sp14 = D_B0485880;
        sp18 = D_B0492500;
        sprintf(D_802846F8, "FLYTHRU");
        break;
    case OBJ_BANK_INTRO:
        sp14 = D_B03E15C0;
        sp18 = D_B0402540;
        sprintf(D_802846F8, "INTRO");
        break;
    case OBJ_BANK_HUB_SHARED:
        sp14 = D_B037A100;
        sp18 = D_B037EF00;
        sprintf(D_802846F8, "HUB_SHARED");
        break;
    case OBJ_BANK_HUB_PART1:
        sp14 = D_B037EF00;
        sp18 = D_B038BC40;
        sprintf(D_802846F8, "HUB_PART1");
        break;
    case OBJ_BANK_HUB_PART2:
        sp14 = D_B040A540;
        sp18 = D_B0417340;
        sprintf(D_802846F8, "HUB_PART2");
        break;
    case OBJ_BANK_HUB_PART3:
        sp14 = D_B0417340;
        sp18 = D_B04239C0;
        sprintf(D_802846F8, "HUB_PART3");
        break;
    case OBJ_BANK_HUB_PART4:
        sp14 = D_B04239C0;
        sp18 = D_B0430040;
        sprintf(D_802846F8, "HUB_PART4");
        break;
    case OBJ_BANK_HUB_PART5:
        sp14 = D_B0430040;
        sp18 = D_B043C6C0;
        sprintf(D_802846F8, "HUB_PART5");
        break;
    case OBJ_BANK_HUB_PART6:
        sp14 = D_B043C6C0;
        sp18 = D_B0448D00;
        sprintf(D_802846F8, "HUB_PART6");
        break;
    case OBJ_BANK_HUB_PART7:
        sp14 = D_B0448D00;
        sp18 = D_B0455640;
        sprintf(D_802846F8, "HUB_PART7");
        break;
    case OBJ_BANK_HUB_PART8:
        sp14 = D_B0455640;
        sp18 = D_B0462040;
        sprintf(D_802846F8, "HUB_PART8");
        break;
    case OBJ_BANK_CAVE:
        sp14 = D_B03DB380;
        sp18 = D_B03E15C0;
        sprintf(D_802846F8, "CAVE");
        break;
    case OBJ_BANK_ASSAULT_COURSE:
        sp14 = D_B0462040;
        sp18 = D_B0465DC0;
        sprintf(D_802846F8, "ASSAULT COURSE");
        break;
    case OBJ_BANK_GENERIC:
        sp14 = D_B02607C0;
        sp18 = D_B0282600;
        sprintf(D_802846F8, "GENERIC");
        break;
    case OBJ_BANK_ATLANTIS_SHARED:
        sp14 = D_B0282600;
        sp18 = D_B0287700;
        sprintf(D_802846F8, "ATLANTIS_SHARED");
        break;
    case OBJ_BANK_ATLANTIS_L1:
        sp14 = D_B0287700;
        sp18 = D_B028C700;
        sprintf(D_802846F8, "ATLANTIS_L1");
        break;
    case OBJ_BANK_ATLANTIS_L2:
        sp14 = D_B028C700;
        sp18 = D_B0293680;
        sprintf(D_802846F8, "ATLANTIS_L2");
        break;
    case OBJ_BANK_ATLANTIS_L3A:
        sp14 = D_B0293680;
        sp18 = D_B02A0200;
        sprintf(D_802846F8, "ATLANTIS_L3A");
        break;
    case OBJ_BANK_ATLANTIS_BOSS:
        sp14 = D_B02A0200;
        sp18 = D_B02B0440;
        sprintf(D_802846F8, "ATLANTIS_BOSS");
        break;
    case OBJ_BANK_ATLANTIS_BONUS:
        sp14 = D_B02B0440;
        sp18 = D_B02B1B40;
        sprintf(D_802846F8, "ATLANTIS_BONUS");
        break;
    case OBJ_BANK_CARNIVAL_SHARED:
        sp14 = D_B02B1B40;
        sp18 = D_B02B92C0;
        sprintf(D_802846F8, "CARNIVAL_SHARED");
        break;
    case OBJ_BANK_CARNIVAL_L1:
        sp14 = D_B02B92C0;
        sp18 = D_B02C5980;
        sprintf(D_802846F8, "CARNIVAL_L1");
        break;
    case OBJ_BANK_CARNIVAL_L2A:
        sp14 = D_B02C5980;
        sp18 = D_B02CCA00;
        sprintf(D_802846F8, "CARNIVAL_L2A");
        break;
    case OBJ_BANK_CARNIVAL_L3A:
        sp14 = D_B02CCA00;
        sp18 = D_B02D6980;
        sprintf(D_802846F8, "CARNIVAL_L3A");
        break;
    case OBJ_BANK_CARNIVAL_BOSS:
        sp14 = D_B02D6980;
        sp18 = D_B02E6540;
        sprintf(D_802846F8, "CARNIVAL_BOSS");
        break;
    case OBJ_BANK_CARNIVAL_BONUS:
        sp14 = D_B02E6540;
        sp18 = D_B02E8BC0;
        sprintf(D_802846F8, "CARNIVAL_BONUS");
        break;
    case OBJ_BANK_PIRATES_SHARED:
        sp14 = D_B02E8BC0;
        sp18 = D_B02EE880;
        sprintf(D_802846F8, "PIRATES_SHARED");
        break;
    case OBJ_BANK_PIRATES_L1:
        sp14 = D_B02EE880;
        sp18 = D_B02F8580;
        sprintf(D_802846F8, "PIRATES_L1");
        break;
    case OBJ_BANK_PIRATES_L2A:
        sp14 = D_B02F8580;
        sp18 = D_B0304800;
        sprintf(D_802846F8, "PIRATES_L2A");
        break;
    case OBJ_BANK_PIRATES_L3B:
        sp14 = D_B038BC40;
        sp18 = D_B0396D80;
        sprintf(D_802846F8, "PIRATES_L3B");
        break;
    case OBJ_BANK_PIRATES_BOSS:
        sp14 = D_B0304800;
        sp18 = D_B0314A40;
        sprintf(D_802846F8, "PIRATES_BOSS");
        break;
    case OBJ_BANK_PIRATES_BONUS:
        sp14 = D_B0314A40;
        sp18 = D_B0316400;
        sprintf(D_802846F8, "PIRATES_BONUS");
        break;
    case OBJ_BANK_PREHISTORIC_SHARED:
        sp14 = D_B0316400;
        sp18 = D_B0320C80;
        sprintf(D_802846F8, "PREHISTORIC_SHARED");
        break;
    case OBJ_BANK_PREHISTORIC_L1A:
        sp14 = D_B0320C80;
        sp18 = D_B0327DC0;
        sprintf(D_802846F8, "PREHISTORIC_L1A");
        break;
    case OBJ_BANK_PREHISTORIC_L2A:
        sp14 = D_B0327DC0;
        sp18 = D_B0330840;
        sprintf(D_802846F8, "PREHISTORIC_L2A");
        break;
    case OBJ_BANK_PREHISTORIC_L3B:
        sp14 = D_B0396D80;
        sp18 = D_B039E280;
        sprintf(D_802846F8, "PREHISTORIC_L3B");
        break;
    case OBJ_BANK_PREHISTORIC_BOSS:
        sp14 = D_B0330840;
        sp18 = D_B0337D80;
        sprintf(D_802846F8, "PREHISTORIC_BOSS");
        break;
    case OBJ_BANK_PREHISTORIC_BONUS:
        sp14 = D_B0337D80;
        sp18 = D_B033C5C0;
        sprintf(D_802846F8, "PREHISTORIC_BONUS");
        break;
    case OBJ_BANK_FORTRESS_SHARED:
        sp14 = D_B033C5C0;
        sp18 = D_B03458C0;
        sprintf(D_802846F8, "FORTRESS_SHARED");
        break;
    case OBJ_BANK_FORTRESS_L1A:
        sp14 = D_B03458C0;
        sp18 = D_B0351400;
        sprintf(D_802846F8, "FORTRESS_L1A");
        break;
    case OBJ_BANK_FORTRESS_L2A:
        sp14 = D_B0351400;
        sp18 = D_B035DDC0;
        sprintf(D_802846F8, "FORTRESS_L2A");
        break;
    case OBJ_BANK_FORTRESS_L3B:
        sp14 = D_B035DDC0;
        sp18 = D_B0369000;
        sprintf(D_802846F8, "FORTRESS_L3B");
        break;
    case OBJ_BANK_FORTRESS_BONUS:
        sp14 = D_B0369000;
        sp18 = D_B036CBC0;
        sprintf(D_802846F8, "FORTRESS_BONUS");
        break;
    case OBJ_BANK_FORTRESS_BOSS:
        sp14 = D_B036CBC0;
        sp18 = D_B037A100;
        sprintf(D_802846F8, "FORTRESS_BOSS");
        break;
    case OBJ_BANK_OOTW_SHARED:
        sp14 = D_B03D3D80;
        sp18 = D_B03DB380;
        sprintf(D_802846F8, "OOTW_SHARED");
        break;
    case OBJ_BANK_OOTW_L2A:
        sp14 = D_B039E280;
        sp18 = D_B03AB800;
        sprintf(D_802846F8, "OOTW_L2A");
        break;
    case OBJ_BANK_OOTW_L2B:
        sp14 = D_B03AB800;
        sp18 = D_B03B4540;
        sprintf(D_802846F8, "OOTW_L2B");
        break;
    case OBJ_BANK_OOTW_L3:
        sp14 = D_B03B4540;
        sp18 = D_B03BF440;
        sprintf(D_802846F8, "OOTW_L3");
        break;
    case OBJ_BANK_OOTW_BOSS1:
        sp14 = D_B03BF440;
        sp18 = D_B03CB680;
        sprintf(D_802846F8, "OOTW_BOSS1");
        break;
    case OBJ_BANK_OOTW_BONUS:
        sp14 = D_B03CFB40;
        sp18 = D_B03D3D80;
        sprintf(D_802846F8, "OOTW_BONUS");
        break;
    case OBJ_BANK_TITLE:
        sp14 = D_B0465DC0;
        sp18 = D_B046B180;
        sprintf(D_802846F8, "TITLE_BANK");
        break;
    default:
        debugPrint(sprintf(gDebugBuf, "ERROR: no object bank specified....\n"));
        for (;;) {
        }
        break;
    }
    sp1C = sp18 - sp14;
    sp10 = jalloc(DMAGetSize(sp14, sp18), 0, "ObjBank");
    DMAMemory(sp10, sp14, sp18);
    if (sp10 != 0) {
        debugPrint(sprintf(gDebugBuf, "Loaded object bank %s (size %d)\n", D_802846F8, sp1C));
    } else {
        debugPrint(sprintf(gDebugBuf, "Unable to load object bank %s\n", D_802846F8));
        return;
    }
    for (;;) {
        if (gObjBanks[++i].data == 0) {
            break;
        }
    }
    if (i >= OBJ_BANK_SLOTS) {
        debugPrint(sprintf(gDebugBuf, "ERROR:too many object banks\n"));
        return;
    }
    gObjBanks[i].data = (void *)sp10;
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
    if (bank == OBJ_BANK_SYSTEM) {
        fadeCreate();
    }
}

/* The distance of a mesh's furthest vertex from its origin. */
static f32 meshRadius(Unk80151EC0 *mesh) {
    s32 i;
    f32 max;
    f32 len;
    Vec3f *v;

    max = 0.0f;
    for (i = 0; i < mesh->nVerts; i++) {
        v = mesh->verts + i;
        len = sqrtf((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
        if (len > max) {
            max = len;
        }
    }
    return max;
}

/* Find the model whose key is `key` in the loaded banks (a message naming
 * `name` when `verbose` and there is none). */
void objFind(ActSkel **out, s32 key, u8 *name, s32 verbose) {
    s32 i;
    s32 j;
    s32 x;

    for (i = 0; i < OBJ_BANK_SLOTS; i++) {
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
        gGameState[0].mode = GAME_MODE_ERROR;
    }
    return;
}

/* The node of a model tree whose first word is `key`, or NULL. */
Unk80152220 *mdlFindNode(Unk80152220 *tree, s32 key) {
    Unk80152220 *node = NULL;

    node = tree;
    if (node->unk00 == key) {
        return node;
    }
    if (tree->child != NULL) {
        node = mdlFindNode(tree->child, key);
        if ((node != NULL) && (node->unk00 == key)) {
            return node;
        }
    }
    if (tree->next != NULL) {
        node = mdlFindNode(tree->next, key);
        if ((node != NULL) && (node->unk00 == key)) {
            return node;
        }
    }
    return NULL;
}


static void objFindNode(void **out, s32 key) {
    s32 i;
    s32 j;
    void *x;
    void *r;

    for (i = 0; i < OBJ_BANK_SLOTS; i++) {
        if (gObjBanks[i].data != 0) {
            for (j = 0; j < gObjBanks[i].count; j++) {
                x = gObjBanks[i].entries[j].obj->root;
                r = mdlFindNode(x, key);
                if (r != 0) {
                    *out = r;
                    return;
                }
            }
        }
    }
    *out = NULL;
    debugPrint(sprintf(gDebugBuf, "Whoops, object '%X' not found!\n", key));
}


u8 *loadLandscape(s32 count) {
    u8 *p;
    u8 *ret;
    s32 i;
    DmaWord size;

    p = D_B0492500;
    for (i = 0; i < count; i++) {
        osInvalDCache(&size, 4);
        osWritebackDCache(&size, 4);
        osPiStartDma(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, 0, OS_MESG_BLOCK);
        p = p + size.v;
        if (p >= D_B04D5890) {
            stopDrawing("loadlandscape");
            gGameState[0].mode = GAME_MODE_ERROR;
            sprintf(gGameState[0].errorText, "LEVEL UNPLAYABLE - NO LEV FILE");
            return 0;
        }
    }
    osInvalDCache(&size, 4);
    osWritebackDCache(&size, 4);
    osPiStartDma(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
    osRecvMesg(&gDmaMesgQ, 0, OS_MESG_BLOCK);
    ret = jalloc(DMAGetSize(p, p + size.v), 1, "LandData");
    DMAMemory(ret, p, p + size.v);
    return ret;
}

u8 *loadRecord(s32 count) {
    u8 *p;
    u8 *ret;
    s32 i;
    DmaWord size;

    p = D_B077BBE0;
    for (i = 0; i < count; i++) {
        osInvalDCache(&size, 4);
        osWritebackDCache(&size, 4);
        osPiStartDma(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, 0, OS_MESG_BLOCK);
        p = p + size.v;
        if (p >= D_B077DE20) {
            stopDrawing("loadrecord");
            gGameState[0].mode = GAME_MODE_ERROR;
            sprintf(gGameState[0].errorText, "LEVEL UNPLAYABLE - NO MOO FILE");
            return 0;
        }
    }
    osInvalDCache(&size, 4);
    osWritebackDCache(&size, 4);
    osPiStartDma(gDmaIoMesg, 0, 0, p, &size, 4, &gDmaMesgQ);
    osRecvMesg(&gDmaMesgQ, 0, OS_MESG_BLOCK);
    p = p + 4;
    ret = jalloc(size.v, 1, "RecKey");
    DMAMemory(ret, p, p + size.v);
    return ret;
}

/* Draw a node's mesh: its vertices in batches, a texture per triangle. */
void meshDraw(MdlNode *node) {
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
    Texture *sp48;
    RGBA *sp4C;
    RGBA *sp50;
    Gfx *sp54;

    sp18 = 0;
    sp20 = node->mesh;
    sp24 = sp20->uvs;
    sp28 = sp20->verts;
    sp30 = sp20->tris;
    sp3C = sp20->count / 10;
    sp40 = sp20->count % 10;
    sp48 = 0;
    sp50 = sp20->unk0C;
    sp54 = gDisplayListHead++;
    sp54->w0 = G_RDPPIPESYNC << 24;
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
            if (sp48 != *(node->mesh->textures + (sp1C + sp18) - 10)) {
                sp48 = *(node->mesh->textures + (sp1C + sp18) - 10);
                sp54 = gDisplayListHead++;
                sp54->w0 = G_RDPPIPESYNC << 24;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = G_TRI1 << 24;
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
            if (sp48 != node->mesh->textures[sp18]) {
                sp48 = node->mesh->textures[sp18];
                sp54 = gDisplayListHead++;
                sp54->w0 = G_RDPPIPESYNC << 24;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = G_TRI1 << 24;
            sp54->w1 = TRI1(sp44++, sp44++, sp44++);
            sp18++;
            sp10++;
        }
    }
}

/* meshDraw with the mesh's second colour set (+0x18) and a pipe sync after
 * each vertex load and at the end; mdlDrawNode uses it for MDL_FLAG_COLOUR2
 * nodes. What the second set is (colours or normals) the code does not show. */
void meshDrawColour2(MdlNode *node) {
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
    Texture *sp48;
    RGBA *sp4C;
    RGBA *sp50;
    Gfx *sp54;

    sp18 = 0;
    sp20 = node->mesh;
    sp24 = sp20->uvs;
    sp28 = sp20->verts;
    sp30 = sp20->tris;
    sp3C = sp20->count / 10;
    sp40 = sp20->count % 10;
    sp48 = 0;
    sp50 = sp20->colours2;
    sp54 = gDisplayListHead++;
    sp54->w0 = G_RDPPIPESYNC << 24;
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
        sp54->w0 = G_RDPPIPESYNC << 24;
        sp54->w1 = 0;
        sp1C = 0;
        for (;;) {
            if (sp1C >= 10) {
                break;
            }
            if (sp48 != *(node->mesh->textures + (sp1C + sp18) - 10)) {
                sp48 = *(node->mesh->textures + (sp1C + sp18) - 10);
                sp54 = gDisplayListHead++;
                sp54->w0 = G_RDPPIPESYNC << 24;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = G_TRI1 << 24;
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
            if (sp48 != node->mesh->textures[sp18]) {
                sp48 = node->mesh->textures[sp18];
                sp54 = gDisplayListHead++;
                sp54->w0 = G_RDPPIPESYNC << 24;
                sp54->w1 = 0;
                texLoad(sp48);
            }
            sp54 = gDisplayListHead++;
            sp54->w0 = G_TRI1 << 24;
            sp54->w1 = TRI1(sp44++, sp44++, sp44++);
            sp18++;
            sp10++;
        }
    }
    sp54 = gDisplayListHead++;
    sp54->w0 = G_RDPPIPESYNC << 24;
    sp54->w1 = 0;
}

/* gDPLoadTextureBlock by the texture's pixel size, a 16-bit block load or an
 * 8- or 4-bit one behind a gDPLoadTLUT of its palette; the tile mirrors in s
 * and t while D_801EC7EC is set. */
void texLoad(Texture *tex) {
    Gfx *gfx;

    if (tex == 0) {
        return;
    }
    switch (tex->siz) {

    case G_IM_SIZ_16b:
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETOTHERMODE_H << 24) | 0x000E02;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTIMG << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = tex->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (1 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPLOADSYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_LOADBLOCK << 24;
            gfx->w1 = 0x07000000 | ((MIN(tex->width * tex->height - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, tex->width * 2 / 8) - 1) / MAX(1, tex->width * 2 / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPPIPESYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19) | (((tex->width * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (1 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_SETTILESIZE << 24;
            gfx->w1 = 0 | (((tex->width - 1) << 2) & 0xFFF) << 12 | (((tex->height - 1) << 2) & 0xFFF);
        } else {
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTIMG << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = tex->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (0 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPLOADSYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_LOADBLOCK << 24;
            gfx->w1 = 0x07000000 | ((MIN(tex->width * tex->height - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, tex->width * 2 / 8) - 1) / MAX(1, tex->width * 2 / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPPIPESYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19) | (((tex->width * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (0 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_SETTILESIZE << 24;
            gfx->w1 = 0 | (((tex->width - 1) << 2) & 0xFFF) << 12 | (((tex->height - 1) << 2) & 0xFFF);
        }
        break;
    case G_IM_SIZ_8b:
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETOTHERMODE_H << 24) | 0x000E02;
        gfx->w1 = 0x8000;
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETTIMG << 24) | (G_IM_SIZ_16b << 19);
        gfx->w1 = tex->palette;
        gfx = gDisplayListHead++;
        gfx->w0 = G_RDPTILESYNC << 24;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETTILE << 24) | 0x000100;
        gfx->w1 = 0x07000000;
        gfx = gDisplayListHead++;
        gfx->w0 = G_RDPLOADSYNC << 24;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = G_LOADTLUT << 24;
        gfx->w1 = 0x073FC000;
        gfx = gDisplayListHead++;
        gfx->w0 = G_RDPPIPESYNC << 24;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTIMG << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = tex->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (1 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPLOADSYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_LOADBLOCK << 24;
            gfx->w1 = 0x07000000 | ((MIN(((tex->width * tex->height + 1) >> 1) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, tex->width / 8) - 1) / MAX(1, tex->width / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPPIPESYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_8b << 19) | (((tex->width + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (1 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_SETTILESIZE << 24;
            gfx->w1 = 0 | (((tex->width - 1) << 2) & 0xFFF) << 12 | (((tex->height - 1) << 2) & 0xFFF);
        } else {
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTIMG << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = tex->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (0 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPLOADSYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_LOADBLOCK << 24;
            gfx->w1 = 0x07000000 | ((MIN(((tex->width * tex->height + 1) >> 1) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, tex->width / 8) - 1) / MAX(1, tex->width / 8)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPPIPESYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_8b << 19) | (((tex->width + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (0 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_SETTILESIZE << 24;
            gfx->w1 = 0 | (((tex->width - 1) << 2) & 0xFFF) << 12 | (((tex->height - 1) << 2) & 0xFFF);
        }
        break;
    case G_IM_SIZ_4b:
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETOTHERMODE_H << 24) | 0x000E02;
        gfx->w1 = 0x8000;
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETTIMG << 24) | (G_IM_SIZ_16b << 19);
        gfx->w1 = tex->palette;
        gfx = gDisplayListHead++;
        gfx->w0 = G_RDPTILESYNC << 24;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = (G_SETTILE << 24) | 0x000100;
        gfx->w1 = 0x07000000;
        gfx = gDisplayListHead++;
        gfx->w0 = G_RDPLOADSYNC << 24;
        gfx->w1 = 0;
        gfx = gDisplayListHead++;
        gfx->w0 = G_LOADTLUT << 24;
        gfx->w1 = 0x0703C000;
        gfx = gDisplayListHead++;
        gfx->w0 = G_RDPPIPESYNC << 24;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTIMG << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = tex->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (1 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPLOADSYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_LOADBLOCK << 24;
            gfx->w1 = 0x07000000 | ((MIN(((tex->width * tex->height + 3) >> 2) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, tex->width / 16) - 1) / MAX(1, tex->width / 16)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPPIPESYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_4b << 19) | (((tex->width / 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (1 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_SETTILESIZE << 24;
            gfx->w1 = 0 | (((tex->width - 1) << 2) & 0xFFF) << 12 | (((tex->height - 1) << 2) & 0xFFF);
        } else {
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTIMG << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = tex->pixels;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_16b << 19);
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (0 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPLOADSYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_LOADBLOCK << 24;
            gfx->w1 = 0x07000000 | ((MIN(((tex->width * tex->height + 3) >> 2) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, tex->width / 16) - 1) / MAX(1, tex->width / 16)) & 0xFFF);
            gfx = gDisplayListHead++;
            gfx->w0 = G_RDPPIPESYNC << 24;
            gfx->w1 = 0;
            gfx = gDisplayListHead++;
            gfx->w0 = (G_SETTILE << 24) | ((tex->fmt & 7) << 21) | (G_IM_SIZ_4b << 19) | (((tex->width / 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((tex->maskt & 0xF) << 14) | 0 | (0 << 8) | ((tex->masks & 0xF) << 4) | 0;
            gfx = gDisplayListHead++;
            gfx->w0 = G_SETTILESIZE << 24;
            gfx->w1 = 0 | (((tex->width - 1) << 2) & 0xFFF) << 12 | (((tex->height - 1) << 2) & 0xFFF);
        }
        break;
    }
}

/* Ask the graphics thread to stop drawing and wait until it has; `requester`
 * names the caller in the message. */
void stopDrawing(char *requester) {
    if (gDrawRequest == 1) {
        debugPrint(sprintf(gDebugBuf, "Stop Drawing Requested from '%s'\n", requester));
    }
    gDrawRequest = 0;
    for (;;) {
        if (gDrawActive != 1) {
            break;
        }
    }
    gDrawStopped = 1;
}

/* Ask the graphics thread to draw again and wait until it does. */
void startDrawing(char *requester) {
    if (gDrawRequest == 0) {
        debugPrint(sprintf(gDebugBuf, "Start Drawing Requested from '%s'\n", requester));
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

