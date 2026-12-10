/* The head of this object's .rodata run (run 21): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, as the two `#ident`
 * lines it came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"

/* A font: its character map, the SDK Bitmap of each glyph (width at +0,
 * texels at buf), the texture's base (unk08) and record (unkC), and the
 * letter spacing. */
typedef struct FontInfo {
    u8 *chars;            /* 0x00 */
    Bitmap *glyphs;       /* 0x04 */
    s32 unk08;            /* 0x08: the texture's unk1C, its base */
    Src *unkC;            /* 0x0C: the texture record */
    union {                              /* 0x10 */
        s32 spacing;                     /*   read as a whole word */
        struct { u16 hi; u16 unk12; } h; /*   big-endian: unk12 at 0x12 */
    } u10;
} FontInfo;
/* The text is drawn as one sprite of the N64 SDK's sprite library
 * (<PR/sp.h>, through structs.h), D_801ED34C, whose bitmap array
 * func_80146008 fills with the font's glyphs.
 *
 * The glyph tables are that library's Bitmap arrays too: each font's glyph
 * pointer is one (D_801ECAA4, D_801ECE04), whose buf func_801456DC relocates
 * glyph by glyph. They were GlyphEntry views based at +8 (D_801ECAAC,
 * D_801ECE0C) until the data was defined; the code is byte-identical as
 * Bitmap members. */
extern FontInfo *D_802846F4;


extern Gfx *D_80202240;

extern Src *D_802846F0;
extern s32 func_80139CA0(char *arg0);



extern u8  D_80284F58[];
extern u8  D_80289458[];
extern u32 D_8028DA38;
extern void func_80146008(Sprite *ctx, u8 *text, FontInfo *info, s32 a, s32 b);
extern TextEntry *D_802847F8;
void func_8014666C(Gfx **gfxp, u8 *text, FontInfo *info);

/* Forward declarations for functions defined later in this file. Without these,
 * a call creates an implicit int-returning declaration that then conflicts with
 * the real definition -- and cc1 2.7.2.3 segfaults on that rather than
 * reporting it cleanly.
 */
void func_80146380(Gfx **arg0);
void func_801464BC(s32 arg0, s32 arg1);
void func_801464FC(s32 arg0, s32 arg1);
void func_80146468(Gfx **arg0);
void func_80146594(u8 arg0, u8 arg1, u8 arg2, u8 arg3);
void func_8014653C(f64 arg0, f64 arg1);
void func_80146604(s32 arg0);
u8 *func_801462E0(u8 *str, u8 c);
void func_80145CEC(TextEntry *node);


/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern s32 strlen(u8 *arg0);
extern void *D_80284800;
extern void *D_80284804;
extern s32 D_80284864;

