#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Object 0x8015C350-0x80162BE0, built -O2 -G0 and assembled at -O1: the
 * actor layer -- list membership, motion, platform carrying, triggers and
 * teardown.  It owns rodata run 27 (ROM 0x81C0..0x8498), so every literal
 * below is written as a literal; the pool is the period assembler's, in
 * li.s/li.d order.  All 36 functions are C.
 *
 * Eight functions here are `__inline` without `static` -- func_8015C350,
 * func_8015C4C8, func_8015CA7C, func_8015CC70, func_80160728, func_80160830,
 * func_801625F0 and func_801626EC.  Each exists out of line at its own address and is also
 * open-coded in a later function of this file, which is what a non-static
 * inline gives; none is open-coded in a function ABOVE its definition
 * (func_80160610 calls func_80160728 for real).
 *
 * The lower seam is the four-byte SN object record at 0x8015C34C (value
 * 0x00001700), which pads the previous object's .text up to the 16-byte
 * boundary at 0x8015C350; it lives in asm/main1c2.s because splat drops a
 * trailing data symbol that falls at the end of a `c` segment.  Two oracles
 * agree on that seam and neither was used to derive the other: run 26's
 * literals [0x80106EC4, 0x801071B4) are referenced only by functions below
 * 0x8015C34C, and run 27's first literal D_801071E4 = stamp + 0x24 exactly,
 * referenced by func_8015C350 -- the first function above the record.
 */

/* The deform mesh a model node points at; only the buffer at +0x14 is touched
 * here (code_801425D0.c's `MdlMesh` has the rest). */

/* One collision sphere of an actor's "ActCol" block, stride 0x24. */

/* The plane an actor rests against: unit normal, then the plane constant. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ u8 pad10[0x64];
    /* 0x74 */ u8 unk74;
} Floor;

/* What a collision surface's unk4C points at: the trigger a touching actor
 * may set off.  unk0C says which kinds of actor it applies to. */
typedef struct StatsTrig {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ s16   unk12;
    /* 0x14 */ Plat *unk14;
} Trig;

typedef struct Surf {
    /* 0x00 */ u8    pad00[0x4C];
    /* 0x4C */ Trig *unk4C;
} Surf;

