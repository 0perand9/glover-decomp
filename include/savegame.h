#ifndef SAVEGAME_H
#define SAVEGAME_H

/*
 * src/game/savegame.c (core): saveLoad*, saveStore*, saveQueue*, eepRead*,
 * eepWrite*. NOT "save.c": the ROM's "save.c" is libaudio's
 * (lib/libultra/src/libaudio/save.c, alSavePull's assert); a second save.c would be
 * ambiguous in the map, objcheck and callgraph output
 */

/* The save queue's commands: each names the eep* transfer controllerThread
 * runs for it. */
enum SaveCmd {
    SAVE_CMD_NONE = 0,
    SAVE_CMD_WRITE_SCORES = 1,
    SAVE_CMD_READ_SCORES = 2,
    SAVE_CMD_WRITE_TIMES = 4,
    SAVE_CMD_READ_TIMES = 5,
    SAVE_CMD_WRITE_SLOTS = 6,
    SAVE_CMD_READ_SLOTS = 7,
    SAVE_CMD_CHECK_SIGNATURE = 8,
    SAVE_CMD_WRITE_SIGNATURE = 9,
    SAVE_CMD_READ_CHECKSUMS = 10,
    SAVE_CMD_WRITE_CHECKSUMS = 11
};

#include "types.h"

/* SaveSlot: one definition for 12 files (8010E0D0, 80110520, 80112830, 80118B70, 8011C7F0, 8012C5E0, 80132940, 80133E60, 80165340, 80182090, 8018B310, 801AE510). The text is src/game/game.c's. */
struct SaveSlot {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03[1];
    /* 0x04 */ s32 levelsDone;
    /* 0x08 */ s32 levelsAllGaribs;
    /* 0x0C */ s32 score;
    /* 0x10 */ u8  lives;
    /* 0x11 */ u8  difficulty;
    /* 0x12 */ u8  hubLevelEarned;
    /* 0x13 */ u8  hubLevel;
    /* 0x14 */ s32 levelsEntered;
    /* 0x18 */ s16 sfxVolume;
    /* 0x1A */ s16 musicVolume;
}; /* 0x1C */

/* HiScore: one definition for 2 files (80114740, 8011C7F0). The text is src/game/records.c's. */
struct HiScore {
    /* 0x00 */ s32  score;
    /* 0x04 */ char name[4];
}; /* 0x08 */

void saveQueuePop(void);
void saveProbe(void);
void saveQueueClear(void);
void saveLoadScores(void);
void saveStoreScores(void);
void saveLoadTimes(void);
void saveStoreTimes(void);
void saveLoadSlots(void);
void saveStoreSlots(void);
void saveStoreSignature(void);
void saveLoadChecksums(void);
void saveStoreChecksums(void);
void eepDelay(s16 arg0);
void eepWriteScores(void);
void eepReadScores(void);
void eepWriteTimes(void);
void eepReadTimes(void);
void eepWriteSlots(void);
void eepReadSlots(void);
void eepCheckSignature(void);
void eepWriteSignature(void);
void eepWriteChecksums(void);
void eepReadChecksums(void);
void saveRecordSlot(u8 arg0);
void saveRepair(void);

/* The high-score table, six HiScore records (saved to the EEPROM). */
extern HiScore gHiScores[6];

/* The default high-score table, gHiScores's backup: six 8-byte records,
 * game.c's HiScore. Typed for the same reason as gBestTimesDefault (game.h):
 * recordsUpdate copies the 0x30 bytes with a word-aligned loop
 * (0x80116AC0..0x80116AEC) and no run-time alignment test. */
extern HiScore gHiScoresDefault[];

/* The 0x1C-byte save slot src/game/savegame.c recovered, with the members
 * src/game/game.c added. (menu.c)
 *
 * A save slot, six of them at 0x801EAA44 (src/game/savegame.c recovered it;
 * the two words are src/game/game.c's). (levelcode.c) */
extern SaveSlot gSaveSlots[];

/* s16 in src/game/savegame.c, which indexes the same array with it. (game.c) */
extern s16 gSaveSlotIndex;

/* Set by eepCheckSignature when the EEPROM's four-byte signature matches. (savegame.c) */
extern u8 gSaveSigned;

/* osClockRate: a u64, divided into cycles * 1000000 to get microseconds. (savegame.c) */
extern u64 osClockRate;

/* THE .bss OF src/game/savegame.c, ITS GLOBALS WHOLE AND IN ORDER
 * (include/README.md): gInitials, gSaveQueue. sSaveChecksums is static. */
extern u8 gInitials[];

extern u8 gSaveQueue[];

#endif /* SAVEGAME_H */
