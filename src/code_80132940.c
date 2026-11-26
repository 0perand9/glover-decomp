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
 * rodata run 14: 0x80101FA0-0x80101FD0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals, which is why
 * no rodata is claimed for it in glover.yaml and why nothing here needed any.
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

/* One save slot, six of them at D_801EAA44. The 0x1C stride is not a guess:
 * every access multiplies the index by 0x1C, spelled ((i << 3) - i) << 2, and
 * the block the checksum and the EEPROM transfer cover is 0xA8 = 6 * 0x1C.
 * The individual member offsets are NOT proved by the codegen -- the ROM
 * reaches them as %lo(D_801EAA44 + k), which assembles identically whether
 * the source said a struct member or a separate scalar at that address. The
 * struct is the plausible reading of a stride-0x1C array, not a deduction. */
typedef struct {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03[9];
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  pad11[11];
} SaveSlot; /* 0x1C */

/* The command queue. D_801EAB28 is the number of commands pending and
 * D_801FA9B0 is the ring of command bytes; the ROM loads both with lbu, and
 * indexes D_801FA9B0 by a variable. */
extern u8 D_801EAB28;
extern u8 D_801FA9B0[];

/* Set by func_80133264 when the EEPROM's four-byte signature matches. */
extern u8 D_801EAB29;

/* osEepromProbe's result, kept as a flag: every EEPROM access is guarded by
 * it, and the ROM loads it with lh. */
extern s16 D_801EA9E0;

/* The saved blocks, their backups, and their checksums.
 *   D_801EA9E4  0x30 bytes, checksum in D_801FA9D0, backup at D_801EAA14
 *   D_801E6790  0xC0 bytes, checksum in D_801FA9D4, backup at D_801E6850
 *   D_801EAA44  6 * 0x1C slots, checksums in D_801FA9B8[], default D_801EAB08
 * Every size here is a length argument the ROM passes. */
extern u8 D_801EA9E4[];
extern u8 D_801EAA14[];
extern SaveSlot D_801EAA44[];
extern u8 D_801EAB08[];
extern u8 D_801E6790[];
extern u8 D_801E6850[];
extern s32 D_801FA9B8[];
extern s32 D_801FA9D0;
extern s32 D_801FA9D4;

/* The format string the signature is compared against, and the message queue
 * the EEPROM calls are issued on. */
extern u8 *D_801EAB2C;
extern u8 D_801FB268[];

/* osClockRate: a u64, divided into cycles * 1000000 to get microseconds. */
extern u64 D_801F43D0;

/* Which slot func_801335A8 writes, and the live values it copies in. The ROM
 * reaches each of these as its own %hi/%lo pair with no index, so separate
 * scalars and members of a struct at the same addresses are indistinguishable
 * here; these are spelled as scalars because nothing in this object shows a
 * stride. */
extern s16 D_801EAB24;
extern u8 D_801FA9A8;
extern u8 D_801FA9A9;
extern u8 D_801FA9AA;
extern s32 D_80290188;
extern s32 D_8029018C;
extern u8 D_80290193;

extern u64 osGetTime(void);
extern s32 osEepromProbe(void *mq);
extern s32 osEepromLongRead(void *mq, u8 address, u8 *buffer, int length);
extern s32 osEepromLongWrite(void *mq, u8 address, u8 *buffer, int length);
extern s32 sprintf(char *s, const char *fmt, ...);
extern void *memcpy(void *dst, const void *src, u32 n);
extern s32 func_80139D14(u8 *buf, s32 len);

void func_80132940(s16 arg0);
void func_80132DFC(s16 arg0);
void func_80132CAC(void);
void func_80132DA8(void);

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
    D_801EA9E0 = osEepromProbe(D_801FB268);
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
        ret = osEepromLongWrite(D_801FB268, 1, D_801EA9E4, 0x30);
    }
    func_80132DFC(0x2710);
}

void func_8013305C(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 1, D_801EA9E4, 0x30);
    }
    func_80132DFC(0x2710);
}

void func_801330C4(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(D_801FB268, 7, D_801E6790, 0xC0);
        func_80132DFC(0x2710);
    }
}

void func_8013312C(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 7, D_801E6790, 0xC0);
        func_80132DFC(0x2710);
    }
}

void func_80133194(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(D_801FB268, 0x1F, (u8 *)D_801EAA44, 0xA8);
        func_80132DFC(0x2710);
    }
}

void func_801331FC(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 0x1F, (u8 *)D_801EAA44, 0xA8);
        func_80132DFC(0x2710);
    }
}

/* Is this cartridge's EEPROM ours? Compare the first four bytes against the
 * first four of the signature string. */
void func_80133264(void) {
    u8 buf[8];
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 0, buf, 8);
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
        ret = osEepromLongWrite(D_801FB268, 0, buf, 8);
        func_80132DFC(0x2710);
    }
}

/* Recompute every checksum and write the checksum block out. */
void func_801333D0(void) {
    s16 ret;
    s32 i;

    D_801FA9D0 = func_80139D14(D_801EA9E4, 0x30);
    D_801FA9D4 = func_80139D14(D_801E6790, 0xC0);
    for (i = 0; i < 6; i++) {
        D_801FA9B8[i] = func_80139D14((u8 *)&D_801EAA44[i], 0x1C);
    }
    if (D_801EA9E0 != 0) {
        ret = osEepromLongWrite(D_801FB268, 0x34, (u8 *)D_801FA9B8, 0x20);
        func_80132DFC(0x2710);
    }
}

void func_801334F0(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 0x34, (u8 *)D_801FA9B8, 0x20);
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
    D_801EAA44[D_801EAB24].unk00 = D_801FA9A8;
    D_801EAA44[D_801EAB24].unk01 = D_801FA9A9;
    D_801EAA44[D_801EAB24].unk02 = D_801FA9AA;
    D_801EAA44[D_801EAB24].unk0C = D_80290188 + D_8029018C * 10;
    D_801EAA44[D_801EAB24].unk10 = D_80290193;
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
            memcpy(&D_801EAA44[i], D_801EAB08, 0x1C);
        }
    }
    sum = func_80139D14(D_801EA9E4, 0x30);
    if (sum != D_801FA9D0) {
        memcpy(D_801EA9E4, D_801EAA14, 0x30);
    }
    sum = func_80139D14(D_801E6790, 0xC0);
    if (sum != D_801FA9D4) {
        memcpy(&D_801E6790[0x1E * 0], &D_801E6850[0x1E * 0], 0x1E);
        memcpy(&D_801E6790[0x1E * 1], &D_801E6850[0x1E * 1], 0x1E);
        memcpy(&D_801E6790[0x1E * 2], &D_801E6850[0x1E * 2], 0x1E);
        memcpy(&D_801E6790[0x1E * 3], &D_801E6850[0x1E * 3], 0x1E);
        memcpy(&D_801E6790[0x1E * 4], &D_801E6850[0x1E * 4], 0x1E);
        memcpy(&D_801E6790[0x1E * 5], &D_801E6850[0x1E * 5], 0x1E);
    }
}
