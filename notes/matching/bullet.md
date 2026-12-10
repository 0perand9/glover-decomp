# Matching notes: src/game/bullet.c
The measurements and history that used to stand in the source's comments, moved here verbatim by the 2026-12-10 refactor (feat/clean-enemies). Each section is headed by the definition the comment stood above; the source keeps a one-line pointer where the construct needs one.

## The file header (before the refactor)

```
/*
 * bullet.c -- vram 0x801A8E30-0x801AE510, 43 functions, 22240 bytes.
 *
 * Object 9 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 45, ROM 0xC200..0xC568
 * (vram 0x8010B200..0x8010B568; the eight bytes up to the next run's pair
 * are linker fill, a subsegment of their own in glover.yaml).
 * notes/TU_MAP.md's stamp oracle says a file's literals begin at its
 * "$Revision:" pair + 0x24, and 0x8010B224 is referenced by bulletFire --
 * the first rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801A8E30.  FILL -- " . `.ida" at 0x801A8E28.
 *
 * UPPER SEAM 0x801AE510.  FILL -- 8 bytes at 0x801AE508, the words 00000800 00000700. The second
  is "sll $zero, $zero, 28", which writes $zero with a nonzero shift
  amount; cc1 does not emit that. No jr $ra in the pair.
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
 * RODATA IS NOW OWNED.  Run 45 is declared as a ".rodata, bullet.c"
 * subsegment in glover.yaml, so this object emits its own pool and a function
 * here writes its floating constants as ORDINARY C LITERALS -- 40.0f, 10.0 --
 * which fixup_asm appends to the function's pool in first-use order with no
 * alignment, exactly as the period assembler did.  Never as an extern and
 * never as a const global: that makes the constant a MEM instead of a
 * CONST_DOUBLE and moves it to a different callee-saved FP register.
 *
 * The functions decompiled before the carve used to name their pooled f32s
 * as externs (D_8010B38C, D_8010B3A8, D_8010B544), each with a standalone
 * pragma to keep its bytes in the run.  They now write the literal -- 1600.0f
 * in bulletCannonEnd, -8.0f in bulletBoulderUpdate, 5.0f in func_801AE2E8 -- and the
 * pool entry falls at the same address by itself.
 *
 * WHAT THE CARVE FIXED, corrected from the pre-carve note in this header.
 * That note said a pooled double "cannot be referenced at all: every one of
 * them sits at an address 4 mod 8 ... 113 distinct pooled doubles and NOT ONE
 * has a label at its own address".  The 113 is right and the conclusion was
 * right, but the diagnosis was half wrong.  Measured over both objects:
 *
 *   - 113 distinct doubles are loaded, each by the lwc1 pair GNU as expands
 *     l.d into on MIPS I (odd register from base+0, even from base+4);
 *   - 57 are 8-aligned, spimdisasm types them correctly, and they DO carry a
 *     label at their own address -- the ROM spells those %lo(D_X) /
 *     %lo(D_X + 0x4), one symbol, and an extern could have named them;
 *   - 56 are 4 mod 8, and only those are unnameable.  From the pair
 *     %lo(X+4) / %lo(X+8) spimdisasm types the 8-aligned word at X as an f64,
 *     swallowing the real double's high word, so nothing lands on the
 *     double's own address.  16 of the still-pragma'd functions load one.
 *
 * The 4-mod-8 alignment is still MATCHING_GUIDE.md's tell that the period
 * ASSEMBLER pooled the value from a plain source literal; so is the complete
 * absence of deduplication: the double 0.5 appears FIVE times in runs 45 and
 * 46 (0x8010B548, 0x8010B558, 0x8010B754, 0x8010B854, 0x8010BA1C), and 77 of
 * the 201 distinct words in the two runs occur more than once.
 * notes/MAIN1F_CARVE.md has the mechanism and the traps.
 */
