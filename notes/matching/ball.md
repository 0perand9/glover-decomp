# src/game/ball.c: matching notes

The measurements and history that used to stand in comments in
src/game/ball.c (and include/ball.h), moved here verbatim in refactor step 2
(2026-12-10) so the code reads as code. The source keeps a one-line pointer
where a construct needs its evidence; the rulings it rests on are in
HANDOFF.md. Names inside the quoted blocks are as they were when written
(notes/names/physics.tsv maps old to new: argN/spXX were renamed in step 2.3,
func_/D_ names in step 2.4).

## ballInit

```
/* Sets the ball up for a level: its kind from the save slot's difficulty
 * byte, the four trail actors unlinked and given their starting
 * orientations (each an axis and an angle, normalised and turned into a
 * quaternion), the seven ball textures bound, then the ball's actor itself
 * -- behaviour, radius 180 * gPlayerSizeScale, the three extra collision spheres
 * with the positions the hands' actors start from, shadow size 0.85 of the
 * radius -- and the ball state cleared. From level 0x2E on the ball has no
 * flags.
 * The first five member stores are in the one order of the 120 that gives
 * the ROM's registers (unkD8 in $v1 and the flag word in $a1): cse and the
 * scheduler leave the stores to distinct members free to move, so the ROM's
 * order (unk70, unk34.x, unk20, unk28) is not the source's; unk20 comes
 * second, unk34.x and unk28 after it in either order (measured over all the
 * permutations). The spheres' paired radii are chained assignments (the
 * +0x1C store first). */
```

## ballHit

```
/* The timer test and the distance test are one `&&`: when the distance test
 * fails the ROM falls into the mode block (bc1f to 0x801AECC4), and that block
 * tests the timer again (0x801AED1C), which an if/else on the timer would make
 * dead. */
```

## ballUpdate

