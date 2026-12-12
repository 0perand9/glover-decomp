# Matching notes: src/game/nmetype.c
The measurements and history that used to stand in the source's comments, moved here verbatim by the 2026-12-10 refactor (feat/clean-enemies). Each section is headed by the definition the comment stood above; the source keeps a one-line pointer where the construct needs one.

## The file header (before the refactor)

```
/*
 * nmetype.c -- vram 0x8019A990-0x801A6820, 36 functions, 48784 bytes.
 *
 * Object 7 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 43, ROM 0xB830..0xC0E0
 * (vram 0x8010A830..0x8010B0E0), and since the carve it is a .rodata
 * subsegment of this file (glover.yaml): every float, double, string and
 * jump table below is written as a literal or a switch and comes out of cc1
 * and the pooling in tools/fixup_asm.py in the ROM's order.  The cuts that
 * needed are at the end of linker_scripts/symbol_addrs.txt.  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A854 is referenced by nmeUpdateSwish -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8019A990.  FILL -- 8 bytes of 0000C800 00000000 at 0x8019A988; see nmeai.c.
  check_boundaries.py sees only the second of the two words and reports
  "PAD, 1 zero word", which on its own would be a bet, not a proof. The
  proof is the first word: cc1's nop is always 0x00000000 and it has no
  reason to shift $zero into $t9.
 *
 * UPPER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814, "  `.L....3.1".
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
 * State and findings: notes/history/objects/nmetype.md.
 */
```

## #ident "$Revision: 1.17 $"

```
/* The head of this object's .rodata run (rcsid run 43): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_8010A830. */
```

## gNmeTypes

```
/* The enemy types' table (src/game/nme.c's NmeType): flags, the model's
 * scale and a word, 12 bytes a type.  This file reads the scale of types 38,
 * 40 and 42 (0x801EFFB0, 0x801EFFC8, 0x801EFFE0); that they are elements of
 * the table and not floats of their own is nmeUpdateSpank's: it loads type
 * 40's twice round a store through the enemy (la / lwc1 0($a0) at
 * 0x801A1624 and 0x801A1674), where a float of its own is loaded once and
 * kept (773/792 aligned). */
```

## sCannonSpinRate

```
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F01B0,
 * 0x801F0228), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout. Every one is read by this object only, each group by one function.
 *
 * nmeUpdateCannon. */
```

## /* Callees of the enemy routines further down, as 

```
/* The hub chickens' frame counts, one per chicken (1, 5, 15), indexed by
 * nmeHubChickIndex() in nmeUpdateHubChicken. NOT DEFINED HERE: the three halfwords
 * end at 0x801F022E and the two bytes behind them are fill ("ar"), so the
 * object's .data ends off a word boundary, where a `data` filler cannot
 * start; the array stays in main_data_r41z with the fill, as
 * src/game/landload.c's s16 at 0x801EFD44 does. */
```

## /* gPlayer.ridden is the enemy the player is ridin

```
/* ---- the objects these functions reach.  Each is declared whole, with the
 * members this file reads (reduced copies of src/game/nme.c's
 * declarations, which cite where src/game/player.c derives each base and
 * extent). ---- */
```

## /* The camera object (include/player.h); unk100 an

```
/* gPlayer.ridden is the enemy the player is riding, if any. */
```

## /* THIS OBJECT'S UNINITIALISED VARIABLES: its .bss

```
/* gBallState.holder is the enemy the player is holding on to, if any. */
```

## /* nmeUpdateEvilGlove's own state.  Each is reache

```
/* THIS OBJECT'S UNINITIALISED VARIABLES: its .bss, vram [0x8029F110,
 * 0x8029F164), in the order they are defined here (first declarations;
 * COMM_IN_ORDER keeps it; include/nmetype.h declares none of them).
 * All but one are static; alignment (notes/BSS_ALIGNMENT.md) decides three
 * things:
 *  - sEvilGlovePos MUST be static. A Vec3f[2] is 0x18 bytes; as a global it would be
 *    on 8 (gas's ladder) and sit at 0x8029F128, as a static on 4 (the
 *    largest power of two dividing 0x18, at most 4) and sit at 0x8029F124,
 *    where the ROM has it, right behind the 4-byte pointer.
 *  - gEvilRobotPartCooldown MUST be global: a three-byte global is on 2 and sits at
 *    0x8029F144; as a static (on 1) it sits at 0x8029F143 (measured).
 *  - one byte at 0x8029F147 that nothing references: the byte at 0x8029F148
 *    would otherwise land at 0x8029F147 (a one-byte variable has no
 *    alignment), directly behind gEvilRobotPartCooldown[3]. Defined as a byte of its own,
 *    the smaller claim; a gEvilRobotPartCooldown of four elements would place the same.
 * notes/DATA_HIGH_EXTENTS.md has the extent. */
```

## D_801F21DC

```
/* The HUD's meters (src/game/game.c's and src/game/screen.c's 0x18-byte
 * record).  nmeUpdateHubChicken sets the first word of the third; that the word is
 * an element of the array is that function's: its store stays behind the
 * controller record's (0x801A65C4), which a global of its own does not once
 * that record is a struct (409/413). */
```

## nmeUpdateSwish

```
/*
 * nmeUpdateSwish - FULL MATCH (423/423 words, modulo relocs), first function
 * of the object, the per-object launch/state dispatcher.
 *
 * The matching decisions worth documenting (all verified against the ROM
 * disassembly and the already-matched siblings in this file):
 *
 *  - The velocity-normalisation triple (unk064/068/06C) is read three times
 *    with the identical sqrtf expression: cc1 CSEs the inner products but NOT
 *    the sqrtf calls, matching the ROM's three independent sqrt.s.
 *
 *  - The 1.2f handed to both actorFacesActor calls is one pooled load into
 *    $f20 and an mfc1 to $a2 at each call: cse shares the CONST_DOUBLE, so a
 *    literal written twice is what the ROM has.
 *
 *  - Every global the tail touches is a member of the object that holds it
 *    (the player's actor, gPlayer, the camera); their stores come out in
 *    the ROM's order as written.
 */
