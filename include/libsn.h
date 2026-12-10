#ifndef LIBSN_H
#define LIBSN_H

/*
 * src/sn/libsn.c (core): SN Systems' PC file-server/debugger client (file
 * comment); SN's library code, not the game's: next to src/sn/exception.s.
 * Original file name unknown.
 */

#include "types.h"

s32 PCopen(char *name, s32 mode);
s32 PCclose(s32 fd);
s32 PCwrite(s32 fd, u8 *buf, u32 len);

#endif /* LIBSN_H */
