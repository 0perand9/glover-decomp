/*
 * vram 0x80132940-0x80133900 (0xFC0 bytes, 28 functions), -O0. COMPLETE.
 *
 * The EEPROM save layer: a six-byte command queue every save operation goes
 * through, the block transfers themselves, and the checksum/backup logic that
 * repairs a block whose checksum does not match.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all before this. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 14: 0x80101FA0-0x80101FC9, the 0x24-byte rcsid pair and
 * "GVR8", the string D_801EAB2C's initialiser puts there (the code has no
 * literals of its own). The seven bytes behind it up to run 15, "unnamed",
 * are debris and stay in glover.yaml's main_rdata1b_r14z.
 *
 * LOWER boundary 0x80132940 -- FILL, the 0x04000577 words described as
 * code_801326F0.c's upper seam. Corroborated by optimisation level.
 *
 * UPPER boundary 0x80133900 -- FILL. jr $ra at 0x801338F0, delay slot
 * 0x801338F4, then two words at 0x801338F8 reading "D.dll/  " -- a DLL
 * filename fragment from the linker's own import table.
 *
 * THIS OBJECT IS -O0, which proves its lower seam independently: the object
 * below (code_801326F0) is -O2. Verified, not inferred -- 28 of the 43
 * symbols the raw split produced build a frame with "addu $fp, $sp, $zero".
 *
 * Function count: those 43 symbols are 28 functions. At -O0 gcc gives each
 * loop its own epilogue block and reaches it with an unconditional `j`, so
 * spimdisasm sees a `j` + delay slot where a `jr $ra` would be and opens a
 * new function. The fifteen merges are declared in
 * linker_scripts/symbol_addrs.txt.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Run 14's "$Revision:" pair, written as the two `#ident` lines it came from
 * (src/code_80133E60.c has the measurement): cc1 puts them at the head of
 * .rdata, ahead of the one string. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S DATA, defined here (notes/code_80132940_DATA.md has the
 * extents and the evidence). .data, vram 0x801EA9E0..0x801EAB30, in the
 * ROM's order; every value is the ROM's.
 *
 * One save slot, seven of them at D_801EAA44 and the default behind them.
 * The 0x1C stride is not a guess: every access multiplies the index by 0x1C,
 * spelled ((i << 3) - i) << 2, and the block the checksum and the EEPROM
 * transfer cover is 0xA8 = 6 * 0x1C. The seventh, D_801EAA44[6], is the one
 * code_8010E0D0 selects (D_801EAB24 = 6) for play that is not saved; it lies
 * outside the 0xA8. The individual member offsets are NOT proved by the
 * codegen -- the ROM reaches them as %lo(D_801EAA44 + k), which assembles
 * identically whether the source said a struct member or a separate scalar
 * at that address. The struct is the plausible reading of a stride-0x1C
 * array, not a deduction. */

/* osEepromProbe's result, kept as a flag: every EEPROM access is guarded by
 * it, and the ROM loads it with lh. */
s16 D_801EA9E0 = 0;

/* The saved blocks, their backups, and their checksums.
 *   D_801EA9E4  0x30 bytes, checksum in D_801FA9B8[6], backup D_801EAA14
 *   D_801E6790  0xC0 bytes, checksum in D_801FA9B8[7], backup D_801E6850
 *   D_801EAA44  6 * 0x1C slots, checksums in D_801FA9B8[0..5], default D_801EAB08
 * Every size here is a length argument the ROM passes. The high-score table
 * and its backup start out the same. */
extern u8 D_801E6790[];

HiScore D_801EA9E4[6] = {
    { 500000, "STE" }, { 400000, "WUK" }, { 300000, "JIM" },
    { 200000, "KEV" }, { 100000, "MAT" }, { 50000, "DIB" },
};
HiScore D_801EAA14[6] = {
    { 500000, "STE" }, { 400000, "WUK" }, { 300000, "JIM" },
    { 200000, "KEV" }, { 100000, "MAT" }, { 50000, "DIB" },
};
SaveSlot D_801EAA44[7] = {
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 }, { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 }, { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 }, { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
};
SaveSlot D_801EAB08 = { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 };

/* Which slot is in play (s16: lh everywhere, and the slot index). */
s16 D_801EAB24 = 0;
/* UNKNOWN: two zero bytes nothing in the ROM references. They are here
 * because the next address depends on them: a u8 behind an s16 would
 * otherwise land at 0x801EAB26. Their type is not known; s16 is the
 * smallest declaration that keeps D_801EAB28 at 0x801EAB28 (a two-byte
 * array would be word-aligned). */
s16 D_801EAB26 = 0;