```
/* The ball's frame, in the order it runs:
 *  - the squash sHitMarkScale moves a quarter of the way to gHitMarkScaleTarget;
 *  - while a trail actor has just been shed (unk162 frames left) the ball
 *    throws a puff off the last one and is pushed back by it, with sparks on
 *    a behaviour that has them, and sound slot 1 follows the count;
 *  - the rolling sound (slot 0): its volume from the speed over gravity and
 *    its pitch from the ball's kind while the ball is on something, faded
 *    out by 30 a frame otherwise;
 *  - unk160 > 0 sheds a circling particle whose colour cycles; a negative
 *    one counts up to zero;
 *  - the change of look runs for sLookBlendFrames frames (ballBlendPalette), unk11C
 *    counting them;
 *  - with D_801EFCFC set the ball is taken out of play and, without
 *    D_801EFCF8, parked at gBallStart, which ends the frame;
 *  - on a surface of material 10 or 11, moving faster than 3 across it, the
 *    ball starts to grow (powerUpStart) or, once growing, its target radius
 *    rises by sGrowStep a frame to 18 (40 in level 0x1C); while it is grown
 *    the look and the behaviour follow the radius, and it pops
 *    (ballShrink) on flag 8 or a hard knock, and in level 0x1C outside
 *    z < -42 on a knock against a wall, where it is put back above the
 *    player;
 *  - its opacity, the timer that drops unk2C, the glow and sparks of kind 6;
 *  - while unk104 runs, the three spheres of the hands swell or shrink with
 *    unk108 and the hands' actors are carried on them; at its end the ball's
 *    textures are put back and the hands linked in;
 *  - the power-up it carries (unk020) circles it, or the player once the
 *    ball is gone, spins, shrinks over its last 30 frames and sparkles;
 *  - the ball's scale and shadow follow its radius;
 *  - from frame 0x32 of unk1A it is drawn to the player, its speed eased
 *    towards 0.6 by a tenth a frame at most;
 *  - bursting (unk1E == 2): the player is sent to state 0x2A, the ball
 *    scatters pieces every fourth frame of unk00, and playerLoseLife ends it.
 *
 * What the ROM fixes that is not obvious:
 *  - THE VECTOR MACROS, at five places, each required. `&obj.member` is a sum
 *    under this cc1 (c-typeck.c builds base + offset for the address of a
 *    member), so `(&obj.vec)->y` is not folded back to `obj.vec.y`: the
 *    vector's address goes into a register and the component is an offset
 *    from it. That is what the ROM has, and include/maths.h has the
 *    macros and the other files that need them.
 *      . The speed clamp, VSCALE(&gBall.vel, MAX(0.9, maxSpeed / speed)),
 *        0x801B08FC..0x801B09D4. Per component the ROM divides afresh
 *        (div.s at 0x801B08FC, 0x801B0938, 0x801B0984), loads its own 0.9,
 *        loads the component by its own address (0x801B0954, 0x801B09A0) and
 *        stores it 0 / 4 / 8 off a register holding &unk58, which is built
 *        again for y and for z (la $v0 at 0x801B0960 and 0x801B09AC; for x
 *        it is the copy at 0x801B08F8 of the $s1 the `+=` above left). The
 *        macro gives all of it: the argument is expanded three times, the
 *        address is forced into a register once per statement, cse folds
 *        the load (it knows what the register holds) and cannot fold the
 *        store, which stands behind the join of the MAX's two arms. The
 *        members written out reach y and z by their own addresses (1999 of
 *        2038 instructions the ROM's); the scale held in a variable is one
 *        division (1982); a pointer local is one register for everything
 *        (1986); inline functions taking the vector, 1978.
 *      . VCOPY, VSCALE and the address handed to vec3RotateQuat in the hands'
 *        loop all take &unk058[i + 1].unk00: the address of an element is
 *        pointer arithmetic, where the front end multiplies the index and
 *        its constant term apart, so the ROM scales i there (0x801B00D4..DC,
 *        offsets 0x7C..0x84) while the radius, a member read directly,
 *        scales i + 1 (0x801B0094..A4, offsets 0x70 and 0x74). With the copy
 *        a plain assignment 2030 of 2038; with the scaling written on the
 *        members 2029.
 *      . VADD into the hand's position forms that address once and stores
 *        0 / 4 / 8 off it (0x801B01EC..0x801B0214); the members written out
 *        index each store separately (2042 instructions for 2038).
 *    VEC_LEN on either side of the clamp is a choice (the sums written out
 *    are byte-identical); it is the spelling src/game/game.c uses for
 *    the same vector.
 *  - `maxSpeed` is a variable: the ROM loads the 0.6f once (0x801B08E8) and
 *    divides by it at three places behind joins, where cse cannot carry a
 *    constant. As a literal it is loaded three times and the pool has two
 *    more entries (2042 instructions).
 *  - the trail's index is a local of its own (`n`), not the loop counter:
 *    the ROM keeps n * 0xE4 in $s3 across four calls and the clamped index
 *    itself in a scratch register.
 *  - `unkD4->unk18.i = unkD4->unk1C = 0` is one chain: the pointer is loaded
 *    once (0x801AF770); as two statements it is reloaded behind the first
 *    store.
 *  - unk15C is `MAX(0.01, ...)` assigned straight to the member and passed
 *    on from it: one store, in the call's delay slot, of the argument
 *    register (sw $a2,0($a3) at 0x801AF9BC).
 *  - ActCol's eight spheres are one array at +0x58 (`unk058[i + 1]` above
 *    needs the index to count from the first).
 *  - randInt's argument at 0x801B0C08 is converted float to UNSIGNED
 *    (the 2^31 compare). It is a cast here; the parameter being unsigned
 *    would do the same.
 *  - the frame has 0x40 bytes between `w` and the saved registers that no
 *    instruction touches; the locals below give the ROM's frame (0xB0) as
 *    they are, so nothing is declared for them.
 *  - THE ASSEMBLER: the three `mul.d / j / nop / nop / mul.d` at 0x801B0924,
 *    0x801B0970 and 0x801B09BC are tools/fixup_asm.py's rule for a multiply
 *    behind a multiply hoisted out of a `j`'s slot (three of the ten sites
 *    in the ROM). */
```

## ballDestroy

```
/* The timer at 0x8029F5C4 is read here as the float it is,
 * gBallState.growth (lwc1, c.eq.s against zero); the rest of this file only
 * ever stores zero through it.  0.7, 0.5 and 0.4 are double
 * literals (cvt.d.s, add.d/mul.d, cvt.s.d) pooled at 0x8010B84C, 4 mod 8.
 * ballSetLost is defined below this function, so its call stays a `jal`. */
```

## ballSetLost

```
/* frames is s32, not s16: the ROM stores $a0 straight into the s16 at
 * D_802900DC and into the s32 at gBallState with no sign extension between
 * them, and an s16 parameter assigned to an s32 costs the sll/sra pair.
 *
 * `__inline`, not static (the src/game/menu.c and src/game/game.c
 * pattern): ballDestroy above reaches it by `jal`, and ballShatter below
 * has this whole body open-coded with 30 for frames -- the s16 and the s32
 * store share one register, which two separate stores of the constant do not
 * give (the second reloads it, 137 -> 138 words). */
```

## ballBounceMoveSpeed (was ballPushSpeed)

```
/* THE SWITCH HALF OF THE RODATA UNBLOCK, and the reason this function was the
 * one the pre-carve note singled out.  It was not blocked on a constant at all
 * but on its jump table: the switch is dense enough that cc1 emits one, the
 * table lives inside this object's own run 46 at 0x8010B880, and a TU that
 * owns no .rodata block cannot emit a table.  Now that the run is owned, cc1
 * emits the table and then the four floats behind it -- 0x1C bytes of table
 * then 7.0f, 6.0f, 5.0f, 8.0f at 0x8010B89C..0x8010B8AC, which is exactly what
 * the ROM has.  Its sibling func_801B150C below never needed this: two case
 * groups get a decision tree instead of a table.
 *
 * The case ORDER is a recovery, not a preference.  cc1 emits case bodies in
 * source order, and the ROM's bodies run 7.0f, 6.0f, 5.0f, 8.0f while its
 * table maps 0,2,5 -> 8.0f and 1,3 -> 7.0f.  So the source cannot have listed
 * the cases in numeric order: the 1/3 group came first and the 0/2/5 group
 * last.  The fall-through 0.0f is the mtc1 $zero the table's range check
 * branches to. */
```

