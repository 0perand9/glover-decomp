/*
 * What is drawn in 2D, and the world's billboards.
 *
 * Records: ScreenSpr (a picture drawn through an SDK Sprite, tiled into
 * "bit-%d" Bitmaps, in gScreenSprs), Spr (a world-space billboard with an
 * animation from a WidgetDesc, in gSprs), Backdrop (scrolling or parented
 * background layers), Meter (the HUD's eased readouts) and ScreenDebris (40
 * sparkles, lives, rain, snow, yes/no).
 *
 * Entry points: screenSprBuild/Link/Unlink and screenSprDrawOver; hudDraw
 * (graphicsThread, ahead of the text); sprLink/Unlink, sprAnimStart and
 * sprDrawList/sprDrawListFrom (draw.c); backdropLink, backdropPlaceAll and
 * backdropDrawAll; the screen fade (screenFadeOut/In/IsOut/Set/Draw); the
 * debris (debrisInit, debrisSpawn, debrisBurst, debrisUpdateAll, debrisFree).
 * Matching notes and the carve's history: notes/matching/screen.md and
 * notes/TU_MAP.md (the split that was reverted).
 */
#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "PR/os.h"
#include "PR/sp.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collect.h"
#include "crc.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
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
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "string.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "worldobj.h"
#include "PR/gbi.h"

typedef f32 Mtx4[4][4];

/* Only the two boss fields the HUD reads: the number of full health-bar
 * segments (lb, so signed) and the partial segment's fill, 0..20. */
typedef struct Boss {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ u8  pad01[0x2F];
    /* 0x30 */ s16 unk30;
} Boss;

extern ScreenDebris  gDebris[];
extern Gfx  *gDisplayListHead;

extern f32 D_8028DCC8;
extern u8 *gVtxHead;
/* The viewport: vscale x/y/z at 0x70/0x72/0x74, vtrans x/y/z at 0x78/0x7A/0x7C. */
extern s16 gViewport;
extern s16 D_80202272;
extern s16 D_80202274;
extern s16 D_80202278;
extern s16 D_8020227A;
extern s16 D_8020227C;

extern Mtx4 D_8028DC88;

/* The six texture-bank handles. They are Texture * variables, not byte arrays:
 * debrisSpawn assigns one of them straight into a slot's unk08 (an lw of the
 * variable's value) and debrisUpdate compares against two of them, while
 * debrisInit hands their ADDRESSES to texFind, which is the loader
 * that fills them in. */
extern Texture *gDebrisSparkPic;
extern Texture *gDebrisLivesPic;
extern Texture *gDebrisRainPic;
extern Texture *gDebrisSnowPic;
extern Texture *gDebrisYesPic;
extern Texture *gDebrisNoPic;
/* D_8028DCF8 is gDebris + 0x28; kept under its own name because that is the
 * relocation the ROM uses here. */
extern u8 D_8028DCF8[];

extern s32  sprintf(void *buf, void *fmt, ...);
extern void func_801C6270(Prim *dst, s32 arg1, s32 arg2, u16 arg3, u16 arg4, u16 arg5, s16 arg6, s16 arg7, s32 arg8, s32 arg9);
extern void func_801C5710(u8 *arg0, u8 *arg1, f32 *arg2);
/* Rotates src about Y by -angle into dst; the two may be the same vector. The
 * angle is the third argument, so o32 hands it over in $a2 as a GPR. */
extern void func_801C5398(Mtx4 arg0, f32 *arg1);
extern f32  sqrtf(f32 arg0);

/* The object's .data, 0x801ED400..0x801ED66C (notes/code_8014A5C0_DATA.md),
 * between the debris "DD@Z..?do" and "@?$c". */
/* The fog colour, enable and range; nine files use it. */
Fog gFog = { 0x00, 0x51, 0xB3, 0xFF, 995, 1000 };
u8 gShowPadSprites = 0;
/* An RGBA per gGameState[0].level: landload.c takes the colour,
 * water.c the alpha of [6]. */
u8 D_801ED40C[8][4] = {
    { 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0x3C, 0x00, 0xFF },
    { 0xFF, 0x80, 0x00, 0xFF },
    { 0xC8, 0xC8, 0xFF, 0xFF },
    { 0xE6, 0xFF, 0xFF, 0xFF },
    { 0xFF, 0xFF, 0xFF, 0x64 },
    { 0xFF, 0xFF, 0xFF, 0xFF },
};
/* UNKNOWN: a zero word. */
static s32 D_801ED42C = 0;
/* Render-state display lists. The words are written out, each with the
 * Fast3D macro it encodes beside it (lib/libultra/include/PR/gbi.h has no gs* macros);
 * the two combine modes are not decoded. D_801ED608, the 1-cycle twin of
 * sDlSpr2Cycle, is referenced by nothing. */
