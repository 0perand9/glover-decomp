# Matching notes: src/game/nmeai.c
The measurements and history that used to stand in the source's comments, moved here verbatim by the 2026-12-10 refactor (feat/clean-enemies). Each section is headed by the definition the comment stood above; the source keeps a one-line pointer where the construct needs one.

## The file header (before the refactor)

```
/*
 * nmeai.c -- vram 0x80197360-0x8019A990, 22 functions, 13872 bytes.
 *
 * Object 6 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 42, ROM 0xB480..0xB830
 * (vram 0x8010A480..0x8010A830).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A4A4 is referenced by NMEInitInstruction -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x80197360.  PAD -- two zero words below it; see nme.c.
 *
 * UPPER SEAM 0x8019A990.  FILL -- 8 bytes at 0x8019A988, the words 0000C800 00000000, i.e.
  "sll $t9, $zero, 0" and a zero. splat labelled them "func_8019A988"
  because spimdisasm could disassemble them, but there is no jr $ra in
  them and a compiled function always returns, so they are fill, not a
  function. find_boundaries misses this one too (see collect.c).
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
 * WHAT IT IS.  The enemy AI's instruction layer: the loader that reads an
 * enemy's three programs out of the level stream (NMEInitInstruction and the
 * NMEADD* wrappers), the per-frame interpreter (nmeRunAi: poll the
 * conditional program with nmeCheckConditionals / nmeConditionsMet, execute the
 * current instruction with nmeExecInstruction, then run the routine of the
 * enemy's kind), and twelve of those per-kind routines; the
 * rest are src/game/nmetype.c's.  All 22 functions are C.  What the object
 * added to the method is in notes/history/objects/nmeai.md.
 */
```

## #ident "$Revision: 1.17 $"

```
/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 42, ROM 0xB480..0xB830,
 * declared as a ".rodata, nmeai.c" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.  Strings, jump tables (with the
 * `.align 3` pad in front of each) and the pooled constants all come from
 * cc1 and fixup_asm now; the order of the functions in this file is the order
 * of the bytes.
 *
 * Two things in the run are nobody's literal: the unreferenced 0x24-byte
 * "$Revision:" pair at its head, which is the two `#ident` lines below (cc1
 * puts them at the head of .rdata, unlabelled and unaligned;
 * src/game/input.c has the measurement; it was a GLOBAL_ASM pragma for
 * D_8010A480 before), and one word of debris at its end, still a pragma (at
 * the foot of the file). */
```

## NMEInitInstruction

```
/* NMEInitInstruction -- read one AI instruction from the level stream into a
 * fresh "Instruct" record and store its address in *dest.  The opcode and the
 * operand come first (two s16); what follows them depends on the opcode (4 or
 * 12 bytes at +0x04, and for opcode 3 twelve more at +0x10); every
 * instruction ends with the same five fields.
 *
 * What the ROM decided:
 *  - The opcode tests are five if/else-if arms of || chains, in this order;
 *    cc1 pairs the terms off as written (0 with 0x16 as two sltiu and an or,
 *    1 with 2 as a range, ...).  The third and fourth arms, and the first and
 *    fifth, come out as the same code; they are separate tests in the ROM, so
 *    they were separate arms.
 *  - The five trailing reads are written in every arm.  The ROM has them
 *    once, directly behind the LAST arm's own read, with the error block
 *    after them at the very end of the function, and the other arms jump
 *    into the middle of the last one (0x801974F8, 0x801974FC): that is
 *    cross-jumping merging identical arm tails.  Written once behind the
 *    chain, with the error arm returning, the error block is laid out ahead
 *    of them and the arms are merged differently (135/146 LCS; with a flag
 *    instead of the return, 137).  A `goto` from the last else to an error
 *    block at the end of the function is byte-identical to this; the ROM
 *    cannot tell the two apart.
 *  - `name` is never written.  The ROM passes sp+0x10 to sprintf for the %s
 *    with nothing having stored there, and the frame holds 0x100 bytes for
 *    it below the two halfwords.  It is the original's bug, kept. */
