#ifndef OBJBANK_H
#define OBJBANK_H

/*
 * src/game/objbank.c (render): object banks ("ObjBank"), objFind, the level
 * and record loaders, stopDrawing/startDrawing.
 */

#include "types.h"

#define OBJ_BANK_SLOTS 5 /* object banks loaded at once (gObjBanks) */

/* objBankLoad's bank numbers: the names its case labels print into the
 * "Loaded object bank %s" message ("ASSAULT COURSE" and "TITLE_BANK" as
 * spelled there). The gaps have no case: objBankLoad stops on them. */
enum ObjBankId {
    OBJ_BANK_SYSTEM             = 0,
    OBJ_BANK_GENERIC            = 1,
    OBJ_BANK_HUB_PART1          = 2,
    OBJ_BANK_HUB_PART2          = 3,
    OBJ_BANK_HUB_PART3          = 4,
    OBJ_BANK_HUB_PART4          = 5,
    OBJ_BANK_HUB_PART5          = 6,
    OBJ_BANK_HUB_PART6          = 7,
    OBJ_BANK_HUB_PART7          = 8,
    OBJ_BANK_HUB_PART8          = 9,
    OBJ_BANK_CAVE               = 10,
    OBJ_BANK_ASSAULT_COURSE     = 11,
    OBJ_BANK_ATLANTIS_SHARED    = 12,
    OBJ_BANK_ATLANTIS_L1        = 13,
    OBJ_BANK_ATLANTIS_L2        = 14,
    OBJ_BANK_ATLANTIS_L3A       = 15,
    OBJ_BANK_ATLANTIS_BOSS      = 17,
    OBJ_BANK_ATLANTIS_BONUS     = 18,
    OBJ_BANK_CARNIVAL_SHARED    = 19,
    OBJ_BANK_CARNIVAL_L1        = 20,
    OBJ_BANK_CARNIVAL_L2A       = 21,
    OBJ_BANK_CARNIVAL_L3A       = 23,
    OBJ_BANK_CARNIVAL_BOSS      = 25,
    OBJ_BANK_CARNIVAL_BONUS     = 26,
    OBJ_BANK_OOTW_SHARED        = 27,
    OBJ_BANK_OOTW_L2A           = 29,
    OBJ_BANK_OOTW_L2B           = 30,
    OBJ_BANK_OOTW_L3            = 31,
    OBJ_BANK_OOTW_BOSS1         = 33,
    OBJ_BANK_OOTW_BONUS         = 35,
    OBJ_BANK_PIRATES_SHARED     = 38,
    OBJ_BANK_PIRATES_L1         = 39,
    OBJ_BANK_PIRATES_L2A        = 40,
    OBJ_BANK_PIRATES_L3B        = 43,
    OBJ_BANK_PIRATES_BOSS       = 44,
    OBJ_BANK_PIRATES_BONUS      = 45,
    OBJ_BANK_PREHISTORIC_SHARED = 46,
    OBJ_BANK_PREHISTORIC_L1A    = 47,
    OBJ_BANK_PREHISTORIC_L2A    = 49,
    OBJ_BANK_PREHISTORIC_L3B    = 52,
    OBJ_BANK_PREHISTORIC_BOSS   = 53,
    OBJ_BANK_PREHISTORIC_BONUS  = 54,
    OBJ_BANK_FORTRESS_SHARED    = 55,
    OBJ_BANK_FORTRESS_L1A       = 56,
    OBJ_BANK_FORTRESS_L2A       = 58,
    OBJ_BANK_FORTRESS_L3B       = 61,
    OBJ_BANK_FORTRESS_BOSS      = 62,
    OBJ_BANK_FORTRESS_BONUS     = 63,
    OBJ_BANK_HUB_SHARED         = 64,
    OBJ_BANK_INTRO              = 65,
    OBJ_BANK_OUTRO              = 66,
    OBJ_BANK_WAYROOM            = 67,
    OBJ_BANK_PRESENTATION       = 68,
    OBJ_BANK_FLYTHRU            = 69,
    OBJ_BANK_TITLE              = 70,
    OBJ_BANK_TWEEN              = 71
};

/* Unk80150EA4Obj: one definition for 4 files (8010E0D0, 8011C7F0, 8014F400, 80150110). The text is src/game/objbank.c's. */
typedef struct {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 root;
    s32 unk10;
    s32 unk14;
    s32 anim;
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
    s32 segs;
} Unk80150EA4Obj;

/* DmaWord: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
typedef union { u32 v; u64 align; } DmaWord;

/* RGBA: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
typedef struct { u8 r, g, b, a; } RGBA;

/* S1: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
struct S1 {
    s16 count;
    s16 numVerts;
    s32 verts;
    s32 tris;
    s32 colours;
    s32 uvs;
    s32 uvsSaved;
    s32 colours2;
    s32 unk1C;
    s32 *textures;
};

/* S3: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
struct S3 {
    s8  pad00[0x1C];
    s32 pixels;
    s32 palette;
};

/* Unk80151EC0: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
typedef struct {
    s16 unk00;
    s16 nVerts;
    Vec3f *verts;
} Unk80151EC0;

/* Unk80152220: one definition for 2 files (8014F400, 80150110). The text is src/game/objbank.c's. */
struct Unk80152220 {
    s32 key;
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
    /* 0x04 */ void         *data; /* the allocation, NULL when the slot is free */
    /* 0x08 */ s32           count; /* the number of objects */
    /* 0x0C */ ObjBankEntry *entries; /* the table at the start of the allocation */
};

void objBankLoad(s32 bank);
void objFind(ActSkel **out, s32 key, u8 *name, s32 verbose);
u8 *loadLandscape(s32 count);
u8 *loadRecord(s32 count);
void stopDrawing(s32 requester);
void startDrawing(s32 requester);

extern u8 D_801EC879;
extern s32 gOftcCount;
extern ObjBank gObjBanks[OBJ_BANK_SLOTS];

#endif /* OBJBANK_H */