## ballPlayerOnTop

```
/* 1 when gPlayerActor is close enough to gBall after a run of vetoes:
 * vecXZDist between them under 0.8 of the collision unk058[0].unk18, and the
 * height difference under unk30 + unk058[0].unk18 + 5 (+3 more when unk09 is set). */
```

## playerEaseToPushSpot

```
/* Eases gPlayerActor toward the position ballPushSpot proposes (`a`) by a
 * factor kept in sPushEase, which itself chases sPushEaseTarget: 1 when the
 * other point (`b`) passes a test against gBall's horizontal velocity
 * whose sense ballPushSpot's result selects, else the stick length / 200,
 * at most 1.
 *
 * ballPushSpot returns that flag in $v0 (`addu $a1,$v0,$zero` at
 * 0x801B1858), and both of its arguments are Vec3f: here the first is
 * copied 12 bytes into gPlayerActor.pos and the second read as x/y/z, and
 * playerSnapToPushSpot below passes gPlayerActor.pos itself.
 *
 * The dot product is a local assigned in each arm, not the bare expression
 * in the comparison: written inline, the comparand's load outranks the sum
 * in local-alloc and the two trade $f0/$f2 (194/200). */
```

## ballCarry

```
/* The ball while the player carries it: by the player's animation
 * (ActAnim.unk02) the hold height is steered -- raised for a throw (0x10,
 * with the ball's spin damped), dropped for a slam (0x38, 0x40), bounced
 * (0x41), sunk (3) -- and the ball is then put where the hand is: behind the
 * player at its radius when the offset is zero, otherwise straight below by
 * the offset. Cases 0x10 and 0x41 also run playerEaseToPushSpot when the ball's
 * radius is not the stock 9, keeping the player's height and vertical speed
 * across it; then only the ball's height follows.
 * What the ROM decided:
 *  - sBallHoldHeight is set by an if/else, a store in each arm: the ROM reads it
 *    back from memory in every case (0x801B1FEC, 0x801B2540). As
 *    `sBallHoldHeight = c ? 14.5f : 16.5f` both constants are loaded and the
 *    value is kept in $f4.
 *  - the step is `+= CLAMP(...)`, MIN over MAX: fold distributes the sum
 *    over both conditionals, which is the ROM's three arms (D + t, D - lim,
 *    D + lim) with the half-difference computed twice.
 *  - the last test has its short arm first (`bc1t` over a `j`, 0x801B2884):
 *    `if (gBallHoldOffset != 0.0f) v.z = 0.0f; else ...`. The ROM compares with
 *    v.y read back from the frame and stores that register to v.z; that is
 *    cse (v.y has just been set to the same 0.0f), not a spelling -- written
 *    `!= v.y` / `v.z = v.y` the bytes are the same.
 *  - case 0xE leaves v as (1, 0, 0) for the tail; so does the ROM. */
```

## ballTurnWithPlayer

```
/* The three reads of D_80290300.unk054 are what puts its address in a
 * callee-saved register; as a bare "extern f32 D_80290354" each read is its own
 * lui/lwc1 pair, the function is a word short and every saved register rotates.
 *
 * The member stores come out in the order z, x, y, w, which is the ROM's
 * emitted store order and therefore the source's: the -sinf result is stored
 * in the cosf call's delay slot, before cosf has returned, so it cannot be
 * later than the x store. */
```

## ballCameraWanted

```
/* ret is a real variable rather than two "return" constants: the ROM keeps it
 * in $a1 across the whole function and copies it to $v0 at both exits, which
 * "return 0"/"return 1" does not produce. */
```

## actorRoll