```

## nmeSetSpinY

```
/* Starts an enemy spinning about its vertical axis at `v` a frame, one way on
 * even frames and the other on odd ones, and clears its "upright" flag.
 *
 * Non-static __inline: the function is at its own address and open-coded
 * twice in nmeUpdateCannon (0x8019B500 and 0x8019B570, each with its own pooled
 * 1.0f). */
```

## nmeUpdateCrumpet

```
/* The frame of an enemy that spits at whichever of the player and the ball
 * is nearer.  Each step of its program starts an animation by opcode (0: 13
 * then 15, 2: 5, 4: sometimes a sound).  During the first half of animation
 * 13's clip it stands still.  In animation 12 it picks its target on the
 * step's first frame, turns and tips towards it, and 35 frames into the clip
 * starts its second sound slot and fires (bulletFire's effect 6).
 *
 * The clip table is read as entries (13's first and last frame at 0x9C and
 * 0x9E, 12's first at 0x90); the midpoint is a signed halving.  The ROM
 * stores the choice from the registers that happen to hold 1 and 2 ($s2, the
 * step timer just compared with 1, and $s3, the 2 of the earlier test). */
```

## nmeUpdateCannon

```
/* The frame of an enemy that can be knocked spinning.  Upright (flag 0x20)
 * and slow, it turns towards the player and now and then (1 in 70) starts a
 * spin; on opcode 9 the spin comes with a hop.  Spinning, it comes upright
 * again when it is moving fast enough or the spin has died away.  Flag 8 of
 * unk198 (hit) spins it at 3 for 500 frames.
 *
 * The two spins are nmeSetSpinY open-coded (see there); the speed is a
 * variable ($f20 across every call); ABS() of the spin compares as a double
 * against 0.01. */
```

## nmeUpdateMalcom

```
/* A real switch, unlike nmeTypeAction's next door.  Four single-valued cases
 * balance to a root of 6 with {5} on the left and {9,15} on the right, which
 * is where the ROM's "beq 6 / slti 7 + beqz / beq 5" tree comes from; 9 and
 * 15 are not contiguous so group_case_nodes leaves them two nodes sharing one
 * label.  The case bodies come out in source order, so the ROM's layout fixes
 * the order below as 9/15, then 5, then 6.
 *
 * $f20 holds the 0.0f in case 5 because it has to survive two calls, and
 * case 6 gets $f0 because it has none; $f21 is saved only because gcc saves
 * callee-saved FP registers in even/odd pairs. */
```

## nmeUpdateSucker

```
/* The frame of an enemy that sucks the ball in and spits it out.  It puffs
 * smoke from its third sphere every third frame.  Holding the ball
 * (gBallState.holder) it plays animation 9; at the end of animation 10 it
 * fires the ball off (28 up, 2 back, turned to its heading).  In animation
 * 12 it faces the ball, drags it towards its second sphere harder the longer
 * the step has run (actorSquash), and from frame 10 of the clip pulls it
 * in 12 units a frame until it has it, then moves to its next step.
 *
 * What the ROM decided:
 *  - The ball's velocity is halved through $s0 (.x off the register, .z
 *    absolutely) and 150 instructions on the same register gives
 *    actorSquash its actor (addiu $a0,$s0,-0x58): cse's, carried over the
 *    three skipped blocks in between.  VEC_SCALE_XZ and the two members
 *    written out are byte-identical here; the macro is a CHOICE.
 *  - The direction is normalised with the reciprocal written into the
 *    scaling (VSCALE(&v, 1.0f / d), one div.s into $f2); held in the
 *    local that then takes the pull it is in $f6 and the three products
 *    move down a register each (366/383).
 *  - The pull is assigned and then clamped in a second statement: the sum is
 *    narrowed to float before the comparison (cvt.s.d / c.lt.s).  Clamped in
 *    the one expression the comparison is done in double (363).
 *  - The two tests on the animation are one flag computation behind the
 *    first branch (xori / sltu / and at 0x8019BA78).
 *  - unk164 is written ahead of the last sfxPlayAt, in its delay slot. */
```

## nmeUpdateChopstik

```
/* The second comparison is spelled field-first ("start > K") and not
 * constant-first ("K < start"), and the ROM discriminates: cc1 generates the
 * two operand loads in source order, so the constant-first spelling loads K
 * into $f2 and the field into $f0 and emits "c.lt.s $f2,$f0".  The ROM loads
 * the field first and compares "c.lt.s $f0,$f2" -- 43/47 against 47/47, four
 * words, no length change.  The first comparison is already field-first.
 *
 * The "lw $v1,0xDC($a0)" at the end of the first if-body is not a second
 * source-level read: the three stores invalidate the cached load (both are
 * struct MEMs, so they alias in gcc 2.7), and the fall-through path keeps the
 * original. */
```

## nmeUpdateOpec

```
/*
 * nmeUpdateOpec - FULL MATCH (323/323 words, modulo relocs), NO_RODATA.
 *
 * Per-object update routine. The matching decisions worth documenting
 * (all verified against the ROM disassembly and the already-matched siblings
 * in this file):
 *
 *  - `c` is &o->ai, a pointer of its own.  The ROM sets $s2 = o+0xE4 in the
 *    delay slot of the first early-out and uses it ONLY for the final
 *    `sh ...,0x194($s2)`; the EARLIER write of the same member is spelled
 *    o->ai.unk194 (`sh 0x278($s1)`), since the ROM does not share a base
 *    there.  src/game/nmeai.c's nmeSetStep has the same pair.
 *
 *  - `(gPlayer.deathTimer == 0) & (dist < K)` uses BITWISE & on purpose: the ROM ANDs
 *    the two comparison results and takes a SINGLE branch (branchless AND via
 *    `and $v0,$v0,$v1`). `&&` would short-circuit into two branches and add two
 *    instructions. Operand order (FBF6 test first) matches the ROM's `and`
 *    source order.
 *
 *  - `m = (d1 < dist) ? d1 : dist; if (m <= K)` stores the min into a variable
 *    FIRST. Comparing the ternary inline ( (c?a:b) <= K ) lets gcc fold the
 *    compare into both arms; the explicit temporary keeps the single trailing
 *    `c.le.s`.
 *
 *  - `d1`/`dist` reuse the SAME `dist` variable for the ==5 branch's second
 *    distance and the else-branch distance so gcc allocates the callee-saved
 *    f22/f23 pair (frame 0x58, not 0x50).
 */