Src *D_801EC900 = NULL;
s16 D_801EC904 = 0;
/* The two fonts' character maps, in glyph order. */
u8 D_801EC908[] = " /!*-,.0123456789:'?ABCDEFGHIJKLMNOPQRSTUVWXYZ\x80\x81\x82\xe9\xea\xc4\xd6\xdc";
u8 D_801EC940[] = " !'*+,-.0123456789:;ABCDEFGHIJKLMNOPQRSTUVWXYZ\xc4\xb5\xb5\xdc\xd6%\xe9\xb5\xb5\xb5\xb5\xb5\xb5\xb5\xb5\xea\xb5\xb5\xb5\xb5\xa3\xa4\xa5\xa6\xb5\xb5\xb5\xb5\xa8\xa9?/\xaa\xab\xac\xad";
/* Each glyph's texel offset within its font's texture. */
u16 D_801EC994[54] = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x0A80, 0x0A80, 0x0A80, 0x1500,
    0x1500, 0x1500, 0x1F80, 0x1F80, 0x1F80, 0x2A00, 0x2A00, 0x2A00,
    0x3480, 0x3480, 0x3480, 0x3480, 0x3F00, 0x3F00, 0x3F00, 0x4980,
    0x4980, 0x4980, 0x5400, 0x5400, 0x5400, 0x5E80, 0x5E80, 0x5E80,
    0x6900, 0x6900, 0x6900, 0x7380, 0x7380, 0x7380, 0x7E00, 0x7E00,
    0x7E00, 0x8880, 0x8880, 0x8880, 0x9300, 0x9300, 0x9300, 0x9D80,
    0x9D80, 0xA800, 0xA800, 0xB380, 0xB380, 0xB380,
};
u16 D_801ECA00[82] = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0800, 0x0800,
    0x0800, 0x0800, 0x0800, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1800, 0x1800, 0x1800, 0x1800, 0x1800, 0x2000, 0x2000, 0x2000,
    0x2000, 0x2000, 0x2800, 0x2800, 0x2800, 0x2800, 0x2800, 0x3100,
    0x3100, 0x3100, 0x3100, 0x3100, 0x3980, 0x3980, 0x3980, 0x3980,
    0x3980, 0x4200, 0x4200, 0x4200, 0x4200, 0x4A00, 0x4A00, 0x4A00,
    0x4A00, 0x4A00, 0x5200, 0x5200, 0x5200, 0x5200, 0x5200, 0x5A00,
    0x5A00, 0x5A00, 0x5A00, 0x5A00, 0x6200, 0x6200, 0x6200, 0x6200,
    0x6200, 0x6A00, 0x6A00, 0x6A00, 0x6A00, 0x7200, 0x7200, 0x7200,
    0x7200, 0x7200, 0x7A00, 0x7A00, 0x7A00, 0x7A00, 0x8200, 0x8200,
    0x8200, 0x8200,
};
Bitmap D_801ECAA4[54] = {
    { 17, 64, 0, 0, NULL, 1, 0 },
    { 12, 64, 6, 0, NULL, 21, 0 },
    { 11, 64, 27, 0, NULL, 21, 0 },
    { 14, 64, 47, 0, NULL, 21, 0 },
    { 16, 64, 3, 0, NULL, 21, 0 },
    { 10, 64, 27, 0, NULL, 21, 0 },
    { 8, 64, 49, 0, NULL, 21, 0 },
    { 21, 64, 0, 0, NULL, 21, 0 },
    { 14, 64, 26, 0, NULL, 21, 0 },
    { 19, 64, 43, 0, NULL, 21, 0 },
    { 18, 64, 2, 0, NULL, 21, 0 },
    { 20, 64, 22, 0, NULL, 21, 0 },
    { 19, 64, 44, 0, NULL, 21, 0 },
    { 19, 64, 2, 0, NULL, 21, 0 },
    { 18, 64, 23, 0, NULL, 21, 0 },
    { 19, 64, 44, 0, NULL, 21, 0 },
    { 19, 64, 2, 0, NULL, 21, 0 },
    { 9, 64, 23, 0, NULL, 21, 0 },
    { 9, 64, 33, 0, NULL, 21, 0 },
    { 16, 64, 45, 0, NULL, 21, 0 },
    { 18, 64, 2, 0, NULL, 21, 0 },
    { 17, 64, 24, 0, NULL, 21, 0 },
    { 19, 64, 44, 0, NULL, 21, 0 },
    { 19, 64, 2, 0, NULL, 21, 0 },
    { 16, 64, 24, 0, NULL, 21, 0 },
    { 15, 64, 46, 0, NULL, 21, 0 },
    { 21, 64, 1, 0, NULL, 21, 0 },
    { 18, 64, 23, 0, NULL, 21, 0 },
    { 17, 64, 45, 0, NULL, 21, 0 },
    { 20, 64, 1, 0, NULL, 21, 0 },
    { 19, 64, 23, 0, NULL, 21, 0 },
    { 17, 64, 45, 0, NULL, 21, 0 },
    { 20, 64, 1, 0, NULL, 21, 0 },
    { 19, 64, 23, 0, NULL, 21, 0 },
    { 20, 64, 43, 0, NULL, 21, 0 },
    { 17, 64, 2, 0, NULL, 21, 0 },
    { 20, 64, 22, 0, NULL, 21, 0 },
    { 18, 64, 44, 0, NULL, 21, 0 },
    { 17, 64, 2, 0, NULL, 21, 0 },
    { 18, 64, 23, 0, NULL, 21, 0 },
    { 17, 64, 44, 0, NULL, 21, 0 },
    { 18, 64, 2, 0, NULL, 21, 0 },
    { 20, 64, 21, 0, NULL, 21, 0 },
    { 21, 64, 42, 0, NULL, 21, 0 },
    { 18, 64, 1, 0, NULL, 21, 0 },
    { 20, 64, 19, 0, NULL, 21, 0 },
    { 22, 64, 41, 0, NULL, 16, 0 },
    { 31, 64, 1, 0, NULL, 16, 0 },
    { 29, 64, 34, 0, NULL, 16, 0 },
    { 16, 64, 25, 0, NULL, 21, 0 },
    { 16, 64, 44, 0, NULL, 21, 0 },
    { 18, 64, 1, 0, NULL, 21, 0 },
    { 20, 64, 22, 0, NULL, 21, 0 },
    { 17, 64, 44, 0, NULL, 21, 0 },
};
Bitmap D_801ECE04[82] = {
    { 10, 64, 0, 0, NULL, 1, 0 },
    { 6, 64, 2, 0, NULL, 16, 0 },
    { 6, 64, 11, 0, NULL, 16, 0 },
    { 10, 64, 23, 0, NULL, 16, 0 },
    { 11, 64, 36, 0, NULL, 16, 0 },
    { 6, 64, 53, 0, NULL, 16, 0 },
    { 11, 64, 2, 0, NULL, 16, 0 },
    { 5, 64, 16, 0, NULL, 16, 0 },
    { 11, 64, 24, 0, NULL, 16, 0 },
    { 7, 64, 40, 0, NULL, 16, 0 },
    { 10, 64, 50, 0, NULL, 16, 0 },
    { 10, 64, 2, 0, NULL, 16, 0 },
    { 10, 64, 15, 0, NULL, 16, 0 },
    { 10, 64, 28, 0, NULL, 16, 0 },
    { 10, 64, 41, 0, NULL, 16, 0 },
    { 10, 64, 53, 0, NULL, 16, 0 },
    { 10, 64, 2, 0, NULL, 16, 0 },
    { 10, 64, 15, 0, NULL, 16, 0 },
    { 5, 64, 28, 0, NULL, 16, 0 },
    { 6, 64, 36, 0, NULL, 16, 0 },
    { 10, 64, 44, 0, NULL, 16, 0 },
    { 10, 64, 2, 0, NULL, 16, 0 },
    { 11, 64, 15, 0, NULL, 16, 0 },
    { 10, 64, 28, 0, NULL, 16, 0 },
    { 9, 64, 41, 0, NULL, 16, 0 },
    { 9, 64, 53, 0, NULL, 16, 0 },
    { 11, 64, 0, 0, NULL, 18, 0 },
    { 10, 64, 13, 0, NULL, 16, 0 },
    { 9, 64, 26, 0, NULL, 16, 0 },
    { 9, 64, 36, 0, NULL, 16, 0 },
    { 10, 64, 46, 0, NULL, 16, 0 },
    { 9, 64, 1, 0, NULL, 16, 0 },
    { 10, 64, 11, 0, NULL, 16, 0 },
    { 10, 64, 23, 0, NULL, 16, 0 },
    { 11, 64, 36, 0, NULL, 16, 0 },
    { 10, 64, 50, 0, NULL, 17, 0 },
    { 11, 64, 1, 0, NULL, 16, 0 },
    { 10, 64, 15, 0, NULL, 16, 0 },
    { 10, 64, 28, 0, NULL, 16, 0 },
    { 10, 64, 42, 0, NULL, 16, 0 },
    { 9, 64, 53, 0, NULL, 16, 0 },
    { 12, 64, 1, 0, NULL, 16, 0 },
    { 10, 64, 15, 0, NULL, 16, 0 },
    { 12, 64, 28, 0, NULL, 16, 0 },
    { 11, 64, 43, 0, NULL, 16, 0 },
    { 11, 64, 1, 0, NULL, 16, 0 },
    { 10, 64, 15, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 9, 64, 52, 0, NULL, 16, 0 },
    { 12, 64, 1, 0, NULL, 16, 0 },
    { 10, 64, 17, 0, NULL, 16, 0 },
    { 9, 64, 29, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 9, 64, 15, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 8, 64, 0, 0, NULL, 16, 0 },
    { 13, 64, 14, 0, NULL, 16, 0 },
    { 13, 64, 29, 0, NULL, 16, 0 },
    { 14, 64, 46, 0, NULL, 18, 0 },
    { 16, 64, 0, 0, NULL, 18, 0 },
    { 13, 64, 16, 0, NULL, 16, 0 },
    { 13, 64, 28, 0, NULL, 16, 0 },
    { 13, 64, 40, 0, NULL, 16, 0 },
    { 13, 64, 52, 0, NULL, 16, 0 },
    { 16, 64, 1, 0, NULL, 16, 0 },
    { 16, 64, 19, 0, NULL, 16, 0 },
    { 11, 64, 36, 0, NULL, 16, 0 },
    { 9, 64, 49, 0, NULL, 16, 0 },
    { 13, 64, 1, 0, NULL, 16, 0 },
    { 13, 64, 14, 0, NULL, 16, 0 },
    { 13, 64, 27, 0, NULL, 16, 0 },
    { 13, 64, 40, 0, NULL, 16, 0 },
};
FontInfo D_801ED324 = { D_801EC908, D_801ECAA4, 0, NULL, { -3 } };
FontInfo D_801ED338 = { D_801EC940, D_801ECE04, 0, NULL, { -1 } };

