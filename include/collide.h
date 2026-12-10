#ifndef COLLIDE_H
#define COLLIDE_H

/*
 * Collision (src/game/collide.c): the surface materials, the gravity and
 * collision-sphere tables, and the functions that collide actors with the
 * world's triangles and with each other and build those triangles.
 */

#include "types.h"
#include "actor.h"
#include "maths.h"

/* One collision triangle (0x78 bytes: platAddPathPoint allocates numPolys *
 * 0x78 as "Obj_Planes"), what Actor.planes points at and ActCol's contacts
 * name. By tag only: each file completes its own view (owner ruling of
 * 2026-12-10; notes/subsystems/physics.md has the layout). */
struct ObjPlane;

/* One row of gSurfTypes, a surface material's handling. */
struct SurfType {
    /* 0x00 */ f32 slip;
    /* 0x04 */ f32 bounce;
    /* 0x08 */ f32 minSpeedDiv;
    /* 0x0C */ f32 slopeDiv;
    /* 0x10 */ f32 grip;
    /* 0x14 */ f32 breakSpeed;
    /* 0x18 */ f32 unk18;
};

/* ObjPlane.surf, the index into gSurfTypes: the materials that do something
 * besides their row of the table. */
enum SurfKind {
    SURF_WATER         = 5,  /* a bounce splashes (waterSplash), a landing wakes (waterWake); no
                              * footprints (shadow.c) */
    SURF_DEADLY        = 6,  /* ends an ACTOR_FLAG_DIES_ON_DEADLY actor: the ball is destroyed, Glover
                              * playerDamage(0, -1), an enemy nmeKill (actorCollidePoly) */
    SURF_HURT          = 9,  /* Glover, or the ball while he holds it: playerDamage(0, 1) */
    SURF_SNOW          = 10, /* the ball grows on it (ballUpdate) toward the "snow2.bmp" look;
                              * Glover leaves footprints (shadow.c) */
    SURF_SNOW_SLIPPERY = 11, /* the same, with the table's largest slip (7.0) */
    SURF_RIPPLE        = 12  /* a bounce or a landing makes ripples (waterRipples); water.c fades
                              * the alpha of an actor whose planes are of it */
};

void actorConfineToSphere(Actor *actor, Vec3f *centre, f32 radius);
void actorCollideActors(Actor *actor);
f32 polysFromMesh(MdlMesh *mesh, Vec3f *pos, struct ObjPlane *polys, Vec3f *scale, Quat *rot, s32 finish);
void polyDropSharedEdges(s32 count, struct ObjPlane *polys, s32 index);
void actorCollideWorld(Actor *actor);
void polyInit(struct ObjPlane *poly);
void polyUpdate(struct ObjPlane *poly);
void actorPlaceSpheres(Actor *actor);

extern f32 gGravity;
extern u8 gCollideRecordOnly;
extern Vec3f gSphereOffset[];
extern Vec3f gSpherePos[];
extern SurfType gSurfTypes[];

extern ActorList gPlaneActorList;

#endif /* COLLIDE_H */
