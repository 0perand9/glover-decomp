#ifndef _OS_CONT_H_
#define _OS_CONT_H_

#include "common.h"
#include "PR/os_message.h"

/* The two caller-facing controller records: the SDK's PUBLIC ones, which the
 * game's own files use too (src/game/input.c defines an array of each,
 * gContStatus and gContPads). They were in lib/libultra/src/io/controller.h, the
 * library's private header, and three game files each had a copy; that
 * header includes this one now and so does include/input.h.
 *
 * OSContStatus is four bytes: __osContGetInitData steps `data` by 4
 * ("addiu $t1, $t1, 0x4" at 0x801CFB00), stores a halfword at +0, a byte at
 * +2 and the error nibble at +3. OSContPad is six: osContGetReadData steps by
 * 6, stores a halfword at +0, bytes at +2 and +3 and the error nibble at +4.
 * From the game's side: src/game/input.c shows the 4-byte stride and an
 * lbu at +3 of the first; the 6-byte stride (index * 6, spelled
 * ((i << 1) + i) << 1), lhu / sh at +0 (0x80134474, 0x801358E4) and the two
 * stick bytes at +2 and +3 (0x80134628, 0x80134744) of the second.
 */
typedef struct {
    /* 0x0 */ u16 type;
    /* 0x2 */ u8  status;
    /* 0x3 */ u8  errno;
} OSContStatus;

typedef struct {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} OSContPad;

/* The button masks, for OSContPad.button (src/game/input.c's sPadButtonMasks
 * holds fourteen of them). */
#define A_BUTTON     0x8000
#define B_BUTTON     0x4000
#define Z_TRIG       0x2000
#define START_BUTTON 0x1000
#define U_JPAD       0x0800
#define D_JPAD       0x0400
#define L_JPAD       0x0200
#define R_JPAD       0x0100
#define L_TRIG       0x0020
#define R_TRIG       0x0010
#define U_CBUTTONS   0x0008
#define D_CBUTTONS   0x0004
#define L_CBUTTONS   0x0002
#define R_CBUTTONS   0x0001

/* OSContStatus.errno and the EEPROM calls' result: no device answered
 * ("addiu $v0, $zero, 0x8" at 0x801CFCF0 and 0x801D00BC; input.c tests it
 * against each port's status). lib/libultra/src/io/controller.h repeats it. */
#define CONT_NO_RESPONSE_ERROR 0x8


/* The functions. Each prototype is its definition's own first line (the file
 * is named), on one line; the game's files and the library both see it. A
 * game file that is byte-exact only with another declaration keeps its own,
 * marked PROTOTYPE EXCEPTION, and defines LOCAL_PROTOTYPE_<name> ahead of its
 * includes (notes/reconcile/EXCEPTIONS.md). Maintained with
 * notes/reconcile/sdkproto.py. */
s32 osContInit(OSMesgQueue *mq, u8 *bitpattern, OSContStatus *data); /* io/controller.c */
s32 osEepromProbe(OSMesgQueue *mq); /* io/conteepprobe.c */
s32 osEepromLongRead(OSMesgQueue *mq, u8 address, u8 *buffer, s32 length); /* io/conteeplongread.c */
s32 osEepromLongWrite(OSMesgQueue *mq, u8 address, u8 *buffer, s32 length); /* io/conteeplongwrite.c */
s32 osContStartReadData(OSMesgQueue *mq); /* io/contreaddata.c */
void osContGetReadData(OSContPad *data); /* io/contreaddata.c */

#endif /* _OS_CONT_H_ */
