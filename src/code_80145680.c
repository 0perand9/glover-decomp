#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"

typedef struct GlyphEntry { u32 unk0; u32 unk4; u32 unk8; u32 unkC; } GlyphEntry;
typedef struct Tex { u8 pad[0x20]; u32 unk20; } Tex;
typedef struct FontInfo {
    u8 *chars;            /* 0x00 */
    GlyphEntry *glyphs;   /* 0x04 */
    u8 pad8[4];
    Tex *unkC;            /* 0x0C */
    union {                              /* 0x10 */
        s32 spacing;                     /*   read as a whole word */
        struct { u16 hi; u16 unk12; } h; /*   big-endian: unk12 at 0x12 */
    } u10;
} FontInfo;
extern u8 D_801ED390;
extern u8 D_801ED391;
extern u8 D_801ED392;
extern u8 D_801ED393;
/* The text is drawn as one sprite of the N64 SDK's sprite library
 * (<PR/sp.h>, through structs.h), D_801ED34C, whose bitmap array
 * func_80146008 fills with the font's glyphs.
 *
 * The glyph table is that library's Bitmap array too: the font's glyph
 * pointer (D_801ED324 + 4) is 0x801ECAA4, so D_801ECAAC below is the first
 * glyph's +8, its buf, which func_801456DC relocates glyph by glyph. Kept as
 * GlyphEntry, based at +8, until those globals are respelled as members. */
extern f64 D_801ED3A8;
extern f64 D_801ED3B0;
extern s32 D_801ED324;
extern s32 D_801ED338;
extern FontInfo *D_802846F4;


/* A queued text entry. The first two fields make it a member of the circular
 * list headed at D_80284800, so Node and Entry overlay each other there. */
typedef struct Entry {
    struct Entry *next;   /* 0x00 */
    struct Entry *prev;   /* 0x04 */
    u8   text[0x40];      /* 0x08 */
    s32  x;               /* 0x48 */
    s32  y;               /* 0x4C */
    f32  scaleX;          /* 0x50 */
    f32  scaleY;          /* 0x54 */
    u8   r;               /* 0x58 */
    u8   g;               /* 0x59 */
    u8   b;               /* 0x5A */
    u8   a;               /* 0x5B */
    s32  state;           /* 0x5C */
    s32  unk60;           /* 0x60 */
} Entry;

extern Gfx *D_80202240;

typedef struct Asset { u8 pad[0x1C]; s32 unk1C; } Asset;

extern Asset *D_801EC900;
extern Asset *D_802846F0;
extern Asset *D_801ED330;
extern Asset *D_801ED344;
extern s32 D_801ED32C;
extern s32 D_801ED340;
extern u8 D_801EC908[];
extern u8 D_801EC940[];
extern u16 D_801EC994[];
extern u16 D_801ECA00[];
extern GlyphEntry D_801ECAAC[];
extern GlyphEntry D_801ECE0C[];
extern s32 D_80106114;
extern s32 D_80106124;
extern s32 func_80139CA0(s32 *arg0);



extern Sprite D_801ED34C;
extern s32 D_801ED3B8;
extern u8  D_80284F58[];
extern u8  D_80289458[];
extern u32 D_8028DA38;
extern void func_80146008(Sprite *ctx, u8 *text, FontInfo *info, s32 a, s32 b);
extern s16 D_801EC904;
extern Entry *D_802847F8;
extern s32 D_8010614C;
extern f32 D_80106134;
extern f32 D_80106138;
void func_8014666C(Gfx **gfxp, u8 *text, FontInfo *info);

typedef struct Node {
    struct Node *next;  /* 0x0 */
    struct Node *prev;  /* 0x4 */
} Node;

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
void func_80145CEC(Node *node);


/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern s32 strlen(u8 *arg0);
extern s32 D_801ED384;
extern s32 D_801ED388;
extern f64 D_8010613C;
extern f64 D_80106144;
extern void *D_80284800;
extern void *D_80284804;
extern s32 D_80284864;
extern s32 D_801ED394;
extern s32 D_801ED398;
extern s32 D_801ED39C;
extern s32 D_801ED3A0;

