#ifndef GAME_H
#define GAME_H

/*
 * src/game/game.c (flow): the game state, the level table, level start and
 * exit (stNewLevel, levelExitRequest, levelTransition), the screens between
 * levels (eolScn, eowScn, errorScn, levelSelect, timeTrial, selLang) and the
 * pause menu; the game's enums (modes, levels, worlds, exit reasons,
 * difficulties, languages).
 */

#include "types.h"
#include "actor.h"
#include "menu.h"
#include "records.h"
#include "screen.h"

/* gGameState[0].mode: what gameLoop runs each frame (notes/CALL_TREE.md).
 * Modes 3 and 11 are tested by gameModeHasWorld and set by nothing: every
 * store to the member in the C writes one of the values below (menu.c's
 * cheatStart takes its mode from its two callers, 15 and 2). */
enum GameMode {
    GAME_MODE_MENU = 1,          /* doMenu: the front end */
    GAME_MODE_LEVEL_SELECT = 2,  /* levelSelect */
    GAME_MODE_LEVEL = 4,         /* a level is being played */
    GAME_MODE_CUTSCENE = 5,      /* the levels from LEVEL_INTRO up; a button exits (EXIT_SKIP_INTRO) */
    GAME_MODE_END_OF_LEVEL = 7,  /* eolScn */
    GAME_MODE_NEXT_LEVEL = 8,    /* stNewLevel(gGameState[0].level) */
    GAME_MODE_END_OF_WORLD = 9,  /* eowScn */
    GAME_MODE_TO_WAYROOM = 10,   /* as 8, after a hub portal (EXIT_PORTAL_*) */
    GAME_MODE_ERROR = 13,        /* errorScn */
    GAME_MODE_LANGUAGE = 14,     /* selLang */
    GAME_MODE_TIME_TRIAL = 15    /* timeTrial */
};

/* The 48 records of gLevels, by the names they carry. */
enum LevelId {
    LEVEL_HUB_1,
    LEVEL_HUB_2,
    LEVEL_HUB_3,
    LEVEL_HUB_4,
    LEVEL_HUB_5,
    LEVEL_HUB_6,
    LEVEL_HUB_7,
    LEVEL_HUB_8,
    LEVEL_CAVE,
    LEVEL_ASSAULT_COURSE,
    LEVEL_ATLANTIS_1,           /* 10 */
    LEVEL_ATLANTIS_2,
    LEVEL_ATLANTIS_3,
    LEVEL_ATLANTIS_BOSS,
    LEVEL_ATLANTIS_BONUS,
    LEVEL_CARNIVAL_1,           /* 15 */
    LEVEL_CARNIVAL_2,
    LEVEL_CARNIVAL_3,
    LEVEL_CARNIVAL_BOSS,
    LEVEL_CARNIVAL_BONUS,
    LEVEL_PIRATES_1,            /* 20 */
    LEVEL_PIRATES_2,
    LEVEL_PIRATES_3,
    LEVEL_PIRATES_BOSS,
    LEVEL_PIRATES_BONUS,
    LEVEL_PREHIST_1,            /* 25 */
    LEVEL_PREHIST_2,
    LEVEL_PREHIST_3,
    LEVEL_PREHIST_BOSS,
    LEVEL_PREHIST_BONUS,
    LEVEL_FEAR_1,               /* 30 */
    LEVEL_FEAR_2,
    LEVEL_FEAR_3,
    LEVEL_FEAR_BOSS,
    LEVEL_FEAR_BONUS,
    LEVEL_SPACE_1,              /* 35 */
    LEVEL_SPACE_2,
    LEVEL_SPACE_3,
    LEVEL_SPACE_BOSS_1,
    LEVEL_SPBTWEEN,
    LEVEL_SPACE_BOSS_2,         /* 40 */
    LEVEL_SPACE_BONUS,
    LEVEL_WAYROOM,              /* 0x2A */
    LEVEL_PRESENT,
    LEVEL_FLYTHRU,
    LEVEL_FLYTHRU2,
    LEVEL_INTRO,                /* 0x2E */
    LEVEL_OUTRO,
    LEVEL_COUNT
};

/* gGameState[0].world (levelGetWorld; the index of game.c's world table).
 * levelGetWorld also answers 7 for LEVEL_INTRO and LEVEL_OUTRO. */
