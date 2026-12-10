# src/game/collide.c: matching notes

The measurements and history that used to stand in comments in
src/game/collide.c (and include/collide.h), moved here verbatim in refactor step 2
(2026-12-10) so the code reads as code. The source keeps a one-line pointer
where a construct needs its evidence; the rulings it rests on are in
HANDOFF.md. Names inside the quoted blocks are as they were when written
(notes/names/physics.tsv maps old to new: argN/spXX were renamed in step 2.3,
func_/D_ names in step 2.4).

## actorCollideActors

```
/* Collides actor a with every actor of the gActors list, sphere against
 * sphere, and resolves each contact.
 *
 * A candidate o has flag 8, a mass (unkD0->unk00), a kind (unk20) and is not
 * a; the pair is dropped if either holds the other (unk2C), and a candidate
 * with a trigger (unkD4->unk0C) is not collided at all -- only Glover and
 * the ball touching sets gPlayer.unk532.  After the bounding test, every
 * sphere i of a (world position and offset from actorPlaceSpheres's tables)
 * meets every sphere j of o, placed the way actorPlaceSpheres places one.  On
 * contact: damage, the touched bits, the fuses of 0x80-flagged actors; in
 * Glover's state 0x12 the enemy he hit (or the one holding the ball) is
 * flagged and may die; unless either sphere is soft (flag 8), the hits Glover
 * takes or deals (playerDamage) and what a kind-2 actor does to the other;
 * then, with `push` set, the exchange of velocity along the contact normal,
 * weighted by the two masses, and the separation of the two.
 *
 * What the ROM decided:
 *  - `candidate` is a variable: the ROM clears $a0, sets it inside the test and
 *    tests it behind (0x80155DF0, 0x80155E2C, 0x80155ED4), and the two
 *    rejections inside jump straight to the next actor, which is `continue`
 *    (with `candidate = 0` there, each branch carries the clear in its delay slot
 *    and the function is longer).
 *  - `push` is a variable holding 1: the ROM tests a register it has just
 *    loaded with 1 (0x801569E8/0x80156A00).  Nothing assigns it again, so
 *    the test cannot fail; cse does not see that across the loops, and the
 *    unallocated pseudo is reloaded as its constant.  A flag someone left
 *    switched on.
 *  - `rsum` is assigned, then added to (lwc1 straight into $f24 at
 *    0x80156198, add.s $f24,$f24,$f0): one expression loads both radii into
 *    temporaries (1184 against 1204 of 1238, LCS; it also takes $f26 and
 *    leaves the 0.0f in $f24).  And it is computed ahead of the difference
 *    vector: behind it, the three stores of d are scheduled ahead of the
 *    radius loads and the temporaries take other registers.
 *  - the separation is rounded away from zero with an if/else on t, each arm
 *    in double: `t = t > 0 ? t + 0.5 : t - 0.5` leaves the conversion back
 *    in both arms (1234/1238), and passed straight as the argument it is
 *    computed behind the first argument.
 *  - the normal is scaled by `1.0f / dist` written three times (one
 *    division, cse); with the quotient in `s`, which the impulse uses
 *    further down, the two share a register the ROM does not share.
 *  - the mirrored blocks (a/o exchanged) are written out twice; the ROM has
 *    both, and jump2 merges their identical ends (0x801565DC, 0x801566EC,
 *    0x801568EC, 0x801569AC). */
```

## polysFromMesh

```
/* Mesh triangles into polys: scale, rotate by rot's matrix, and return the
 * largest corner distance. With finish set, also take each normal, move it to pos
 * and finish it, as platform.c's platBuildPlanes does for a platform. */
```

## polyDropSharedEdges