```

## /* The registry water.c owns; bulletWaterUpdate wa

```
/* THE TWO RECORD TYPES IN THIS OBJECT, and why there are two.
 *
 * Every function between bulletBoltEnd and bulletStingUpdate is reached only
 * through a table of 0xC0-byte per-kind records in .data around 0x801F1168 --
 * none of them is the target of a `jal` anywhere in the ROM.  Slot 0 of that
 * record (offset +0) and slot 1 (offset +4) hold two different handlers, and
 * they do NOT take the same argument type:
 *
 *   slot 0   bulletSnowballEnd rec+0, bulletBoulderEnd rec+1, bulletPre1toothEnd rec+2,
 *            bulletFireballEnd rec+5, bulletCannonEnd rec+6, bulletGball25End rec+7,
 *            bulletMissileEnd rec+8, bulletBoltEnd rec+9, bulletSpiderbombEnd rec+10,
 *            bulletSoundEnd rec-9, bulletKlospieEnd rec-2, bulletRingEnd rec-5,
 *            bulletPuffEnd rec-16/-10/-4, bulletStingEnd rec-8
 *   slot 1   bulletSnowballUpdate rec+0, bulletBoulderUpdate rec+1, bulletGball22Update rec+4,
 *            bulletFireballUpdate rec+5, bulletGball25Update rec+7, bulletMissileUpdate rec+8,
 *            bulletBoltUpdate rec+9, bulletSpiderbombUpdate rec+10, bulletBombUpdate rec-3,
 *            bulletWaterUpdate rec-5, bulletBubble1Update rec-6, bulletBubble2Update rec-7,
 *            bulletStingUpdate rec-8
 *
 * The two slots' handlers disagree about where the position vector is by
 * exactly 8 bytes.  bulletCannonEnd (slot 0) hands arg0+0x34 to sfxPlayAt,
 * which passes it straight to vec3DistSq; vec3DistSq reads +0x0, +0x4
 * and +0x8 off both its arguments, so that IS a Vec3f.  bulletGball25Update (slot 1)
 * hands arg0+0x3C to the same two functions.  Both cannot be the Vec3f of one
 * struct -- and 8 is the size of the list links, which bulletLink puts at
 * +0x00/+0x04 of the record it links into gBullets, whose kind byte
 * bulletGball25Update also reads at +0x161.
 *
 * So: the list node is a Bullet (include/bullet.h), the record starting 8
 * bytes in is its Actor, slot 0 takes an Actor * and slot 1 takes a Bullet *.
 * (This file called them Obj and Body before the node's allocation was read:
 * bulletNew asks for 0x184 bytes as "Bullet" and constructs an actor at
 * +8.)  Everything else falls out and cross-checks: node+0x2C (bulletGball25Update,
 * bulletWaterUpdate) is the actor's +0x24; node+0x40 (bulletWaterUpdate) is the
 * actor's +0x38, the y of the position; node+0x60/+0x68 (bulletMissileUpdate) are
 * the actor's +0x58/+0x60, the x and z of one 12-byte vector; node+0xDC
 * (bulletGball25Update) is the actor's +0xD4.
 *
 * The codegen cannot distinguish Actor * from Bullet * on its own -- both are
 * pointers and the offsets just shift -- so this is recovered from the table
 * and from vec3DistSq's own body, not from a score. */
```

## gBulletSprites

```
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F0280,
 * 0x801F1A88), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout.
 *
 * The bullets' sprite descriptions, which the kinds' KindSpr point at.
 * Eleven: 0x801F0330, the kinds, follows directly. Each names one of the
 * particle textures through a cast (the record's address is what the ROM
 * holds; its head is a WidgetSub). src/game/nme.c reaches [4] and
 * src/game/levelcode.c [10] under names of their own
 * (linker_scripts/hardcoded_syms.txt). */
```

## gBulletKinds

```
/* The thirty bullet kinds (see BulletKind above). unk00 is the model's file name
 * where the kind has one (unk10, its skeleton, is loaded from it at run
 * time); bulletBoltUpdate takes no argument and sits in an on-hit slot, so it is
 * converted to the slot's type. Record 29's first sprite is the particle
 * kinds' entry 22 (src/game/particle.c's table): the one pointer here out of
 * this object, a raw word in the old blob. This file's own code reaches five
 * members as free-standing names (D_801F0DA0 is [13].unkB0, D_801F0F0C
 * [15].unk9C, D_801F1760 [26].unkB0, D_801F18CE [28].unk9E, D_801F1998
 * [29].unkA8); they are offsets in linker_scripts/hardcoded_syms.txt. */
```

## D_801F1A4C

```
/* Tuning words, each read by one function: bulletSetup (1A4C),
 * bulletStingEnd (1A50, 1A54), bulletSpiderbombUpdate (1A58..1A60), bulletBombUpdate
 * (1A64..1A74; src/game/game.c and src/game/nme.c read 1A6C too,
 * and include/bullet.h declares it), bulletWaterUpdate (1A78), bulletBubble1Update
 * (1A7C), bulletBubble2Update (1A80, 1A84). */
```

## bulletLink

```
/* Appends ahead of the tail and then bumps one of two per-kind tallies. The
 * two equality tests per arm are both evaluated -- cc1's simple_operand_p
 * turns the "||" into a non-short-circuit TRUTH_OR, which is where the pair of
 * xori/sltiu/or comes from.
 *
 * Declared non-static __inline because bulletMissileEnd has this whole body
 * open-coded, link stores and both tallies, and the out-of-line copy still has
 * to exist at 0x801A8E54 for the rest of the game to call.  Same construct and
 * same reason as lightFree in src/game/light.c. */
