/*
 * code_801B6370 -- vram 0x801B6370-0x801B7B40, 10 functions, 6096 bytes.
 *
 * Object 12 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 48, ROM 0xCCC0..0xCDB0
 * (vram 0x8010BCC0..0x8010BDB0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BCE4 is referenced by func_801B6370 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B6370.  FILL -- 12 bytes at 0x801B6364.
 *
 * UPPER SEAM 0x801B7B40.  FILL -- 12 bytes at 0x801B7B34, "ta$5" -- a ".idata$5" fragment.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * This is the particle system: func_801B6370 sets it up, func_801B66D4 makes
 * a particle, and the functions behind them throw rings and bursts of them.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The particle kinds, 0x14 bytes each, indexed by Pcl.unkE5 (func_801B66D4
 * stores its first argument there, clamped to 0x17). func_801B66D4 reads the
 * first five members: +0x00 into act.unk28, +0x04 plus a func_80147000 roll
 * of +0x06 into unkE6, +0x08 into act.unk30, +0x0C into the scale. +0x10 is
 * the kind a dying particle is replaced by (func_801B6A78); 0x18 means none. */
typedef struct PclKind {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ u16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ s32 unk10;
} PclKind; /* 0x14 */


/* An actor's collision block, as far as this file reaches into it: the
 * two radii of its first sphere, +0x70 and +0x74 (swc1 at 0x801B6A2C/30). */
struct ActCol {
    /* 0x00 */ u8  pad00[0x58];
    /* 0x58 */ Hit unk58[8];
};

/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 48, ROM 0xCCC0..0xCDB0,
 * declared as a ".rodata, code_801B6370" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * Inside an owned block the order of the units in this .c is the order of
 * the bytes: the functions are listed ASCENDING BY RODATA ADDRESS. There
 * is no GLOBAL_ASM left in this file.
 *
 * The head of the run is the unreferenced "$Revision:" pair every source file
 * in this ROM emits, written as the two `#ident` lines it came from: cc1 puts
 * them at the head of .rdata, unlabelled and unaligned, 0x24 bytes
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* One animated texture of the particle system: a base name, the number of
 * frames and the frames' pictures. 0x10 bytes, 38 of them at 0x801F1B24
 * (`slti $v0,$s5,0x26` at 0x801B6534). Two other files step over the table by
 * the same stride and hand &unk00 to func_80141720 (their Unk801F1B24 names
 * only that member). */
typedef struct PclTex {
    /* 0x00 */ s32 *unk00;          /* the frames: sw at 0x801B6470; indexed at 0x801B6508 */
    /* 0x04 */ s16  unk04;          /* how many: lh at 0x801B63D4, sh at 0x801B6438 */
    /* 0x06 */ s16  unk06;          /* set when unk04 is given and not to be counted: lh at 0x801B63C8 */
    /* 0x08 */ char unk08[8];       /* the base name, sprintf's %s: 0x801B63F8 */
} PclTex; /* 0x10 */

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F1B20,
 * 0x801F20E4), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout. A variable holding zero is in .data because the source gave it an
 * explicit `= 0`.
 *
 * Set to turn particles off: func_801B66D4 makes none. */
s32 D_801F1B20 = 0;
/* The textures. The frames pointer is NULL in the ROM, and so is every
 * count but the one texture whose count is given (11: four frames of
 * "fardus", flagged in unk06 not to be counted); func_801B6370 fills the rest
 * in at start-up. src/code_80117020.c points sprites at [33] and [34], and
 * src/code_8010E0D0.c and src/code_8011C7F0.c release every [i].unk00. */