```
/* Marks the edges of polys[i] that need no test of their own. An edge's
 * length is unk10[18 + edge]; -1.0f there is what polyEdgeDist skips.
 *
 * A triangle with two corners within 0.001 of each other loses all three.
 * Otherwise, for every later triangle whose three corners lie within 0.01 of
 * this one's plane, an edge the two share -- corner k and the corner after it
 * each coinciding with a corner of the other -- is dropped from both. On the
 * other triangle the two corners are l and m, and edge[l + m - 1] is the edge
 * between them: 0+1 is edge 0, 0+2 edge 2, 1+2 edge 1.
 *
 * edge's initialiser is the four bytes at 0x80106F30 (three and cc1's pad),
 * ahead of this function's pool.
 *
 * `next` is a variable, assigned where the ROM computes it. With
 * `(k + 1) % 3` written in the m loop's call, loop.c moves the whole
 * division out of BOTH inner loops, as temporaries; it cannot move the set of
 * a user variable out of the conditional block it sits in (a variable used
 * in another block: scan_loop's REG_USERVAR_P test, loop.c:695), so the ROM's
 * split --
 * k + 1 and the multiply's high word ahead of the l loop, the shift and the
 * rest behind the test -- is the trace of the assignment: 101/219 without.
 *
 * n is an int here: the ROM homes $a0 as a word and compares with sltu, no
 * sign extension. The other triangle is polys[j] throughout, not a pointer:
 * loop.c then eliminates j and tests &polys[j] against &polys[n], rebuilt
 * from the two homed arguments on every pass, which is the ROM's loop end. */
```

## actorCollideWorld

```
/* The actor-against-the-world pass: calls actorCollidePoly for every triangle
 * in reach and resolves what it recorded.
 *
 * ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0d (the pad
 * behind a multiply hoisted out of a `j`).  cc1 ends both arms of the louder
 * of two values in a jump to one label with the multiply in the slot:
 *
 *     cc1                              ROM
 *         bc1fl   $L280                80157CE8  bc1fl  0x80157CFC
 *          neg.s  $f0,$f0              80157CEC   neg.s $f0,$f0
 *         j       $L267                80157CF0  mul.s  $f20,$f0,$f8
 *          mul.s  $f20,$f0,$f8         80157CF4  j      0x80157D14
 *     $L280:                           80157CF8   nop          the emptied slot
 *         j       $L267                80157CFC  nop           <- $L280, the pad
 *          mul.s  $f20,$f0,$f8         80157D00  mul.s  $f20,$f0,$f8
 *                                      80157D04  j      0x80157D14
 *                                      80157D08   nop
 *
 * Without the rule the function is one word short (1422 for 1423).
 *
 * What the ROM decided (all measured):
 *  - the seven globals cleared at the top are one chain for the three
 *    counters and one for the seven floats, in the ROM's store order.
 *  - `r` is the sum, then its square, in two statements: add.s into $f20,
 *    mul.s $f20,$f20,$f20.
 *  - the loudness is `if (volume < MIN(IMPACT, 100.0f)) volume = MIN(IMPACT,
 *    100.0f)`: the ROM evaluates the clamped product twice (0x80157B58 and
 *    0x80157BBC), with the comparison `volume < x`.  MAX(MIN(), volume) compares
 *    the other way round and keeps one more value live (1241 of 1423, LCS,
 *    in the first draft).
 *  - inside `if (a == &gBall)` the ball is `a`: a->unk58.y and
 *    VSUB(&c, &c, &a->unk34).  cse knows a's value there and folds the three
 *    addresses to constants, which is the ROM's three absolute loads.
 *    Spelled gBall.pos the x load becomes 0x34($s3) -- cse relates the
 *    constant to the register that already holds a + 0x34 for the struct
 *    copy just above -- and the block is scheduled differently (1367 of
 *    1423, LCS).
 *  - `hit = a->unk34;` in the last block is a store nothing reads; the ROM
 *    has it (0x80158548).
 *  - the vector statements are the VADD/VSUB/VSCALE/VDOT macros of
 *    include/maths.h where the ROM has their code (x through a register,
 *    y and z folded).
 *  - gSpherePos[...] in the last loop is reached through its address,
 *    `(&gSpherePos[n])->x`: the ROM forms the table's address once
 *    (0x80158B88) and indexes it; plain element access folds the symbol
 *    into each load.
 *  - `goto done` twice: a result with bit 2 set leaves BOTH list walks, from
 *    inside their inner loops, to the code behind the gCollideRecordOnly test.  The
 *    ROM branches there directly (0x80157928, 0x80157A78 to 0x80157ACC).
 *    Measured without it -- a flag set with `break`, tested behind each
 *    inner loop, in the second walk's condition and in the gCollideRecordOnly test:
 *    1433 instructions for 1423 and a register for the flag.  It is the one
 *    construct here that needs the owner's eye: the goto is what the control
 *    flow is (C has no two-level break) and not a codegen device, but the
 *    contract names gotos.  Revisited 2026-12-09: the exits skip the
 *    gCollideRecordOnly test as well as both loops, so the goto-free C of the same
 *    control flow is the flag above, which the ROM excludes; and the
 *    contract's forbidden list does not in fact name gotos (menu.c
 *    and jalloc.c have landed ones, each forced by the ROM).
 *    Demonstrated, for a ruling (notes/BLANKET_REVISIT.md). */
```

