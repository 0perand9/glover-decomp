#include "notes/nearmiss/main2z/anim.h"

s32 func_80133E24(Actor *actor, f32 frame) {
    if (actor->unkDC->unk4C >= frame && actor->unkDC->unk4C < actor->unkDC->unk0C + frame) {
        return 1;
    }
    return 0;
}
