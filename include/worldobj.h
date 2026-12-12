#ifndef WORLDOBJ_H
#define WORLDOBJ_H

/*
 * src/game/worldobj.c (world): the smaller world objects: tips
 * (tipsUpdate), vents, buzzers ("Buzzer"), blur trails ("Blur"), quake,
 * blast, weather
 */

#include "types.h"
#include "PR/gbi.h"
#include "maths.h"
#include "screen.h"
#include "sound.h"

/* Quake: one definition for 5 files (8012C5E0, 80165340, 80197360, 8019A990, 801B7B40). The text is src/game/worldobj.c's. */
struct Quake {
    /* 0x00 */ s32 timer;
    /* 0x04 */ s16 ampEnd;
    /* 0x06 */ s16 ampStart;
    /* 0x08 */ s32 phase;
    /* 0x0C */ f32 rate;
    /* 0x10 */ s32 flags;
};

/* VentNode: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/game/worldobj.c's. */
struct VentNode {
    /* 0x00 */ struct VentNode *prev;
    /* 0x04 */ struct VentNode *next;
    /* 0x08 */ s16 type;
    /* 0x0A */ s16 id;
    /* 0x0C */ u8 bulletKind;
    /* 0x0D */ u8 on;
    /* 0x0E */ u8 firing;
    /* 0x0F */ u8 numSpans;
    /* 0x10 */ u16 offTimes[6];
    /* 0x1C */ u16 onTimes[6];
    /* 0x28 */ s16 timer;
    /* 0x2A */ s16 span;
    /* 0x2C */ Vec3f dir;
    /* 0x38 */ Vec3f pos;
    /* 0x44 */ Plat *plat;
    /* 0x48 */ SfxSlot sfx;
    /* 0x64 */ Vec3f sfxPos;
}; /* 0x70 */

/* BuzzerNode: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/game/worldobj.c's. */
struct BuzzerNode {
    /* 0x00 */ struct BuzzerNode *prev;
    /* 0x04 */ struct BuzzerNode *next;
    /* 0x08 */ Vec3f p0;
    /* 0x14 */ Vec3f p1;
    /* 0x20 */ Plat *plat0;
    /* 0x24 */ Plat *plat1;
    /* 0x28 */ s16 flags;
    /* 0x2A */ s16 id;
    /* 0x2C */ u8 r;
    /* 0x2D */ u8 g;
    /* 0x2E */ u8 b;
    /* 0x2F */ u8 jitter;
    /* 0x30 */ u8 on;
    /* 0x31 */ u8 lit;
    /* 0x32 */ s16 numSpans;
    /* 0x34 */ u16 offTimes[6];
    /* 0x40 */ u16 onTimes[6];
    /* 0x4C */ s16 timer;
    /* 0x4E */ s16 span;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 unk54;
    /* 0x58 */ SfxSlot sfx;
    /* 0x74 */ Vec3f mid;
}; /* 0x80 */

/* One line of a hint's text and what follows it (0 another line, 1 a new
 * page, 2 the end). The hints are three tables of these, one per language,
 * defined in messages.c (gTipsEnglish, gTipsFrench, gTipsGerman);
 * tipListInit (worldobj.c) picks one into gTipLines.
 * Both files called it Cue, which is sound.c's name for a different
 * record (a music cue, 0x10 bytes); this one is named after the hint-giver
 * it is read for. */
struct TipLine {
    /* 0x00 */ u8 *text;
    /* 0x04 */ s32 end;            /* lw at 0x801B821C (tipPanelUpdate) */
}; /* 0x08 */