## vec3Reflect

```
/* Reflects the unit vector v in the plane whose normal is normal.
 * Non-static __inline because actorCollidePoly has this body open-coded
 * (0x80159860..0x801598CC) while the ROM also has the function out of line,
 * here.  Same construct as bulletLink in src/game/bullet.c. */
```

## actorCollidePoly

```
/* One actor against one triangle (p; plat is the platform it belongs to, or
 * NULL for the level's own).  Returns bit 0: stop testing this actor; bit 1:
 * four planes found, stop; bit 2: the triangle made a splash.
 *
 * For each of the actor's spheres, last to first: the sphere's centre is
 * taken from actorPlaceSpheres's table; if it is behind the plane while the
 * actor's position a frame ago was in front, it is walked back towards that
 * position (twenty steps at most).  The centre is projected on the plane and
 * tested against the triangle as polyFloorDist does.
 *  - Off the triangle: the edges (polyEdgeDist).  A hit is recorded in the
 *    edge globals; actorCollideWorld resolves it.
 *  - On it: the plane is added to the actor's contacts (unkD8: plane,
 *    point, sphere, floor flag), the actor is put back on the surface, and
 *    its velocity is reflected (vec3Reflect, inlined) into refl[].
 *    `bounced` says the reflection is to be used: not for a slow actor at
 *    rest, not on a plane already stood on a frame ago, not at a grazing
 *    angle.  A bounce throws the surface's effects (kinds 5 and 0xC), kicks
 *    the actor's spin, applies the platform's own damping per axis and
 *    leaves the velocity for the next sphere in bounceVel; otherwise the actor
 *    lands, with the landing effects.
 * Then what the triangle's kind does to this actor (6 and 9 hurt), and what
 * the actor does to the platform: flags, the push (unk40: the platform takes
 * the actor's momentum along the normal, capped at unk1C), the tilt (flag
 * 0x10000, about the horizontal axis through the contact) and the spin
 * (unk2C: one axis turns, `axis`; the torque is the tangential velocity
 * times the lever arm).  A spinning platform then carries the actor round.
 *
 * What the ROM decided (measured against the ROM with the whole file
 * compiled around it; scores are words of 2408, LCS where the length
 * differs):
 *  - axis, bounced, res and i are declared in that order: all four live in
 *    the frame (0x17C, 0x184, 0x18C, 0x194; the function has more values
 *    than registers), and reload hands out slots in pseudo order, which is
 *    declaration order.
 *  - `axis` is one variable three times over: the walk-back's step count,
 *    the index into last frame's planes and the platform's spin axis all use
 *    the slot at 0x17C.
 *  - three float variables serve the whole function, as one does in
 *    playerStateUpdate: fa is $f20 (the approach angle's cosine, the ball's
 *    speed, two lengths, the angle round the axis), fb $f22 (the push depth,
 *    the tangential speed) and fc $f24 (the torque, the radius).  Variables
 *    of their own take other registers.  vn, the landing speed, is its own:
 *    $f4, a register a value that crossed a call could not have.
 *  - the first early return is one `||` of the two pairs: one 0.0f in $f2
 *    for all four compares.
 *  - `if (!(x <= 0.0f)) continue;`, `!(fb >= 0.0f)` and `!(ABS(fb) < 0.25)`
 *    are the compares the ROM makes (c.le, c.le, c.lt with the branch on
 *    false); cc1 does not invert a float compare, so the source had them
 *    this way round, most likely as early exits.  Likewise
 *    `sEntryEdgePoly->unk04 > p->unk04` loads the global's operand first.
 *  - refl[] is reached three ways and the ROM tells them apart: through the
 *    vector macros and the struct copies as `(base + n*12)` with the frame
 *    offset in the displacement (0x40($v0), 0x80159830); by plain members
 *    and as a call argument off the address of refl itself, which loop.c
 *    hoists (`addiu $t0,$sp,0x60` at 0x801590A8, kept at 0x19C); and, for the
 *    one component picked by k, through a pointer to the element: rv.
 *    `(&refl[n].x)[k] *= s` and `((f32 *)&refl[n])[k] *= s` both give the
 *    first form there (2302), and without rv the address of refl is not
 *    hoisted at all and the frame is 8 bytes smaller.
 *  - `res |= 4` stands BEHIND each waterRipples call.  The ROM has it
 *    ahead of the jal (0x80159D88): res crosses calls anyway, so sched1 is
 *    free to move the insn up past the call, and does.  Ahead of the call in
 *    the source it is emitted before the arguments, a block earlier.
 *  - the first waterRipples call's speed is the whole product written in
 *    the argument, and the ROM evaluates it four times, once per arm of
 *    MIN(MAX(ABS())); the second has it in vn and evaluates it once.
 *  - the bounce test's four reasons are one condition (the ROM stores the 0
 *    in the slot of each branch); written as an if/else chain the last arm
 *    becomes a mask (`sltiu/negu/and`).
 *  - the push block is the else of an empty test: the ROM tests the three
 *    states with `==` and `||` and branches round the block when one holds.
 *    Negated, fold turns the test into three `!=` anded together.  Both
 *    plainer spellings were built and neither matches: `if (!(A || B ||
 *    ...)) { block }` and the De Morgan form (`!=` joined by `&&`) each give
 *    2404 of 2408 words, the same length, differing at 0x8015A8B4 and
 *    0x8015A8BC..0x8015A8C4 (the same four words in both).  So the empty
 *    then-arm stays.
 *  - inside `if (a == &gBall ...)` the ball is named: the ROM's loads
 *    are absolute.  (In actorCollideWorld the same shape is `a->`; there cse
 *    folds a's value into the addresses, here it does not reach.)
 *  - `hit` is reused for the vector from the platform's centre, and the two
 *    statements behind the normalise of dir compute a vector nothing reads
 *    (0x8015B110..0x8015B170); the ROM has them.
 *  - the loop counters: k for the loop with calls in it ($s0), j for the
 *    three without ($v1, $a0).  One counter for all four is one register.
 *  - bounced is cleared and res set in that order at the top, and in the
 *    spin axis loop the zero test comes first (the ROM's `bnel` takes the
 *    non-zero arm). */
```