```

## #ident "$Revision: 1.17 $"

```
/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 45, ROM
 * 0xC200..0xC570): the unreferenced 0x24-byte "$Revision:" pair every source
 * file in this ROM emits, written as the two `#ident` lines it came from.
 * cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata:
 * within an owned block the order of the units in this .c IS the order of
 * the bytes. Until this was done the pair was a GLOBAL_ASM pragma for
 * D_8010B200. */
```

## bulletFree

```
/* Unlinks a node from the gBullets registry: the exact inverse of the inline
 * append bulletLink above, built from the same two-tally kind test.  The
 * leading "n->prev != NULL" guard is the ROM's `lw $v0,0($a0); beqz` -- a node
 * already unlinked has prev cleared (this function clears it at the end), so
 * the guard skips the whole body for one.
 *
 * Why the byte-correct spelling:
 *   - The kind decrements are character-for-character the same construct as
 *     bulletLink's increments: cc1's simple_operand_p turns the "||" into a
 *     non-short-circuit TRUTH_OR, so both equality tests are evaluated and the
 *     second xori rides in the delay slot of the first arm's branch.
 *   - gBullets.count-- is a struct member read-modify-write, so cc1
 *     materialises the address once (`la $a0,%lo(D_8029F394)`) and does lw/sw
 *     off it -- the "two or more refs to one member address" row of the
 *     addressing table.  A bare scalar would emit lui/%hi twice.
 *   - The loop bound gBulletKinds[n->kind].count is re-read every iteration
 *     (the ROM reloads n, re-reads kind, recomputes the kind*0xC0 index and
 *     the lh each pass), which is a `for (i=0; i<...count; i++)` with the count
 *     expression in the condition, not hoisted.
 *   - jfree takes &n, which is what forces the parameter to the stack
 *     slot at 0x28($sp) -- the `sw $a0,0x28($sp)` in the opening beqz's delay
 *     slot and every later `lw ...,0x28($sp)` reload.
 *   - n->prev = NULL is the `sw $zero,0x0($v0)` reorg pulls into the final
 *     jal's delay slot. */
```

## bulletFire

```
/* Fires bullets of one kind from src and returns the last one made.  A kind
 * carries up to four muzzles: unk28[] the velocities, unk58[] the offsets,
 * unk92 how many.  An enemy (an actor whose unkD4->unk02 names one) fires
 * all of them at once in mode 2 (ai.unk1A4), otherwise the one ai.unk1A5
 * counts, which mode 1 steps round the kind's unk92; anything else fires the
 * first, or every one when the kind is 1.  The second flag word, unkB4, says
 * how velocity and position are made: 2 turns the velocity by the actor's
 * heading, 1 by its orientation, 4 scatters it, 8 adds the actor's own; 0x40
 * puts the bullet on one of the actor's collision spheres (the offset's x is
 * the sphere's number) instead of scaling the offset by the actor's size.
 * arg2 puts the muzzle flash, bulletFlash, on the first bullet.  The append
 * at the end is bulletLink inlined.
 *
 * What the ROM decided:
 *  - `cur` is read ahead of the mode test: lbu 0x289 at 0x801A90E4 stands in
 *    front of lbu 0x288 and the branch on it, and the value is extended
 *    there too (andi, in the branch's slot).  With `first = ...unk1A5` in
 *    the else arm the load is behind the branch (370 of 405, LCS).
 *  - the count in the first block is gBulletKinds[kind].shots and not
 *    k->unk92: the ROM indexes the symbol by kind * 0xC0 (0x801A9100,
 *    0x801A9154), and where kind is known to be 1 cse folds the whole
 *    address to 0x801F0482 (k->unk92: 364 of 405, LCS).
 *  - `first = 0;` is written in both arms of the last else-if.  One
 *    statement ahead of an if/else on the count leaves a one-insn arm, and
 *    jump.c then loads the 1 ahead of the test and drops the else
 *    (jump.c:699; 382 of 405, LCS); the ROM keeps both arms and has the
 *    zero in the test's delay slot, which is reorg merging the two copies.
 *  - the sphere is `(unk058 + n)->unk00`: the ROM adds the base to the scaled
 *    index (addu $v0,$v0,$a0 at 0x801A9360); `unk058[n].unk00` adds them the
 *    other way round and takes other registers (399/405).
 *  - bulletFindTarget is handed the actor's position as a second argument
 *    (addiu $a1,$s1,0x34 at 0x801A951C), as it is by bulletUpdateAll; it does
 *    not read it. */