/* The sprite every string is laid out into (func_80146008) and drawn as.
 * Its bitmap array and display-list buffer are .bss arrays sized by
 * nbitmaps and ndisplist. */
extern Bitmap D_8026A230[960];
extern Gfx D_8026DE30[11544];
Sprite D_801ED34C = {
    0, 0,                   /* x, y */
    0, 0,                   /* width, height: func_80146008 sets them */
    1.0f, 1.0f,             /* scalex, scaley */
    0, 0,                   /* expx, expy */
    SP_TRANSPARENT, 0,      /* attr, zdepth */
    255, 255, 255, 255,     /* red, green, blue, alpha */
    0, 1,                   /* startTLUT, nTLUT */
    NULL,                   /* LUT */
    0, 1,                   /* istart, istep */
    960, 11544,             /* nbitmaps, ndisplist */
    128, 208,               /* bmheight, bmHreal */
    0, 2,                   /* bmfmt, bmsiz: G_IM_FMT_RGBA, G_IM_SIZ_16b */
    0,                      /* pad32 */
    D_8026A230,             /* bitmap */
    D_8026DE30,             /* rsp_dl */
    NULL,                   /* rsp_dl_next */
    0, 0,                   /* frac_s, frac_t */
};
u8 D_801ED390 = 0xFF;
u8 D_801ED391 = 0xFF;
u8 D_801ED392 = 0xFF;
u8 D_801ED393 = 0xFF;
s32 D_801ED394 = 0;
s32 D_801ED398 = 0;
s32 D_801ED39C = 0x28;
s32 D_801ED3A0 = 1;
f64 D_801ED3A8 = 1.0;
f64 D_801ED3B0 = 1.0;
s32 D_801ED3B8 = 10;
f32 D_801ED3BC = 1.0f;

