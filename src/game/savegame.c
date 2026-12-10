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
 * "GVR8", the string gSaveSignature's initialiser puts there (the code has no
 * literals of its own). The seven bytes behind it up to run 15, "unnamed",
 * are debris and stay in glover.yaml's main_rdata1b_r14z.
 *
 * LOWER boundary 0x80132940 -- FILL, the 0x04000577 words described as
 * audioinit.c's upper seam. Corroborated by optimisation level.
 *
 * UPPER boundary 0x80133900 -- FILL. jr $ra at 0x801338F0, delay slot
 * 0x801338F4, then two words at 0x801338F8 reading "D.dll/  " -- a DLL
 * filename fragment from the linker's own import table.
 *
 * THIS OBJECT IS -O0, which proves its lower seam independently: the object
 * below (audioinit.c) is -O2. Verified, not inferred -- 28 of the 43
 * symbols the raw split produced build a frame with "addu $fp, $sp, $zero".
 *
 * Function count: those 43 symbols are 28 functions. At -O0 gcc gives each
 * loop its own epilogue block and reaches it with an unconditional `j`, so
 * spimdisasm sees a `j` + delay slot where a `jr $ra` would be and opens a
 * new function. The fifteen merges are declared in
 * linker_scripts/symbol_addrs.txt.
 */
#include "common.h"
#include "types.h"
#include "PR/os_cont.h"
#include "PR/os_time.h"
#include "actor.h"
#include "anim.h"
#include "bullet.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* Run 14's "$Revision:" pair, written as the two `#ident` lines it came from
 * (src/game/input.c has the measurement): cc1 puts them at the head of
 * .rdata, ahead of the one string. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S DATA, defined here (notes/code_80132940_DATA.md has the
 * extents and the evidence). .data, vram 0x801EA9E0..0x801EAB30, in the
 * ROM's order; every value is the ROM's.
 *
 * One save slot, seven of them at gSaveSlots and the default behind them.
 * The 0x1C stride is not a guess: every access multiplies the index by 0x1C,
 * spelled ((i << 3) - i) << 2, and the block the checksum and the EEPROM
 * transfer cover is 0xA8 = 6 * 0x1C. The seventh, gSaveSlots[6], is the one
 * menu.c selects (gSaveSlotIndex = 6) for play that is not saved; it lies
 * outside the 0xA8. The individual member offsets are NOT proved by the
 * codegen -- the ROM reaches them as %lo(gSaveSlots + k), which assembles
 * identically whether the source said a struct member or a separate scalar
 * at that address. The struct is the plausible reading of a stride-0x1C
 * array, not a deduction. */

/* osEepromProbe's result, kept as a flag: every EEPROM access is guarded by
 * it, and the ROM loads it with lh. */
s16 gEepromPresent = 0;

/* The saved blocks, their backups, and their checksums.
 *   gHiScores  0x30 bytes, checksum in gSaveChecksums[6], backup gHiScoresDefault
 *   gBestTimes  0xC0 bytes, checksum in gSaveChecksums[7], backup gBestTimesDefault
 *   gSaveSlots  6 * 0x1C slots, checksums in gSaveChecksums[0..5], default gSaveSlotDefault
 * Every size here is a length argument the ROM passes. The high-score table
 * and its backup start out the same. */
extern u8 gBestTimes[];

HiScore gHiScores[6] = {
    { 500000, "STE" }, { 400000, "WUK" }, { 300000, "JIM" },
    { 200000, "KEV" }, { 100000, "MAT" }, { 50000, "DIB" },
};
HiScore gHiScoresDefault[6] = {
    { 500000, "STE" }, { 400000, "WUK" }, { 300000, "JIM" },
    { 200000, "KEV" }, { 100000, "MAT" }, { 50000, "DIB" },
};
SaveSlot gSaveSlots[7] = {
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 }, { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 }, { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 }, { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
    { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 },
};
SaveSlot gSaveSlotDefault = { 13, 0, 0, { 0 }, 0, 0, 0, 0, 1 };

/* Which slot is in play (s16: lh everywhere, and the slot index). */
s16 gSaveSlotIndex = 0;
/* UNKNOWN: two zero bytes nothing in the ROM references. They are here
 * because the next address depends on them: a u8 behind an s16 would
 * otherwise land at 0x801EAB26. Their type is not known; s16 is the
 * smallest declaration that keeps gSaveQueueCount at 0x801EAB28 (a two-byte
 * array would be word-aligned). */
s16 D_801EAB26 = 0;

/* The command queue: gSaveQueueCount is the number of commands pending and
 * gSaveQueue the queue of command bytes; the ROM loads both with lbu, and
 * indexes gSaveQueue by a variable. */
