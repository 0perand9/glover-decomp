/* gu/mtxutil.c -- the four matrix-format helpers of the SDK's graphics utility
 * library, vram 0x801C5300-0x801C5580. Four functions, no pads between them,
 * which is one object.
 *
 * Identification. guMtxF2L (0x801C5300) and guMtxL2F (0x801C5398) name
 * themselves outright: the 0x47800000 / 0x37800000 pair is 65536 and its
 * reciprocal, and the 0xFFFF0000 mask with two pointers 0x20 apart is the
 * RSP matrix's integer/fraction split and nothing else. guMtxIdentF
 * (0x801C5440) writes 1.0 down a stride-0x14 diagonal and zero everywhere
 * else. guMtxIdent (0x801C5490) is the two of them over a 0x40-byte stack
 * matrix. Both reference decompilations group exactly these four in a file of
 * this name.
 *
 * Boundaries. Below: the 8-byte pad ending at 0x801C5300, which the whole
 * region's rule makes a section start. Above: guMtxIdent ends flush on
 * 0x801C5580, where gu/mtxcatf.c begins -- a flush seam, argued from the
 * reference file's function set closing exactly here and from mtxcatf.c's own
 * upper pad.
 *
 * This object emits no .rodata, no .data and no .bss: every constant it uses
 * is an inline lui/mtc1 pair.
 *
 * Two things the ROM forced and that are worth reading before editing.
 *
 *  - guMtxL2F's e1/e2 really are address-taken. The ROM builds an 8-byte frame
 *    and stores both assembled words to 0x0($sp) and 0x4($sp) without ever
 *    reading them back. gcc 2.7 only spills a local it has no pseudo for, so
 *    the original took their addresses -- which is what reinterpreting the
 *    unsigned halves as a signed fixed-point value requires. Dropping the
 *    "*(s32 *)&" and converting the unsigned value directly loses the frame
 *    and the two stores.
 *
 *  - guMtxIdentF and guMtxF2L are inline. guMtxIdent contains both of them
 *    open-coded, and both also exist out of line at their own addresses,
 *    where five other objects call them. Non-static __inline is what produces
 *    both copies; see MATCHING_GUIDE.md. Their out-of-line bodies are
 *    byte-identical either way, so the keyword is recovered from guMtxIdent
 *    alone.
 */
#include "guint.h"

__inline void guMtxF2L(f32 mf[4][4], Mtx *m) {
    s32 i, j;
    s32 e1, e2;
    s32 *ai, *af;

    ai = (s32 *)&m->m[0][0];
    af = (s32 *)&m->m[2][0];

    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            e1 = FTOFIX32(mf[i][j * 2]);
            e2 = FTOFIX32(mf[i][j * 2 + 1]);
            *(ai++) = (e1 & 0xffff0000) | ((e2 >> 16) & 0xffff);
            *(af++) = ((e1 << 16) & 0xffff0000) | (e2 & 0xffff);
        }
}

void guMtxL2F(f32 mf[4][4], Mtx *m) {
    s32 i, j;
    u32 e1, e2;
    u32 *ai, *af;
    s32 q1, q2;

    ai = (u32 *)&m->m[0][0];
    af = (u32 *)&m->m[2][0];

    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            e1 = (*ai & 0xffff0000) | ((*af >> 16) & 0xffff);
            e2 = ((*(ai++) << 16) & 0xffff0000) | (*(af++) & 0xffff);
            q1 = *((s32 *)&e1);
            q2 = *((s32 *)&e2);

            mf[i][j * 2] = FIX32TOF(q1);
            mf[i][j * 2 + 1] = FIX32TOF(q2);
        }
}

__inline void guMtxIdentF(f32 mf[4][4]) {
    s32 i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            if (i == j) {
                mf[i][j] = 1.0f;
            } else {
                mf[i][j] = 0.0f;
            }
}

void guMtxIdent(Mtx *m) {
    f32 mf[4][4];

    guMtxIdentF(mf);

    guMtxF2L(mf, m);
}