enum WorldId {
    WORLD_HUB,
    WORLD_ATLANTIS,
    WORLD_CARNIVAL,
    WORLD_PIRATES,
    WORLD_PREHIST,
    WORLD_FEAR,
    WORLD_SPACE
};

/* gGameState[0].exitReason: levelExitRequest's first argument, what
 * levelTransition does next (notes/subsystems/flow.md has the table). An
 * exit object's kind (Plat.unk18) is the reason it requests. */
enum ExitReason {
    EXIT_LEVEL_DONE = 1,        /* the score screen, then the next level */
    EXIT_NEXT_LEVEL = 2,        /* the next level */
    EXIT_WORLD_DONE = 3,        /* the warp: the world's boss is beaten */
    EXIT_DONE_TO_BONUS = 4,     /* the score screen, then the world's bonus level */
    EXIT_TIME_UP = 5,           /* the clock ran out: the score screen, then the wayroom */
    EXIT_PORTAL_ATLANTIS = 6,   /* 6..11: a hub portal, to that world's wayroom */
    EXIT_PORTAL_CARNIVAL = 7,
    EXIT_PORTAL_PIRATES = 8,
    EXIT_PORTAL_PREHIST = 9,
    EXIT_PORTAL_FEAR = 10,
    EXIT_PORTAL_SPACE = 11,
    EXIT_TO_CAVE = 12,
    EXIT_TO_HUB = 13,           /* the pause menu's "return to castle" */
    EXIT_SKIP_INTRO = 14,       /* mode 5's button: from LEVEL_INTRO to LEVEL_HUB_1 */
    EXIT_QUIT = 15,             /* to the front end */
    EXIT_TO_STAGE_1 = 16,       /* 16..20: the world's level [reason - 16] */
    EXIT_TO_STAGE_2 = 17,
    EXIT_TO_STAGE_3 = 18,
    EXIT_TO_BOSS = 19,
    EXIT_TO_BONUS = 20,
    EXIT_TO_ASSAULT_COURSE = 21,
    EXIT_TO_OUTRO = 22,         /* caveUpdate: all seven crystals placed */
    EXIT_TIME_TRIAL_UP = 23,    /* the time trial's clock ran out */
    EXIT_RESTART = 24           /* the pause menu's restart (time trial) */
};

/* A save slot's unk11, gDifficulties' index (D_801EADB0's strings). */
enum DifficultyLevel {
    DIFFICULTY_EASY,
    DIFFICULTY_NORMAL,
    DIFFICULTY_TIME_TRIAL
};

/* gGameState[0].language (selLang). */
enum Language {
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_GERMAN
};

/* ---- the game-state record at 0x801E7530 ------------------------------ */

/* 0x60 bytes of global game state, declared as an array because five files
 * write it `gGameState[0].member`; nothing matched indexes past element 0, so
 * the element count and whether it was an array at all are NOT established.
 * The name is the address: nothing in the ROM names it.
 *
 * Five files had this struct (as `Sub`, and `Sub7530` in player.c);
 * eight more reach its bytes as globals of their own (gGameState as a scalar,
 * D_801E7531, D_801E753C/3E, D_801E7541/42, D_801E7584/86/8C).
 *
 * THAT THESE ARE MEMBERS OF ONE OBJECT is shown three times over:
 *  - levelEndSave (game.c) reloads the level byte and redoes the
 *    index arithmetic after every store into gBestTimes[]; a bare `s8`
 *    survives those stores and is cse'd (167/168 and the wrong addressing),
 *    a member is not (sched.c's true_dependence exempts only loads that are
 *    !MEM_IN_STRUCT_P).
 *  - playerStateUpdate (player.c): the ROM holds &gGameState[0].unk01 in
 *    $t1 and reads +2, +6, +7, +8 and +9 off it.
 *  - tipsUpdate (worldobj.c) reads unk01 and unk56 off one hoisted
 *    register.
 *
 * THE ALIGNMENT IS 4, and that is load-bearing: hudDraw
 * (screen.c) tests `unk00 == 4 && unk01 == 0x2C`, fold_truthop merges
 * the two into one adjacent-field compare and get_best_mode widens the access
 * to the struct's alignment. At alignment 2 that is an `lhu` against 0x42C;
 * at 4 it is the ROM's `lw` + `and 0xFFFF0000` against 0x042C0000. The s32
 * padding is what gives it; no member the code reaches is 4 bytes wide.
 *
 * worldDone (unk05) starts at 0x801E7535, not 0x801E7534: gameInitFromSlot reduces it to a
 * giv starting at 0x801E7536 with the counter at 1 and the bound `slti 0x7`.
 * It is s8 because playerStateUpdate reads elements 2..5 with `lb`;
 * game.c, which only stores to it, had it u8.
 * fade/fadeTarget (unk0C/unk0E) and starFade/starFadeTarget (unk5C/unk5E) are two (current, target) pairs that step
 * toward each other (screenFadeIsIn tests the first pair for zero by reading
 * both halfwords as one word, the same alignment-4 widening as above); two
 * files declared each pair as a struct of its own
 * (`Fade D_801E753C`, `Fade D_801E758C`). Whether the original had a
 * two-member type inside this record is not something the ROM shows; they
 * are plain members here, which is the smaller claim. That each pair is two
 * members of something, and not a lone s16, IS shown: screenFadeUpdate
 * (game.c) materialises 0x801E753C once and reaches +0 three times
 * and +2 twice through the register, which a bare scalar cannot produce
 * (18/67). That function is byte-identical with the pair as fade/fadeTarget of
 * this record. */
