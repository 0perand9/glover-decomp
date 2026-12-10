#ifndef PUZZLE_H
#define PUZZLE_H

/*
 * src/game/puzzle.c (world): puzzleAdd/puzzlesUpdate, conditions and
 * actions ("Puzzle")
 */

#include "types.h"
#include "maths.h"

/* ---- puzzles (puzzle.c's registry at 0x802994B0) ------------------ */

/* Generic list links. puzzle.c's four link functions take the list as
 * a parameter rather than naming a global, so the same pair serves two
 * different owning types (CondList, its count at +0x10; ActionList, at
 * +0x28); a list's own first two words are its sentinel's links, and the
 * nodes are walked through casts to their own types, as that file does. */
struct DLink {
    /* 0x00 */ struct DLink *prev;
    /* 0x04 */ struct DLink *next;
};

/* One condition of a puzzle, "Condition" (0x10) to the loader: the kind of
 * test, what it is about (a platform id, a variable, a group, a power-up),
 * the value expected, and for the volume kinds a shape at +0x0C ("CamCond",
 * 0x24; landload.c completes the tag, puzzle.c reads it as a box
 * or a cylinder). conditionTest evaluates one. Views: Cond (landload.c,
 * puzzle.c), SubB (game.c). */
struct Condition {
    /* 0x00 */ DLink links;
    /* 0x08 */ u8    kind;
    /* 0x09 */ u8    subject;
    /* 0x0A */ s16   value;
    /* 0x0C */ struct CamCond *volume;
}; /* 0x10 */

/* What an action carries, "CamAction" (0x18): a position or a single value
 * in its first word (kind 40's is a picture's key) and a fourth float. +0x0C
 * is an f32: puzzle.c tests it < 0 and negates it into a float; the
 * loader, which had s32, only memcpy's to its address. */
struct CamAction {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ u8    pad10[8];
}; /* 0x18 */

/* One action of a puzzle, "Action" (0x28): a countdown at +0x08, reloaded
 * from +0x0A (plus a random 0..5 step when flag 0x200 is set) and fired
 * through actionDo when it reaches zero; -1 is idle. The twelve bytes at
 * +0x14 are read both ways by actionDo -- as up to six halfwords (lh at
 * 0x8018ECB0..0x8018ECD4, lhu at 0x8018EC08) and as a vector (copied whole at
 * 0x8018F114, lwc1 at 0x8018FDC4) -- and the loader fills them either way by
 * kind, so they are a union. Views: NodeG (puzzle.c, the text),
 * Action (landload.c), SubA (game.c). */
struct Action {
    /* 0x00 */ DLink links;
    /* 0x08 */ s16   timer;
    /* 0x0A */ s16   delay;
    /* 0x0C */ s16   kind;
    /* 0x0E */ s16   target;
    /* 0x10 */ f32   value;
    /* 0x14 */ union {
        Vec3f vec;
        s16   w[6];
    } args;
    /* 0x20 */ s32   flags;
    /* 0x24 */ CamAction *cam;
}; /* 0x28 */

/* Condition.kind: what conditionTest tests. 0..17 and 22..23 are about every
 * platform with the id Condition.subject (all must pass); the rest name
 * their own subject. "ON" is standing on it (ActCol.plats[0]), "TOUCHES"
 * touching it (plats[2]); a "_CHANGE" kind is the frame that changes, on
 * or off by Condition.value. The volume kinds (COND_ALWAYS..
 * COND_PLAYER_IN_CYLINDER) carry a "CamCond" shape. */
