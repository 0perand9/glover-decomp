#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* A THREE-FUNCTION OBJECT THAT EMITS NO rcsid PAIR:
 * vram [0x80139C40, 0x80139D70), 304 bytes, -O2.
 *
 * func_80139C40 loads the CRC-32 polynomial 0x04C11DB7 (lui 0x04C1 / ori
 * 0x1DB7 at 0x80139C48) and a base of 0x80000000, so it is a checksum
 * routine over RAM.
 *
 * notes/MAIN_CARVE.md reported this boundary as real, 16-aligned fill and
 * could NOT declare it, because "the object it starts owns no run in the
 * table" and notes/TU_MAP.md records that no stampless game object had ever
 * been demonstrated in this ROM. It is demonstrated now, by FOUR proofs, and
 * not one of them is a codegen argument:
 *
 *  1. LOWER SEAM, FILL. Twelve NON-ZERO bytes "30C02E69 64617461 24340000"
 *     -- ASCII ".idata$4", the PE/COFF import-table section name, the same
 *     linker-buffer debris notes/BOUNDARY_CANDIDATES.md catalogues -- sit at
 *     0x80139C34, after func_80139ACC's jr $ra at 0x80139C2C and its delay
 *     slot at 0x80139C30. Three words, non-zero, above an already-spent delay
 *     slot: not a delay slot and not a one-word pad.
 *
 *  2. LOWER SEAM, OPTIMISATION LEVEL. Run 17's object below
 *     ([0x80133E60, 0x80139C34)) is -O0: nine `addu $fp,$sp,$zero`, one per
 *     function. This object has none.
 *
 *  3. UPPER SEAM, PAD. Two zero words at 0x80139D68 and 0x80139D6C, after
 *     func_80139D14's jr $ra at 0x80139D64. Two words, so one delay slot
 *     cannot account for them. check_boundaries.py already reports
 *     code_80139D70 as "PAD, 2 zero word(s) before it -- proof".
 *
 *  4. UPPER SEAM, OPTIMISATION LEVEL. code_80139D70's object above is -O0:
 *     26 `addu $fp,$sp,$zero`, the first at 0x80139D78, which is
 *     func_80139D70's third instruction.
 *
 * So this object is -O2 sandwiched between two -O0 objects, with a fill proof
 * at each end. And it is stampless: scanned over all 304 bytes, not one
 * %hi/%lo pair lands in any of the 55 rcsid runs -- it references no game
 * rodata at all.
 *
 * WHAT THAT COSTS ELSEWHERE, said out loud. The premise "every game object
 * emits a $Revision: pair" is FALSE. It was load-bearing in TU_MAP's
 * code_8014A5C0 dispute, where "the upper object would emit no pair" was
 * counted as the price of the two-object verdict. That verdict was reversed
 * for an unrelated and better reason (__inline), so nothing has to be
 * reopened -- but the completeness premise should not be used again as if it
 * were established.
 *
 * A plausible reason this object has no pair, offered as explanation and NOT
 * as evidence: a CRC-32 routine over RAM is a utility rather than one of the
 * game's own source files, so it need not include the header that carries the
 * pair. notes/MAIN_CARVE.md gives the same reason for the SN host-comms layer
 * at 0x8010D490 and below, which also emits none.
 *
 * OPT LEVEL: -O2, measured for this object (no $fp frame in its 304 bytes)
 * and not inherited -- both neighbours are -O0, so inheriting would have been
 * wrong in either direction. Assembler at -O1 as for every game TU.
 */


#pragma GLOBAL_ASM("asm/nonmatchings/code_80139C40/func_80139C40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80139C40/func_80139CA0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80139C40/func_80139D14.s")