PclTex D_801F1B24[38] = {
    { NULL, 0, 0, "smoke" },
    { NULL, 0, 0, "smk" },
    { NULL, 0, 0, "plat" },
    { NULL, 0, 0, "ai_spl" },
    { NULL, 0, 0, "bstar" },
    { NULL, 0, 0, "glow" },
    { NULL, 0, 0, "newisp" },
    { NULL, 0, 0, "photon" },
    { NULL, 0, 0, "sfair" },
    { NULL, 0, 0, "fardus" },
    { NULL, 0, 0, "score" },
    { NULL, 4, 4, "fardus" },
    { NULL, 0, 0, "acard00" },
    { NULL, 0, 0, "ballg2" },
    { NULL, 0, 0, "popa" },
    { NULL, 0, 0, "popb" },
    { NULL, 0, 0, "egg" },
    { NULL, 0, 0, "tear" },
    { NULL, 0, 0, "p" },
    { NULL, 0, 0, "marble" },
    { NULL, 0, 0, "firea" },
    { NULL, 0, 0, "fireb" },
    { NULL, 0, 0, "splat" },
    { NULL, 0, 0, "heart" },
    { NULL, 0, 0, "star" },
    { NULL, 0, 0, "balls" },
    { NULL, 0, 0, "bubble" },
    { NULL, 0, 0, "glob" },
    { NULL, 0, 0, "eolgb" },
    { NULL, 0, 0, "eolcl" },
    { NULL, 0, 0, "trop00" },
    { NULL, 0, 0, "puff" },
    { NULL, 0, 0, "cross" },
    { NULL, 0, 0, "horn00" },
    { NULL, 0, 0, "note00" },
    { NULL, 0, 0, "ohno" },
    { NULL, 0, 0, "rgarib" },
    { NULL, 0, 0, "traj" },
};
/* What each kind's sprite animates from, indexed like D_801F1F04
 * (`sll $v1,$a0,4` at 0x801B6920); it sits directly behind the 38 textures,
 * whose records its entries point at. The pointer is a WidgetSub * (a frames
 * pointer and a count, the head of a PclTex), so each entry names a texture
 * record through a cast: the ROM has the record's address, 0x801F1B24 +
 * k * 0x10, in the word (raw in the old blob; the four zero words of entry 4
 * are a kind with no sprite). */