```

## nmeAddNormal

```
/* NMEADDNORMAL -- append one parsed instruction to the slot's "normal" table.
 * &slot->normal[n] is formed as s0 + (n*4 + 0x4C): the ROM scales the s16
 * count by 4 and adds the 0x4C array offset BEFORE adding the base, which is
 * exactly the fold of &base->normal[n] (p + (i*4 + K)).  ++numNormal reads the
 * s16 with lhu (only the low 16 bits reach the sh store), stores it back, then
 * sign-extends the same register (sll16/sra16) for the signed >= test.
 *
 * "Error: too many instructions\n" is written out in all three wrappers: cc1
 * merges identical string constants within a file and emits the one copy with
 * the first function that uses it, which is where the ROM has it (0x8010A4E8,
 * ahead of "NMEADDNORMAL"). */
```

## nmeSetStep

```
/* Select and load the enemy's current program step.  i is a starting step
 * index, arg2 a "force" flag.  When the mode halfword at +0xE4 is 0xD the
 * per-object counter at +0x84 is reset.  Unless forced (arg2 != 0) the index
 * walks forward over nmeConditionsMet until it reports a step that is now live
 * (returns nonzero), then the chosen index is cached at +0x170.  The step's
 * 0x48-byte instruction record is copied into ai.instr by value: both
 * sides are 4-aligned Instr, so cc1 emits the aligned lw/sw word-copy loop (no
 * (src|dst)&3 runtime check and no lwl/lwr path).  The step timer at +0x178 is
 * zeroed and the just-copied operand (instr.unk02) is mirrored to +0x196.
 *
 * The step index is an s16 PARAMETER, held as a halfword that is extended at
 * each use (sll16/sra16 ahead of the subscript) and not once on entry.  Out of
 * line that cannot be told from an s32 parameter copied to an s16 local; the
 * copy open-coded in nmeCheckConditionals can: it receives the caller's s16 counter
 * as it stands (addu $a0,$s3,$zero), where an s32 parameter is handed the
 * counter sign-extended, from a register of its own (109/114 LCS there).
 * The copy is written as a struct assignment, not memcpy, so the record's
 * alignment is carried from the Instr type and the compiler does not fall
 * back to the byte-wise unaligned helper.
 *
 * Non-static __inline: the function exists at its own address and open-coded
 * in nmeCheckConditionals.
 *
 * `c` is required: the ROM keeps o + 0xE4 in a register of its own ($s1) and
 * reaches the AI members off it (0x16C, 0x170, ...) while the opcode test and
 * the Actor member go through `o` (0xE4($s2), 0x84($s2)).  Written with
 * o->ai.x throughout there is one base register and the function is three
 * words shorter (40/58 LCS). */
