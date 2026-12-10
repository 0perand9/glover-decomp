#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"

typedef f32 Mtx4[4][4];

/* Exactly the layout src/code_801425D0.c already recovered and uses. */

/* Three circular doubly-linked lists. In each case the counter splat labelled
 * as a standalone global (D_80289310, D_8028DA34, D_8028F3C0) sits at
 * head + sizeof(element), so it is a member of the same object as the head --
 * screenSprDrawOver literally computes addiu $a0,$a1,-0x74 back from one of them.
 * The distinction is load-bearing, not cosmetic: a plain scalar counter is a
 * non-struct reference, which gcc 2.7's MEM_IN_STRUCT_P rule lets float above
 * the neighbouring link stores. As a member it stays where the ROM has it.
 *
 * gScreenSprs's list is addressed in two visibly different shapes inside this
 * one file -- `la $r,SYM+off` + `0($r)` in screenSprListInit/AAB8/AB20/AD0C/B03C,
 * bare %hi/%lo in debrisSpawn/ED9C -- and that once looked like proof of two
 * declarations in two translation units, which is how this carve came to be
 * split at 0x8014E760 for a few hours. It is one declaration: screenSprUnlink
 * and screenSprLink are __inline and the upper two functions contain open-coded
 * copies of them, and expand_inline_function replays the callee's saved RTL
 * without ever reaching memory_address -> break_out_memory_refs -> force_reg,
 * so an inlined member reference keeps the constant address AND
 * MEM_IN_STRUCT_P at the same time. See notes/nearmiss/probe_member_vs_scalar4.py
 * and notes/nearmiss/README_split_code_8014A5C0.md section 5. */


/* Only the two boss fields the HUD reads: the number of full health-bar
 * segments (lb, so signed) and the partial segment's fill, 0..20. */
typedef struct Boss {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ u8  pad01[0x2F];
    /* 0x30 */ s16 unk30;
} Boss;

/* One colour of the bar palette at D_801F19C0, 8-byte stride. */

extern ScreenDebris  gDebris[];
extern Gfx  *gDisplayListHead;

extern Sprite gTextSprite;
extern u8  D_801EC7D9;
extern f32 D_8028DCC8;
extern u8 *D_80269F3C;
/* The viewport: vscale x/y/z at 0x70/0x72/0x74, vtrans x/y/z at 0x78/0x7A/0x7C. */
extern s16 D_80202270;
extern s16 D_80202272;
extern s16 D_80202274;
extern s16 D_80202278;
extern s16 D_8020227A;
extern s16 D_8020227C;
/* The camera eye and target. Six separate f32 scalars rather than two Vec3f:
 * as structs, loop-invariant motion hoists the two base addresses into
 * callee-saved registers and grows backdropPlaceAll's frame, where the ROM keeps
 * the lui/%lo symbolic form on every load. */

extern Mtx4 D_8028DC88;


/* The six texture-bank handles. They are Src * variables, not byte arrays:
 * debrisSpawn assigns one of them straight into a slot's unk08 (an lw of the
 * variable's value) and debrisUpdate compares against two of them, while
 * debrisInit hands their ADDRESSES to func_8014FCF8, which is the loader
 * that fills them in. */
extern Src *gDebrisSparkPic;
extern Src *gDebrisLivesPic;
extern Src *gDebrisRainPic;
extern Src *gDebrisSnowPic;
extern Src *gDebrisYesPic;
extern Src *gDebrisNoPic;
/* D_8028DCF8 is gDebris + 0x28; kept under its own name because that is the
 * relocation the ROM uses here. */
extern u8 D_8028DCF8[];

extern s32  crcString(char *arg0);
extern s32  sprintf(void *buf, void *fmt, ...);
extern void func_801C6270(Prim *dst, s32 arg1, s32 arg2, u16 arg3, u16 arg4, u16 arg5, s16 arg6, s16 arg7, s32 arg8, s32 arg9);
extern void func_801C5710(u8 *arg0, u8 *arg1, f32 *arg2);
/* Rotates src about Y by -angle into dst; the two may be the same vector. The
 * angle is the third argument, so o32 hands it over in $a2 as a GPR. */
extern void func_801C5398(Mtx4 arg0, f32 *arg1);
extern f32  sqrtf(f32 arg0);
/* Returns the squared distance between the two points. */
extern f32  atan2Table(f32 y, f32 x);

/* The object's .data, 0x801ED400..0x801ED66C (notes/code_8014A5C0_DATA.md),
 * between the debris "DD@Z..?do" and "@?$c". */
/* The fog colour, enable and range; nine files use it. */
Fog D_801ED400 = { 0x00, 0x51, 0xB3, 0xFF, 995, 1000 };
u8 D_801ED408 = 0;
/* An RGBA per gGameState[0].level: code_80182090 takes the colour,
 * code_801B4010 the alpha of [6]. */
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
s32 D_801ED42C = 0;
/* Render-state display lists. The words are written out, each with the
 * Fast3D macro it encodes beside it (include/PR/gbi.h has no gs* macros);
 * the two combine modes are not decoded. D_801ED608, the 1-cycle twin of
 * gDlSpr2Cycle, is referenced by nothing. */