/* Select which of two tables the global pointer refers to. */
void func_80145680(u8 arg0) {
    if (arg0 == 0) {
        D_802846F4 = &D_801ED324;
    } else {
        D_802846F4 = &D_801ED338;
    }
}

/* Load the two fonts, then build each one's glyph offset table by biasing the
 * per-glyph offsets by the loaded asset's base. Ends by selecting the first
 * font as current.
 */
void func_801456DC(void) {
    s32 n;
    s32 i;

    D_80201004 = 0;
    D_802004E0 = 0;
    func_8014F510(10);
    func_8014FCF8(&D_801EC900, func_80139CA0("bigfinal.bmp"), 0);
    func_8014FCF8(&D_802846F0, func_80139CA0("helpfnt3.bmp"), 0);
    D_801ED324.unkC = D_801EC900;
    D_801ED338.unkC = D_802846F0;

    n = strlen(D_801EC908);
    for (i = 0; i < n; i++) {
        D_801ECAA4[i].buf = (void *)(D_801EC994[i] + D_801EC900->unk1C);
    }
    D_801ED324.unk08 = D_801EC900->unk1C;

    n = strlen(D_801EC940);
    for (i = 0; i < n; i++) {
        D_801ECE04[i].buf = (void *)(D_801ECA00[i] + D_802846F0->unk1C);
    }
    D_801ED338.unk08 = D_802846F0->unk1C;

    D_802846F4 = &D_801ED324;
}