static Gfx sDlScreenSprMode[15] = {
    { 0xBA001402, 0x00000000 }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { 0xBA001701, 0x00000000 }, /* gsDPPipelineMode(G_PM_NPRIMITIVE) */
    { 0xBA001001, 0x00000000 }, /* gsDPSetTextureLOD(G_TL_TILE) */
    { 0xBA000E02, 0x00000000 }, /* gsDPSetTextureLUT(G_TT_NONE) */
    { 0xBA001102, 0x00000000 }, /* gsDPSetTextureDetail(G_TD_CLAMP) */
    { 0xBA001301, 0x00000000 }, /* gsDPSetTexturePersp(G_TP_NONE) */
    { 0xBA000C02, 0x00002000 }, /* gsDPSetTextureFilter(G_TF_BILERP) */
    { 0xBA000903, 0x00000C00 }, /* gsDPSetTextureConvert(G_TC_FILT) */
    { 0xFC127E24, 0xFFFFF9FC }, /* G_SETCOMBINE */
    { 0xBA000801, 0x00000000 }, /* gsDPSetCombineKey(G_CK_NONE) */
    { 0xB9000002, 0x00000000 }, /* gsDPSetAlphaCompare(G_AC_NONE) */
    { 0xB900031D, 0x005041C8 }, /* gsDPSetRenderMode(G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2) */
    { 0xBA000602, 0x00000040 }, /* gsDPSetColorDither(G_CD_BAYER) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx sDlScreenSprGeom[3] = {
    { 0xB6000000, 0x001F3000 }, /* gsSPClearGeometryMode(G_CULL_FRONT | G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx sDlBackdropMode[15] = {
    { 0xBA001402, 0x00000000 }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { 0xBA001701, 0x00000000 }, /* gsDPPipelineMode(G_PM_NPRIMITIVE) */
    { 0xBA001001, 0x00000000 }, /* gsDPSetTextureLOD(G_TL_TILE) */
    { 0xBA000E02, 0x00008000 }, /* gsDPSetTextureLUT(G_TT_RGBA16) */
    { 0xBA001102, 0x00000000 }, /* gsDPSetTextureDetail(G_TD_CLAMP) */
    { 0xBA001301, 0x00000000 }, /* gsDPSetTexturePersp(G_TP_NONE) */
    { 0xBA000C02, 0x00002000 }, /* gsDPSetTextureFilter(G_TF_BILERP) */
    { 0xBA000903, 0x00000C00 }, /* gsDPSetTextureConvert(G_TC_FILT) */
    { 0xFC119623, 0xFF2FFFFF }, /* G_SETCOMBINE */
    { 0xBA000801, 0x00000000 }, /* gsDPSetCombineKey(G_CK_NONE) */
    { 0xB9000002, 0x00000000 }, /* gsDPSetAlphaCompare(G_AC_NONE) */
    { 0xB900031D, 0x005041C8 }, /* gsDPSetRenderMode(G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2) */
    { 0xBA000602, 0x00000040 }, /* gsDPSetColorDither(G_CD_BAYER) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx sDlBackdropGeom[4] = {
    { 0xB6000000, 0x001F3204 }, /* gsSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH | G_CULL_FRONT | G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF) */
    { 0xB7000000, 0x00000204 }, /* gsSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx sDlSprGeom[4] = {
    { 0xB6000000, 0x001F3204 }, /* gsSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH | G_CULL_FRONT | G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF) */
    { 0xB7000000, 0x00000204 }, /* gsSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx sDlSprMode[14] = {
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xBA001402, 0x00000000 }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { 0xBA001701, 0x00000000 }, /* gsDPPipelineMode(G_PM_NPRIMITIVE) */
    { 0xED000000, 0x005003C0 }, /* gsDPSetScissor(G_SC_NON_INTERLACE, 0, 0, 320, 240) */
    { 0xBA001001, 0x00000000 }, /* gsDPSetTextureLOD(G_TL_TILE) */
    { 0xBA001102, 0x00000000 }, /* gsDPSetTextureDetail(G_TD_CLAMP) */
    { 0xBA001301, 0x00000000 }, /* gsDPSetTexturePersp(G_TP_NONE) */
    { 0xBA000C02, 0x00002000 }, /* gsDPSetTextureFilter(G_TF_BILERP) */
    { 0xBA000903, 0x00000C00 }, /* gsDPSetTextureConvert(G_TC_FILT) */
    { 0xBA000801, 0x00000000 }, /* gsDPSetCombineKey(G_CK_NONE) */
    { 0xB9000002, 0x00000000 }, /* gsDPSetAlphaCompare(G_AC_NONE) */
    { 0xBA000602, 0x000000C0 }, /* gsDPSetColorDither(G_CD_DISABLE) */
    { 0xB9000201, 0x00000004 }, /* gsDPSetDepthSource(G_ZS_PRIM) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx sDlSpr2Cycle[4] = {
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xBA001402, 0x00100000 }, /* gsDPSetCycleType(G_CYC_2CYCLE) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx D_801ED608[4] = {
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xBA001402, 0x00000000 }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};

static s32 sScreenSprBitCount = 0;
TextEntry *D_801ED62C = NULL;
TextEntry *D_801ED630 = NULL;
TextEntry *D_801ED634 = NULL;
static s32 D_801ED638 = 0;
/* UNKNOWN: a word nothing references. */
static s32 D_801ED63C = 0x00FA0000;
/* hudDrawStatus's settings. None of these is referenced anywhere else in
 * this file. */
static s32 D_801ED640 = 80;
static s32 D_801ED644 = 108;
static s32 D_801ED648 = 29;
static s32 D_801ED64C = 8;
static s16 D_801ED650 = 4;
static f32 D_801ED654 = 20.0f;
static s16 D_801ED658 = 24;
static s16 D_801ED65A = 2;
/* debrisUpdate's. */
static f32 D_801ED65C = 2000000.0f;
static f32 D_801ED660 = -3000.0f;
static f32 D_801ED664 = -3.0f;
static f32 D_801ED668 = 1200.0f;
extern ScreenSpr  D_80289320;
extern ScreenSpr  D_8028DA40[];
extern ScreenSpr  D_8028F3D0[];
extern ScreenSpr  D_8028F5A0;
extern ScreenSpr  D_8028F618;
extern ScreenSpr  D_8028F708;
extern Boss *D_802997BC[];
/* strlen is <string.h>'s standard prototype on purpose -- the opposite of
 * text.c. This must be the compiler's BUILTIN strlen (sizetype return, const char *
 * argument, so duplicate_decls keeps DECL_BUILT_IN): preexpand_calls skips
 * builtin callees, and hudDrawStatus's `text[strlen(text)] = c` stores need
 * the base pointer loaded before the call, which only the non-pre-expanded
 * order gives. It still compiles to `jal strlen` (no strlensi on MIPS); the
 * symbol is strlen = 0x801D20F8 in linker_scripts/symbol_addrs.txt. */

/* screenSprDraw's globals. gFrameIndex selects which of the two frame buffers'
 * display-list ends (D_80289218 / D_8028D718, compared only by address) bounds
 * the gScreenSprs.unk78 cursor. */
extern u8 D_80289218[];
extern u8 D_8028D718[];

/* Plain textbook min/max, used by sprDrawRect. gcc 2.7 turns MAX(v, 0) on
 * an int into the nor/sra 31/and mask and MIN(v, 0) into slti/negu/and -- the
 * exact sequences the ROM has -- so no hand-written mask is needed. */
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

static void screenSprTile(ScreenSpr *obj);
static void screenSprDraw(ScreenSpr *obj);
static void backdropDraw(Backdrop *n);
static void sprAnimStep(Spr *self);
static void sprDraw(Spr *spr);
static void hudDrawStatus(void);
static void sprDrawRect(Gfx **dlp, Spr *w, f32 x, f32 y, s32 depth, s32 scaleS, s32 scaleT);

static __inline s32 ceildiv(s32 n, s32 d) {
    return n / d + (n % d != 0);
}

/* The "$Revision" pair every source file emits; it must precede all rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void screenSprBuild(ScreenSpr *spr) {
    char name[16];
    Texture *p = spr->pic;
    s32 dw;
    s32 dh;
    s32 n;

    dw = 0x20;
    dh = 0x20;
    if (p->width >= 0x41) {
        dw = 0x10;
    }
    if (p->width >= 0x81) {
        dw = 8;
    }
    n = ceildiv(p->width, dh) * ceildiv(p->height, dw);

    sprintf(name, "bit-%d", sScreenSprBitCount++);
    spr->tiles = jalloc(n << 4, 1, name);
    spr->b = 0xFF;
    spr->g = 0xFF;
    spr->r = 0xFF;
    spr->a = 0x7F;
    spr->sprite = gTextSprite;
    spr->sprite.bmfmt = p->fmt;
    spr->sprite.bmsiz = p->siz;
    spr->sprite.width = p->width;
    spr->sprite.height = p->height;
    spr->belowText = 1;
    screenSprTile(spr);
}

static void screenSprTile(ScreenSpr *obj) {
    Texture *img;
    Bitmap *p;
    s32 w;
    s32 h;
    s32 tw;
    s32 th;
    s32 nx;
    s32 ny;
    s32 i;
    s32 j;
    s32 total;
    s32 rem;
    s32 rem2;
    s32 t;

    img = obj->pic;
    th = 0x20;
    w = img->width;
    h = img->height;
    tw = 0x20;
    if (w >= 0x41) {
        th = 0x10;
    }
    if (w >= 0x81) {
        th = 8;
    }
    nx = w / tw;
    ny = h / th;
    nx += (w % tw != 0);
    ny += (h % th != 0);
    p = obj->tiles;
    total = nx * ny;
    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            p->s = i * tw;
            p->t = 0;
            if (w < 0x20) {
                p->width = w;
            } else if (i == nx - 1 && i > 0) {
                rem = w % tw;
                p->width = rem;
                if (rem == 0) {
                    p->width = tw;
                }
            } else {
                p->width = tw;
            }
            p->width_img = w;
            p->buf = (void *)(img->pixels + j * th * w * 2);
            if (h < th) {
                p->actualHeight = h;
            } else if (j == ny - 1 && j > 0) {
                rem2 = h % th;
                p->actualHeight = rem2;
                if (rem2 == 0) {
                    p->actualHeight = th;
                }
            } else {
                p->actualHeight = th;
            }
            p->LUToffset = 0;
            p++;
        }
    }
    t = img->height;
    if (th < t) {
        t = th;
    }
    obj->sprite.bmheight = t;
    t = img->height;
    if (th < t) {
        t = th;
    }
    obj->sprite.bmHreal = t;
    obj->sprite.nbitmaps = total;
    obj->sprite.ndisplist = total * 12 + 0x18;
    obj->sprite.bitmap = obj->tiles;
}

void screenSprListInit(void) {
    gScreenSprs.sentinel.next = gScreenSprs.sentinel.prev = &gScreenSprs.sentinel;
    gScreenSprs.count = 0;
}

void backdropListInit(void) {
    gBackdrops.sentinel.next = gBackdrops.sentinel.prev = &gBackdrops.sentinel;
    gBackdrops.count = 0;
}

void backdropLink(Backdrop *node) {
    Backdrop *p;

    if (node->next == NULL) {
        for (p = gBackdrops.sentinel.next; p != &gBackdrops.sentinel; p = p->next) {
            if (p->depth < node->depth) {
                break;
            }
            if (p->tex == node->tex && p->depth == node->depth) {
                break;
            }
        }
        node->next = p;
        node->prev = p->prev;
        p->prev->next = node;
        p->prev = node;
        gBackdrops.count++;
        node->unk60 = 1;
    }
}

/* __inline, and not static: the ROM has it out of line here and open-coded
 * in debrisSpawn and debrisUpdate (notes/matching/screen.md). */
__inline void screenSprUnlink(ScreenSpr *node) {
    if (node->next != NULL) {
        jfree(&node->tiles);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->next = NULL;
        gScreenSprs.count--;
    }
}

/* See the note on screenSprUnlink. */
__inline void screenSprLink(ScreenSpr *node) {
    ScreenSpr *p;

    if (node->next != NULL) {
        return;
    }
    p = gScreenSprs.sentinel.next;
    while (p != &gScreenSprs.sentinel) {
        if (p == NULL) {
            debugPrint(sprintf(gDebugBuf, "oo la la\n"));
        }
        if (p->depth < node->depth) {
            break;
        }
        p = p->next;
    }
    node->next = p;
    node->prev = p->prev;
    p->prev->next = node;
    p->prev = node;
    gScreenSprs.count++;
}

void sprListInit(void) {
    gSprs.sentinel.next = gSprs.sentinel.prev = &gSprs.sentinel;
    gSprs.count = 0;
    gSprs.sentinel.flags = SPR_FLAG_LATE;
}

void sprLink(Spr *node, Spr *after) {
    if (node->next != NULL) {
        return;
    }
    if (after == NULL) {
        after = &gSprs.sentinel;
        while (after != gSprs.sentinel.prev) {
            if (!(node->flags & SPR_FLAG_LATE) && (after->next->flags & SPR_FLAG_LATE)) {
                break;
            }
            after = after->next;
        }
    }
    node->prev = after;
    node->next = after->next;
    after->next->prev = node;
    after->next = node;
    gSprs.count++;
    node->unk1C = 0;
}

void sprUnlink(Spr *node) {
    if (node->next != NULL) {
        node->anim.desc.mode = SPR_ANIM_OFF;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        if (node->unk1C == 0) {
            node->next->unk1C = 0;
        }
        node->next = NULL;
        gSprs.count--;
    }
}

/* The HUD pass graphicsThread runs ahead of the text: the screen sprites
 * drawn below the text, the mode's HUD, and the alpha pulse of the three
 * queued text entries. */
void hudDraw(void) {
    Gfx *gfx;
    ScreenSpr *p;

    gfx = gDisplayListHead++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)sDlScreenSprGeom;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)sDlScreenSprMode;

    if (gScreenSprs.count != 0 && D_801EC7D9 != 0) {
        p = gScreenSprs.sentinel.next;
        while (p != &gScreenSprs.sentinel) {
            if (p->belowText != 0) {
                screenSprDraw(p);
            }
            p = p->next;
        }
    }

    /* The four-way test has to nest under the `== 4` rather than join it as a
     * fifth && term: left-associated && would fold the first two into the
     * bitwise form and lose the ROM's separate bne. */
    if (gGameState[0].mode == GAME_MODE_LEVEL) {
        if (gGameState[0].level != LEVEL_PRESENT && gGameState[0].level != LEVEL_SPBTWEEN &&
            gGameState[0].level != LEVEL_FLYTHRU && gGameState[0].level != LEVEL_FLYTHRU2) {
            hudDrawStatus();
        }
    }

    if (gGameState[0].mode == GAME_MODE_LEVEL && gGameState[0].level == LEVEL_FLYTHRU) {
        if (D_801ED62C != NULL) {
            D_801ED62C->a = (sineWave(2.0f, gModeFrames / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
        if (D_801ED630 != NULL) {
            D_801ED630->a = (sineWave(2.0f, (gModeFrames + 5) / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
        if (D_801ED634 != NULL) {
            D_801ED634->a = (sineWave(2.0f, (gModeFrames + 10) / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
    }
}

void screenSprDrawOver(void) {
    Gfx *gfx;
    ScreenSpr *p;

    gfx = gDisplayListHead++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)sDlScreenSprGeom;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)sDlScreenSprMode;

    if (gScreenSprs.count != 0 && D_801EC7D9 != 0) {
        p = gScreenSprs.sentinel.next;
        while (p != &gScreenSprs.sentinel) {
            if (p->belowText == 0) {
                screenSprDraw(p);
            }
            p = p->next;
        }
    }
}

/* Draws one screen sprite through the SDK sprite library, into the display
 * list at gScreenSprs.unk78 (screenSprDrawOver and hudDraw walk the list):
 * nothing once the cursor has passed this frame's buffer or a scale is zero;
 * otherwise it steps the frame list, then spInit, spMove/spColor/spScale,
 * a branch to spDraw's list, spFinish. Matching: notes/matching/screen.md. */
static void screenSprDraw(ScreenSpr *obj) {
    Sprite *sp = &obj->sprite;
    Gfx *gfx;
    Gfx *g;
    Texture *img;
    f32 hw;
    f32 hh;
    f32 px;
    f32 py;

    if (gFrameIndex) {
        if ((u32)D_80289218 < (u32)gScreenSprs.unk78) {
            return;
        }
    } else {
        if ((u32)D_8028D718 < (u32)gScreenSprs.unk78) {
            return;
        }
    }
    if (obj->scaleX == 0) {
        return;
    }
    if (obj->scaleY == 0) {
        return;
    }
    if (obj->frames != 0) {
        /* A multi-tile sprite (nbitmaps >= 2) is rebuilt from the new frame by
         * screenSprTile; a single-tile one just repoints its one tile. */
        if (obj->sprite.nbitmaps >= 2) {
            obj->pic = obj->frames->frames[obj->frame];
            screenSprTile(obj);
        } else {
            obj->sprite.bitmap->buf = (void *)obj->frames->frames[obj->frame]->pixels;
        }
        obj->frame++;
        if (obj->frame >= obj->frames->count) {
            obj->frame = 0;
        }
    }

    gfx = gDisplayListHead;
    spInit(&gfx);
    sp->rsp_dl_next = gScreenSprs.unk78;
    img = obj->pic;
    hw = img->width / 2.0f;
    hh = img->height / 2.0f;
    px = hw * (obj->scaleX / 1024.0f);
    px = obj->x - px;
    py = hh * (obj->scaleY / 1024.0f);
    py = obj->y - py;
    spMove(sp, (s32)px, (s32)py);
    spColor(sp, obj->r, obj->g, obj->b, obj->a);
    spScale(sp, obj->scaleX / 1024.0f, obj->scaleY / 1024.0f);
    g = gfx++;
    g->w0 = 0x06000000;
    g->w1 = (u32)spDraw(sp);
    gScreenSprs.unk78 = sp->rsp_dl_next;
    spFinish(&gfx);
    gDisplayListHead = gfx - 1;
}

void backdropDrawAll(void) {
    Backdrop *n;

    if (gBackdrops.count != 0) {
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = 0xE7000000;
            g->w1 = 0;
        }
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = 0x06000000;
            g->w1 = (u32)sDlBackdropMode;
        }
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = 0x06000000;
            g->w1 = (u32)sDlBackdropGeom;
        }

        for (n = gBackdrops.sentinel.next; n != &gBackdrops.sentinel; n = n->next) {
            if (n->unk60 != 0 && n->tex != 0) {
                Gfx *g = gDisplayListHead++;
                g->w0 = 0xFA000000;
                g->w1 = (n->unk6C << 24) | (n->unk6D << 16) | (n->unk6E << 8) | n->alpha;
                backdropDraw(n);
            }
        }
    }

    {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xE7000000;
        g->w1 = 0;
    }
}

/* Emits the node's primitive record plus its colour and position commands,
 * then a second copy at +0x30 when unk62 is set -- the wrapped-around half of
 * a scrolling element, kept on screen by the unk4C sign test. */
static void backdropDraw(Backdrop *n) {
    Gfx *g;

    func_801C6270(&n->unk18, n->tex->pixels, n->tex->palette, n->tex->width,
                  n->tex->width, n->tex->height, n->tex->fmt,
                  n->tex->siz, 0, 0);
    g = gDisplayListHead++;
    g->w0 = 0x09000018;
    g->w1 = OS_K0_TO_PHYSICAL(&n->unk18);
    g = gDisplayListHead++;
    g->w0 = 0xBE000000 | (n->unk5D << 8) | n->unk5F;
    g->w1 = ((0x100000 / n->unk58) << 16) | (u16)(0x100000 / n->unk5A);
    g = gDisplayListHead++;
    g->w0 = 0xBD000000;
    g->w1 = ((u16)n->unk4C << 16) | (u16)n->unk50;

    if (n->unk62 != 0) {
        func_801C6270(&n->unk30, n->tex->pixels, n->tex->palette, n->tex->width,
                      n->tex->width, n->tex->height, n->tex->fmt,
                      n->tex->siz, 0, 0);
        g = gDisplayListHead++;
        g->w0 = 0x09000018;
        g->w1 = OS_K0_TO_PHYSICAL(&n->unk30);
        g = gDisplayListHead++;
        g->w0 = 0xBE000000 | (n->unk5D << 8) | n->unk5F;
        g->w1 = ((0x100000 / n->unk58) << 16) | (u16)(0x100000 / n->unk5A);
        if (n->unk4C < 0) {
            if (n->unk4C + (n->tex->width * n->unk58 >> 8) < 0x500) {
                g = gDisplayListHead++;
                g->w0 = 0xBD000000;
                g->w1 = ((n->unk4C + (n->tex->width * n->unk58 >> 8)) << 16) | (u16)n->unk50;
            }
        } else if (n->unk4C > 0) {
            g = gDisplayListHead++;
            g->w0 = 0xBD000000;
            g->w1 = ((n->unk4C - (n->tex->width * n->unk58 >> 8)) << 16) | (u16)n->unk50;
        }
    }
}

void sprAnimStart(Spr *self, WidgetDesc *desc, u16 life) {
    self->anim.desc = *desc;
    self->flags = self->anim.desc.flags;
    self->anim.delay = 0;
    self->a = self->anim.desc.alphaStart;
    if (self->anim.desc.mode == SPR_ANIM_REVERSE_ONCE) {
        self->anim.frame = self->anim.desc.frames->count - 1;
        self->scaleX = self->scaleY = self->anim.desc.scaleEnd;
        self->flags |= SPR_FLAG_REVERSE;
    } else {
        self->anim.frame = 0;
        self->scaleX = self->scaleY = self->anim.desc.scaleStart;
        self->flags &= ~SPR_FLAG_REVERSE;
    }
    self->anim.life = self->anim.desc.life = life;
    if (self->anim.desc.mode == SPR_ANIM_RANDOM_LOOP) {
        self->anim.frame = randInt(self->anim.desc.frames->count);
        self->anim.desc.mode = SPR_ANIM_LOOP;
    }
    self->pic = desc->frames->frames[self->anim.frame];
}

/* step8/step16 interpolate a sprite's alpha / scale between the WidgetDesc's
 * end and start values over its life or its frames, storing only on a change.
 * sprAnimStep is byte-exact in the linked ROM only with fixup_asm.py's rule
 * 10 (notes/matching/screen.md). */
static __inline void step8(Spr *self, WidgetAnim *a, u8 from, s32 to) {
    if (from != to) {
        if (a->desc.life != 0) {
            self->a = from + (to - from) * a->life / a->desc.life;
        } else {
            self->a = from + (to - from) * (a->desc.frames->count - a->frame - 1) / (a->desc.frames->count - 1);
        }
    }
}

static __inline void step16(Spr *self, WidgetAnim *a, u16 from, s32 to) {
    if (from != to) {
        if (a->desc.life != 0) {
            self->scaleX = self->scaleY = from + (to - from) * a->life / a->desc.life;
        } else {
            self->scaleX = self->scaleY = from + (to - from) * (a->desc.frames->count - a->frame - 1) / (a->desc.frames->count - 1);
        }
    }
}

static void sprAnimStep(Spr *self) {
    WidgetAnim *a = &self->anim;

    if (self->anim.desc.life != 0) {
        self->anim.life--;
        if (self->anim.life == 0) {
            self->pic = 0;
            self->anim.desc.mode = SPR_ANIM_OFF;
            return;
        }
    }
    if (a->desc.mode == SPR_ANIM_FROZEN) {
        return;
    }
    step8(self, a, a->desc.alphaEnd, a->desc.alphaStart);
    step16(self, a, a->desc.scaleEnd, a->desc.scaleStart);
    if (a->desc.mode == SPR_ANIM_STILL) {
        return;
    }
    if (a->frame >= a->desc.frames->count) {
        if (a->desc.mode == SPR_ANIM_LOOP) {
            a->frame = 0;
        } else if (a->desc.mode == SPR_ANIM_ONCE) {
            self->pic = 0;
            return;
        }
    } else if (a->desc.mode == SPR_ANIM_REVERSE_ONCE) {
        if (a->frame == 0) {
            self->pic = 0;
            return;
        }
    }
    self->pic = a->desc.frames->frames[a->frame];
    if (a->delay > 0) {
        a->delay -= 0x20;
        return;
    }
    if (self->flags & SPR_FLAG_REVERSE) {
        a->frame--;
    } else {
        a->frame++;
    }
    a->delay += a->desc.frameDelay;
    if (a->desc.mode == SPR_ANIM_PINGPONG) {
        if (a->frame >= a->desc.frames->count) {
            self->flags |= SPR_FLAG_REVERSE;
            a->frame--;
        } else if (a->frame == 0) {
            self->flags &= ~SPR_FLAG_REVERSE;
        }
    }
}

/* Draws the SprList chain from the head until it reaches a node flagged
 * unk21 & 1, and hands that node back; sprDrawListFrom is the same walk resumed
 * from a given node. The `addu $v0,$s0,$zero` in every branch delay slot is
 * that live return value -- src/game/draw.c stores the result and passes
 * it on. */
Spr *sprDrawList(void) {
    f32 mtxF[16];
    Spr *p;

    gSprs.lastPic = 0;
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)sDlSprGeom; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)sDlSprMode; }
    D_8028DCC8 = 0x1F400 / (gFog.max - gFog.min);
    if (D_801ED403 != 0) {
        Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)sDlSpr2Cycle;
    }
    func_801C5710(gGfxFrame + 0x4080, gGfxFrame, mtxF);
    func_801C5398(D_8028DC88, mtxF);
    gSprs.lateModeSet = 0;
    if (D_801ED403 != 0) {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC4113078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
    } else {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00553078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
    }
    if (gWorldFrozen != 0) {
        p = gSprs.sentinel.next;
        while (p != &gSprs.sentinel && (p->flags & SPR_FLAG_LATE) == 0) {
            sprDraw(p);
            p = p->next;
        }
    } else {
        p = gSprs.sentinel.next;
        while (p != &gSprs.sentinel && (p->flags & SPR_FLAG_LATE) == 0) {
            sprDraw(p);
            if (p->anim.desc.mode != SPR_ANIM_OFF) {
                sprAnimStep(p);
            }
            p = p->next;
        }
    }
    return p;
}