```

## nmeUpdateRobes

```
/* The frame of an enemy that catches thrown things and throws them back, and
 * swallows the ball.  It trails a particle every sRobesPclPeriod frames (the four
 * sRobesPclLife.. words are set per level on frame 0).  For the first effect
 * node that is its own and inside 250 it either turns to the node and steps
 * (`mode` 2), or plays animation 4 and, by frame, holds the node still (0),
 * swings (1) or lets it go at the player.  Opcode 7 with no operand is the
 * lunge at the ball: on frames 181..186 of its animation, if the ball is in
 * its mouth, it bursts into ten particles and the ball is taken away.
 *
 * What the ROM decided, in the particle block at 0x8019C69C:
 *  - The lifetime is stored first (it is the call and the float -> u8
 *    conversion that open the block), then the four sizes are tripled, then
 *    two bytes are cleared, then the three copies of sRobesPclLife, and LAST
 *    `unk108 = unk112`.  That order is forced by two things the ROM shows:
 *    the byte is read back straight behind its store and kept in $a1 to the
 *    end (lbu at 0x8019C7B0, sb 0x108 at 0x8019C7FC), and the load of
 *    sRobesPclLife stands in front of that last byte store (a byte store may
 *    alias anything, so sched cannot move a later load of a global above
 *    it).  About 200 orders with the copy ahead of the three were built
 *    (every place for it, for the byte clears and for the lifetime's store
 *    among the four sizes); the best of them is 850/858.
 *  - `k`, the size factor of a burst particle, is a local (read four times):
 *    written out at each use the first size is loaded ahead of the divide
 *    (857/858).
 *  - `found` is set ahead of `mode` (857/858 the other way).
 *  - The node's vector to the enemy and its dot product with the node's
 *    velocity are VSUB / VDOT; written out they are byte-identical (CHOICE).
 *  - Leaving the search with `break` after the three outcomes, not `return`:
 *    the tail runs either way (j 0x8019CBE8). */
```

## nmeUpdateRaptor

```
/* Reaction handler keyed on the span type unkDC->unk02, in four blocks.
 *
 * A real switch (cases 15, 9, 5, 0xC) whose bodies come out in source order;
 * case 9 uses "||" short-circuit pairs, cases 15/5/0xC a single test.  Then
 * three independent re-reads of unkDC->unk02: ==9 toggles flag bit 0x1000000;
 * ==0xC spawns a jittered Vec3f via pclSpawn and sets unk070 to 0.96, else
 * copies unkD0->unk18 into unk070; ==5 gates a quakeStartAt on a start range.
 *
 * FP compares are spelled field-first ("start > K") per the nmeUpdateChopstik
 * idiom.  The 2.0f is one load into $f20, reused across both randInt
 * calls. */
```

## nmeUpdateChuck

```
/* The frame of an enemy that carries the ball off.  While it holds the ball
 * (gBallState.holder is this enemy) its looping sound plays; an animation-7
 * step with flag 0x80 flies it onto the ball -- 4 units a frame towards a
 * point above the ball's top, snapping when inside 4 -- and takes hold.
 * Otherwise it startles when the player comes inside 150.  It lets go (the
 * ball is thrown, actorAccelForward) when hit, when the player's flag 8 is up or
 * when the ball is 50 above its shadow.
 *
 * What the ROM decided:
 *  - `there` is a variable: $s1 is cleared before the first distance, set
 *    in both arms and tested after the join (beqz $s1 at 0x8019D81C).
 *  - The ball's velocity, position, flags and collision record are members
 *    of gBall, the held enemy and the offset vector members of
 *    gBallState.
 *  - The instruction's operands go to nmeGrab as the address of the
 *    vector view of unk04 and the integer view of unk1C (addiu $a1,$s0,0xE8
 *    / lw $a2,0x100($s0)). */
```

## nmeUpdateFrog

```
/* dir is declared before centre because the ROM puts it at frame-vars offset 0
 * (BLK locals get their slots in declaration order, 12 bytes each rounded to
 * 16, so 0x10 and 0x20 with a 16-byte argument area below).
 *
 * centre.y is deliberately never written -- the ROM writes only 0x20 and 0x28 of
 * that slot.  Nothing here READS it; vecXZSub receives the address, so
 * this reproduces the original's behaviour rather than relying on an
 * uninitialised value. */
```

## nmeUpdateBovva

```
/* Per-frame update for a burrowing/charge behaviour.  Four independent blocks:
 *
 * 1. The unk26C timer.  "unk26C == 1 && unk278 == 0" then an else-if "unk26C
 *    >= 2" decrement: cc1 keeps $v1 (the loaded timer) live and hoists the
 *    else's "< 2" slti into both branch delay slots, which is why the ROM
 *    shows "slti $v0,$v1,0x2" twice with no separate reload.  "o->unk26C =
 *    0x14;" is a statement before the vec3AccScaled call -- reorg drops its
 *    "sw $v0" (v0 still holding 0x14) into the jal's delay slot.
 * 2. The acquire block: a distance test vec3Dist(&pos,&target) <= K, with
 *    the result-first operand order the ROM's "c.le.s $f0,$f2" demands.
 * 3. The unkDC->unk02 == 0xC facing block: subtract the global target Vec3f
 *    D_8029030C component-wise into a scratch Vec3f, then two atan2/asin-style
 *    angle computations.  The sqrt.s + NaN-path "jal func_801C4030" is cc1's
 *    own inline expansion of the declared sqrtf(); func_801C4030 is sqrtf's
 *    address, aliased in hardcoded_syms.txt, and is NOT a source-level call.
 * 4. The unkDC->unk02 == 3 && unk25C == 1 block.
 *
 * (Vec3f *)&o->unk058 is this object's own three scalar f32s 0x58/0x5C/0x60
 * (used as scalars in sibling nmeUpdateMalcom) handed to vec3AccScaled as a
 * Vec3f*. */
