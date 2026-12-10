#ifndef COLLIDE_H
#define COLLIDE_H

/*
 * src/game/collide.c (physics):
 * actorCollideWorld/actorCollideActors/actorCollidePoly, poly*; "COLLISION
 * PROB FOUND"
 */

#include "types.h"
#include "actor.h"
#include "maths.h"

/* +0xE0: the actor's collision planes, an array. The ROM names it too:
 * platAddPathPoint (landload.c) allocates `numPolys * 0x78` bytes for it
 * under the tag "Obj_Planes", so one element is 0x78 bytes. Declared by tag
 * like the six above, and for the same reason.
 *
 * ONE RECORD, ONE TAG: it is also what ActShad.unk04 and Player.unk4E4 point
 * at and what ActCol names in its first four words (the planes an actor
 * touches). Until notes/reconcile/RENAMES.md four files completed a second
 * tag, `struct Plane`, for those uses; playerUpdate (player.c)
 * assigns ActShad.unk04 to one, compares it with the ActCol pointers
 * (0x80172EB0) and passes it to playerCheckSlide, and nmetype.c and
 * nme.c had the same ActCol member under the two tags. */
struct ObjPlane;

/* SurfType: one definition for 5 files (80133E60, 80155B90, 8015C350, 80165340, 801AE510). The text is src/game/actor.c's. */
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
