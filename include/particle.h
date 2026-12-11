#ifndef PARTICLE_H
#define PARTICLE_H

/*
 * src/game/particle.c (render): the particle pool. Where each member was
 * found: notes/matching/particle.md.
 */

#include "types.h"
#include "actor.h"
#include "screen.h"

#define PCL_MAX       120 /* particles in the pool (gPcls) */
#define PCL_TEX_COUNT 38  /* particle textures (gPclTex) */

/* The particle kinds (gPclKinds, gPclSprites), named after the texture
 * their sprite animates from, or what the code does with them. */
enum PclKindId {
    PCL_SMOKE,      /* 0: "smoke" */
    PCL_SMK,        /* 1: "smk" */
    PCL_PLAT,       /* 2: "plat" */
    PCL_AI_SPL,     /* 3: "ai_spl" */
    PCL_BURSTER,    /* 4: no sprite; shrinks, then bursts into smoke */
    PCL_BSTAR,      /* 5: "bstar" */
    PCL_GLOW,       /* 6: "glow" */
    PCL_NEWISP,     /* 7: "newisp" */
    PCL_PHOTON,     /* 8: "photon" */
    PCL_SFAIR,      /* 9: "sfair" */
    PCL_FARDUS,     /* 10: "fardus" */
    PCL_FARDUS4,    /* 11: the four-frame "fardus" */
    PCL_SFAIR2,     /* 12: "sfair" */
    PCL_TRAJ,       /* 13: "traj", sheds PCL_TRAIL every frame */
    PCL_POPA,       /* 14: "popa" */
    PCL_POPB,       /* 15: "popb" */
    PCL_P,          /* 16: "p" */
    PCL_SPLAT,      /* 17: "splat" */
    PCL_HEART,      /* 18: "heart" */
    PCL_STAR,       /* 19: "star" */
    PCL_BUBBLE,     /* 20: "bubble", pulses and wanders */
    PCL_PUFF,       /* 21: "puff" */
    PCL_TRAIL,      /* 22: "traj" */
    PCL_SCORE,      /* 23: "score"; pclSpawn(PCL_SCORE + n) shows frame n */
    PCL_KIND_COUNT,
    PCL_NONE = PCL_KIND_COUNT /* PclKind.next: no successor */
};

/* A particle, what pclSpawn returns: an actor, four bytes and a sprite. */
struct Pcl {
    /* 0x000 */ Actor act;
    /* 0x0E4 */ u8    inUse;
    /* 0x0E5 */ u8    kind;        /* PclKindId */
    /* 0x0E6 */ s16   life;
    /* 0x0E8 */ Spr   spr;
}; /* 0x120 */

void pclInit(void);
Pcl *pclSpawn(s32 kind, Vec3f *pos, Vec3f *vel, Spr *after, Pcl *reuse);
void pclRetire(Pcl *p);
void pclUpdateAll(void);
void pclRingScaled(Vec3f *pos, s32 n, f32 y, f32 scale);
void pclRing(Vec3f *pos, s32 n, f32 y);
void pclRingRandom(Vec3f *pos, s32 n, f32 y);
void colourPuffRing(Vec3f *pos);
void pclBurst(Vec3f *pos, s32 n, s16 kind);
void pclRing5(Vec3f *pos, f32 y);

extern ActBeh gPclBeh[PCL_MAX];
extern Pcl gPcls[PCL_MAX];

#endif /* PARTICLE_H */