u8 gSaveQueueCount = 0;
/* Set by eepCheckSignature when the EEPROM's four-byte signature matches. */
u8 gSaveSigned = 0;

/* The signature written to and compared against the EEPROM's first block:
 * run 14's one string, which is why that run is this object's. */
u8 *gSaveSignature = "GVR8";

/* .bss, vram 0x801FA9A8..0x801FA9D8, in the ROM's order, which is the order
 * include/variables.h declares them in (the .bss rule at its top).
 *
 * The player's three initials, which saveRecordSlot copies into the slot
 * gSaveSlotIndex selects. namescr.c and game.c index them and pass
 * their address, so they are one array; each use here is a constant index,
 * which reaches the same %hi/%lo as a scalar would. */
u8 gInitials[3];
/* Six commands deep (saveQueuePop shuffles five down and clears the sixth),
 * declared eight: at six the next variable would sit at 0x801FA9BC, not
 * 0x801FA9B8 (the .lcomm ladder aligns a 4..7-byte object to 4 and an
 * 8-byte one to 8; notes/STITCH_FREE.md). */
u8 gSaveQueue[8];
/* The eight checksums, written to and read from the EEPROM in ONE 0x20-byte
 * transfer (eepWriteChecksums, eepReadChecksums): [0..5] the slots, [6] the high
 * scores, [7] the best times. */
s32 gSaveChecksums[8];

extern s32 sprintf(char *s, const char *fmt, ...);
extern void *memcpy(void *dst, const void *src, u32 n);
extern s32 crcBuffer(u8 *buf, s32 len);

void saveQueuePush(s16 arg0);

/* Push one command byte onto the queue. */
void saveQueuePush(s16 arg0) {
    gSaveQueue[gSaveQueueCount++] = arg0;
}

/* Pop the front command, shuffling the rest down. */
void saveQueuePop(void) {
    s16 i;

    for (i = 0; i < 5; i++) {
        gSaveQueue[i] = gSaveQueue[i + 1];
    }
    gSaveQueue[i] = 0;
    gSaveQueueCount--;
}

void saveProbe(void) {
    gEepromPresent = osEepromProbe(&gSiMesgQ);
    saveQueuePush(8);
    while (gSaveQueue[0] != 0) {
    }
}

/* Empty the queue. */
void saveQueueClear(void) {
    u8 i;

    gSaveQueueCount = 0;
    for (i = 0; i < 6; i++) {
        gSaveQueue[i] = 0;
    }
}

/* Nine requests, one per command code, each blocking until the queue drains.
 * Codes 3 and 8 are pushed from elsewhere. */
void saveLoadScores(void) {
    saveQueuePush(2);
    while (gSaveQueue[0] != 0) {
    }
}

void saveStoreScores(void) {
    saveQueuePush(1);
    while (gSaveQueue[0] != 0) {
    }
}

void saveLoadTimes(void) {
    saveQueuePush(5);
    while (gSaveQueue[0] != 0) {
    }
}

void saveStoreTimes(void) {
    saveQueuePush(4);
    while (gSaveQueue[0] != 0) {
    }
}

void saveLoadSlots(void) {
    saveQueuePush(7);
    while (gSaveQueue[0] != 0) {
    }
}

void saveStoreSlots(void) {
    saveQueuePush(6);
    while (gSaveQueue[0] != 0) {
    }
}

void saveStoreSignature(void) {
    saveQueuePush(9);
    while (gSaveQueue[0] != 0) {
    }
}

void saveLoadChecksums(void) {
    saveQueuePush(10);
    while (gSaveQueue[0] != 0) {
    }
}

void saveStoreChecksums(void) {
    saveQueuePush(11);
    while (gSaveQueue[0] != 0) {
    }
}

/* Spin for 20000 microseconds of wall clock. arg0 is stored and never read,
 * which is the ROM's doing: the stack slot at $fp+0x10 is written with sh and
 * nothing reloads it, and the 20000 is an immediate. The 1000000 is a
 * shift-and-add chain in the ROM -- 31 * 63 * 8 + 1 = 15625, times 64 -- i.e.
 * OS_CYCLES_TO_USEC expanded on a 64-bit value. */
void eepDelay(s16 arg0) {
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
void eepWriteScores(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongWrite(&gSiMesgQ, 1, (u8 *)gHiScores, 0x30);
    }
    eepDelay(0x2710);
}

void eepReadScores(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongRead(&gSiMesgQ, 1, (u8 *)gHiScores, 0x30);
    }
    eepDelay(0x2710);
}

void eepWriteTimes(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongWrite(&gSiMesgQ, 7, gBestTimes, 0xC0);
        eepDelay(0x2710);
    }
}

void eepReadTimes(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongRead(&gSiMesgQ, 7, gBestTimes, 0xC0);
        eepDelay(0x2710);
    }
}