WidgetDesc D_801F1D84[24] = {
    { (WidgetSub *)&D_801F1B24[0], 0, 5, 160, 16, 32, 64, 1, 0 },
    { (WidgetSub *)&D_801F1B24[1], 32, 2, 160, 32, 96, 96, 1, 0 },
    { (WidgetSub *)&D_801F1B24[2], 0, 1, 128, 128, 32, 32, 0, 0 },
    { (WidgetSub *)&D_801F1B24[3], 0, 5, 248, 32, 54, 32, 1, 0 },
    { NULL, 0, 0, 0, 0, 0, 0, 0, 0 },
    { (WidgetSub *)&D_801F1B24[4], 0, 2, 255, 50, 96, 96, 1, 0 },
    { (WidgetSub *)&D_801F1B24[5], 16, 1, 255, 50, 96, 96, 1, 0 },
    { (WidgetSub *)&D_801F1B24[6], 16, 2, 255, 255, 64, 64, 1, 0 },
    { (WidgetSub *)&D_801F1B24[7], 0, 4, 255, 128, 80, 32, 1, 0 },
    { (WidgetSub *)&D_801F1B24[8], 0, 3, 255, 30, 128, 128, 1, 0 },
    { (WidgetSub *)&D_801F1B24[9], 32, 2, 200, 100, 112, 112, 1, 0 },
    { (WidgetSub *)&D_801F1B24[11], 0, 2, 255, 255, 96, 96, 1, 0 },
    { (WidgetSub *)&D_801F1B24[8], 0, 5, 255, 100, 128, 64, 1, 0 },
    { (WidgetSub *)&D_801F1B24[37], 0, 7, 128, 128, 32, 32, 1, 0 },
    { (WidgetSub *)&D_801F1B24[14], 0, 5, 255, 255, 64, 100, 0, 0 },
    { (WidgetSub *)&D_801F1B24[15], 0, 5, 255, 0, 2, 200, 1, 0 },
    { (WidgetSub *)&D_801F1B24[18], 0, 4, 255, 255, 64, 64, 1, 0 },
    { (WidgetSub *)&D_801F1B24[22], 16, 2, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&D_801F1B24[23], 16, 5, 255, 0, 64, 128, 1, 0 },
    { (WidgetSub *)&D_801F1B24[24], 0, 5, 255, 0, 64, 16, 1, 0 },
    { (WidgetSub *)&D_801F1B24[26], 0, 0, 155, 155, 32, 32, 1, 0 },
    { (WidgetSub *)&D_801F1B24[31], 0, 5, 255, 0, 48, 0, 1, 0 },
    { (WidgetSub *)&D_801F1B24[37], 0, 5, 255, 0, 32, 32, 1, 0 },
    { (WidgetSub *)&D_801F1B24[10], 0, 5, 255, 0, 64, 64, 1, 0 },
};
/* The kinds (see PclKind above). unk10 24 (0x18) is "none". */
PclKind D_801F1F04[24] = {
    { 0x0, 20, 0, 5.0f, 0.7f, 24 },
    { 0x0, 0, 0, 5.0f, 0.9f, 24 },
    { 0x1, 20, 0, 5.0f, 0.8f, 24 },
    { 0x1, 20, 0, 5.0f, 0.8f, 24 },
    { 0x1, 13, 6, 5.0f, 0.87f, 24 },
    { 0x800000, 0, 0, 5.0f, 0.7f, 24 },
    { 0x0, 30, 8, 5.0f, 0.7f, 24 },
    { 0x0, 18, 8, 5.0f, 1.0f, 24 },
    { 0x40000091, 30, 10, 7.0f, 0.8f, 5 },
    { 0x0, 12, 0, 5.0f, 0.8f, 24 },
    { 0x0, 0, 0, 5.0f, 0.8f, 24 },
    { 0x0, 0, 0, 5.0f, 0.8f, 24 },
    { 0x800000, 6, 0, 5.0f, 1.0f, 24 },
    { 0x40000010, 60, 0, 5.0f, 1.0f, 5 },
    { 0x0, 3, 0, 0.0f, 1.0f, 24 },
    { 0x0, 4, 0, 0.0f, 1.0f, 24 },
    { 0x1000000, 20, 0, 0.0f, 1.0f, 24 },
    { 0x800000, 0, 0, 0.0f, 0.0f, 24 },
    { 0x0, 14, 10, 0.0f, 0.8f, 24 },
    { 0x800000, 8, 0, 0.0f, 0.0f, 24 },
    { 0x0, 1000, 5, 0.0f, 1.0f, 24 },
    { 0x0, 10, 5, 0.0f, 0.7f, 24 },
    { 0x0, 12, 0, 5.0f, 0.8f, 24 },
    { 0x0, 40, 0, 5.0f, 1.0f, 24 },
};

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8029FA80,
 * 0x802AA700), in the order include/variables.h declares them (address
 * order; the Makefile's COMM_IN_ORDER keeps it). The particles' ActBeh
 * records, one each: 120 * 0x50 bytes end where the pool begins, and the
 * pool, 120 * 0x120 bytes, ends at 0x802AA700 where code_801B7B40's block
 * begins. */
ActBeh D_8029FA80[120];
Pcl D_802A2000[120];

s32 func_80139CA0(char *name);
int sprintf(char *dst, const char *fmt, ...);

/* Sets the particle system up. Counts the frames of every texture whose
 * count is not given, by asking for "<name>01.bmp", "<name>02.bmp", ... until
 * one is missing; allocates one array for all the frames ("SFL_Tex") and
 * shares it out, binding each frame; then clears the 120 particles and gives
 * each its ActBeh.
 * `while (more == 1)`, not do-while: the 1 it is compared with is loaded in
 * the else arm (0x801B63E8), which is where loop.c leaves the invariant of a
 * loop entered at its test; a do-while's is hoisted to the top of the
 * function. The last loop counts in `n`: its counter is in $s1 like the two
 * frame counters, not in $s5 like `i`. */
void func_801B6370(void) {
    char name[0x100];
    s32 pic;
    s32 i;
    s32 n;
    s32 total;
    s32 more;

    total = 0;
    for (i = 0; i < 0x26; i++) {
        more = 1;
        if (D_801F1B24[i].unk06 != 0) {
            total += D_801F1B24[i].unk04;
        } else {
            n = 0;
            while (more == 1) {
                sprintf(name, "%s%02d.bmp", D_801F1B24[i].unk08, n + 1);
                func_8014FCF8((void **)&pic, func_80139CA0(name), 0);
                if (pic == 0) {
                    more = 0;
                } else {
                    n++;
                }
            }
            D_801F1B24[i].unk04 = n;
            total += n;
        }
    }
    D_801F1B24[0].unk00 = func_8013FCDC(total * 4, 0, "SFL_Tex");
    for (i = 0; i < 0x26; i++) {
        if (i != 0) {
            D_801F1B24[i].unk00 = D_801F1B24[i - 1].unk00 + D_801F1B24[i - 1].unk04;
        }
        if (D_801F1B24[i].unk04 != 0) {
            for (n = 0; n < D_801F1B24[i].unk04; n++) {
                sprintf(name, "%s%02d.bmp", D_801F1B24[i].unk08, n + 1);
                func_8014FCF8((void **)&pic, func_80139CA0(name), 1);
                D_801F1B24[i].unk00[n] = pic;
            }
        }
    }
    for (n = 0; n < 120; n++) {
        D_802A2000[n].unkE4 = 0;
        func_8013FBC0((u8 *)&D_802A2000[n].act, 0xE4);
        D_802A2000[n].act.unkD0 = &D_8029FA80[n];
        D_802A2000[n].act.unk20 = 3;
        D_802A2000[n].act.unk70 = 0.7f;
        D_802A2000[n].act.unkD0->unk1C = 1.0f;
        D_802A2000[n].act.unk28 = 5;
        D_802A2000[n].act.unkD0->unk00 = 0.0f;
        D_802A2000[n].act.unkD0->unk08 = 10.0f;
        D_802A2000[n].act.unkD0->unk20 = 0.9f;
        D_802A2000[n].act.unkD0->unk10 = 0.2f;
        D_802A2000[n].act.unkD0->unk14 = 0.1f;
        D_802A2000[n].act.unkD0->unk18 = D_802A2000[n].act.unk70;
        D_802A2000[n].act.unkD0->unk30 = 0.0f;
        D_802A2000[n].act.unk9C = D_801ED3D0;
        D_802A2000[n].act.unkBC.x = 1.0f;
        D_802A2000[n].act.unkBC.y = 1.0f;
        D_802A2000[n].act.unkBC.z = 1.0f;
        D_802A2000[n].unkE8.next = NULL;
    }
}

/* Makes a particle of the given kind at `pos`, moving by `vel`, and returns
 * it; NULL when particles are off, when the place is too far from the camera
 * (1500 units, except in level 0x28) or behind it, or when the pool is full.
 * `arg4` is a particle to reuse instead of taking a free one
 * (func_801B6A78 passes the dying one); `arg3` is the sprite the new one is
 * linked behind. Kinds from 0x17 up are kind 0x17 drawn with frame
 * kind - 0x17.
 * The four chained assignments are the ROM's store order (right to left):
 * unkD0->unk18 before unk70, unkE4 before unk22, unkE6 before unk24, and
 * the collision radii +0x74 before +0x70. */
Pcl *func_801B66D4(s32 kind, Vec3f *pos, Vec3f *vel, s32 arg3, s32 arg4) {
    Pcl *p = (Pcl *)arg4;
    s32 i;

    if (D_801F1B20 != 0) {
        return NULL;
    }
    if (D_801E7530[0].unk01 != 0x28) {
        if (func_80148EBC(&D_8028F8E0.unk34, pos) > 2250000.0f) {
            return NULL;
        }
    }
    if (!func_80160E80(&D_8028F8E0, pos, 3.1415927f)) {
        return NULL;
    }
    if (p == NULL) {
        i = 0;
        while (D_802A2000[i].unkE4 != 0) {
            i++;
        }
        if (i >= 0x78) {
            return NULL;
        }
        p = &D_802A2000[i];
    }
    p->act.unk58 = *vel;
    if (kind >= 0x17) {
        p->unkE5 = 0x17;
        p->act.unk58.y = 1.0f;
    } else {
        p->unkE5 = kind;
        p->unkE8.unk24.unk12 = 0;
    }
    p->act.unkC8 = NULL;
    p->act.unk78.x = 0.0f;
    p->act.unk78.y = 0.0f;
    p->act.unk78.z = 0.0f;
    p->act.unkBC.x = 1.0f;
    p->act.unkBC.y = 1.0f;
    p->act.unkBC.z = 1.0f;
    p->act.unk30 = D_801F1F04[p->unkE5].unk08;
    p->act.unk28 = D_801F1F04[p->unkE5].unk00;
    p->act.unk70 = p->act.unkD0->unk18 = D_801F1F04[p->unkE5].unk0C;
    p->act.unk34 = *pos;
    p->act.unk40 = *pos;
    p->act.unk22 = p->unkE4 = 1;
    p->act.unk24 = p->unkE6 = D_801F1F04[p->unkE5].unk04 + func_80147000(D_801F1F04[p->unkE5].unk06);
    if (D_801F1D84[p->unkE5].unk00 != NULL && D_801F1D84[p->unkE5].unk00->unk00 != NULL) {
        func_8014B7F0(&p->unkE8, &D_801F1D84[p->unkE5], p->unkE6);
        if (kind >= 0x17) {
            p->unkE8.unk24.unk12 = kind - 0x17;
            p->unkE8.unk08 = p->unkE8.unk24.desc.unk00->unk00[p->unkE8.unk24.unk12];
        }
        p->unkE8.unk1F = p->unkE8.unk1E = p->unkE8.unk1D = 0xFF;
        p->unkE8.unk22 = -p->unkE8.unk08->unk0C / 2;
        p->unkE8.unk23 = -p->unkE8.unk08->unk0E / 2;
        p->unkE8.unk0C = p->act.unk34;
        func_8014AC1C(&p->unkE8, (Spr *)arg3);
    } else {
        p->unkE8.unk08 = NULL;
        p->unkE8.unk24.desc.unk05 = 0;
        p->act.unk26 = 0x64;
    }
    if (p->act.unk28 & 0x18) {
        func_80142700(&p->act, 2);
        p->act.unkD8->unk58[0].unk18 = p->act.unkD8->unk58[0].unk1C = p->act.unk30;
    }
    if (p->unkE5 == 0xD) {
        func_80142700(&p->act, 0x18);
    }
    return p;
}

/* Retires a particle: replaces it by its kind's successor (PclKind.unk10),
 * or frees it when there is none (0x18).
 * `__inline` without `static`: func_801B6B3C below has this body open-coded
 * twice (0x801B6C6C and 0x801B7000) and the ROM has the function itself here
 * as well. */
__inline void func_801B6A78(Pcl *p) {
    if (D_801F1F04[p->unkE5].unk10 != 0x18) {
        p->unkE4 = 0;
        func_8014ACB4(&p->unkE8);
        func_801B66D4(D_801F1F04[p->unkE5].unk10, &p->act.unk34, &D_801ED3C4, 0, (s32)p);
    } else {
        func_8014ACB4(&p->unkE8);
        func_8015CB44(&p->act);
        p->unkE4 = 0;
        if (p == D_8028FBD8.unk518) {
            D_8028FBD8.unk518 = NULL;
        }
        func_801625F0(&p->act, 0x1E);
    }
}

void func_801B7344(Vec3f *pos, s32 n, f32 y);
void func_8015D020(Actor *a);

/* The particles' frame. For each one in use: a kind 0xD particle sheds a
 * kind 0x16 one of its own colour; a particle whose kind has frames but
 * which has no picture is retired at once; otherwise kind 4 shrinks, the
 * sprite follows the actor, the actor is moved (func_8015D020) unless flag
 * 0x800000 says not to, kind 0x14 pulses its size and wanders, and the
 * lifetime in act.unk24 counts down -- at zero kind 4 bursts (one kind 0
 * particle, or a ring of three and a double-size one) and the particle is
 * retired.
 * Retiring is func_801B6A78, open-coded at both places: it is `__inline`
 * above, and its out-of-line copy is still in the ROM for other files. */
void func_801B6B3C(void) {
    Vec3f v;
    Pcl *q;
    s32 i;
    f32 f;
    Vec3f *s;

    for (i = 0; i < 120; i++) {
        if (D_802A2000[i].unkE4) {
            if (D_802A2000[i].unkE5 == 0xD) {
                q = func_801B66D4(0x16, &D_802A2000[i].act.unk34, &D_801ED3C4, 0, 0);
                if (q != NULL) {
                    q->unkE8.unk1D = D_802A2000[i].unkE8.unk1D;
                    q->unkE8.unk1E = D_802A2000[i].unkE8.unk1E;
                    q->unkE8.unk1F = D_802A2000[i].unkE8.unk1F;
                }
            }
            if (D_801F1D84[D_802A2000[i].unkE5].unk00 != NULL && D_801F1D84[D_802A2000[i].unkE5].unk00->unk00 != NULL &&
                D_802A2000[i].unkE8.unk08 == NULL) {
                func_801B6A78(&D_802A2000[i]);
            } else {
                if (D_802A2000[i].unkE5 == 4) {
                    /* Through a pointer: the ROM forms the scale's address once
                     * (lui/addiu/addu $v0 at 0x801B6D24) and reads and writes
                     * 0/4/8 off it. Spelled D_802A2000[i].act.unkBC.x like the
                     * velocity below, each of the six accesses is its own
                     * symbol-plus-index, nine words longer. */
                    s = &D_802A2000[i].act.unkBC;
                    s->x *= 0.94;
                    s->y *= 0.94;
                    s->z *= 0.94;
                }
                if (D_802A2000[i].unkE8.unk08 != NULL) {
                    D_802A2000[i].unkE8.unk0C = D_802A2000[i].act.unk34;
                }
                if (!(D_802A2000[i].act.unk28 & 0x800000)) {
                    func_8015D020(&D_802A2000[i].act);
                }
                if (D_802A2000[i].unkE5 == 0x14) {
                    f = func_80149724(10.0f, D_802A2000[i].act.unk24 * 6, 0) * 7.0f;
                    D_802A2000[i].unkE8.unk18 = f + 32.0f;
                    D_802A2000[i].unkE8.unk1A = 32.0f - f;
                    if (func_80147000(3) == 1) {
                        v.x = 0.7f;
                        v.z = 0.0f;
                        func_801490AC(&v, &v, D_802004E0);
                        D_802A2000[i].act.unk58.x *= 0.5;
                        D_802A2000[i].act.unk58.z *= 0.5;
                        D_802A2000[i].act.unk58.x += v.x;
                        D_802A2000[i].act.unk58.z += v.z;
                    }
                }
                if (D_802A2000[i].act.unk24 > 0) {
                    D_802A2000[i].act.unk24--;
                    if (D_802A2000[i].act.unk24 == 0) {
                        if (D_802A2000[i].unkE5 == 4) {
                            if (D_802A2000[i].act.unk28 & 0x2000) {
                                func_801B66D4(0, &D_802A2000[i].act.unk34, &D_801ED3C4, 0, 0);
                            } else {
                                func_801B7344(&D_802A2000[i].act.unk34, 3, 5.0f);
                                q = func_801B66D4(0, &D_802A2000[i].act.unk34, &D_801ED3C4, 0, 0);
                                if (q != NULL) {
                                    q->unkE8.unk18 *= 2;
                                    q->unkE8.unk1A *= 2;
                                    q->unkE8.unk24.desc.unk08 *= 2;
                                    q->unkE8.unk24.desc.unk0A *= 2;
                                }
                            }
                        }
                        func_801B6A78(&D_802A2000[i]);
                    }
                }
            }
        }
    }
}

void func_801B70F8(Vec3f *pos, s32 n, f32 y, f32 scale) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = func_80147000(6);
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD44, before blez $s2 at 0x801B718C)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r * scale;
        func_801490AC(&v, &v, ang);
        v.y = y;
        ang = func_801496C8(ang + step);
        p = func_801B66D4(0, pos, &v, 0, 0);
        if (p != NULL) {
            if (i & 1) {
                p->unkE8.unk21 |= 4;
            }
            p->unkE8.unk18 *= scale;
            p->unkE8.unk1A *= scale;
            p->unkE8.unk24.desc.unk0A *= scale;
            p->unkE8.unk24.desc.unk08 *= scale;
        }
    }
}

