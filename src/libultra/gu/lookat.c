/* gu/lookat.c -- guLookAtF and guLookAt, vram 0x801C4190-0x801C48A0. Two
 * functions, no pad between them, one object.
 *
 * Named by what it builds. Three Gram-Schmidt steps: normalise (at - eye) into
 * the look axis, cross it with the caller's up vector and normalise that into
 * the right axis, cross those two back into a corrected up axis, then write
 * the three as the matrix's three columns with -(eye . axis) along row 3. That
 * is a view matrix and nothing else, and the 0x3C/0x1C/0x2C zero stores with
 * 1.0 at 0x3C are its fourth column.
 *
 * Boundaries. Below: flush on 0x801C4190, where gu/cosf.c ends -- a flush bet,
 * corroborated by the .rodata split. Above: the 12-byte pad at 0x801C4894, a
 * proof.
 *
 * .rodata: this object owns 0x8010C280-0x8010C2A0 -- -1.0 and 1.0 as doubles,
 * once for each of the two functions, because the period assembler pooled each
 * li.d where it met it and cc1 pools per function rather than per file. Four
 * doubles, 32 bytes, reaching the next boundary exactly.
 *
 * THREE THINGS THE ROM FORCED, all of them about the reciprocal square roots.
 *
 *  - The three "len" values are computed in DOUBLE. The ROM loads -1.0 and 1.0
 *    as doubles, does cvt.d.s on the square root, div.d, then cvt.s.d back --
 *    so the source is "-1.0 / sqrtf(...)" with a plain double literal, not
 *    "-1.0f". Writing the f suffix gives a single div.s and loses four
 *    instructions per normalisation.
 *
 *  - The first length is NEGATIVE and the other two are not. -1.0 is used once
 *    (a direct ldc1 at 0x801C4268) where 1.0 is used twice and therefore lives
 *    in the callee-saved GPR pair $s6/$s7 across both uses, re-materialised
 *    into $f18/$f19 with two mtc1s at each one. That is cse hoisting a 64-bit
 *    constant into integer registers, which is worth knowing: a double
 *    constant used more than once in a function does not stay in an FP
 *    register.
 *
 *  - sqrtf() is the builtin. Each "sqrt.s / c.eq.s / bc1t / jal sqrtf" is
 *    cc1's expansion, the call being the NaN fixup path; it reaches
 *    gu/sqrtf.s at 0x801C4030 through the alias in
 *    linker_scripts/hardcoded_syms.txt. There are three of them and the third
 *    is what needed the assembler's FP-compare distance rule to be understood
 *    as a minimum rather than a fixed nop count: at 0x801C439C the compare is
 *    followed by an mfc1 and then a nop before the branch, so the compiler had
 *    already supplied one of the two slots the SDK's assembler requires.
 *
 * guLookAtF is __inline, as the other float-matrix builders in this library
 * are: guLookAt has it open-coded over a 0x40-byte frame and it still exists
 * out of line at its own address.
 */
#include "guint.h"

__inline void guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt,
                        f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp) {
    f32 len, xLook, yLook, zLook, xRight, yRight, zRight;

    guMtxIdentF(mf);

    /* The look axis, pointing from the eye towards the target and then
     * negated, which is what puts the viewer looking down -z. */
    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;
    len = -1.0 / sqrtf(xLook * xLook + yLook * yLook + zLook * zLook);
    xLook *= len;
    yLook *= len;
    zLook *= len;

    /* up x look */
    xRight = yUp * zLook - zUp * yLook;
    yRight = zUp * xLook - xUp * zLook;
    zRight = xUp * yLook - yUp * xLook;
    len = 1.0 / sqrtf(xRight * xRight + yRight * yRight + zRight * zRight);
    xRight *= len;
    yRight *= len;
    zRight *= len;

    /* look x right, which corrects the caller's up vector for any component
     * along the look axis. The parameters are reused as the destination. */
    xUp = yLook * zRight - zLook * yRight;
    yUp = zLook * xRight - xLook * zRight;
    zUp = xLook * yRight - yLook * xRight;
    len = 1.0 / sqrtf(xUp * xUp + yUp * yUp + zUp * zUp);
    xUp *= len;
    yUp *= len;
    zUp *= len;

    mf[0][0] = xRight;
    mf[1][0] = yRight;
    mf[2][0] = zRight;
    mf[3][0] = -(xEye * xRight + yEye * yRight + zEye * zRight);

    mf[0][1] = xUp;
    mf[1][1] = yUp;
    mf[2][1] = zUp;
    mf[3][1] = -(xEye * xUp + yEye * yUp + zEye * zUp);

    mf[0][2] = xLook;
    mf[1][2] = yLook;
    mf[2][2] = zLook;
    mf[3][2] = -(xEye * xLook + yEye * yLook + zEye * zLook);

    mf[0][3] = 0;
    mf[1][3] = 0;
    mf[2][3] = 0;
    mf[3][3] = 1;
}

void guLookAt(Mtx *m, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt,
              f32 xUp, f32 yUp, f32 zUp) {
    f32 mf[4][4];

    guLookAtF(mf, xEye, yEye, zEye, xAt, yAt, zAt, xUp, yUp, zUp);

    guMtxF2L(mf, m);
}
