#ifndef MESSAGES_H
#define MESSAGES_H

/*
 * src/game/messages.c (frontend): text-less: every message the game draws
 * (run 15) and the tables pointing at them
 */

#include "types.h"

/* The column of every message table: GameState.language. */
enum Language {
    LANG_ENGLISH,
    LANG_FRENCH,
    LANG_GERMAN,
    LANG_COUNT
};

/* The rows of the tables read with a fixed row. */
enum MsgLevelEnd {          /* D_801EAB78 */
    MSG_END_CONGRATULATIONS,
    MSG_END_YOU_MISSED,     /* "BUT YOU MISSED" */
    MSG_END_BONUS_LEVELS
};
enum MsgLevelNames {        /* gMsgLevelNames */
    MSG_WORLD_ATLANTIS,
    MSG_WORLD_CARNIVAL,
    MSG_WORLD_PIRATES,
    MSG_WORLD_PREHISTORIC,
    MSG_WORLD_FEAR,         /* "FORTRESS OF FEAR" */
    MSG_WORLD_SPACE,        /* "OUT OF THIS WORLD" */
    MSG_STAGE_1,            /* "LEVEL 1" */
    MSG_STAGE_2,
    MSG_STAGE_3,
    MSG_STAGE_BOSS,
    MSG_STAGE_BONUS
};
enum MsgLevelDone {         /* D_801EAC2C */
    MSG_DONE_WELL,
    MSG_DONE_COMPLETE,
    MSG_DONE_BONUS_OPEN,    /* "BONUS LEVEL OPEN!" */
    MSG_DONE_DONE,          /* "DONE!" */
    MSG_DONE_MISSED_GARIBS
};
enum MsgPauseMenu {         /* D_801EACE4 */
    MSG_PAUSE_CONTINUE,
    MSG_PAUSE_CHECKPOINT,
    MSG_PAUSE_CASTLE,       /* "RETURN TO CASTLE" */
    MSG_PAUSE_QUIT,
    MSG_PAUSE_RESTART
};
enum MsgMenu {              /* D_801EAD20 */
    MSG_MENU_START,
    MSG_MENU_PRACTICE,
    MSG_MENU_OPTIONS,
    MSG_MENU_ENTER_NAME,
    MSG_MENU_START_GAME,
    MSG_MENU_EMPTY,
    MSG_MENU_SLOT,
    MSG_MENU_LEVEL_SELECT,
    MSG_MENU_BEST_TIMES,
    MSG_MENU_HI_SCORES,
    MSG_MENU_NEW_BEST_TIME,
    MSG_MENU_NO_LEVELS      /* "NO LEVELS COMPLETE" */
};
enum MsgDifficulty {        /* D_801EADB0 */
    MSG_DIFF_EASY,
    MSG_DIFF_NORMAL,
    MSG_DIFF_TIME_TRIAL,
    MSG_DIFF_RESET,
    MSG_DIFF_SELECT         /* "SELECT DIFFICULTY" */
};
enum MsgSlot {              /* D_801EADF8 */
    MSG_SLOT_CONTINUE,
    MSG_SLOT_NEW_GAME,
    MSG_SLOT_COPY,
    MSG_SLOT_PASTE,
    MSG_SLOT_CANCEL,
    MSG_SLOT_YES,
    MSG_SLOT_NO,
    MSG_SLOT_SURE,          /* "ARE YOU SURE?" */
    MSG_SLOT_ERASE_WARNING, /* "THIS WILL ERASE YOUR SLOT!" */
    MSG_SLOT_CONFIRM,       /* "(A) TO CONFIRM OR (B) TO CANCEL" */
    MSG_SLOT_BACK,          /* "(B) BACK" */
    MSG_SLOT_COMPLETE,      /* "%i%% COMPLETE" */
    MSG_SLOT_SCORE,         /* "SCORE: %i - %i LIVES" */
    MSG_SLOT_RESET,
    MSG_SLOT_BONUS_CLOSED   /* "BONUS LEVELS CLOSED" */
};

/* CreditLine: one definition for 2 files (80114740, 8012C5E0). The text is src/game/records.c's. */
struct CreditLine {
    /* 0x00 */ u8 *name;
    /* 0x04 */ u8 *heading;
};

/* The tables of src/game/messages.c, in its order. Not here: D_801EAB6C
 * (worldobj.c reads it as u8 *) and D_801EAB9C (game.c reads it as rows
 * of a [][3] table, levelcode.c as one row); each keeps its own
 * declaration until those files agree with the definition. */
extern char *D_801EAB30[LANG_COUNT];
extern char *D_801EAB3C[LANG_COUNT];
extern char *D_801EAB48[LANG_COUNT];
extern char *D_801EAB54[LANG_COUNT];
extern char *D_801EAB60[LANG_COUNT];
extern char *D_801EAB78[][LANG_COUNT];
extern char *gMsgLevelNames[][LANG_COUNT];
extern char *D_801EAC2C[][LANG_COUNT];
extern char *D_801EAC68[][LANG_COUNT];
extern char *D_801EACE0;
extern char *D_801EACE4[][LANG_COUNT];
extern char *D_801EAD20[][LANG_COUNT];
extern char *D_801EADB0[][LANG_COUNT];
extern char *gMsgCredits[LANG_COUNT];
extern char *D_801EADF8[][LANG_COUNT];
extern char *D_801EAEAC[][LANG_COUNT];
extern char *D_801EAEF4[LANG_COUNT];
extern CreditLine D_801EAF00[];
extern TipLine D_801EB538[];
extern TipLine D_801EBB30[];
extern TipLine D_801EC130[];

#endif /* MESSAGES_H */