```

## nmeExecInstruction

```
/* Execute the enemy's current instruction for one frame.
 *
 * Before the opcode: the reaction clock (unk174) runs once started, the bob
 * (unk19E / unk1A0) is added to the vertical speed, and flags 0x100000 /
 * 0x200000 / 0x400000 turn the enemy to face the player, the ball, or the
 * nearer of the two.  Then the opcode (unk00, 0..24): most arms call the
 * routine that does the moving and decide whether the instruction is over;
 * `done` says so and `next` is the step to run next -- the following one
 * (c->unk170 + 1), a jump target (opcodes 18, 20), the start (15) or the step
 * the "normal" program was left at (16).  After the switch the step timer
 * counts up, the pause (unk164) runs towards zero, and a positive operand
 * (unk196) counts down the instruction's life: when it runs out the
 * instruction ends, unless flag 0x8000 is set and its condition still holds,
 * in which case the count starts again.  A finished instruction hands over to
 * step `next` (nmeSetStep, open-coded here), dropping back out of the
 * conditional program first if one was running, and the new instruction is
 * executed at once, up to four deep per frame (sNmeChainedSteps).
 *
 * What the ROM decided:
 *  - Three pointers: `o` ($s2), `c` = &o->ai ($s1) and `in` = &c->instr
 *    ($s3, a copy of $s1 made in the first delay slot).  Which one each access
 *    goes through is the ROM's: the head reads everything through `o`
 *    (0x254, 0x258, 0x282, 0x10C($s2)), the opcodes read the instruction
 *    through `in`, and opcodes 7 and 8 read its flags and unk04 through `c`
 *    as well (0x28($s1), 0x4($s1) beside 0x4($s3), 0x1C($s3)).
 *  - The declarations are in this order.  sched1 keeps the first block's
 *    loads in source order, and the ROM has step, then unk174, then c, then
 *    in (lbu $fp / lw / addiu $s1 / addu $s3); with c and in declared first
 *    the block comes out c, unk174, in, step (666/669 LCS).
 *  - "The instruction is over" is written out in every arm that ends one.
 *    The ROM has one copy, at 0x80198008 behind opcode 23's code, which is
 *    where cross-jumping leaves the LAST of a set of identical tails; and it
 *    needs them to be many: done and next are in $s4/$s5, ahead of the
 *    address temporaries in $s6/$s7, which takes the two dozen references the
 *    copies give them (with one shared block reached by goto they have 13
 *    each and drop behind: 501/669 LCS).
 *  - Opcode 23's last test is `if (!(...)) call; else <over>`: the copy that
 *    survives has to be an else arm.  Only then does it start at a label
 *    that existed before cross-jumping, which is what lets opcodes 1, 2 and 9
 *    share their `== 1` test as well (0x80197C18); the other way round the
 *    function is ten words longer (679).
 *  - Opcode 20 sets done in each arm, first thing.  That is one more
 *    reference to done than next has, and it is what puts done in $s4 and
 *    next in $s5: the two are otherwise level (25 references each, done
 *    live a little longer) and come out the other way round, 640/669 with
 *    every difference a swapped $s4/$s5.  reorg then lifts the two identical
 *    `li $s4,1` into the delay slot of the test (0x801980D0).  Set once
 *    ahead of the test is the 640; set last in each arm, the arm is merged
 *    with opcode 18 (666 words); the same thing done to the countdown block
 *    instead gives the right registers and one word too many (670).
 *  - In the hand-over, c->unk170 is restored BEFORE the two word stores.
 *    The ROM reads it back from memory two instructions later (lbu
 *    0x170($s1) at 0x801981E4); with the byte store last cse forwards the
 *    stored value, the read is gone (668 words), and `in` then outlives `c`,
 *    which makes cse2 swap which of the two is the copy.
 *  - Opcode 7's flags reach animPlay as two arguments, bit 0 and bit 1
 *    (andi / srl / andi off one load in $a3).
 *  - nmeMoveToXZ takes the flags as a fourth argument: they are loaded into
 *    $a3 for the 0x80000 test at 0x80197BDC and left there for the call. */
```

## nmeConditionsMet

```
/* NMECONDITIONSMET -- is this instruction's condition met?  Returns 1 or 0.
 *
 * Refusals first: a kind-0x12 enemy never takes opcode 15 while
 * gBallState.kind is 6 or its unk104 is set; opcode 10 is refused for
 * whichever of the ball (flag 0x80) and the player (flag 0x40) the enemy is
 * already attached to; opcode 15 while unk164 is positive; opcode 9 when the
 * target named by flags 0x40 / 0x80 / 0x100 (player, ball, the nearer) is
 * outside the enemy's box; and flag 0x10000 once the animation is two steps
 * past the first frame of its clip.  Then the condition itself, unk2C: the
 * distance (cases 0, 2, 4) or the second distance of vecXZDist (1, 3, 5)
 * to the ball, the player or the nearer of the two inside [unk30, unk3C); a
 * line-of-sight style test (6, 7, 8); a frame-count period (8 falling into
 * 9, 10); and so on.
 *
 * What the ROM decided:
 *  - `a` is a variable of its own (addu $s6,$s1,$zero at 0x80198378): the
 *    position, unk78[0] and actorFacesActor's first argument go through it
 *    ($s6); the kind, the AI members, unkDC and case 19's position through
 *    `o` ($s1).
 *  - &gBall.pos and &gPlayerActor.pos are written out at every use.
 *    $s4 and $s5 are cse's, not variables: the second box test (0x80198514)
 *    forms the ball's address afresh, being the first use behind a label.
 *    `near` is the Actor; cse writes it as $s5 - 0x34 / $s4 - 0x34.
 *  - `t` is one function-scope float shared by cases 9 and 22 ($f4 in both).
 *    With the conversions written into the comparisons they use $f0
 *    (458/466 LCS).
 *  - case 10 reads a->unk78[0] before in->unk30.
 *  - case 8 has no break: it falls into case 9 (0x8019883C -> 0x80198840).
 *  - the case blocks are in the ROM's order.  Case 20's `return 1` is merged
 *    into case 7's tail and case 21 into the final `return 0`, so their place
 *    in the source is not shown; they are put where their code is.
 *  - case 9's 0.01 is loaded directly behind the remainder's mfhi
 *    (0x80198880); see pass 2a in tools/fixup_asm.py. */