void sprDrawListFrom(Spr *first) {
    f32 mtxF[16];
    Spr *p;

    gSprs.lastPic = 0;
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)sDlSprGeom; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)sDlSprMode; }
    D_8028DCC8 = 0x1F400 / (gFog.max - gFog.min);
    if (D_801ED403 != 0) {
        Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)sDlSpr2Cycle;
    }
    func_801C5710(gGfxFrame + 0x4080, gGfxFrame, mtxF);
    func_801C5398(D_8028DC88, mtxF);
    if (D_801ED403 != 0) {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC4113078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
    } else {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00553078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
    }
    p = first;
    if (gWorldFrozen != 0) {
        while (p != &gSprs.sentinel) {
            sprDraw(p);
            p = p->next;
        }
    } else {
        while (p != &gSprs.sentinel) {
            sprDraw(p);
            if (p->anim.desc.mode != SPR_ANIM_OFF) {
                sprAnimStep(p);
            }
            p = p->next;
        }
    }
}

/* Projects one billboard, culls it against the near/far radii, the frustum and
 * the screen rectangle, then emits its prim/fog colour and hands the rest to
 * sprDrawRect. Matching: notes/matching/screen.md. */
static void sprDraw(Spr *spr) {
    f32 d;
    f32 pw;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 a;
    f32 t;
    s32 w;
    s32 h;
    s32 sscale;
    s32 tscale;

    if (spr->pic == NULL) {
        return;
    }
    if (spr->scaleX == 0) {
        return;
    }
    if (spr->scaleY == 0) {
        return;
    }

    d = vec3DistSq(&gCamEye.pos, &spr->pos.x);
    if (d > (f32)(gViewFar * gViewFar)) {
        return;
    }
    if (d < (f32)(gViewNear * gViewNear)) {
        return;
    }

    pw = D_8028DC88[0][3] * spr->pos.x + D_8028DC88[1][3] * spr->pos.y + D_8028DC88[2][3] * spr->pos.z + D_8028DC88[3][3];
    if (pw <= 0.0f) {
        return;
    }
    sz = D_8028DC88[0][2] * spr->pos.x + D_8028DC88[1][2] * spr->pos.y + D_8028DC88[2][2] * spr->pos.z + D_8028DC88[3][2];
    if (sz < 0.0f) {
        return;
    }
    sx = D_8028DC88[0][0] * spr->pos.x + D_8028DC88[1][0] * spr->pos.y + D_8028DC88[2][0] * spr->pos.z + D_8028DC88[3][0];
    sx = sx * gViewport / pw + D_80202278;
    sz = (sz * D_80202274 / pw + D_8020227C) * 32.0f;
    sy = D_8028DC88[0][1] * spr->pos.x + D_8028DC88[1][1] * spr->pos.y + D_8028DC88[2][1] * spr->pos.z + D_8028DC88[3][1];
    sy = sy * D_80202272 / pw + D_8020227A;

    t = (sz - 16360.0f) / 16360.0f * D_8028DCC8 + 255.0f - D_8028DCC8;
    a = (t < 0.0f) ? 0.0f : t;
    if (a >= 255.0f) {
        return;
    }

    sy = 960.0f - sy;
    d = sqrtf(d);

    w = spr->scaleX * 33;
    sx = sx + (f32)((spr->offsetX * w) << 4) / (d * gViewFov);
    if (sx > 1280.0f) {
        return;
    }
    if (sx + (f32)((spr->pic->width * w) << 4) / (d * gViewFov) <= 0.0f) {
        return;
    }
    h = spr->scaleY * 33;
    sy = sy + (f32)((spr->offsetY * h) << 4) / (d * gViewFov);
    if (sy > 960.0f) {
        return;
    }
    if (sy + (f32)((spr->pic->height * h) << 4) / (d * gViewFov) <= 0.0f) {
        return;
    }

    if (gSprs.lateModeSet == 0 && (spr->flags & SPR_FLAG_LATE)) {
        gSprs.lateModeSet = 1;
        if (D_801ED403 != 0) {
            Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC4104B50;
        } else {
            Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00504B50;
        }
    }
    if (D_801ED403 != 0) {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xF8000000;
        g->w1 = (gFog.r << 24) | (gFog.g << 16) | (gFog.b << 8) | ((u32)a & 0xFF);
    }
    {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xFA000000;
        g->w1 = (spr->r << 24) | (spr->g << 16) | (spr->b << 8) | spr->a;
    }
    sscale = (s32)(d * gViewFov);
    tscale = sscale;
    sscale = (sscale << 8) / (spr->scaleX * 33);
    tscale = (tscale << 8) / (spr->scaleY * 33);
    sprDrawRect(&gDisplayListHead, spr, sx, sy, (s32)sz, sscale, tscale);
    {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xE7000000;
        g->w1 = 0;
    }
    gSprs.lastPic = spr->pic;
}