```
/* The ball's spin from its motion (dx, dz). A rolling ball (flag 0x4000)
 * touching a surface turns about the axis plane x direction, by distance /
 * radius, where the distance is its movement relative to the platform it
 * stands on, with the component along the surface normal taken out and
 * scaled down on slippery surface kinds; the new rotation is blended into
 * the old on those. In the air it spins about the horizontal axis across its
 * path. Without the flag it turns its heading instead.
 *
 * RULING NEEDED: the second `if (k >= 0.0f)`, marked below.  It is dead as
 * compiled: the test directly above it has just succeeded.  THE ROM SHOWS A
 * SECOND TEST; ITS ORIGINAL SPELLING IS NOT RECOVERED.
 *
 * WHAT THE ROM SHOWS (0x801B2C20..0x801B2C38):
 *
 *     801B2C20  c.le.s $f26,$f2        0.0f <= k
 *     801B2C28  bc1f   0x801B2C38      not so: go on
 *     801B2C30  bc1t   0x801B3168      so: return
 *     801B2C38  ...
 *
 * Two conditional branches on ONE compare, the first to the instruction
 * behind the second. This is the only place in the whole ROM with that shape
 * (scanned: bc1f/bc1t +3, nop, the opposite branch, nop -- one hit).
 *
 * WHY THAT IS TWO TESTS IN THE SOURCE. A single `if (k >= 0.0f) return;`
 * expands to "if (!c) goto L; goto RET; L:", which jump.c inverts into one
 * `bc1t RET` -- measured: that body is 402 instructions, and every one of
 * them is the ROM's; the only difference is the missing `bc1f` and its nop.
 * For the first branch to survive, something conditional has to stand
 * between it and the `goto RET` when jump.c looks, and by the end it has to
 * be a branch on the same condition code with no compare of its own: a
 * second test of the same comparison, whose compare cse deletes as a no-op
 * (the fcc already holds it) but whose jump it cannot fold (on the
 * fall-through of an FP branch cse records nothing about the fcc).
 * Measured, all else equal:
 *
 *   one test, `if (A) { k = dot; if (k >= 0) return; }`          402 insns, 2 short
 *   one test, `if (A && dot >= 0) return;` (no variable)          402, and the dot in $f0 for $f2
 *   the nested pair below                                         404/404
 *   `if (A && dot >= 0 && dot >= 0) return;` (no variable)        404 insns, 402/404 (dot in $f6)
 *   the result through a flag, `ok = A && B; if (ok) return;`     404 insns, 386: `bc1tl / li 1 / bnez`
 *   an inline predicate returning 1 or 0                          the same as the flag
 *   `while (A && B) return;`                                      387 LCS
 *
 * So the ROM requires a repeated test of the one comparison.  What it cannot
 * show is what the source's second test was, or why it was there: the nested
 * pair below is the spelling that gives the ROM's bytes, not a recovered
 * statement.  It reads like a leftover (a second condition that was once
 * different, or a statement between the two that is gone).  Same class as
 * cheatButtonDigit's fourth button (ruled in 2026-12-01), with less of a story:
 * there the dead test completed an enumeration, here it repeats its
 * neighbour.
 *
 * WHAT ELSE THE ROM DECIDED (none of it needs a ruling):
 *
 *  - the two slowdowns are `m = 1.0f; m /= MAX(1.0f, x);`. The ROM sets m
 *    to 1.0f ahead of the compare and divides M by x in the not-less arm
 *    (`mov.s $f20,$f8` / `c.lt.s` / `bc1fl` / `div.s $f20,$f20,$f2`): fold
 *    distributes the division over the MAX's two arms and drops the
 *    division by 1.0f. `m = 1.0f / MAX(1.0f, x)` and the if/else forms put
 *    the constant in the divide (a word long, and dx in $f22 for $f20).
 *    The first takes its x through `k`, the second has the expression in
 *    the macro: with `k` there too the product and its copy swap $f0/$f2.
 *  - `plane` is assigned NULL first (sw $zero,0x60($sp) in the entry block),
 *    and is the first scalar on the frame;
 *  - the zeroed rotation is one chain, w = x = y = z (stores z, y, x, w);
 *  - sqrtf's argument is MAX(0.0f, ...): the clamp's zero lives in $f20
 *    across the NaN call;
 *  - `dx == 0.0f && dz == 0.0f` and `unk04 == 0x14 && len != 0.0f` are the
 *    ROM's two-flags-and-an-`and` (fold makes simple operands
 *    non-short-circuit);
 *  - the multiply in the `beql`'s slot at 0x801B2BBC is hoisted by
 *    fixup_asm's pass 0b (the rule that is in the tool).
 */
```

## actorTopPlane

```
/* Picks, of the (up to) four planes the actor touches, the one whose normal
 * points most upward, and says which.
 * The comparison is spelled c-first: with "(*best)->n.y < c->n.y" the two
 * lwc1 come out in the other order and the fcmp operands swap, 23/26.
 * It used to take views of its own (`ScreenSpr`, `Cand`) of the actor and the
 * plane; the same bytes off Actor.unkD8 and the plane's normal. */
```

## ballShatter

```
/* The cases are in the ROM's body order (6, 1, 3), which is source order;
 * the zeroing chains store innermost first, as the ROM does (unk058[0].unk1C before
 * unk058[0].unk18, z before y before x). */
```

## ballTextureMixKind