void func_801B7344(Vec3f *pos, s32 n, f32 y) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = func_80147000(6);
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD54, before blez $s2 at 0x801B73C0)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r;
        func_801490AC(&v, &v, ang);
        v.y = y;
        ang = func_801496C8(ang + step);
        p = func_801B66D4(0, pos, &v, 0, 0);
        if (p != NULL && (i & 1)) {
            p->unkE8.unk21 |= 4;
        }
    }
}

void func_801B7494(Vec3f *pos, s32 n, f32 y) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = func_80147000(6);
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD60, before blez $s2 at 0x801B7510)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r + func_80147000(3);
        func_801490AC(&v, &v, ang);
        v.y = y + func_80147000(9);
        ang = func_801496C8(ang + step);
        p = func_801B66D4(3, pos, &v, 0, 0);
        if ((i & 1) && p != NULL) {
            p->unkE8.unk21 |= 2;
        }
    }
}

void func_801B760C(Vec3f *pos) {
    Vec3f v;
    Vec3f d;
    s32 i;

    d.x = D_8028F8E0.unk34.x - pos->x;
    d.y = D_8028F8E0.unk34.y - pos->y;
    d.z = D_8028F8E0.unk34.z - pos->z;
    func_80149568(&d);
    d.x *= 5.0f;
    d.y *= 5.0f;
    d.z *= 5.0f;
    d.x += pos->x;
    d.y += pos->y;
    d.z += pos->z;
    for (i = 0; i < 6; i++) {
        v = D_801ED3C4;
        v.x = 6.0f;
        v.y = 3.0f;
        func_801490AC(&v, &v, i);
        func_801BB5C4(&d, &v, 4.0f);
    }
}