```

## bulletSetup

```
/* Dresses a new bullet.  A kind with no sprites (count 0) is a model: it
 * gets the kind's skeleton and whatever its kind needs -- size and
 * orientation from the actor that fired it (src), a spin (unkAC), a
 * behaviour record, a sound -- and the two flags 0x14000.  A kind with
 * sprites gets each one bound to the kind's animation and colour, centred on
 * its picture, placed on the bullet and chained behind the one before.
 * BulletKind 0x1A also throws three kind-4 bullets of its own, which is the one
 * place this calls itself.
 *
 * The case order is the ROM's block order, which is the source's (0x1A
 * first, 0x15 last); 0x19 falls into 0x16, 0x1C into 0xF and 0x12 into 0x13,
 * each of which then asks which of the two it is.
 *
 * What the ROM decided:
 *  - where one float goes to several members, the stores are separate
 *    statements when the ROM stores x, y, z and reloads the base in between
 *    (cases 0x17, 0x13, 0x15, 0xB's unkD0), and a chain when it stores in
 *    reverse through one base: `unk0C = unk08 = 1000.0f` (0x801A9C94).
 *  - case 0x16's scale goes through `s`: one computation, three stores in
 *    x, y, z order.
 *  - cases 0x17 and 0x13 end in the same four statements, written in both;
 *    jump2 merges them from the quaternion copy on (0x801AA318), which is
 *    why 0.43f is in the pool once and 14.0f twice.  Likewise the last
 *    store of cases 0xF and 0x15 (0x801AA3D4).
 *  - case 0x1B sets unkD0->unk1C twice, either side of the spin.
 *  - arg2 is only read by case 0xE (0x801A9EE8), which turns the bullet
 *    half round when it is 0. */
```

## bulletBoltEnd

```
/* THE FIRST FUNCTION HERE TO USE THE OWNED RODATA RUN, and the proof that the
 * carve works.  Its four literals are written as ordinary C -- 40.0f, the
 * DOUBLE 10.0, 6.0f, 1.0f -- and fixup_asm appends them to this function's
 * pool ahead of its .ent in first-use order with no alignment, which is what
 * the period assembler did: they land at 0x8010B378, 0x8010B37C, 0x8010B384
 * and 0x8010B388, so the 10.0 sits at 4 mod 8 exactly as the ROM has it.  Not
 * one of them could be an extern -- the 10.0 has no symbol at its own address
 * for the same reason 55 other doubles in these two runs do not.
 *
 * Two recoveries in the shape.  The offset is (f32)rand / 10.0 and NOT
 * rand / 10.0: the ROM converts int -> float -> double (mtc1, cvt.s.w,
 * cvt.d.s) before the div.d, where a direct int/double would be one cvt.d.w.
 * And the members are stored x, z, y: the 40.0f store is the one reorg pulls
 * into the jal's delay slot, which it can only do if that store is the last
 * instruction of the block, so y was assigned last in the source. */
```

## bulletMissileEnd

```
/* Spawns two of kind 4 at the caller's position and links each in.  This is
 * the function that CONFIRMS the Actor/Bullet split independently of the
 * vtable: it copies arg0+0x34/0x38/0x3C into ret+0x3C/0x40/0x44, i.e. an
 * actor's position into a bullet's, and the 8-byte shift is visible in one
 * instruction stream.  The three velocity stores at ret+0x60/0x64/0x68
 * likewise show the velocity to be a 12-byte vector. */
```

## bulletSnowballEnd

```
/* blk is a real local: the ROM keeps &D_80290300 in one register and reaches
 * flags, +0xC and +0x30 off it. Spelling the three references straight off the
 * symbol folds each %lo back into its own instruction and comes out one word
 * long, because combine only declines the fold when a single pseudo has more
 * than one use -- and three references to three different members are three
 * pseudos with one use each. */
```

## bulletStingEnd

```
/* Spawns a burst of six randomised effects at this body's position, then fires
 * off a fixed sequence of follow-up effects/sounds.
 *
 * Pooled-constant note: every float here is written as a literal, never as an
 * extern.  The .text match depends on it -- the SN compiler loads a literal and
 * a named `extern const f32` into different FP registers, so naming these would
 * desync the whole function.  fixup_asm emits them into .late_rodata, and they
 * land at D_8010B390 (the double 10.0), D_8010B398 (4.0f), D_8010B39C (10.0f),
 * D_8010B3A0 (25.0f) and D_8010B3A4 (0.2f) -- exactly the run addresses the old
 * bulletStingEnd.s carried.  The emission order is first-reference order, which
 * is why the division's double 10.0 must be computed *before* the 4.0f/10.0f
 * vector init below (see the `t` temp): referencing 10.0(double) first puts it
 * at the front of the pool, matching the original layout [double][4.0][10.0].
 * That same reordering is what lets the compiler rotate the loop and emit the
 * `bnel` branch-likely back-edge the original uses. */
