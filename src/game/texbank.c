/* The head of this object's .rodata run (run 24): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, as the two `#ident`
 * lines it came from (see src/game/menu.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "actor.h"
#include "anim.h"
#include "assets.h"
#include "draw.h"
#include "jalloc.h"
#include "landload.h"
#include "main.h"
#include "maths.h"
#include "objbank.h"
#include "platform.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8028F780,
 * 0x8028F818), in the order include/variables.h declares them (address
 * order; COMM_IN_ORDER keeps it). The table of five at 0x8028F7D8 is 0x3C
 * bytes and goes on 8 under either alignment rule, so it would sit at
 * 0x8028F7D0, directly behind the twenty words, if nothing lay between:
 * something nothing references does. Defined as four unknown bytes, the
 * smaller claim (the ladder pads the next variable to 8 either way); the
 * type is not known. notes/DATA_HIGH_EXTENTS.md has the extent. */
s32 gPalAnimTex[20];
u8 D_8028F7D0[4];
TexBank gTexBanks[5];
s32 gPalAnimTexCount;
#include "PR/gbi.h"

/* RUN 24'S OBJECT, WHOLE: vram [0x8014F400, 0x80150110), 4 functions --
 * texBanksInit, texBankLoad, texFind, texAnimatePalettes.
 *
 * This file absorbs the whole of the old src/code_8014F510.c and
 * texAnimatePalettes from the old src/code_8014FE88.c. THREE translation units
 * had been carved over what the oracles say are TWO objects, and the upper
 * of the two bad seams -- 0x8014FE88, 8 mod 16 -- was one of the two
 * UNALIGNED object starts notes/TU_MAP.md condemns.
 *
 * THE HEAD, 0x8014F400, is record-proved: the 12-byte SN object record
 * "00000301 04000000 01000000" at 0x8014F3F4 pads screen.c up to it
 * (carved as main2b). Run 23 is screen.c's, so with runs strictly
 * monotonic there is no room for an object between it and run 24.
 *
 * THE TAIL, 0x80150110, rests on three things:
 *
 * 1. THE RCSID PARTITION, taken first and parsed from the ROM rather than
 *    from asm/*.s. Every %hi/%lo pair in .text 0x8014F400-0x8015C350 maps
 *    back to exactly one rcsid run -- run 24 (referencing instructions
 *    0x8014F550..0x8014FE4C), run 25 (0x80150A64..0x80155B14), run 26
 *    (0x80155C3C..0x8015BA60). No function references two runs and the
 *    ranges are strictly monotonic and non-overlapping, which fixes the
 *    object count over this text at three. The 24/25 seam therefore lies in
 *    (0x8014FE4C, 0x80150A64].
 *
 * 2. 16-ALIGNMENT. That window contains exactly four function starts --
 *    0x8014FE88 (8 mod 16), 0x80150110 (0), 0x80150168 (8), 0x8015092C
 *    (12) -- and object starts in this ROM are 16-byte aligned without
 *    exception, 16 for 16 across every record-confirmed seam. So
 *    0x80150110 is the only candidate the window admits, and the three
 *    alternatives are excluded rather than merely outscored.
 *
 * 3. REFERENCE CLOSURE, which is what makes texAnimatePalettes this object's
 *    function rather than the next object's first. gPalAnimTex and
 *    gPalAnimTexCount are referenced by texBanksInit, texBankLoad and
 *    texAnimatePalettes and by NOTHING at or above 0x80150110; putting the seam
 *    at 0x8014FE88 splits a two-global cluster that only these three
 *    functions touch. Evaluated over every global referenced in
 *    [0x8014F400, 0x80155B90), the straddle count is 5 at 0x8014FE88 and
 *    3 at 0x80150110, and the three that remain are cross-file plumbing
 *    that straddles every candidate in the window: gDebugBuf (the shared
 *    error-message buffer TU_MAP already identifies as a genuine cross-file
 *    global), D_802846F8, and D_B02607C0, which is a cart-domain hardware
 *    address and not an object-owned global at all. 0x80150110 is the
 *    closure minimum.
 *
 * WHY 0x8014F510 WAS ALSO SPURIOUS: run 24's literals are referenced only
 * from texBankLoad and texFind (instructions 0x8014F550..0x8014FE4C),
 * so texBanksInit -- which references no rodata at all -- can only belong
 * to run 24's object, and gPalAnimTex/gPalAnimTexCount tie it to texBankLoad
 * directly. The two seams came from tools/split_tu.py partitioning on
 * rodata blocks, which is not the same partition as the rcsid runs.
 *
 * OPT LEVEL: -O0, measured for this object. All four functions begin
 * `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame setup) at
 * 0x8014F408, 0x8014F51C, 0x8014FD04 and 0x8014FE90 and spill their
 * arguments to the frame pointer. Note this does NOT discriminate the
 * 24/25 seam: run 25's object is -O0 too, 15 frames for 15 functions. The
 * opt-level oracle is silent here and the three mechanisms above are what
 * settle it. (It is decisive one seam higher up, at 0x80155B90.)
 *
 * RODATA: run 24 is ROM 0x7600..0x7890; the declared subsegment
 * `[0x7818, .rodata, code_8014F510]` is the part of it the jump table and
 * the texture-error string need and is renamed with this file. It remains a
 * partial claim -- run 24's literals begin at 0x7624, not 0x7818 -- and is
 * left that way because widening it buys no byte and no unblocked function.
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













typedef struct {
    /* 0x0 */ u8 *unk00;
    /* 0x4 */ s32 unk04;
    /* 0x8 */ s32 unk08;
} Unk8028F7D8_8014F510;