/* One row of the surface-material table at 0x801ED74C, stride 0x1C. */

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801ED8F0,
 * 0x801EEB6C), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules).
 *
 * OWNER BY POSITION ONLY (owner ruling: acceptable between seam records).
 * The block lies between two runs of linker fill ("ABV1@@Z\0?equ" at
 * 0x801ED8E4, behind src/code_80155B90.c's block, and "char" at 0x801EEB6C,
 * in front of src/code_80162BE0.c's), so it is one object's whole .data, and
 * this is the only object with text between those two. Nothing else says it
 * is this file's: the table is read by eleven other objects, and only the
 * three words behind it are this object's alone.
 *
 * The actor behaviours, one 0x50-byte ActBeh per kind: 59 x 0x50 = 0x1270
 * ends exactly at the next variable. Every address another object reaches in
 * the block is a record or a member at a fixed index; the files that declare
 * one as a global of its own (D_801ED934 / D_801ED938 as views of +0x44 /
 * +0x48, D_801EE1F8.., D_801EE4D0, D_801EE8E4, D_801EEB10, D_801EEB58) link
 * to offsets from this definition (linker_scripts/hardcoded_syms.txt).
 * include/variables.h declares it. */
ActBeh D_801ED8F0[59] = {
    /*  0 */ { 10.0f, 0.5f, 26.0f, 13.0f, 0.1f, 0.99f, 0.94f, 0.95f, 0.8f,
             { 0, 0, 0 }, 0, 1.0f, 1.5f, 0.4f, 0.9f, 0.1f, 10.0f, 0.88f,
             0x60493D, 9.0f, 4.0f },
    /*  1 */ { 14.0f, 0.26455027f, 26.0f, 13.0f, 0.1f, 0.99f, 0.97f, 0.97f, -1.0f,
             { 0, 0, 0 }, 0, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40493D, 14.0f, 4.0f },
    /*  2 */ { 7.0f, 0.75f, 26.0f, 13.0f, 0.1f, 0.99f, 0.9f, 0.95f, 0.99f,
             { 0, 0, 0 }, 0, 1.0f, 1.2f, 0.45f, 1.2f, 0.12f, 8.0f, 0.88f,
             0x60493D, 6.0f, 4.0f },
    /*  3 */ { 10.0f, 0.5f, 36.4f, 18.2f, 0.1f, 0.99f, 0.95f, 0.95f, 0.6f,
             { 0, 0, 0 }, 0, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x404D3D, 6.0f, 4.0f },
    /*  4 */ { 3.0f, 0.5f, 26.0f, 13.0f, 0.1f, 0.99f, 0.7f, 0.9f, 0.7f,
             { 0, 0, 0 }, 0, 1.0f, 1.4f, 0.3f, 0.7f, 0.01f, -30.0f, 0.9f,
             0x60497D, 25.0f, 4.0f },
    /*  5 */ { 12.0f, 0.5f, 26.0f, 13.0f, 0.1f, 0.99f, 0.94f, 0.9f, 0.6f,
             { 0, 0, 0 }, 0, 1.0f, 1.0f, 0.1f, 0.7f, 0.01f, 10.0f, 0.88f,
             0x60493D, 9.0f, 4.0f },
    /*  6 */ { 9.0f, 0.5f, 36.4f, 18.2f, 0.1f, 0.99f, 0.94f, 0.95f, 0.6f,
             { 0, 0, 0 }, 0, 1.0f, 1.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x60493D, 9.0f, 4.0f },
    /*  7 */ { 100.0f, 1.0f, 20.0f, 3.0f, 0.0f, 0.0f, 0.6f, 0.8f, 0.1f,
             { 1, 1, 1 }, 0, 0.08f, 2.5f, 0.3f, 3.0f, 0.01f, -30.0f, 0.95f,
             0x840091C, 17.0f, 4.0f },
    /*  8 */ { 16.0f, 1.2f, 20.0f, 12.0f, 0.0f, 0.0f, 0.92f, 0.95f, 0.8f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x840493D, 12.0f, 4.0f },
    /*  9 */ { 10.0f, 5.0f, 20.0f, 20.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 10.0f, 4.0f },
    /* 10 */ { 100.0f, 1.2f, 30.0f, 18.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46091D, 12.0f, 4.0f },
    /* 11 */ { 1000.0f, 0.8f, 10.0f, 4.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x42081D, 15.0f, 4.0f },
    /* 12 */ { 999999.0f, 0.2f, 20.0f, 4.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x1066090D, 15.0f, 4.0f },
    /* 13 */ { 10000.0f, 0.7f, 20.0f, 4.0f, 0.5f, 0.99f, 0.7f, 0.8f, 0.1f,
             { 1, 1, 1 }, 0, 0.6f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 12.0f, 4.0f },
    /* 14 */ { 200.0f, 5.0f, 20.0f, 4.0f, 0.2f, 0.99f, 0.9f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x42091D, 12.0f, 4.0f },
    /* 15 */ { 10.0f, 1.5f, 20.0f, 3.0f, 0.1f, 0.99f, 0.3f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46081D, 5.0f, 4.0f },
    /* 16 */ { 10.0f, 1.0f, 20.0f, 1.3f, 0.5f, 0.99f, 0.85f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46091D, 14.0f, 4.0f },
    /* 17 */ { 10000.0f, 5.0f, 20.0f, 4.0f, 0.0f, 0.0f, 0.3f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x52080C, 10.0f, 4.0f },
    /* 18 */ { 10.0f, 0.1f, 20.0f, 3.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.05f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400104, 12.0f, 4.0f },
    /* 19 */ { 10.0f, 1.0f, 20.0f, 1.0f, 0.5f, 0.99f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x42091D, 8.0f, 4.0f },
    /* 20 */ { 500.0f, 8.0f, 20.0f, 1.8f, 0.5f, 0.99f, 0.6f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x52011D, 12.0f, 4.0f },
    /* 21 */ { 10.0f, 2.3f, 20.0f, 1.0f, 0.5f, 0.99f, 0.7f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46091D, 15.0f, 4.0f },
    /* 22 */ { 10000.0f, 16.0f, 20.0f, 20.0f, 0.0f, 0.0f, 0.1f, 0.8f, 0.1f,
             { 2, 2, 0 }, 0, 0.9f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40090C, 10.0f, 4.0f },
    /* 23 */ { 1000.0f, 1.0f, 20.0f, 7.0f, 0.5f, 0.99f, 0.85f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x8040091D, 30.0f, 4.0f },
    /* 24 */ { 10000.0f, 1.0f, 10.0f, 6.0f, 0.0f, 0.0f, 0.5f, 0.8f, 0.1f,
             { 1, 1, 1 }, 0, 0.3f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400D0C, 14.0f, 4.0f },
    /* 25 */ { 100.0f, 1.0f, 20.0f, 5.0f, 0.0f, 0.99f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 1 }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400D1C, 15.0f, 4.0f },
    /* 26 */ { 10.0f, 1.0f, 20.0f, 12.0f, 0.5f, 0.99f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 1 }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400D1D, 9.0f, 4.0f },
    /* 27 */ { 10.0f, 1.0f, 20.0f, 2.0f, 0.5f, 0.99f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 12.0f, 4.0f },
    /* 28 */ { 100.0f, 0.08f, 20.0f, 3.0f, 0.0f, 0.0f, 0.93f, 0.8f, 0.99f,
             { 1, 1, 1 }, 0, 0.1f, 2.5f, 0.3f, 3.0f, 0.01f, -30.0f, 0.95f,
             0x40491C, 27.0f, 4.0f },
    /* 29 */ { 100.0f, 5.0f, 20.0f, 4.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.4f,
             { 0, 1, 0 }, 0, 0.4f, 2.5f, 0.3f, 1.0f, 0.02f, 10.0f, 0.88f,
             0xA40091D, 16.0f, 4.0f },
    /* 30 */ { 10.0f, 0.5f, 20.0f, 1.0f, 0.2f, 0.99f, 0.6f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 12.0f, 4.0f },
    /* 31 */ { 999999.0f, 0.5f, 20.0f, 1.0f, 0.2f, 0.99f, -3.0f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x10C, 12.0f, 4.0f },
    /* 32 */ { 10000.0f, 2.2f, 20.0f, 1.2f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { 0, 1, 0 }, 0, 0.05f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x2001D, 15.0f, 4.0f },
    /* 33 */ { 10000.0f, 0.9f, 20.0f, 1.6f, 0.0f, 0.0f, 0.7f, 0.8f, 0.0f,
             { 0, 1, 0 }, 0, 0.08f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x2011D, 45.0f, 4.0f },
    /* 34 */ { 10000.0f, 4.6f, 40.0f, 2.0f, 0.0f, 0.0f, 0.7f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x8091D, 75.0f, 4.0f },
    /* 35 */ { 10000.0f, 0.8f, 20.0f, 4.0f, 0.0f, 0.0f, 0.8f, 0.95f, 0.0f,
             { 0, 1, 0 }, 0, 0.07f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x8002011D, 38.0f, 4.0f },
    /* 36 */ { 10000.0f, 1.8f, 20.0f, 1.8f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { 1, 1, 1 }, 0, 0.08f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x6000C, 13.0f, 4.0f },
    /* 37 */ { 10.0f, 1.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { 1, 1, 1 }, 0, 0.15f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0xC, 25.0f, 4.0f },
    /* 38 */ { 10000.0f, 3.4f, 20.0f, 3.4f, 0.0f, 0.0f, -3.0f, 0.95f, 0.0f,
             { 0, 1, 0 }, 0, 0.07f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0xC, 250.0f, 4.0f },
    /* 39 */ { 10000.0f, 5.0f, 40.0f, 15.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.0f,
             { 0, 1, 0 }, 0, 0.12f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0xC, 250.0f, 4.0f },
    /* 40 */ { 10000.0f, 0.95f, 20.0f, 3.0f, 0.0f, 0.0f, 0.8f, 0.95f, 0.0f,
             { 0, 1, 0 }, 0, 0.11f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x2011D, 32.0f, 4.0f },
    /* 41 */ { 10.0f, 0.95f, 20.0f, 2.0f, 0.0f, 0.0f, 0.8f, 0.95f, 0.0f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x11D, 20.0f, 4.0f },
    /* 42 */ { 10000.0f, 1.0f, 20.0f, 20.0f, 0.0f, 0.0f, 0.5f, 0.995f, 0.0f,
             { 0, 1, 0 }, 0, 0.3f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x104, 18.8f, 4.0f },
    /* 43 */ { 10000.0f, 1.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.5f, 0.8f, 0.0f,
             { 0, 1, 0 }, 0, 0.3f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x6010C, 7.0f, 4.0f },
    /* 44 */ { 10.0f, 4.0f, 20.0f, 8.0f, 0.0f, 0.0f, 0.6f, 0.8f, 0.1f,
             { 0, 1, 1 }, 0, 0.6f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 6.0f, 4.0f },
    /* 45 */ { 10.0f, 0.1f, 20.0f, 0.3f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.02f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 5.0f, 4.0f },
    /* 46 */ { 10.0f, 0.2f, 20.0f, 3.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.02f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 6.0f, 4.0f },
    /* 47 */ { 10.0f, 0.2f, 20.0f, 2.5f, 0.0f, 0.0f, 0.9f, 0.8f, 0.3f,
             { 0, 1, 0 }, 0, 0.04f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 6.0f, 4.0f },
    /* 48 */ { 10.0f, 3.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 49 */ { 10.0f, 3.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 50 */ { 10.0f, 0.2f, 20.0f, 0.4f, 0.0f, 0.0f, 0.5f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.05f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 1.5f, 4.0f },
    /* 51 */ { 10.0f, 1.0f, 20.0f, 3.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 1 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x104, 8.0f, 4.0f },
    /* 52 */ { 10.0f, 0.05f, 20.0f, 0.5f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 53 */ { 10.0f, 1.0f, 20.0f, 3.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { 0, 1, 1 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 8.0f, 4.0f },
    /* 54 */ { 10.0f, 0.05f, 20.0f, 0.5f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { 0, 1, 0 }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x115, 5.0f, 4.0f },
    /* 55 */ { 10.0f, 10.0f, 20.0f, 10.0f, 0.0f, 0.0f, -1.0f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 2.0f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 8.0f, 4.0f },
    /* 56 */ { 10.0f, 0.8f, 20.0f, 5.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 57 */ { 10.0f, 0.8f, 20.0f, 1.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { 0, 1, 0 }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 58 */ { 10.0f, 0.05f, 20.0f, 0.5f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { 0, 1, 0 }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x11D, 7.0f, 4.0f },
};
/* The three words this object alone reads (D_801EEB64; the other two are
 * also read by src/code_80155B90.c, src/code_80180A80.c and
 * src/code_80165340.c and are in include/variables.h). */
u8 D_801EEB60 = 1;
s32 D_801EEB64 = 1;
f32 D_801EEB68 = 3.0f;

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define VCOPY(d, s) { *(d) = *(s); }
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

extern f32   sqrtf(f32 arg0);
extern f32   sinf(f32 arg0);
extern f32   cosf(f32 arg0);
extern f32   func_80147460(f32 y, f32 x);
extern void  func_8018D39C(s32 arg0);
extern s32   sprintf(void *buf, void *fmt, ...);
extern void  func_80155D54(Actor *arg0);
extern void  func_80157708(Actor *arg0);
extern void  func_801B2B58(Actor *arg0, f32 arg1, f32 arg2);
extern void  func_801B31A8(Actor *arg0);
extern s32   func_80139CA0(u8 *name);
extern void  func_80195CD4(Unk300 *o, s32 idx);
extern void  func_801B10B8(Actor *a, Vec3f *dir, f32 speed, f32 max);
extern void  func_801B182C(void);
extern void  func_801B1E70(void);
extern s32   func_801B2AF0(void);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_8015C580(MdlNode *arg0);
__inline void func_8015CA7C(MdlNode *arg0, s32 arg1);
void func_8015CD4C(f32 *arg0, f32 *arg1);
void func_8015CE38(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3);
s32 func_8015E0A0(Actor *arg0);
void func_8015EE6C(Actor *arg0);
s32 func_8015F098(Actor *arg0);
void func_80160CC4(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3);
s32 func_8016225C(Actor *arg0, Surf *arg1);
void func_80162694(MdlNode *arg0);
__inline void func_801626EC(MdlNode *arg0);
void func_80162A38(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, Quat *arg4, s32 arg5);

/* The head of this object's .rodata run (rcsid run 27, ROM 0x81C0..0x8498):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * written as the two `#ident` lines it came from. cc1 puts them at the head
 * of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. Until
 * this was done the pair was a GLOBAL_ASM pragma for D_801071C0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Euler angles to a quaternion, one axis at a time in D_801EFC80's order.
 * `__inline` without `static`: out of line here and open-coded at the end of
 * func_8015D020. */
__inline void func_8015C350(Quat *arg0, f32 *arg1) {
    Quat sp10;
    Quat sp20;
    s32 i;

    *arg0 = D_801ED3D0;
    for (i = 0; i < 3; i++) {
        if (arg1[D_801EFC80[i]] != 0.0f) {
            switch (D_801EFC80[i]) {
            case 0:
                sp10.xyz.x = 1.0f;
                sp10.xyz.y = 0.0f;
                sp10.xyz.z = 0.0f;
                break;
            case 1:
                sp10.xyz.x = 0.0f;
                sp10.xyz.y = 1.0f;
                sp10.xyz.z = 0.0f;
                break;
            case 2:
                sp10.xyz.x = 0.0f;
                sp10.xyz.y = 0.0f;
                sp10.xyz.z = 1.0f;
                break;
            }
            sp10.w = arg1[D_801EFC80[i]];
            func_80148C3C(&sp20, &sp10);
            func_801488C0(arg0, arg0, &sp20);
        }
    }
}

/* Is Glover, with the ball in hand, in one of the states that hold him in
 * place?  `__inline` without `static`: out of line here and open-coded in
 * func_8016225C. */
__inline s32 func_8015C4C8(void) {
    s16 var;

    if (D_8028FBD8.unk23 == 0 && D_8029F978.unk2C == &D_802902D8) {
        var = D_802902D8.unkD4->unk04;
        if (var == 3 || var == 5) {
            return 1;
        }
        if (var == 11 || var == 12) {
            return 1;
        }
        if (var == 14 || var == 15) {
            return 1;
        }
        if (var == 16 || var == 43) {
            return 1;
        }
        if (var == 33) {
            return 1;
        }
    }
    return 0;
}

void func_8015C580(MdlNode *arg0) {
    s32 i;
    Spr *sp;

    if (arg0->nSub > 0) {
        for (i = 0; i < arg0->nSub; i++) {
            sp = (Spr *)func_8013FCDC(0x38, 1, "Obj_Sprite");
            sp->unk08 = arg0->sub[i].unk00;
            sp->unk0C = D_801ED3C4;
            if ((arg0->sub[i].unk16 & 8) == 0) {
                arg0->sub[i].unk16 |= 8;
                if (sp->unk08->unk0C == 0x10) {
                    arg0->sub[i].unk0E = arg0->sub[i].unk0E * 2;
                }
                if (sp->unk08->unk0E == 0x10) {
                    arg0->sub[i].unk10 = arg0->sub[i].unk10 * 2;
                }
            }
            sp->unk1F = 0xFF;
            sp->unk1E = 0xFF;
            sp->unk1D = 0xFF;
            sp->unk20 = 0x80;
            if (arg0->unk0D < 0xFF) {
                sp->unk21 = 1;
            } else {
                sp->unk21 = 0;
            }
            sp->unk22 = -sp->unk08->unk0C / 2;
            sp->unk23 = -sp->unk08->unk0E / 2;
            func_8014AC1C(sp, 0);
            arg0->sub[i].unk04 = sp;
        }
    }
    if (arg0->unk34 != 0) {
        func_8015C580(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_8015C580(arg0->unk38);
    }
}

void func_8015C758(void) {
    D_8026A148.count = 0;
    D_8026A148.sentinel.unk00 = D_8026A148.sentinel.unk04 = &D_8026A148.sentinel;
    D_8026A058.count = 0;
    D_8026A058.sentinel.unk08 = D_8026A058.sentinel.unk0C = &D_8026A058.sentinel;
    D_80269F70.count = 0;
    D_80269F70.sentinel.unk10 = D_80269F70.sentinel.unk14 = &D_80269F70.sentinel;
    D_80269F70.sentinel.unk18 = 0.0f;
}

void func_8015C7C4(Actor *arg0) {
    Actor *p;

    if (D_80269F70.count != 0) {
        for (p = &D_80269F70.sentinel; p != D_80269F70.sentinel.unk14; p = p->unk10) {
            if (arg0->unk18 < p->unk18) {
                break;
            }
        }
    } else {
        p = &D_80269F70.sentinel;
    }
    D_80269F70.count += 1;
    arg0->unk10 = p;
    arg0->unk14 = p->unk14;
    p->unk14->unk10 = arg0;
    p->unk14 = arg0;
}

void func_8015C840(Actor *arg0) {
    Actor *p;
    Actor *q;
    MdlNode *o;

    p = D_8026A148.sentinel.unk00;
    if (arg0->unk00 == 0) {
        if ((arg0->unk28 & 4) == 0) {
            q = D_8026A058.sentinel.unk08;
            D_8026A058.count += 1;
            arg0->unk08 = q;
            arg0->unk0C = q->unk0C;
            q->unk0C->unk08 = arg0;
            q->unk0C = arg0;
        }
        if (arg0->unkC8 != 0) {
            o = arg0->unkC8->unk0C;
            if ((o->flags.h.h32 & 2) != 0) {
                p = &D_8026A148.sentinel;
            }
            if (o != 0) {
                func_8015C580(o);
            }
        }
        D_8026A148.count += 1;
        arg0->unk00 = p;
        arg0->unk04 = p->unk04;
        p->unk04->unk00 = arg0;
        p->unk04 = arg0;
    }
}

/* Recompute the actor's bounding radius from its collision spheres: the
 * farthest reach of any sphere, measured from the actor for spheres flagged
 * 0x10 (which are in world space) and from the origin for the rest.
 *
 * The subtraction goes through pointers to the two vectors, which is what the
 * ROM's operand order says: `&spheres[i].pos` is pointer arithmetic, so the
 * scaled index comes first in the address add (addu $v0,$s1,$v0), where a
 * plain spheres[i].pos.y puts the base first as the flag test above does.
 * The macro is VSUB, include/structs.h. */
void func_8015C924(Actor *arg0) {
    Vec3f d;
    f32 max;
    f32 r;
    s32 i;

    max = 0.0f;
    for (i = 0; i < arg0->unkD8->unk18B; i++) {
        if (arg0->unkD8->unk058[i].flags & 0x10) {
            VSUB(&d, &arg0->unk34, &arg0->unkD8->unk058[i].unk00);
            r = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        } else {
            r = sqrtf(arg0->unkD8->unk058[i].unk00.x * arg0->unkD8->unk058[i].unk00.x +
                      arg0->unkD8->unk058[i].unk00.y * arg0->unkD8->unk058[i].unk00.y +
                      arg0->unkD8->unk058[i].unk00.z * arg0->unkD8->unk058[i].unk00.z);
        }
        r += arg0->unkD8->unk058[i].unk18;
        if (max < r) {
            max = r;
        }
    }
    arg0->unk30 = max;
}

/* Unlink every sprite of a model tree from the draw list, and with arg1 set
 * free them too.  `__inline` without `static`: the ROM has this out of line
 * here and also open-coded once in func_8015CB44, with the arg1 test folded
 * away and the two recursive calls left as calls. */
__inline void func_8015CA7C(MdlNode *arg0, s32 arg1) {
    s32 i;

    if (arg0->sub != 0) {
        for (i = 0; i < arg0->nSub; i++) {
            if (arg0->sub[i].unk04 != 0) {
                func_8014ACB4(arg0->sub[i].unk04);
            }
            if (arg1 != 0) {
                func_80141720(&arg0->sub[i].unk04);
            }
        }
    }
    if (arg0->unk34 != 0) {
        func_8015CA7C(arg0->unk34, arg1);
    }
    if (arg0->unk38 != 0) {
        func_8015CA7C(arg0->unk38, arg1);
    }
}

/* Take an actor off the two lists func_8015C840 put it on and unlink its
 * model's sprites.  The counts are the sentinels' own unkE4, addressed as
 * members (one `la` and two uses at 0($v1)). */
void func_8015CB44(Actor *arg0) {
    if (arg0->unk00 != 0) {
        arg0->unk04->unk00 = arg0->unk00;
        arg0->unk00->unk04 = arg0->unk04;
        D_8026A148.count -= 1;
        arg0->unk00 = 0;
    }
    if (arg0->unk08 != 0) {
        arg0->unk0C->unk08 = arg0->unk08;
        arg0->unk08->unk0C = arg0->unk0C;
        D_8026A058.count -= 1;
        arg0->unk08 = 0;
    }
    if (arg0->unkC8 != 0) {
        if (arg0->unkC8->unk0C != 0) {
            func_8015CA7C(arg0->unkC8->unk0C, 0);
        }
    }
}

/* Add arg1 to arg0 where they oppose; otherwise take, per axis, whichever is
 * larger in arg1's direction.  The vectors are indexed as arrays: the ROM's
 * loop bound is a signed `slt` on the walking pointer, which is what loop.c
 * leaves of an `s32 i < 3` once the counter is eliminated.  `__inline`
 * without `static`: func_8015F910 carries a copy. */
__inline void func_8015CC70(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] += arg1[0];
        arg0[1] += arg1[1];
        arg0[2] += arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = arg1[i];
            }
        }
    }
}

/* The counterpart: subtract arg1 from arg0, cancelling any axis on which
 * arg0 already runs past arg1 in arg1's direction. */
void func_8015CD4C(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] -= arg1[0];
        arg0[1] -= arg1[1];
        arg0[2] -= arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = 0.0f;
            } else {
                arg0[i] -= arg1[i];
            }
        }
    }
}

