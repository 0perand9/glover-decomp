#include "common.h"

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

typedef struct Tile {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
} Tile;

typedef struct Src {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
    /* 0x10 */ u8  pad10[8];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Src;

typedef struct Sprite {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 width;
    /* 0x06 */ s16 height;
    /* 0x08 */ u8  pad08[0x20];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 dlSize;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8  unk30;
    /* 0x31 */ u8  unk31;
    /* 0x32 */ u8  pad32[2];
    /* 0x34 */ Tile *rects;
    /* 0x38 */ u8  pad38[4];
    /* 0x3C */ Gfx *dl;
    /* 0x40 */ u8  pad40[4];
} Sprite; /* 0x44 */

typedef struct Anim {
    /* 0x00 */ Src **frames;
    /* 0x04 */ s16 count;
} Anim;

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ Src *unk08;
    /* 0x0C */ f32 x;
    /* 0x10 */ f32 y;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 frame;
    /* 0x18 */ s32 sx;
    /* 0x1C */ s32 sy;
    /* 0x20 */ u8  unk20;
    /* 0x21 */ u8  unk21;
    /* 0x22 */ u8  unk22;
    /* 0x23 */ u8  unk23;
    /* 0x24 */ Tile *unk24;
    /* 0x28 */ Sprite sprite;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ Anim *anim;
} ObjB; /* 0x74 */

typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
    /* 0x78 */ Gfx *dl;
} ListB;

extern ListB D_8028D9C0;
extern u8 D_801EC7F4;
extern u8 D_80289218[];
extern u8 D_8028D718[];
extern Gfx *D_80202240;

extern void func_8014A760(ObjB *);
extern void func_801CD3C0(Gfx **);
extern void func_801CC0E8(Sprite *, s32, s32);
extern void func_801CC010(Sprite *, s32, s32, s32, s32);
extern void func_801CC050(Sprite *, f32, f32);
extern Gfx *func_801CD578(Sprite *);
extern void func_801CE22C(Gfx **);

void func_8014B110(ObjB *obj) {
    Sprite *sp = &obj->sprite;
    Gfx *gfx;
    Gfx *g;
    Src *img;

    if (D_801EC7F4) {
        if ((u32)D_80289218 < (u32)D_8028D9C0.dl) {
            return;
        }
    } else {
        if ((u32)D_8028D718 < (u32)D_8028D9C0.dl) {
            return;
        }
    }
    if (obj->sx == 0) {
        return;
    }
    if (obj->sy == 0) {
        return;
    }
    if (obj->anim != 0) {
        if (obj->sprite.unk28 >= 2) {
            obj->unk08 = obj->anim->frames[obj->frame];
            func_8014A760(obj);
        } else {
            obj->sprite.rects->unk08 = obj->anim->frames[obj->frame]->unk1C;
        }
        obj->frame++;
        if (obj->frame >= obj->anim->count) {
            obj->frame = 0;
        }
    }

    gfx = D_80202240;
    func_801CD3C0(&gfx);
    sp->dl = D_8028D9C0.dl;
    img = obj->unk08;
    func_801CC0E8(sp,
                  (s32)(obj->x - img->unk0C / 2.0f * (obj->sx / 1024.0f)),
                  (s32)(obj->y - img->unk0E / 2.0f * (obj->sy / 1024.0f)));
    func_801CC010(sp, obj->unk20, obj->unk21, obj->unk22, obj->unk23);
    func_801CC050(sp, obj->sx / 1024.0f, obj->sy / 1024.0f);
    g = gfx++;
    g->w0 = 0x06000000;
    g->w1 = (u32)func_801CD578(sp);
    D_8028D9C0.dl = sp->dl;
    func_801CE22C(&gfx);
    D_80202240 = gfx - 1;
}