```
/* The clamp is a ternary INSIDE the assignment, not "if (v >= 16) v = 15;"
 * before it.  The ROM fills the clamp branch's delay slot with the third
 * access's address computation (addu $a2,$v1,$a3), which means that
 * computation is in the block ahead of the branch.  A separate if-statement
 * splits the block, leaves the address computation behind the merge label,
 * and reorg annuls the "v = 15" into a beql instead: 17/44 flat, 24/44 LCS.
 * With the ternary the target address is expanded before the COND_EXPR and
 * the whole function matches. */
```

## ballBlendPalette

```
/* The arguments are ints: neither index is extended before it is scaled
 * (0x801B3A08, 0x801B3A10), where s8 parameters are re-extended at every use.
 * The 0.99 test branches straight to the blend loop and the 2.0 test guards
 * only the copy loop. The blend is assigned back into `c0`: the ROM keeps the
 * result in the register that held the first pixel. */
```

## ballSetKind

```
/* Runs the swap when exactly one of kind and the current mode is 6.  `old` is
 * s32, not s8: the ROM's `lb` already sign-extends and stores the result
 * straight into the s32 at 0x8029F588 (unk120), whereas an s8 local costs an lbu plus
 * an sll/sra pair to widen it again.
 *
 * D_8029F5CC is genuinely a bare scalar, and here that is measurable rather
 * than assumed: it is read and written in one basic block, and the ROM keeps
 * the folded lui/lw and lui/sw form instead of materialising the address. It
 * is gBallState's first byte past its end (+0x164), so this is what bounds
 * that object.
 *
 * The new mode goes to ballBlendPalette as gBallKind, read back after the
 * store, as ballUpdate passes it at both its calls: the ROM narrows it at
 * the call (sll/sra 24 at 0x801B3C68), and ballBlendPalette takes ints. */
```

## ballEndGrowth

```
/* The two timer stores being members of one object is what puts the
 * gBallState.growth store into the two idle cycles of the mode load's latency,
 * where the ROM has it.  As two separate globals they do not conflict, sched1
 * sinks the store past the table load, and seven source orderings all come
 * out 40/46.  The merge was forced independently by func_801B13CC. */
```

## ballShrink

```
/* Advances the spawn cursor (Actor.unk0D8) toward the per-mode target distance
 * and fires two one-shot events.
 *
 * SPELLINGS forced by the ROM (both are this file's standing oracles):
 *  - the cursor is Actor.unk0D8, not a bare `ActCol *` -- see the note at its
 *    declaration; the member form reloads the pointer per statement (71/71), the
 *    scalar form hoists one load (35/71).
 *  - the mode is gBallState.kind, not the bare s8 gBallKind: the member access
 *    register-izes its address into the callee-saved $s0 (la $s0,gBallState+0x1F)
 *    because the two reads straddle the call, which the bare scalar does not do.
 *  - the compare is written cursor-first (unk058[0].unk18 > rank+0.7); the other order
 *    swaps the two cvt.d.s operands and the c.lt.d register pair.
 *
 * ARGUMENTS.  (f32 pieceSpeed, f32 targetStep, f32 radiusStep): pieceSpeed/targetStep arrive in $f12/$f14 as
 * the first two FP args, and radiusStep -- the third FP arg -- has no FP arg register
 * left under o32 so it comes in the GPR $a2 and is moved into $f22 with mtc1.
 * targetStep and radiusStep are live across the actorThrowPieces call, which is why cc1 holds
 * them in the callee-saved $f20/$f22; pieceSpeed is only forwarded to the call (as
 * $a3 via mfc1) so it never needs saving.
 *
 * THE 0.7 IS A DOUBLE.  The first comparison is done in double precision: the
 * ROM cvt.d.s both sides and adds the double literal 0.7 (0x3FE666666666666...,
 * pooled at 0x8010BAAC, 4 mod 8), written as the ordinary double literal it
 * was: fixup_asm pools it unaligned behind ballEndGrowth's 2.0f, where the
 * ROM has it.
 *
 * The second comparison is single precision (c.le.s): the per-mode threshold is
 * compared against the cursor's own unk058[0].unk1C with no conversion. */
```

## The file header until step 2 (the carve)