/* The velocity a platform imparts to something at arg2, stored into arg0
 * (arg3) or added to it.  A platform with no pull just hands over its own
 * motion, turned by its orientation when it has a parent; one with a pull
 * (unk068) drags toward (positive) or away from its centre on the ground
 * plane, never faster than the pull and never past the centre. */
void func_8015CE38(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3) {
    Vec3f v;
    f32 len;

    if (arg1->unk68 == 0.0f) {
        if (arg1->unk2C != 0) {
            func_801499A0(&v, &arg1->unk5C, &arg1->act.unk9C);
        } else {
            v = arg1->unk5C;
        }
    } else {
        func_80149374(&v, &arg1->act.unk34, &arg1->unk5C);
        func_80149428(&v, &v, arg2);
        len = sqrtf(v.x * v.x + v.z * v.z);
        if (len == 0.0f) {
            return;
        }
        v.x *= 1.0f / len;
        v.z *= 1.0f / len;
        if (0.0f < arg1->unk68) {
            len = (arg1->unk68 < len) ? arg1->unk68 : len;
        } else {
            len = (arg1->unk68 < -len) ? -len : arg1->unk68;
        }
        v.x *= len;
        v.z *= len;
        v.y = 0.0f;
    }
    if (arg3 != 0) {
        *arg0 = v;
    } else {
        arg0->x += v.x;
        arg0->y += v.y;
        arg0->z += v.z;
    }
}

/* One frame of an actor's motion.  With unk22 == 2 the actor is unlinked
 * and, if it is an enemy whose unk1D0[2] is set, given its model and program
 * again; otherwise: the squash-and-stretch pulse, the speed
 * cap, the collision spheres easing to their target radius, the move itself
 * (func_8015F910), triggers, friction and gravity, the slide down a slope too
 * steep to stand on, whether it is on the ground, and for Glover the place he
 * last stood.  Last, the turn is rebuilt from the Euler angles.
 *
 *  - func_8015F910 is called before anything has declared it, so its seventh
 *    argument goes over as the `lb` it was read with; with the prototype in
 *    scope it is converted to the parameter's u8 and the load is `lbu`
 *    (1055/1056).  include/functions.h therefore does not declare it, and
 *    code_80165340.c carries its own prototype.
 *  - the tail is func_8015C350(&arg0->unk9C, &arg0->unk78.x) open-coded.
 *  - `len` first holds the pulse's sine and `j` counts both the settled
 *    scales and the spheres: one $f6 and one $a1 in the ROM for each pair.
 *  - `i = 0` stands before the test that guards the ground scan, so the
 *    scan's first `(floor != NULL) & (i < 4)` is computed, not folded: its
 *    label is reached from both arms of that test and cse stops there. */
void func_8015D020(Actor *arg0) {
    f32 len;
    f32 lim;
    s32 i;
    s32 j;

    if (arg0->unk34.y < -10000.0f) {
        arg0->unk34.y = -10000.0f;
    }
    if (arg0->unk22 == 2) {
        arg0->unk22 = 0;
        func_8015CB44(arg0);
        if (arg0->unkD4 != NULL && arg0->unkD4->unk02 != -1 &&
            D_802996E8[arg0->unkD4->unk02].ai.unk1D0[2] != 0) {
            func_80191548((Unk300 *)arg0, 0x3A);
            func_80151FD0(&arg0->unkC8, func_80139CA0(D_801F00A8[D_802996E8[arg0->unkD4->unk02].actor.unk20]),
                          D_801F00A8[D_802996E8[arg0->unkD4->unk02].actor.unk20], 1);
            D_802996E8[arg0->unkD4->unk02].ai.unk198 &= ~0x10;
            func_80195CD4(&D_802996E8[arg0->unkD4->unk02], arg0->unk20);
            func_80197794(&D_802996E8[arg0->unkD4->unk02], 0, 1);
            arg0->unkDC->unk4C = 1.0f;
            arg0->unk22 = 0;
            func_8015CB44(arg0);
            D_802996E8[arg0->unkD4->unk02].ai.unk1D0[2] = 0;
        }
        return;
    }
    if (arg0->unkD4 != NULL && arg0->unkD4->unk18.f != 0.0f) {
        if (arg0->unkD4->unk1C >= 0) {
            if (arg0->unkD0->unk3C > 0.0f) {
                len = func_80149724(arg0->unkD0->unk3C, arg0->unkD0->unk3C * 1.570796327 + arg0->unkD4->unk1C * 10, 0);
            } else {
                len = func_80149724(-arg0->unkD0->unk3C,
                                  arg0->unkD0->unk3C * -0.5235987756666667 + arg0->unkD4->unk1C * 10, 0);
            }
            arg0->unkD4->unk18.f *= arg0->unkD0->unk40;
            if (arg0->unkD4->unk1C++ >= 5 && arg0->unkD4->unk18.f < arg0->unkD0->unk38) {
                arg0->unkD4->unk18.f = 0.0f;
                arg0->unkD4->unk10 = 1.0f;
                arg0->unkD4->unk14 = 1.0f;
            } else {
                len *= arg0->unkD4->unk18.f;
                arg0->unkD4->unk10 = len + 1.0f;
                arg0->unkD4->unk14 = 1.0f - len;
            }
        } else {
            j = 0;
            for (i = 0; i < 2; i++) {
                (&arg0->unkD4->unk10)[i] -= ((&arg0->unkD4->unk10)[i] - 1.0f) / 2.0f;
                if (ABS((&arg0->unkD4->unk10)[i] - 1.0f) < 0.01) {
                    j++;
                }
            }
            if (j == 2) {
                arg0->unkD4->unk18.f = 0.0f;
                arg0->unkD4->unk10 = 1.0f;
                arg0->unkD4->unk14 = 1.0f;
            }
        }
    }
    arg0->unk64 = arg0->unk58;
    if ((arg0->unk28 & 0x8000) || (!(arg0->unk28 & 0x01000000) && arg0->unk20 == 4)) {
        len = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y + arg0->unk58.z * arg0->unk58.z);
        if (arg0->unkD0->unk08 < len) {
            arg0->unk58.x *= arg0->unkD0->unk08 / len;
            arg0->unk58.y *= arg0->unkD0->unk08 / len;
            arg0->unk58.z *= arg0->unkD0->unk08 / len;
        }
    } else if (!(arg0->unk28 & 0x01000000)) {
        len = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.z * arg0->unk58.z);
        if (arg0->unkD0->unk08 < len) {
            arg0->unk58.x *= arg0->unkD0->unk08 / len;
            arg0->unk58.z *= arg0->unkD0->unk08 / len;
        }
    }
    if (arg0->unkD8 != NULL) {
        for (j = 0; j < arg0->unkD8->unk18B; j++) {
            if (arg0->unkD8->unk058[j].unk1C != arg0->unkD8->unk058[j].unk18) {
                arg0->unkD8->unk058[j].unk18 +=
                    MIN(MAX(-arg0->unkD0->unk4C, (arg0->unkD8->unk058[j].unk1C - arg0->unkD8->unk058[j].unk18) / 4.0f),
                        arg0->unkD0->unk4C);
            }
        }
        func_8015F910(&arg0->unk34, &arg0->unk4C, &arg0->unk58, &arg0->unk78, &arg0->unk84, &arg0->unk9C,
                      arg0->unkD0->unk24[1], arg0->unk28, arg0->unkD8->unk178[0], arg0->unkD8->unk178[1]);
        arg0->unkD8->unk18A = 0;
    }
    if (arg0->unkD4 != NULL && arg0->unkD4->unk0C != NULL && arg0->unk20 != 4 && func_8015F098(arg0)) {
        return;
    }
    if (arg0 == &D_802902D8 && D_8028FBD8.unk4B8 != NULL && D_8028FBD8.unk4B8->unk50->unk1A > 0) {
        if (D_802902D8.unkD4->unk04 == 3) {
            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
        } else {
            D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
        }
    }
    func_8015EE6C(arg0);
    func_8015E0A0(arg0);
    if ((arg0->unk28 & 0x8000) || arg0->unk20 == 4) {
        len = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y + arg0->unk58.z * arg0->unk58.z);
        if (!(arg0->unk28 & 0x01000000) && arg0->unkD0->unk08 < len) {
            arg0->unk58.x *= arg0->unkD0->unk08 / len;
            arg0->unk58.y *= arg0->unkD0->unk08 / len;
            arg0->unk58.z *= arg0->unkD0->unk08 / len;
        }
    } else {
        len = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.z * arg0->unk58.z);
        if (!(arg0->unk28 & 0x01000000) && arg0->unkD0->unk08 < len) {
            arg0->unk58.x *= arg0->unkD0->unk08 / len;
            arg0->unk58.z *= arg0->unkD0->unk08 / len;
        }
    }
    if ((arg0 != &D_802902D8 || D_802902D8.unkD4->unk04 != 0x23) && (arg0->unk28 & 0x10)) {
        if (len < arg0->unkD0->unk10 * 1.5 &&
            (len == 0.0f || arg0->unk70 < arg0->unkD0->unk18 ||
             (arg0->unkD8->unk000[0] != NULL && D_801ED74C[arg0->unkD8->unk000[0]->unk74].unk0C != 1.0f &&
              arg0 != &D_802902D8))) {
            if (arg0->unkD8->unk000[0] != NULL) {
                lim = arg0->unkD0->unk10 / D_801ED74C[arg0->unkD8->unk000[0]->unk74].unk08;
                if (len < lim * 1.5 &&
                    1.0f - (1.0f - arg0->unkD0->unk14) / D_801ED74C[arg0->unkD8->unk000[0]->unk74].unk0C <
                        arg0->unkD8->unk000[0]->unk00.y &&
                    arg0->unkD8->unk054[0] == 1) {
                    if (len < lim) {
                        VSUB(&arg0->unk58, &D_801ED3C4, &arg0->unkD8->unk000[0]->unk00);
                        VSCALE(&arg0->unk58, D_801ED680);
                    } else {
                        VSCALE(&arg0->unk58, 0.95);
                    }
                }
            }
        }
    }
    if (!(arg0->unk28 & 0x01000000) && 15.0 < arg0->unk58.y) {
        arg0->unk58.y = 15.0f;
    }
    arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y + arg0->unk58.z * arg0->unk58.z);
    if (arg0 == &D_802902D8 && (D_802902D8.unk28 & 0x8000) && D_802902D8.unkD8->unk000[0] != NULL) {
        D_802902D8.unkD8->unk188 = 1;
    } else if (arg0->unkD8 != NULL) {
        arg0->unkD8->unk189 = arg0->unkD8->unk188;
        if (arg0->unk28 & 0x10) {
            arg0->unkD8->unk188 = 0;
            i = 0;
            if (arg0->unkD8->unk000[0] == NULL && (arg0->unkD8->unk18A & 2)) {
                arg0->unkD8->unk188 = 1;
            } else {
                while ((arg0->unkD8->unk000[i] != NULL) & (i < 4)) {
                    if (arg0->unkD8->unk000[i]->unk00.y < 0.75 &&
                        D_801ED74C[arg0->unkD8->unk000[i]->unk74].unk10 >= 1.0f) {
                        i++;
                    } else {
                        arg0->unkD8->unk188 = 1;
                        break;
                    }
                }
            }
            if (arg0 == &D_802902D8) {
                if (((D_802902D8.unkD4->unk04 != 0x23) & (D_802902D8.unkD4->unk04 != 7)) && D_8028FBD8.unk546 == 0 &&
                    (D_802902D8.unkD8->unk000[0] == NULL ||
                     D_801ED74C[D_802902D8.unkD8->unk000[0]->unk74].unk00 <= 1.0f)) {
                    D_802902D8.unk70 *= 0.99;
                }
                if (D_802902D8.unkD8->unk188 == 0 && D_802902D8.unkD8->unk18A != 0 &&
                    func_80148EBC(&D_802902D8.unk34, &D_802902D8.unk40) < 0.01) {
                    D_802902D8.unkD8->unk188 = 1;
                }
            }
        } else {
            arg0->unkD8->unk188 = 0;
        }
    }
    if (arg0->unkD4 != NULL && arg0->unkD8 != NULL && arg0->unkD4->unk0C != NULL) {
        arg0->unkD8->unk188 = 0;
        arg0->unkD8->unk18A = 0;
    }
    if (arg0 == &D_802902D8 && D_802902D8.unkD4->unk04 != 0x23 && D_802902D8.unkD8->unk188 != 0) {
        if (D_802902D8.unkD8->unk000[0] != NULL &&
            D_8028FBD8.unk4A8.x * D_802902D8.unkD8->unk000[0]->unk00.x +
                    D_8028FBD8.unk4A8.z * D_802902D8.unkD8->unk000[0]->unk00.z <
                0.0f) {
            func_80148D50(&arg0->unk58, &D_802902D8.unkD8->unk000[0]->unk00, -D_801ED680);
        }
        if (D_802902D8.unkD4->unk04 != 0x1C && D_8028FBD8.unk12 >= 3 && D_802902D8.unkD4->unk0B == 0) {
            D_8028FBD8.unk4CC = D_802902D8.unkD8->unk178[0];
            if (D_802902D8.unkD8->unk178[0] != NULL) {
                VSUB(&D_8028FBD8.unk4C0, &D_802902D8.unk34, &D_802902D8.unkD8->unk178[0]->act.unk34);
            } else {
                D_8028FBD8.unk4C0 = D_802902D8.unk34;
            }
        }
    }
    if (D_801EEB60 == 0) {
        arg0->unk58.x = arg0->unk58.y = arg0->unk58.z = 0.0f;
        arg0->unk74 = 0.0f;
    }
    if (!(arg0->unk28 & 0x4000)) {
        func_8015C350(&arg0->unk9C, &arg0->unk78.x);
    }
}
/* One frame of gravity and ground contact for an actor; returns 1 when it
 * slid on a slippery floor.  Under flag 0x18 it first re-finds what it stands
 * on; under flag 1 it falls, or is pushed out along the planes it touches.
 *
 * `d` is one variable with three jobs -- the drop passed to func_80155B90
 * (built in two statements: the ROM's cvt.s.d and sub.s both write $f6), the
 * clamped fall speed of the two early exits, and the plane distance in the
 * last loop; written as temporaries the first lands in $f0 and the two
 * clamps under D_801EEB64 trade $f0/$f2 and cross-jump into one.  The three
 * vector lines that index unk010 and D_801ED68C go through VSUB/VADD: `&a[i]`
 * is pointer arithmetic, which puts the reduced index first in the addu.
 * The test that spares a thrown Glover or ball the half-gravity is the
 * positive one with nothing under it -- negated, fold turns its `|` into an
 * `&` of the opposite compares (sltu/and/bnez for the ROM's sltiu/or/beqz).
 * `ok` takes its first three terms as one `||` so that cse still follows
 * the Glover test into the third, which is why the ROM keeps the floor
 * pointer and its normal in registers there. */