typedef struct {
    /* 0x00 */ s32   unk00;
    /* 0x04 */ s16   unk04;
    /* 0x06 */ s16   unk06;
    /* 0x08 */ s32   unk08;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ s32   unk10;
    /* 0x14 */ s32   unk14;
    /* 0x18 */ s32   unk18;
    /* 0x1C */ void *unk1C;
    /* 0x20 */ u8   *unk20;
    /* 0x24 */ u8    unk24[4];
} Node_8014F510;

extern s32 gFontTexBank[];
extern u8 D_B00F6780[];
extern u8 D_B0115240[];
extern u8 D_B01266C0[];
extern u8 D_B01373C0[];
extern u8 D_B0143B00[];
extern u8 D_B0157A80[];
extern u8 D_B016BEC0[];
extern u8 D_B0180F00[];
extern u8 D_B018F800[];
extern u8 D_B01B0AC0[];
extern u8 D_B01E5F40[];
extern u8 D_B01EA940[];
extern u8 D_B0206500[];
extern u8 D_B023AB40[];
extern u8 D_B024DEC0[];
extern u8 D_B0250880[];
extern u8 D_B0251FC0[];
extern u8 D_B0253C00[];
extern u8 D_B0255740[];
extern u8 D_B025EFC0[];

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




















void dlRelocate(u8 *arg0, s32 arg1, Obj *arg2);
void mdlRelocate(Obj *arg0, s32 arg1);
f32 meshRadius(Unk80151EC0 *arg0);
Unk80152220 *mdlFindNode(Unk80152220 *arg0, s32 arg1);
void meshDraw(MdlNode *arg0);
void func_80153588(MdlNode *arg0);
void texLoad(Texture *arg0);




void texBanksInit(void) {
    s32 i;

    for (i = 0; i < 5; i++) {
        gTexBanks[i].data = 0;
        gTexBanks[i].first = 0;
        gTexBanks[i].count = 0;
    }
    gPalAnimTexCount = 0;
    for (i = 0; i < 20; i++) {
        gPalAnimTex[i] = 0;
    }
}