/* Emits one sprite's textured rectangle (sprDraw is the only caller):
 * G_SETPRIMDEPTH from depth, the TLUT/tile load when the picture differs
 * from gSprs.lastPic (by Texture.unk1A: CI4, CI8, 16b, 32b), then G_TEXRECT.
 * scaleS/scaleT are the s/t steps (1 << 10 = 1:1); SPR_FLAG_FLIP_X/Y mirror
 * the rectangle. Matching: notes/matching/screen.md. */
static void sprDrawRect(Gfx **dlp, Spr *w, f32 x, f32 y, s32 depth, s32 scaleS, s32 scaleT) {
    Gfx *dl = *dlp;
    s32 dtdy;
    s32 dsdx;
    s32 xoff;
    s32 yoff;
    s32 uls;
    s32 ult;
    f32 lrx;
    f32 lry;

    {
        Gfx *g = dl++;
        g->w0 = 0xEE000000;
        g->w1 = (u16)depth << 16;
    }

    dsdx = scaleS;
    if (w->flags & SPR_FLAG_FLIP_X) {
        dsdx = -dsdx;
    }
    dtdy = scaleT;
    if (w->flags & SPR_FLAG_FLIP_Y) {
        dtdy = -dtdy;
    }

    /* -16 is -0.5 texel in the S10.5 s/t format; for scaleS >= 0x200 the t
     * origin is pulled back a further 8 per unit of ((s32)y & 3). */
    yoff = -16;
    if (scaleS >= 0x200) {
        yoff -= ((s32) y & 3) * 8;
    }
    xoff = -16;

    if (w->pic != gSprs.lastPic) {
        switch (w->pic->siz) {
        case G_IM_SIZ_4b:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->pic->palette;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE8000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000100;
                g->w1 = 0x07000000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF0000000;
                g->w1 = 0x0703C000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD080000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width >> 1) - 1) & 0xFFF);
                g->w1 = w->pic->pixels;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->pic->fmt & 7) << 21) | ((((w->pic->width >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->pic->width - 1) * 2 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000000 | ((w->pic->fmt & 7) << 21) | ((((w->pic->width >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            break;
        case G_IM_SIZ_8b:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->pic->palette;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE8000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000100;
                g->w1 = 0x07000000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF0000000;
                g->w1 = 0x073FC000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD080000 | ((w->pic->fmt & 7) << 21) | ((w->pic->width - 1) & 0xFFF);
                g->w1 = w->pic->pixels;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            break;
        case G_IM_SIZ_16b:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000 | ((w->pic->fmt & 7) << 21) | ((w->pic->width - 1) & 0xFFF);
                g->w1 = w->pic->pixels;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            break;
        case G_IM_SIZ_32b:
            {
                Gfx *g = dl++;
                g->w0 = 0xFD180000 | ((w->pic->fmt & 7) << 21) | ((w->pic->width - 1) & 0xFFF);
                g->w1 = w->pic->pixels;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->pic->fmt & 7) << 21) | (((w->pic->width * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->pic->width - 1) * 4 & 0xFFF) << 12) | ((w->pic->height - 1) * 4 & 0xFFF);
            }
            break;
        }
    }

    lrx = w->pic->width - 1;
    lrx *= 4096.0f;
    lrx /= scaleS;
    lrx += x;
    lry = w->pic->height - 1;
    lry *= 4096.0f;
    lry /= scaleT;
    lry += y;

    if (w->flags & SPR_FLAG_FLIP_X) {
        uls = w->pic->width * 32 - xoff - 32;
    } else {
        uls = xoff;
    }
    if (w->flags & SPR_FLAG_FLIP_Y) {
        ult = w->pic->height * 32 - yoff - 32;
    } else {
        ult = yoff;
    }

    {
        Gfx *g = dl++;

        g->w0 = 0xE4000000 | ((MAX((s16) lrx, 0) & 0xFFF) << 12) | (MAX((s16) lry, 0) & 0xFFF);
        g->w1 = ((MAX((s16) x, 0) & 0xFFF) << 12) | (MAX((s16) y, 0) & 0xFFF);
    }
    {
        Gfx *g2 = dl++;

        g2->w0 = 0xB4000000;
        g2->w1 = (((s16) x < 0 ? ((s16) dsdx < 0 ? uls - MAX(((s16) x * (s16) dsdx) >> 7, 0)
                                                : uls - MIN(((s16) x * (s16) dsdx) >> 7, 0))
                               : uls) << 16)
               | ((y < 0.0f ? ((s16) dtdy < 0 ? ult - MAX(((s16) y * (s16) dtdy) >> 7, 0)
                                              : ult - MIN(((s16) y * (s16) dtdy) >> 7, 0))
                            : ult) & 0xFFFF);
    }
    {
        Gfx *g = dl++;
        g->w0 = 0xB3000000;
        g->w1 = (dsdx << 16) | (u16) dtdy;
    }
    *dlp = dl;
}

/* Places every backdrop for the frame. A node with unk62 set is a
 * cylindrical scroller: x from the bearing of the camera-to-target vector,
 * wrapped into one strip width, y from the camera pitch, clamped. A node with
 * a parent (unk08) is placed relative to the parent and culled against the
 * 1280x960 screen box. unk60 is the flag backdropDrawAll tests. Matching:
 * notes/matching/screen.md. */
void backdropPlaceAll(void) {
    u8 mtx[0x40];
    f32 mtxF[16];
    Vec3f look;
    Vec3f ahead;
    Backdrop *n;
    Backdrop *par;
    s32 hw;
    s32 hh;
    f32 x;
    f32 y;
    f32 t;

    func_801C5710(gGfxFrame + 0x4080, gGfxFrame, mtxF);
    func_801C5398(mtx, mtxF);

    for (n = gBackdrops.sentinel.next; n != &gBackdrops.sentinel; n = n->next) {
        if (n->unk62 != 0) {
            /* VSUB (include/game.h): every operand an address. All three
             * loads of the actor's position are absolute (lui/lwc1 %lo) in
             * the ROM, inside this loop, which has a call in it; the direct
             * members `gCamEye.pos.x/.y/.z` give 0/4/8 off one register
             * and a function a word longer. */
            VSUB(&look, &gCamera.lookAt.pos, &gCamEye.pos);
            vec3Normalize(&look);
            hw = (n->tex->width * n->unk58) >> 9;
            hh = (n->tex->height * n->unk5A) >> 9;
            x = -(atan2Table(look.z, look.x) * n->unk62 * hw) / 3.141592654;
            n->unk68 = x + hw * n->unk62;
            while (x < -(hw << 1)) {
                x = x + (hw << 1);
            }
            while (x > (hw << 1)) {
                x = x - (hw << 1);
            }
            ahead.x = 0.0f;
            ahead.z = 500.0f;
            vec3RotateY(&ahead, &ahead, gCamEye.rot.x);
            t = (ahead.x + n->unk66) / 2.0f + 136.0f;
            y = (t < (f32)(hh + D_801ED638)) ? t : (f32)(hh + D_801ED638);
        } else if (n->unk08 == NULL) {
            hw = (n->tex->width * n->unk58) >> 9;
            hh = (n->tex->height * n->unk5A) >> 9;
            x = hw;
            y = hh;
        } else {
            par = n->unk08;
            hw = (par->tex->width * par->unk58) >> 9;
            hw = hw * par->unk62;
            x = par->unk68 + n->unk0C * 4.0f;
            if (x > hw) {
                x = x - hw * 2;
            }
            hw = (n->tex->width * n->unk58) >> 9;
            if (x - hw > 1280.0f) {
                n->unk60 = 0;
                continue;
            }
            if (x + hw < 0.0f) {
                n->unk60 = 0;
                continue;
            }
            hh = (n->tex->height * n->unk5A) >> 9;
            y = par->unk50 + n->unk10 * 4.0f;
            if (y - hh > 960.0f) {
                n->unk60 = 0;
                continue;
            }
            if (y + hh < 0.0f) {
                n->unk60 = 0;
                continue;
            }
        }
        n->unk60 = 1;
        n->unk4C = (s32)x - hw;
        n->unk50 = (s32)y - hh;
    }
}

/* Draws the fade actor over the frame with the fog switched off for the
 * duration. Matching (the flag through a pointer, the store in both arms):
 * notes/matching/screen.md. */
void screenFadeDraw(void) {
    u8 *flag;
    u8 saved;
    f32 t;

    flag = &D_801ED403;
    saved = *flag;
    *flag = 0;
    gfxInitState();
    D_801EC818 = 1;
    gfxSetupView();
    gfxLoadModelIdentity();
    gfxSetupViewOrigin();
    if (gVtxHead != NULL) {
        actorDraw(&gFadePlane);
        if (gViewFov >= 0x47) {
            t = 150.0f;
            if (gGameState[0].starFade < 0x97) {
                t = gGameState[0].starFade;
            }
            gFadeStar.pos.z = t;
        } else {
            gFadeStar.pos.z = gGameState[0].starFade;
        }
        actorDraw(&gFadeStar);
        gFadeStar.rot.z = gFadeStar.rot.z + 0.12;
        eulerToQuat(&gFadeStar.orient, &gFadeStar.rot.x);
    }
    D_801ED403 = saved;
}

void screenFadeOut(void) {
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 0;
    gGameState[0].fadeTarget = 300;
    gGameState[0].starFade = 0;
    if (gGameState[0].mode == GAME_MODE_LEVEL || gGameState[0].mode == GAME_MODE_MENU) {
        gGameState[0].starFadeTarget = 600;
    } else {
        gGameState[0].starFadeTarget = 0;
    }
}

void screenFadeIn(void) {
    fadeSetRgb(0, 0, 0);
    gGameState[0].fade = 300;
    gGameState[0].fadeTarget = 0;
    gGameState[0].starFadeTarget = 0;
    if (gGameState[0].mode == GAME_MODE_LEVEL || gGameState[0].mode == GAME_MODE_MENU || gGameState[0].mode == GAME_MODE_END_OF_WORLD || gGameState[0].mode == GAME_MODE_END_OF_LEVEL) {
        gGameState[0].starFade = 600;
    } else {
        gGameState[0].starFade = 0;
    }
}

s32 screenFadeIsOut(void) {
    if (gGameState[0].fade >= 0x114 && gGameState[0].fadeTarget >= 0x114) {
        return 1;
    }
    return 0;
}

static s32 screenFadeIsIn(void) {
    return *(s32 *)&gGameState[0].fade == 0;
}

/* Sets the fade colour and level and GameState.unk10. The parameters are
 * s16 by their callers' evidence (notes/matching/screen.md). */
void screenFadeSet(s16 r, s16 g, s16 b, s16 fade, s16 arg4) {
    fadeSetRgb(r, g, b);
    gGameState[0].fade = fade;
    gGameState[0].unk10 = arg4;
}

/* The display-list macros hudDrawStatus uses. Each one declares its own
 * block-local Gfx pointer rather than assigning a shared one: with a single
 * function-wide `Gfx *gfx` the pseudo lives across every emit site and local
 * allocation inserts a copy at each one, where the ROM gets a fresh register
 * per macro body. */
#define gDPPipeSync(pkt)                                                    \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xE7000000;                                                    \
    _g->w1 = 0;                                                             \
}

#define gDPSetRenderMode(pkt, mode)                                         \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xB900031D;                                                    \
    _g->w1 = (u32)(mode);                                                   \
}