s32 func_8015E0A0(Actor *arg0) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    s32 ret = 0;
    s32 n = 0;
    s32 i;
    s32 ok;
    f32 grav;
    f32 minY;
    f32 d;

    if (arg0->unk28 & 0x18) {
        arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y + arg0->unk58.z * arg0->unk58.z);
        arg0->unkD8->unk178[1] = arg0->unkD8->unk178[0];
        arg0->unkD8->unk178[0] = NULL;
        arg0->unkD8->unk178[3] = arg0->unkD8->unk178[2];
        arg0->unkD8->unk178[2] = 0;
        if (arg0->unkD4 != NULL) {
            arg0->unkD4->unk0B = 0;
        }
        arg0->unkD8->unk18A = 0;
        func_8015C1D4(arg0);
        func_8015C924(arg0);
        if (arg0->unk28 & 0x10) {
            func_80157708(arg0);
        }
        if (arg0->unk28 & 8) {
            func_80155D54(arg0);
        }
        if (arg0->unk28 & 0x20) {
            if (arg0->unk20 == 2) {
                if (D_8028FBD8.unk4B8 == NULL) {
                    if ((D_802902D8.unkD4->unk04 != 0xB) & (D_802902D8.unkD4->unk04 != 0x14)) {
                        if (arg0->unkD8->unk000[0] != NULL) {
                            func_801B2B58(arg0, 0.0f, 0.0f);
                        } else if (arg0->unkD8->unk18A != 0) {
                            func_801B2B58(arg0, arg0->unk58.x, arg0->unk58.z);
                        }
                    }
                }
            } else {
                func_801B31A8(arg0);
            }
        }
        if (arg0 == &D_802902D8) {
            if (D_8028FBD8.unk4B8 != NULL && D_8028FBD8.unk4B8->unk50->unk1A > 0) {
                if (D_802902D8.unkD4->unk04 == 3) {
                    D_8029F978.unkD8->unk178[0] = D_802902D8.unkD8->unk178[0] = D_8028FBD8.unk4B8;
                } else {
                    D_802902D8.unkD8->unk178[0] = D_8028FBD8.unk4B8;
                }
            }
            if (D_8028FBD8.unk4BC != NULL) {
                D_802902D8.unkD8->unk178[0] = D_8028FBD8.unk4BC;
            }
            if (D_8028FBD8.unk4D0 != NULL) {
                arg0->unkD8->unk178[0] = D_8028FBD8.unk4D0;
            }
        }
    }
    if (arg0->unk28 & 1) {
        if (D_801EEB60 != 1) {
            return ret;
        }
        if (arg0->unk28 & 0x40) {
            grav = D_801ED680 / 2.0f;
        } else {
            grav = D_801ED680;
        }
        if (arg0->unk28 & 0x01000000) {
            minY = -100000.0f;
        } else if (!(arg0->unk28 & 0x200000) && arg0->unkD4 != NULL && arg0->unkD4->unk09 != 0) {
            minY = -3.75f;
            grav /= 2.5;
        } else {
            minY = -15.0f;
        }
        if (arg0 == &D_8029F978) {
            if (D_8029F468.unk1E == 5) {
                func_8015C924(arg0);
                arg0->unk34.x += arg0->unk2C->unk34.x;
                arg0->unk34.y += arg0->unk2C->unk34.y;
                arg0->unk34.z += arg0->unk2C->unk34.z;
                arg0->unk34.x -= arg0->unk2C->unk40.x;
                arg0->unk34.y -= arg0->unk2C->unk40.y;
                arg0->unk34.z -= arg0->unk2C->unk40.z;
                d = arg0->unk2C->unk30 - 3.5;
                d -= arg0->unk2C->unkD4->unk18.f * 16.0f;
                func_80155B90(arg0, &arg0->unk2C->unk34,
                              d);
                func_801B2B58(arg0, arg0->unk58.x, arg0->unk58.z);
            }
            for (i = 0; i < arg0->unkD8->unk18B; i++) {
                if (arg0->unkD8->unk000[i] != NULL && arg0->unkD8->unk040[i] != 0) {
                    VSUB(&sp30, &arg0->unk34, &arg0->unkD8->unk010[i]);
                    if (arg0->unkD8->unk054[i] != 0) {
                        if (i == 0) {
                            sp30.x *= arg0->unkD8->unk000[0]->unk00.y * D_801ED680 / 15.0f;
                            sp30.y *= arg0->unkD8->unk000[0]->unk00.y * D_801ED680 / 15.0f;
                            sp30.z *= arg0->unkD8->unk000[0]->unk00.y * D_801ED680 / 15.0f;
                            func_8014932C(&arg0->unk58, &sp30);
                        }
                    } else {
                        sp30.x *= arg0->unk74 * D_801ED680 / 20.0f;
                        sp30.y *= arg0->unk74 * D_801ED680 / 20.0f;
                        sp30.z *= arg0->unk74 * D_801ED680 / 20.0f;
                        func_8014932C(&arg0->unk58, &sp30);
                        func_801B2B58(arg0, arg0->unk58.x, arg0->unk58.z);
                    }
                }
            }
        }
        if (arg0->unkD8 == NULL) {
            d = MAX(arg0->unk58.y - grav, minY);
            arg0->unk58.y = d;
            return 0;
        }
        for (i = 0; i < 4; i++) {
            if (arg0->unkD8->unk000[i] != NULL && arg0->unkD8->unk000[i]->unk00.y > 0.0f &&
                (arg0->unkD8->unk054[i] == 1 || arg0->unkD0->unk20 == 0.0f)) {
                break;
            }
        }
        if (arg0 == &D_802902D8 && (D_802902D8.unk28 & 0x10) && D_8028FBD8.unk4E4 != NULL) {
            if (D_801FAA90[D_80202218].unk004 == 0.0f && D_802902D8.unkD8->unk000[0] != NULL) {
                func_80148CC8(&arg0->unk58, &D_801ED3C4, (Vec3f *)D_8028FBD8.unk4E4, -D_801ED680);
                return ret;
            }
            func_80148D0C(&D_802902D8.unk58, (Vec3f *)D_8028FBD8.unk4E4, -D_801ED680);
        } else if (i == 4 || !(arg0->unk28 & 0x10)) {
            d = MAX(arg0->unk58.y - grav, minY);
            arg0->unk58.y = d;
        } else {
            if (D_801EEB64 != 0) {
                if (arg0->unkD8->unk000[0] != NULL && D_801ED74C[arg0->unkD8->unk000[0]->unk74].unk10 < 1.0f) {
                    if (sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y + arg0->unk58.z * arg0->unk58.z) <
                        arg0->unkD0->unk10) {
                        func_80148D0C(&arg0->unk58, &arg0->unkD8->unk000[0]->unk00, -grav);
                    }
                    ret = 1;
                    if ((arg0 == &D_802902D8 && D_801FAA90[D_80202218].unk004 != 0.0f) ||
                        (arg0 == &D_8029F978 &&
                         ((D_802902D8.unkD4->unk04 == 3) | (D_802902D8.unkD4->unk04 == 0x14)) &&
                         D_801FAA90[D_80202218].unk004 != 0.0f)) {
                    } else {
                        arg0->unk58.y = MAX(arg0->unk58.y - grav / 2.0f, minY);
                    }
                } else {
                    arg0->unk58.y = MAX(arg0->unk58.y - grav, minY);
                }
            }
            sp20.x = sp20.y = sp20.z = 0.0f;
            for (i = 0; i < 4; i++) {
                if (arg0->unkD8->unk000[i] != NULL && arg0->unkD8->unk000[i]->unk00.y > 0.0f &&
                    (arg0->unkD8->unk054[i] == 1 || arg0->unkD0->unk20 == 0.0f)) {
                    if (D_801ED74C[arg0->unkD8->unk000[i]->unk74].unk10 < 1.0f ||
                        (arg0 == &D_802902D8 && D_802902D8.unkD4->unk04 == 0x23) ||
                        arg0->unkD8->unk000[i]->unk00.y <=
                            1.0f - (1.0f - arg0->unkD0->unk14) / D_801ED74C[arg0->unkD8->unk000[i]->unk74].unk0C) {
                        ok = 1;
                    } else if (arg0->unk58.y > 0.0f) {
                        ok = 1;
                    } else {
                        ok = 0;
                    }
                    if (ok) {
                        VADD(&sp30, &arg0->unk34, &D_801ED68C[arg0->unkD8->unk040[i]]);
                        d = -(sp30.x * arg0->unkD8->unk000[i]->unk00.x +
                              (sp30.y - grav) * arg0->unkD8->unk000[i]->unk00.y +
                              sp30.z * arg0->unkD8->unk000[i]->unk00.z + arg0->unkD8->unk000[i]->unk0C);
                        sp10.x = sp30.x + d * arg0->unkD8->unk000[i]->unk00.x;
                        if ((arg0 == &D_802902D8 && D_801FAA90[D_80202218].unk004 != 0.0f &&
                             D_802902D8.unkD4->unk04 != 0x23) ||
                            (arg0 == &D_8029F978 &&
                             ((D_802902D8.unkD4->unk04 == 3) | (D_802902D8.unkD4->unk04 == 0x14)) &&
                             D_801FAA90[D_80202218].unk004 != 0.0f)) {
                            sp10.y = sp30.y - grav * 0.65 * D_801ED74C[arg0->unkD8->unk000[i]->unk74].unk10 +
                                     d * arg0->unkD8->unk000[i]->unk00.y;
                        } else {
                            sp10.y = sp30.y - grav * D_801ED74C[arg0->unkD8->unk000[i]->unk74].unk10 +
                                     d * arg0->unkD8->unk000[i]->unk00.y;
                        }
                        sp10.z = sp30.z + d * arg0->unkD8->unk000[i]->unk00.z;
                        VSUB(&sp30, &sp10, &arg0->unkD8->unk010[i]);
                        if (sp30.y < 0.0f) {
                            n++;
                            sp20.x += sp30.x;
                            sp20.y += sp30.y;
                            sp20.z += sp30.z;
                        }
                    }
                }
            }
            if (n == 0) {
                return ret;
            }
            if (D_801EEB64 != 0) {
                func_80148D50(&arg0->unk58, &sp20, 1.0 / (f32)n);
                return ret;
            }
            func_80148D0C(&arg0->unk58, &sp20, 1.0 / (f32)n);
        }
    }
    return ret;
}
/* One tick of an actor's motion: move by the velocity, damp each axis, then
 * turn -- by the spin quaternion under flag 0x4000, otherwise each Euler
 * angle by its own rate, steering toward its target where the behaviour
 * block asks for it.
 *
 * The three position/velocity vectors are walked as arrays (the ROM's loop
 * is one pointer compared against arg0 + 0xC, and `i == 1` survives as a
 * compare against arg0 + 4).  The floor-friction term divides by
 * `(k < 1.0f) ? 1.0f : k`: fold distributes the divide over the ?: and
 * evaluates the dividend once, which is the ROM's sub.s in the branch's delay
 * slot with the div.s on one side only. */