```

## bulletBoulderUpdate

```
/* Two block-scoped locals, not one function-scoped one: a single `s32` spanning
 * both arms is a global-alloc quantity, local-alloc's combine_regs never fires,
 * and the else arm loses the ROM's in-place `addiu $v1,$v1,-0xA` (35/37).
 *
 * `if (v < 0) { v = 0; }` is what produces the branchless nor/sra/and; six
 * spellings were measured and the ternaries that reach the same three
 * instructions are indistinguishable from it, while `(v < 0) ? 0 : v` gives a
 * branch and two stores and `if (v <= 0)` gives slt/subu/and. */
```

## bulletFireballUpdate

```
/* Slot-1 handler of kind 5: on every other frame (gModeFrames is the frame
 * counter bulletBubble1Update also reads) it drops a kind-6 bullet at its own
 * position, falling with a random sideways drift, and makes the sound 0xC6
 * while it rests on something.
 *
 * The append is bulletLink inlined, as in bulletMissileEnd. The tail is the
 * three-deep test bulletBoulderUpdate and bulletSnowballUpdate end with, minus their
 * velocity test, and it has to be spelled their way: `if (...) return 1;
 * return 0;`. jump.c (2.7.2, line 699) turns `if (tests) x = 1; else x = 0;` into
 * `x = 0; if (tests) x = 1;` only when the then-arm is a single insn, which
 * puts the ROM's `addu $v0,$zero,$zero` ahead of the first test (reorg then
 * takes it for that branch's delay slot) and so keeps the tests' temporaries
 * out of $v0. Written `return o->act.unkD8->unk189 == 0;` behind two early
 * returns the 0 is loaded once per early return: same length, 102/108. */
```

## bulletGball25Update

```
/* The reach is squared INLINE rather than through a local. A local holding
 * "self radius + n radius" is live across the vec3DistSq call, so it takes
 * a callee-saved $f20 and the function grows the two swc1/lwc1 that save it:
 * 9/69 flat, 60/69 LCS. Written out (or through an SQ() macro, which expands
 * to the same thing) the sum is computed after the call in $f2, where the ROM
 * has it.
 *
 * `c->unk00--` and not `c->unk00 = c->unk00 - 1`. The two differ only in
 * where the decrement is emitted: `= x - 1` makes the result a
 * single-assignment pseudo, sched1's adjust_priority promotes its defining
 * insn to LAUNCH_PRIORITY and plants it immediately before its consumer -- so
 * it comes out AFTER the two call-argument addiu instead of before them, and
 * three words rotate. Same instructions, same registers, 66/69. */
```

## bulletBombUpdate

```
/* RULING NEEDED: the red channel is a variable.  `r`, `g` and `bl` are the
 * colour screenFadeSet is called with, set as a triple in each arm of the
 * inner if; `r` is 0xFF in both.
 *
 * What the ROM shows: $a0 is loaded with 0xFF BEFORE the label the two arms
 * merge at (`addiu $a0,$zero,0xFF` at 0x801ABE4C, in the delay slot of the
 * non-likely bc1f that picks g/bl, live on both arms; nothing else sets $a0
 * before the jal at 0x801ABEEC), and the merged tail sign-extends $a1 and $a2
 * (sll/sra 16 at 0x801ABEC8..D4), so g and bl are s16 variables converted at
 * ONE call.  A literal argument of that one call is loaded where the call is
 * expanded, behind the label, and no pass moves it up (the label has two
 * predecessors, so it starts a block for cse and sched alike, and reorg's
 * thread for the bc1f ends at it).  The 0xFF ahead of the merge is therefore
 * a pseudo live across it: a variable.
 *
 * What the ROM does not show: where it was assigned.  Two spellings are
 * 367/367 -- this one, the whole triple at the head of BOTH arms (reorg
 * fills the slot from the else arm and try_merge_delay_insns deletes the
 * then-arm's copy), and a single `r = 0xFF;` ahead of the inner if.  This is
 * the one that holds no literal pre-loaded ahead of a branch.  Measured
 * against (words of 367): literal 0xFF at the one call with g and bl
 * variables 336; the call written in each arm 331 (LCS), with or without
 * locals; one call with g and bl as two ?: on the test 337 (LCS).  The three
 * are s16: as s32, $a0 gets a sign-extension the ROM does not have (336).
 * Revisited 2026-12-09: this is the argument of the ruling on landOpScenery's
 * `alpha` (a constant in one register across a merge can only be one pseudo,
 * so a variable), with the alternative mechanism excluded by the 336 row; the
 * triple in each arm is the spelling of the two that keeps r, g and bl alike.
 * Demonstrated, for a ruling (notes/BLANKET_REVISIT.md).
 *
 * screenFadeSet's first three parameters are s16 (screen.c): this is
 * the one caller in the ROM that passes them variables, and it sign-extends
 * them where a u8 parameter would be masked with `andi 0xFF`.
 *
 * Other recoveries, all measured:
 *  - `if (gGameState[0].level != 40) { ...both pushes... }` and NOT an early
 *    `return 0`: with the early return, cse's extended block after the MAX
 *    join is fresh, so the player's unk70 / unk34.y accesses come out as
 *    absolute addresses (lui pairs) where the ROM has 0x3C($s0)/0x4($s0) off
 *    &gPlayerActor.pos (276/367 -> 367/367);
 *  - the clamp is MAX(5.0f, y): the ROM stores unconditionally after a bc1tl
 *    that picks 5.0f (an `if` gives a conditional store);
 *  - unkBC.x += D_801F1A64 * 2 / ... : fold turns *2 into the add.s
 *    $f2,$f2,$f2 at 0x801ABF24;
 *  - unk0C's clamp is `x < 0.6 ? 0.6 : x` in double: the compare is against
 *    the double 0.6 and fold pushes the float conversion into the arms, which
 *    is where the single 0.6f at 0x8010B458 comes from. */
