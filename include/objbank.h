#ifndef OBJBANK_H
#define OBJBANK_H

/*
 * src/game/objbank.c (render): objBankLoad ("ObjBank", "Loaded object bank
 * %s"), objFind, objReloc, loadLandscape ("LandData"),
 * stopDrawing/startDrawing
 */

#include "types.h"

/* Unk80150EA4Obj: one definition for 4 files (8010E0D0, 8011C7F0, 8014F400, 80150110). The text is src/game/objbank.c's. */
typedef struct {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    s32 unk44;
    s32 unk48;
} Unk80150EA4Obj;

/* DmaWord: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
typedef union { u32 v; u64 align; } DmaWord;

/* RGBA: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
typedef struct { u8 r, g, b, a; } RGBA;

/* S1: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
struct S1 {
    s16 unk00;
    s16 unk02;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 *unk20;
};

/* S3: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
struct S3 {
    s8  pad00[0x1C];
    s32 unk1C;
    s32 unk20;
};

/* Unk80151EC0: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
typedef struct {
    s16 unk00;
    s16 nVerts;
    Vec3f *verts;
} Unk80151EC0;

/* Unk80152220: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
struct Unk80152220 {
    s32 unk00;
    s8 pad04[0x30];
    struct Unk80152220 *child;
    struct Unk80152220 *next;
};

/* One triangle of a mesh: three vertex indices (6 bytes). Five files: three
 * had it as `s16 v[3]`, texbank.c and objbank.c as three named
 * s16 (which their EMIT macros name through an argument, now `v[0]`..`v[2]`;
 * byte-identical). A struct and not a flat s16 array: in draw.c's
 * deform loop the outer giv advances by 6 bytes, and the struct is what
 * orders the two halves of the element address as the ROM has them; and in
 * platform.c's platBuildPlanes an array-of-arrays row expands the row-base
 * load ahead of the column shift where the ROM has the shift first (147/152
 * with `s16 (*)[3]`). */
struct Tri {
    /* 0x00 */ s16 v[3];
}; /* 0x6 */

/* The object banks, five records at 0x8028F828 (gObjBanks[5]). Each is a
 * bank objBankLoad loads into one allocation ("ObjBank"), whose start is a
 * zero-terminated table of (key, object) pairs; objFind looks an
 * object up by key. The records start at 0x8028F828, not 0x8028F82C:
 * objFind (unoptimized) loads +0x00 of each 16-byte record. Two
 * files had the table as Bank at 0x8028F828, four as Unk8028F82C four bytes
 * in; both spellings are byte-identical. */
struct ObjBankEntry {
    /* 0x00 */ s32      id;      /* the key */
    /* 0x04 */ ActSkel *obj;
};

struct ObjBank {
    /* 0x00 */ s32           unk00;
    /* 0x04 */ s32           data; /* the allocation, 0 when the slot is free */
    /* 0x08 */ s32           count; /* the number of objects */
    /* 0x0C */ ObjBankEntry *entries; /* the table at the start of the allocation */
};

s32 objReloc(s32 arg0, s32 arg1);
void objBankLoad(s32 arg0);
void objFind(ActSkel **out, s32 key, u8 *name, s32 verbose);
void objFindNode(void * *out, s32 arg1);
s32 loadLandscape(s32 count);
s32 loadRecord(s32 count);
void stopDrawing(s32 arg0);
void startDrawing(s32 arg0);

extern u8 D_801EC879;
extern s32 gOftcCount;
extern ObjBank gObjBanks[5];

#endif /* OBJBANK_H */