enum CondKind {
    COND_PATH_STOPPED_AT     = 0,  /* the path's last stop is `value` and the platform is still */
    COND_SPIN_STOPPED_AT     = 1,  /* the spin stopped at stop `value` (-1: stopped anywhere) */
    COND_ORBIT_WAITING_AT    = 2,
    COND_PATH_ARRIVES        = 3,  /* the frame the path reaches stop `value` (-1: about to reach one) */
    COND_SPIN_ARRIVES        = 4,
    COND_ORBIT_ARRIVES       = 5,
    COND_PLAYER_ON           = 6,
    COND_PLAYER_ON_CHANGE    = 7,  /* value 2: on, by a pound landing */
    COND_BALL_ON             = 8,
    COND_BALL_ON_CHANGE      = 9,
    COND_NME_ON              = 10,
    COND_NME_ON_CHANGE       = 11,
    COND_PLAYER_TOUCHES      = 12,
    COND_PLAYER_TOUCH_CHANGE = 13,
    COND_BALL_TOUCHES        = 14,
    COND_BALL_TOUCH_CHANGE   = 15,
    COND_NME_TOUCHES         = 16,
    COND_NME_TOUCH_CHANGE    = 17,
    COND_VAR_EQ              = 18, /* gPuzzleVars[subject] against value (subject >= 100: against gPuzzleVars[value]) */
    COND_VAR_NE              = 19,
    COND_VAR_GT              = 20,
    COND_VAR_LT              = 21,
    COND_AT_BOUND            = 22, /* the platform sits on bound `value` of its Plat_Conf */
    COND_REACHES_BOUND       = 23, /* ... and did not last frame */
    COND_NMES_DEAD           = 24, /* the enemies of group `subject` all dead (value 1) or not */
    COND_ALWAYS              = 25,
    COND_PLAYER_IN_BOX       = 26,
    COND_PLAYER_IN_SPHERE    = 27,
    COND_BALL_IN_BOX         = 28,
    COND_BALL_IN_SPHERE      = 29,
    COND_CAMERA_IN_BOX       = 30,
    COND_CAMERA_IN_SPHERE    = 31,
    COND_PLAYER_IN_CYLINDER  = 32,
    COND_NEVER               = 33,
    COND_COLLECTIBLE         = 34, /* value 0/1: a pickup tagged `subject` there or not; 2/3: a live garib of group `subject` */
    COND_POWERUP             = 35  /* power-up `subject` running (value 1) or not */
};

/* CondList.needed: 0 (the script's AND) needs every condition, n (OR is 1,
 * ANY gives n) needs n of them. */
#define COND_NEEDED_ALL 0
#define COND_NEEDED_ONE 1

/* Action.kind: what actionDo does. The platform kinds act on every platform
 * with the id Action.target. 27, 29, 30, 31, 32 (camera) and 38 stay
 * numbers. */
enum ActionKind {
    ACTION_PATH_SPEED      = 0,  /* Plat.maxSpeed (a negative target lifts platform -target instead) */
    ACTION_SPIN_SPEED      = 1,
    ACTION_ORBIT_SPEED     = 2,
    ACTION_PATH_GOTO       = 3,  /* make for stop `value` */
    ACTION_SPIN_GOTO       = 4,
    ACTION_SPIN_PAUSE      = 5,
    ACTION_SPIN_AXIS       = 6,
    ACTION_SWITCH          = 7,  /* on or off: vents, buzzers, and per the flags a fan, teleport, catapult, harm */
    ACTION_CARRY           = 8,  /* Plat.carry, PLAT_FLAG_CARRIES */
    ACTION_SHOW            = 9,  /* show, or hide (destroy, with a Plat_Dest) */
    ACTION_FALLS           = 10, /* actor flag 1 */
    ACTION_VAR_SET         = 11,
    ACTION_VAR_ADD         = 12,
    ACTION_VAR_SUB         = 13,
    ACTION_PICKUP          = 14, /* collectNew */
    ACTION_NME_APPEAR      = 15,
    ACTION_VELOCITY        = 16,
    ACTION_CAM_SHOT_PLAT   = 17, /* camFixedShot at the platform */
    ACTION_CAM_SHOT        = 18,
    ACTION_CAM_MARK        = 19, /* remember a position for a shot this frame */
    ACTION_CAM_DIST        = 20,
    ACTION_CAM_HEIGHT      = 21,
    ACTION_NME_STEP        = 22,
    ACTION_WIND            = 23,
    ACTION_GARIB_RELEASE   = 24,
    ACTION_CAM_BASE_HEIGHT = 25,
    ACTION_CAM_WANT_DIST   = 26,
    ACTION_CAM_GLIDE       = 28,
    ACTION_WATER_LEVEL     = 33,
    ACTION_QUAKE           = 34,
    ACTION_GRAVITY         = 35,
    ACTION_CAMEO           = 36,
    ACTION_PATH_DIR        = 37,
    ACTION_SOUND           = 39,
    ACTION_BACKDROP        = 40,
    ACTION_FOG             = 41,
    ACTION_SCORE           = 42
};