```

## bulletBubble2Update

```
/* Slot-1 handler of record -7: a drifting sphere bigger than Glover
 * (gPlayerActor), which takes him in.  Bit 0 of gPlayer.unk55C says one of
 * them holds him.  While that is set the sphere just rises on
 * sineWave's wave, wanders and speeds up like bulletBubble1Update's;
 * otherwise it homes on him (unk164).  Above y = 320 it is done (returns 1).
 * Then, if it is the bigger of the two and nothing holds him yet:
 *  - his centre well inside it (closer than its radius less half his): it
 *    takes him -- sets the bit, mixes the two velocities (vecXZCombine),
 *    pushes him out to its own surface (actorConfineToSphere) and, once he rests on
 *    something, hands him its own rise.  In his state 0x13 with
 *    gPlayer.stateFrames == 1 he knocks it down instead and costs it one of its
 *    unkD4->unk00; at none it is marked (unk24 = 1).
 *  - the two merely touching: they are drawn together, the sphere at 1.5
 *    along the line to him plus his velocity, he stopped dead on that line
 *    in state 0x12 and nudged along it otherwise; a ball he is holding is
 *    let go (playerSetState(9)).
 *
 * The radius test is `b > his`: the ROM loads the bullet's first
 * (0x801AC74C) and compares the other way round. */
```

## bulletUpdateAll

```
/* The bullets' frame: for every bullet, its sound, its kind's slot-1 handler
 * (a non-zero return starts its end), the boxes of water.c's registry
 * it is inside (flag 0x200000, waterTestActor), its fuse (unk24 counts down
 * to the slot-0 handler, the kind's end effect unk91 and removal), its move
 * (actorUpdate), what it touches -- the actor actorUpdate left in
 * unk2C, gPlayerActor or gBall by flags -- its sprites, its trail (the
 * kind's unk90, tinted by unk162) and finally the steering towards unk164.
 *
 * The steering: `d` is the way to the target, which for kind 0x1D is a bare
 * position (bulletFindTarget stores one there).  Inside the two radii the
 * bullet hits (bulletHit).  Kinds flagged 0x20 are simply pushed along
 * `d`.  The rest turn their heading towards the target's by at most the
 * kind's unk8C a frame (times the bullet's age under flag 0x10), keep their
 * horizontal speed plus the kind's unk88, and climb or dive by unk88 a frame
 * according to whether the height they would still gain or lose while
 * braking at that rate, (a + |vy|) * vy / 2a, falls short of the target's.
 *
 * What the ROM decided:
 *  - the three removals and the two hits are written out where they happen;
 *    jump2 merges them (0x801AD194, 0x801AD440).
 *  - `if (kind == 0x1A) ... else if (kind == 0x1B) ...` with the same body
 *    twice: one `||` of the two is folded into a range test, as the ROM has
 *    for the same shape in bulletBubble2Update (593 of 602, LCS); here it tests
 *    26, then 27, and jump2 merges the bodies.
 *  - the turn is clamped with MIN inside the one argument: fold spreads the
 *    subtraction over the ?:, so each arm computes its angle straight into
 *    $f12 and there are two calls for jump2 to merge, not four.  It is also
 *    what keeps the loop at 576 insns for loop.c: at 582, the four-call
 *    spelling, &gBall.pos is no longer worth a register (measured:
 *    moved at 577, not at 581), and the ROM has it in $s5.
 *  - `stop` is the product in one statement: fold spreads `* vy` over the
 *    ?: of ABS as well, saving vy once ahead of the test, and jump2 merges
 *    the two multiplies behind the arms.  A local for vy, or the sum in a
 *    statement of its own, loads or orders them differently.
 *  - `t` is one variable for sqrtf's argument and for the kind's unk88 at
 *    the end: the second lives in $f12 (0x801AD66C), the register the first
 *    is tied to by sqrtf's out-of-line call, where a temporary of its own
 *    would take $f4.  Likewise `turn` is reused for the climb: it is in $f22
 *    both times, and a variable of its own takes $f2.
 *  - d is set x, z, y for kind 2, as bulletBoltEnd sets its vector: the ROM
 *    stores z ahead of y and has x in the call's delay slot.  z, x, y and
 *    z, y, x give the same bytes; the four orders and chains with y ahead
 *    of z do not (600/602).
 *  - func_801AE2E8 is handed the bullet's unk163 as a fourth argument
 *    (lb $a3 at 0x801AD2F8), as every caller in the ROM hands it one; it
 *    does not read it. */
