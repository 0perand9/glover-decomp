#ifndef MESSAGES_H
#define MESSAGES_H

/*
 * src/game/messages.c (frontend): text-less: every message the game draws
 * (run 15) and the tables pointing at them
 */

#include "types.h"

/* CreditLine: one definition for 2 files (80114740, 8012C5E0). The text is src/game/records.c's. */
struct CreditLine {
    /* 0x00 */ u8 *name;
    /* 0x04 */ u8 *heading;
};

extern char *D_801EAD20[][3];
extern char *D_801EADB0[][3];
extern char *D_801EADF8[][3];
extern CreditLine D_801EAF00[];

#endif /* MESSAGES_H */