/* A hint-giver, "tip" to its allocator (jalloc(sizeof(Tip), 1, "tip")
 * in landload.c), a node of the registry at 0x802AA918 (TipList): a
 * position, the plane under it and its height above that plane
 * (landload.c fills both from findFloor, whose out-parameter +0x24
 * is; shadow.c draws its shadow from them), and the sprite it is
 * drawn as at +0x78.
 * Four views in four files: Tip in three, Decal in landload.c (+0x24 as
 * a Vec3f there, which `&dc->unk24` passed as the plane ** contradicts), and
 * game.c walked the list through a bare link. worldobj.c had the
 * sprite flattened (unk80, unk84, unk90, unk92, unk98: its unk08, unk0C,
 * unk18, unk1A, unk20).
 * It is not a AmbSnd, which the carve of worldobj.c had borrowed for it:
 * +0x4A is not an id here.
 * CHOICE of link names: worldobj.c's and shadow.c's, as BuzzerNode's;
 * the other two called +0 `next`. */
struct Tip {
    /* 0x00 */ struct Tip *prev;
    /* 0x04 */ struct Tip *next;
    /* 0x08 */ Vec3f pos;
    /* 0x14 */ u8    state;
    /* 0x15 */ u8    heard;
    /* 0x16 */ s16   timer;
    /* 0x18 */ s16   hint;
    /* 0x1A */ u8    pad1A[6];
    /* 0x20 */ f32   height;
    /* 0x24 */ struct ObjPlane *plane;
    /* 0x28 */ u8    pad28[4];
    /* 0x2C */ u8    shadowAlpha;          /* the shadow's opacity: lbu at 0x801A84D8 */
    /* 0x2D */ u8    unk2D;
    /* 0x2E */ u8    pad2E[0x4A];
    /* 0x78 */ Spr   spr;
    /* 0xB0 */ s16   unkB0;
    /* 0xB2 */ u8    padB2[6];
}; /* 0xB8 */

/* Weather: one definition for 2 files (8012ACC0, 801B7B40). The text is src/game/worldobj.c's. */
struct Weather {
    /* 0x00 */ s16 rate;
    /* 0x02 */ s16 perBatch;
    /* 0x04 */ s16 timer;
    /* 0x06 */ s16 kind;
    /* 0x08 */ s32 accum;
    /* 0x0C */ u8 alphaLarge;
    /* 0x0D */ u8 alphaMedium;
    /* 0x0E */ u8 alphaSmall;
    /* 0x0F */ u8 flash;
    /* 0x10 */ s8 velX;
    /* 0x11 */ s8 velY;
    /* 0x12 */ u8 life;
};

/* VentList: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/game/worldobj.c's. */
struct VentList {
    /* 0x00 */ VentNode sentinel;
    /* 0x70 */ s32 count;
};

/* BuzzerList: one definition for 3 files (8011C7F0, 8018E660, 801B7B40). The text is src/game/worldobj.c's. */
struct BuzzerList {
    /* 0x00 */ BuzzerNode sentinel;
    /* 0x80 */ s32 count;
};

/* The hint-givers' registry, 0x802AA918 (worldobj.c). The count is a
 * member: tipAdd is byte-exact only so (the measurement is there). */
struct TipList {
    /* 0x00 */ Tip sentinel;
    /* 0xB8 */ s32 count;
};

/* One cross-section of a motion-blur trail (BlurTrail): its two ends and their
 * two alphas. worldobj.c called it Seg, a name five other files use for
 * records of their own. */
struct BlurSeg {
    /* 0x00 */ Vec3f endA;
    /* 0x0C */ Vec3f endB;
    /* 0x18 */ u8    alphaA;
    /* 0x19 */ u8    alphaB;
}; /* 0x1C */

/* The motion-blur trail, "Blur" to its allocator, and a node of the list at
 * 0x802AA9E0 (BlurList): a ring of fifteen cross-sections and two buffers of the
 * thirty vertices they are drawn from. The two buffers are one [2][30] array:
 * blurDraw picks one with unk570 * 0x1E0, and blurClear fills both
 * the same way spelled either way. The first vertex array sits at 0x1B0, four
 * bytes past the end of the cross-sections, by the Vtx union's alignment.
 * worldobj.c draws them; player.c allocates two for the player
 * (jalloc(0x578, 1, "Blur")) and names only the links.
 * NOT RECONCILED with Blur below: landload.c allocates a platform's as
 * 0x580 bytes and writes an f32 at 0x578, while the list head's count is at
 * +0x578 (0x802AAF58), so the node type stops where the head's does. */
