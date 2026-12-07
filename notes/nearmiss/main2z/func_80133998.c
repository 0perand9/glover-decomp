#include "notes/nearmiss/main2z/anim.h"

void func_80133B9C(Actor *actor);

void func_80133998(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed) {
    ActAnim *anim = actor->unkDC;
    AnimSeg *s;
    f32 rate;

    if (anim == NULL || anim->unk48 == NULL) {
        return;
    }
    if (anim->unk02 == seg && queue == 0 && anim->unk04 == 0) {
        if ((speed == 0.0f && anim->unk0C == anim->unk48[seg].unk04) || speed == anim->unk0C) {
            anim->unk08 = loop;
            return;
        }
    }
    if (seg > anim->unk00) {
        seg = 0;
    }
    if (speed == 0.0f) {
        rate = actor->unkDC->unk48[seg].unk04;
    } else {
        rate = speed;
    }
    if (queue == 0) {
        anim->unk02 = seg;
        anim->unk08 = loop;
        anim->unk0C = rate;
        anim->unk04 = 0;
        s = &anim->unk48[anim->unk02];
        anim->unk4C = s->unk00;
        func_80133B9C(actor);
        if (rate < 0.0f) {
            anim->unk4C = s->unk02;
        }
    } else if (anim->unk02 == -1) {
        anim->unk02 = seg;
        anim->unk08 = loop;
        anim->unk0C = rate;
    } else if (anim->unk44 != 5) {
        anim->unk10[anim->unk44] = seg;
        anim->unk1C[anim->unk44] = loop;
        anim->unk30[anim->unk44] = rate;
        anim->unk44++;
    }
}
