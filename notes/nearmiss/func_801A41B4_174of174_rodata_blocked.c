/* func_801A41B4 -- 174/174 words BYTE-EXACT in .text (standalone try_match
 * FULL MATCH, modulo relocs), but CANNOT be landed by make verify without
 * carving this TU's rodata run 43.
 *
 * REMAINING DIFF: none in .text. The block is the rodata.
 *
 * WHY BLOCKED: the eight 16-bit field scalings split signed/unsigned. The four
 * UNSIGNED ones (u16 at 0x118/0x11A/0x150/0x152) make gcc 2.7 emit its inline
 * float->unsigned (fixunssfsi) expansion, which COMPILER-POOLS a 2^31 constant
 * (0x4F000000) once per conversion -- four entries, at D_8010AF00, D_8010AF04,
 * D_8010AF08, D_8010AF0C. Those four words physically live in this TU's rodata
 * run 43 (ROM 0xB830..0xC0E0 / vram 0x8010A830..0x8010B0E0), which glover.yaml
 * links VERBATIM as the standalone "rodata" subsegment main_rdata2c2r43 (it is
 * deliberately NOT carved as ".rodata, code_8019A990").
 *
 * Every function in this TU that is already matched references run-43 literals
 * as hand-named EXTERNS (D_8010A8D0 etc.), so cc1 emits NO compiler .rodata
 * for them and the verbatim blob supplies the bytes. func_801A41B4 is the
 * first function whose constants cc1 generates INTERNALLY (a conversion
 * constant has no source symbol to point an extern at), so compiling it adds 4
 * .rodata words to code_8019A990.c.o. With run 43 still verbatim, those 4 words
 * are duplicated and shift the whole image.
 *
 * WHAT WOULD UNBLOCK IT: carve run 43 as ".rodata, code_8019A990" so the
 * compiler pool REPLACES the verbatim blob. That only reconstructs run 43
 * byte-for-byte when EVERY function referencing run-43 literals is in C and
 * emits its pooled constants in ROM order -- i.e. the whole TU is decompiled.
 * At that point func_801A41B4 lands with zero text change.
 *
 * WHAT WAS RULED OUT: declaring D_8010AF00.. as externs does not help -- cc1
 * ignores them and pools its own copy for the conversion. The constant is
 * 0x4F000000 (low 16 bits zero) but gcc 2.7's fixunssfsi still POOLS it rather
 * than lui-materialising, confirmed by the ROM loading it via lwc1 from
 * D_8010AF00 rather than lui/mtc1.
 *
 * Effect is this TU's partial view of the circular-list node "Obj" defined in
 * src/code_801A8E30.c (prev/next at 0x0/0x4, Body at 0x8); flat vs nested
 * spelling is codegen-identical (same absolute offsets).
 */
#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;

typedef struct Effect {
    /* 0x000 */ u8  pad000[0x3C];
    /* 0x03C */ Vec3 pos;
    /* 0x048 */ u8  pad048[0x18];
    /* 0x060 */ Vec3 vel;
    /* 0x06C */ u8  pad06C[0x98];
    /* 0x104 */ s16 unk104;
    /* 0x106 */ s16 unk106;
    /* 0x108 */ u8  pad108[0x10];
    /* 0x118 */ u16 unk118;
    /* 0x11A */ u16 unk11A;
    /* 0x11C */ u8  pad11C[0x20];
    /* 0x13C */ s16 unk13C;
    /* 0x13E */ s16 unk13E;
    /* 0x140 */ u8  pad140[0x10];
    /* 0x150 */ u16 unk150;
    /* 0x152 */ u16 unk152;
} Effect;

extern Effect *func_801AA5BC(s16 arg0);
extern s32  func_80147000(s16 arg0);
extern void func_801A96A8(Effect *o, s32 arg1, s32 arg2);
extern void func_801A8E54(Effect *o);

void func_801A41B4(Vec3 *arg0, Vec3 *arg1, s16 arg2, f32 arg3, f32 arg4) {
    Effect *e = func_801AA5BC(arg2);

    e->pos = *arg0;
    e->pos.x = e->pos.x + (f32)(func_80147000(0x15) - 0xA);
    e->pos.z = e->pos.z + (f32)(func_80147000(0x15) - 0xA);
    e->pos.y = e->pos.y + (f32)(func_80147000(0x15) - 0xA);
    e->vel = *arg1;
    func_801A96A8(e, 0, 0);
    e->unk118 = e->unk118 * arg3;
    e->unk150 = e->unk150 * arg3;
    e->unk11A = e->unk11A * arg4;
    e->unk152 = e->unk152 * arg4;
    e->unk104 = e->unk104 * arg3;
    e->unk106 = e->unk106 * arg3;
    e->unk13C = e->unk13C * arg3;
    e->unk13E = e->unk13E * arg3;
    func_801A8E54(e);
}