/* Initialise a circular list head: both links point back at the head, and the
 * counter is cleared.
 *
 * Matching note: the two link stores must be one chained assignment. Written as
 * two statements, -O0 recomputes &D_80284800 for the second store; the ROM
 * computes it once and reuses $v0. The order (0x4804 assigned first) fixes
 * which way round the chain is written.
 */
void func_801458E8(void) {
    D_80284800 = D_80284804 = &D_80284800;
    D_80284864 = 0;
}

/* Total rendered width of a string, scaled, including letter spacing.
 *
 * Matching note: this function only reproduces under SN Systems 2.7.2 build
 * 0001. Stock GCC 2.7.2 (and the KMC build, which is byte-identical to stock)
 * allocate the multiply result to $a3 where the ROM reuses $v0 -- 92/94, and no
 * amount of rewriting the C moves it.
 */
s16 func_80145928(u8 *str, f32 scale, f32 arg2) {
    s16 len;
    s16 i;
    f32 total;
    u8 *glyph;

    total = 0.0f;
    len = strlen(str);
    for (i = 0; i < len; i++) {
        glyph = func_801462E0(D_802846F4->chars, str[i]);
        if (glyph == NULL) {
            glyph = D_802846F4->chars;
        }
        total += (f32)D_802846F4->glyphs[glyph - D_802846F4->chars].width;
    }
    total = total * scale;
    if (len >= 2) {
        total += (f32)(len * D_802846F4->u10.spacing);
    }
    return (s16)total;
}



/* Width of a single character of the string, scaled.
 *
 * Matching note: the int-to-float convert and the scale multiply must be
 * separate statements -- the ROM stores the intermediate back to the local
 * between them.
 */
s16 func_80145AA0(u8 *str, s16 index, f32 scale, s32 arg3) {
    f32 t;
    u8 *g;

    g = func_801462E0(D_802846F4->chars, str[index]);
    if (g == NULL) {
        g = D_802846F4->chars;
    }
    t = (f32)D_802846F4->glyphs[g - D_802846F4->chars].width;
    t = t * scale;
    return (s16)t;
}


/* Queue an entry for drawing: record the current font, optionally re-centre it
 * on its own measured width, then link it in at the head of the list.
 *
 * D_801EC904 is raised around the list surgery and lowered afterwards, so it
 * reads as a "list is being modified" guard.
 */
void func_80145B98(TextEntry *entry, s32 centered) {
    TextEntry *head;
    f32 w;

    w = 0.0f;
    entry->unk60 = (s32)D_802846F4;
    if (centered != 0) {
        w = (f32)func_80145928(entry->text, entry->scaleX, entry->scaleY);
        entry->x = (s32)((f32)entry->x - w / 2.0f);
        entry->y = (s32)((f32)entry->y - entry->scaleY * 12.0f);
    }
    D_801EC904 = 1;
    head = (TextEntry *)D_80284800;
    entry->prev = head;
    entry->next = head->next;
    head->next->prev = entry;
    head->next = entry;
    D_801EC904 = 0;
    D_80284864++;
}

/* Unlink a node from the circular list, drop the count, and hand it back.
 *
 * Matching note: the count update must be "D_80284864--", not
 * "D_80284864 = D_80284864 - 1". At -O0 the post-decrement form materialises the
 * result and then moves it into place, which is the extra addu the ROM has.
 */