struct GameState {
    /* 0x00 */ s8  mode;            /* game mode (gameLoop's dispatch). 8010E0D0, 8011C7F0, 8014A5C0 */
    /* 0x01 */ s8  level;           /* index into gLevels. all five */
    /* 0x02 */ s8  prevLevel;       /* the level the last exit left. 8011C7F0 */
    /* 0x03 */ s8  world;           /* levelGetWorld(level): 0 the hub, 1..6 the worlds. 8011C7F0, 80165340 */
    /* 0x04 */ s8  prevWorld;       /* the world the last exit left. 8011C7F0 (stores), 80182090 (reads it with lb) */
    /* 0x05 */ s8  worldDone[7];    /* [world] set when its boss is beaten (exit reason 3). 8011C7F0, 80165340 */
    /* 0x0C */ s16 fade;            /* the fade plane's alpha (screenFadeUpdate). 8014A5C0, 801B7B40, 8010E0D0, 8011C7F0 */
    /* 0x0E */ s16 fadeTarget;      /* what `fade` steps toward. 8014A5C0 */
    /* 0x10 */ u8  unk10;           /* 8014A5C0 */
    /* 0x11 */ s8  exitReason;      /* levelExitRequest's reason, levelTransition's switch. 8011C7F0.
                                     * SIGNED: levelTransition reads it with `lb` four times
                                     * (0x80123588, 0x801237F4, 0x80123B48, 0x801244C8) and its switch
                                     * on it sign-extends from eight bits (lbu, addiu -1, sll 24, sra 24
                                     * at 0x80123A80). It was u8 from the functions that only store
                                     * to it (levelExitRequest, levelExitObjUpdate; nmeUpdateRobot in 8019A990):
                                     * `sb` under either type */
    /* 0x12 */ s16 cameoActive;     /* set by cameoUpdateAll while a cameo runs. 801B7B40 and seven more */
    /* 0x14 */ char errorText[0x40]; /* errorScn's message: 80150110 sprintf's into it */
    /* 0x54 */ u8  exitFlags;       /* bit 0 an exit is pending, bit 1 it counts (levelExitRequest). 8011C7F0 */
    /* 0x55 */ u8  caveStep;        /* caveUpdate's step counter, `la $v1` + `lbu`/`sb 0($v1)` at 0x80125C14 */
    /* 0x56 */ s16 language;        /* 0 English, 1 French, 2 German (selLang). 801B7B40 and the front end */
    /* 0x58 */ void *exitObj;       /* 8011C7F0: levelExitObjUpdate stores the object it was called for,
                                     * `sw $s2,%lo(gGameState + 0x58)` at 0x80124A94 and 0x80124D54.
                                     * 8019A990: `sw $s3,%lo(D_801E7588)($at)` at 0x801A0684
                                     * (nmeUpdateRobot), the object platFind(3) returned */
    /* 0x5C */ s16 starFade;        /* the fade star's z (backdropDrawAll). 8014A5C0 */
    /* 0x5E */ s16 starFadeTarget;  /* what `starFade` steps toward. 8014A5C0 */
}; /* 0x60 */