```

## nmeCheckConditionals

```
/* Run the enemy's "conditional" program: the first entry that is not the
 * step already running and whose condition (nmeConditionsMet) reports 1 either
 * fires a one-off reaction (flag 0x800: by opcode) or takes over, in which
 * case the interrupted step is remembered in unk171 unless a conditional was
 * already running, the conditional table becomes the running program and the
 * step is loaded.  Returns 1 when a conditional took over.
 *
 * What the ROM decided:
 *  - cases 5 and 6 are two cases with the same body.  The ROM's decision tree
 *    has 6 at its root with 5 and 8 below it; `case 5: case 6:` is one range
 *    node (slti 5 / slti 7) and 99/114.
 *  - nmeFacePlayer is passed the instruction's flag word: the word is loaded
 *    into $a1 ahead of the 0x800 test and is still there at the call, and
 *    nmeFacePlayer (assembly, nme.c) tests $a1 & 0x40 in its first
 *    instruction.  nmeTypeAction (C, same file) takes the enemy alone.
 *  - the tail is nmeSetStep(o, i, 1), open-coded. */
```

## nmeRunAi

```
/* One enemy's frame.  Nothing runs for an enemy with no program.  A pause
 * (ai.unk194) counts down when positive and, when negative, lasts until the
 * animation finishes; otherwise the conditional program is polled (unless a
 * reaction is latched in unk174 or unk164 is negative) and the current
 * instruction is executed (nmeExecInstruction).  Then, for a live enemy
 * (actor.unk22 == 1), the routine of its kind (actor.unk20, 7..54).
 *
 * The case blocks are in the ROM's block order, which is not the table's;
 * cc1 lays a switch out in source order.  Kinds that share a routine are
 * adjacent labels on one block.  The 0x8010A62C word ahead of the table is
 * the pad of cc1's own `.align 3`. */
```

## nmeUpdateMallet

```
/* Per-frame sound for one enemy kind.  While its instruction is opcode 1 the
 * positional sound in unk2C8[0] is started on frame 8 of the step; under any
 * other opcode it is released; and a one-shot is played as the animation
 * passes frame 88.
 *
 * The second test re-reads the opcode from memory and compares it with the
 * register the first read left ($s1) instead of the literal: cse knows that
 * register holds 1 on the path through the call.  An if/else has no second
 * read at all (39 words, 32/42 LCS). */
```

## nmeUpdateYoofow

```
/* While the enemy's animation is clip 0 and its step timer has passed 25:
 * every tenth frame, a sound and a particle whose upward speed grows with the
 * time over.  The frame count is converted int -> f32 -> f64 for the divide
 * (cvt.s.w, cvt.d.s) and the quotient is narrowed again before the add
 * (add.s), which is the two casts. */