```

## nmeUpdateTracey

```
/* Larger reaction handler, four independent "if (unkDC->unk02 == K)" blocks
 * (K = 11, 5, 9, 10) each re-loading unkDC->unk02 -- NOT a switch -- plus a
 * final unkE4 == 0x17 block.
 *
 * unk2C8[0] is the enemy's first sound slot: its handle says whether the
 * effect is playing, and unk04 is counted down by 5 until <= 0, when
 * sfxSlotStop stops it.
 *
 * pos/vel field order is x, z, y: the .y assignment is last in source for
 * both (writing x,y,z scores 177/216).  flags
 * gets |= 0x80080000 in the unkE4 branch, &= ~0x80000 in its else.  The shared
 * literal 2 (unk25C == 2 and quakeStartAt's last arg) stays in one register. */
```

## nmeUpdateCymon

```
/* The frame of a flying enemy with two looping sounds (its wings, slots 0 and
 * 1, played while animation 15, 13 or 9 runs and stopped otherwise).  On
 * opcode 9 it starts animation 9 when the step begins; on opcode 2 it turns,
 * starts animation 10 once its heading is within 0.4 of a quarter turn from
 * the target heading, and when that ends snaps to it and goes back to
 * animation 5.  Being hit (flag 0x04000000) tips it over for 70 frames.
 *
 * What the ROM decided:
 *  - Three pointers set in the prologue and used only by the opcode block
 *    (0x8019E334..0x8019E470): `c` is &o->ai ($s4, addiu), `p` a copy of the
 *    parameter ($s3, addu) and `in` the instruction at the head of `c` ($s5,
 *    addu from $s4).  The opcode is read as 0($s5), the step timer as
 *    0x178($s4), the actor's members as 0x88($s3); everything before and
 *    after goes through $s2.  They are src/game/nmeai.c's `c`, `in` and
 *    its parameter copy.  Through `o` alone the block is one base register
 *    (180/188 aligned); two views of one address in two registers are two
 *    variables.
 *  - Their declaration order is the prologue's order (c, p, in); with p
 *    first the two initialisers swap (186/188).
 *  - The first test is 0xE4($s2) whether it is spelled through `in` or
 *    through `o`: inside the first extended block cse rewrites a read through
 *    a copy back to the original.
 *  - ABS() of a double local: the comparison is distributed into both arms
 *    (two pooled 0.4, 0x8010AA60 and 0x8010AA68) and the call's first store
 *    is shared between them (bc1tl with `sw $zero,0x10($sp)` in the slot,
 *    bc1f / nop / the same store).  Written as if / else statements each arm
 *    keeps its own call (184 words).
 *  - 0x8010AA70 is 4.712389f, three quarters of a turn. */
```

## nmeUpdateFumble

```
/* The frame of an enemy that grabs the ball: footstep and grunt sounds by
 * animation frame (a real switch: 15, 9, 10, 4 in the ROM's block order),
 * a wake-up when the player or the ball comes inside 100 while it idles
 * (animation 5), and, hit (flag 8) while it is not already down, a knock-back
 * that makes it drop the ball and restart its normal program at step 3.
 *
 * `if (unk174 != 0) unk174 = 0;` is the ROM's (lw / beqz / sw $zero at
 * 0x8019E754); the 100.0f is one load in $f20 for both distance tests. */
```

## nmeUpdateJoff

```
/* The frame of the big enemy the pair of nmeUpdateBabySpk attends.  It leaves
 * footprints and dust while it is on the ground, throws something on frames
 * 135..146 of animation 12 (the thing is bulletFire's effect 13, given a
 * collision record and a size here), and lands from a jump (animation 8)
 * with a footprint, a shake and a ring of five puffs.  The ball hitting it
 * costs a hit point; at two left it knocks the ball away, sends records 1
 * and 2 off on step 1 and starts spinning (unk188 == 2) until it is 470 from
 * the middle, where it dies.
 *
 * What the ROM decided:
 *  - `step` is a local initialised at its declaration (see there).
 *  - `n`, the state read for the last block, is a variable of its own: the
 *    ROM keeps it in $s0 across sfxPlayAt for quakeStart's last
 *    argument.  Read twice from the record it is reloaded (one word long);
 *    with the loop counter reused it takes $s2, with `hp` 540/564.
 *  - The two stores written ahead of calls (unkD4->unk30 before
 *    sfxPlayAt, the flags before vecXZSub) are in those calls'
 *    delay slots.
 *  - The thrown thing's three sizes are one chained assignment (stores
 *    0x38, 0x74, 0x70 off one loaded pointer).
 *  - The particle's first two sizes are signed (lh), the other two unsigned.
 *  - The puff's velocity is scaled x then z; the ROM's loads come out z
 *    first. */
```

## nmeUpdateCancer

```
/* The frame of the second rider on enemy record 0 (nmeUpdateKirk is the
 * first): until it is let go it sits on that record's second sphere.  It
 * first puts a point for the camera to look at, 70 above a spot pushed out
 * from the player towards itself, while that spot is inside 500 of the
 * middle.  Loose, it walks at the player or circles the ball, and jumps on
 * animation 7.  Hit by the ball going faster than 7 (or with flag 8) it
 * either gives up (playerSetState) or throws the player off and counts 250
 * frames down, at the end of which, hit again, it dies and sends record 2
 * off on step 0.
 *
 * What the ROM decided:
 *  - The look-at point is built x, z, y: with the y assignment last the
 *    ROM's schedule falls out (the x store ahead of the y load, the y
 *    difference `sub.s $f8,$f0,$f0`); x, y, z is 582/591 with the same
 *    words in another order.
 *  - Record 0's sphere, heading and animation, record 2's state, the
 *    camera's point and the player's velocity are members of the objects
 *    they lie in.
 *  - In the throw the player's velocity is doubled before unk70 and the
 *    flags are written: the first member of gPlayerActor the block names is
 *    the one cse keeps in a register (la 0x80290330 at 0x8019F5D8, the
 *    others absolute).  With unk70 first every access is absolute (582).
 *  - The heading is assigned in each of the four arms, angleWrap
 *    included; cross-jumping leaves one call (0x8019F7D0) and each arm
 *    computes straight into $f12.  With the angle in a local and one call
 *    behind the arms the two additions are merged as well (588 words).
 *  - `v.z = unkD0->unk04` is written ahead of `v.x = 0.0f`
 *    (0x8019F7E4); the other order is 590/591.
 *  - nmeSetStep's first argument at 0x8019F4D4 is &gNmes[2]. */
