/* HEADER ONLY -- NO C BODY. This file was preserved with its diagnosis but
 * without the code it describes, so the candidate itself was lost. It is
 * superseded by _Ldtob_266of272.c, which was rebuilt from the ROM, comes out
 * at the ROM's exact length, and confirms every fact recorded below.
 */
/* _Ldtob, libc/xldtob.c at 0x801D3020 -- 143/272 flat, 246/272 LCS, ONE
 * instruction long. Derived from the ROM disassembly; score it with
 *
 *     SDK=1 AS_OPT=-O2 SEGSCORE=1 bash tools/try_match.sh \
 *         notes/history/nearmiss/_Ldtob_246of272.c _Ldtob_801D3020 '-O2 -G0'
 *
 * The whole control structure is recovered and matches. What follows is what
 * the ROM pinned along the way, then what is still open.
 *
 * PINNED, each by a measurement rather than a guess:
 *
 *   The frame proves the ldiv_t is a BLOCK-SCOPE local. ac gets 0x18 as the
 *   only function-scope BLK local, the address-taken `xexp` gets 0x38 in the
 *   scalar phase, and the ldiv return lands at 0x40 -- above the scalar. A
 *   function-scope `ldiv_t` would have taken 0x38 in the BLK phase and pushed
 *   xexp up, so the declaration has to sit inside the inner digit loop, where
 *   its slot is assigned during body expansion.
 *
 *   The three-byte Inf/NaN copy is an INLINED memcpy, not three char
 *   assignments. The ROM's `lb`/`sb` triples are movqi mem-to-mem pieces and
 *   it loads px->s exactly ONCE; three `px->s[i] = q[i]` statements reload
 *   px->s before each store, because a QImode store at a varying address wipes
 *   cse's entire memory table. (This also confirms xldtob.c lets the memcpy
 *   builtin expand, unlike the game's own objects, whose local extern
 *   declarations disable it.)
 *
 *   px->s must be read into a local BEFORE the Inf/NaN string is selected.
 *   The ROM's `lw $a3, 0x8($s3)` sits in the block ahead of the `bne`, which
 *   sched1 cannot reach across; leaving it as memcpy's argument puts it after
 *   the branch and costs 13 words.
 *
 *   The two exponent-scaling loops INDEX the powers table; they do not walk a
 *   pointer. `for (pd = powers; ...)` puts the `la` ahead of the loop's entry
 *   guard, while the ROM has it after -- which is where loop.c puts a giv's
 *   initialisation, in the preheader. Worth 19 words.
 *
 *   Each scaling loop needs its OWN counter, not the `i` the digit loop and
 *   the rounding step reuse. The ROM keeps the counter in $v1, a call-clobbered
 *   register, which global-alloc can only choose for an allocno that crosses
 *   no call; sharing `i` with the digit loop stretches the live range across
 *   the ldiv call and forces $s0.
 *
 *   The digit loop's condition is `0 < nsig && 0.0 < x`, in THAT order. The
 *   reverse order costs 13 words: the ROM's `and $v0, $v0, $v1` takes the
 *   integer test as its first operand, and which operand lands where decides
 *   whether the 1/0 materialisation sits before the compare or in the
 *   branch's delay slot.
 *
 *   The exponent conversion is `xexp * 30103 / 100000 - 4` in int arithmetic:
 *   0x7597 is 30103 and the magic 0x14F8B589 with `mfhi >> 13` is a signed
 *   divide by 100000, i.e. multiplication by log10(2).
 *
 * STILL OPEN, and this is where the one extra instruction is:
 *
 *   The DIVIDE branch truncates its counter to short and the MULTIPLY branch
 *   does not. The ROM's divide branch is `and $v0` / `sll 16` / `sra 16` /
 *   `blez` / `sh $v0`, i.e. it stores the untruncated value into xexp and
 *   sign-extends a REGISTER for the loop count -- which is cse forwarding the
 *   store rather than reloading, so the source assigns xexp first and copies
 *   it into the counter. That is the `xexp &= ~3; for (k = xexp, ...)` spelling
 *   used here and it is worth 3 words, but the register assignment around it
 *   is still not the ROM's.
 *
 *   NOT the lever, measured: the 'f' arm's `px->prec + 10 + xexp`. The ROM
 *   computes (prec + 10) first and this candidate computes prec + (xexp + 10),
 *   but all four spellings -- `prec + 10 + xexp`, `prec + xexp + 10`,
 *   `(prec + 10) + xexp`, and the two-statement `nsig = prec + 10; nsig +=
 *   xexp;` -- assemble to the same 273 instructions and the same 143. fold
 *   normalises the chain, so the difference has to come from somewhere else.
 *
 *   Also not the lever: `nsig = (p - ac) - 1` in place of `nsig = p - 1 - ac`
 *   is three words WORSE (116 against 143). The ROM computes `p - 1` into a
 *   register first, which by the fold rule in MATCHING_GUIDE.md means the
 *   decrement was a separate statement -- but no separate-statement spelling
 *   tried here recovers it without breaking the surrounding schedule.
 */