/* The command queue: D_801EAB28 is the number of commands pending and
 * D_801FA9B0 the queue of command bytes; the ROM loads both with lbu, and
 * indexes D_801FA9B0 by a variable. */
u8 D_801EAB28 = 0;
/* Set by func_80133264 when the EEPROM's four-byte signature matches. */
u8 D_801EAB29 = 0;

/* The signature written to and compared against the EEPROM's first block:
 * run 14's one string, which is why that run is this object's. */
u8 *D_801EAB2C = "GVR8";

/* .bss, vram 0x801FA9A8..0x801FA9D8, in the ROM's order, which is the order
 * include/variables.h declares them in (the .bss rule at its top).
 *
 * The player's three initials, which func_801335A8 copies into the slot
 * D_801EAB24 selects. code_80118B70 and code_8011C7F0 index them and pass
 * their address, so they are one array; each use here is a constant index,
 * which reaches the same %hi/%lo as a scalar would. */
u8 D_801FA9A8[3];
/* Six commands deep (func_80132990 shuffles five down and clears the sixth),
 * declared eight: at six the next variable would sit at 0x801FA9BC, not
 * 0x801FA9B8 (the .lcomm ladder aligns a 4..7-byte object to 4 and an
 * 8-byte one to 8; notes/STITCH_FREE.md). */
u8 D_801FA9B0[8];
/* The eight checksums, written to and read from the EEPROM in ONE 0x20-byte
 * transfer (func_801333D0, func_801334F0): [0..5] the slots, [6] the high
 * scores, [7] the best times. */
s32 D_801FA9B8[8];

extern s32 sprintf(char *s, const char *fmt, ...);
extern void *memcpy(void *dst, const void *src, u32 n);
extern s32 func_80139D14(u8 *buf, s32 len);

void func_80132940(s16 arg0);

/* Push one command byte onto the queue. */
void func_80132940(s16 arg0) {
    D_801FA9B0[D_801EAB28++] = arg0;
}

/* Pop the front command, shuffling the rest down. */
void func_80132990(void) {
    s16 i;

    for (i = 0; i < 5; i++) {
        D_801FA9B0[i] = D_801FA9B0[i + 1];
    }
    D_801FA9B0[i] = 0;
    D_801EAB28--;
}

void func_80132A30(void) {
    D_801EA9E0 = osEepromProbe(&D_801FB268);
    func_80132940(8);
    while (D_801FA9B0[0] != 0) {
    }
}

/* Empty the queue. */
void func_80132A9C(void) {
    u8 i;

    D_801EAB28 = 0;
    for (i = 0; i < 6; i++) {
        D_801FA9B0[i] = 0;
    }
}

/* Nine requests, one per command code, each blocking until the queue drains.
 * Codes 3 and 8 are pushed from elsewhere. */
void func_80132B08(void) {
    func_80132940(2);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132B5C(void) {
    func_80132940(1);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132BB0(void) {
    func_80132940(5);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132C04(void) {
    func_80132940(4);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132C58(void) {
    func_80132940(7);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132CAC(void) {
    func_80132940(6);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132D00(void) {
    func_80132940(9);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132D54(void) {
    func_80132940(10);
    while (D_801FA9B0[0] != 0) {
    }
}

void func_80132DA8(void) {
    func_80132940(11);
    while (D_801FA9B0[0] != 0) {
    }
}

/* Spin for 20000 microseconds of wall clock. arg0 is stored and never read,
 * which is the ROM's doing: the stack slot at $fp+0x10 is written with sh and
 * nothing reloads it, and the 20000 is an immediate. The 1000000 is a
 * shift-and-add chain in the ROM -- 31 * 63 * 8 + 1 = 15625, times 64 -- i.e.
 * OS_CYCLES_TO_USEC expanded on a 64-bit value. */
void func_80132DFC(s16 arg0) {
    u64 now;
    u64 start;

    start = now = (osGetTime() * 1000000) / D_801F43D0;
    while (now - start < 20000) {
        now = (osGetTime() * 1000000) / D_801F43D0;
    }
}

/* The six block transfers. Note the asymmetry, which is the ROM's and not a
 * transcription slip: in the first pair the settling delay is issued
 * unconditionally, and in the other four it is inside the guard. The `beqz`
 * displacement is what says so -- 0xA words in the first pair, 0xD in the
 * rest, and the delay call is exactly three instructions. Written uniformly,
 * all six score 25/26 with only that displacement wrong. */
void func_80132FF4(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(&D_801FB268, 1, (u8 *)D_801EA9E4, 0x30);
    }
    func_80132DFC(0x2710);
}

void func_8013305C(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(&D_801FB268, 1, (u8 *)D_801EA9E4, 0x30);
    }
    func_80132DFC(0x2710);
}

void func_801330C4(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(&D_801FB268, 7, D_801E6790, 0xC0);
        func_80132DFC(0x2710);
    }
}

void func_8013312C(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(&D_801FB268, 7, D_801E6790, 0xC0);
        func_80132DFC(0x2710);
    }
}

void func_80133194(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(&D_801FB268, 0x1F, (u8 *)D_801EAA44, 0xA8);
        func_80132DFC(0x2710);
    }
}

void func_801331FC(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(&D_801FB268, 0x1F, (u8 *)D_801EAA44, 0xA8);
        func_80132DFC(0x2710);
    }
}

/* Is this cartridge's EEPROM ours? Compare the first four bytes against the
 * first four of the signature string. */
void func_80133264(void) {
    u8 buf[8];
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(&D_801FB268, 0, buf, 8);
        func_80132DFC(0x2710);
        if (buf[0] == D_801EAB2C[0] && buf[1] == D_801EAB2C[1] &&
            buf[2] == D_801EAB2C[2] && buf[3] == D_801EAB2C[3]) {
            D_801EAB29 = 1;
        } else {
            D_801EAB29 = 0;
        }
    }
}