```

## nmeUpdateKirk

```
/* The frame of an enemy that rides on enemy record 0 (gNmes[0]) until
 * it is let go: while unk188 is 0 it sits 8 below that record's third
 * collision sphere, faces the way it faces and plays its animation frame for
 * frame.  Loose (unk188 == 1) it waits to be picked up; otherwise it circles
 * 70 out from the player, climbing, until it is 250 above him, then drops,
 * and on landing leaves a footprint and shakes the camera.
 *
 * What the ROM decided:
 *  - Record 0's sphere, heading and animation are read as members of
 *    gNmes[0] (0x802997C0, 0x80299764, 0x802997C4).  As members each
 *    load stays behind the store before it and the animation pointer is
 *    loaded again for the second copy (lui/lw 0x802997C4 twice, 0x8019FA64
 *    and 0x8019FA78); declared as three globals of their own the loads float
 *    to the top of the block and one is shared (385/412 aligned, four words
 *    short).
 *  - The chained `unk84.y = unk78[1] = ...` stores 0x7C first.
 *  - The landing arm ends in its own `return`; so do the two braking arms. */
```

## nmeRingPush

```
/* The frame of a shock-wave particle: once it has more than 20 frames behind
 * it, whoever stands on the ground inside its ring (between 7.5 and 10 times
 * its size out for the player, 7 and 10 for the ball) is thrown outwards and
 * up.  The player only when he can be (not riding, no cutscene).
 *
 * The distance is in $f22 across the calls, a variable.  The ball's 6.0f is
 * one load for the push and the lift (0x801A025C); the player's push is 8
 * over the distance, so his 6.0f has an entry of its own. */
```

## nmeSpawnRing

```
/* Leaves a footprint particle at `pos`: n frames long, raised by `a`, of size
 * `b`.  On level 13 it is kept at least 0.5 up.
 *
 * What the ROM decided:
 *  - The level is the member gGameState[0].level: its load stays behind the
 *    store of unk14.y (swc1 0x18 / lui / lb at 0x801A0350), which leaves the
 *    `li 0x96` for the branch's slot and the unk2F store to be annulled into
 *    the bc1fl.  A bare `s8` global floats above the store (99/105 aligned).
 *  - unk8A is a u8 and the quotient a float: the compare against
 *    2147483648.0f and the `or 0x80000000` are cc1's float -> unsigned
 *    conversion, not source.
 *  - n / 2 is a signed divide (srl 31 / addu / sra 1).
 *  - footprintInit returns a value (beqz $v0 at 0x801A0340);
 *    src/game/water.c declares it void and ignores it.
 *  - D_801ED3E0 is a Quat (an axis and an angle) of which the axis is copied
 *    as an aggregate, three words (0x801A03F4); src/game/water.c's
 *    waterWake takes the same three through its `Quat *` the same way. */
```

## /* Zeroes a vector through its address, as the hea

```
/* Assembly in src/game/player.c; guesses from the calls here. */
```

## nmeUpdateRobot

```
/* The frame of the boss that carries three moving objects of the level: its
 * hands (objects 1 and 2, kept at its second and third spheres, offset
 * sideways by its scale) and a third (object 3).  It scales with its size as
 * nmeUpdateSpank's does (type 38's scale).  When the player has carried the
 * ball onto object 2 the fight ends: everything is stopped and the ball is
 * drawn to object 3, then the level's ending starts.  Otherwise it circles,
 * slams its hands (animations 11/12, `landed` when a hand meets its rest
 * height) and chases.  Anyone standing under a descending hand is squashed
 * (playerDie, ballDestroy).
 *
 * What the ROM decided:
 *  - platFind is called again for every member it is asked for: three
 *    calls for one chained zeroing of a velocity (0x801A057C..0x801A05B0),
 *    two for one comparison.  Only the three long blocks keep the result
 *    (`pl`, $s3).
 *  - VZERO(&gPlayerActor.vel) in the squash loop: the three stores are
 *    absolute (0x801A0EDC) while the flags beside them go through a hoisted
 *    register.  Written as members (x = y = z = 0.0f on the object) the
 *    velocity's address is formed off the flags' register and the stores go
 *    through it: 1091 words, 1074/1093 aligned.  This is the one site in the
 *    object where an address-taking macro is required.
 *  - VSUB / VADD / VEC_LEN, the header's, at the other eleven vector sites:
 *    written out as members all of them are byte-identical (CHOICE).
 *  - `landed = 1` is written behind quakeStartAt: the call's fifth argument
 *    is its own `li $v0,1` (0x801A0A3C).  Ahead of the call the argument is
 *    the variable's register.
 *  - The player's height is MAX(5.0f, y) and the hand's blend
 *    MAX(v.y, clip * t): v.y, just set to 0.0f, is what the ROM loads
 *    for the bound (lwc1 $f6,0x1C($sp) at 0x801A118C) and $f6 then serves
 *    the 0.0f of the next test and of nmeMoveToXZ's argument.
 *  - The camera's target is chosen by an if / else with a call in each arm,
 *    `count == 0` first: beqz with `addu $a0,$s0` in a plain slot
 *    (0x801A1014).  With the arms the other way round the slot is annulled
 *    (1092/1093); as a conditional expression the node pointer is loaded
 *    into $v0 (1090).
 *  - v's three stores at 0x801A116C are x, y, z in the source, then `t`.
 *  - gGameState[0].exitObj takes object 3 (see the member in include/game.h). */