void func_80145CEC(TextEntry *node) {
    if (node != NULL && node->next != NULL) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
        D_80284864--;
        node->next = NULL;
        func_80141720(&node);
    }
}

/* Reap entries that have already been drawn. Skipped entirely while the list
 * is being modified.
 *
 * Matching notes:
 *   - The guard is an early return, not an if wrapping the whole body.
 *   - next must be latched before the unlink, since func_80145CEC hands the
 *     entry back to the allocator.
 */
void func_80145D88(void) {
    TextEntry *p;
    TextEntry *next;

    if (D_801EC904 != 0) {
        return;
    }
    for (p = (TextEntry *)D_80284800; p != (TextEntry *)&D_80284800; p = next) {
        next = p->next;
        if (p->state == 2) {
            func_80145CEC(p);
        }
    }
}


/* Walk the list and unlink every node.
 *
 * Matching note: this must be a for loop. The equivalent while loop with the
 * init hoisted above it compiles one instruction shorter -- the ROM has a nop
 * after the prologue that only the for-loop form produces.
 */
void func_80145E30(void) {
    TextEntry *p;
    TextEntry *next;

    for (p = (TextEntry *)D_80284800; p != (TextEntry *)&D_80284800; p = next) {
        next = p->next;
        func_80145CEC(p);
    }
}


/* Draw every queued entry, then flush. Entries in state 2 are already drawn
 * and skipped; an entry in state 1 is promoted to 2 after being drawn once.
 */
void func_80145EAC(void) {
    TextEntry *p;

    func_80146380(&D_80202240);
    for (p = (TextEntry *)D_80284800; p != (TextEntry *)&D_80284800; p = p->next) {
        if (p->state != 2) {
            func_801464FC(p->x - 1, p->y - 1);
            func_80146594(p->r, p->g, p->b, p->a);
            func_8014653C(p->scaleX, p->scaleY);
            func_8014666C(&D_80202240, p->text, (FontInfo *)p->unk60);
            if (p->state == 1) {
                p->state = 2;
            }
        }
    }
    func_80146468(&D_80202240);
}


/* Lay out a string into the glyph buffer, cols x rows.
 *
 * Matching notes:
 *   - The two size fields use "* 16", not "<< 4"; see func_8014666C.
 *   - The three counters are advanced in the for clause as a comma expression.
 *     Written as statements at the end of the body they come out in source
 *     order (outIdx, srcIdx, col); the ROM advances col first, which is what
 *     the for-increment produces.
 */
void func_80146008(Sprite *ctx, u8 *text, FontInfo *font, s32 cols, s32 rows) {
    s32 outIdx;
    s32 srcIdx;
    s32 col;
    s32 row;
    u8 *g;
    Bitmap *buf;

    ctx->width = cols * 16;
    ctx->height = rows * 16;
    buf = ctx->bitmap;
    outIdx = 0;
    srcIdx = 0;
    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++, outIdx++, srcIdx++) {
            if (text[srcIdx] == '\0') {
                buf[outIdx] = font->glyphs[0];
                buf[outIdx].width = -1;
                ctx->nbitmaps = outIdx;
                return;
            }
            if (text[srcIdx] == '\n') {
                buf[outIdx] = font->glyphs[0];
                buf[outIdx].buf = NULL;
                srcIdx--;
            } else {
                g = func_801462E0(font->chars, text[srcIdx]);
                if (g != NULL) {
                    buf[outIdx] = font->glyphs[g - font->chars];
                }
            }
        }
        if (text[srcIdx] == '\n') {
            srcIdx++;
        }
    }
    ctx->nbitmaps = outIdx;
}



/* Scan a byte string for the first occurrence of c.
 *
 * Returns a pointer to the match, or NULL if the terminator was reached first.
 * Note it returns NULL rather than a pointer to the terminator when c is 0,
 * so it is not quite strchr.
 *
 * Matching notes (GCC 2.7.2.3 -O0):
 *   - The loop must be "while (A && B)". Written as a for(;;) with an inner
 *     "if (...) break", gcc inverts the first test (bnez + j) where the ROM has
 *     a direct beqz; written with "||" it gets the first test right but emits a
 *     direct beq for the second where the ROM has an inverted bne.
 *   - The tail must not use an explicit else. With one, both arms jump to a
 *     shared epilogue and the instruction order changes.
 */