void func_8015EE6C(Actor *arg0) {
    Quat q;
    s32 i;

    for (i = 0; i < 3; i++) {
        (&arg0->unk40.x)[i] = (&arg0->unk34.x)[i];
        (&arg0->unk34.x)[i] += (&arg0->unk58.x)[i];
        if (arg0->unkD8 != 0 && arg0->unkD8->unk000[0] == 0 &&
            (arg0->unk20 != 4 || (arg0->unk28 & 0x200000)) && arg0->unk20 != 0) {
            (&arg0->unk58.x)[i] *= 1.0f - (1.0f - arg0->unkD0->unk18) / 4.0f;
        } else if (i == 1 && !(arg0->unk28 & 0x8000)) {
            (&arg0->unk58.x)[i] *= arg0->unkD0->unk18;
        } else if (arg0->unkD8 != 0 && arg0->unkD8->unk000[0] != 0) {
            (&arg0->unk58.x)[i] *=
                1.0f - (1.0f - arg0->unk70) / ((D_801ED74C[arg0->unkD8->unk000[0]->unk74].unk00 < 1.0f)
                                                   ? 1.0f
                                                   : D_801ED74C[arg0->unkD8->unk000[0]->unk74].unk00);
        } else {
            (&arg0->unk58.x)[i] *= arg0->unk70;
        }
    }
    if (arg0->unk28 & 0x4000) {
        func_80148C3C(&q, &arg0->unkAC);
        func_801488C0(&arg0->unk9C, &q, &arg0->unk9C);
        arg0->unkAC.w *= arg0->unkD0->unk1C;
    } else {
        for (i = 0; i < 3; i++) {
            (&arg0->unk78.x)[i] += arg0->unk90[i];
            (&arg0->unk78.x)[i] = func_801496C8((&arg0->unk78.x)[i]);
            if (arg0->unkD0->unk24[i] != 0) {
                func_80160228(arg0, i);
            }
            arg0->unk90[i] *= arg0->unkD0->unk1C;
            if (D_801EEB60 == 0) {
                arg0->unk90[i] = 0.0f;
            }
        }
    }
}

/* An actor standing on an armed trigger (stats->unk0C) is teleported.
 * stats->unk03 counts the shrink down; at zero the actor is moved -- onto
 * the trigger's platform, swapped with the other of Glover and the ball, or
 * to the trigger's own point -- and the camera, if it follows this actor, is
 * dragged along by the same step; then unk03 counts the grow back up.
 * unkBC is the actor's scale; the ball's is derived from its first
 * collision sphere's radius, in double. Returns 1 while shrinking.
 *
 * WHY THIS SOURCE:
 * - THE SPARK LOOP IS A LOOP THAT RUNS ONCE, `for (i = 0; i < 1; i++)`: the
 *   ROM keeps its counter in $s1 (`addu $s1,$zero,$zero` at 8015F0C4,
 *   `addiu $s1,$s1,1` at 8015F120) and hoists &sp18 into $s2 ahead of it.
 * - THE THREE RANDOM OFFSETS GO THROUGH ONE VARIABLE, r. At the third the
 *   ROM has `addiu $v0,$v0,-15` AHEAD of the `lwc1` of sp18.z and of the
 *   next call's `li $a0,5` (8015F130..38), where the first two have
 *   lwc1-then-addiu. sched1 puts an insn directly in front of its consumer
 *   when it is the one assignment of its pseudo (x.i.sched: priority
 *   7f000001); at the third site the subtraction then lands behind the
 *   `li`, which has the same priority and the later position. With r set
 *   three times the subtraction is not promoted and the tie goes the ROM's
 *   way. Written in the expression (`sp18.z += func_80147000(31) - 15`),
 *   through three variables, or through a variable at the third site only,
 *   those two words are exchanged: 540/542 each.
 * - the camera block uses the shared objects' members (D_8028F9C8.unk100 is
 *   the point the camera follows, .unk004.unk34 its own position;
 *   D_8028F8E0.unk34 the eye's): the eye's x keeps a register, everything of
 *   the camera's is absolute. With the camera's position at offset 0 of an
 *   object of its own, as an earlier layout had it, this block is eight
 *   words short.
 * - the chained scale assignments store z, y, x off one value.
 * Scored 542/542 FULL MATCH. */
s32 func_8015F098(Actor *arg0) {
    Vec3f sp18;
    Trig *t;
    s32 i;
    s32 r;

    if (arg0->unkD4 == 0) {
        return 0;
    }
    if (arg0->unkD4->unk0C != 0) {
        for (i = 0; i < 1; i++) {
            sp18 = arg0->unk34;
            r = func_80147000(31) - 15;
            sp18.x += r;
            r = func_80147000(31) - 15;
            sp18.y += r;
            r = func_80147000(31) - 15;
            sp18.z += r;
            func_801B66D4(5, &sp18, &D_801ED3C4, 0, 0);
        }
        if (arg0->unkD4->unk03 == 0) {
            t = arg0->unkD4->unk0C;
            arg0->unkD4->unk03 = -t->unk12;
            if (arg0->unkD4->unk03 == 0) {
                if (arg0 == &D_8029F978) {
                    D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                        D_8029F978.unkD8->unk058[0].unk18 * 0.05 / 9.0;
                } else {
                    arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z = 0.05f;
                }
                arg0->unkD4->unk0C = 0;
            }
            if (t->unk14 != 0) {
                if (t->unk14->unk2C != 0) {
                    if (t->unk14->unk2C->unk38.y != 0.0f) {
                        func_801490AC(&sp18, &t->unk00, t->unk14->unk2C->unk38.y);
                    } else if (t->unk14->unk2C->unk38.x != 0.0f) {
                        func_8014915C(&sp18, &t->unk00, t->unk14->unk2C->unk38.x, 0);
                    } else if (t->unk14->unk2C->unk38.z != 0.0f) {
                        func_8014915C(&sp18, &t->unk00, t->unk14->unk2C->unk38.z, 2);
                    }
                    arg0->unk34.x = sp18.x + t->unk14->act.unk34.x;
                    arg0->unk34.y = sp18.y + t->unk14->act.unk34.y;
                    arg0->unk34.z = sp18.z + t->unk14->act.unk34.z;
                } else {
                    arg0->unk34.x = t->unk00.x + t->unk14->act.unk34.x;
                    arg0->unk34.y = t->unk00.y + t->unk14->act.unk34.y;
                    arg0->unk34.z = t->unk00.z + t->unk14->act.unk34.z;
                }
                if (t->unk0C & 0x20) {
                    arg0->unkD8->unk178[1] = arg0->unkD8->unk178[0] = t->unk14;
                    if (t->unk14->unk30 != 0) {
                        arg0->unk34.y = t->unk14->act.unk34.y +
                                        t->unk14->unk08.y * t->unk14->act.unkBC.y / t->unk14->unk30->a.y;
                    } else {
                        arg0->unk34.y = t->unk14->act.unk34.y + t->unk14->unk08.y;
                    }
                }
            } else if (t->unk0C & 0x40) {
                if (arg0 == &D_802902D8) {
                    sp18 = D_8029F978.unk34;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_802902D8.unk34 = sp18;
                    D_8029F978.unkD4->unk03 = -t->unk12;
                    D_8029F978.unkD4->unk0C = t;
                    D_8029F978.unkD8->unk058[0].unk18 = D_8029F978.unkD8->unk058[0].unk1C = 0.0f;
                } else if (arg0 == &D_8029F978) {
                    sp18 = D_8029F978.unk34;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_802902D8.unk34 = sp18;
                    D_802902D8.unkD4->unk03 = -t->unk12;
                    D_802902D8.unkD4->unk0C = t;
                    D_802902D8.unkBC.x = D_802902D8.unkBC.y = D_802902D8.unkBC.z = 0.0f;
                }
            } else {
                arg0->unk34 = t->unk00;
            }
            if (D_8028F9C8.unk100 == &arg0->unk34) {
                D_8028F8E0.unk34.x += arg0->unk34.x;
                D_8028F8E0.unk34.y += arg0->unk34.y;
                D_8028F8E0.unk34.z += arg0->unk34.z;
                D_8028F8E0.unk34.x -= arg0->unk40.x;
                D_8028F8E0.unk34.y -= arg0->unk40.y;
                D_8028F8E0.unk34.z -= arg0->unk40.z;
                D_8028F9C8.unk004.unk34.x += arg0->unk34.x;
                D_8028F9C8.unk004.unk34.y += arg0->unk34.y;
                D_8028F9C8.unk004.unk34.z += arg0->unk34.z;
                D_8028F9C8.unk004.unk34.x -= arg0->unk40.x;
                D_8028F9C8.unk004.unk34.y -= arg0->unk40.y;
                D_8028F9C8.unk004.unk34.z -= arg0->unk40.z;
            }
            if (t->unk0C & 0x10) {
                arg0->unk58.x = arg0->unk58.y = arg0->unk58.z = 0.0f;
            }
            arg0->unk34.y += arg0->unk30;
            arg0->unk40 = arg0->unk34;
            func_80178134(0x13E, &arg0->unk34, 100, 0x80);
            if (arg0 == &D_802902D8) {
                func_8018D39C(3);
            }
            return 0;
        }
        if (arg0->unkD4->unk03 > 0) {
            arg0->unkD4->unk03--;
            if (arg0 == &D_8029F978) {
                D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                    (f32)(D_8029F978.unkD4->unk03 * 0.05 * D_8029F978.unkD8->unk058[0].unk18) /
                    (D_8029F978.unkD4->unk0C->unk10 * 9.0);
            } else {
                arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z =
                    (f32)(arg0->unkD4->unk03 * 0.05) / arg0->unkD4->unk0C->unk10;
            }
            return 1;
        }
        arg0->unkD4->unk03++;
        if (arg0 == &D_8029F978) {
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                (f32)((D_8029F978.unkD4->unk0C->unk12 + D_8029F978.unkD4->unk03) * 0.05 *
                      D_8029F978.unkD8->unk058[0].unk18) /
                (D_8029F978.unkD4->unk0C->unk12 * 9.0);
        } else {
            arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z =
                (f32)(arg0->unkD4->unk0C->unk12 + arg0->unkD4->unk03) * 0.05 / arg0->unkD4->unk0C->unk12;
        }
        if (arg0->unkD4->unk03 == 0) {
            if (arg0 == &D_8029F978) {
                D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                    D_8029F978.unkD8->unk058[0].unk18 * 0.05 / 9.0;
            } else {
                arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z = 0.05f;
            }
            arg0->unkD4->unk0C = 0;
        }
    }
    return 0;
}

/* Carry something along with the platform it stands on (arg8) or hangs from
 * (arg9): add the platform's pull (func_8015CE38), then its own movement
 * since last frame and that of every parent, then turn the position -- and
 * the velocity arg2, and the facing arg3/arg4 or the orientation arg5 --
 * about the platform's origin by however far each of its three angles
 * moved.  A platform with unk050 set or flags 0xA000 turns about all three
 * axes in turn; any other about the one axis that changed.
 *
 * What the ROM decided:
 *  - func_8015CC70 is open-coded at 0x8015FABC while func_8015CD4C beside it
 *    is a call, so the first is `__inline` and the second is not.
 *  - `pl` is assigned in two arms, tested through arg8 and arg9 themselves
 *    (bnez $s0 / beqz $s4, with the copies in the delay slots).  Written
 *    `pl = arg8; if (pl == 0) ...` it shares arg8's register and the copy
 *    disappears (541/582 LCS).
 *  - the single-axis scan fills sp10 through an index, `sp10[n++]`; a walking
 *    `f32 *p` is the same instructions with the three loop registers
 *    permuted (572/582).  sp10's length is only known modulo 8 bytes.
 *  - the prototype above is kept on one line: tools/asm_processor.py takes
 *    the first line that names a function and does not end in `;` for its
 *    definition, and a wrapped prototype moved this function to the head of
 *    .text. */
