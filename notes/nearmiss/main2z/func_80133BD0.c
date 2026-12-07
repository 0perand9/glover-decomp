#include "notes/nearmiss/main2z/anim.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void func_80133BD0(Actor *actor) {
    ActAnim *anim = actor->unkDC;
    AnimSeg *s;
    s32 i;

    if (anim == NULL || anim->unk48 == NULL) {
        return;
    }
    s = &anim->unk48[anim->unk02];
    if (anim->unk02 < 0) {
        return;
    }
    anim->unk04 = 0;
    anim->unk4C += anim->unk0C;
    if ((anim->unk4C > s->unk02 || anim->unk4C < s->unk00) && anim->unk08 == 0) {
        anim->unk4C = MIN(MAX(anim->unk4C, s->unk00), s->unk02);
        anim->unk04 = anim->unk02 + 1;
        if (anim->unk10[0] != -1) {
            anim->unk02 = anim->unk10[0];
            anim->unk08 = anim->unk1C[0];
            anim->unk0C = anim->unk30[0];
            if (anim->unk0C < 0.0f) {
                anim->unk4C = anim->unk48[anim->unk02].unk02;
            } else {
                anim->unk4C = anim->unk48[anim->unk02].unk00;
            }
            for (i = 0; i < 4; i++) {
                anim->unk10[i] = anim->unk10[i + 1];
                anim->unk1C[i] = anim->unk1C[i + 1];
                anim->unk30[i] = anim->unk30[i + 1];
            }
            anim->unk10[4] = -1;
            anim->unk1C[4] = -1;
            anim->unk30[4] = -1.0f;
            if (anim->unk44 > 0) {
                anim->unk44--;
            }
        }
    } else if (anim->unk4C > s->unk02) {
        anim->unk4C = s->unk00;
    } else if (anim->unk4C < s->unk00) {
        anim->unk4C = s->unk02;
    }
}