```

## nmeUpdateMike

```
/* A walking enemy, driven by its animation.  Clip 15 (once its unk08 is
 * clear) and clip 6 steer it, the second at twice the turn rate; clip 10
 * halves the horizontal velocity; clip 5 copies unk78[1] to unk84.y.  Touching
 * ground raises dust, a tremor (quakeStartAt) and a thud.  Footsteps: clip 15
 * at frames 42 and 60, clip 5 at 25 and 35.
 *
 * `a` is a variable of its own: the ROM copies $s1 to $s0 at the top of the
 * function for the one statement that goes through it (0x7C($s0), 0x88($s0));
 * through `o` those are 0x7C($s1) and the copy is a nop (128/131).  $s0 is
 * free again after that statement and cse puts &o->actor.unk34 in it for the
 * three calls of the landing block. */
```

## nmeUpdateChester

```
/* A jumping enemy.  Flags above bit 16 are rebuilt every frame: 0x60000 while
 * it is off the ground and throughout clip 12.  Sounds: the take-off on frame
 * 2 of clip 6's step, six footfalls of clip 15 (frames 127 to 157, every
 * six), frame 2 of an opcode-0x17 step, clip 8's landing.  Under opcode 0x17
 * unk84.x climbs by 0.08 a frame; on the ground it is zero, and on the frame
 * of landing there is dust and unk78[0] drops by one.
 *
 * Two variables hold the object, as in nmeUpdateLionfish: the parameter in $s0
 * and a copy in $s1.  cse turns every read through the copy inside the first
 * extended basic block back into the original, so what the ROM shows of the
 * split is the code behind the first label: the AI members, the sound
 * positions and nmeAnimPassed's argument go through $s1, the Actor's own
 * members (unk28, unkD8, unk78, unk84, the dust position, and unkDC in the
 * clip-15 test at 0x80199370) through $s0. */
```

## nmeUpdateThrice

```
/* A spitting enemy.  A one-shot on frames 18 and 27 of an opcode-4 step.
 * Under opcode 7 it fires on frame 54 (operand 0) or frame 9 (operand 1): from
 * a point under its collision record's unk7C, a puff, two particles thrown
 * at 5 units sideways and 10..14 up and turned to a random heading, a tremor,
 * a sound and nmeSpawnRing.
 *
 * `c` is a variable (o + 0xE4 in $s0, with the first test still through `o`:
 * 0xE4($s2), 0x25C($s2)).  The two throws are written out twice; this cc1
 * does not unroll.  pclRingScaled's third parameter is an f32: the 0.0f that
 * goes into vel.z and into nmeSpawnRing lives in $f20, and the ROM passes
 * that register (mfc1 $a2,$f20) where an integer 0 would be $zero. */
```

## nmeUpdateKeg

```
/* Per-frame sounds and steering for one enemy kind.  One-shots as animation
 * clips 5 and 10 pass frames 157 and 191; a positional loop in unk2C8[0]
 * started with clip 11, and afterwards kept running only while the collision
 * record's unk188 is set.  Under opcode 7 with operand unk04 == 1 the enemy is
 * steered (actorAccelForward) and its animation's unk0C follows its speed (0.3 of
 * the velocity's length); after 200 frames of that step nmeKill is
 * called. */
```

## nmeUpdateDennis

```
/* Landing.  When the enemy's collision record says it touched ground this
 * frame (unk188 == 1, unk189 == 0): a thud and dust if it was falling faster
 * than 5 units a frame, then a bounce off the ground along its own normalised
 * velocity, scaled by a tenth of the vertical speed.  Either way the 0x01000000
 * flag follows whether the player is standing on it (gPlayerActor.owner).
 *
 * The -5.0f of both tests is one load into $f20, kept across the calls. */
```

## nmeUpdateBugle

```
/* A hovering enemy that the ball (gBall) can ride.  A voice at random
 * about once in four of every 64th frame; while the ball sits on it and
 * gBallState.kind is 1, it sinks by a third of gGravity a frame.
 *
 * With a reaction latched (ai.unk174): steps 2 and 3 run a positional loop and
 * halve the ball's horizontal speed, the other steps fade the loop out; steps
 * 1 to 3 aim it at the ball (yaw, and pitch less 0.3) and turn it there, and
 * under opcode 7 also brake it to 0.6 and push the ball along the line between
 * them, harder as the step goes on (up to 3); step 4 levels it out again,
 * from frame 5, by turning towards its own heading about the vertical.
 * Otherwise the loop fades out, the spin axis (unkAC) wanders by a random
 * twentieth and is renormalised, and a ball resting on it slower than 0.3 is
 * carried round (actorRoll).
 *
 * The ball's members are spelled off gBall, the Actor other files
 * declare: the ROM forms &gBall itself from them (addiu $a0,$s2,-0x34
 * off &unk34 at 0x80199D94, addiu $a0,$s2,-0x2C off &unk2C at 0x80199FF0).
 * The clamp is MIN(3.0f, t), in that operand order (c.lt.s $f6,$f4). */
