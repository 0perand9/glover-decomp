#ifndef TEXBANK_H
#define TEXBANK_H

/*
 * src/game/texbank.c (render): texBanksInit, texBankLoad ("TexBank",
 * "Loaded texture bank %s"), texFind
 */

#include "types.h"

/* ---- sprites ---------------------------------------------------------------- */

/* The picture a sprite draws: what crcString(name) finds and
 * texFind binds. Width and height at +0xC and +0xE (screenSprBuild:
 * lhu at 0x8014A5DC, 0x8014A630; playerThoughtBubble halves them to centre a
 * sprite). The extent is the last member shown.
 * A texture of a texture bank ("TexBank", src/game/texbank.c); texLoad
 * (src/game/objbank.c) loads one into TMEM. Before notes/names/render.tsv
 * four of the seven files that had a view shared one name (Img in two,
 * PropSrc in one). */
struct Texture {
    /* 0x00 */ s32 id;            /* its key in the bank: texFind (texbank.c)
                                      * compares it with the one asked for */
    /* 0x04 */ u8  pad04[8];
    /* 0x0C */ u16 width;            /* lhu at 0x8014A5DC, 0x8011CA74 */
    /* 0x0E */ u16 height;            /* lhu at 0x8014A630, 0x8011CA78 */
    /* 0x10 */ u16 masks;            /* unsigned: texLoad (objbank.c) zero-extends
                                      * both into its G_SETTILE words (andi 0xffff) */
    /* 0x12 */ u16 maskt;
    /* 0x14 */ s32 size;            /* its size in the bank: texFind steps to the next
                                      * record by it */
    /* 0x18 */ s16 fmt;            /* signed: backdropDraw passes it to a callee with no
                                      * prototype, so the member's own sign picks `lh`
                                      * (0x8014B4E0); lh at 0x801214D4 */
    /* 0x1A */ s16 siz;            /* lh at 0x8014B4EC, 0x801214C8 */
    /* 0x1C */ s32 pixels;            /* lw at 0x8014A8E4. `void *` in 8011C7F0, which hands it on */
    /* 0x20 */ s32 palette;            /* lw at 0x8014B504, 0x801AEB90 */
}; /* 0x24 shown */

/* Obj_8014FE88: one definition for 2 files (8014F400, 80150110). The text is src/game/texbank.c's. */
typedef struct {
    /* 0x00 */ s32  id;
    /* 0x04 */ u8   palFirst;
    /* 0x05 */ u8   palLast;
    /* 0x06 */ u8   unk6[2];
    /* 0x08 */ s16  palSpeed;
    /* 0x0A */ s16  palPhase;
    /* 0x0C */ u8   unkC[0x14];
    /* 0x20 */ u16 *palette;
} Obj_8014FE88;

/* TexBank: one definition for 2 files (8014F400, 80150110). The text is src/game/texbank.c's. */
typedef struct {
    /* 0x0 */ u8 *first;   /* texFind uses this member as a pointer */
    /* 0x4 */ s32 data;
    /* 0x8 */ s32 count;
} TexBank;

/* Unk8028F7DC: one definition for 2 files (8010E0D0, 8011C7F0). The text is src/game/menu.c's. */
struct Unk8028F7DC {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[8];
}; /* 0xC */

void texBanksInit(void);
void texBankLoad(s32 arg0);
void texFind(void * *out, s32 key, s32 verbose);
void texAnimatePalettes(void);

/* texbank.c's .bss, with an unreferenced word between the two
 * tables (see its definitions). */
extern s32 gPalAnimTex[20];
extern u8 D_8028F7D0[4];
extern TexBank gTexBanks[5];
extern Unk8028F7DC D_8028F7DC[];
extern s32 gPalAnimTexCount;

#endif /* TEXBANK_H */