void func_801B7764(Vec3f *pos, s32 n, s16 kind) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = (f32)func_80147000(0x3E) / 10.0;
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD80, before blez $s3 at 0x801B77FC)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r;
        func_801490AC(&v, &v, ang);
        v.y = (func_80147000(10) / 40.0f + 1.0f) * 10.0f;
        ang += step;
        p = func_801B66D4(kind, pos, &v, 0, 0);
        if (kind == 0x13 && p != NULL) {
            p->act.unk28 &= ~0x800000;
            p->act.unk70 = 0.9f;
            p->act.unkD0->unk18 = 0.9f;
            p->act.unk58.y = 8.0f;
            p->act.unk58.x *= 2;
            p->act.unk58.z *= 2;
            p->unkE8.unk24.desc.unk08 *= 2;
            p->unkE8.unk24.desc.unk0A *= 2;
            p->unkE8.unk18 *= 2;
            p->unkE8.unk1A *= 2;
        }
    }
}

void func_801B7984(Vec3f *pos, f32 y) {
    Vec3f v;
    Vec3f dir;
    f32 step;
    f32 ang;
    s32 i;
    Pcl *p;

    step = 6.283185308 / 5;
    ang = func_80147000(6);
    for (i = 0; i < 5; i++) {
        v.x = 16.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, ang);
        v.y = y;
        func_80149318(&dir, &v);
        dir.x *= 0.2;
        dir.y = 0.0f;
        dir.z *= 0.2;
        v.x += pos->x;
        v.y += pos->y;
        v.z += pos->z;
        ang += step;
        p = func_801B66D4(0, &v, &dir, 0, 0);
        if (p != NULL) {
            if (i & 1) {
                p->unkE8.unk21 |= 2;
            }
            p->unkE8.unk18 *= 2;
            p->unkE8.unk1A *= 2;
            p->unkE8.unk24.desc.unk0A *= 2;
            p->unkE8.unk24.desc.unk08 *= 2;
        }
    }
}