```

## nmeUpdateGeneralw

```
/* A stomping enemy.  Bit 8 of its collision record's unk9E is set every frame
 * and cleared again while an opcode-7 (operand 0) step has its animation
 * between frames 10 and 30, when D_802978F4 is also forced to (30, 30, 30).
 * Sounds: one of two at random every third frame of clip 15, one as the
 * animation passes frame 46.  For one animation step starting at frame 24:
 * a sound, a puff under the collision point and two thrown particles, as in
 * nmeUpdateThrice.
 *
 * The three stores are one chained assignment: they come out z, y, x from the
 * register the 30.0f of the compare is already in.  D_802978F4 is declared as
 * src/game/debug.c declares it; src/game/game.c reaches the same three
 * words as members 0xC..0x14 of the object at 0x802978E8, and nothing here
 * tells the two apart (three symbolic stores either way). */
```

## nmeUpdateLionfish

```
/* Opcode 0x17, a timed hop, driven by the step timer.  Frame 1: velocity cut
 * to 0.3.  Frame 9: vertical speed from the instruction (unk08).  From frame
 * 9 on, flag 0x200000 is clear until frame 14 and set after; until frame 18
 * the enemy is lifted by a third of gGravity a frame and steered
 * (actorAccelForward) by the instruction's unk0C; on frame 35 an animation is
 * started; before 35 it brakes on the ground plane, from 35 on it sinks by 4
 * a frame.
 *
 * What the ROM decided about the spelling:
 *  - The parameter is not the variable the body uses.  It stays in $a0, is
 *    read twice (o + 0xE4 is formed from $a0, ahead of the copy to $s0) and
 *    is still there, never reloaded, as actorAccelForward's first argument, while
 *    everything else goes through the copy in $s0.  actorAccelForward takes an
 *    Actor *, so the parameter is the Actor and `o` the enemy it opens.
 *    With one variable the call reloads $a0 from $s0 (104/109 LCS).
 *  - `c` is assigned before `o` (addiu $s1,$a0,0xE4 precedes addu $s0,$a0).
 *  - `in` is a variable of its own: a copy of $s1 is made into $a1 at the top
 *    of the function and the one read through it is 0xC($a1).  Without it the
 *    read is 0xC($s1) and the copy is gone (105/109 LCS).
 *  - The timer is read through `o` in the first half (0x25C($s0)) and
 *    through `c` in the second (0x178($s1)). */
```

## nmeUpdateNmefrog

```
/* A hopping enemy, driven by its animation.  A one-shot as clip 5 passes
 * frame 35; on the ground (collision unk188) the horizontal velocity is
 * halved every frame.  When the clip has finished (unk04): clip 5 repeats
 * while the hop counter ai.unk188 lasts and then gives way to clip 10; clip 10
 * launches the hop (clip 7, 8 units a frame upwards, a sound, a steer); and
 * clip 7 ends on landing with clip 8, clip 5 queued behind it, three more
 * hops on the counter and the heading advanced by 1.2 through angleWrap.
 * The case blocks are in the ROM's order, 5, 10, 7. */
```

## nmeUpdateWilly

```
/* A burrowing enemy.  Footstep and voice one-shots by animation clip and
 * frame (the case blocks are in the ROM's order: 15, 9, 5, 12); clip 9 gets
 * its own pair of steering parameters in the behaviour record and every other
 * clip the defaults; clip 12 throws up a particle at a random spot under the
 * enemy from frame 48 on and sets unk70 to 0.96, where the other clips take
 * unk70 from the behaviour record; and clip 5 shakes the screen around the
 * player between frames 83 and 90 unless a shake is already running.
 *
 * The two arms of the steering if/else store the same two members in opposite
 * orders (0x8 then 0xC, 0xC then 0x8); that is the ROM's order in each. */