```

## nmeUpdateSpank

```
/* The frame of a boss that shrinks when it is hurt.  Its size (the last
 * sphere's radius) eases towards its target a step of at most 1 a frame and
 * drives its scale, its shadow and its height off the ground.  Then by
 * animation: 10 stops and braces; 5 sits buried until the ball hits it hard
 * enough (then it winds up, unk18C counting); 11 is the jump out and the
 * landing; 12 turns on the player and charges; 6 is the stunned state, in
 * which a hit costs a hit point and a quarter of its size and throws the
 * player off; 7 walks back to its hole; 9 chases the player until he is past
 * it or far enough away.
 *
 * What the ROM decided:
 *  - The scale is gNmeTypes[40].scale (see NmeType).
 *  - The easing step is MIN(MAX(-1.0f, d / 4.0f), 1.0f) added in one
 *    statement: three comparisons, the lower bound tested again in the arm
 *    where the upper one holds (0x801A15B0, 0x801A15C8, 0x801A15D8).
 *  - The two flag clears at 0x801A1768 and the two sets at 0x801A1C04 are two
 *    statements each (two `and`s, two `or`s with their own masks).
 *  - Three chained zeroings of the velocity (stores 0x60, 0x5C, 0x58).
 *  - The heading of the charge is stored ahead of vecXZAccScaled, in its
 *    delay slot; the angle is a variable ($f20 across three calls).
 *  - The animation is read again at each test of the second chain; a local
 *    holding it is byte-identical.  The registers that keep 1, 6 and 9
 *    across calls ($s3, $s2, $s0) are cse's: a value just compared equal to
 *    a constant stands in for it later (sw $s3,0x26C at 0x801A1E90).
 *  - v.y is not written before vecXZDist (a distance in x and z)
 *    reads the vector in the last arm; the ROM stores 0x18 and 0x20 only. */
```

## nmeUpdateBabySpk

```
/* The frame of one of a pair of enemies (records 1 and 2 of gNmes; the
 * other of the pair is record 3 - unkD4->unk02).  Whichever of them the ball
 * (gBall.owner) is with runs its normal program from step 1 and hands
 * over after a while; the other chases the ball (nmeMoveToXZ), and when its
 * animation 10 ends it sends its partner off on step 4.  Flag 8 of unk198
 * knocks the holder down (the ball is thrown, actorPushAlongHeading) or stuns the
 * other; animation 6 is the stunned state with stars over the head
 * (nmeSpinParticles) and a countdown in unk18C.
 *
 * What the ROM decided:
 *  - &gNmes[i].ai.normal at 0x801A23BC is (gNmes + i*0x300) +
 *    0x130, which is what decided NmeAi's nesting (see the type): 443/445
 *    with the table a direct member of the record.
 *  - The partner's index is assigned in two statements in all three blocks:
 *    the byte is loaded into the variable's own register ($v1) and then
 *    subtracted from 3 (lb $v1 / li $v0,3 / subu $v1,$v0,$v1).  Written
 *    `i = 3 - o->actor.unkD4->unk02` the 3 takes $v1 and the byte $v0
 *    (429/445 aligned, one word short).
 *  - The partner is gNmes[i] at every use; the record's address goes
 *    into a register only for the comparison and the calls.
 *  - 0x801A2648 passes the ball as `&gBall`, formed from the member
 *    address cse already holds (addiu $a1,$s2,-0x2C). */
```

## nmeStartHelperAttacks

```
/* Two givs, and they are what the source shape has to produce: the field
 * accesses go through the symbol indexed by i*0x300 ($s0), while &arr[i] gets
 * its own walking pointer ($s1).  That is the array-form/pointer-form split in
 * tools/MATCHING_GUIDE.md -- writing gNmes[i] for the fields and taking
 * &gNmes[i] for the calls gives exactly the ROM's pair. */
```

## nmeAnimPassed

```
/* "does [x, x + len) contain start". The ROM's single nop after each FP
 * compare is the game assembler's hazard rule, not something the C controls.
 *
 * Non-static __inline: the function is at its own address (src/game/game.c
 * and src/game/levelcode.c call it, and nmeUpdateRobot above its definition)
 * and open-coded three times in nmeUpdateEvilGlove, at 0x801A32AC, 0x801A3BFC and
 * 0x801A3C4C (c.le.s / add.s / c.lt.s into a 0/1 in $v1). */
```

## nmeUpdateReggie

```
/* "gModeFrames % 10 == 0" and not "== gModeFrames / 10 * 10": the ROM's
 * "bne $a0, $v0" with no subtract is combine folding "(x - y) == 0" into
 * "x == y", which is what the remainder spelling gives.  The sibling
 * nmeUpdateBat below keeps its "subu" because the remainder is compared
 * against something other than zero -- the two together are what fix the
 * spelling. */