#define gDPSetCycleType(pkt, type)                                          \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xBA001402;                                                    \
    _g->w1 = (u32)(type);                                                   \
}

#define gDPSetFillColor(pkt, d)                                             \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xF7000000;                                                    \
    _g->w1 = (u32)(d);                                                      \
}

#define gDPFillRectangle(pkt, ulx, uly, lrx, lry)                           \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xF6000000 | (((lrx) & 0x3FF) << 14) | (((lry) & 0x3FF) << 2); \
    _g->w1 = (((ulx) & 0x3FF) << 14) | (((uly) & 0x3FF) << 2);              \
}

#define gSPDisplayList(pkt, dl)                                             \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0x06000000;                                                    \
    _g->w1 = (u32)(dl);                                                     \
}

#define GPACK_RGBA5551(r, g, b, a) \
    ((((r) << 8) & 0xf800) | (((g) << 3) & 0x7c0) | (((b) >> 2) & 0x3e) | ((a) & 0x1))

/* The HUD: the pause/inventory screen when gShowPadSprites is set, otherwise
 * the eased counters and their text, the lives row, the boss health bar on
 * boss levels, and the gauge the other modes draw with fill rectangles.
 * Matching: notes/matching/screen.md. */
static void hudDrawStatus(void) {
    s16 sp10[4];
    Gfx *gfx;
    ScreenSpr *o;
    Meter *m;
    s32 i;
    s32 j;
    s32 k;
    s32 t;
    s32 x;
    s32 y;
    s32 h;
    s32 xx;
    s32 d;
    s32 yy;     /* y - d of the current tip pixel, one per draw site */
    u32 xs;     /* the bar's left-edge field, (x & 0x3FF) << 14 */
    u8 r;
    u8 g;
    u8 b;

    if (gModeFrames <= 0) {
        return;
    }
    textSetFont(TEXT_FONT_BIG);

    if (gShowPadSprites != 0) {
        /* Inventory screen: ease the cursor toward the selected cell, snapping
         * when it is within a pixel, then draw the eleven panels and grey out
         * the entries whose pickup has not been found yet. */
        screenSprDraw(&gPadSprites[0]);
        if (gPads[gPadPort].stickX == 0 &&
            abs((s32)(gPadSprites[9].x - gPadSprites[0].x - (f32)D_801ED658)) < 2) {
            gPadSprites[9].x = gPadSprites[0].x + (f32)D_801ED658;
        } else {
            gPadSprites[9].x = gPadSprites[9].x +
                (gPadSprites[0].x + (f32)D_801ED658 +
                 (f32)gPads[gPadPort].stickX / D_801ED654 - gPadSprites[9].x) / 2.0;
        }
        if (gPads[gPadPort].stickY == 0 &&
            abs((s32)(gPadSprites[9].y - gPadSprites[0].y - (f32)D_801ED65A)) < 2) {
            gPadSprites[9].y = gPadSprites[0].y + (f32)D_801ED65A;
        } else {
            gPadSprites[9].y = gPadSprites[9].y +
                (gPadSprites[0].y + (f32)D_801ED65A -
                 (f32)gPads[gPadPort].stickY / D_801ED654 - gPadSprites[9].y) / 2.0;
        }
        for (i = 0; i < 11; i++) {
            screenSprDraw(&gPadSprites[i]);
        }

        /* Each tint is written out rather than shared through a helper: with a
         * single `u8 c` holding the result, jump.c collapses the inner test
         * into a branchless xori/negu/ori the ROM does not have. */
        if (gPads[gPadPort].down[PAD_A] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_A]) {
            gPadSprites[2].r = gPadSprites[2].g = gPadSprites[2].b = 0x64;
        } else {
            gPadSprites[2].r = gPadSprites[2].g = gPadSprites[2].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_B] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_B]) {
            gPadSprites[3].r = gPadSprites[3].g = gPadSprites[3].b = 0x64;
        } else {
            gPadSprites[3].r = gPadSprites[3].g = gPadSprites[3].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_Z] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_Z]) {
            gPadSprites[4].r = gPadSprites[4].g = gPadSprites[4].b = 0x64;
        } else {
            gPadSprites[4].r = gPadSprites[4].g = gPadSprites[4].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_CUP] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_CUP]) {
            gPadSprites[5].r = gPadSprites[5].g = gPadSprites[5].b = 0x64;
        } else {
            gPadSprites[5].r = gPadSprites[5].g = gPadSprites[5].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_CDOWN] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_CDOWN]) {
            gPadSprites[6].r = gPadSprites[6].g = gPadSprites[6].b = 0x64;
        } else {
            gPadSprites[6].r = gPadSprites[6].g = gPadSprites[6].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_CLEFT] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_CLEFT]) {
            gPadSprites[7].r = gPadSprites[7].g = gPadSprites[7].b = 0x64;
        } else {
            gPadSprites[7].r = gPadSprites[7].g = gPadSprites[7].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_CRIGHT] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_CRIGHT]) {
            gPadSprites[8].r = gPadSprites[8].g = gPadSprites[8].b = 0x64;
        } else {
            gPadSprites[8].r = gPadSprites[8].g = gPadSprites[8].b = 0xFF;
        }
        if (gPads[gPadPort].down[PAD_R] == 0 && D_801ED650 < gPads[gPadPort].sincePressed[PAD_R]) {
            gPadSprites[10].r = gPadSprites[10].g = gPadSprites[10].b = 0x64;
        } else {
            gPadSprites[10].r = gPadSprites[10].g = gPadSprites[10].b = 0xFF;
        }
        return;
    }

    /* Every readout halves the distance to its target, and the second pair
     * doubles as the alpha of the entry's queued text. */
    for (i = 0; i < 9; i++) {
        m = &gHudMeters[i];
        if (m->target != m->value) {
            m->value = m->value + (m->target - m->value) / 2;
        }
        if (m->alphaTarget != m->alpha) {
            m->alpha = m->alpha + (m->alphaTarget - m->alpha) / 2;
        }
        if (m->text != NULL) {
            m->text->a = m->alpha;
        }
    }

    sprintf(gHudMeters[1].text->text, "%8d", gPlayerStats[PSTAT_SCORE]);

    /* Three lives pips, filled or empty, drawn from the same two templates. */
    for (i = 0; i < 3; i++) {
        o = (i < gPlayerStats[PSTAT_HEALTH]) ? &D_8028F5A0 : &D_8028F618;
        o->scaleX = o->scaleY = gHudMeters[2].value;
        o->a = gHudMeters[2].alpha;
        o->x = (f32)(i * 0x10 + 0x20);
        screenSprDraw(o);
    }

    D_8028F708.y = 210.0f;
    D_8028F708.scaleX = D_8028F708.scaleY = gHudMeters[3].value;
    D_8028F708.a = gHudMeters[3].alpha;
    D_8028F708.x = 280.0f;
    screenSprDraw(&D_8028F708);

    for (i = 0; i < 4; i++) {
        gHudMeters[3].text->text[i] = 0;
    }
    /* The lives count, clamped at zero, then a '*' appended by hand.
     *
     * The clamp is a plain conditional. The ROM's branchless nor/sra/and is
     * what cc1 itself makes of `x < 0 ? 0 : x`; writing the mask out by hand
     * (`x & (~x >> 31)`) yields the same three ALU ops but in a different RTL
     * order, and sched1 then emits the fmt ($a1) setup after the text-pointer
     * load instead of first: 1080/1085 against 1085/1085 for this spelling.
     * `x > 0 ? x : 0` and `x >= 0 ? x : 0` also match; `x <= 0 ? 0 : x`
     * does not (1079).
     *
     * strlen must be the compiler BUILTIN (see its prototype above the
     * function). The ROM loads each store's base pointer (lui/lw 0x4E1C into
     * $s0) BEFORE the jal and carries it across the call in a callee-saved
     * register, while the call's own argument is re-read through the hoisted
     * slot address in $s1. That order exists only if the call is not
     * pre-expanded: expand_expr's MODIFY_EXPR case runs preexpand_calls() over
     * the statement, which hoists an ordinary CALL_EXPR in front of the
     * lvalue's base, but explicitly skips DECL_BUILT_IN callees. With the
     * builtin, expand_assignment expands the ARRAY_REF base first and the
     * strlen second (still an out-of-line library call -- MIPS has no
     * strlensi pattern, and the argument is not a constant string). With
     * text.c's builtin-conflicting `s32 strlen(u8 *)`, or with a
     * plain func_801D20F8 extern, the base is fetched after the jal into $v1
     * and the function drops to 1072/1068. */
    sprintf(gHudMeters[3].text->text, "%2d", gPlayerStats[PSTAT_LIVES] < 0 ? 0 : gPlayerStats[PSTAT_LIVES]);
    gHudMeters[3].text->text[strlen(gHudMeters[3].text->text)] = '*';
    gHudMeters[3].text->text[strlen(gHudMeters[3].text->text) + 1] = 0;

    if (gGameState[0].level == LEVEL_ATLANTIS_BOSS || gGameState[0].level == LEVEL_CARNIVAL_BOSS || gGameState[0].level == LEVEL_PIRATES_BOSS ||
        gGameState[0].level == LEVEL_SPACE_BOSS_2 || gGameState[0].level == LEVEL_PREHIST_BOSS) {
        /* Boss levels: one panel per full boss-bar segment, then the partly
         * drained segment, forced white while the boss flashes.
         *
         * Two measured choices (ablations against the 1085/1085 text):
         * D_802997BC is declared and read as element [0] of an array of Boss
         * pointers -- as a scalar `Boss *` the function drops to 1064 -- and
         * the alpha (unk23) is stored before the x position (unk0C), which is
         * the ROM's store order; swapping the two statements gives 1073. */
        for (i = 0; i < D_802997BC[0]->unk00; i++) {
            D_8028DA40[i].x = (f32)(i * 0x20 + 0x2C);
            screenSprDraw(&D_8028DA40[i]);
        }
        if (D_802997BC[0]->unk30 == 0) {
            return;
        }
        D_8028DA40[i].scaleY = D_8028DA40[i].scaleX = ((0x14 - D_802997BC[0]->unk30) << 7) + 0x400;
        D_8028DA40[i].a = D_802997BC[0]->unk30 * 255 / 20;
        D_8028DA40[i].x = (f32)(i * 0x20 + 0x40);
        if (D_802997BC[0]->unk30 >= 0x14) {
            r = D_8028DA40[i].r;
            g = D_8028DA40[i].g;
            b = D_8028DA40[i].b;
            D_8028DA40[i].r = 0xFF;
            D_8028DA40[i].g = 0xFF;
            D_8028DA40[i].b = 0xFF;
        }
        screenSprDraw(&D_8028DA40[i]);
        if (D_802997BC[0]->unk30 < 0x14) {
            return;
        }
        D_8028DA40[i].r = r;
        D_8028DA40[i].g = g;
        D_8028DA40[i].b = b;
        return;
    }

    if (gGaribTotal != 0) {
        D_80289320.a = gHudMeters[0].alpha;
        D_80289320.scaleX = D_80289320.scaleY = gHudMeters[0].value;
        screenSprDraw(&D_80289320);
        if (gPlayerStats[PSTAT_GARIBS] >= gGaribTotal && gGaribTotal > 0) {
            /* All collected: pulse the label. The 2147483648.0f in the pool is
             * gcc's float-to-unsigned bias for the u8 store, not a constant the
             * author wrote. */
            gHudMeters[0].text->b = 0x80;
            /* Both colour chains are written r = g = value: the ROM stores g
             * first, then r. The reversed chain costs a row at each of the
             * two sites (1083 / 1084). */
            gHudMeters[0].text->r = gHudMeters[0].text->g =
                sineWave(3.0f, (f32)gModeFrames, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            gHudMeters[0].text->b = 0;
            gHudMeters[0].text->r = gHudMeters[0].text->g = 0xFF;
        }
        sprintf(gHudMeters[0].text->text, "%d/%d", gPlayerStats[PSTAT_GARIBS], gGaribTotal);
    }

    gDPPipeSync(gDisplayListHead++);
    gDPSetRenderMode(gDisplayListHead++, 0x0F0A4000);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);

    /* Up to five bars in a two-column grid, each with a wobbling tip made of
     * one-pixel rectangles. The skip test is spelled positively -- three ors
     * around the body rather than a negated `continue` guard -- because fold
     * merges the first two terms into the ROM's single bitwise test. */
    for (i = 0, j = 0; i < 15; i++) {
        if (gPlayerStats[PSTAT_POWERUP(i)] < 3) {
            continue;
        }
        if (gBallState.unk160 == 0 || i < POWERUP_BOWLING || i >= POWERUP_BOOMER) {
            gDPSetFillColor(gDisplayListHead++,
                            (GPACK_RGBA5551(D_801F19C0[i + 1].r, D_801F19C0[i + 1].g,
                                            D_801F19C0[i + 1].b, 1) << 16) |
                            GPACK_RGBA5551(D_801F19C0[i + 1].r, D_801F19C0[i + 1].g,
                                           D_801F19C0[i + 1].b, 1));
            if (gPlayerStats[PSTAT_POWERUP(i)] < 10) {
                t = (gPlayerStats[PSTAT_POWERUP(i)] - 10) * 3;
                sp10[j] = ((j & 1) != 0) ? -t : t;
            } else {
                sp10[j] = 0;
            }
            x = (j % 2) * 260 + D_801ED648 + sp10[j];
            y = (j / 2) * D_801ED640 + D_801ED644;
            /* The bar's rectangle is emitted by hand rather than through
             * gDPFillRectangle because its height depends on the clamp:
             * w0 is stored first, then h is computed and clamped, then w1.
             * xs (the left-edge field) must be its own statement above the
             * clamp -- folding it into the w1 expression gives 1074. */
            gfx = gDisplayListHead++;
            gfx->w0 = 0xF6000000 | (((x + 8) & 0x3FF) << 14) | ((y & 0x3FF) << 2);
            h = gPlayerStats[PSTAT_POWERUP(i)] / 18;
            xs = (x & 0x3FF) << 14;
            if (h > 0x38) {
                h = 0x38;
            }
            gfx->w1 = xs | (((y - h) & 0x3FF) << 2);
            if (gPlayerStats[PSTAT_POWERUP(i)] >= 10) {
                for (k = 0; k < D_801ED64C; k++) {
                    if (k < D_801ED64C / 2) {
                        xx = x + randInt(8) + sp10[j];
                        h = gPlayerStats[PSTAT_POWERUP(i)] / 18;
                        if (h > 0x38) {
                            h = 0x38;
                        }
                        d = h + 1;
                        /* Every tip site takes y - d once into yy and uses
                         * it for both corners; spelling y - d inline at each
                         * operand gives 1059. */
                        yy = y - d;
                        gDPFillRectangle(gDisplayListHead++, xx, yy, xx + 1, yy + 1);
                    } else {
                        xx = x + randInt(8) + sp10[j];
                        if (randInt(2) == 1) {
                            h = gPlayerStats[PSTAT_POWERUP(i)] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 3;
                            yy = y - d;
                            gDPFillRectangle(gDisplayListHead++, xx, yy, xx, yy);
                        } else {
                            h = gPlayerStats[PSTAT_POWERUP(i)] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 2;
                            yy = y - d;
                            gDPFillRectangle(gDisplayListHead++, xx, yy, xx + 1, yy + 1);
                        }
                    }
                }
            }
            gDPPipeSync(gDisplayListHead++);
            j++;
            if (j == 5) {
                break;
            }
        }
    }

    gDPPipeSync(gDisplayListHead++);
    gSPDisplayList(gDisplayListHead++, sDlScreenSprGeom);
    gSPDisplayList(gDisplayListHead++, sDlScreenSprMode);

    /* Second pass over the same bars, placing the sprite that caps each one. */
    for (i = 0, j = 0; i < 15; i++) {
        if (gPlayerStats[PSTAT_POWERUP(i)] < 3) {
            continue;
        }
        if (gBallState.unk160 == 0 || i < POWERUP_BOWLING || i >= POWERUP_BOOMER) {
            /* Same left-to-right shape as the first pass's
             * `(j % 2) * 260 + D_801ED648 + sp10[j]`, with the constant in
             * the middle. The ROM adds 0x22 to the lh'd sp10[j] ($a1) and then
             * adds the column product to that; the grouping
             * `(j % 2) * 260 + (sp10[j] + 0x22)` lets fold reassociate 0x22
             * onto the product (addiu on $v0, 1079), and a separate temporary
             * for sp10[j] + 0x22 perturbs allocation across the loop (1074). */
            D_8028F3D0[j].x = (f32)((j % 2) * 260 + 0x22 + sp10[j]);
            screenSprDraw(&D_8028F3D0[j]);
            j++;
            if (j == 5) {
                break;
            }
        }
    }
}

