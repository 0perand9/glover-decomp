#ifndef SHADOW_H
#define SHADOW_H

/*
 * src/game/shadow.c (render): footprints ("Footprint") and shadows. Where
 * each member was found: notes/matching/shadow.md.
 */

#include "types.h"
#include "PR/gbi.h"
#include "draw.h"
#include "maths.h"

#define FOOTPRINT_MAX 40 /* footprintLink retires one beyond this many */

/* Footprint.flags */
#define FOOTPRINT_RECYCLE  0x02 /* footprintLink may retire it when the list is full */
#define FOOTPRINT_FAINT    0x04 /* alpha 80 rather than 250 */
#define FOOTPRINT_FADE_OUT 0x08 /* at the end of its life it fades rather than goes */
#define FOOTPRINT_FADE_IN  0x10 /* starts transparent */
#define FOOTPRINT_QUAD     0x20 /* both triangles drawn */

/* ---- the footprint record -------------------------------------------------- */

/* A textured quad lying on a surface: footprints, platform shadows, blast
 * and ripple rings. jalloc(0x90, 1, "Footprint"); footprintInit fills one
 * in and footprintLink links it into gFootprints. */
struct Footprint {
    /* 0x00 */ struct Footprint *prev;
    /* 0x04 */ struct Footprint *next;
    /* 0x08 */ struct Texture *tex; /* its picture */
    /* 0x0C */ struct Plat *plat; /* the platform it rides, or NULL */
    /* 0x10 */ Vec3f *normalRef; /* on a platform: the normal it follows */
    /* 0x14 */ Vec3f  pos; /* relative to the platform when it rides one */
    /* 0x20 */ Vec3f  normal;
    /* 0x2C */ u8     r;
    /* 0x2D */ u8     g;
    /* 0x2E */ u8     b;
    /* 0x2F */ u8     alpha;
    /* 0x30 */ u8     alphaTo;
    /* 0x31 */ u8     flags; /* FOOTPRINT_* */
    /* 0x32 */ u8     pad32[2];
    /* 0x34 */ f32    sizeRate; /* the fraction of the way to sizeTo a frame */
    /* 0x38 */ f32    size;
    /* 0x3C */ f32    sizeTo;
    /* 0x40 */ s16    life; /* frames left */
    /* 0x42 */ s16    age; /* frames lived */
    /* 0x44 */ u8     pad44[4];
    /* 0x48 */ Vtx_t   vtx[4]; /* the quad it is drawn with */
    /* 0x88 */ s16    texExtent; /* the picture's extent in s and t (10.5) */
    /* 0x8A */ u8     alphaStep;
    /* 0x8B */ u8     freeDelay; /* frames to footprintReap's free, once retired */
    /* 0x8C */ u8     pad8C[4];
}; /* 0x90 */

/* The list of footprints: a sentinel, then the number linked (one object:
 * notes/matching/shadow.md). */
struct FootprintList {
    /* 0x00 */ Footprint sentinel;
    /* 0x90 */ s32  count;
}; /* 0x94 */

void footprintListInit(void);
s32 footprintInit(Footprint *fp, Vec3f *pos, Vec3f *normal, f32 size, f32 life, Texture *tex, s32 flags, s32 texExtent);
void footprintLink(Footprint *fp);
void footprintFree(Footprint *fp);
void footprintReap(void);
void footprintStep(s16 side);
void footprintsDraw(void);
void platShadowsCreate(void);
void drawSetTranslucent(u8 alpha);
void shadowsDraw(void);
void shadowsProbe(void);
void drawResetState(void);

extern ShadQuad gShadQuad;

/* The footprints (Footprint), shadow.c's list. */
extern FootprintList gFootprints;

#endif /* SHADOW_H */