```

## include/nmeai.h: struct NmeAi

```
/* An enemy's own state: the 0x1E4 bytes behind the actor in each 0x300-byte
 * enemy record. That it is a struct of its own at +0xE4 is the ROM's, three
 * ways:
 *  - nmeUpdateOpec keeps o + 0xE4 in a register ($s2) and stores unk194
 *    through it (sh 0x194($s2)); nmeUpdateLionfish and nmeCheckConditionals read one
 *    member both ways (0x25C($s0) and 0x178($s1)); nmeCharge holds
 *    o + 0xE4 in $s3 and reads +0x178, +0x17C and +0x188 off it;
 *  - nmeUpdateBabySpk forms &gNmes[i].ai.normal as (gNmes + i*0x300)
 *    + 0x130 (addu / addiu at 0x801A23BC): fold leaves the two constants of
 *    a doubly nested member apart, where a direct member of the record
 *    gives (sym + 0x130) + i*0x300 (443/445);
 *  - the stream's NMEADDNORMAL / NMEADDCONDITIONAL / NMEADDATTACK handlers
 *    base everything on &record.ai (offsets 0x4C..0x16A off 0x802994CC), and
 *    freeLevel2 forms &gNmes[0].ai and reaches the three tables off
 *    it (0x8011D148..0x8011D150).
 * Those three words are in the ROM, and are where the three tables' names
 * come from. Each member's offset in the whole record is in brackets, since
 * that is what a `0x25C($s0)` in the ROM shows.
 *
 * `instr` is the current instruction, copied by value out of the running
 * program (nmeSetStep). Three programs follow as tables of pointers to
 * allocated instructions, with their fill counts as three adjacent s16;
 * `program` points at whichever table is running, `step` is the live step in
 * it, `stepTime` a per-step frame counter. Five files had a view (NmeAi in four,
 * NmeCfg in nmeai.c). */
```

## include/nmeai.h: struct Instr

```
/* One instruction of an enemy's program, 0x48 bytes, allocated under the
 * name "Instruct" and filled from the level stream by NMEInitInstruction, which
 * is what gives the extents of the members (it reads +0x04 as 4 or 12 bytes
 * by opcode, +0x10 as 12, +0x1C, +0x28, +0x30 and +0x3C as 4 and +0x2C as
 * 2). An enemy's current one sits at +0xE4 of its record: nmeFollowPlayer and
 * its three siblings hold o + 0xE4 in a register (`addiu $s2,$s1,0xE4`) and
 * read +4/+8/+0xC, +0x1C and +0x28 off it.
 * nmeai.c interprets them and has the evidence for the two unions:
 *  - +0x04 is a vector for the opcodes that move (nmeExecInstruction hands its
 *    address to the Vec3f functions, e.g. vec3AddScaled at 0x80197AE0, and
 *    nmeUpdateLionfish reads +0x08 and +0x0C as floats), one integer for others
 *    (lw 0x4, tested, added to, taken modulo; lbu 0x7 for its low byte), and
 *    for one kind a whole Box, +0x04..+0x1B: nmePickWanderPoint (nme.c)
 *    copies those 24 bytes out as one aggregate and uses them as a base
 *    point and a per-axis random range;
 *  - +0x1C goes to nmeMoveTo and nmeMoveToXZ as their float argument
 *    (lw into $a2, and both callees open with mtc1 $a2) and is an integer in
 *    opcodes 7, 10, 16 and 23 (compared with an s16, andi 0x4000, lbu 0x1F).
 * Four files had it. Two of them had a `Vec3f unk10` behind a 12-byte union
 * at +4; it is unk04.box.size here (one use, NMEInitInstruction reading twelve
 * bytes of the stream into it: addiu 0x10 at 0x80197434). */
```