void eepWriteSlots(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongWrite(&gSiMesgQ, 0x1F, (u8 *)gSaveSlots, 0xA8);
        eepDelay(0x2710);
    }
}

void eepReadSlots(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongRead(&gSiMesgQ, 0x1F, (u8 *)gSaveSlots, 0xA8);
        eepDelay(0x2710);
    }
}

/* Is this cartridge's EEPROM ours? Compare the first four bytes against the
 * first four of the signature string. */
void eepCheckSignature(void) {
    u8 buf[8];
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongRead(&gSiMesgQ, 0, buf, 8);
        eepDelay(0x2710);
        if (buf[0] == gSaveSignature[0] && buf[1] == gSaveSignature[1] &&
            buf[2] == gSaveSignature[2] && buf[3] == gSaveSignature[3]) {
            gSaveSigned = 1;
        } else {
            gSaveSigned = 0;
        }
    }
}

/* Stamp the signature into the EEPROM. */
void eepWriteSignature(void) {
    s16 ret;
    u8 buf[8];

    sprintf(buf, gSaveSignature);
    if (gEepromPresent != 0) {
        ret = osEepromLongWrite(&gSiMesgQ, 0, buf, 8);
        eepDelay(0x2710);
    }
}

/* Recompute every checksum and write the checksum block out. */
void eepWriteChecksums(void) {
    s16 ret;
    s32 i;

    gSaveChecksums[6] = crcBuffer((u8 *)gHiScores, 0x30);
    gSaveChecksums[7] = crcBuffer(gBestTimes, 0xC0);
    for (i = 0; i < 6; i++) {
        gSaveChecksums[i] = crcBuffer((u8 *)&gSaveSlots[i], 0x1C);
    }
    if (gEepromPresent != 0) {
        ret = osEepromLongWrite(&gSiMesgQ, 0x34, (u8 *)gSaveChecksums, 0x20);
        eepDelay(0x2710);
    }
}

void eepReadChecksums(void) {
    s16 ret;

    if (gEepromPresent != 0) {
        ret = osEepromLongRead(&gSiMesgQ, 0x34, (u8 *)gSaveChecksums, 0x20);
        eepDelay(0x2710);
    }
}

/* Two stubs that take an argument and discard it. */
void func_80133558(s16 arg0) {
}

void func_80133580(s16 arg0) {
}

/* Record the current run into the slot gSaveSlotIndex selects. */
void saveRecordSlot(u8 arg0) {
    gSaveSlots[gSaveSlotIndex].unk00 = gInitials[0];
    gSaveSlots[gSaveSlotIndex].unk01 = gInitials[1];
    gSaveSlots[gSaveSlotIndex].unk02 = gInitials[2];
    gSaveSlots[gSaveSlotIndex].unk0C = gPlayerStats[0] + gPlayerStats[1] * 10;
    /* `lbu %lo(gPlayerStats+0xB)`: the low byte of [2], the u8 store narrowing
     * the word read (this file had the byte as a global, D_80290193). */
    gSaveSlots[gSaveSlotIndex].unk10 = gPlayerStats[2];
    saveStoreSlots();
    saveStoreChecksums();
}

/* Verify every checksum and restore the backup of anything that fails. The
 * 0xC0 block is restored as six 0x1E-byte rows rather than in one go, and
 * they are six separate statements in the ROM, not a loop. */
void saveRepair(void) {
    s32 i;
    s32 sum;

    for (i = 0; i < 6; i++) {
        sum = crcBuffer((u8 *)&gSaveSlots[i], 0x1C);
        if (sum != gSaveChecksums[i]) {
            memcpy(&gSaveSlots[i], &gSaveSlotDefault, 0x1C);
        }
    }
    sum = crcBuffer((u8 *)gHiScores, 0x30);
    if (sum != gSaveChecksums[6]) {
        memcpy(gHiScores, gHiScoresDefault, 0x30);
    }
    sum = crcBuffer(gBestTimes, 0xC0);
    if (sum != gSaveChecksums[7]) {
        memcpy(&gBestTimes[0x1E * 0], &gBestTimesDefault[5 * 0], 0x1E);
        memcpy(&gBestTimes[0x1E * 1], &gBestTimesDefault[5 * 1], 0x1E);
        memcpy(&gBestTimes[0x1E * 2], &gBestTimesDefault[5 * 2], 0x1E);
        memcpy(&gBestTimes[0x1E * 3], &gBestTimesDefault[5 * 3], 0x1E);
        memcpy(&gBestTimes[0x1E * 4], &gBestTimesDefault[5 * 4], 0x1E);
        memcpy(&gBestTimes[0x1E * 5], &gBestTimesDefault[5 * 5], 0x1E);
    }
}