/* Stamp the signature into the EEPROM. */
void func_80133350(void) {
    s16 ret;
    u8 buf[8];

    sprintf(buf, D_801EAB2C);
    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(&D_801FB268, 0, buf, 8);
        func_80132DFC(0x2710);
    }
}

/* Recompute every checksum and write the checksum block out. */
void func_801333D0(void) {
    s16 ret;
    s32 i;

    D_801FA9B8[6] = func_80139D14((u8 *)D_801EA9E4, 0x30);
    D_801FA9B8[7] = func_80139D14(D_801E6790, 0xC0);
    for (i = 0; i < 6; i++) {
        D_801FA9B8[i] = func_80139D14((u8 *)&D_801EAA44[i], 0x1C);
    }
    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(&D_801FB268, 0x34, (u8 *)D_801FA9B8, 0x20);
        func_80132DFC(0x2710);
    }
}

void func_801334F0(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(&D_801FB268, 0x34, (u8 *)D_801FA9B8, 0x20);
        func_80132DFC(0x2710);
    }
}

/* Two stubs that take an argument and discard it. */
void func_80133558(s16 arg0) {
}

void func_80133580(s16 arg0) {
}

/* Record the current run into the slot D_801EAB24 selects. */
void func_801335A8(u8 arg0) {
    D_801EAA44[D_801EAB24].unk00 = D_801FA9A8[0];
    D_801EAA44[D_801EAB24].unk01 = D_801FA9A8[1];
    D_801EAA44[D_801EAB24].unk02 = D_801FA9A8[2];
    D_801EAA44[D_801EAB24].unk0C = D_80290188[0] + D_80290188[1] * 10;
    /* `lbu %lo(D_80290188+0xB)`: the low byte of [2], the u8 store narrowing
     * the word read (this file had the byte as a global, D_80290193). */
    D_801EAA44[D_801EAB24].unk10 = D_80290188[2];
    func_80132CAC();
    func_80132DA8();
}

/* Verify every checksum and restore the backup of anything that fails. The
 * 0xC0 block is restored as six 0x1E-byte rows rather than in one go, and
 * they are six separate statements in the ROM, not a loop. */
void func_801336E8(void) {
    s32 i;
    s32 sum;

    for (i = 0; i < 6; i++) {
        sum = func_80139D14((u8 *)&D_801EAA44[i], 0x1C);
        if (sum != D_801FA9B8[i]) {
            memcpy(&D_801EAA44[i], &D_801EAB08, 0x1C);
        }
    }
    sum = func_80139D14((u8 *)D_801EA9E4, 0x30);
    if (sum != D_801FA9B8[6]) {
        memcpy(D_801EA9E4, D_801EAA14, 0x30);
    }
    sum = func_80139D14(D_801E6790, 0xC0);
    if (sum != D_801FA9B8[7]) {
        memcpy(&D_801E6790[0x1E * 0], &D_801E6850[5 * 0], 0x1E);
        memcpy(&D_801E6790[0x1E * 1], &D_801E6850[5 * 1], 0x1E);
        memcpy(&D_801E6790[0x1E * 2], &D_801E6850[5 * 2], 0x1E);
        memcpy(&D_801E6790[0x1E * 3], &D_801E6850[5 * 3], 0x1E);
        memcpy(&D_801E6790[0x1E * 4], &D_801E6850[5 * 4], 0x1E);
        memcpy(&D_801E6790[0x1E * 5], &D_801E6850[5 * 5], 0x1E);
    }
}