```
/*
 * ball.c -- vram 0x801AE510-0x801B4010, 29 functions, 23296 bytes.
 *
 * Object 10 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 46, ROM 0xC570..0xCAC0
 * (vram 0x8010B570..0x8010BAC0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B594 is referenced by ballInit -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801AE510.  FILL -- 00000800 00000700 at 0x801AE508.
 *
 * UPPER SEAM 0x801B4010.  FLUSH, AND THE ONE BET IN THIS CARVE. See the note below.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * RODATA IS NOW OWNED.  Run 46 is declared as a ".rodata, ball.c"
 * subsegment in glover.yaml, so this object emits its own pool: a function
 * here writes its floating constants as ORDINARY C LITERALS and fixup_asm
 * appends them to the function's pool in first-use order with no alignment,
 * exactly as the period assembler did.  Never as an extern and never as a
 * const global -- that makes the constant a MEM instead of a CONST_DOUBLE and
 * moves it to a different callee-saved FP register.  ballBounceMoveSpeed's jump
 * table, jtbl_8010B880, is likewise inside the run and now nameable.
 *
 * (The functions decompiled before the carve used to name their pooled f32s
 * as externs -- D_8010B8AC/B0/B4, D_8010BAA8, the 0.7 double at 0x8010BAAC --
 * each at the cost of a standalone pragma.  They are literals now.)
 *
 * The pre-carve note in this header said a pooled double "cannot be referenced
 * at all: every one of them sits at an address 4 mod 8 ... 113 distinct pooled
 * doubles and NOT ONE has a label at its own address".  The 113 is right and
 * the conclusion was right; the diagnosis was half wrong.  57 of the 113 are
 * 8-aligned, typed correctly by spimdisasm, and do carry a label at their own
 * address; the 56 that are 4 mod 8 are the unnameable ones, because from the
 * ROM's %lo(X+4) / %lo(X+8) pair spimdisasm types the 8-aligned word at X as
 * an f64 and swallows the real double's high word.  16 of the still-pragma'd
 * functions in the two objects load one.  See src/game/bullet.c's header and
 * notes/MAIN1F_CARVE.md for the mechanism and the traps.
 */
```

## The upper seam

```
/*
 * THE ONE BET IN THIS CARVE -- 0x801B4010 vs 0x801B4030.
 *
 * Run 46's last referencing function is ballShrink and run 47's first is
 * waterActorUpdate, which is 8 mod 16 and so cannot be an object start.  The
 * 16-byte-aligned function starts in the window are exactly two,
 * waterListInit and waterAdd, and there is no fill at either: both are
 * flush.  check_boundaries.py reports SLOT for 0x801B4010.
 *
 * 0x801B4010 is chosen on the structure of the two functions.  They are the
 * init and the insert of one doubly-linked registry: waterListInit zeroes the
 * count at D_8029928C and points both gWaters and D_80299254 at the
 * sentinel, waterAdd increments that count and links a node in.  The
 * same init/insert pair opens object 1 of this very carve -- windListInit
 * (init of D_8029924C, setting D_80299244 and D_80299248) followed
 * immediately by windAdd (insert) -- at the head of the object, and
 * that object's head is record-proved by "@streamb".  Below the window,
 * ballShrink is called only from 0x801AECB4, 0x801AED4C, 0x801AFB30 and
 * 0x801AFB68, every one of them inside ball.c, so the cut cannot go
 * any lower.
 *
 * WHAT WAS TRIED AND DID NOT SETTLE IT.  D_8029928C is referenced by both
 * candidates and by freeLevel2 outside; gWaters by waterAdd and
 * three functions higher in water.c, but also by func_801AC2F4 and
 * bulletUpdateAll in bullet.c and by two functions outside main1f.  Those
 * are .bss globals, so crossing an object seam proves nothing about it --
 * unlike a rodata literal.  The member-vs-scalar codegen oracle that settled
 * screen.c cannot speak here either: waterAdd reaches gWaters
 * both as -0x3C($v1) off a D_8029928C base and as a bare %lo, and for a
 * member at offset 0 those two spellings assemble to identical bytes.
 * waterListInit's five callers are all in the `main` subsegment, so it is
 * non-static either way.
 *
 * WHY THE BET IS CHEAP.  Neither waterListInit nor waterAdd references
 * any rodata, so whichever way it falls the rodata ownership of both objects
 * is unchanged and no other function's spelling is affected.  The cost of
 * being wrong is one 0x20-byte function sitting in the wrong file.  If a
 * contradiction ever shows up in ball.c or water.c, come here
 * first.
 */
```

## .bss block comment

```
/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8029F430,
 * 0x8029FA64), in the order include/ball.h first declares them (one
 * run in address order; the Makefile's COMM_IN_ORDER keeps it). The ball's
 * state. Three gaps, at 0x8029F464, 0x8029F5D4 and 0x8029F974, are the
 * global ladder's padding ahead of an object of 8 bytes or more (the BallState,
 * the Actor array, the Actor); there is nothing else unreferenced inside
 * (notes/DATA_HIGH_EXTENTS.md).
 *
 * The hold height and its target (see below, ahead of playerScaleSize's
 * users), then the three model records of the ball kinds ("gball" et al.,
 * dlRelocate) and the textures of its seven looks, indexed by kind
 * (gBallTextures[0..6], bound by ballInit; game.c names [6] as
 * D_8029F458, an offset in linker_scripts/hardcoded_syms.txt). */
```

## BallState is one object (orphan comment until step 2)

```
/* 0x8029F46C..0x8029F487 is ONE object, and that is a codegen result rather
 * than an inference from adjacency.  ballRelease stores into +0x1A, +0x00,
 * +0x04 (a 12-byte copy) and +0x12 in that order, with the 12-byte copy sitting
 * BETWEEN the two scalar stores and the s16 store.  Declared as four separate
 * globals, sched1 pulls all three scalar stores past the copy to the end of the
 * block and every one of six source orderings comes out the same way -- gcc
 * 2.7's output_dependence tests aliasing, so stores to distinct SYMBOL_REFs are
 * free to reorder.  Declared as members of one object they stay put. */
```