/* Action.flags. */
#define ACTION_FLAG_STOP_AT_FIRST 0x001 /* the speed kinds: PLAT_STOP_AT_FIRST */
#define ACTION_FLAG_STOP_AT_NEXT  0x002 /* ... PLAT_STOP_AT_NEXT */
#define ACTION_FLAG_NOW           0x004 /* the speed kinds: a waiting platform goes at once */
#define ACTION_FLAG_FAN           0x008 /* ACTION_SWITCH: the platform's fan */
#define ACTION_FLAG_TELEPORT      0x010 /* ... its teleport */
#define ACTION_FLAG_CATAPULT      0x020 /* ... its catapult */
#define ACTION_FLAG_HARMFUL       0x040 /* ... PLAT_FLAG_HARMFUL */
#define ACTION_FLAG_VALUE_IS_VAR  0x080 /* the variable kinds: the value names a variable */
#define ACTION_FLAG_VENTS         0x100 /* ACTION_SWITCH: the vents with the target id */
#define ACTION_FLAG_RANDOM_DELAY  0x200 /* actionsStart adds 0..25 frames to the delay */
#define ACTION_FLAG_BUZZERS       0x400 /* ACTION_SWITCH: the buzzers with the target id */

struct CondList {
    /* 0x00 */ DLink sentinel;
    /* 0x08 */ u8    unk08[8];
    /* 0x10 */ s32   count;
    /* 0x14 */ s16   needed;
    /* 0x16 */ s16   repeats;
}; /* 0x18 */

struct ActionList {
    /* 0x00 */ DLink sentinel;
    /* 0x08 */ u8    unk08[0x20];
    /* 0x28 */ s32   count;
    /* 0x2C */ s32   running;
}; /* 0x30 */

/* A puzzle, "Puzzle" (0x50, puzzleNew): its conditions and its actions.
 * Views: NodeH (puzzle.c, game.c), Puzzle
 * (landload.c). */
struct Puzzle {
    /* 0x00 */ struct Puzzle *prev;
    /* 0x04 */ struct Puzzle *next;
    /* 0x08 */ CondList   conds;
    /* 0x20 */ ActionList actions;
}; /* 0x50 */

/* The puzzles' registry at 0x802994B0, count behind the sentinel (and the
 * 100-entry table puzzleListInit clears alongside it). */
struct PuzzleList {
    /* 0x00 */ Puzzle sentinel;
    /* 0x50 */ s32    count;
};

void condListAdd(DLink *n, CondList *l);
void actionListAdd(DLink *n, ActionList *l);
void puzzleListInit(void);
Puzzle *puzzleNew(void);
void puzzlesUpdate(void);
s32 actionHasCamAction(s16 a);
s32 condHasCamCond(s16 a);

/* puzzle.c's .bss, in its order: a position, a word, the puzzles and
 * a hundred words. */
extern Vec3f gPuzzleCamPos;
extern s32 gPuzzleCamFrame;
extern PuzzleList gPuzzleList;
extern s32 gPuzzleVars[100];

#endif /* PUZZLE_H */
