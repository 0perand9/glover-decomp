#ifndef WIND_H
#define WIND_H

/*
 * src/game/wind.c (world): windAdd/windUpdate/windListInit ("Wind")
 */

#include "types.h"
#include "maths.h"

/* A wind volume, "Wind" to its allocator (jalloc(0x3C, 1, "Wind") in
 * landload.c's loader), and a node of wind.c's registry at
 * 0x80299210 (WindList). The links are at +0x34/+0x38 rather than at the
 * head, which is why the list's sentinel has to be the whole record: the
 * list code dereferences (Wind *)&list, 0x34 bytes below the head pointer
 * (the "-0x3C" in windListInit and windAdd). Four views: wind.c's
 * Node (the text), puzzle.c's Node, landload.c's Wind (the
 * loader; it only takes members' addresses, so its f32 at +0x24 and +0x30
 * do not decide them: wind.c compares +0x24 with 1 as an integer),
 * game.c's NodeF (which walks +0x34; `prev` here). */
struct Wind {
    /* 0x00 */ f32   corner[3];
    /* 0x0C */ f32   size[3];
    /* 0x18 */ Vec3f dir;
    /* 0x24 */ s32   on;
    /* 0x28 */ f32   strength;
    /* 0x2C */ f32   falloff;
    /* 0x30 */ s32   id;
    /* 0x34 */ struct Wind *prev;
    /* 0x38 */ struct Wind *next;
}; /* 0x3C */

/* The wind registry at 0x80299210; the count is a member: as a member its
 * address is a related value of the sentinel's, which is what lets cse form
 * the sentinel pointer as "&count - 0x3C" (the negative addiu at 0x8018A9DC
 * and 0x8018AA20). */
struct WindList {
    /* 0x00 */ Wind sentinel;
    /* 0x3C */ s32  count;
};

/* PlatFan: one definition for 3 files (8018A9D0, 80182090, 8018E660). The text is src/game/wind.c's. */
struct PlatFan {
    /* 0x00 */ Vec3f dir;
    /* 0x0C */ s16   on;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   strength;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
}; /* 0x20 */

void windListInit(void);
void windAdd(Wind *n);
void platFanUpdate(Plat *o);
void windUpdate(void);
Wind *windFindNext(Wind *n, s32 id);

/* The wind list (wind.c defines it). */
extern WindList gWindList;

#endif /* WIND_H */