void func_8015F910(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2, Vec3f *arg3, Vec3f *arg4, Quat *arg5,
                   u8 arg6, s32 arg7, Plat *arg8, Plat *arg9) {
    f32 sp10[3];
    Quat sp20;
    Vec3f sp30;
    Vec3f sp40;
    Plat *pl;
    Plat *up;
    f32 len;
    f32 ang;
    s32 n;
    s32 axis;
    s32 i;

    if (arg8 != 0 && (arg8->unk14 & 0x200)) {
        if (arg8->unk2C != 0) {
            sp30.x = arg0->x - arg8->act.unk34.x;
            sp30.y = arg0->y - arg8->act.unk34.y;
            sp30.z = arg0->z - arg8->act.unk34.z;
            func_801490AC(&sp30, &sp30, arg8->unk2C->unk38.y - arg8->unk2C->unk44.y);
            arg1->x = sp30.x + arg8->act.unk34.x;
            arg1->y = sp30.y + arg8->act.unk34.y;
            arg1->z = sp30.z + arg8->act.unk34.z;
        } else {
            *arg1 = *arg0;
        }
        func_8015CE38(&sp40, arg8, arg0, 1);
        arg0->x += sp40.x;
        arg0->y += sp40.y;
        arg0->z += sp40.z;
        if (arg9 != arg8) {
            func_8015CD4C(&arg2->x, &sp40.x);
        }
    }
    if (arg9 != 0 && arg8 != arg9 && (arg9->unk14 & 0x200)) {
        func_8015CE38(&sp40, arg9, arg0, 1);
        func_8015CC70(&arg2->x, &sp40.x);
    }
    if (arg8 != 0) {
        pl = arg8;
    } else if (arg9 != 0) {
        pl = arg9;
    } else {
        return;
    }
    if (-10.0f < pl->act.unk34.y - pl->act.unk40.y) {
        arg0->x += pl->act.unk34.x;
        arg0->y += pl->act.unk34.y;
        arg0->z += pl->act.unk34.z;
        arg0->x -= pl->act.unk40.x;
        arg0->y -= pl->act.unk40.y;
        arg0->z -= pl->act.unk40.z;
        for (up = pl->unk20; up != 0; up = up->unk20) {
            arg0->x += up->act.unk34.x;
            arg0->y += up->act.unk34.y;
            arg0->z += up->act.unk34.z;
            arg0->x -= up->act.unk40.x;
            arg0->y -= up->act.unk40.y;
            arg0->z -= up->act.unk40.z;
        }
        if (pl->unk50 != 0 || (pl->unk14 & 0xA000)) {
            if (pl->unk2C->unk38.y != pl->unk2C->unk44.y) {
                func_801490AC(arg2, arg2, pl->unk2C->unk38.y - pl->unk2C->unk44.y);
                if (!(arg7 & 0x20)) {
                    arg3->y += pl->unk2C->unk38.y - pl->unk2C->unk44.y;
                    arg4->y += pl->unk2C->unk38.y - pl->unk2C->unk44.y;
                }
                sp10[0] = arg0->x - pl->act.unk34.x;
                sp10[1] = arg0->z - pl->act.unk34.z;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = func_801496C8(func_80147460(sp10[1], sp10[0]) -
                                    (pl->unk2C->unk38.y - pl->unk2C->unk44.y));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                arg0->x = sp10[0] + pl->act.unk34.x;
                arg0->z = sp10[1] + pl->act.unk34.z;
            }
            if (pl->unk2C->unk38.x != pl->unk2C->unk44.x) {
                sp30.x = arg0->x - pl->act.unk34.x;
                sp30.y = arg0->y - pl->act.unk34.y;
                sp30.z = arg0->z - pl->act.unk34.z;
                func_8014915C(&sp30, &sp30, -pl->unk2C->unk38.y, 1);
                sp10[0] = sp30.y;
                sp10[1] = sp30.z;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = func_801496C8(func_80147460(sp10[1], sp10[0]) +
                                    (pl->unk2C->unk38.x - pl->unk2C->unk44.x));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                sp30.y = sp10[0];
                sp30.z = sp10[1];
                func_8014915C(&sp30, &sp30, pl->unk2C->unk38.y, 1);
                arg0->x = pl->act.unk34.x + sp30.x;
                arg0->y = pl->act.unk34.y + sp30.y;
                arg0->z = pl->act.unk34.z + sp30.z;
            }
            if (pl->unk2C->unk38.z != pl->unk2C->unk44.z) {
                sp30.x = arg0->x - pl->act.unk34.x;
                sp30.y = arg0->y - pl->act.unk34.y;
                sp30.z = arg0->z - pl->act.unk34.z;
                func_8014915C(&sp30, &sp30, -pl->unk2C->unk38.y, 1);
                sp10[0] = sp30.x;
                sp10[1] = sp30.y;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = func_801496C8(func_80147460(sp10[1], sp10[0]) +
                                    (pl->unk2C->unk38.z - pl->unk2C->unk44.z));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                sp30.x = sp10[0];
                sp30.y = sp10[1];
                func_8014915C(&sp30, &sp30, pl->unk2C->unk38.y, 1);
                arg0->x = pl->act.unk34.x + sp30.x;
                arg0->y = pl->act.unk34.y + sp30.y;
                arg0->z = pl->act.unk34.z + sp30.z;
            }
        } else if (pl->unk2C != 0) {
            if (pl->unk2C->unk38.y != pl->unk2C->unk44.y) {
                func_801490AC(arg2, arg2, pl->unk2C->unk38.y - pl->unk2C->unk44.y);
                if (arg7 & 0x4000) {
                    D_801ED3E0.w = pl->unk2C->unk38.y - pl->unk2C->unk44.y;
                    func_80148C3C(&sp20, &D_801ED3E0);
                    func_801488C0(arg5, &sp20, arg5);
                } else if (arg6 != 0) {
                    arg3->y += pl->unk2C->unk38.y - pl->unk2C->unk44.y;
                    arg4->y += pl->unk2C->unk38.y - pl->unk2C->unk44.y;
                }
            }
            axis = 10;
            n = 0;
            for (i = 0; i < 3; i++) {
                if ((&pl->unk2C->unk38.x)[i] == (&pl->unk2C->unk44.x)[i]) {
                    sp10[n++] = (&arg0->x)[i] - (&pl->act.unk34.x)[i];
                } else {
                    axis = i;
                }
            }
            if (axis != 10) {
                sp30.x = arg0->x - pl->act.unk34.x;
                sp30.y = arg0->y - pl->act.unk34.y;
                sp30.z = arg0->z - pl->act.unk34.z;
                func_8014915C(&sp30, &sp30, (&pl->unk2C->unk38.x)[axis] - (&pl->unk2C->unk44.x)[axis], axis);
                arg0->x = pl->act.unk34.x + sp30.x;
                arg0->y = pl->act.unk34.y + sp30.y;
                arg0->z = pl->act.unk34.z + sp30.z;
            }
        }
    }
}

/* Steer Euler angle arg1 toward its target the short way round, by at most
 * the behaviour block's turn rate and by the whole remaining difference
 * (halved for mode 1's divisor of 2) once that is smaller.
 *
 * Each step is one assignment with the choice inside it.  Written as an
 * if/else over two assignments the store address is not held in its own
 * register across the second func_8014944C call (the ROM's $s0 = $s3 copy in
 * the branch's delay slot) and the function comes out 4 words long. */
void func_80160228(Actor *arg0, s32 arg1) {
    f32 div;
    f32 cur;

    div = 1.0f;
    if (arg0->unkD0->unk24[arg1] == 1) {
        div = 2.0f;
    }
    (&arg0->unk84.x)[arg1] = func_801496C8((&arg0->unk84.x)[arg1]);
    if (func_8014944C((&arg0->unk78.x)[arg1], (&arg0->unk84.x)[arg1]) <= 0.01) {
        (&arg0->unk78.x)[arg1] = (&arg0->unk84.x)[arg1];
    } else {
        cur = (&arg0->unk78.x)[arg1];
        if (cur < (&arg0->unk84.x)[arg1]) {
            if ((&arg0->unk84.x)[arg1] - cur > 3.141592654) {
                (&arg0->unk78.x)[arg1] =
                    cur - ((arg0->unkD0->unk28 > func_8014944C(cur, (&arg0->unk84.x)[arg1]) / div)
                               ? func_8014944C((&arg0->unk78.x)[arg1], (&arg0->unk84.x)[arg1]) / div
                               : arg0->unkD0->unk28);
            } else {
                (&arg0->unk78.x)[arg1] =
                    cur + ((arg0->unkD0->unk28 > func_8014944C(cur, (&arg0->unk84.x)[arg1]) / div)
                               ? func_8014944C((&arg0->unk78.x)[arg1], (&arg0->unk84.x)[arg1]) / div
                               : arg0->unkD0->unk28);
            }
        } else if ((&arg0->unk84.x)[arg1] < cur) {
            if (cur - (&arg0->unk84.x)[arg1] > 3.141592654) {
                (&arg0->unk78.x)[arg1] =
                    cur + ((arg0->unkD0->unk28 > func_8014944C(cur, (&arg0->unk84.x)[arg1]) / div)
                               ? func_8014944C((&arg0->unk78.x)[arg1], (&arg0->unk84.x)[arg1]) / div
                               : arg0->unkD0->unk28);
            } else {
                (&arg0->unk78.x)[arg1] =
                    cur - ((arg0->unkD0->unk28 > func_8014944C(cur, (&arg0->unk84.x)[arg1]) / div)
                               ? func_8014944C((&arg0->unk78.x)[arg1], (&arg0->unk84.x)[arg1]) / div
                               : arg0->unkD0->unk28);
            }
        }
    }
    (&arg0->unk78.x)[arg1] = func_801496C8((&arg0->unk78.x)[arg1]);
}

/* Accelerate the actor by arg1 along its own heading and cap the ground
 * (XZ) speed at arg2.
 *
 * The XZ length is written back into arg1.  The ROM keeps it in $f22 -- a
 * callee-saved register although no call follows, and the one arg1 lived in
 * -- and a separate local lands in $f0 with the two parameters swapped
 * between $f20 and $f22 (36/93). */
void func_8016049C(Actor *arg0, f32 arg1, f32 arg2) {
    f32 ang;

    ang = arg0->unk78.y;
    arg0->unk58.x += arg1 * sinf(ang);
    arg0->unk58.z += arg1 * cosf(ang);
    arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                        arg0->unk58.z * arg0->unk58.z);
    if (!(arg0->unk28 & 0x1000000)) {
        arg1 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.z * arg0->unk58.z);
        if (arg2 < arg1) {
            arg0->unk58.x *= arg2 / arg1;
            arg0->unk58.z *= arg2 / arg1;
            arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                                arg0->unk58.z * arg0->unk58.z);
        }
    }
}

/* Accelerate the actor by arg1 along the way it faces -- its quaternion when
 * flag 0x4000 says it has one, otherwise pitch then yaw -- and cap the speed
 * at arg2.  func_80160728 is defined below this, so here it is a real call.
 *
 * `v.y = v.x = 0.0f`: the ROM stores the zero from an FP register, x first
 * (mtc1 $zero,$f0 / swc1 0x10 / swc1 0x14).  Two plain statements store
 * $zero directly, and the chain the other way round stores y first.  The yaw
 * is read before the pitch call and held in $f20 across it. */
void func_80160610(Actor *arg0, f32 arg1, f32 arg2) {
    Vec3f v;
    f32 ang;

    v.y = v.x = 0.0f;
    v.z = 1.0f;
    if (arg0->unk28 & 0x4000) {
        func_801499A0(&v, &v, &arg0->unk9C);
    } else {
        ang = arg0->unk78.y;
        func_8014915C(&v, &v, arg0->unk78.x, 0);
        func_801490AC(&v, &v, ang);
    }
    v.x *= arg1;
    v.y *= arg1;
    v.z *= arg1;
    arg0->unk58.x += v.x;
    arg0->unk58.y += v.y;
    arg0->unk58.z += v.z;
    func_80160728(arg0, arg2);
}

/* Refresh the actor's speed (unk74) from its velocity and, unless flag
 * 0x1000000 exempts it, scale the velocity down to arg1.  The three divides
 * are written out: the ROM re-reads unk74 for the second and third.
 *
 * This and func_80160830 are `__inline` without `static`: both exist here out
 * of line and are open-coded in func_80160920, func_80160B6C and
 * func_80160CC4 below, while func_80160610 above them makes a real call. */
__inline void func_80160728(Actor *arg0, f32 arg1) {
    arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                        arg0->unk58.z * arg0->unk58.z);
    if (!(arg0->unk28 & 0x1000000) && arg1 < arg0->unk74) {
        arg0->unk58.x *= arg1 / arg0->unk74;
        arg0->unk58.y *= arg1 / arg0->unk74;
        arg0->unk58.z *= arg1 / arg0->unk74;
        arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                            arg0->unk58.z * arg0->unk58.z);
    }
}

/* The ground-plane form: only the XZ speed is tested and only x and z are
 * scaled, by arg1 over the 3D speed already in unk74. */