```

## nmeUpdateEvilGlove

```
/* The frame of the boss type that six levels share (0xD, 0xE, 0x12, 0x17,
 * 0x21, 0x26 in the switch at the end) and of the set pieces of three more:
 *  - level 0x26 carries a second model on gPlayer.unk3C0, started on
 *    frame 0 and dropped when the boss dies;
 *  - level 0x27 trails two particles a frame (nmeTrailParticles);
 *  - level 0x28 flies: it banks through actorAccelFacing with the axis table
 *    gEulerOrder turned for the call, keeps its last two positions for the
 *    smoke it leaves (bulletSpawnScaled), and when the tenth entry of the list
 *    at 0x801F9628 comes up and it is above 270 runs a 0x4E-frame countdown
 *    that shakes enemy 0 in three bursts and sounds 0x94/0x95, 0x152 and
 *    0x153;
 *  - level 0x12 has a bomb (D_801FA840) that goes off on frame D_801F01F8;
 *    from then on the boss grows to type 42's scale and bobs on it, the
 *    bomb's z scale a decaying sine.
 * Common to all: the sounds of animations 4, 6 and 2, death in animation 6
 * state 7, and what it fires in animation 0.
 *
 * What the ROM decided:
 *  - The bob's amplitude is MAX(D_801F01F8 + 0x82 - gModeFrames, 15): the
 *    ROM takes 0x82 from the frame and that from the start
 *    (addiu -0x82 / subu at 0x801A3794), which is what fold's `associate`
 *    makes of (a + c) - b.  Written a - (b - c) it is addiu a,0x82 / subu
 *    (1442 of 1458 in the scratch harness, where the function's last fifteen
 *    pool loads are 4 bytes off until it is linked).
 *  - MAX with the expression FIRST: it is then a MAX_EXPR (slti / beqz /
 *    li 15 at 0x801A379C) and the product behind it one multiply.
 *    MAX(15, expr) stays a conditional and the multiply is distributed over
 *    its arms (1500 words).
 *  - ABS() of the whole product: three calls of sineWave
 *    (0x801A377C, 0x801A37E0, 0x801A3838).
 *  - `v.x = v.z = 0.0f` chained ahead of the bob's second
 *    sineWave: the zero is in $f20 and serves D_801FA840.rot.y behind
 *    the call (0x801A38D0, 0x801A3910).  As two statements each is a
 *    `sw $zero` (1429).  The store to unk78.y follows the one to unk78.z in
 *    the source (1448 the other way round).
 *  - `o->actor.unk34.y > o->actor.unk40.y`, the new height first: $f4 and
 *    $f0 at 0x801A3944 (1455 as unk40.y < unk34.y).
 *  - In animation 0 the effect's flag is cleared AHEAD of its two byte
 *    stores: the ROM loads the flags again in case 0x17 (0x801A3D00), which
 *    it does because a byte store through a pointer empties cse's table;
 *    sched then moves the bytes up (1433 with them first).
 *  - The inner switch's cases are laid out 0x17, 0xE, 0x12/0x26
 *    (0x801A3D00, 0x801A3D58, 0x801A3D68) and the outer's 0xE.. ahead of
 *    0xD/0x21.
 *  - `sEvilGloveAnim2Count++ > 10` in the test (1455 with the increment a statement of
 *    its own); platFind(1) once per use, as in nmeUpdateRobot, with a
 *    local where the result is both tested and passed on (1442 with two
 *    calls).
 *  - Three scale stores to the bomb, not a chain (1456).
 *  - CHOICE, byte-identical alternatives: the two flag statements on the
 *    bomb as one expression; `unk84.y = unk78.y = 0.0f` as a chain; v's
 *    stores at 0x801A2BE4 are x, z, y in the ROM under either source order;
 *    an `else` round the particle behind the death block's return.
 *  - CHOICE: 11.0 / 70.0 is 0x3FC41D41D41D41D4 (0x8010AE44).  5.5 / 35.0
 *    and 0.15714285714285714 are the same double; 1.1 / 7.0 is one bit off.
 */
```

## bulletSpawnScaled

```
/* Spawns one effect node of kind `kind` at *pos (jittered by -10..10 on each
 * axis) moving with *vel, and scales its two size pairs: 0x118/0x150 and the
 * four signed halfwords by startScale, 0x11A/0x152 by endScale.
 *
 * The four unsigned halfwords go through cc1's float -> unsigned expansion,
 * which is what pools 2147483648.0f four times (0x8010AF00..0x8010AF0C): the
 * signed four are a bare trunc.w.s.  That pool is why the function waited for
 * the object to own its rodata run. */
```

## nmeUpdateEvilRobot

```
/* The frame of the boss with two arms, each a pair of the level's moving
 * objects (ids n + 1 and n + 4, spheres n + 1 and n + 4 of its own).  The
 * player's radius is 180 while it lives.  sEvilRobotPartHealth is what the two arms
 * and the body can still take: an arm is hit when either of its objects'
 * path countdowns is running, the body (once both arms are gone and
 * unkD4->unk00 is 1) when its flag 0x4000000 is up.  A hit turns the boss
 * 0.35 away and starts a 20-frame guard; an arm's third hit throws its two
 * objects off spinning, with ten sparks.  Damaged parts smoke.  With the
 * body's third hit unkD4->unk00 is 0: it sinks, smoking and bursting, and
 * dies below three quarters of its unk30.
 * Alive it bobs (sineWave), leaves two coloured particles every other
 * frame, rises to 2000 and comes down to 350 on the timer unk188, turns to
 * the player, and in animations 5 and 6 picks its next attack (10 both
 * arms, 0 and 1 one each, 11 and 12 the body's); animations 11, 12, 10, 0
 * and 1 fire bulletFire's effects at a clip frame each.
 *
 * randInt is passed a FLOAT at 0x801A486C, 0x801A48F8 and 0x801A4984,
 * converted UNSIGNED (c.le.s against 2147483648.0f round each trunc.w.s):
 * the (u32) casts.
 *
 * What the ROM decided:
 *  - VCOPY(&e->act.unk34, &...->unk58[i + 1].unk00) in the smoke loop: the
 *    ROM adds i * 0x24 to the pointer and reads at 0x7C, index first
 *    (addu $v1,$s3,$v1 / lw 0x7C at 0x801A4C7C), with i itself kept ($s4).
 *    That is the element's ADDRESS taken: &a[i + 1] is a + (i + 1) to the
 *    front end, which adds the constant apart.  Assigned as a member,
 *    `= ...->unk58[i + 1].unk00`, the index is (i + 1) * 0x24 at 0x58 and
 *    i + 1 replaces i as the loop's counter (1660 words, 1628 aligned);
 *    (unk58 + 1)[i], (&unk58[1])[i] and (unk58 + i + 1)-> are the same
 *    bytes as the macro.  The twin of that block above the loop (sphere 3)
 *    is written the same way; there the two spellings are byte-identical.
 *    The plain index is what the ROM has where a member of a sphere is
 *    stored: (n + 1) * 0x24 at 0x78 (0x801A5120).
 *  - One chain for the three 180.0f at the top, the behaviour's first
 *    (stores 0x48, 0x74, 0x70 behind both pointer loads); as two statements
 *    the second pointer is loaded behind the first store (1650).
 *  - Two loop counters: the six bursts count in $s1 (0x801A49F4), the other
 *    two loops in $s4 (1651 with one).
 *  - `--sEvilRobotPartHealth[sEvilRobotArm] == 0` in the test: the ROM tests the value it
 *    stored (andi at 0x801A4FBC); decremented in a statement of its own the
 *    counter and the byte are read again (1661 words).  The body's at
 *    0x801A4678 is byte-identical either way and written the same.
 *  - `u8 c` for the colour: andi 0xFF behind randInt(5) (0x801A5404);
 *    an s32 has none (1655 words).
 *  - MAX(0x14, unk04 - 2) with the constant first and MIN(unk04 + 2, 0xA0)
 *    with it second: li / slti / bnez / move at 0x801A55AC against
 *    slti / beql / li at 0x801A5624 (1652 and 1642 the other way round).
 *  - The sinking block's statements in the order written (0x801A4AF8;
 *    1655 with unk58.z ahead of unk78.z or with unk194 first).
 *  - The switch's arms are laid out 5/6, 11, 12, 10, 0, 1.
 *  - CHOICE, byte-identical: `unk02 >= 5 && unk02 <= 6` for the two
 *    comparisons; `unk1A5 = unk1A4 = 1` as a chain in case 1;
 *    `sEvilRobotExhaustAngle += 0.4` ahead of the two VADDs; `(gModeFrames & 7) == 0`.
 *  - The frame has 8 bytes at 0x50 that nothing touches; cc1 makes them
 *    (vars= 40 with the two vectors declared), no local is needed.
 */