Gfx gDlScreenSprMode[15] = {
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
Gfx gDlScreenSprGeom[3] = {
    { 0xB6000000, 0x001F3000 }, /* gsSPClearGeometryMode(G_CULL_FRONT | G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
Gfx gDlBackdropMode[15] = {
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
Gfx gDlBackdropGeom[4] = {
    { 0xB6000000, 0x001F3204 }, /* gsSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH | G_CULL_FRONT | G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF) */
    { 0xB7000000, 0x00000204 }, /* gsSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
Gfx gDlSprGeom[4] = {
    { 0xB6000000, 0x001F3204 }, /* gsSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH | G_CULL_FRONT | G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF) */
    { 0xB7000000, 0x00000204 }, /* gsSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH) */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
Gfx gDlSprMode[14] = {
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
Gfx gDlSpr2Cycle[4] = {
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xBA001402, 0x00100000 }, /* gsDPSetCycleType(G_CYC_2CYCLE) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
Gfx D_801ED608[4] = {
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xBA001402, 0x00000000 }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};

s32 gScreenSprBitCount = 0;
TextEntry *D_801ED62C = NULL;
TextEntry *D_801ED630 = NULL;
TextEntry *D_801ED634 = NULL;
s32 D_801ED638 = 0;
/* UNKNOWN: a word nothing references. */
s32 D_801ED63C = 0x00FA0000;
/* hudDrawStatus's settings. None of these is referenced anywhere else in
 * this file. */
s32 D_801ED640 = 80;
s32 D_801ED644 = 108;
s32 D_801ED648 = 29;
s32 D_801ED64C = 8;
s16 D_801ED650 = 4;
f32 D_801ED654 = 20.0f;
s16 D_801ED658 = 24;
s16 D_801ED65A = 2;
/* debrisUpdate's. */
f32 D_801ED65C = 2000000.0f;
f32 D_801ED660 = -3000.0f;
f32 D_801ED664 = -3.0f;
f32 D_801ED668 = 1200.0f;
extern ScreenSpr  D_801F8BD0[];
extern ScreenSpr  D_80289320;
extern ScreenSpr  D_8028DA40[];
extern ScreenSpr  D_8028F3D0[];
extern ScreenSpr  D_8028F5A0;
extern ScreenSpr  D_8028F618;
extern ScreenSpr  D_8028F708;
extern Boss *D_802997BC[];
/* The standard prototype on purpose -- the opposite of code_80145680.c. This
 * must be the compiler's BUILTIN strlen (sizetype return, const char *
 * argument, so duplicate_decls keeps DECL_BUILT_IN): preexpand_calls skips
 * builtin callees, and hudDrawStatus's `text[strlen(text)] = c` stores need
 * the base pointer loaded before the call, which only the non-pre-expanded
 * order gives. It still compiles to `jal strlen` (no strlensi on MIPS); the
 * symbol is strlen = 0x801D20F8 in linker_scripts/symbol_addrs.txt. */
extern unsigned int strlen(const char *);

/* screenSprDraw's globals. D_801EC7F4 selects which of the two frame buffers'
 * display-list ends (D_80289218 / D_8028D718, compared only by address) bounds
 * the gScreenSprs.unk78 cursor. */
extern u8 D_80289218[];
extern u8 D_8028D718[];

/* Plain textbook min/max, used by sprDrawRect. gcc 2.7 turns MAX(v, 0) on
 * an int into the nor/sra 31/and mask and MIN(v, 0) into slti/negu/and -- the
 * exact sequences the ROM has -- so no hand-written mask is needed. */
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

void screenSprTile(ScreenSpr *arg0);
void screenSprDraw(ScreenSpr *arg0);
void backdropDraw(ObjC *arg0);
void sprAnimStep(Spr *arg0);
void sprDraw(Spr *arg0);
void hudDrawStatus(void);
void sprDrawRect(Gfx **arg0, Spr *arg1, f32 arg2, f32 arg3, s32 arg4, s32 arg5, s32 arg6);

static __inline s32 ceildiv(s32 n, s32 d) {
    return n / d + (n % d != 0);
}

/* This object owns ROM 0x7440..0x75F4 of .rodata (rcsid run 23), so every
 * byte of that run has to be emitted from this file, in ascending rodata
 * address order: a function pragma carries the literals splat migrated into
 * its .s, a decompiled function carries whatever cc1 pools for it.
 *
 * The head of the run is the unreferenced "$Revision:" pair every source file
 * in this ROM emits, written as the two `#ident` lines it came from. cc1 puts
 * them at the head of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. The
 * twelve-byte build stamp under the pair (0x80106434) is not the compiler's
 * and stays in the blob below this run, as it does for every other file that
 * spells its pair this way. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void screenSprBuild(ScreenSpr *arg0) {
    char sp10[16];
    Src *p = arg0->unk08;
    s32 dw;
    s32 dh;
    s32 n;

    dw = 0x20;
    dh = 0x20;
    if (p->unk0C >= 0x41) {
        dw = 0x10;
    }
    if (p->unk0C >= 0x81) {
        dw = 8;
    }
    n = ceildiv(p->unk0C, dh) * ceildiv(p->unk0E, dw);

    sprintf(sp10, "bit-%d", gScreenSprBitCount++);
    arg0->unk24 = jalloc(n << 4, 1, sp10);
    arg0->unk22 = 0xFF;
    arg0->unk21 = 0xFF;
    arg0->unk20 = 0xFF;
    arg0->unk23 = 0x7F;
    arg0->unk28 = gTextSprite;
    arg0->unk28.bmfmt = p->unk18;
    arg0->unk28.bmsiz = p->unk1A;
    arg0->unk28.width = p->unk0C;
    arg0->unk28.height = p->unk0E;
    arg0->unk6C = 1;
    screenSprTile(arg0);
}

void screenSprTile(ScreenSpr *obj) {
    Src *img;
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

    img = obj->unk08;
    th = 0x20;
    w = img->unk0C;
    h = img->unk0E;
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
    p = obj->unk24;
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
            p->buf = (void *)(img->unk1C + j * th * w * 2);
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
    t = img->unk0E;
    if (th < t) {
        t = th;
    }
    obj->unk28.bmheight = t;
    t = img->unk0E;
    if (th < t) {
        t = th;
    }
    obj->unk28.bmHreal = t;
    obj->unk28.nbitmaps = total;
    obj->unk28.ndisplist = total * 12 + 0x18;
    obj->unk28.bitmap = obj->unk24;
}


void screenSprListInit(void) {
    gScreenSprs.sentinel.next = gScreenSprs.sentinel.prev = &gScreenSprs.sentinel;
    gScreenSprs.count = 0;
}

void backdropListInit(void) {
    D_8028F350.sentinel.next = D_8028F350.sentinel.prev = &D_8028F350.sentinel;
    D_8028F350.count = 0;
}

void backdropLink(ObjC *node) {
    ObjC *p;

    if (node->next == NULL) {
        for (p = D_8028F350.sentinel.next; p != &D_8028F350.sentinel; p = p->next) {
            if (p->unk54 < node->unk54) {
                break;
            }
            if (p->unk48 == node->unk48 && p->unk54 == node->unk54) {
                break;
            }
        }
        node->next = p;
        node->prev = p->prev;
        p->prev->next = node;
        p->prev = node;
        D_8028F350.count++;
        node->unk60 = 1;
    }
}

/* __inline, and not static: this TU emits the out-of-line copy here *and*
 * open-codes the body into debrisSpawn / debrisUpdate. The two copies look
 * like two different declarations of gScreenSprs -- `la` + `0(reg)` here, bare
 * %hi/%lo there -- because expand_inline_function does not go through
 * expand_expr's force_reg of a COMPONENT_REF's constant address, so the
 * inlined MEM keeps both the symbolic address and MEM_IN_STRUCT_P. It is one
 * declaration. See notes/nearmiss/README_split_code_8014A5C0.md section 5 and
 * probe_member_vs_scalar4.py. */
__inline void screenSprUnlink(ScreenSpr *node) {
    if (node->next != NULL) {
        jfree(&node->unk24);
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
        if (p->unk14 < node->unk14) {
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
    gSprs.sentinel.unk21 = 1;
}

void sprLink(Spr *node, Spr *after) {
    if (node->next != NULL) {
        return;
    }
    if (after == NULL) {
        after = &gSprs.sentinel;
        while (after != gSprs.sentinel.prev) {
            if (!(node->unk21 & 1) && (after->next->unk21 & 1)) {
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
        node->unk24.desc.unk05 = 0;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        if (node->unk1C == 0) {
            node->next->unk1C = 0;
        }
        node->next = NULL;
        gSprs.count--;
    }
}

/* Per-frame HUD pass: emit the sprite-bank setup, walk the sprite list, run the
 * mode-specific HUD, then pulse the alpha of the three queued text entries.
 *
 * The three 2147483648.0f entries this function's literal pool ends up holding
 * are gcc's float-to-unsigned bias for the implicit f32 -> u8 alpha store, not
 * constants the author wrote. */
void hudDraw(void) {
    Gfx *gfx;
    ScreenSpr *p;

    gfx = gDisplayListHead++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)gDlScreenSprGeom;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)gDlScreenSprMode;

    if (gScreenSprs.count != 0 && D_801EC7D9 != 0) {
        p = gScreenSprs.sentinel.next;
        while (p != &gScreenSprs.sentinel) {
            if (p->unk6C != 0) {
                screenSprDraw(p);
            }
            p = p->next;
        }
    }

    /* The four-way test has to nest under the `== 4` rather than join it as a
     * fifth && term: left-associated && would fold the first two into the
     * bitwise form and lose the ROM's separate bne. */
    if (gGameState[0].mode == 4) {
        if (gGameState[0].level != 0x2B && gGameState[0].level != 0x27 &&
            gGameState[0].level != 0x2C && gGameState[0].level != 0x2D) {
            hudDrawStatus();
        }
    }

    if (gGameState[0].mode == 4 && gGameState[0].level == 0x2C) {
        if (D_801ED62C != NULL) {
            D_801ED62C->a = (sineWave(2.0f, D_802004E0 / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
        if (D_801ED630 != NULL) {
            D_801ED630->a = (sineWave(2.0f, (D_802004E0 + 5) / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
        if (D_801ED634 != NULL) {
            D_801ED634->a = (sineWave(2.0f, (D_802004E0 + 10) / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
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
    gfx->w1 = (u32)gDlScreenSprGeom;
    gfx = gDisplayListHead++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)gDlScreenSprMode;

    if (gScreenSprs.count != 0 && D_801EC7D9 != 0) {
        p = gScreenSprs.sentinel.next;
        while (p != &gScreenSprs.sentinel) {
            if (p->unk6C == 0) {
                screenSprDraw(p);
            }
            p = p->next;
        }
    }
}

/* Draws one ListB node as a libultra sprite (screenSprDrawOver walks the list and
 * calls this for every node whose unk6C is clear).
 *
 * Shape, in ROM order: bail out if the display-list cursor gScreenSprs.unk78
 * has already run past this frame's buffer end (D_80289218 / D_8028D718 are
 * the two double-buffered ends, picked by D_801EC7F4), or if either scale is
 * zero; step the node's animation (unk70 / unk16); then spInit, point the
 * sprite's display list at the cursor, spMove/spColor/spScale, emit a
 * G_DL (0x06) branch to the list spDraw returns, write the advanced cursor
 * back, spFinish, and leave gDisplayListHead at the last Gfx written.
 *
 * WHY each spelling is the one that matches (148/148, measured with
 * try_match.sh -O2 -G0, AS_OPT=-O1, game assembler):
 *
 * - gScreenSprs.unk78, not a scalar extern D_8028DA38. It is ListB's member at
 *   +0x78 (see ListB). The ROM addresses it three ways inside this one
 *   function -- %hi/%lo at each of the two entry tests (single use per arm),
 *   and `la $s1` held in a callee-saved register across three calls for the
 *   read at 0x8014B230 and the write at 0x8014B328 -- and a member reference
 *   reproduces all three, because cse shares the member's constant address
 *   only between uses in one extended block.
 *
 * - `sp` is &obj->unk28 held in its own variable ($s2), but the animation
 *   branch reaches Sprite+0x28 / +0x34 through `obj` (0x50($s0), 0x5C($s0))
 *   while the draw half reaches Sprite+0x3C through `sp` (0x3C($s2)). Spelling
 *   the first two as sp-> costs two words.
 *
 * - 1024.0f and 2.0f are plain literals: this object owns its .rodata, and the
 *   ROM's D_801064C0 (1024.0) / D_801064C4 (2.0) are cc1's own pool entries in
 *   first-use order. As literals, 1024.0 is a single pseudo that crosses the
 *   three calls and lands in $f20 (the only FP callee-saved pair this
 *   function saves); as `extern f32` it would be a MEM reloaded after each
 *   call.
 *
 * - The spMove position is built in FOUR statements with hw/hh first and
 *   px/py each assigned twice. This is the load-bearing part:
 *     * px/py being set twice makes them non-local (global.c) pseudos, so the
 *       `obj->x - px` subtract is NOT tied to the obj->x load: obj->x lands in
 *       $f0 and the result reuses the product's register, giving the ROM's
 *       `sub.s $f6,$f0,$f6` / `sub.s $f4,$f0,$f4`. The one-expression form
 *       ties the result to obj->x instead, which frees $f0 early, lets sched2
 *       fill the mul.s->mul.s gap with that lwc1, and loses the assembler's
 *       hazard nop at 0x8014B288 -- that is the old 147-vs-148 length error.
 *     * hw and hh computed first, before either scale divide, is what gives
 *       local-alloc the ROM's quantity priorities (sx/1024 -> $f2,
 *       unk0C/2 -> $f6, unk0E/2 -> $f4, sy/1024 -> $f0). Every other
 *       interleaving of the six statements was measured: those starting
 *       hw,hh score 148, everything else 136-140.
 *
 * - spScale recomputes obj->unk18 / 1024.0f instead of reusing the spMove
 *   scale: the ROM reloads and redivides after the two intervening calls
 *   (memory is clobbered by a call, and only the constant survives in $f20).
 *
 * - `g = gfx++` then two stores through g: the block-local Gfx pointer per
 *   macro site (gSPDisplayList), matching the post-increment the ROM does on
 *   the stack slot. */
void screenSprDraw(ScreenSpr *obj) {
    Sprite *sp = &obj->unk28;
    Gfx *gfx;
    Gfx *g;
    Src *img;
    f32 hw;
    f32 hh;
    f32 px;
    f32 py;

    if (D_801EC7F4) {
        if ((u32)D_80289218 < (u32)gScreenSprs.unk78) {
            return;
        }
    } else {
        if ((u32)D_8028D718 < (u32)gScreenSprs.unk78) {
            return;
        }
    }
    if (obj->unk18 == 0) {
        return;
    }
    if (obj->unk1C == 0) {
        return;
    }
    if (obj->unk70 != 0) {
        /* A multi-tile sprite (nbitmaps >= 2) is rebuilt from the new frame by
         * screenSprTile; a single-tile one just repoints its one tile. */
        if (obj->unk28.nbitmaps >= 2) {
            obj->unk08 = obj->unk70->unk00[obj->unk16];
            screenSprTile(obj);
        } else {
            obj->unk28.bitmap->buf = (void *)obj->unk70->unk00[obj->unk16]->unk1C;
        }
        obj->unk16++;
        if (obj->unk16 >= obj->unk70->unk04) {
            obj->unk16 = 0;
        }
    }

    gfx = gDisplayListHead;
    spInit(&gfx);
    sp->rsp_dl_next = gScreenSprs.unk78;
    img = obj->unk08;
    hw = img->unk0C / 2.0f;
    hh = img->unk0E / 2.0f;
    px = hw * (obj->unk18 / 1024.0f);
    px = obj->unk0C - px;
    py = hh * (obj->unk1C / 1024.0f);
    py = obj->unk10 - py;
    spMove(sp, (s32)px, (s32)py);
    spColor(sp, obj->unk20, obj->unk21, obj->unk22, obj->unk23);
    spScale(sp, obj->unk18 / 1024.0f, obj->unk1C / 1024.0f);
    g = gfx++;
    g->w0 = 0x06000000;
    g->w1 = (u32)spDraw(sp);
    gScreenSprs.unk78 = sp->rsp_dl_next;
    spFinish(&gfx);
    gDisplayListHead = gfx - 1;
}

void backdropDrawAll(void) {
    ObjC *n;

    if (D_8028F350.count != 0) {
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = 0xE7000000;
            g->w1 = 0;
        }
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = 0x06000000;
            g->w1 = (u32)gDlBackdropMode;
        }
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = 0x06000000;
            g->w1 = (u32)gDlBackdropGeom;
        }

        for (n = D_8028F350.sentinel.next; n != &D_8028F350.sentinel; n = n->next) {
            if (n->unk60 != 0 && n->unk48 != 0) {
                Gfx *g = gDisplayListHead++;
                g->w0 = 0xFA000000;
                g->w1 = (n->unk6C << 24) | (n->unk6D << 16) | (n->unk6E << 8) | n->unk6F;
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
void backdropDraw(ObjC *n) {
    Gfx *g;

    func_801C6270(&n->unk18, n->unk48->unk1C, n->unk48->unk20, n->unk48->unk0C,
                  n->unk48->unk0C, n->unk48->unk0E, n->unk48->unk18,
                  n->unk48->unk1A, 0, 0);
    g = gDisplayListHead++;
    g->w0 = 0x09000018;
    g->w1 = (u32)&n->unk18 - 0x80000000;
    g = gDisplayListHead++;
    g->w0 = 0xBE000000 | (n->unk5D << 8) | n->unk5F;
    g->w1 = ((0x100000 / n->unk58) << 16) | (u16)(0x100000 / n->unk5A);
    g = gDisplayListHead++;
    g->w0 = 0xBD000000;
    g->w1 = ((u16)n->unk4C << 16) | (u16)n->unk50;

    if (n->unk62 != 0) {
        func_801C6270(&n->unk30, n->unk48->unk1C, n->unk48->unk20, n->unk48->unk0C,
                      n->unk48->unk0C, n->unk48->unk0E, n->unk48->unk18,
                      n->unk48->unk1A, 0, 0);
        g = gDisplayListHead++;
        g->w0 = 0x09000018;
        g->w1 = (u32)&n->unk30 - 0x80000000;
        g = gDisplayListHead++;
        g->w0 = 0xBE000000 | (n->unk5D << 8) | n->unk5F;
        g->w1 = ((0x100000 / n->unk58) << 16) | (u16)(0x100000 / n->unk5A);
        if (n->unk4C < 0) {
            if (n->unk4C + (n->unk48->unk0C * n->unk58 >> 8) < 0x500) {
                g = gDisplayListHead++;
                g->w0 = 0xBD000000;
                g->w1 = ((n->unk4C + (n->unk48->unk0C * n->unk58 >> 8)) << 16) | (u16)n->unk50;
            }
        } else if (n->unk4C > 0) {
            g = gDisplayListHead++;
            g->w0 = 0xBD000000;
            g->w1 = ((n->unk4C - (n->unk48->unk0C * n->unk58 >> 8)) << 16) | (u16)n->unk50;
        }
    }
}

void sprAnimStart(Spr *self, WidgetDesc *desc, u16 arg2) {
    self->unk24.desc = *desc;
    self->unk21 = self->unk24.desc.unk0C;
    self->unk24.unk13 = 0;
    self->unk20 = self->unk24.desc.unk06;
    if (self->unk24.desc.unk05 == 6) {
        self->unk24.unk12 = self->unk24.desc.unk00->unk04 - 1;
        self->unk18 = self->unk1A = self->unk24.desc.unk0A;
        self->unk21 |= 0x10;
    } else {
        self->unk24.unk12 = 0;
        self->unk18 = self->unk1A = self->unk24.desc.unk08;
        self->unk21 &= 0xEF;
    }
    self->unk24.unk10 = self->unk24.desc.unk0E = arg2;
    if (self->unk24.desc.unk05 == 4) {
        self->unk24.unk12 = randInt(self->unk24.desc.unk00->unk04);
        self->unk24.desc.unk05 = 1;
    }
    self->unk08 = desc->unk00->unk00[self->unk24.unk12];
}

/* The sprite's per-frame animation step.
 *
 * ASSEMBLER RULE: byte-exact in the LINKED ROM only with tools/fixup_asm.py's
 * rule 10 (a label stays in front of the HI/LO hazard nop).  All 166
 * instructions are the ROM's with or without it; what differs is the target
 * of the two `j` into the shared divide of each helper, which land on the
 * hazard nop in the ROM (0x8014B998, 0x8014BA28) and, with GNU as unaided, on
 * the `div` behind it: 2 bytes, rom 0x04C96F and 0x04C9FF.  cc1 writes
 * `mflo $2 / #nop / addu $4,$4,-1 / $L36: / div $2,$2,$4`: the label is on
 * the div and the nop is the assembler's, so no source shape can move it.
 * No unlinked comparison sees this (jump targets are relocations there).
 *
 * What the body needed, each measured:
 * - The two interpolations are an inline helper each, with the STORE inside
 *   and written in BOTH arms. The ROM skips the store when from == to, so
 *   the helper cannot return the value; and the divide, the add and the store
 *   are one shared tail that the if-arm jumps into, which is jump2
 *   cross-jumping two identical tails. Written with `num`/`den` locals and
 *   one divide after the if/else the multiply is cross-jumped too (164
 *   instructions), or `den` becomes a pseudo of its own (170).
 * - `from` is a u8 (u16) PARAMETER and `to` is an int. The ROM masks `from`
 *   once (`andi $a2,$t1,0xFF`) for the compare and the subtraction and adds
 *   the raw load at the end; `to` is used straight off its `lbu`. That is a
 *   promoted-subreg parameter (MATCHING_GUIDE), on one of the two only.
 * - The helpers take `self` and the anim pointer; with the value returned
 *   and stored by the caller `self` comes out in $a3 instead of $t0.
 * - The 8-byte frame with nothing in it is the inliner's (it falls out of
 *   the two inlined calls; nothing in the source asks for it).
 * - `a` is the WidgetAnim at +0x24 (include/structs.h): the ROM addresses the
 *   count, the frame index and the timer off the same base register as the
 *   WidgetDesc copy (`lhu $v1,0x10($a1)`, `lbu 0x12($a1)`, `lb 0x13($a1)`). */
static __inline void step8(Spr *self, WidgetAnim *a, u8 from, s32 to) {
    if (from != to) {
        if (a->desc.unk0E != 0) {
            self->unk20 = from + (to - from) * a->unk10 / a->desc.unk0E;
        } else {
            self->unk20 = from + (to - from) * (a->desc.unk00->unk04 - a->unk12 - 1) / (a->desc.unk00->unk04 - 1);
        }
    }
}

static __inline void step16(Spr *self, WidgetAnim *a, u16 from, s32 to) {
    if (from != to) {
        if (a->desc.unk0E != 0) {
            self->unk18 = self->unk1A = from + (to - from) * a->unk10 / a->desc.unk0E;
        } else {
            self->unk18 = self->unk1A = from + (to - from) * (a->desc.unk00->unk04 - a->unk12 - 1) / (a->desc.unk00->unk04 - 1);
        }
    }
}

void sprAnimStep(Spr *self) {
    WidgetAnim *a = &self->unk24;

    if (self->unk24.desc.unk0E != 0) {
        self->unk24.unk10--;
        if (self->unk24.unk10 == 0) {
            self->unk08 = 0;
            self->unk24.desc.unk05 = 0;
            return;
        }
    }
    if (a->desc.unk05 == 7) {
        return;
    }
    step8(self, a, a->desc.unk07, a->desc.unk06);
    step16(self, a, a->desc.unk0A, a->desc.unk08);
    if (a->desc.unk05 == 5) {
        return;
    }
    if (a->unk12 >= a->desc.unk00->unk04) {
        if (a->desc.unk05 == 1) {
            a->unk12 = 0;
        } else if (a->desc.unk05 == 2) {
            self->unk08 = 0;
            return;
        }
    } else if (a->desc.unk05 == 6) {
        if (a->unk12 == 0) {
            self->unk08 = 0;
            return;
        }
    }
    self->unk08 = a->desc.unk00->unk00[a->unk12];
    if (a->unk13 > 0) {
        a->unk13 -= 0x20;
        return;
    }
    if (self->unk21 & 0x10) {
        a->unk12--;
    } else {
        a->unk12++;
    }
    a->unk13 += a->desc.unk04;
    if (a->desc.unk05 == 3) {
        if (a->unk12 >= a->desc.unk00->unk04) {
            self->unk21 |= 0x10;
            a->unk12--;
        } else if (a->unk12 == 0) {
            self->unk21 &= 0xEF;
        }
    }
}

/* Draws the SprList chain from the head until it reaches a node flagged
 * unk21 & 1, and hands that node back; sprDrawListFrom is the same walk resumed
 * from a given node. The `addu $v0,$s0,$zero` in every branch delay slot is
 * that live return value -- src/code_801425D0.c stores the result and passes
 * it on. */
Spr *sprDrawList(void) {
    f32 sp10[16];
    Spr *p;

    gSprs.unk40 = 0;
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)gDlSprGeom; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)gDlSprMode; }
    D_8028DCC8 = 0x1F400 / (D_801ED400.max - D_801ED400.min);
    if (D_801ED403 != 0) {
        Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)gDlSpr2Cycle;
    }
    func_801C5710(D_8025D0C0 + 0x4080, D_8025D0C0, sp10);
    func_801C5398(D_8028DC88, sp10);
    gSprs.unk3C = 0;
    if (D_801ED403 != 0) {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC4113078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
    } else {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00553078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
    }
    if (D_801EC7D2 != 0) {
        p = gSprs.sentinel.next;
        while (p != &gSprs.sentinel && (p->unk21 & 1) == 0) {
            sprDraw(p);
            p = p->next;
        }
    } else {
        p = gSprs.sentinel.next;
        while (p != &gSprs.sentinel && (p->unk21 & 1) == 0) {
            sprDraw(p);
            if (p->unk24.desc.unk05 != 0) {
                sprAnimStep(p);
            }
            p = p->next;
        }
    }
    return p;
}

void sprDrawListFrom(Spr *arg0) {
    f32 sp10[16];
    Spr *p;

    gSprs.unk40 = 0;
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)gDlSprGeom; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)gDlSprMode; }
    D_8028DCC8 = 0x1F400 / (D_801ED400.max - D_801ED400.min);
    if (D_801ED403 != 0) {
        Gfx *g = gDisplayListHead++; g->w0 = 0x06000000; g->w1 = (u32)gDlSpr2Cycle;
    }
    func_801C5710(D_8025D0C0 + 0x4080, D_8025D0C0, sp10);
    func_801C5398(D_8028DC88, sp10);
    if (D_801ED403 != 0) {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC4113078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
    } else {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00553078; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
    }
    p = arg0;
    if (D_801EC7D2 != 0) {
        while (p != &gSprs.sentinel) {
            sprDraw(p);
            p = p->next;
        }
    } else {
        while (p != &gSprs.sentinel) {
            sprDraw(p);
            if (p->unk24.desc.unk05 != 0) {
                sprAnimStep(p);
            }
            p = p->next;
        }
    }
}

/* Projects one billboard, culls it against the near/far radii, the frustum and
 * the screen rectangle, then emits its prim/fog colour and hands the rest to
 * sprDrawRect.
 *
 * Two shapes here are load-bearing rather than cosmetic. The fade is clamped
 * with a conditional expression because the ROM keeps the unclamped value and
 * the clamped one in separate registers (`mov.s $f24,$f4` ahead of the branch),
 * which `if (a < 0.0f) a = 0.0f;` on a single variable does not produce. And
 * the two texture scales start from a copy of one another: spelled as two
 * independent `((s32)(d * D_801EC7DE) << 8) / ...` expressions cse folds the
 * two shifts into one and the function comes out a word short. */
void sprDraw(Spr *arg0) {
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

    if (arg0->unk08 == NULL) {
        return;
    }
    if (arg0->unk18 == 0) {
        return;
    }
    if (arg0->unk1A == 0) {
        return;
    }

    d = vec3DistSq(&D_8028F8E0.unk34, &arg0->unk0C.x);
    if (d > (f32)(D_801EC7DA * D_801EC7DA)) {
        return;
    }
    if (d < (f32)(D_801EC7DC * D_801EC7DC)) {
        return;
    }

    pw = D_8028DC88[0][3] * arg0->unk0C.x + D_8028DC88[1][3] * arg0->unk0C.y + D_8028DC88[2][3] * arg0->unk0C.z + D_8028DC88[3][3];
    if (pw <= 0.0f) {
        return;
    }
    sz = D_8028DC88[0][2] * arg0->unk0C.x + D_8028DC88[1][2] * arg0->unk0C.y + D_8028DC88[2][2] * arg0->unk0C.z + D_8028DC88[3][2];
    if (sz < 0.0f) {
        return;
    }
    sx = D_8028DC88[0][0] * arg0->unk0C.x + D_8028DC88[1][0] * arg0->unk0C.y + D_8028DC88[2][0] * arg0->unk0C.z + D_8028DC88[3][0];
    sx = sx * D_80202270 / pw + D_80202278;
    sz = (sz * D_80202274 / pw + D_8020227C) * 32.0f;
    sy = D_8028DC88[0][1] * arg0->unk0C.x + D_8028DC88[1][1] * arg0->unk0C.y + D_8028DC88[2][1] * arg0->unk0C.z + D_8028DC88[3][1];
    sy = sy * D_80202272 / pw + D_8020227A;

    t = (sz - 16360.0f) / 16360.0f * D_8028DCC8 + 255.0f - D_8028DCC8;
    a = (t < 0.0f) ? 0.0f : t;
    if (a >= 255.0f) {
        return;
    }

    sy = 960.0f - sy;
    d = sqrtf(d);

    w = arg0->unk18 * 33;
    sx = sx + (f32)((arg0->unk22 * w) << 4) / (d * D_801EC7DE);
    if (sx > 1280.0f) {
        return;
    }
    if (sx + (f32)((arg0->unk08->unk0C * w) << 4) / (d * D_801EC7DE) <= 0.0f) {
        return;
    }
    h = arg0->unk1A * 33;
    sy = sy + (f32)((arg0->unk23 * h) << 4) / (d * D_801EC7DE);
    if (sy > 960.0f) {
        return;
    }
    if (sy + (f32)((arg0->unk08->unk0E * h) << 4) / (d * D_801EC7DE) <= 0.0f) {
        return;
    }

    if (gSprs.unk3C == 0 && (arg0->unk21 & 1)) {
        gSprs.unk3C = 1;
        if (D_801ED403 != 0) {
            Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC4104B50;
        } else {
            Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00504B50;
        }
    }
    if (D_801ED403 != 0) {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xF8000000;
        g->w1 = (D_801ED400.r << 24) | (D_801ED400.g << 16) | (D_801ED400.b << 8) | ((u32)a & 0xFF);
    }
    {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xFA000000;
        g->w1 = (arg0->unk1D << 24) | (arg0->unk1E << 16) | (arg0->unk1F << 8) | arg0->unk20;
    }
    sscale = (s32)(d * D_801EC7DE);
    tscale = sscale;
    sscale = (sscale << 8) / (arg0->unk18 * 33);
    tscale = (tscale << 8) / (arg0->unk1A * 33);
    sprDrawRect(&gDisplayListHead, arg0, sx, sy, (s32)sz, sscale, tscale);
    {
        Gfx *g = gDisplayListHead++;
        g->w0 = 0xE7000000;
        g->w1 = 0;
    }
    gSprs.unk40 = arg0->unk08;
}


/* Emits one SprList node's textured rectangle (sprDraw is the only
 * caller): G_SETPRIMDEPTH from arg4, then -- only when the node's Src differs
 * from the one last loaded, gSprs.unk40, which the caller updates right
 * after this returns -- the TLUT/tile load chosen by Src.unk1A (0 = CI4,
 * 1 = CI8, 2 = 16b, 3 = 32b), then G_TEXRECT + G_RDPHALF_1 + G_RDPHALF_2.
 * arg5/arg6 are the s/t scales (dsdx/dtdy, 1<<10 = 1:1) the caller derived
 * from the node's size; unk21 bits 2 and 4 mirror the rectangle in s and t.
 *
 * WHY each spelling is the one that matches (570/570, try_match.sh -O2 -G0,
 * AS_OPT=-O1, game assembler):
 *
 * - dtdy/dsdx are s32 locals, declared dtdy FIRST, and every signed use is
 *   spelled (s16)dsdx / (s16)dtdy.
 *     * s32, because with s16 locals `dsdx = arg5` is a subreg copy and cse
 *       rewrites the later `-dsdx` as `-arg5`: that is `negu $t7,$t8` instead
 *       of the ROM's `addu $t7,$t8,$zero` / `negu $t7,$t7`, and the extra
 *       reference of arg5/arg6 reorders global.c's allocno priorities (the
 *       old prologue diff: dlp in $s0 and arg6 in $t9, ROM has dlp in $t9,
 *       arg6 in $s1, the -16 in $s0). With s32 copies arg6 has exactly 3
 *       references and the ROM's order falls out.
 *     * (s16) at the uses, because the ROM sign-extends at each use
 *       (`sll 16 / sra 16` before the bgez tests and the multiplies), which
 *       is what a 16-bit view of a 32-bit variable costs.
 *     * dtdy declared first: the two have the same integer allocno priority
 *       (5 refs over 637 vs 641 insns), so global.c breaks the tie by pseudo
 *       number, i.e. declaration order; dtdy must win to take $t6 (ROM) and
 *       leave $t7 to dsdx.
 *
 * - arg4 is s32 (the prototype sprDraw is compiled against) and is
 *   narrowed with (u16) at its one use; the ROM reads only the low half of
 *   the stack slot (`lhu 0x1A($sp)`), and the cast gives exactly that.
 *
 * - gSprs.unk40, not a scalar D_80289318: same address (SprList head +
 *   0x40), and sprDraw already stores the node's Src there under this
 *   name; a single use per block compiles to the same bare %hi/%lo load
 *   either way.
 *
 * - Each Gfx command is a block-local `Gfx *g = dl++;` (one per macro site),
 *   as everywhere else in this file.
 *
 * - lrx/lry are built in place, one operation per statement, starting from
 *   the integer (unk0C - 1). Because each is assigned four times it is a
 *   global.c pseudo from the very first statement, so the int->float
 *   convert, the multiply, the divide and the add all target lrx/lry
 *   directly and there is no block-local quantity for the chain. That leaves
 *   only the 4096.0f pseudo and the two int->float conversions of arg5/arg6
 *   for local-alloc, which then gives the literal $f2 (ROM). In the
 *   one-expression form the two chains are local quantities of 6 refs each
 *   and outrank the 3-ref literal, which drops to $f6 -- 8 words of FP
 *   register swap. 4096.0f is a plain literal for the same pool-ownership
 *   reason as in screenSprDraw (this object owns D_801064E0).
 *
 * - The G_RDPHALF_1 word is ONE expression with the s and t selections as
 *   nested conditionals -- the gSPTextureRectangle shape, where s and t are
 *   macro arguments. fold distributes the `<< 16` and `& 0xFFFF` into the
 *   conditional arms, so every arm carries its own shift/mask exactly as the
 *   ROM does. Written as if/else statements into s and t instead, the two
 *   dtdy arms end in the same and/subu/andi triple and jump2's cross-jumping
 *   merges them (-3 words; the ROM keeps both copies), and sched1 also hoists
 *   the next `dl++` above the w1 store. As one expression the arms' RTL is
 *   not identical at jump2 time and the store order stays as in the ROM. */
void sprDrawRect(Gfx **dlp, Spr *w, f32 x, f32 y, s32 arg4, s32 arg5, s32 arg6) {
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
        g->w1 = (u16)arg4 << 16;
    }

    dsdx = arg5;
    if (w->unk21 & 2) {
        dsdx = -dsdx;
    }
    dtdy = arg6;
    if (w->unk21 & 4) {
        dtdy = -dtdy;
    }

    /* -16 is -0.5 texel in the S10.5 s/t format; for arg5 >= 0x200 the t
     * origin is pulled back a further 8 per unit of ((s32)y & 3). */
    yoff = -16;
    if (arg5 >= 0x200) {
        yoff -= ((s32) y & 3) * 8;
    }
    xoff = -16;

    if (w->unk08 != gSprs.unk40) {
        switch (w->unk08->unk1A) {
        case 0:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->unk08->unk20;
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
                g->w0 = 0xFD080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C >> 1) - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | ((((w->unk08->unk0C >> 1) + 7) >> 3 & 0x1FF) << 9);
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
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 2 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000000 | ((w->unk08->unk18 & 7) << 21) | ((((w->unk08->unk0C >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 1:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->unk08->unk20;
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
                g->w0 = 0xFD080000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C + 7) >> 3 & 0x1FF) << 9);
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
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 2:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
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
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 3:
            {
                Gfx *g = dl++;
                g->w0 = 0xFD180000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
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
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        }
    }

    lrx = w->unk08->unk0C - 1;
    lrx *= 4096.0f;
    lrx /= arg5;
    lrx += x;
    lry = w->unk08->unk0E - 1;
    lry *= 4096.0f;
    lry /= arg6;
    lry += y;

    if (w->unk21 & 2) {
        uls = w->unk08->unk0C * 32 - xoff - 32;
    } else {
        uls = xoff;
    }
    if (w->unk21 & 4) {
        ult = w->unk08->unk0E * 32 - yoff - 32;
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

/* Per-frame placement pass over the ListC chain. A node with unk62 set is a
 * cylindrical scroller: its horizontal position comes from the bearing of the
 * camera-to-target vector, wrapped into +-one strip width, and its vertical
 * position from the camera pitch vector rotated by D_8028F8E0.unk78.x, clamped so it
 * never sinks below hh + D_801ED638. A node with a parent (unk08) is placed
 * relative to the parent's already-computed unk68/unk50 and culled against the
 * 1280x960 screen box. unk60 is the "draw me" flag backdropDrawAll tests.
 *
 * The float constants are written as plain literals because this object owns
 * its own .rodata block (ROM 0x7440..0x75F4); as externs they become MEMs and
 * the global allocator ranks them differently. 3.141592654 is a double, hence
 * the cvt.d.s / div.d / cvt.s.d around the divide. */
void backdropPlaceAll(void) {
    u8 sp10[0x40];
    f32 sp50[16];
    Vec3f sp90;
    Vec3f spA0;
    ObjC *n;
    ObjC *par;
    s32 hw;
    s32 hh;
    f32 x;
    f32 y;
    f32 t;

    func_801C5710(D_8025D0C0 + 0x4080, D_8025D0C0, sp50);
    func_801C5398(sp10, sp50);

    for (n = D_8028F350.sentinel.next; n != &D_8028F350.sentinel; n = n->next) {
        if (n->unk62 != 0) {
            /* VSUB (include/structs.h): every operand an address. All three
             * loads of the actor's position are absolute (lui/lwc1 %lo) in
             * the ROM, inside this loop, which has a call in it; the direct
             * members `D_8028F8E0.unk34.x/.y/.z` give 0/4/8 off one register
             * and a function a word longer. */
            VSUB(&sp90, &D_8028F9C8.unk004.unk34, &D_8028F8E0.unk34);
            vec3Normalize(&sp90);
            hw = (n->unk48->unk0C * n->unk58) >> 9;
            hh = (n->unk48->unk0E * n->unk5A) >> 9;
            x = -(atan2Table(sp90.z, sp90.x) * n->unk62 * hw) / 3.141592654;
            n->unk68 = x + hw * n->unk62;
            while (x < -(hw << 1)) {
                x = x + (hw << 1);
            }
            while (x > (hw << 1)) {
                x = x - (hw << 1);
            }
            spA0.x = 0.0f;
            spA0.z = 500.0f;
            vec3RotateY(&spA0, &spA0, D_8028F8E0.unk78.x);
            t = (spA0.x + n->unk66) / 2.0f + 136.0f;
            y = (t < (f32)(hh + D_801ED638)) ? t : (f32)(hh + D_801ED638);
        } else if (n->unk08 == NULL) {
            hw = (n->unk48->unk0C * n->unk58) >> 9;
            hh = (n->unk48->unk0E * n->unk5A) >> 9;
            x = hw;
            y = hh;
        } else {
            par = n->unk08;
            hw = (par->unk48->unk0C * par->unk58) >> 9;
            hw = hw * par->unk62;
            x = par->unk68 + n->unk0C * 4.0f;
            if (x > hw) {
                x = x - hw * 2;
            }
            hw = (n->unk48->unk0C * n->unk58) >> 9;
            if (x - hw > 1280.0f) {
                n->unk60 = 0;
                continue;
            }
            if (x + hw < 0.0f) {
                n->unk60 = 0;
                continue;
            }
            hh = (n->unk48->unk0E * n->unk5A) >> 9;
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


/* Renders the pause/menu view: the HUD flag is cleared for the duration and
 * restored on the way out.
 *
 * Two spellings here are load-bearing and were read back off the ROM.
 *
 * The flag is taken through a pointer. With the plain `saved = D_801ED403;
 * D_801ED403 = 0;` the two accesses are bare-symbol macros, each two words,
 * and a two-word store cannot fill the jal's delay slot -- the function comes
 * out 74 instructions with a nop there. The ROM materialises the address once
 * (`la $v0`) and fills the slot with `sb $zero,0($v0)`, which is what the
 * pointer gives. The restore is spelled as the symbol again, and that is not
 * an inconsistency in the recovery: writing `*flag = saved;` keeps the pointer
 * live across all six calls, costing a second callee-saved register.
 *
 * unk3C is assigned separately in each arm of the outer test rather than
 * through one store after it. The ROM has a single `swc1` ahead of the
 * `la $s0`, which is a cross-jumped tail: cross-jumping runs after reload, so
 * the merged store lands in front of the address load that the scheduler had
 * already placed first in that block. Written as one store after the if/else
 * the store is in the block from the start, the scheduler ranks the address
 * load above it (its result feeds the call argument, the store's only
 * successor is the call itself, an anti-dependence of cost zero), and the two
 * come out in the opposite order. */
void screenFadeDraw(void) {
    u8 *flag;
    u8 saved;
    f32 t;

    flag = &D_801ED403;
    saved = *flag;
    *flag = 0;
    func_8013CEEC();
    D_801EC818 = 1;
    func_8013A284();
    func_8013A1F4();
    func_8013A6B0();
    if (D_80269F3C != NULL) {
        func_801437E4(&D_8028D7E8);
        if (D_801EC7DE >= 0x47) {
            t = 150.0f;
            if (gGameState[0].unk5C < 0x97) {
                t = gGameState[0].unk5C;
            }
            D_8028D8D8.unk34.z = t;
        } else {
            D_8028D8D8.unk34.z = gGameState[0].unk5C;
        }
        func_801437E4(&D_8028D8D8);
        D_8028D8D8.unk78.z = D_8028D8D8.unk78.z + 0.12;
        func_8015C350(&D_8028D8D8.unk9C, &D_8028D8D8.unk78.x);
    }
    D_801ED403 = saved;
}


void screenFadeOut(void) {
    func_8012A738(0, 0, 0);
    gGameState[0].unk0C = 0;
    gGameState[0].unk0E = 300;
    gGameState[0].unk5C = 0;
    if (gGameState[0].mode == 4 || gGameState[0].mode == 1) {
        gGameState[0].unk5E = 600;
    } else {
        gGameState[0].unk5E = 0;
    }
}

void screenFadeIn(void) {
    func_8012A738(0, 0, 0);
    gGameState[0].unk0C = 300;
    gGameState[0].unk0E = 0;
    gGameState[0].unk5E = 0;
    if (gGameState[0].mode == 4 || gGameState[0].mode == 1 || gGameState[0].mode == 9 || gGameState[0].mode == 7) {
        gGameState[0].unk5C = 600;
    } else {
        gGameState[0].unk5C = 0;
    }
}

s32 screenFadeIsOut(void) {
    if (gGameState[0].unk0C >= 0x114 && gGameState[0].unk0E >= 0x114) {
        return 1;
    }
    return 0;
}

s32 screenFadeIsIn(void) {
    return *(s32 *)&gGameState[0].unk0C == 0;
}

/* arg4 is s16, not u16: the call sites in src/code_8011C7F0.c (func_801230A8)
 * and at 0x801312D8 (func_801308A4, still assembly) pass -30/-20 and reach the
 * callee as `addiu $v0,$zero,-0x1E`/`-0x14`, which only a signed declaration
 * emits. This function's own bytes do not prove either width (an `sb` stores
 * the low half either way).
 *
 * arg0..arg2 are not u8, which is what they were declared until func_801ABD38
 * (code_801A8E30.c): the `andi 0xFF` on each here is the conversion to
 * func_8012A738's u8 parameters, and this function is 20/20 with u8, s16 or
 * s32.  Every other caller in matched code passes constants and is identical
 * under all three.  func_801ABD38 passes variables and the ROM sign-extends
 * them (sll/sra 16 at 0x801ABEC8..D4) where a u8 parameter is masked: with
 * u8 it is 365 words for 367.  CHOICE between s16 and s32, which give the
 * same bytes there too: s16, as the two parameters behind them. */
void screenFadeSet(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4) {
    func_8012A738(arg0, arg1, arg2);
    gGameState[0].unk0C = arg3;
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

/* The whole per-frame HUD: the pause/inventory screen when D_801ED408 is set,
 * otherwise the in-game readouts -- the eased counters and their text, the
 * lives row, the boss health bar on boss levels, and the multi-bar gauge the
 * remaining modes draw with fill rectangles. 1085/1085 (0x8014D66C-0x8014E760).
 *
 * The float constants are plain literals: this function's .rodata ("%8d",
 * "%2d", "%d/%d" at 0x80106510..) and .late_rodata (from 0x80106520) are its
 * own, emitted in reference order. The two 2.0s are doubles, hence the
 * cvt.d.s / div.d / cvt.s.d around each smoothing divide, and they are not
 * deduplicated because the period assembler pooled each reference
 * separately. The 2147483648.0f in the pool is gcc's float-to-unsigned bias
 * for the u8 colour store, not a constant the author wrote.
 *
 * The decisive late fixes (notes/nearmiss/func_8014D66C_933of1085.c has the
 * earlier history): strlen as the compiler builtin (1068 -> 1079), the
 * second-pass x expression's grouping (-> 1080) and the conditional spelling
 * of the lives clamp (-> 1085). Each is explained at its statement. */
void hudDrawStatus(void) {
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

    if (D_802004E0 <= 0) {
        return;
    }
    textSetFont(0);

    if (D_801ED408 != 0) {
        /* Inventory screen: ease the cursor toward the selected cell, snapping
         * when it is within a pixel, then draw the eleven panels and grey out
         * the entries whose pickup has not been found yet. */
        screenSprDraw(&D_801F8BD0[0]);
        if (D_801FAA90[D_80202218].stickX == 0 &&
            abs((s32)(D_801F8BD0[9].unk0C - D_801F8BD0[0].unk0C - (f32)D_801ED658)) < 2) {
            D_801F8BD0[9].unk0C = D_801F8BD0[0].unk0C + (f32)D_801ED658;
        } else {
            D_801F8BD0[9].unk0C = D_801F8BD0[9].unk0C +
                (D_801F8BD0[0].unk0C + (f32)D_801ED658 +
                 (f32)D_801FAA90[D_80202218].stickX / D_801ED654 - D_801F8BD0[9].unk0C) / 2.0;
        }
        if (D_801FAA90[D_80202218].stickY == 0 &&
            abs((s32)(D_801F8BD0[9].unk10 - D_801F8BD0[0].unk10 - (f32)D_801ED65A)) < 2) {
            D_801F8BD0[9].unk10 = D_801F8BD0[0].unk10 + (f32)D_801ED65A;
        } else {
            D_801F8BD0[9].unk10 = D_801F8BD0[9].unk10 +
                (D_801F8BD0[0].unk10 + (f32)D_801ED65A -
                 (f32)D_801FAA90[D_80202218].stickY / D_801ED654 - D_801F8BD0[9].unk10) / 2.0;
        }
        for (i = 0; i < 11; i++) {
            screenSprDraw(&D_801F8BD0[i]);
        }

        /* Each tint is written out rather than shared through a helper: with a
         * single `u8 c` holding the result, jump.c collapses the inner test
         * into a branchless xori/negu/ori the ROM does not have. */
        if (D_801FAA90[D_80202218].unk01A[0] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[0]) {
            D_801F8BD0[2].unk20 = D_801F8BD0[2].unk21 = D_801F8BD0[2].unk22 = 0x64;
        } else {
            D_801F8BD0[2].unk20 = D_801F8BD0[2].unk21 = D_801F8BD0[2].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[1] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[1]) {
            D_801F8BD0[3].unk20 = D_801F8BD0[3].unk21 = D_801F8BD0[3].unk22 = 0x64;
        } else {
            D_801F8BD0[3].unk20 = D_801F8BD0[3].unk21 = D_801F8BD0[3].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[2] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[2]) {
            D_801F8BD0[4].unk20 = D_801F8BD0[4].unk21 = D_801F8BD0[4].unk22 = 0x64;
        } else {
            D_801F8BD0[4].unk20 = D_801F8BD0[4].unk21 = D_801F8BD0[4].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[12] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[12]) {
            D_801F8BD0[5].unk20 = D_801F8BD0[5].unk21 = D_801F8BD0[5].unk22 = 0x64;
        } else {
            D_801F8BD0[5].unk20 = D_801F8BD0[5].unk21 = D_801F8BD0[5].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[13] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[13]) {
            D_801F8BD0[6].unk20 = D_801F8BD0[6].unk21 = D_801F8BD0[6].unk22 = 0x64;
        } else {
            D_801F8BD0[6].unk20 = D_801F8BD0[6].unk21 = D_801F8BD0[6].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[10] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[10]) {
            D_801F8BD0[7].unk20 = D_801F8BD0[7].unk21 = D_801F8BD0[7].unk22 = 0x64;
        } else {
            D_801F8BD0[7].unk20 = D_801F8BD0[7].unk21 = D_801F8BD0[7].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[11] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[11]) {
            D_801F8BD0[8].unk20 = D_801F8BD0[8].unk21 = D_801F8BD0[8].unk22 = 0x64;
        } else {
            D_801F8BD0[8].unk20 = D_801F8BD0[8].unk21 = D_801F8BD0[8].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk01A[5] == 0 && D_801ED650 < D_801FAA90[D_80202218].unk0E0[5]) {
            D_801F8BD0[10].unk20 = D_801F8BD0[10].unk21 = D_801F8BD0[10].unk22 = 0x64;
        } else {
            D_801F8BD0[10].unk20 = D_801F8BD0[10].unk21 = D_801F8BD0[10].unk22 = 0xFF;
        }
        return;
    }

    /* Every readout halves the distance to its target, and the second pair
     * doubles as the alpha of the entry's queued text. */
    for (i = 0; i < 9; i++) {
        m = &D_80284DC0[i];
        if (m->unk04 != m->unk00) {
            m->unk00 = m->unk00 + (m->unk04 - m->unk00) / 2;
        }
        if (m->unk0C != m->unk08) {
            m->unk08 = m->unk08 + (m->unk0C - m->unk08) / 2;
        }
        if (m->unk14 != NULL) {
            m->unk14->a = m->unk08;
        }
    }

    sprintf(D_80284DC0[1].unk14->text, "%8d", D_80290188[0]);

    /* Three lives pips, filled or empty, drawn from the same two templates. */
    for (i = 0; i < 3; i++) {
        o = (i < D_80290188[3]) ? &D_8028F5A0 : &D_8028F618;
        o->unk18 = o->unk1C = D_80284DC0[2].unk00;
        o->unk23 = D_80284DC0[2].unk08;
        o->unk0C = (f32)(i * 0x10 + 0x20);
        screenSprDraw(o);
    }

    D_8028F708.unk10 = 210.0f;
    D_8028F708.unk18 = D_8028F708.unk1C = D_80284DC0[3].unk00;
    D_8028F708.unk23 = D_80284DC0[3].unk08;
    D_8028F708.unk0C = 280.0f;
    screenSprDraw(&D_8028F708);

    for (i = 0; i < 4; i++) {
        D_80284DC0[3].unk14->text[i] = 0;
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
     * code_80145680.c's builtin-conflicting `s32 strlen(u8 *)`, or with a
     * plain func_801D20F8 extern, the base is fetched after the jal into $v1
     * and the function drops to 1072/1068. */
    sprintf(D_80284DC0[3].unk14->text, "%2d", D_80290188[2] < 0 ? 0 : D_80290188[2]);
    D_80284DC0[3].unk14->text[strlen(D_80284DC0[3].unk14->text)] = '*';
    D_80284DC0[3].unk14->text[strlen(D_80284DC0[3].unk14->text) + 1] = 0;

    if (gGameState[0].level == 13 || gGameState[0].level == 18 || gGameState[0].level == 23 ||
        gGameState[0].level == 40 || gGameState[0].level == 28) {
        /* Boss levels: one panel per full boss-bar segment, then the partly
         * drained segment, forced white while the boss flashes.
         *
         * Two measured choices (ablations against the 1085/1085 text):
         * D_802997BC is declared and read as element [0] of an array of Boss
         * pointers -- as a scalar `Boss *` the function drops to 1064 -- and
         * the alpha (unk23) is stored before the x position (unk0C), which is
         * the ROM's store order; swapping the two statements gives 1073. */
        for (i = 0; i < D_802997BC[0]->unk00; i++) {
            D_8028DA40[i].unk0C = (f32)(i * 0x20 + 0x2C);
            screenSprDraw(&D_8028DA40[i]);
        }
        if (D_802997BC[0]->unk30 == 0) {
            return;
        }
        D_8028DA40[i].unk1C = D_8028DA40[i].unk18 = ((0x14 - D_802997BC[0]->unk30) << 7) + 0x400;
        D_8028DA40[i].unk23 = D_802997BC[0]->unk30 * 255 / 20;
        D_8028DA40[i].unk0C = (f32)(i * 0x20 + 0x40);
        if (D_802997BC[0]->unk30 >= 0x14) {
            r = D_8028DA40[i].unk20;
            g = D_8028DA40[i].unk21;
            b = D_8028DA40[i].unk22;
            D_8028DA40[i].unk20 = 0xFF;
            D_8028DA40[i].unk21 = 0xFF;
            D_8028DA40[i].unk22 = 0xFF;
        }
        screenSprDraw(&D_8028DA40[i]);
        if (D_802997BC[0]->unk30 < 0x14) {
            return;
        }
        D_8028DA40[i].unk20 = r;
        D_8028DA40[i].unk21 = g;
        D_8028DA40[i].unk22 = b;
        return;
    }

    if (D_80299398 != 0) {
        D_80289320.unk23 = D_80284DC0[0].unk08;
        D_80289320.unk18 = D_80289320.unk1C = D_80284DC0[0].unk00;
        screenSprDraw(&D_80289320);
        if (D_80290188[1] >= D_80299398 && D_80299398 > 0) {
            /* All collected: pulse the label. The 2147483648.0f in the pool is
             * gcc's float-to-unsigned bias for the u8 store, not a constant the
             * author wrote. */
            D_80284DC0[0].unk14->b = 0x80;
            /* Both colour chains are written r = g = value: the ROM stores g
             * first, then r. The reversed chain costs a row at each of the
             * two sites (1083 / 1084). */
            D_80284DC0[0].unk14->r = D_80284DC0[0].unk14->g =
                sineWave(3.0f, (f32)D_802004E0, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            D_80284DC0[0].unk14->b = 0;
            D_80284DC0[0].unk14->r = D_80284DC0[0].unk14->g = 0xFF;
        }
        sprintf(D_80284DC0[0].unk14->text, "%d/%d", D_80290188[1], D_80299398);
    }

    gDPPipeSync(gDisplayListHead++);
    gDPSetRenderMode(gDisplayListHead++, 0x0F0A4000);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, 0x00300000);

    /* Up to five bars in a two-column grid, each with a wobbling tip made of
     * one-pixel rectangles. The skip test is spelled positively -- three ors
     * around the body rather than a negated `continue` guard -- because fold
     * merges the first two terms into the ROM's single bitwise test. */
    for (i = 0, j = 0; i < 15; i++) {
        if (D_80290188[i + 5] < 3) {
            continue;
        }
        if (D_8029F468.unk160 == 0 || i < 7 || i >= 13) {
            gDPSetFillColor(gDisplayListHead++,
                            (GPACK_RGBA5551(D_801F19C0[i + 1].r, D_801F19C0[i + 1].g,
                                            D_801F19C0[i + 1].b, 1) << 16) |
                            GPACK_RGBA5551(D_801F19C0[i + 1].r, D_801F19C0[i + 1].g,
                                           D_801F19C0[i + 1].b, 1));
            if (D_80290188[i + 5] < 10) {
                t = (D_80290188[i + 5] - 10) * 3;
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
            h = D_80290188[i + 5] / 18;
            xs = (x & 0x3FF) << 14;
            if (h > 0x38) {
                h = 0x38;
            }
            gfx->w1 = xs | (((y - h) & 0x3FF) << 2);
            if (D_80290188[i + 5] >= 10) {
                for (k = 0; k < D_801ED64C; k++) {
                    if (k < D_801ED64C / 2) {
                        xx = x + randInt(8) + sp10[j];
                        h = D_80290188[i + 5] / 18;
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
                            h = D_80290188[i + 5] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 3;
                            yy = y - d;
                            gDPFillRectangle(gDisplayListHead++, xx, yy, xx, yy);
                        } else {
                            h = D_80290188[i + 5] / 18;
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
    gSPDisplayList(gDisplayListHead++, gDlScreenSprGeom);
    gSPDisplayList(gDisplayListHead++, gDlScreenSprMode);

    /* Second pass over the same bars, placing the sprite that caps each one. */
    for (i = 0, j = 0; i < 15; i++) {
        if (D_80290188[i + 5] < 3) {
            continue;
        }
        if (D_8029F468.unk160 == 0 || i < 7 || i >= 13) {
            /* Same left-to-right shape as the first pass's
             * `(j % 2) * 260 + D_801ED648 + sp10[j]`, with the constant in
             * the middle. The ROM adds 0x22 to the lh'd sp10[j] ($a1) and then
             * adds the column product to that; the grouping
             * `(j % 2) * 260 + (sp10[j] + 0x22)` lets fold reassociate 0x22
             * onto the product (addiu on $v0, 1079), and a separate temporary
             * for sp10[j] + 0x22 perturbs allocation across the loop (1074). */
            D_8028F3D0[j].unk0C = (f32)((j % 2) * 260 + 0x22 + sp10[j]);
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
        gDebris[i].unk88 = 0;
        gDebris[i].unk8A = 0;
        p->unk18 = p->unk1C = 0x400;
        p->unk0C = 0;
        p->unk10 = 0;
        p->unk14 = 1;
        p->unk23 = 0xFF;
        p->unk00 = 0;
    }

    func_8014FCF8(&gDebrisSparkPic, crcString("sspark1.bmp"), 0);
    func_8014FCF8(&gDebrisLivesPic, crcString("numlives01.bmp"), 0);
    func_8014FCF8(&gDebrisRainPic, crcString("raindrop.bmp"), 0);
    func_8014FCF8(&gDebrisSnowPic, crcString("ai_snow.bmp"), 0);
    func_8014FCF8(&gDebrisYesPic, crcString("yes.bmp"), 0);
    func_8014FCF8(&gDebrisNoPic, crcString("no.bmp"), 0);
}

/* Spreads `count` debris sprites evenly around a circle, one call to
 * debrisSpawn each. `v` is only ever read back through .x and .z, which is
 * why .y is never initialised -- vec3RotateY copies it through untouched and
 * nothing downstream looks at it.
 *
 * The three constants here are this object's own literals rather than externs,
 * and that is load-bearing rather than cosmetic: as `extern const` they are
 * MEMs, which ranks them differently in the global allocator and exchanges
 * $f24 and $f26 between `step` and the hoisted 3.0f. See glover.yaml. */
void debrisBurst(s32 arg0, s32 arg1, s32 count, s32 arg3) {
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
        if (arg3 == 0) {
            v.z = v.z + 1.2;
        }
        debrisSpawn(arg0, arg1, v.x, v.z, arg3, 0);
        ang = ang + step;
    }
}

/* debrisSpawn landed 2026-10-30. The list insert is the inlined copy of
 * this TU's own __inline screenSprLink (line 633) -- which is why the counter
 * update comes out symbolic and struct-pinned here (see the gScreenSprs note).
 * The kind==0/6 arm is a FLAG OR: p->unk8D = 5 THEN |= 2 (kind 0) / |= 0x10
 * (kind 6); cse folds 5|2/5|0x15 to the constants, but the |= keeps the equiv
 * note off the second setter's pseudo, which is what lets jump2 cross-jump the
 * two sb stores and drop the j. A register local instead reaches the ROM load
 * order but 190/206; every plain-store spelling keeps the j. */
ScreenDebris *debrisSpawn(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force) {
    ScreenDebris *p;
    s32 i;

    for (i = 0; i < 40; i++) {
        if (gDebris[i].unk88 == 0) {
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
    p->unk18 = p->unk1C = 0x400;
    if (kind == 0 || kind == 6) {
        p->unk84 = 0x400;
        p->unk86 = 0x2000;
        p->unk80 = 0xFF;
        p->unk8E = 0xF;
        p->unk8A = 0x14;
        p->unk82 = 0;
        p->unk8D = 5;
        if (kind == 0) { p->unk8D |= 2; } else { p->unk8D |= 0x10; }
        p->unk08 = gDebrisSparkPic;
    } else if (kind == 1) {
        p->unk8E = 0xF;
        p->unk8D = 7;
        p->unk84 = 0x400;
        p->unk86 = 0xBB8;
        p->unk80 = 0xFF;
        p->unk82 = 0;
        p->unk8A = 0x3C;
        p->unk08 = gDebrisLivesPic;
    } else if (kind == 2) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = gDebrisRainPic;
    } else if (kind == 3) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = gDebrisSnowPic;
    } else if (kind == 4 || kind == 5) {
        p->unk8E = 0;
        p->unk8D = 8;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0xFF;
        p->unk82 = 0xFF;
        p->unk8A = 2;
        p->unk08 = gDebrisYesPic;
        if (kind == 5) {
            p->unk08 = gDebrisNoPic;
        }
    } else {
        debugCrash("SCREEN DEBRIS");
    }
    screenSprBuild((ScreenSpr *)p);
    p->unk88 = 1;
    p->unk0C = x;
    p->unk10 = y;
    p->unk14 = 0;
    p->unk74 = arg2;
    p->unk78 = arg3;
    p->unk8C = 0;
    p->unk8F = randInt(50);
    screenSprLink((ScreenSpr *)p);
    p->unk6C = 0;
    return p;
}


void debrisUpdateAll(void) {
    s32 i;

    for (i = 0; i < 40; i++) {
        if (gDebris[i].unk88 != 0) {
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

    if (p->unk08 == gDebrisSnowPic || p->unk08 == gDebrisRainPic) {
        v.x = 1.0f;
        v.z = 0.0f;
        vec3RotateY(&v, &v, D_8028F8E0.unk78.y);
        p->unk0C = p->unk0C - (v.x * D_8028F8E0.unk58.x + v.z * D_8028F8E0.unk58.z) * (f32)p->unk84 * (f32)p->unk84 / D_801ED65C;
        p->unk0C = p->unk0C + angleDiff(D_8028F9C8.unk1C0, D_8028F8E0.unk78.y) * (f32)p->unk84 * (f32)p->unk84 / D_801ED660;
        if (p->unk0C > 360.0f) {
            p->unk0C = p->unk0C - 400.0f;
        } else if (p->unk0C < -40.0f) {
            p->unk0C = p->unk0C + 400.0f;
        }
        if (p->unk08 == gDebrisSnowPic) {
            p->unk74 = sineWave(10.0f, (f32)p->unk8A, 0) * (f32)p->unk84 / 256.0;
            vec3RotateY(&v, &v, 1.5707964f);
            t = v.x * D_8028F8E0.unk58.x + v.z * D_8028F8E0.unk58.z;
            p->unk84 = p->unk86 = (f32)p->unk86 + t * D_801ED664;
            if ((f32)p->unk86 > D_801ED668 || p->unk86 < 100) {
                p->unk84 = p->unk86 = D_801ED668;
            }
            n = D_802AAFD8.unk0E >> 1;
            p->unk80 = p->unk82 = (f32)n + (f32)((255 - n) * p->unk84) / D_801ED668;
            p->unk78 = D_802AAFD8.unk11 * 0.25 + (f32)(D_802AAFD8.unk11 * p->unk84) / D_801ED668;
        }
    }

    if (p->unk84 < p->unk86) {
        s32 d = (p->unk86 - p->unk84) / 2;
        if (d > 100) {
            d = 100;
        }
        p->unk84 = p->unk84 + d;
    } else {
        s32 d = (p->unk84 - p->unk86) / 2;
        s32 v;
        if (d < -100) {
            v = p->unk84 + 100;
        } else {
            v = p->unk84 - d;
        }
        p->unk84 = v;
    }

    if (p->unk8E != 0) {
        p->unk8E = p->unk8E - 1;
    } else if (p->unk8A & 1) {
        if (p->unk80 < p->unk82) {
            s32 d = (p->unk82 - p->unk80) / 2;
            if (d > 1) {
                d = 1;
            }
            p->unk80 = p->unk80 + d;
        } else {
            s32 d = (p->unk80 - p->unk82) / 2;
            s32 v;
            if (d < -1) {
                v = p->unk80 + 1;
            } else {
                v = p->unk80 - d;
            }
            p->unk80 = v;
        }
    }

    p->unk23 = p->unk80;
    p->unk18 = p->unk1C = p->unk84;
    if (!(p->unk8D & 8)) {
        p->unk8A = p->unk8A - 1;
    }

    if (p->unk8A == 0 ||
        ((p->unk08 == gDebrisRainPic || p->unk08 == gDebrisSnowPic) && p->unk10 > 240.0f)) {
        p->unk88 = 0;
        p->unk8C = 0;
        screenSprUnlink((ScreenSpr *)p);
    }

    p->unk0C = p->unk0C + p->unk74;
    p->unk10 = p->unk10 - p->unk78;
    if (p->unk8D & 1) {
        p->unk74 = p->unk74 * 0.9;
        if (p->unk78 > 0.0f || (p->unk8D & 0x10)) {
            p->unk78 = p->unk78 * 0.9;
        }
    }
    if (p->unk8D & 2) {
        p->unk78 = p->unk78 - 0.5;
    }
    if (p->unk8D & 4) {
        t = (f32)p->unk8F;
        ang = t / 2.0f;
        base = (f32)p->unk18;
        if (func_801C6000(ang) > 0.0f) {
            m = (s32)(base * func_801C6000(ang));
        } else {
            m = (s32)(base * -func_801C6000(ang));
        }
        p->unk18 = m + 1;
    }
    p->unk8C = p->unk8C + 1;
    p->unk8F = p->unk8F + 1;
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