void texBankLoad(s32 arg0) {
    s32 *sp10;
    u8 *sp14;
    u8 *sp18;
    s32 sp1C;
    s16 sp20;
    s16 sp22;
    Node_8014F510 *sp24;
    u8 *sp28;

    sp20 = -1;
    sp22 = 0;
    switch (arg0) {
    case 18:
        sp14 = D_B025EFC0;
        sp18 = D_B02607C0;
        sprintf(D_802846F8, "RCDEMO_TEX_BANK");
        break;
    case 15:
        sp14 = D_B0250880;
        sp18 = D_B0251FC0;
        sprintf(D_802846F8, "CKBONUS_TEX_BANK");
        break;
    case 16:
        sp14 = D_B0251FC0;
        sp18 = D_B0253C00;
        sprintf(D_802846F8, "CKCHEAT1_TEX_BANK");
        break;
    case 17:
        sp14 = D_B0253C00;
        sp18 = D_B0255740;
        sprintf(D_802846F8, "CKCHEAT2_TEX_BANK");
        break;
    case 10:
        sp14 = D_B01E5F40;
        sp18 = D_B01EA940;
        sprintf(D_802846F8, "FONT_TEX_BANK");
        sp20 = 0;
        break;
    case 9:
        sp14 = D_B018F800;
        sp18 = D_B01B0AC0;
        sprintf(D_802846F8, "HUB_TEX_BANK");
        break;
    case 11:
        sp14 = D_B01EA940;
        sp18 = D_B0206500;
        sprintf(D_802846F8, "CAMEO_TEX_BANK");
        break;
    case 0:
        sp14 = D_B00F6780;
        sp18 = D_B0115240;
        sprintf(D_802846F8, "TITLE_TEX_BANK");
        break;
    case 1:
        sp14 = D_B01B0AC0;
        sp18 = D_B01E5F40;
        sprintf(D_802846F8, "LEVELEND_TEX_BANK");
        break;
    case 14:
        sp14 = D_B0206500;
        sp18 = D_B023AB40;
        sprintf(D_802846F8, "LEVELEND_TEX_BANK");
        break;
    case 2:
        sp14 = D_B0115240;
        sp18 = D_B01266C0;
        sprintf(D_802846F8, "GENERIC_TEX_BANK");
        break;
    case 3:
        sp14 = D_B01266C0;
        sp18 = D_B01373C0;
        sprintf(D_802846F8, "ATLANTIS_TEX_BANK");
        break;
    case 4:
        sp14 = D_B01373C0;
        sp18 = D_B0143B00;
        sprintf(D_802846F8, "CARNIVAL_TEX_BANK");
        break;
    case 6:
        sp14 = D_B0143B00;
        sp18 = D_B0157A80;
        sprintf(D_802846F8, "PIRATES_TEX_BANK");
        break;
    case 7:
        sp14 = D_B0157A80;
        sp18 = D_B016BEC0;
        sprintf(D_802846F8, "PREHISTORIC_TEX_BANK");
        break;
    case 8:
        sp14 = D_B016BEC0;
        sp18 = D_B0180F00;
        sprintf(D_802846F8, "FORTRESS_TEX_BANK");
        break;
    case 5:
        sp14 = D_B0180F00;
        sp18 = D_B018F800;
        sprintf(D_802846F8, "OOTW_TEX_BANK");
        break;
    case 12:
        sp14 = D_B023AB40;
        sp18 = D_B024DEC0;
        sprintf(D_802846F8, "PRESENT_TEX_BANK");
        break;
    case 13:
        sp14 = D_B024DEC0;
        sp18 = D_B0250880;
        sprintf(D_802846F8, "FLYTHRU_TEX_BANK");
        break;
    default:
        debugPrint(sprintf(gDebugBuf, "Invalid texture bank!\n"));
        debugCrash("LOAD TEXTURE BANK");
        break;
    }
    sp1C = sp18 - sp14;
    if (arg0 != 10) {
        sp10 = (s32 *)jalloc(DMAGetSize(sp14, sp18), 0, "TexBank");
    } else {
        sp10 = gFontTexBank;
    }
    DMAMemory((s32)sp10, sp14, sp18);
    if (sp10 != 0) {
        debugPrint(sprintf(gDebugBuf, "Loaded texture bank %s [%d]\n", D_802846F8, sp1C));
    } else {
        debugPrint(sprintf(gDebugBuf, "Unable to load texture bank %s\n", D_802846F8));
        return;
    }
    if (arg0 != 10) {
        while (gTexBanks[++sp20].data != 0) {
        }
        if (sp20 >= 5) {
            debugPrint(sprintf(gDebugBuf, "ERROR:too many texture banks downloaded\n"));
            return;
        }
    }
    gTexBanks[sp20].data = (s32)sp10;
    gTexBanks[sp20].count = *sp10;
    sp10 = sp10 + 1;
    gTexBanks[sp20].first = (u8 *)sp10;
    sp28 = gTexBanks[sp20].first;
    sp22 = 0;
    while (sp22 < gTexBanks[sp20].count) {
        sp24 = (Node_8014F510 *)sp28;
        sp24->unk1C = (u8 *)sp24 + 0x24;
        if (sp24->unk20 != 0) {
            sp24->unk20 = sp24->unk20 + (s32)sp24;
        }
        sp28 = sp28 + sp24->unk14;
        if (sp24->unk06 & 4) {
            gPalAnimTex[gPalAnimTexCount++] = (s32)sp24;
        }
        sp22++;
    }
}




void texFind(void **out, s32 key, s32 verbose) {
    s32 i;
    s32 j;
    Texture *e;
    u8 *p;

    for (i = 4; i >= 0; i--) {
        if (gTexBanks[i].data != 0) {
            p = gTexBanks[i].first;
            for (j = 0; j < gTexBanks[i].count; j++) {
                e = (Texture *)p;
                if (e->id == key) {
                    *out = e;
                    return;
                }
                p = p + e->size;
            }
        }
    }
    *out = NULL;
    if (verbose != 0) {
        debugPrint(sprintf(
            gDebugBuf,
            /* The bytes after the NUL are this file's rodata tail: the ROM has
             * them immediately after the string with no padding, so they must
             * belong to the same object. printf stops at the NUL. */
            (void *)"Whoops, texture '%X' not found!\n"
                    "\000\020\013\000\003\000\156\020\000\000\000",
            key));
    }
    return;
}


void texAnimatePalettes(void) {
    s32 i;
    s32 j;
    Obj_8014FE88 *p;
    u16 *q;
    u16 t;

    for (i = 0; i < gPalAnimTexCount; i++) {
        p = gPalAnimTex[i];
        q = p->palette;
        p->palPhase = p->palPhase + abs(p->palSpeed);
        while (p->palPhase >= 0x40) {
            if (p->palSpeed > 0) {
                t = q[p->palFirst];
                for (j = p->palFirst; j < p->palLast; j++) {
                    q[j] = q[j + 1];
                }
                q[p->palLast] = t;
                p->palPhase = p->palPhase - 0x40;
            } else {
                t = q[p->palLast];
                for (j = p->palLast; p->palFirst < j; j--) {
                    q[j] = q[j - 1];
                }
                q[p->palFirst] = t;
                p->palPhase = p->palPhase - 0x40;
            }
        }
    }
}