__inline void func_80160830(Actor *arg0, f32 arg1) {
    if (!(arg0->unk28 & 0x1000000) &&
        arg1 < sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.z * arg0->unk58.z)) {
        arg0->unk58.x *= arg1 / arg0->unk74;
        arg0->unk58.z *= arg1 / arg0->unk74;
        arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                            arg0->unk58.z * arg0->unk58.z);
    }
}

/* The same push along an arbitrary orientation, capped in 3D (arg4) or on
 * the ground plane; both caps are open-coded here. */
void func_80160920(Actor *arg0, f32 arg1, f32 arg2, Quat *arg3, s32 arg4) {
    Vec3f v;

    v.y = v.x = 0.0f;
    v.z = 1.0f;
    func_801499A0(&v, &v, arg3);
    v.x *= arg1;
    v.y *= arg1;
    v.z *= arg1;
    arg0->unk58.x += v.x;
    arg0->unk58.y += v.y;
    arg0->unk58.z += v.z;
    if (arg4 != 0) {
        func_80160728(arg0, arg2);
    } else {
        func_80160830(arg0, arg2);
    }
}

/* Push arg1 by arg2 along arg0's heading, capped at arg3 in 3D ... */
void func_80160B6C(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3) {
    arg1->unk58.x += arg2 * sinf(arg0->unk78.y);
    arg1->unk58.z += arg2 * cosf(arg0->unk78.y);
    func_80160728(arg1, arg3);
}

/* ... and capped on the ground plane only. */
void func_80160CC4(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3) {
    arg1->unk58.x += arg2 * sinf(arg0->unk78.y);
    arg1->unk58.z += arg2 * cosf(arg0->unk78.y);
    func_80160830(arg1, arg3);
}

/* Is arg1 within arg2 radians of straight ahead of arg0?  func_80149428
 * leaves the XZ offset in d, func_80147460 turns it into a bearing. */
s32 func_80160E00(Actor *arg0, Actor *arg1, f32 arg2) {
    Vec3f d;

    func_80149428(&d, &arg1->unk34, &arg0->unk34);
    if (func_8014944C(arg0->unk78.y, func_801496C8(func_80147460(d.x, d.z))) < arg2) {
        return 1;
    }
    return 0;
}

/* The same test against a bare position. */
s32 func_80160E80(Actor *arg0, Vec3f *arg1, f32 arg2) {
    Vec3f d;

    func_80149428(&d, arg1, &arg0->unk34);
    if (func_8014944C(arg0->unk78.y, func_801496C8(func_80147460(d.x, d.z))) < arg2) {
        return 1;
    }
    return 0;
}

/* Once a frame, after the actors have moved: Glover's two feelers, the
 * states in which Glover and the ball are tied to each other or to what holds
 * them, the ball's drag on a floor, and the camera's target, height and
 * sideways lead.
 *
 * ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0d (the pad
 * behind a multiply hoisted out of a `j`).  Both sites are in the ball's
 * drag, one per axis of VEC_SCALE_XZ(&D_8029F978.unk58, MIN(1.6 - d, 0.9)):
 *
 *     80161B08  mul.d  $f6,$f0,$f2        80161B60  mul.d  $f0,$f0,$f2
 *     80161B0C  j      0x80161B1C         80161B64  j      0x80161B74
 *     80161B10   nop                      80161B68   nop
 *     80161B14  nop      <- the pad       80161B6C  nop      <- the pad
 *     80161B18  mul.d  $f6,$f0,$f8        80161B70  mul.d  $f0,$f0,$f4
 *
 * Without the rule the function is two words short (1238 for 1240).
 *
 *  - two scratch floats: `f` ($f6: the stacking height, then the camera's
 *    angle off the back) and `d` ($f4: everything else).  The ball's drag
 *    takes ABS() of the dot product itself, so the ?: writes `d` in place
 *    (neg.s $f4,$f4); through a variable it goes by way of $f0.
 *  - `|= 1`, the VSUB, `&= ~0x18` in that order: flow drops the first of two
 *    stores to one address unless a load stands between them, and the ROM
 *    has both.
 *  - VCOPY of `&...unk58[i].unk00`, and VEC_SCALE_XZ for the two x/z scales:
 *    index first in the addu, and the x address held in a register.
 *  - the camera's two height steps compare `half > step`, so half is
 *    evaluated first; the second tests `y > unk0EC`, which is why y's
 *    address and not unk0EC's is the one formed there. */
void func_80160EFC(void) {
    Vec3f sp10;
    Vec3f sp20;
    Quat sp30;
    s32 i;
    f32 f;
    f32 d;
    f32 max;
    f32 len;

    D_8028F9C8.unk004.unk40 = D_8028F9C8.unk004.unk34;
    if (D_801E7530[0].unk01 >= 0x2E) {
        return;
    }
    sp10.x = sp10.y = 0.0f;
    sp10.z = 5.0f;
    func_801490AC(&sp10, &sp10, D_802902D8.unk78.y);
    VADD(&D_8028FBD8.unk030.unk34, &D_802902D8.unk34, &sp10);
    sp10.x = 0.0f;
    sp10.z = 18.0f;
    sp10.y = D_801EEB68;
    func_801490AC(&sp10, &sp10, D_802902D8.unk78.y);
    VADD(&D_8028FBD8.unk114.unk34, &D_802902D8.unk34, &sp10);
    if (D_802902D8.unkD4->unk04 == 0x19) {
        if (D_8028FBD8.unk12 < 0xC) {
            for (i = 0; i < 4; i++) {
                D_8028FBD8.unk4D4[i] = D_802902D8.unkD8->unk000[i];
            }
        } else {
            for (i = 0; i < 4; i++) {
                if (D_802902D8.unkD8->unk000[i] != NULL && D_802902D8.unkD8->unk000[i] != D_8028FBD8.unk4D4[i]) {
                    func_80167604(0x1B);
                    break;
                }
            }
        }
        D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
    }
    if (D_802902D8.unkD4->unk04 == 0x14) {
        func_80149318(&D_802902D8.unk34, &D_8029F978.unk34);
        f = D_8029F978.unkD8->unk058[0].unk18 + D_802902D8.unkD8->unk058[0].unk18 + 2.0;
        if (D_802902D8.unk34.y - D_8029F978.unk34.y < f) {
            D_802902D8.unk34.y = D_8029F978.unk34.y + f - 5.0;
            if (D_8029F978.unk58.y > 0.0f) {
                D_802902D8.unk58.y = D_8029F978.unk58.y * 1.2;
            } else {
                D_802902D8.unk58.y = 0.0f;
            }
        }
    }
    if (D_8029F468.unk1E == 1) {
        D_8029F468.unk18 = 0;
        if (D_8029F468.unk14 == -1) {
            if (D_8029F468.unk04->actor.unk20 == 0x1E) {
                func_80149318(&D_8029F468.unk04->actor.unk34, &D_8029F978.unk34);
                func_80149318(&D_8029F978.unk58, &D_8029F468.unk04->actor.unk58);
                D_8029F468.unk04->actor.unk58.y = D_8029F978.unk58.y;
                D_8029F468.unk04->actor.unk34.y =
                    D_8029F978.unk34.y + D_8029F978.unkD8->unk058[0].unk18 +
                    D_8029F468.unk04->actor.unkD8->unk058[0].unk18 - D_8029F468.unk04->actor.unkD8->unk058[0].unk00.y - 5.0f;
            } else {
                func_801490AC(&sp20, &D_8029F468.unk08, D_8029F468.unk04->actor.unk78.y);
                VADD(&sp10, &D_8029F468.unk04->actor.unk34, &sp20);
                VSUB(&sp20, &D_8029F978.unk34, &sp10);
                VSCALE(&sp20, 0.5);
                VSUB(&D_8029F978.unk34, &D_8029F978.unk34, &sp20);
            }
        } else {
            VCOPY(&D_8029F978.unk34, &D_8029F468.unk04->actor.unkD8->unk058[D_8029F468.unk14].unk00);
            func_801499A0(&sp10, &D_8029F468.unk08, &D_8029F468.unk04->actor.unk9C);
            VADD(&D_8029F978.unk34, &D_8029F978.unk34, &sp10);
            VADD(&D_8029F978.unk34, &D_8029F978.unk34, &D_8029F468.unk04->actor.unk58);
        }
        if (D_8029F468.unk04->actor.unk20 == 0x1C) {
            func_80149568(&sp20);
            func_801B10B8(&D_8029F978, &sp20, -3.0f, 0.5f);
            if (func_80148E48(&D_8029F978.unk34, &D_8029F468.unk04->actor.unk34) <
                D_8029F468.unk04->actor.unk30 - 4.0f) {
                D_8029F468.unk1E = 5;
                D_8029F978.unk28 |= 1;
                VSUB(&D_8029F978.unk58, &D_8029F978.unk34, &D_8029F978.unk40);
                D_8029F978.unk28 &= ~0x18;
            }
        } else {
            D_801ED3E0.w = D_8029F468.unk04->actor.unk78.y - D_8029F468.unk110.y;
            func_80148C3C(&sp30, &D_801ED3E0);
            func_801488C0(&D_8029F978.unk9C, &sp30, &D_8029F978.unk9C);
        }
    }
    if (D_8028FBD8.unk16 == 3 || D_8028FBD8.unk16 == 4) {
        if (D_8028FBD8.unk16 == 3) {
            func_80173CE8(2);
            D_8028FBD8.unk00 = 2;
            D_802902D8.unk84.y = D_8028FBD8.unk4F0->unk78.y;
        }
        if (D_8028FBD8.unk500 == -1) {
            if (D_8028FBD8.unk4F0->unk28 & 0x4000) {
                func_801499A0(&sp20, &D_8028FBD8.unk4F4, &D_8028FBD8.unk4F0->unk9C);
            } else {
                func_801490AC(&sp20, &D_8028FBD8.unk4F4, D_8028FBD8.unk4F0->unk78.y);
            }
            VADD(&sp10, &D_8028FBD8.unk4F0->unk34, &sp20);
            VSUB(&sp20, &D_802902D8.unk34, &sp10);
            if (D_8028FBD8.unk16 != 4) {
                VSCALE(&sp20, 0.5);
            }
            VSUB(&D_802902D8.unk34, &D_802902D8.unk34, &sp20);
        } else {
            VCOPY(&D_802902D8.unk34, &D_8028FBD8.unk4F0->unkD8->unk058[D_8028FBD8.unk500].unk00);
            func_801499A0(&sp10, &D_8028FBD8.unk4F4, &D_8028FBD8.unk4F0->unk9C);
            VADD(&D_802902D8.unk34, &D_802902D8.unk34, &sp10);
        }
        D_802902D8.unk58 = D_8028FBD8.unk4F0->unk58;
    }
    if (((D_802902D8.unkD4->unk04 == 3) | (D_802902D8.unkD4->unk04 == 0xC)) || D_802902D8.unkD4->unk04 == 0xF) {
        func_801B182C();
    }
    if ((D_802902D8.unkD4->unk04 == 0xB) | (D_802902D8.unkD4->unk04 == 0x2B)) {
        func_801B1E70();
        D_8029F978.unk58 = D_802902D8.unk58;
    }
    if (D_802902D8.unkD4->unk04 == 0xE) {
        func_80149318(&D_802902D8.unk34, &D_8029F978.unk34);
        func_80149318(&D_802902D8.unk58, &D_8029F978.unk58);
        if (D_8029F468.unk104 == 0 && D_801FAA90[D_80202218].unk004 < 5.0f) {
            VEC_SCALE_XZ(&D_8029F978.unk58, 0.7);
        }
        d = D_8029F978.unk34.y - 6.0 + D_8029F978.unkD8->unk058[0].unk18;
        if (D_802902D8.unk34.y < d) {
            D_802902D8.unk34.y = d;
            if (D_802902D8.unk58.y < 0.0f) {
                D_802902D8.unk58.y = 0.0f;
            }
        }
    } else if (D_8028F9C8.unk1A4 != 0 &&
               (D_8028F9C8.unk100 != &D_802902D8.unk34 || D_802902D8.unkD4->unk04 != 0xB)) {
        func_80148D0C(&D_8028F9C8.unk004.unk34, D_8028F9C8.unk108, 0.4f);
    }
    if (D_8029F978.unk74 != 0.0f && D_8029F978.unkD8->unk189 == 0 &&
        ((D_802902D8.unkD4->unk04 != 3) & (D_802902D8.unkD4->unk04 != 0xE)) && D_8029F978.unkD8->unk188 != 0 &&
        D_8029F978.unkD8->unk000[0] != NULL && D_8029F978.unkD8->unk000[0]->unk00.y > 0.9) {
        d = ABS(VDOT(&D_8029F978.unk58, &D_8029F978.unkD8->unk000[0]->unk00));
        d /= D_8029F978.unk74;
        VEC_SCALE_XZ(&D_8029F978.unk58, MIN(1.6 - d, 0.9));
    }
    if (D_8028F9C8.unk1A4 != 0) {
        func_80165230();
        if (D_8028F9C8.unk12C == 0 && D_8028F9C8.unk1B8 == 0) {
            if (D_8028F9C8.unk100 == &D_802902D8.unk34 && func_801B2AF0()) {
                D_8028F9C8.unk100 = &D_8029F978.unk34;
                D_8028F9C8.unk108 = &D_8029F978.unk58;
            } else if (D_8028F9C8.unk100 == &D_8029F978.unk34 &&
                       ((D_802902D8.unkD4->unk04 == 0xB) | (D_802902D8.unkD4->unk04 == 0x10))) {
                D_8028F9C8.unk100 = &D_802902D8.unk34;
                D_8028F9C8.unk108 = &D_802902D8.unk58;
            }
            if ((D_8028F9C8.unk100 == &D_802902D8.unk34 || D_8028F9C8.unk100 == &D_8029F978.unk34) &&
                D_802902D8.unkD4->unk04 == 0xE) {
                D_8028F9C8.unk0EC = D_8029F978.unk34.y + (D_802902D8.unk34.y - D_8029F978.unk34.y) / 2.0f;
            } else {
                D_8028F9C8.unk0EC = D_8028F9C8.unk100->y + D_8028F9C8.unk0E8;
            }
            D_8028F9C8.unk0E8 = D_8028F9C8.unk000 / 11.0f;
            if (D_8028F9C8.unk004.unk34.y < D_8028F9C8.unk0EC) {
                D_8028F9C8.unk004.unk34.y +=
                    (D_8028F9C8.unk174 / 2.0f > (D_8028F9C8.unk0EC - D_8028F9C8.unk004.unk34.y) / 3.0f)
                        ? (D_8028F9C8.unk0EC - D_8028F9C8.unk004.unk34.y) / 3.0f
                        : D_8028F9C8.unk174 / 2.0f;
            }
            if (D_8028F9C8.unk004.unk34.y > D_8028F9C8.unk0EC) {
                D_8028F9C8.unk004.unk34.y -=
                    (D_8028F9C8.unk174 / 2.0f > (D_8028F9C8.unk004.unk34.y - D_8028F9C8.unk0EC) / 3.0f)
                        ? (D_8028F9C8.unk004.unk34.y - D_8028F9C8.unk0EC) / 3.0f
                        : D_8028F9C8.unk174 / 2.0f;
            }
            D_8028F8E0.unk58.y *= 0.8;
            if (D_8028F9C8.unk1B4 != 0 && D_801E7530[0].unk12 == 0) {
                if (D_802902D8.unkD4->unk04 != 0x14) {
                    d = func_801494CC(D_8028F8E0.unk78.y, func_801496C8(D_802902D8.unk78.y + 3.141592654));
                } else {
                    d = func_801494CC(D_8028F8E0.unk78.y, D_802902D8.unk78.y);
                }
                f = ABS(3.141592654 - ABS(d));
                if (f < 0.4 || f > 2.741592654) {
                    D_8028F9C8.unk180 = 0.0f;
                } else if ((f > 0.5 && f < 2.641592654) || (f < 2.641592654 && f > 0.5)) {
                    if (d > 0.0f) {
                        D_8028F9C8.unk180 = MIN(D_8028F9C8.unk000 / 10.0f, 40.0f);
                    } else {
                        D_8028F9C8.unk180 = MAX(-40.0f, -D_8028F9C8.unk000 / 10.0f);
                    }
                }
                d = (D_8028F9C8.unk180 - D_8028F9C8.unk17C) / 10.0f;
                if (d > 0.0f) {
                    d = MIN(d, 0.5);
                } else {
                    d = MAX(-0.5, d);
                }
                D_8028F9C8.unk184 = (D_8028F9C8.unk184 + d) * 0.6;
                D_8028F9C8.unk17C += D_8028F9C8.unk184;
                sp10.x = D_8028F9C8.unk17C;
                sp10.y = 0.0f;
                sp10.z = 0.0f;
                func_801490AC(&sp10, &sp10, D_8028F8E0.unk78.y);
            } else {
                sp10.x = sp10.y = sp10.z = 0.0f;
            }
        } else {
            sp10.x = sp10.y = sp10.z = 0.0f;
        }
        if (D_8028F9C8.unk1B8 == 0) {
            func_80149428(&sp20, D_8028F9C8.unk100, &D_8028F9C8.unk004.unk34);
            func_8014932C(&sp20, &sp10);
            if (D_8028F9C8.unk178 != 0) {
                D_8028F9C8.unk178--;
            } else if (D_8028F9C8.unk174 < 20.0f) {
                D_8028F9C8.unk174 += MIN((20.0f - D_8028F9C8.unk174) / 8.0f, 1.0f);
            }
            max = D_8028F9C8.unk174;
            len = sqrtf(sp20.x * sp20.x + sp20.z * sp20.z);
            if (max < len) {
                func_80148D50(&D_8028F9C8.unk004.unk34, &sp20, max / len);
            } else {
                func_8014932C(&D_8028F9C8.unk004.unk34, &sp20);
            }
        }
        D_8028F9C8.unk1B4 = 1;
    }
}

