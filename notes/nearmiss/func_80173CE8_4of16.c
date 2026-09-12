/* func_80173CE8 -- code_80165340 (main1d carve), 4/16 words.
 *
 * Measured: AS_OPT=-O1, `bash tools/try_match.sh <this> func_80173CE8 '-O2 -G0'`.
 * The instruction MULTISET is otherwise right and the length is right (17
 * built against 16 target, the extra word being the second lui/%lo macro
 * discussed below).
 *
 * WHAT IS WRONG, precisely.  The ROM keeps the ADDRESS of D_8028FBF4 in $a1
 * and dereferences it twice at offset zero:
 *
 *     lui   $a1, %hi(D_8028FBF4)
 *     addiu $a1, $a1, %lo(D_8028FBF4)
 *     lh    $v1, 0x0($a1)
 *     ...
 *     sh    $a2, 0x0($a1)          (in a bnel's annulled delay slot)
 *
 * This candidate, with D_8028FBF4 as a bare `extern s16`, emits the absolute
 * macro at BOTH references instead -- `lh $v1, D_8028FBF4` and
 * `sh $a1, D_8028FBF4`, i.e. two lui/%lo pairs:
 *
 *     lui  $v1, %hi(D_8028FBF4) / lh $v1, %lo(D_8028FBF4)($v1)
 *     ...
 *     lui  $at, %hi(D_8028FBF4) / sh $a1, %lo(D_8028FBF4)($at)
 *
 * That is exactly the member-versus-scalar split tabulated in notes/TU_MAP.md
 * under code_8014A5C0, and confirmed independently by this same carve on
 * D_8029040C in src/code_801779C0.c: a struct member referenced two or more
 * times in one extended basic block gives `la SYM+off` then `0($reg)`, while
 * a bare scalar gives the absolute macro at every reference.  Two references
 * fall in one basic block here (the load and the annulled store), so
 *
 *     D_8028FBF4 MUST BE AN AGGREGATE MEMBER, NOT A BARE SCALAR.
 *
 * WHY IT IS NOT JUST FIXED, and this is the whole point of preserving it.
 * The ROM tells us D_8028FBF4 is a member.  It does NOT tell us of what.  The
 * `la` folds the field offset into the relocation, so every offset within a
 * containing struct produces the identical two instructions -- the base is
 * unrecoverable from this function.  Inventing an aggregate to obtain the
 * codegen would be the forbidden move: the HANDOFF rejects declaring a scalar
 * as an array or a one-field struct to flip gcc 2.7's MEM_IN_STRUCT_P, and
 * func_8014D3AC is the standing precedent (73/73 by that trick, rejected,
 * later matched 73/73 honestly).  So this is NOT to be closed by wrapping
 * D_8028FBF4 in whatever aggregate makes it score.
 *
 * WHAT WOULD CLOSE IT.  An independent pin on the containing object, of the
 * kind src/code_801B7B40.c supplied for D_802903C0 -- that is what let the
 * count in func_801779C0 be declared a member legitimately and match 12/12.
 * Two routes:
 *   * a function anywhere in the ROM that forms ONE base register and
 *     dereferences it at two DIFFERENT offsets in the 0x8028FB94-0x8028FBF4
 *     cluster.  That would give the base and the extent at once.  Not yet
 *     searched for.
 *   * a matched TU that declares a neighbour.  src/code_8015C350.c currently
 *     declares `extern u8 D_8028FBFB;` -- 0x8028FBF4 + 7 -- as a bare scalar,
 *     which does NOT settle it: that function reads it once, so member and
 *     scalar are indistinguishable there.  It is a hint that the cluster may
 *     be separate named globals rather than one record, which would make this
 *     function unmatchable as written and mean the real answer is elsewhere.
 *
 * The referenced neighbourhood, from a ROM-wide %hi/%lo scan, is a dense
 * mixed-type cluster with no gap: 0x8028FB94 (lw) 0x8028FB98 (sw) 0x8028FBA0
 * (addiu, so an array base) 0x8028FBB0/B4 (sw) 0x8028FBB8/C0 (addiu)
 * 0x8028FBBC (lw) 0x8028FBC4 (swc1) 0x8028FBCC (lwc1) 0x8028FBD0 (sw)
 * 0x8028FBD8/DA (sh) 0x8028FBDC (lh) 0x8028FBE0/E4 (sw) 0x8028FBE8/EA (lh)
 * 0x8028FBEC (sb) 0x8028FBED (lb) 0x8028FBEE (addiu) 0x8028FBF0 (lw)
 * 0x8028FBF4 (lh).  Nothing above +0 is referenced, so 0x8028FBF4 is the top
 * of the cluster.
 *
 * The rest of the function is settled and should not be re-derived:
 *   * the `lbu` / `addiu -4` / `sltiu 2` opening is cc1's range test for
 *     `D_801E7530 == 4 || D_801E7530 == 5` on a u8, and reproduces exactly;
 *   * arg0 is s16, not s32: the `sll`/`sra` 16 pair narrowing $a0 before the
 *     `slt` only appears when the parameter needs narrowing, and the store
 *     writes the UNnarrowed $a0 copy, which is correct for an s16 store;
 *   * the trailing `bnel` with the store in its annulled delay slot is the
 *     max-update idiom: taken (global < arg0) executes the store, not taken
 *     nullifies it.  Nothing needs to be done to obtain it.
 */
#include "common.h"

extern u8  D_801E7530;
extern s16 D_8028FBF4;

void func_80173CE8(s16 arg0) {
    if (D_801E7530 == 4 || D_801E7530 == 5) {
        if (D_8028FBF4 < arg0) {
            D_8028FBF4 = arg0;
        }
    }
}