u8 *func_801462E0(u8 *str, u8 c) {
    while (*str != 0 && *str != c) {
        str++;
    }
    if (*str != 0) return str;
    return NULL;
}



/* Reset the text renderer to its default state: white, no offset, size 0x28,
 * and the two default f64 pairs from the constant pool.
 */
void func_80146380(Gfx **arg0) {
    Gfx *sp10;

    sp10 = *arg0;
    spInit(&sp10);
    D_801ED34C.rsp_dl_next = D_801ED34C.rsp_dl;
    *arg0 = sp10;
    D_801ED390 = 0xFF;
    D_801ED391 = 0xFF;
    D_801ED392 = 0xFF;
    D_801ED393 = 0xFF;
    D_801ED394 = 0;
    D_801ED398 = 0;
    D_801ED39C = 0x28;
    D_801ED3A0 = 1;
    D_801ED3A8 = 1.0;
    D_801ED3B0 = 1.0;
}

/* Hand a copy of the pointer to the callee, then store it back one command
 * (8 bytes) back, as func_8014B110 does with the same cursor. */
void func_80146468(Gfx **arg0) {
    Gfx *p = *arg0;
    spFinish(&p);
    *arg0 = p - 1;
}

void func_801464BC(s32 arg0, s32 arg1) {
    D_801ED39C = arg0;
    D_801ED3A0 = arg1;
}

void func_801464FC(s32 arg0, s32 arg1) {
    D_801ED394 = arg0;
    D_801ED398 = arg1;
}

/* Store two doubles into adjacent globals.
 *
 * Matching note: cc1 emits the assembler macros s.d/l.d. Assembling for vr4300
 * turns those into single sdc1/ldc1 instructions, but the ROM has the MIPS I
 * expansion into swc1/lwc1 word pairs, so tools/fixup_asm.py expands them.
 */
void func_8014653C(f64 arg0, f64 arg1) {
    D_801ED3A8 = arg0;
    D_801ED3B0 = arg1;
}

/* Set four adjacent byte globals (looks like an RGBA quad). */
void func_80146594(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    D_801ED390 = arg0;
    D_801ED391 = arg1;
    D_801ED392 = arg2;
    D_801ED393 = arg3;
}

/* Enable or disable the same resource depending on the flag. */
void func_80146604(s32 arg0) {
    if (arg0 != 0) {
        spSetAttribute(&D_801ED34C, 3);
    } else {
        spClearAttribute(&D_801ED34C, 3);
    }
}

/* Emit the display list for one string, if there is room left in the buffer.
 *
 * Matching note: the two size fields must be written with "* 8" / "* 16", not
 * "<< 3" / "<< 4". The destination is an s16, and for the shift form gcc narrows
 * the global load to a halfword (lhu sym+2); for the multiply form it keeps the
 * full lw the ROM has. Same arithmetic, different codegen.
 */
void func_8014666C(Gfx **gfxp, u8 *text, FontInfo *info) {
    Sprite *ctx;
    Gfx *gfx;
    Gfx *tmp;

    D_801ED3B8 = strlen(text);
    if (D_801EC7F4 != 0) {
        if ((u32)D_80284F58 + (0xB4 - D_801ED3B8) * 0x60 < D_8028DA38) return;
    } else {
        if ((u32)D_80289458 + (0xB4 - D_801ED3B8) * 0x60 < D_8028DA38) return;
    }

    gfx = *gfxp;
    ctx = &D_801ED34C;
    ctx->LUT = (void *)info->unkC->unk20;
    ctx->width = D_801ED39C * 8 + 8;
    ctx->height = D_801ED3A0 * 16 + 8;
    func_80146008(ctx, text, info, D_801ED39C, D_801ED3A0);
    ctx->expx = info->u10.h.unk12;
    ctx->rsp_dl_next = (Gfx *)D_8028DA38;
    spMove(ctx, D_801ED394, D_801ED398);
    spColor(ctx, D_801ED390, D_801ED391, D_801ED392, D_801ED393);
    spScale(ctx, (f32)D_801ED3A8, (f32)D_801ED3B0);
    tmp = gfx++;
    tmp->w0 = 0x06000000;
    tmp->w1 = (u32)spDraw(ctx);
    D_8028DA38 = (u32)ctx->rsp_dl_next;
    *gfxp = gfx;
    ctx->expx = 0;
}

