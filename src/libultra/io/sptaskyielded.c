/* io/sptaskyielded.c -- osSpTaskYielded, vram 0x801CE8B0-0x801CE8FC. One
 * function, which is the whole object.
 *
 * This file was carved earlier as src/flags.c, with its function unnamed and
 * its parameter described only as "the object". Naming the SP accessors gave
 * it away: the callee is __osSpGetStatus, bit 8 of the result is
 * SP_STATUS_YIELDED and bit 7 is SP_STATUS_YIELD, and the flags word the
 * function folds the bit into at +0x04 is OSTask's t.flags. Behaviour matches
 * the SDK's osSpTaskYielded exactly -- report whether the RSP yielded, and if
 * it was *asked* to yield, record that in the task and clear its DP-wait bit.
 *
 * Boundaries are unchanged from the earlier carve: 4-byte pads on both sides,
 * and both sides are now closed against named objects -- sptaskyield.c below
 * and spgetstat.c above.
 *
 * Matching notes (the body is unchanged from the carve that already verified):
 *   - The status must be unsigned. As a signed int the ">> 8" compiles to sra
 *     where the ROM has srl.
 *   - The shift and the mask must be separate statements. Written as one
 *     expression, "(status >> 8) & 1", gcc routes the intermediate through
 *     $v1; split across two statements it allocates $a0 -- the parameter
 *     register, dead after the call -- and masks in place, which is what the
 *     ROM does.
 */

typedef unsigned int u32;

/* Only the first two words of OSTask are reached from here. */
typedef struct {
    /* 0x00 */ u32 type;
    /* 0x04 */ u32 flags;
} OSTask_t;

typedef struct {
    /* 0x00 */ OSTask_t t;
} OSTask;

#define SP_STATUS_YIELD   0x080
#define SP_STATUS_YIELDED 0x100

#define OS_TASK_YIELDED 0x0001
#define OS_TASK_DP_WAIT 0x0002

extern u32 __osSpGetStatus(void);

int osSpTaskYielded(OSTask *tp) {
    u32 status = __osSpGetStatus();
    u32 result = status >> 8;

    result &= OS_TASK_YIELDED;

    if (status & SP_STATUS_YIELD) {
        tp->t.flags = (tp->t.flags | result) & ~OS_TASK_DP_WAIT;
    }
    return result;
}