/* Difficulty: one definition for 2 files (8011C7F0, 8018B310). The text is src/game/collect.c's. */
struct Difficulty {
    /* 0x00 */ u8  lives;
    /* 0x01 */ u8  garibsPerLife;
    /* 0x02 */ s16 scorePerLife;
}; /* 0x04 */

/* Level: one definition for 3 files (80118B70, 8011C7F0, 8012C5E0). Merged by notes/reconcile/unify.py from the members each file's code reaches; each member names the first file that does. */
struct Level {
    /* 0x00 */ char name[0x28]; /* 8011C7F0 */
    /* 0x28 */ s32 objBank; /* 8011C7F0 */
    /* 0x2C */ s32 progressIndex; /* 80118B70 */
    /* 0x30 */ s32 sfxRange; /* 8011C7F0 */
    /* 0x34 */ u8 pad34[0x1];
    /* 0x35 */ u8 song; /* 8011C7F0 */
    /* 0x36 */ u16 timeLimit; /* 8012C5E0 */
}; /* 0x38 */

void freeBackdrops(void);
void levelQuit(void);
void loadLevel(s32 level);
void levelSelect(void);
void timeTrial(void);
void gameInitNew(void);
void gameInitFromSlot(void);
void initLevelSystems(void);
/* Takes the level index as an ordinary int: the two callers below both load
 * the byte with a sign-extending `lb` and pass it with no mask, so the
 * parameter cannot be narrower than the sign-extended value. (game.c) */
void stNewLevel(s32 level);
void fadeCreate(void);
void eolScn(void);
void nextLevelStart(void);
void eowScn(void);
void wayroomStart(void);
void errorScn(void);
void screenFadeUpdate(void);
void levelTransition(void);
void levelExitObjUpdate(Plat *o);
s32 gameModeHasWorld(void);
void menuCameraUpdate(void);
void menuCameraOrbitUpdate(void);
void screenSprFree(ScreenSpr *node);
void gameOverUpdate(void);
void pauseMenuUpdate(void);
void selLang(void);
void levelExitRequest(s32 arg0, s32 arg1, s32 arg2);
s32 levelIsBonus(void);
void fadeSetRgb(u8 r, u8 g, u8 b);

extern s32 D_80000300;
extern ListC gBackdrops;
/* The default best times, gBestTimes's backup: six-byte records at alignment
 * 2, the layout four files call LevelBest (game.c's comment has it).
 * A complete type and not `u8[]`, because code decides it: recordsUpdate
 * (records.c, -O2) copies five records at a time with inline
 * lwl/lwr words and an `lh`/`sh` tail (0x80116B08..0x80116B7C), which cc1
 * emits for memcpy only when BOTH declarations are known to be 2-aligned; a
 * cast does not carry alignment into memcpy and an incomplete tag fixes the
 * declaration's at 1 (both measured: lb/sb tails). LevelBest is in
 * include/records.h now; game.c defines the table. The two -O0
 * objects that pass it to memcpy as bytes (savegame.c,
 * main.c) emit calls either way. */
extern LevelBest gBestTimesDefault[];

extern s16 gExitWalkTimer;
extern s16 D_801E7464;
extern s32 gGameOverTick;
extern s32 gScreenTick;
extern Difficulty gDifficulties[];

/* The game-state record; see GameState in include/game.h for what is and is not
 * established about it. */
extern GameState gGameState[];

extern s16 gWarpTimer;
extern s16 gMusicVolumeNow;

/* `lh`/`sh` at every reference in the ROM, and a real variable rather than a
 * constant -- it drives a real `mult`. (game.c) */
extern s16 gSfxVolumeNow;

extern u8 D_801ED403;

extern s32 D_80201004;

/* u8 in src/game/main.c. (game.c) */
extern u8 gPadPort;
extern ActorList gActors;

extern s32 D_80284E98;

extern s32 D_80289398;
extern Fog D_8028D7E0;
extern Actor gFadePlane;
extern Actor gFadeStar;
extern u8 D_802B0D10;

#endif /* GAME_H */