```

## bulletHit

```
/* A bullet hitting t.  The footprint's unk8A is computed AFTER the unk0C,
 * unk38 and unk30 stores: each is a store through a varying struct address,
 * which makes cse forget the 150 just stored to unk2F, so the ROM re-reads it
 * (sb/lbu 0x2F at 0x801AD858) instead of folding the division to 18.
 * sEffectTime is an s32 (gloverAddEffectTime reads it with lw); passing it to
 * nmeAddEffectTime's s16 parameter is what narrows the load to `lh` of its low
 * half, 0x801F19B6.  nmeAddEffectTime sign-extends that argument itself. */
```

## nmeAddEffectTime

```
/* A hit of kind idx on the enemy whose actor is t: adds delta to that enemy's
 * tally and acts on it.  BulletKind 0 stops its two sounds.  BulletKind 2 copies the
 * unk48 of the actor's behaviour record into the unk1C of one of its
 * collision spheres (the first for actor kinds 0x21 and 0x26; the last in
 * level 0x17) and clears the tally
 * -- except that in level 0x17 an actor that is not kind 0x28 stands for
 * enemy 0: it gets the copy only once enemies 1 and 2 have a zero tally, and
 * until then its own tally is pinned at 50.
 *
 * 0x8029999C, which the ROM forms once and keeps in $a1, is
 * &gNmes[0].ai.effectTime; the loop's 0x802999B0 is &gNmes[0].sfx,
 * which cse derives from it (`addiu $s3,$a1,0x14`).  The loop is
 * nmeEffectEnd's, member for member.
 *
 * The clearing store is written in both arms that reach it, and with [idx],
 * not [2].  The ROM's `addu $v0,$v0,$a1 / sh $zero,0x4($v0)` reuses the base
 * register of the += at the top, which cse can only do along a path it
 * follows from there: one shared statement behind the if/else sits after a
 * label with two predecessors, starts a new cse block and forms its address
 * afresh (122/129).  Along that path cse also knows idx == 2 from the
 * switch's own `bne`, so the index folds to the displacement 4.  The store
 * of 50 has the same spelling and comes out with the full index arithmetic
 * (`sll 16 / sra 15`) because its block is entered from two tests.  jump2
 * then merges the two identical tails.
 *
 * `case 1: break;` is the middle node of the three-node tree the ROM tests
 * (`beq 1`, `slti 2`, then 2 and 0), as in nmeEffectEnd below -- here all
 * three values are the ROM's. */
```

## nmeEffectEnd

```
/* THE THIRD CASE LABEL IS RECOVERED; ITS VALUE IS NOT.  gcc 2.7's
 * balance_case_nodes only splits a case list when it holds MORE than two nodes
 * (stmt.c, `if (i > 2)`), so a switch with just `case 0` and `case 1` emits a
 * linear tree -- `beq x,0` then `beq x,1` -- and cannot produce the ROM's
 * `beq x,1`, then a `x > 1` bound test, then `bne x,0` falling into case 0.
 * That shape needs three nodes with 1 as the middle one, and the third node's
 * body must be EMPTY, because the emitted code has no third body and the
 * third equality test has collapsed into the default.  Both of those are
 * facts about the source.
 *
 * What the codegen cannot tell you is the third label's VALUE: the root's
 * high bound is 1 for any v > 1, so the bound test is `slti x,2` either way
 * and the case's own test is deleted because its label is the default's.
 * Measured: `case 2` and `case 5` both give 78/78.  2 is the smallest
 * consistent choice, not a recovered constant.
 *
 * The five field references are written out rather than going through a
 * `SfxSlot *` local, and that is an instruction-count argument: the ROM gives each
 * field its own lui/addu/load off a shared index register, which is what five
 * references to five DIFFERENT members produce (five pseudos with one use
 * each, so combine folds every %lo back into its own instruction).  A single
 * `SfxSlot *s = &...sfx[i]` is one pseudo with five uses, no fold, one base
 * register -- nine words shorter than the ROM. */