struct BlurTrail {
    /* 0x000 */ struct BlurTrail *prev;
    /* 0x004 */ struct BlurTrail *next;
    /* 0x008 */ BlurSeg segs[15];
    /* 0x1B0 */ Vtx vtx[2][30];
    /* 0x570 */ u8 vtxBuf;
    /* 0x571 */ u8 alphaA;
    /* 0x572 */ u8 alphaB;
    /* 0x573 */ u8 fadeA;
    /* 0x574 */ u8 fadeB;
    /* 0x575 */ u8 head;
    /* 0x576 */ u8 tail;
    /* 0x577 */ u8 idleFrames;
}; /* 0x578 */

/* The trails' registry, 0x802AA9E0 (worldobj.c). */
struct BlurList {
    /* 0x000 */ BlurTrail sentinel;
    /* 0x578 */ s32 count;
};

void tipListInit(void);
void tipAdd(Tip *n);
void tipsUpdate(void);
void buzzerListInit(void);
void buzzersUpdate(void);
void ventListInit(void);
void ventsUpdate(void);
VentNode *ventFindNext(VentNode *n, s32 id);
AmbSnd *ambSndFindNext(AmbSnd *n, s32 id);
BuzzerNode *buzzerFindNext(BuzzerNode *n, s32 id);
void quakeStart(s16 frames, s16 ampEnd, s16 ampStart, s16 cycles, s32 flags);
void quakeStartAt(Vec3f *pos, s16 frames, f32 near, f32 far, s16 cycles, s32 flags);
void quakeUpdate(void);
void blastAt(Vec3f *pos, f32 hitRange, f32 pushRange, Nme *skip, f32 maxSpeed, f32 force);
/* ventAdd, ventUpdate and buzzerAdd (called by landload.c only) and blurAdd,
 * blurStart and blurAddSeg (landload.c, platform.c, player.c) are not
 * declared here: their callers declare them with their own views of the
 * records (landload.c's Vent and Buzzer, the 0x580-byte Blur, void *). */
void blurListInit(void);
void blurRemove(BlurTrail *n);
void blursDraw(void);
void blursUpdate(void);
void weatherUpdate(void);
void weatherSet(s16 kind, s16 rate, s16 perBatch, u8 alphaLarge, u8 alphaMedium, u8 alphaSmall, s8 velX, s8 velY, u8 life, s16 timer);
void colourPuffSpawn(Vec3f *pos, Vec3f *vel, f32 scale);

extern u8 gTipOpen;

/* The screen shake src/game/worldobj.c runs (its Quake); unk00 is the
 * countdown, nonzero while one is running. (nmeai.c)
 *
 * The screen-shake state at 0x802AA708 (src/game/worldobj.c's Quake);
 * unk00 is non-zero while one is running. (nmetype.c) */
extern s16 gTipHint;

extern Quake gQuake;

/* The hint panel: gTipPicSpr, gTipPaneSpr and gTipPromptSpr. */
extern ScreenSpr gTipPicSpr;

extern s32 gBuzzerPhase;

/* The two pictures of the hint-giver (mrtip.bmp, mrtip2.bmp; loadLevel
 * binds them), which worldobj.c and landload.c set as its sprite's
 * frame. */
extern Texture *gTipSprites[2];

extern BuzzerList gBuzzerList;
extern ScreenSpr gTipPaneSpr;
extern ScreenSpr gTipPromptSpr;
extern TipList gTipList;
/* Four bytes nothing references, between the TipList and the hint table
 * (worldobj.c defines them as an unknown; see its note). */
extern u8 D_802AA9D4[4];

/* The hint table in use, one of the three by language (tipListInit). */
extern TipLine *gTipLines;

extern BlurList gBlurList;
extern VentList gVentList;
extern Weather gWeather;

#endif /* WORLDOBJ_H */