```

## nmeTrailParticles

```
/* Two particles of kind 12 with velocity `vel`, one from each side of the
 * enemy: the offset (+-sTrailOffsetX, sTrailOffsetY, 4) turned by its orientation.
 * Each has flag 0x800000 cleared and its three sizes jittered by the same
 * -55..54.
 *
 * The jitter is a float variable ($f6, converted once and added three
 * times); the first two sizes are signed (a bare trunc.w.s), the third
 * unsigned (cc1's compare against 2147483648.0f, pooled once per block). */
```

## nmeUpdateHubChicken

```
/*
 * nmeUpdateHubChicken - FULL MATCH (413/413 words, modulo relocs), last function of
 * the object.  Span/launch state machine: allocates the span list on entry
 * (sprintf of the level name -> crcString -> mdlFindNode), decays and
 * grows span elements through the SpanList/SpanElem views, and on completion
 * hands the stage's CheatNote pair to sfxSlotStart.
 *
 * The matching decisions worth documenting:
 *
 *  - The level is read as the member gGameState[0].level, not as a scalar
 *    global: the selector load must stay pinned AFTER the o->unk26C = 1
 *    store, exactly as the ROM's sw-then-lb, and only a MEM_IN_STRUCT_P load
 *    is (a bare `s8` floats up into the load-delay slot: lb, sw, sltiu).
 *  - The case-7 do-while re-tests the seven constants in the ROM's order; six
 *    are hoisted into $f20..$f30 and the seventh, for which no call-saved FP
 *    register is left, into $s1 as its bit pattern (lui 0x40E0, then mtc1
 *    inside the loop), which is why the pool has no second 7.0f.
 *  - `gModeFrames % 20 == o->unkD4->unk02` keeps the remainder form (the %
 *    feeds a sltiu/div sequence; see the sibling nmeUpdateReggie note for the
 *    ==0 variant that folds).
 *  - The four stores at the end are to the current port's controller
 *    record: button 1 is made to read as not pressed, not down, to be
 *    ignored until let go, and last pressed 999999 frames ago.
 */
```

## nmeUpdateJoff: the local `step` angle (a comment inside the function)

```
    /* A fifth of a turn, 2*pi/5 (0x3FA0D97C), added to `angle` once per puff
     * in the loop below.  That it is a local initialised here, and not a
     * literal at its one use, is where the ROM loads it: into $f24 in the
     * function's first block (0x8019E828), 300 instructions above the loop,
     * and as the FIRST entry of the function's pool (0x8010AA94, ahead of
     * the 4.0f the second statement uses).  loop.c hoists a constant to the
     * loop's own pre-header and no further.  Built:
     *   the literal in the loop      562 words, 504/564 aligned: loaded
     *                                inside the loop into $f2, $f24/$f25
     *                                not saved, frame 0x68
     *   the local assigned just      564 words, 548/564 aligned: $f24, but
     *   ahead of the loop            loaded in the pre-header, and the pool
     *                                entry is not the first
     * How the original wrote the initialiser (this literal, or an expression
     * the compiler folded to it) is not recoverable.  Landed on the driver's
     * reading of the contract: the variable is shown by the ROM, not by a
     * score. */
```

## nmeUpdateOpec: the two particle vectors (a comment inside the function)

```
        /*
         * Build two stack vectors passed to pclSpawn.
         *
         * pos (position+velocity) and vel (a {0,K934,0} up-vector + velocity)
         * are each written as base-then-accumulate. The base stores are DEAD
         * (addressable stack locals => no DSE), so both the base store and the
         * accumulated store survive, exactly as the ROM emits two swc1s per lane.
         *
         * Operand ORDER is load-bearing and asymmetric by necessity:
         *   - pos uses `+=` (field + velocity): the ROM keeps the running value
         *     in the destination reg (add.s fX,fX,f0). Reversing any pos lane
         *     regresses the match.
         *   - vel uses `velocity + field`: the ROM emits add.s f0,f0,fBASE,
         *     reusing the freshly-LOADED velocity reg as the destination. This is
         *     only observable on vel.y, whose base reg (f4, recycled from pos.x
         *     and holding the -1.0f constant) is dying at the add; writing it
         *     field-first (`+=`) would wrongly reuse f4 as the dest. vel.x/vel.z
         *     read the still-live 0.0 reg (f2) and compile identically either way,
         *     so all three vel lanes use the one form that vel.y requires.
         *
         * vel.y is assigned before the `vel.x = vel.z = 0.0f` chain so its
         * store comes first (ROM store order y,z,x), and the chain's right-to-left
         * evaluation yields the single `mtc1 $zero` shared by the x and z stores.
         */
```