/* Loads the six texture banks. The six filenames are this function's own
 * literals, in the run between hudDrawStatus's and debrisBurst's. */
void debrisInit(void) {
    ScreenDebris *p;
    s32 i;

    for (i = 0; i < 0x28; i++) {
        p = &gDebris[i];
        gDebris[i].inUse = 0;
        gDebris[i].life = 0;
        p->scaleX = p->scaleY = 0x400;
        p->x = 0;
        p->y = 0;
        p->depth = 1;
        p->a = 0xFF;
        p->next = 0;
    }

    texFind(&gDebrisSparkPic, crcString("sspark1.bmp"), 0);
    texFind(&gDebrisLivesPic, crcString("numlives01.bmp"), 0);
    texFind(&gDebrisRainPic, crcString("raindrop.bmp"), 0);
    texFind(&gDebrisSnowPic, crcString("ai_snow.bmp"), 0);
    texFind(&gDebrisYesPic, crcString("yes.bmp"), 0);
    texFind(&gDebrisNoPic, crcString("no.bmp"), 0);
}

/* Spreads `count` debris sprites evenly around a circle, one debrisSpawn
 * each; only v.x and v.z are read. Matching: notes/matching/screen.md. */
void debrisBurst(s32 x, s32 y, s32 count, s32 kind) {
    Vec3f v;
    s32 i;
    f32 step;
    f32 ang;

    step = 6.28 / count;
    ang = randInt(6);
    ang = ang / 3.0f;
    for (i = 0; i < count; i++) {
        v.z = 3.0f;
        v.x = 0.0f;
        vec3RotateY(&v, &v, ang);
        if (kind == DEBRIS_SPARK) {
            v.z = v.z + 1.2;
        }
        debrisSpawn(x, y, v.x, v.z, kind, 0);
        ang = ang + step;
    }
}