/* An actor has touched a surface: if the surface carries a live trigger that
 * applies to this kind of actor in Glover's current state, arm it in the
 * actor's stats block (and in Glover's and the ball's when one stands in for
 * the other) and play the trigger sound.  Returns whether it fired.
 *
 * Glover is D_802902D8 and the ball D_8029F978, both actor records, and the
 * ROM says the words this function reaches are their members rather than
 * free-standing globals: `D_802902D8.unk28 &= ~0x40` forms the address once
 * and uses 0($v0) twice, and D_802902D8.unkD4 is re-read after the word
 * store through it at 0x801624F0, which a bare scalar pointer would survive.
 * func_8015C4C8 is open-coded at 0x801622A4. */
s32 func_8016225C(Actor *arg0, Surf *arg1) {
    Trig *t;

    if (arg1->unk4C != 0) {
        if (arg1->unk4C->unk0E != 1) {
            return 0;
        }
        t = arg1->unk4C;
        if ((arg0->unk20 == 1 && (t->unk0C & 2) && !func_8015C4C8() &&
             D_802902D8.unkD4->unk04 != 0x14 && D_802902D8.unkD4->unk04 != 6) ||
            (arg0->unk20 == 2 &&
             (((t->unk0C & 1) && D_802902D8.unkD4->unk04 != 5 && D_802902D8.unkD4->unk04 != 3) ||
              (D_802902D8.unkD4->unk04 == 3 && (t->unk0C & 8)))) ||
            ((t->unk0C & 4) && arg0->unk20 != 3 && arg0->unk20 != 4)) {
            if (arg0 == &D_8029F978) {
                switch (D_802902D8.unkD4->unk04) {
                case 0xE:
                    func_80167604(9);
                    D_802902D8.unk28 &= ~0x40;
                    break;
                case 0x14:
                    func_80167604(1);
                    D_8029F978.unk2C = 0;
                    break;
                }
            } else if (arg0 == &D_802902D8) {
                D_80290188[21] = 0;
                D_802902D8.unk26 = 100;
            }
            if (D_802902D8.unkD4->unk04 == 3 && (arg0 == &D_802902D8 || arg0 == &D_8029F978)) {
                if (D_802902D8.unkD4->unk0C != 0) {
                    return 0;
                }
                if (D_8029F978.unkD4->unk0C != 0) {
                    return 0;
                }
                D_802902D8.unkD4->unk0C = t;
                D_802902D8.unkD4->unk03 = t->unk10;
                D_8029F978.unkD4->unk0C = t;
                D_8029F978.unkD4->unk03 = t->unk10;
            } else {
                if (t->unk0C & 0x40) {
                    D_8028FBD8.unk504 = t->unk10 + t->unk12;
                    if (arg0 == &D_802902D8) {
                        D_8029F978.unkD4->unk0C = t;
                        D_8029F978.unkD4->unk03 = t->unk10 + 1;
                    } else if (arg0 == &D_8029F978) {
                        D_802902D8.unkD4->unk0C = t;
                        D_802902D8.unkD4->unk03 = t->unk10 + 1;
                    }
                }
                arg0->unkD4->unk0C = t;
                arg0->unkD4->unk03 = t->unk10;
            }
            func_80178134(0x13D, &arg0->unk34, 100, 0x80);
            return 1;
        }
    }
    return 0;
}

/* Free the actor's sub-blocks selected by arg1, one bit each.  `__inline`
 * without `static`: func_801627AC carries a copy with arg1 = 0x1F folded
 * through, so all five frees there are unconditional. */
__inline void func_801625F0(Actor *arg0, s32 arg1) {
    if (arg0->unkC8 != 0) {
        func_80141720(&arg0->unk1C);
    }
    if (arg1 & 1) {
        func_80141720(&arg0->unkD0);
    }
    if (arg1 & 2) {
        func_80141720(&arg0->unkD8);
    }
    if (arg1 & 4) {
        func_80141720(&arg0->unkDC);
    }
    if (arg1 & 8) {
        func_80141720(&arg0->unkCC);
    }
    if (arg1 & 0x10) {
        func_80141720(&arg0->unkD4);
    }
}

/* Free the deform buffer of every node in a model tree, children first. */
void func_80162694(MdlNode *arg0) {
    if (arg0->unk34 != 0) {
        func_80162694(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_80162694(arg0->unk38);
    }
    func_80141720(&arg0->unk14->unk14);
}

/* Free every sprite of a model tree, logging each.  `__inline` without
 * `static`: func_801627AC carries a copy, and the format string is emitted
 * once, here. */
__inline void func_801626EC(MdlNode *arg0) {
    s32 i;

    if (arg0->sub != 0) {
        for (i = 0; i < arg0->nSub; i++) {
            func_80141720(&arg0->sub[i].unk04);
            func_80139D70(sprintf(D_8025D578, "Freeing sprite %d from %s\n", i, arg0->name));
        }
    }
    if (arg0->unk34 != 0) {
        func_801626EC(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_801626EC(arg0->unk38);
    }
}

/* Destroy an actor: unlink it, free all five sub-blocks, its model's sprites
 * and its unkE0 buffer, then the record itself.  arg0's address is taken for
 * that last free, so it lives in its home slot and is reloaded after every
 * call. */
void func_801627AC(Actor *arg0) {
    func_8015CB44(arg0);
    func_801625F0(arg0, 0x1F);
    if (arg0->unkC8 != 0) {
        if (arg0->unkC8->unk0C != 0) {
            func_801626EC(arg0->unkC8->unk0C);
        }
        func_80141720(&arg0->unkE0);
    }
    func_80141720(&arg0);
}

/* Push the actor by arg2 along the direction D_801ED3E0 (an axis and an
 * angle, the angle set here from arg4) tilted so that "up" is the surface
 * normal arg1.  A normal pointing straight down has no cross product to tilt
 * about, so it is a half turn about x with the angle mirrored.
 *
 * ax.w is assigned before ax.x: the period assembler pooled pi ahead of 1.0
 * (0x80107484, 0x80107488), and the order of the pool is the order of the
 * li.s macros in cc1's output. */
void func_801628F4(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5) {
    Quat q;
    Quat r;
    Quat ax;

    if (arg1->y == -1.0f) {
        D_801ED3E0.w = func_801496C8(6.283185308 - arg4);
        ax.w = 3.1415927f;
        ax.xyz.x = 1.0f;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        D_801ED3E0.w = arg4;
        func_801470F8((Vec3f *)&ax, arg1);
        func_80149604((Vec3f *)&ax);
        ax.w = func_80147114(arg1->y);
    }
    func_80148C3C(&q, &D_801ED3E0);
    func_80148C3C(&r, &ax);
    func_801488C0(&q, &r, &q);
    func_80160920(arg0, arg2, arg3, &q, arg5);
}

/* The same with the caller's own orientation in place of D_801ED3E0. */
void func_80162A38(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, Quat *arg4, s32 arg5) {
    Quat q;
    Quat r;
    Quat ax;

    q = *arg4;
    if (arg1->y == -1.0f) {
        ax.w = 3.1415927f;
        ax.xyz.x = 1.0f;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        func_801470F8((Vec3f *)&ax, arg1);
        func_80149604((Vec3f *)&ax);
        ax.w = func_80147114(arg1->y);
    }
    func_80148C3C(&r, &ax);
    func_801488C0(&q, &r, &q);
    func_80160920(arg0, arg2, arg3, &q, arg5);
}

/* Give the actor a random unit spin axis: three components in -10..10,
 * normalised by func_80149568. */
void func_80162B60(Actor *arg0) {
    arg0->unkAC.xyz.x = func_80147000(21) - 10;
    arg0->unkAC.xyz.y = func_80147000(21) - 10;
    arg0->unkAC.xyz.z = func_80147000(21) - 10;
    func_80149568(&arg0->unkAC.xyz);
}

