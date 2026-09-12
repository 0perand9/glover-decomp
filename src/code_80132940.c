/*
 * vram 0x80132940-0x80133900 (0xFC0 bytes, 28 functions), -O0.
 *
 * The EEPROM save layer, plus the little command queue every save operation
 * goes through. Carved out of the `main` blob (vram 0x8010C920-0x80139D70,
 * 185 KB), which had no translation unit at all before this. Method and
 * oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 14: 0x80101FA0-0x80101FD0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals, which is why
 * no rodata is claimed for it in glover.yaml and why the matched functions
 * below need none.
 *
 * LOWER boundary 0x80132940 -- FILL, the 0x04000577 words described as
 * code_801326F0.c's upper seam. Corroborated by optimisation level -- see
 * below.
 *
 * UPPER boundary 0x80133900 -- FILL. jr $ra at 0x801338F0, delay slot
 * 0x801338F4, then two words at 0x801338F8 reading "D.dll/  " -- a DLL
 * filename fragment from the linker's own import table.
 *
 * THIS OBJECT IS -O0, which proves its lower seam independently: the object
 * below (code_801326F0) is -O2. Verified, not inferred -- 28 of the 43
 * symbols the raw split produced set up a frame with "addu $fp, $sp, $zero",
 * and func_80132DFC spills its arguments to $fp-relative slots.
 *
 * Function count: the split's 43 symbols are really 28 functions. At -O0 gcc
 * gives each loop its own epilogue block and reaches it with an unconditional
 * `j`, so spimdisasm sees a `j` + delay slot where a `jr $ra` would be and
 * opens a new function. The fifteen merges are declared in
 * linker_scripts/symbol_addrs.txt.
 */
#include "common.h"

/* The command queue. D_801EAB28 is the number of commands pending;
 * D_801FA9B0 is the ring of command bytes. Both are u8 -- the ROM loads them
 * with lbu and, for D_801FA9B0, indexes it by a variable. */
extern u8 D_801EAB28;
extern u8 D_801FA9B0[];

/* osEepromProbe's result, kept as a flag: every EEPROM access below is
 * guarded by it, and the ROM loads it with lh. */
extern s16 D_801EA9E0;

/* The four save blocks and the message queue the EEPROM calls are issued on.
 * Sizes are the length arguments the ROM passes: 0x30, 0xC0, 0xA8, 0x20. */
extern u8 D_801EA9E4[];
extern u8 D_801E6790[];
extern u8 D_801EAA44[];
extern u8 D_801FA9B8[];
extern u8 D_801FB268[];

extern s32 osEepromProbe(void *mq);
extern s32 osEepromLongRead(void *mq, u8 address, u8 *buffer, int length);
extern s32 osEepromLongWrite(void *mq, u8 address, u8 *buffer, int length);

void func_80132940(s16 arg0);
void func_80132DFC(s32 arg0);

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

/* Twelve requests, one per command code, each blocking until the queue
 * drains. Codes 1-11 with 3 and 8 issued from elsewhere. */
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80132DFC.s")

/* The six block transfers. Note the asymmetry, which is the ROM's and not a
 * transcription slip: in the first pair the settling delay is issued
 * unconditionally, and in the other four it is inside the guard. The `beqz`
 * displacement is what says so -- 0xA words in the first pair, 0xD in the
 * rest, and the delay call is exactly three instructions. */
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
        ret = osEepromLongWrite(D_801FB268, 0x1F, D_801EAA44, 0xA8);
        func_80132DFC(0x2710);
    }
}

void func_801331FC(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 0x1F, D_801EAA44, 0xA8);
        func_80132DFC(0x2710);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133264.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_80133350.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801333D0.s")

void func_801334F0(void) {
    s16 ret;

    if (D_801EA9E0 != 0) {
        ret = osEepromLongRead(D_801FB268, 0x34, D_801FA9B8, 0x20);
        func_80132DFC(0x2710);
    }
}

/* Two stubs that take a halfword and discard it. */
void func_80133558(s16 arg0) {
}

void func_80133580(s16 arg0) {
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801335A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80132940/func_801336E8.s")