```

## func_801AE2E8

```
/* A particle of kind arg0 with a short life, sunk by 5.  arg3 is not read,
 * and it is a parameter all the same: all four callers in the ROM load $a3
 * for it (bulletUpdateAll here, lb at 0x801AD2F8; playerCompanionsUpdate twice and
 * ballUpdate with `addiu $a3,$a3,-0x3E8` ahead of the jal).  s32 is the
 * type playerCompanionsUpdate's calls were measured with: player.c is
 * byte-identical with this prototype in scope and with the unprototyped
 * declaration it kept while this one had three parameters. */
```

## include/bullet.h: extern BulletList gBullets

```
/* The list of bullets (BulletList, include/bullet.h). 0x8029F394 is its
 * count, a member and not a scalar of its own, in two files' code: in
 * bullet.c (see the type), and in levplat.c's func_8011AB30,
 * where as a non-struct scalar its load floats above the three stores into
 * cam->unk0B4 and reorg then takes the third into the `beqz` delay slot,
 * where the ROM has a nop. Five files. */
```

## include/bullet.h: struct Blk

```
/* The block whose base address bulletSnowballEnd keeps in one register.  Its
 * extent, 0x80290300..0x802903B3, is established in src/game/ball.c:
 * bulletSnowballEnd reaches +0xC and +0x30 off 0x80290300 and func_801B13CC
 * reaches the same two addresses as -0xA4 and -0x80 off 0x802903B0.  +0xC is
 * a Vec3f: bulletCannonEnd hands it to vec3DistSq. Two files had it
 * (bullet.c, ball.c); the second also names +0xA4 and +0xAC,
 * and is where struct Mode is completed. */
```

## include/bullet.h: struct Bullet

```
/* A bullet: 0x184 bytes, and both the size and the name are the ROM's.
 * bulletNew (bullet.c) makes one with
 * jalloc(0x184, 1, "Bullet") (`addiu $a0,$zero,0x184` at 0x801AA61C,
 * the string at 0x8010B364) and hands the address 8 bytes in to
 * actorAllocParts, which sets up an Actor (`addiu $a0,$s0,0x8` at 0x801AA634).
 * So: two links, an actor, and behind the actor two sprites, which
 * bulletFree walks as an array (`addiu $s1,$s1,0x38` off +0xEC, a count
 * per kind) and takes out of the sprite list with sprUnlink; the two end
 * at +0x15C, where the next member begins.
 * The links belong to the list at 0x8029F210 (BulletList below);
 * bulletLink puts a bullet in and bulletFree takes it out.
 * Views before this: Obj and Body (the record 8 bytes in) in bullet.c,
 * NodeM in three files, Chunk in two, Effect, Wrap, Unk8029020C.
 * CHOICE of names: `prev` at +0 and `next` at +4 are four files'. The ROM
 * does not say which way is forward: bulletLink puts a new bullet beside
 * the sentinel's +0 neighbour, and draw.c walks the list through +0.
 * `act` as in Plat and Pcl (one file each had act, actor and body); `sub` is
 * three files'. */
```

## include/bullet.h: struct BulletKind

```
/* The per-kind bullet record, 0xC0 bytes, at 0x801F0330: bulletNew
 * indexes it from that base (sll 1 / addu / sll 6, addiu %lo(gBulletKinds)) and
 * reads members up to +0xB0, and draw.c's loadCommonModels walks the
 * same thirty records from the same base, loading the model named at +0x00
 * into +0x10 while the s16 at +0x14 is 0.  bulletFree reads that s16 as the bullet's sprite
 * count, and bulletMissileUpdate and bulletBubble1Update the f32 at +0x88.
 * bulletFire reads the two tables of four vectors (stride 0xC from +0x28
 * and +0x58, 0x801A91D8..E0), how many of them count (lbu +0x92) and a
 * second flag word at +0xB4. */
```

## include/bullet.h: struct BulletList

```
/* The list of bullets at 0x8029F210. The count is a member, and that is
 * codegen, not analogy (bullet.c): bulletLink increments it, and as
 * a member it matches where a free-standing `extern s32 D_8029F394` does not
 * (33 of 41 instructions: a non-struct scalar's load floats above the four
 * link stores made through the node pointer). */
```