/* Takes a free debris slot (with `force`, slot `kind` when all are busy),
 * sets it up for its kind and links it into the screen sprites. Matching
 * (the flag OR): notes/matching/screen.md. */
ScreenDebris *debrisSpawn(s32 x, s32 y, f32 velX, f32 velY, s32 kind, s32 force) {
    ScreenDebris *p;
    s32 i;

    for (i = 0; i < 40; i++) {
        if (gDebris[i].inUse == 0) {
            break;
        }
    }
    if (i == 39) {
        if (force == 0) {
            return NULL;
        }
        i = kind;
    }
    p = &gDebris[i];
    p->scaleX = p->scaleY = 0x400;
    if (kind == DEBRIS_SPARK || kind == DEBRIS_SPARK_DRIFT) {
        p->scale = 0x400;
        p->scaleTarget = 0x2000;
        p->alpha = 0xFF;
        p->fadeDelay = 0xF;
        p->life = 0x14;
        p->alphaTarget = 0;
        p->flags = DEBRIS_DRAG | DEBRIS_PULSE;
        if (kind == DEBRIS_SPARK) { p->flags |= DEBRIS_GRAVITY; } else { p->flags |= DEBRIS_DRAG_Y; }
        p->pic = gDebrisSparkPic;
    } else if (kind == DEBRIS_LIVES) {
        p->fadeDelay = 0xF;
        p->flags = DEBRIS_DRAG | DEBRIS_GRAVITY | DEBRIS_PULSE;
        p->scale = 0x400;
        p->scaleTarget = 0xBB8;
        p->alpha = 0xFF;
        p->alphaTarget = 0;
        p->life = 0x3C;
        p->pic = gDebrisLivesPic;
    } else if (kind == DEBRIS_RAIN) {
        p->fadeDelay = 0xF;
        p->flags = 0;
        p->scale = 0x400;
        p->scaleTarget = 0x400;
        p->alpha = 0x64;
        p->alphaTarget = 0x64;
        p->life = 0x3C;
        p->pic = gDebrisRainPic;
    } else if (kind == DEBRIS_SNOW) {
        p->fadeDelay = 0xF;
        p->flags = 0;
        p->scale = 0x400;
        p->scaleTarget = 0x400;
        p->alpha = 0x64;
        p->alphaTarget = 0x64;
        p->life = 0x3C;
        p->pic = gDebrisSnowPic;
    } else if (kind == DEBRIS_YES || kind == DEBRIS_NO) {
        p->fadeDelay = 0;
        p->flags = DEBRIS_KEEP;
        p->scale = 0x400;
        p->scaleTarget = 0x400;
        p->alpha = 0xFF;
        p->alphaTarget = 0xFF;
        p->life = 2;
        p->pic = gDebrisYesPic;
        if (kind == DEBRIS_NO) {
            p->pic = gDebrisNoPic;
        }
    } else {
        debugCrash("SCREEN DEBRIS");
    }
    screenSprBuild((ScreenSpr *)p);
    p->inUse = 1;
    p->x = x;
    p->y = y;
    p->depth = 0;
    p->velX = velX;
    p->velY = velY;
    p->age = 0;
    p->phase = randInt(50);
    screenSprLink((ScreenSpr *)p);
    p->unk6C = 0;
    return p;
}