## findFloor

```
/* The five functions below were byte-exact in src/code_8015B524.c before the
 * re-head. Their constants were externs there; they are literals now that
 * the object owns its run. */
```

## The .data block (its comment until step 2)

```
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801ED680,
 * 0x801ED8E4), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). OWNER BY POSITION: the block lies between two runs of linker
 * fill ("@D@@MBEDD@Z." at 0x801ED674, "ABV1@@Z\0?equ" at 0x801ED8E4), so it
 * is one object's whole .data; it is the next object with data after
 * objbank.c (whose word is behind the first fill) in text order, and
 * this object references most of it and its last four words alone. The
 * three bytes at 0x801ED685 are cc1's `.align 2`.
 *
 * include/collide.h declares gGravity, gCollideRecordOnly, gSphereOffset,
 * gSpherePos and gSurfTypes; src/game/player.c declares gContactCount
 * itself. The other three are this file's alone and static. */
```

## The object (the file's long comment until step 2)

```
/* RUN 26'S OBJECT, WHOLE: vram [0x80155B90, 0x8015C34C), 13 functions.
 *
 * This file replaces src/code_8015B524.c, which was a PARTIAL carve of this
 * same object: its declared head 0x8015B524 is 4 mod 16 and was one of the
 * two UNALIGNED object starts notes/TU_MAP.md condemns. Object starts in this
 * ROM are 16-byte aligned without exception -- 16 for 16 across every
 * record-confirmed seam -- so 0x8015B524 could not have been one. The eight
 * functions below it were asm/main1c (22944 bytes) and are now this object's
 * own GLOBAL_ASM pragmas.
 *
 * THE HEAD IS 0x80155B90, AND THREE INDEPENDENT MECHANISMS PROVE IT:
 *
 * 1. FILL. startDrawing's jr $ra is at 0x80155B78 and its delay slot at
 *    0x80155B7C; the twelve bytes "14000000 03000000 0A000000" at 0x80155B84
 *    are the SN object record padding that object up to 0x80155B90. Non-zero,
 *    three words, above an already-spent delay slot -- so neither a delay
 *    slot nor a one-word pad. check_boundaries.py: FILL, proof.
 *
 * 2. OPTIMISATION LEVEL, measured for BOTH objects and not inherited from a
 *    neighbour. `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer
 *    setup) occurs 15 times in [0x80150110, 0x80155B90) -- once at the head
 *    of every one of that object's fifteen functions -- and NOT ONCE in
 *    [0x80155B90, 0x8015C350). actorConfineToSphere instead saves $f20-$f25 and
 *    $s0/$s1 across calls with no frame pointer at all, which SN cc1 never
 *    does at -O0. A different optimisation level cannot be the same
 *    translation unit. Same mechanism that fixed sched.c's head.
 *
 * 3. THE RCSID PARTITION. Every %hi/%lo pair in .text 0x8014F400-0x8015C350,
 *    parsed from the ROM rather than from asm/*.s, maps back to exactly one
 *    rcsid run: run 24 (referencing instructions 0x8014F550..0x8014FE4C),
 *    run 25 (0x80150A64..0x80155B14), run 26 (0x80155C3C..0x8015BA60). No
 *    function references two runs and the ranges are strictly monotonic and
 *    non-overlapping. The 25/26 seam therefore lies in
 *    (0x80155B14, 0x80155C3C], and 0x80155B90 is the only function start in
 *    that window.
 *
 * A FOURTH THING THE OLD DECLARATION GOT WRONG: splat had been swallowing
 * this object's first instruction. With main1c starting at 0x80155B84 it
 * emitted a 16-byte data label D_80155B84 and opened the first function at
 * 0x80155B94, so `func_80155B94` -- a symbol that existed in every previous
 * split -- was never a function start at all. 0x80155B90 is
 * `addiu $sp,$sp,-0x48`, an ordinary prologue. Giving the record its own
 * 12-byte asm segment splits them and splat names actorConfineToSphere by itself.
 *
 * OPT LEVEL: -O2, measured as above. The assembler stays at -O1 as it does
 * for every game TU: at gas's default -O2 a store-to-global macro's second
 * half is pulled into the preceding jr $ra delay slot and the function comes
 * out four bytes short.
 *
 * RODATA: run 26, ROM 0x7EA0..0x81B4 (vram 0x80106EA0..0x801071B4), owned:
 * a ".rodata, collide.c" subsegment in glover.yaml, which has the
 * derivation. So a function here writes its floating constants as ordinary C
 * literals -- 1.0f, 0.95 -- and fixup_asm appends them to the function's pool
 * in first-use order with no alignment, as the period assembler did: the
 * doubles at 4 mod 8 (findFloor's 0.95 at 0x80107164) and the four
 * separate 1000000.0f of that function are the trace of it. Never as an
 * extern, which is how this file named them while the run was unclaimed.
 * Within the run the order of the units in this file IS the order of the
 * bytes.
 */
```

## The $Revision pair

```
/* The head of this object's .rodata run (rcsid run 26): the unreferenced
 * "$Revision:" pair every source file in this ROM emits, written as the two
 * `#ident` lines it came from. cc1 puts them at the head of .rdata, unlabelled
 * and unaligned: 0x24 bytes, the ROM's (src/game/input.c has the
 * measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
 * everything in this file that emits rodata. */
```

## include/collide.h: struct ObjPlane

```
/* +0xE0: the actor's collision planes, an array. The ROM names it too:
 * platAddPathPoint (landload.c) allocates `numPolys * 0x78` bytes for it
 * under the tag "Obj_Planes", so one element is 0x78 bytes. Declared by tag
 * like the six above, and for the same reason.
 *
 * ONE RECORD, ONE TAG: it is also what ActShad.unk04 and Player.unk4E4 point
 * at and what ActCol names in its first four words (the planes an actor
 * touches). Until notes/reconcile/RENAMES.md four files completed a second
 * tag, `struct Plane`, for those uses; playerUpdate (player.c)
 * assigns ActShad.unk04 to one, compares it with the ActCol pointers
 * (0x80172EB0) and passes it to playerCheckSlide, and nmetype.c and
 * nme.c had the same ActCol member under the two tags. */
```
