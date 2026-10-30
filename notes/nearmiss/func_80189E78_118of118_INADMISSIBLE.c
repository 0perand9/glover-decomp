/* func_80189E78 -- BYTE-EXACT 118/118, REJECTED -- but flagged for REVIEW
 * under this session's proven laws (2026-10-30): the rejection called the single
 * `tbl` local "a no-op construct to defeat cse", yet the now-PROVEN law family
 * says the opposite -- "one load for two consecutive struct writes happens
 * exactly when the write goes through a scalar pointer variable holding the
 * address" is the same mechanism that CLOSED spDraw at 813/813 (values living
 * across blocks / a named pointer home reorganizing allocation). The header's
 * own mechanism note (ROM materializes the table base as a standalone register
 * load before the i*40 expansion; expand_expr both_summands + force_operand
 * operand order make a plain array reference unable to produce it) then makes
 * the `tbl` spelling the POSITIVE reconstruction, not a defeat. Re-attempt as
 * landing candidate with the ten-store mix the file already documents; the
 * same review applies to func_8014D3AC (named in the text below).
 * ORIGINAL VERDICT FOLLOWS -- BYTE-EXACT 118/118, and REJECTED. Do not merge.
 *
 * Rejected by the driver, overriding the agent that produced it. It reaches
 * byte-exactness only by spelling ONE of ten consecutive field stores through
 * a local (`tbl = D_802989D0; tbl[i].pos = *pos;`) while the other nine use
 * `D_802989D0[i]` directly. `tbl` is assigned and read exactly once. Its only
 * effect is to stop cse sharing one row address, which is "a no-op construct
 * to defeat cse" under the contract.
 *
 * The MECHANISM the agent found is real and worth keeping: the ROM
 * materialises the table base into a register as a standalone instruction
 * before the i*40 expansion, and an array reference can never produce that,
 * because expand_expr's both_summands unconditionally puts the multiplication
 * first and force_operand then expands operand 0 before forcing operand 1. So
 * a base register born early IS the surviving trace of a pointer local.
 *
 * But that argues the original had a pointer local -- not that it had this
 * asymmetry. Neither uniform spelling reaches the ROM: both-array comes out
 * 116 instructions against 118, both-pointer collapses to a single row
 * address. When no uniform spelling works, the recovered STRUCTURE is wrong
 * (the two copies may not be adjacent in the original, or may come from a
 * macro or a different function) -- reaching for an asymmetry is the same
 * error as the six other byte-exact candidates this project has rejected.
 *
 * Solve the structure and this should fall out with one consistent spelling.
 */
/* Queue a request in the first free slot of the table, if the midpoint of the
 * segment is close enough to the camera.
 *
 * Two spellings here are forced by the ROM's codegen and are not free choices:
 *
 *  - The comparison is written with the call first. Putting the int->float
 *    conversion first makes its result live across func_80148EBC, so it takes
 *    a callee-saved $f20, which pushes arg8/arg9 up to $f22/$f24, adds a
 *    second pair of swc1/lwc1 saves and grows the frame by 8.
 *
 *  - "tbl" holds the table base and the .pos copy goes through it, while the
 *    .dir copy goes through the array symbol. The ROM materialises the base
 *    into a register as a standalone instruction *before* the i*40 expansion,
 *    which an array reference can never do: expand_expr's both_summands puts
 *    the MULT first in the address rtx, and force_operand then always expands
 *    it before forcing the symbol. So the base was a variable in the original.
 *    It also has to be the .pos copy that uses it and the .dir copy that does
 *    not: with both spelled tbl[i], cse shares one row address and reaches
 *    .dir at 0xC off it, two instructions short of the ROM. Off the symbol,
 *    D_802989D0+12 is a distinct constant, and cse rewrites it against the
 *    base register as the ROM's "addiu $a0,$a0,0xC". */
void func_80189E78(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6,
                   u16 arg7, f32 arg8, f32 arg9) {
    Vec3 mid;
    Req *tbl;
    s32 i;

    func_80149398(&mid, pos, 0.5f, dir, 0.5f);
    if (func_80148EBC(&mid, &D_8028F914) > (f32)(D_801EC7DA * D_801EC7DA)) {
        return;
    }
    for (i = 0; i < 50; i++) {
        if (D_802989D0[i].unk1C == 0) {
            break;
        }
    }
    if (i == 50) {
        return;
    }
    tbl = D_802989D0;
    tbl[i].pos = *pos;
    D_802989D0[i].dir = *dir;
    D_802989D0[i].unk18 = arg2;
    D_802989D0[i].unk19 = arg3;
    D_802989D0[i].unk1A = arg4;
    D_802989D0[i].unk1B = arg5;
    D_802989D0[i].unk1E = arg7;
    D_802989D0[i].unk20 = arg8;
    D_802989D0[i].unk24 = arg9;
    D_802989D0[i].unk1C = arg6;
}
