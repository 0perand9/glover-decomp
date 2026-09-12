/* func_801CE8B0 at vram 0x801CE8B0.
 *
 * Queries __osSpGetStatus about the object, extracts one status bit from bit 8 of
 * the result, and if bit 7 is set folds that bit into the object's flags word
 * while clearing bit 1. The extracted bit is returned either way.
 *
 * Matching notes (GCC 2.7.2.3 -O2):
 *   - The query result must be unsigned. As a signed int, ">> 8" compiles to
 *     sra where the original has srl.
 *   - The shift and the mask must be separate statements. Written as one
 *     expression, "(r >> 8) & 1", gcc routes the intermediate through $v1;
 *     split across two statements it allocates $a0 -- the parameter register,
 *     dead after the call -- and masks in place, which is what the ROM does.
 */

typedef unsigned int u32;

typedef struct Thing {
    int unk0;
    int flags;  /* 0x4 */
} Thing;

extern u32 __osSpGetStatus(Thing *arg);

int func_801CE8B0(Thing *arg) {
    u32 r = __osSpGetStatus(arg);
    u32 bit = r >> 8;

    bit &= 1;

    if (r & 0x80) {
        arg->flags = (arg->flags | bit) & ~2;
    }
    return bit;
}
