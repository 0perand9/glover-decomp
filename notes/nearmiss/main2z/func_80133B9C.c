#include "notes/nearmiss/main2z/anim.h"

void func_80133B9C(Actor *actor) {
    s32 i;

    actor->unkDC->unk44 = 0;
    for (i = 0; i < 5; i++) {
        actor->unkDC->unk10[i] = -1;
    }
}