/* Copy a string, folding lower case to upper case, and terminate it. */
void func_801468EC(u8 *dst, u8 *src) {
    s32 i = 0;

    while (src[i] != 0) {
        if (src[i] >= 'a' && src[i] <= 'z') {
            dst[i] = src[i] - 0x20;
        } else {
            dst[i] = src[i];
        }
        i++;
    }
    dst[i] = 0;
}


/* Allocate a text entry, populate it from the caller's parameters, copy the
 * string into it, and queue it for drawing. Returns the new entry.
 */
TextEntry *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy,
                     u8 state, u8 *text, u8 centered) {
    D_802847F8 = func_8013FCDC(100, 0, "Text");
    D_802847F8->x = x;
    D_802847F8->y = y;
    D_802847F8->r = r;
    D_802847F8->g = g;
    D_802847F8->b = b;
    D_802847F8->a = a;
    D_802847F8->scaleX = sx * D_801ED3BC;
    D_802847F8->scaleY = sy * D_801ED3BC;
    D_802847F8->state = state & 0xFF;
    func_801468EC(D_802847F8->text, text);
    func_80145B98(D_802847F8, centered);
    return D_802847F8;
}


/* Remap a string in place into the font's character encoding: digits 1-9 are
 * shifted into their glyph range, space and '0' get dedicated glyph codes.
 *
 * Matching notes:
 *   - i must be declared before len. -O0 assigns stack slots in declaration
 *     order, and the ROM has i at 0x10 with len at 0x11.
 *   - The digit shift is written "+ 0x90", not "- 0x70". They are the same
 *     value for a u8, but the ROM encodes the positive immediate.
 */
void func_80146B98(u8 *str) {
    u8 i;
    u8 len;

    len = strlen(str);
    for (i = 0; i < len; i++) {
        if (str[i] > 0x30 && str[i] < 0x3A) {
            str[i] = str[i] + 0x90;
        }
        if (str[i] == ' ') {
            str[i] = 0xE4;
        }
        if (str[i] == '0') {
            str[i] = 0xCA;
        }
    }
}


/* Remap a string in place into the large font's glyph encoding. Letters and
 * digits shift into their glyph ranges; the punctuation the font supports is
 * mapped individually. Anything else is left alone.
 *
 * Matching note: the range tests must be written positively
 * ("str[i] >= 0x41 && str[i] <= 0x5A"). The negated form a decompiler produces
 * ("< 0x41 || > 0x5A") inverts the branch sense and shortens the first jump.
 */
void func_80146CC8(u8 *str) {
    u8 i;
    u8 len;

    len = strlen(str);
    for (i = 0; i < len; i++) {
        if (str[i] >= 0x41 && str[i] <= 0x5A) {
            str[i] = str[i] + 0x60;
        } else if (str[i] >= 0x31 && str[i] <= 0x39) {
            str[i] = str[i] + 0x90;
        } else if (str[i] == ' ') {
            str[i] = 0xE4;
        } else if (str[i] == '0') {
            str[i] = 0xCA;
        } else if (str[i] == '/') {
            str[i] = 0xC0;
        } else if (str[i] == ':') {
            str[i] = 0xD2;
        } else if (str[i] == '-') {
            str[i] = 0xBE;
        } else if (str[i] == '[') {
            str[i] = 0xCF;
        } else if (str[i] == ']') {
            str[i] = 0xD0;
        } else if (str[i] == '!') {
            str[i] = 0xBB;
        } else if (str[i] == '.') {
            str[i] = 0xCD;
        }
    }
}