## The timers as members (orphan comment until step 2)

```
/* (The first of the two was `Hud D_8028FAC8`, now members unk100/unk108 of
 * the camera object, include/camera.h.  The second was `Timers D_8029F5C4`,
 * now members unk15C/unk160 of gBallState.)
 * Both of these are objects rather than bare scalars, and func_801B13CC
 * settles it by instruction count: it reads and writes each one, and the ROM
 * materialises the address into a register (`la` then 0($r)), which
 * MATCHING_GUIDE.md's table says a bare scalar never does -- a bare scalar
 * emits lui/lw for the read and lui/sw for the write every time.  For the
 * timer the difference is not even cosmetic: with the address in a
 * register the `gBallState.unk160 = 0` store is ONE instruction, so reorg can
 * annul it into the ROM's `bgtzl` delay slot; as a bare scalar it is two, the
 * slot cannot be filled, and the function comes out a word long. */
```

## orphan SurfType comment

```
/* One row of the surface-material table at 0x801ED74C, stride 0x1C, as
 * src/game/input.c declares it (only unk00 is read here). */
```

## Rank

```
/* gActBehRadius is an array of fixed 0x50-byte records; only the f32 at offset 0
 * is read here (the per-mode threshold distance).  The stride is a recovery:
 * ballShrink forms the element address as mode*0x50 via the
 * sll2/addu/sll4 chain cc1 strength-reduces *80 into, which an array of
 * 0x50-byte structs reproduces exactly. */
```

## gBallKind

```
/* FREE-STANDING EXCEPTION (notes/reconcile/EXCEPTIONS.md). 0x8029F487 is
 * gBallState.kind, and every other function of this file reads it as that
 * member (it was `Party.mode` here). ballSetKind does not match with the
 * member, measured twice, the second time with every access in the file
 * going through gBallState: the ROM reads and writes the byte there with
 * four separate absolute accesses (lui/lb %lo three times, lui $at/sb once),
 * which is what a scalar global gives; as a member cc1 forms the address
 * once (`la $v0,gBallState+31`) and uses 0($v0) for the last load and the
 * store. Same length, 52 of 60 words equal in place: the load takes a word
 * more, the store a word fewer, and the words between sit one later. Four
 * spellings measured (notes/reconcile/EXCEPTIONS.md has the table):
 * `gBallState.kind` 52/60; `(&gBallState)->unk1F` 52/60, the same bytes;
 * the byte read into a local once and written back 33/60; a pointer local
 * to the member 12/60. So in that one function the
 * original did not reach the byte as a member of this object as declared
 * here; what it did instead (a second symbol, an accessor, a copy) the ROM
 * does not say. */
```

## .data block comment

```
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F1A90,
 * 0x801F1AF8), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the two bytes at
 * 0x801F1AA6 are cc1's `.align 2` ahead of an array.
 *
 * The ball's squash and the value it moves a quarter of the way to
 * (ballUpdate); src/game/input.c sets the second for the look-around
 * view. include/ball.h declares gHitMarkScaleTarget and gBallKindPotion. */
```

## sSparklePeriods

```
/* The periods of the three colour channels of the circling particle. An
 * array of three and not three scalars: with three scalars the loads for
 * the first sineWave are scheduled above the four `sh` stores through
 * the particle and the last store lands in the call's delay slot; as
 * elements of one array they stay behind the stores, as in the ROM
 * (0x801AF4B8..0x801AF4E4).
 * RULING NEEDED: in form this is the contract's "declaring a scalar as an
 * array", the same question as D_8028FBB0[2] in include/player.h.  What
 * the ROM shows is that the three loads are scheduled as an aggregate's
 * members are (as three scalars the function is 2032 of 2038 by LCS, the
 * same length).  What it does not show is the aggregate's extent: that it
 * is these three floats is read from their use, one per colour channel.
 * LARGER STRUCT? Checked 2026-12-09 (notes/BLANKET_REVISIT.md): the ROM
 * cannot show one. As a Vec3f the function is byte-exact, and so is the
 * whole run sGrowStep..sPowerUpBobPeriod (the ball's other tuning words, all read
 * only by this function) declared as ONE struct with these three as a member
 * -- linked, `make verify` identical. As three scalars it is not. So an
 * aggregate is required and its extent is free between the three and the
 * whole run; the data shows no record (the run is scalars and the two s16
 * tables sRollPitch/sRollVolume, each with its own symbol in every
 * reference), and the values (2.1, 4.1, 6.1) are one set, used by index. */
```

## ballPushSpot