/* Select which of two tables the global pointer refers to. */
void func_80145680(u8 arg0) {
    if (arg0 == 0) {
        D_802846F4 = (FontInfo *)&D_801ED324;
    } else {
        D_802846F4 = (FontInfo *)&D_801ED338;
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
    func_8014FCF8(&D_801EC900, func_80139CA0(&D_80106114), 0);
    func_8014FCF8(&D_802846F0, func_80139CA0(&D_80106124), 0);
    D_801ED330 = D_801EC900;
    D_801ED344 = D_802846F0;

    n = strlen(D_801EC908);
    for (i = 0; i < n; i++) {
        D_801ECAAC[i].unk0 = D_801EC994[i] + D_801EC900->unk1C;
    }
    D_801ED32C = D_801EC900->unk1C;

    n = strlen(D_801EC940);
    for (i = 0; i < n; i++) {
        D_801ECE0C[i].unk0 = D_801ECA00[i] + D_802846F0->unk1C;
    }
    D_801ED340 = D_802846F0->unk1C;

    D_802846F4 = (FontInfo *)&D_801ED324;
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
        total += (f32)*(s16 *)&D_802846F4->glyphs[glyph - D_802846F4->chars];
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
    t = (f32)*(s16 *)&D_802846F4->glyphs[g - D_802846F4->chars];
    t = t * scale;
    return (s16)t;
}


/* Queue an entry for drawing: record the current font, optionally re-centre it
 * on its own measured width, then link it in at the head of the list.
 *
 * D_801EC904 is raised around the list surgery and lowered afterwards, so it
 * reads as a "list is being modified" guard.
 */
void func_80145B98(Entry *entry, s32 centered) {
    Entry *head;
    f32 w;

    w = 0.0f;
    entry->unk60 = (s32)D_802846F4;
    if (centered != 0) {
        w = (f32)func_80145928(entry->text, entry->scaleX, entry->scaleY);
        entry->x = (s32)((f32)entry->x - w / D_80106134);
        entry->y = (s32)((f32)entry->y - entry->scaleY * D_80106138);
    }
    D_801EC904 = 1;
    head = (Entry *)D_80284800;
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
void func_80145CEC(Node *node) {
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
    Entry *p;
    Entry *next;

    if (D_801EC904 != 0) {
        return;
    }
    for (p = (Entry *)D_80284800; p != (Entry *)&D_80284800; p = next) {
        next = p->next;
        if (p->state == 2) {
            func_80145CEC((Node *)p);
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
    Node *p;
    Node *next;

    for (p = (Node *)D_80284800; p != (Node *)&D_80284800; p = next) {
        next = p->next;
        func_80145CEC(p);
    }
}


/* Draw every queued entry, then flush. Entries in state 2 are already drawn
 * and skipped; an entry in state 1 is promoted to 2 after being drawn once.
 */
void func_80145EAC(void) {
    Entry *p;

    func_80146380(&D_80202240);
    for (p = (Entry *)D_80284800; p != (Entry *)&D_80284800; p = p->next) {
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
    GlyphEntry *buf;

    ctx->width = cols * 16;
    ctx->height = rows * 16;
    buf = (GlyphEntry *)ctx->bitmap;
    outIdx = 0;
    srcIdx = 0;
    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++, outIdx++, srcIdx++) {
            if (text[srcIdx] == '\0') {
                buf[outIdx] = font->glyphs[0];
                *(s16 *)&buf[outIdx] = -1;
                ctx->nbitmaps = outIdx;
                return;
            }
            if (text[srcIdx] == '\n') {
                buf[outIdx] = font->glyphs[0];
                buf[outIdx].unk8 = 0;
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
    D_801ED388 = D_801ED384;
    *arg0 = sp10;
    D_801ED390 = 0xFF;
    D_801ED391 = 0xFF;
    D_801ED392 = 0xFF;
    D_801ED393 = 0xFF;
    D_801ED394 = 0;
    D_801ED398 = 0;
    D_801ED39C = 0x28;
    D_801ED3A0 = 1;
    D_801ED3A8 = D_8010613C;
    D_801ED3B0 = D_80106144;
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
Entry *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy,
                     u8 state, u8 *text, u8 centered) {
    D_802847F8 = func_8013FCDC(100, 0, &D_8010614C);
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

