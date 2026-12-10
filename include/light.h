#ifndef LIGHT_H
#define LIGHT_H

/*
 * src/game/light.c (render): the lighting sets ("Light") and the ribbons.
 */

#include "types.h"
#include "PR/gbi.h"
#include "maths.h"

#define LIGHT_MAX       7   /* lights in gLights' registry (lightAdd) */
#define LIGHT_BUF_SLOTS 100 /* SDK lights lightsEmit can write in a frame */
#define RIBBON_MAX      50  /* queued ribbons (gRibbons) */
#define RIBBON_POINTS   14  /* points of a ribbon's chain, at most 13 segments */

/* A queued ribbon (gRibbons): a jittered strip from pos to dir. Here
 * because light.h declares the table (the .bss rule). */
struct Ribbon {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f dir;
    /* 0x18 */ u8 r;
    /* 0x19 */ u8 g;
    /* 0x1A */ u8 b;
    /* 0x1B */ u8 segs;
    /* 0x1C */ s16 life;
    /* 0x1E */ s16 flags;
    /* 0x20 */ f32 jitter;
    /* 0x24 */ f32 width;
};

/* A light, "Light" to its allocator (jalloc(0x58, 1, "Light") in
 * player.c and landload.c), a node of light.c's two
 * light registries (0x802991A8 and 0x802988C8). Named LightNode because the
 * SDK's lighting type is Light, which light.c also uses. Seven views:
 * light.c's Node (the text), menu.c's and game.c's
 * Node, player.c's and landload.c's Light, water.c's
 * and game.c's NodeU. Two of those call it a scrolling texture: it
 * also carries a uv offset, its per-frame step at +0x44 and its resting value
 * at +0x4C. */
struct LightNode {
    /* 0x00 */ struct LightNode *next;
    /* 0x04 */ struct LightNode *prev;
    /* 0x08 */ u8 id;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ s16 life;
    /* 0x0C */ Vec3f dir;
    /* 0x18 */ f32 spinX;
    /* 0x1C */ f32 spinY;
    /* 0x20 */ Vec3f cur;
    /* 0x2C */ Vec3f tgt;
    /* 0x38 */ f32 rate;
    /* 0x3C */ f32 angle[2];
    /* 0x44 */ f32 angleTo[2];
    /* 0x4C */ f32 angleRest[2];
    /* 0x54 */ f32 turnStep;
}; /* 0x58 */

/* A light registry (light.c): a LightNode sentinel (so (LightNode *)
 * &list is a usable node) and the count. The count is a member: gcc 2.7's
 * alias rule (MEM_IN_STRUCT_P) lets a non-struct scalar load move above
 * stores made through a struct pointer, which reorders the "n->id = count"
 * load in lightAdd and func_80189098; as a member it stays where the ROM
 * has it. */
struct LightList {
    /* 0x00 */ LightNode sentinel;
    /* 0x58 */ s16 count;
    /* 0x5A */ s16 unk5A;
};

/* A lighting set: the ambient light the RSP is handed (lightsEmit passes
 * &gLights as the frame's last gSPLight) and the registry of lights behind
 * it. There are two, at 0x802991A0 and 0x802988C0. One object: game.c
 * reaches the list as `lw 0x8($v1)` off the register holding &gLights
 * (0x8012A1A0). Views: Lights (game.c, landload.c), Group
 * (light.c, debug.c), Ambient (three files), and the list
 * declared on its own at 0x802991A8 / 0x802988C8. */
struct Lights {
    /* 0x00 */ Ambient   a;
    /* 0x08 */ LightList list;
};

void lightsInit(void);
void lightsBInit(void);
void lightAdd(LightNode *n);
void lightFree(LightNode *n);
void lightSet(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void lightsSetAmbient(Lights *t, u8 r, u8 g, u8 b);
void lightsEmit(Actor *a);
void lightsUpdate(void);
void lightTurnBy(Lights *set, s32 id, f32 du, f32 dv);
void ribbonsDraw(void);
void ribbonQueue(Vec3f *pos, Vec3f *dir, u8 r, u8 g, u8 b, u8 segs, u16 life, s16 flags, f32 jitter, f32 width);

extern s32 gLightBufCount;
/* light.c's .bss, in its order: the last actor flags lightsEmit saw, the
 * light slots, the ambient colour, the ribbon texture, the second set,
 * ribbon scratch, the ribbons and the level's lights. */
extern s32 D_80297C30;
extern Light gLightBuf[LIGHT_BUF_SLOTS][2];
extern u8 gAmbientR;
extern u8 gAmbientG;
extern u8 gAmbientB;
extern Texture *gRibbonTex;
extern Lights gLightsB;
extern Vec3f gRibbonPoints[RIBBON_POINTS];
extern Ribbon gRibbons[RIBBON_MAX];
extern Lights gLights;

#endif /* LIGHT_H */