```
/* ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0c (the pad
 * behind an emptied `bc1fl` slot).  The one site, the MIN of the last factor
 * (0x801B1C0C):
 *     ROM   c.lt.d $f4,$f0 / nop / mul.d $f0,$f2,$f0 / bc1fl +3 / nop / nop / mul.d $f0,$f2,$f4
 *     cc1   c.lt.d $f4,$f0 / bc1fl L / mul.d $f0,$f2,$f0 (annulled slot) / mul.d $f0,$f2,$f4
 * Without the rule the function is one word short (190 for 191).
 *
 * Two things the ROM said that a first reading gets wrong:
 *  - the divisor is `(0.05 * 0.05)`, not 0.0025. The pool holds
 *    3F647AE1 47AE147C (0.0025000000000000005, one ulp above the literal's
 *    ...7B) and the folded -5.0 / that, C09F3FFF FFFFFFFE; cc1 folds
 *    0.05 * 0.05 to exactly those bits.
 *  - the result is one `if (A || B) return 1; return 0;`: both exits to 1
 *    share the epilogue with `li $v0,1` in the branch's delay slot. Two
 *    `if (...) return 1;` statements give `beqz / nop / j`.
 * The first operand of the product is MAX(-5.0, h - 9.0) / (0.05 * 0.05) *
 * gPlayerSizeScale: fold distributes the divide and the multiply over the MAX's
 * two arms, which is the ROM's "one load of gPlayerSizeScale ahead of the branch,
 * the multiply in both arms". */
```

## The $Revision pair

```
/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 46, ROM
 * 0xC570..0xCAC0): the unreferenced 0x24-byte "$Revision:" pair every source
 * file in this ROM emits, written as the two `#ident` lines it came from. cc1
 * puts them at the head of .rdata, unlabelled and unaligned
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe);
 * they have to stay ahead of everything in this file that emits rodata, and
 * the first unit that does must be C: asm_processor splices a pragma's .s in
 * AHEAD of what cc1 wrote, so with ballInit still a pragma the pair
 * landed behind its strings and the object came out 8 bytes long (tried).
 * Everything below is in ascending rodata order -- within an owned block the
 * order of the units in this .c IS the order of the bytes. */
```

## include/ball.h: BallState

```
/* The object at 0x8029F468.  Three results put it together:
 *
 *   - 0x8029F46C..0x8029F487 is one object by src/game/ball.c's result
 *     (its `Party`): ballRelease's stores to +0x1A, +0x00, a 12-byte copy
 *     at +0x04 and +0x12 keep their order only as members of one object.
 *   - 0x8029F487 on is the same symbol by address arithmetic.  powerUpStart
 *     forms 0x8029F488 as "addiu $s3,$s2,0x1" and 0x8029F550 as
 *     "addiu $a0,$s2,0xC9" off &gBallKind (0x8018CF70, 0x8018CF90);
 *     ballHit forms 0x8029F5A8 as "addiu $a0,$s1,0x121" off
 *     &gBallKind (0x801AEDD8); ballUpdate reads 0x8029F5A8 as
 *     "lw -0x22($s2)" off &D_8029F5CA (0x801AF1D4) and 0x8029F487 as
 *     "lb -0x13D($a3)" off &D_8029F5C4 (0x801AF9AC).  So the two words at
 *     0x8029F5C4 / 0x8029F5C8 are in it too, and the last address the ROM
 *     relates is 0x8029F5CA.
 *   - 0x8029F468 is a member of an aggregate: this function's tail has
 *     `la $t0` + lw/sw 0($t0) for it (0x80171568, 0x801715F4), playerDie
 *     and ballUpdate read and write it through a register the same way
 *     (0x80174368, 0x801B0AC8, 0x801B0D7C), and spelled as a scalar here 36
 *     instructions differ (measured).
 *
 * ODDITY: what is NOT shown is that 0x8029F468 is this object's first member
 * rather than a one-word aggregate of its own.  No instruction relates it to
 * 0x8029F46C; the function matches with it at offset 0, at a non-zero offset
 * of a lower symbol, and in a struct by itself (all measured).  It is placed
 * here because it is a member of something, it is the word directly below an
 * object that must start on a 4-byte boundary at or below 0x8029F484, and
 * the alternative is an aggregate of one s32.  The end is likewise the last
 * related address rounded up, 0x8029F5CC, not a size the ROM states.
 *
 * +0x20..+0x103 is an actor record (unk020): powerUpLoadModel (collect.c)
 * tests its unkC8 (0x8029F550) and writes its unk78.y (0x8029F504) exactly as
 * it does the player's second actor gPlayer.unk1F8, and ballUpdate
 * takes an actor's member offsets off it (+0x34, +0x78, +0x7C, +0x9C from
 * 0x8029F504) and its +0xC8 from 0x8029F487. 0xE4 bytes, sizeof(Actor).
 * unk15C is read as a float here (0x8016A994 lwc1); src/game/ball.c,
 * which had it and unk160 as a `Timers` of its own, only stores zero to it. */
```
