#include "common.h"

void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 r;
    u8 g;
    u8 b;
    f32 t;

    r = *arg0;
    g = *arg1;
    b = *arg2;

    t = r;
    t = t / ((1.0f - t * (1.0f / 255.0f)) * 0.086 + 1.0);
    if (t > 255.0f) {
        t = 255.0f;
    }
    r = t;

    t = g;
    t = (1.0f - t * (1.0f / 255.0f)) * 0.04 * t + t;
    if (t > 255.0f) {
        t = 255.0f;
    }
    g = t;

    t = b;
    t = t / ((1.0f - t * (1.0f / 255.0f)) * 0.06 + 1.0);
    if (t > 255.0f) {
        t = 255.0f;
    }
    b = t;

    *arg0 = r;
    *arg1 = g;
    *arg2 = b;
}
