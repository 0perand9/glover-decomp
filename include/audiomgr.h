#ifndef AUDIOMGR_H
#define AUDIOMGR_H

/* The audio manager's interface (the SDK sample's audiomgr.h), shared by the
 * two IDO-compiled audio objects that use it: code_801C2C10.c, the manager,
 * and code_801BF800.c, which configures and creates it. */

#include "common.h"

typedef struct {
    /* 0x00 */ u32 outputRate;
    /* 0x04 */ u32 framesPerField;
    /* 0x08 */ u32 maxACMDSize;
} AMConfig;

#endif /* AUDIOMGR_H */
