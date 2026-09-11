#include "common.h"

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

typedef struct Slot {
    /* 0x00 */ struct Slot *unk00;
    /* 0x04 */ struct Slot *unk04;
    /* 0x08 */ Src *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20[3];
    /* 0x23 */ u8  unk23;
    /* 0x24 */ u8  unk24[0x48];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8  pad70[4];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ f32 unk78;
    /* 0x7C */ u8  pad7C[4];
    /* 0x80 */ s16 unk80;
    /* 0x82 */ s16 unk82;
    /* 0x84 */ s16 unk84;
    /* 0x86 */ s16 unk86;
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ u8  unk8C;
    /* 0x8D */ u8  unk8D;
    /* 0x8E */ u8  unk8E;
    /* 0x8F */ u8  unk8F;
} Slot; /* 0x90 */

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ u8 pad08[0x6C];
} ObjB; /* 0x74 */

typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
} ListB;

extern Slot  D_8028DCD0[];
extern ListB D_8028D9C0;
extern Src  *D_8028D8CC;
extern Src  *D_80289394;
extern Src  *D_8028D7D8;
extern Src  *D_8028D8D0;
extern Src  *D_8028D8D4;
extern Src  *D_8028F3C8;
extern u8    D_8025D578[];
extern char  D_8010646C[];

extern s32  func_80147000(s16 arg0);
extern void func_80139D70(s32 arg0);
extern void func_80139D94(char *arg0);
extern s32  func_801D2150(void *buf, void *fmt, ...);
extern void func_8014A5C0(ObjB *arg0);

Slot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force) {
    Slot *p;
    Slot *q;
    s32 i;

    for (i = 0; i < 40; i++) {
        if (D_8028DCD0[i].unk88 == 0) {
            break;
        }
    }
    if (i == 39) {
        if (force == 0) {
            return NULL;
        }
        i = kind;
    }
    p = &D_8028DCD0[i];
    p->unk18 = p->unk1C = 0x400;
    if (kind == 0 || kind == 6) {
        p->unk84 = 0x400;
        p->unk86 = 0x2000;
        p->unk80 = 0xFF;
        p->unk8E = 0xF;
        p->unk8A = 0x14;
        p->unk82 = 0;
        p->unk8D = 5;
        if (kind == 0) {
            p->unk8D = 7;
        } else {
            p->unk8D = 0x15;
        }
        p->unk08 = D_8028D8CC;
    } else if (kind == 1) {
        p->unk8E = 0xF;
        p->unk8D = 7;
        p->unk84 = 0x400;
        p->unk86 = 0xBB8;
        p->unk80 = 0xFF;
        p->unk82 = 0;
        p->unk8A = 0x3C;
        p->unk08 = D_80289394;
    } else if (kind == 2) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = D_8028D7D8;
    } else if (kind == 3) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = D_8028D8D0;
    } else if (kind == 4 || kind == 5) {
        p->unk8E = 0;
        p->unk8D = 8;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0xFF;
        p->unk82 = 0xFF;
        p->unk8A = 2;
        p->unk08 = D_8028D8D4;
        if (kind == 5) {
            p->unk08 = D_8028F3C8;
        }
    } else {
        func_80139D94("SCREEN DEBRIS");
    }
    func_8014A5C0((ObjB *)p);
    p->unk88 = 1;
    p->unk0C = x;
    p->unk10 = y;
    p->unk14 = 0;
    p->unk74 = arg2;
    p->unk78 = arg3;
    p->unk8C = 0;
    p->unk8F = func_80147000(50);
    if (p->unk00 == NULL) {
        q = (Slot *)D_8028D9C0.head.next;
        while (q != (Slot *)&D_8028D9C0) {
            if (q == NULL) {
                func_80139D70(func_801D2150(D_8025D578, D_8010646C));
            }
            if (q->unk14 < p->unk14) {
                break;
            }
            q = q->unk00;
        }
        p->unk00 = q;
        p->unk04 = q->unk04;
        q->unk04->unk00 = p;
        q->unk04 = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    p->unk6C = 0;
    return p;
}
