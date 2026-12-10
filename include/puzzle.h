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