void debrisUpdateAll(void) {
    s32 i;

    for (i = 0; i < 40; i++) {
        if (gDebris[i].inUse != 0) {
            debrisUpdate(&gDebris[i]);
        }
    }
}

extern f32  func_801C6000(f32 a);

void debrisUpdate(ScreenDebris *p) {
    Vec3f v;
    f32 ang;
    f32 base;
    s32 m;
    f32 t;
    s32 n;

    if (p->pic == gDebrisSnowPic || p->pic == gDebrisRainPic) {
        v.x = 1.0f;
        v.z = 0.0f;
        vec3RotateY(&v, &v, gCamEye.rot.y);
        p->x = p->x - (v.x * gCamEye.vel.x + v.z * gCamEye.vel.z) * (f32)p->scale * (f32)p->scale / D_801ED65C;
        p->x = p->x + angleDiff(gCamera.prevYaw, gCamEye.rot.y) * (f32)p->scale * (f32)p->scale / D_801ED660;
        if (p->x > 360.0f) {
            p->x = p->x - 400.0f;
        } else if (p->x < -40.0f) {
            p->x = p->x + 400.0f;
        }
        if (p->pic == gDebrisSnowPic) {
            p->velX = sineWave(10.0f, (f32)p->life, 0) * (f32)p->scale / 256.0;
            vec3RotateY(&v, &v, 1.5707964f);
            t = v.x * gCamEye.vel.x + v.z * gCamEye.vel.z;
            p->scale = p->scaleTarget = (f32)p->scaleTarget + t * D_801ED664;
            if ((f32)p->scaleTarget > D_801ED668 || p->scaleTarget < 100) {
                p->scale = p->scaleTarget = D_801ED668;
            }
            n = gWeather.alphaSmall >> 1;
            p->alpha = p->alphaTarget = (f32)n + (f32)((255 - n) * p->scale) / D_801ED668;
            p->velY = gWeather.velY * 0.25 + (f32)(gWeather.velY * p->scale) / D_801ED668;
        }
    }

    if (p->scale < p->scaleTarget) {
        s32 d = (p->scaleTarget - p->scale) / 2;
        if (d > 100) {
            d = 100;
        }
        p->scale = p->scale + d;
    } else {
        s32 d = (p->scale - p->scaleTarget) / 2;
        s32 v;
        if (d < -100) {
            v = p->scale + 100;
        } else {
            v = p->scale - d;
        }
        p->scale = v;
    }

    if (p->fadeDelay != 0) {
        p->fadeDelay = p->fadeDelay - 1;
    } else if (p->life & 1) {
        if (p->alpha < p->alphaTarget) {
            s32 d = (p->alphaTarget - p->alpha) / 2;
            if (d > 1) {
                d = 1;
            }
            p->alpha = p->alpha + d;
        } else {
            s32 d = (p->alpha - p->alphaTarget) / 2;
            s32 v;
            if (d < -1) {
                v = p->alpha + 1;
            } else {
                v = p->alpha - d;
            }
            p->alpha = v;
        }
    }

    p->a = p->alpha;
    p->scaleX = p->scaleY = p->scale;
    if (!(p->flags & DEBRIS_KEEP)) {
        p->life = p->life - 1;
    }

    if (p->life == 0 ||
        ((p->pic == gDebrisRainPic || p->pic == gDebrisSnowPic) && p->y > 240.0f)) {
        p->inUse = 0;
        p->age = 0;
        screenSprUnlink((ScreenSpr *)p);
    }

    p->x = p->x + p->velX;
    p->y = p->y - p->velY;
    if (p->flags & DEBRIS_DRAG) {
        p->velX = p->velX * 0.9;
        if (p->velY > 0.0f || (p->flags & DEBRIS_DRAG_Y)) {
            p->velY = p->velY * 0.9;
        }
    }
    if (p->flags & DEBRIS_GRAVITY) {
        p->velY = p->velY - 0.5;
    }
    if (p->flags & DEBRIS_PULSE) {
        t = (f32)p->phase;
        ang = t / 2.0f;
        base = (f32)p->scaleX;
        if (func_801C6000(ang) > 0.0f) {
            m = (s32)(base * func_801C6000(ang));
        } else {
            m = (s32)(base * -func_801C6000(ang));
        }
        p->scaleX = m + 1;
    }
    p->age = p->age + 1;
    p->phase = p->phase + 1;
}

void debrisFree(void) {
    s32 i;
    u8 *base;
    u8 *p;
    u8 *q;

    i = 0;
    base = D_8028DCF8;
    q = base - 4;
    p = base;
    while (i < 40) {
        jfree(p + 0x34);
        jfree(q);
        q += 0x90;
        p += 0x90;
        i++;
    }
}
