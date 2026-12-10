# src/game/player.c: matching notes

The measurements, ROM addresses and history that used to be comments in
src/game/player.c, moved here verbatim by the player refactor (step 2,
2026-12-10) so that the code reads as source. A comment in the code that
ends in `[Mn]` is the short form of note n below; a function's header ends
in "Matching notes: ..., <function>" when its section is here. Names are
as of the move (renamed locals and symbols included); notes written
before it (notes/playerStateUpdate/) use the old ones.

## The object (seams, rodata run, optimisation level)

```
Object 0x80165340-0x801779BC, rodata run 29 (pair 0x80107710).  The largest
of the five objects carved out of the main1d blob -- 35 functions, 0x12680
bytes.  -O2, measured: no `addu $fp,$sp,$zero` anywhere in the object.

Lower seam: FILL, eight bytes of ASCII "      0 " at 0x80165338, after
camFaceLookAt's jr $ra and its delay slot.  Upper seam: FILL, the one
non-zero word 0x00000300 at 0x801779BC.  Both are proofs; the derivation
and the rcsid-run partition behind them are in notes/MAIN1D_CARVE.md.
```

## The transition table's row stride

```
45 bytes per row.  The row scale is synthesized as (x*3)<<4 - (x*3), which
is how cc1 multiplies by 45; a 45-byte row is what makes arg0 the row.
```

## Declarations: Plat, as this file reads it

```
A platform is `Plat` (include/platform.h, which has the whole record and the
evidence that an actor sits at +0x80).  What this file adds to that: here
playerDrivePlats copies a vector into +0xD8 as one aggregate and adds to its
three floats, and playerStateUpdate reads the position at +0xB4, which are
that actor's unk58 and unk34.  The two views this file used to have (`Sub`,
with the float at +0x70, for ActCol.unk178, and an `Obj` of the list) were
one record: playerDrivePlats hands &D_802904D4 and an ActCol.unk178 entry to
the same search function.
```

## Declarations: Plat.unk54

```
Plat.unk54 ("Plat_Rest"): this file reads and writes only the s16 at +2
(it used ActAnim for the pointee, whose s16 at +2 gave the same code).
src/game/platform.c and src/game/landload.c have more of the block.
```

## Declarations: the garib group lists

```
The nested list walked by cases 42 and 44: an outer list at gGaribGpList
whose nodes each carry an inner list (sentinel at +8, first element at
+0xC).
```

## Declarations: the player actor's members

```
Every D_8029 03xx symbol this function touches is a member of this one
object, not a free-standing global -- 0x80290300 is flags, 0x8029030C is
unk034, 0x80290374 is unk09C, 0x802903AC is unk0D4. The ROM proves it:
at 0x801716F4 it holds &unk068 in $s0 and reaches the base as -0x68.
Offsets 0x028/0x034/0x09C/0x0D4/0x0D8 agree with the Actor already
recovered in src/game/levplat.c.
```

## Declarations: Actor.unk0C8

```
Actor.unk0C8 and what hangs off it, as far as case 40 follows it.  The
names are src/game/draw.c's, which has the same +0xC step in its own
`ActSkel`; func_80145298, defined there, takes what +0x34 holds.
```

## Declarations: the surface kinds

```
The 0x1C-byte surface kinds a Plane's unk74 indexes, as
src/game/actor.c and src/game/input.c declare them.
```

## Declarations: the save slot

```
The 0x1C-byte save slot, as declared in src/game/game.c (matched).
```

## Declarations: the camera object (ODDITY 1)

```
The object src/game/levplat.c calls `Aud` and bases at 0x8028FA00.  That
file shows 0x8028FA00, 0x8028FAF4, 0x8028FAF8 and 0x8028FB7C to be one
symbol; the ROM shows the symbol starts lower, at 0x8028F9C8:

  - camUpdate holds &D_8028FAC0 in $a0 and reads 0x8028F9C8 as
    "lwc1 -0xF8($a0)" (0x80163588), so 0x8028F9C8 is inside it.
  - camInit zeroes 0xE4 bytes at 0x8028F9CC with memZero and
    hands the address to actorAllocParts (0x80162C1C..0x80162C34): an
    embedded actor record at +4, whose position (+0x34) is the
    0x8028FA00 the other file took for the start.
  - The same function has just done the same to 0x8028F8E0, a record that
    ends at 0x8028F9C4, and forms the two addresses separately (lui/addiu
    at 0x80162BE8 and again at 0x80162C1C) in one straight-line block.
    Had they shared a symbol cse would have derived the second from the
    first, as playerInit does for the records inside gPlayer.  So
    the lower record is another object and this one starts at or after
    its end, 0x8028F9C4.

ODDITY: that leaves two candidates, 0x8028F9C4 and 0x8028F9C8.  It is
declared at 0x8028F9C8, the lowest address any instruction references;
nothing in .text touches 0x8028F9C4, so a first word there would be one
the ROM never uses.  The separation argument above is also an inference
from what cse would have done, not a measurement.

The type is the shared `Camera` (include/camera.h, which has the members
and the same two-candidates statement about the base); this file's own
view of it, `Eye`, named the same members and is gone.
```

## Declarations: the section heading

```
---- playerStateUpdate: its types, the objects it touches, its prototypes ----
Only the members that function reads or writes are named.  Constructs that
are not recovered source are tagged ODDITY: and listed in its header.  The
objects it shares with other files are declared once, in
include/player.h; the per-file views of the record types below are the
repository-wide struct work (notes/reconcile/UNIFY_LOG.md).
```

## The "$Revision:" pair

```
The head of this object's .rodata run (rcsid run 29, ROM 0x8710..0x9570): the unreferenced "$Revision:"
pair every source file in this ROM emits, written as the two `#ident`
lines it came from. cc1 puts them at the head of .rdata, unlabelled and
unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
pragma for D_80107710. That pragma
also carried the zero word behind the pair, which 8-aligns playerCanEnterState's
jump table; the table's own `.align 3` gives it now.
```

## playerCanEnterState

```
WHAT THE ROM DECIDED
 - a failed condition is `break`, not `return 0`.  The two compile alike
   once jump2 has merged them, except where cse sees the difference: case
   0 loads the state once and compares $v1 with 0x29 and then 0x13
   (0x80165408..0x8016542C), which is cse following the branch around a
   block that falls through.  With `return 0` in those two tests the
   block ends in a jump and the second test reloads (2217 words for
   2214); with every `break` a `return 0` the function is 2215 words and
   2196 of 2214 align.  Case 16 with its one `return 0` is 2211: the
   tail merges into case 39's.  The `return 0`s that remain are inside
   loops (0x8016584C, and L801675C0 which restores the heading first).
 - case 15's height difference and case 25's saved heading are one
   variable, `f`: both are in $f20, and case 15's does not live across a
   call.  Kept in `d` with findFloor's result it is $f6 and the three
   of case 25 rotate (2198/2214).
 - cases 27 and 29 wrap their body in `if (unk004 != 0.0f) {`.  As a
   guard (`== 0.0f` and break) the constant 1 of the next test is loaded
   after gControlMode and not in the branch's slot (2215 words).
 - case 42's first condition is the positive one, the rest nested in it:
   `or` of the two equalities, `bnez` (0x801674F4..0x80167508).  Written
   as the negation with a break it is `and` of two inequalities and
   `beqz` (2210/2214).
 - case 19 is two ifs: the call's result goes to the shared tail at
   0x801675B0, the first two conditions return directly.  One condition
   of three is 2216 words.
 - case 2's last test matches either way round (`!= 0x12` return 1, or
   `== 0x12` break and return 1).
 - Player.unk15 is signed (lb at 0x80165D28), wallFrames and unk532 are s16
   (0x80167138, 0x80165A58); the platform's unk014 is a flag word
   (0x200 tested at 0x801666BC and 0x8016693C).
 - randInt is not called.  The platform's +0x54 pointee is not
   read.
```

## playerSetState

```
WHAT THE ROM DECIDED
 - `prev` is an int: `lh $s1` at 0x80167654, compared with `slti`.  As an
   s16 it is loaded with `lhu` and sign-extended at the compare (2711
   words for 2709).
 - `i` is in the frame (0x3C) for every loop: actorTopPlane takes its
   address in case 14.  `pl` likewise (0x38).  The eight bytes between
   them and the saved registers are not a local.
 - the 13.0f stored ahead of the switch is the pool's first word, in
   front of the jump table; "Light" is in front of both.
 - case 10: see the comment at the site.
 - case 30: unk00 is stored first.  Of the 120 orders of the five
   statements ahead of the call, two are these bytes (this one, and with
   the copy ahead of `unk108 =`); the rest move `addu $a2,$zero,$zero`
   or base the copy on &unk58 (2683 to 2706 words in place).
 - case 32: in the first and the last arm the count and the rate are
   assigned AFTER the two calls.  Neither assignment depends on a call
   (callee-saved register, constant source), so the scheduler moves them:
   `li $s5` ends in the first call's delay slot (0x80169554) and the load
   of $f20 between the argument moves of the second (0x8016956C).  With
   the count first and the rate last the function is 2707 words; with
   both ahead of the second call the load of $f20 comes four moves early
   (2701 of 2709 aligned).  The middle arm matches with the count first
   as well and is written like the other two.  The two orders of the
   pair are the same bytes.
 - case 36: unk2C->unk84.y is read ahead of `unk28 &= ~0x100`
   (0x80169AF4); written after it the load follows the store (2697
   words in place).
 - the inner switch's case 15 compares `gGaribTotal > gPlayerStats[1]`: that
   order of the two loads (0x801695DC).
 - case 14's divisor is MIN(MAX(x, 10.0f), 15.0) and case 20's is
   MAX(10.0f, x) * 1.5: the compares at 0x801688B8, 0x801688D8 and
   0x80168E94, the 1.5 folded into the constant arm (15.0).
 - the saved size of case 9, case 20's push and case 32's rate are three
   locals here and all in $f20; one local for the three is the same
   bytes.
 - the record at D_8029020C has a sprite (`Spr`) at +0xEC: its address
   goes to sprUnlink / sprLink and the four sizes are at +0x18,
   +0x1A, +0x2C, +0x2E of it (0x80169F94..0x80169FBC).  What
   playerStateUpdate wrote as unk0F8 is its position, unk0EC.unk0C.
 - gGaribSprites is an array of four 0x10-byte sprite sources (case 42
   passes [1], [2], [3] and [0]); src/game/landload.c indexes it too.
 - D_801ED3E0 is the axis-and-angle `Quat` of src/game/actor.c;
   actorSquash is handed its axis as a direction, hence the cast.
 - randInt is called five times, each with an integer: (2) at
   0x80167B94, (4) at 0x80169018, 0x80169118 and 0x801693AC, (0x32) at
   0x80169DE8.  No float is converted.
```

## playerUpdate

```
WHAT THE ROM DECIDED
 - `i` is the loop counter of seven loops and lives in the frame (0x4C):
   its address is actorTopPlane's third argument.  `plane` likewise.  The
   0x30 bytes between them and the saved registers are slots reload
   allocates and abandons; no unused local is needed.
 - the squash value is stored by a chained assignment written in each arm
   of the test of unk514.  The three stores stand once, at the head of the
   join (0x80172090), which is where jump2 leaves stores it merges after
   scheduling; through a local they sink below the next load and the two
   FP registers of the else arm exchange (1822/1841), and as one chain
   with a conditional right-hand side the vector's address is formed
   (1843 words).
 - `a` is an if / else-if / else on unk2C: the ROM loads unk2C into $a0,
   copies it to $s0 in the branch's slot and overwrites it (0x801722C4).
   `a = unk2C; if (a == NULL)` and the conditional expression both load
   straight into $s0 with a `beql` (1840 words).
 - the landing test's inner loop is one condition, `p == plane || (p != NULL
   && dot > 0.95)`: the `found = 1` block stands once behind the second
   half (`j` with the store in its slot, 0x80172F04) and the first half's
   `beql` carries a copy.  Two ifs with a break each are 1840 words and
   keep `i` in a register across the body.
 - gPlayer.unk502 and unk1E and the three unk540[] are counted down by
   `--x` inside the test (the decremented register is compared).
 - `else if (unk1E == 0) { ... }` followed by `if (unk1E != 0) return;`:
   the first test's branch goes straight to the epilogue (0x8017244C),
   which is jump threading through the second.
 - D_801EEC14 is an array (indexed by unk510 at 0x8017204C); playerStateUpdate
   reads its [0].
 - ActShad.unk04 is assigned to plane, compared with the ActCol plane
   pointers and passed to playerCheckSlide: the same record as this file's
   `Plane`, which completes `struct ObjPlane` since that was seen.
 - bulletFire returns what it makes (0x80171E8C), the 8-byte-header
   record of D_8029020C.
 - randInt is called once, with an integer (0x23).
```

## playerCatapultUpdate

```
What the ROM decided:
 - playerLockInput is CALLED here, twice (0x801736D8, 0x80173C8C), where the
   functions below it have it open-coded: it is defined below this
   function, and cc1 says so ("declared inline after being called");
 - `o` is assigned inside the test of unk4B8: the ROM tests the loaded
   value in $v0 and copies it to $s0 in the branch's slot.  Assigned ahead
   of the test it is loaded straight into $s0 (four words);
 - the two countdowns of unk1A are `--x` inside their tests: the ROM
   decrements the value the `> 0` test loaded, stores it and compares the
   register (0x801738B0..0x801738C0).  As a statement and a test the member
   is read back through the pointer (LCS 434/448);
 - in both throws the upward speed is assigned ahead of the flag (and of
   unk70): its load stands in front of the flag's store, 0x80173974 and
   0x801739F4, and a load through a pointer cannot be moved above a store.
   The stores themselves come out in the other order.  Flag first: 440/448;
 - the pull toward the cup is the call written in each arm of the state
   test; cross-jumping leaves one `jal vecXZCombine` behind a selected
   $a0 (0x80173788..0x801737B0);
 - the arming test reads `unk18 == 0 && unk1A == 0` as one word
   (`lw 0x18($a3)`, 0x80173A9C): fold merges two adjacent s16 tests;
 - `st == 3 && near` or `st != 3 && near`: the second half re-reads the
   state and compares it with the register the first read left ($s1,
   which cse knows to hold 3 on that path, 0x80173B74).
```

## playerDamage

```
What the ROM decided:
 - `kind` is s32 and `amount` s16: `kind` is compared as it comes and narrowed
   only where it is passed on (0x8017443C), `amount` is narrowed at each use.
   src/game/bullet.c and src/game/worldobj.c declare both s32 and pass
   constants;
 - `dmg` is a copy of amount ($s1 beside $s0) and `push` a variable set to
   13 at the top ($f20, loaded at 0x801743E4 ahead of the first test) and
   negated in each arm;
 - the switch has a third case with no code of its own, at 2 or above:
   the dispatch is `beq 1` / `slti 2` / `beql 0` (0x80174660), the tree
   cc1 builds for three values.  With cases 1 and 0 alone it is
   `beql 0` / `bne 1` and the function is 249 words for 253.  Which value
   the third case names the ROM cannot say; 2 is the next kind
   playerDie knows;
 - the max-update of unk1C is playerLockInput(0x14) open-coded once more.
```

## playerCompanionsUpdate

```
What the ROM decided:
 - off is set x, y, z with the call in y's right-hand side: x is stored
   in the call's slot, and the 0.0f passed as the phase and the z stored
   behind the call are one register ($f20).  With z ahead of the call cc1
   stores it and passes the slot's value back (391/399 LCS);
 - the first helper's shrink is MAX(0.0, x - 0.008) per axis, a double
   compare with each arm narrowed by itself (c.lt.d against two mtc1
   zeroes, 0x80174EAC); the second's is the plain difference;
 - func_801AE2E8 is called with FOUR arguments here: `addiu $a3,$a3,-0x3E8`
   (unk20 - 1000) at 0x80174FB4 and 0x80175178, as its definition in
   src/game/bullet.c declares (include/bullet.h);
 - axis's vector part is copied from off a float at a time
   (0x8017530C..0x80175328): a Quat's members from a Vec3f's.
```

## playerInit

```
What the ROM decided:
 - `name` is the sprintf buffer, sixteen bytes by the frame (0x10..0x1F
   under $s0; a BLK local's size is only known to the next multiple of 8);
 - gGloveTex is an array of two: the second texture goes to
   `addiu $a0,$s0,4` off the first (0x80175980);
 - the two radii of the second embedded actor are one chained assignment
   (one load of the pointer for both stores, 0x80175C10); as two statements
   the pointer is reloaded and the function is 382 words for 380.  The
   0.92 behind the robot's behaviour is three statements: as one chain the
   constant's load and the pointer's swap (376/380).  The other pairs and
   triples are chains by their store order (last named first);
 - one 10.0 serves unkD0->unk00 and the three stores behind the calls, in
   $f20: cse carries the register down the fall-through of `reset != 0`.
```

## playerRideUpdate

```
What the ROM decided:
 - the three tracks are searched as func_80145298 (src/game/draw.c)
   searches its two, in that function's idiom: `d = b - a;
   frac = (f32)abs(d); frac = (time - a) / frac;`.  i0 and i1 are s32 here
   (no sll/sra at their uses; as s16, 401 words);
 - the rotation track is first narrowed by a binary search whose bounds
   are s16 (sll/sra 16 at every use, 0x80176130..0x801761C0) and whose
   midpoint is the linear search's own counter `k` ($a0 for both; with a
   variable of its own three registers rotate, 18 words);
 - the height is an if/else with the whole statement in each arm.  jump2
   merges the two tails and leaves the load of 21.0 ahead of the test; as
   `sy * (c ? 4.0f : 21.0f) + py * 0.05`, or with the product in a local,
   the y store sinks into the call's slot and the product leaves $f0
   (LCS 368/378, four spellings);
 - the `mul.s` in front of the `beql` at 0x801762E4 with a nop in its slot
   is the assembler's: cc1 has the multiply in the annulled slot
   (tools/fixup_asm.py pass 0b; this function is that rule's measured
   site and is 377 words without it);
 - VADD / VSUB / VSCALE with addresses.  The else arm is
   VSCALE(&step, 1.0f): the ROM stores the three unscaled values to step
   a second time there (0x8017640C..0x80176414), which is `x = x * 1.0f`
   after fold.  A tuning constant that was 1 in the shipped build, by the
   look of it.
```

## playerFootprintUpdate

```
What the ROM decided:
 - the enemy test is one condition, (A && B && C) || D, with one call
   behind it: three branches reach the `jal vecXZDist` at 0x801771C0,
   each with its own `addu $a0,$s2`.  Written as two ifs with the call in
   each it is not merged (239 words);
 - `y > centre.y`, not `centre.y < y`: the enemy's y is loaded first
   (0x80177110); the other way round the two loads swap (228/232);
 - both ABS are the macro on the whole expression.  fold distributes the
   comparison over it, which is the two `c.le.s` of D and of the ball's
   test; C's two arms end the same way and cross-jumping makes one of
   them again (`bc1fl` to the next instruction with the `neg.s` in its
   slot, 0x80177144).  A local for the ball's difference is the same
   bytes.
 - `* 10.0f / 10.0f`: the ROM multiplies and divides by one loaded 10.0
   (0x80177074..0x8017707C).
```

## playerStateUpdate (its header comment as it stood)

```
playerStateUpdate -- 0x8016A058..0x80171924, 7,731 instructions, frame 0x120.
The largest function in the ROM: the per-frame state handler of the object
at 0x802902D8 (`Actor`; its partner is the one at 0x8029F978).

SHAPE
  head    0x8016A058..0x8016A874.  Runs before every state: the "Blur"
          trail object in sPlayerBlur, the sound slot gPlayer.sfx[1], the
          flag bits, and the countdowns in gPlayer.
  switch  on gPlayerActor.unk0D4->unk04, states 0..44 through the 45-word
          jump table at 0x80107BA8.  39 bodies: 29 shares case 1's and 16
          case 6's; 10, 12, 13 and 15 have none.  The bodies are written
          in the ROM's physical order, not numeric order, because that is
          the order cc1 lays a switch out in.
  tail    0x80171480..0x80171924, reached by every `break`.

WHAT THE ROM DECIDED (the non-obvious spellings; each has its evidence at
the site)
  - Every float and double is a plain literal.  The pool at
    0x80107B90..0x801081DC is this function's own, assembler-built in
    first-use order with no merging, "Blur" first; the C emits all of it.
  - Code shared between cases (0x8016CAA4, 0x8016D434, 0x801710C4,
    0x80170238, ...) is what jump2's cross-jumping leaves of statements
    written out in each case, not gotos; there is no goto in the function.
  - One float variable serves the whole function.  The head's jitter, case
    1's distance, the distances in cases 14, 20 and 31 and the tail's
    jitter are all in $f22, a call-saved register most of them
    never need; private variables give other registers.  It is called
    `fv` here.  Likewise case 2's quotient is case 42's `w` ($f14 for the
    sqrt temporary comes from w's use as a second argument there), and
    `prevGait`, `dy`, `quat`, `i`, `vec` and `vec2` are shared between cases.
  - Clamps are MIN(MAX()): three tests, the first repeated, is what the
    macro pair expands to.
  - Members and scalars compile differently: a member's address is a pseudo (cse relates sibling
    members to the first one seen in a block, `la` + 0($reg)), its loads
    do not move across varying stores, and it is reloaded after a call's
    argument stores; a scalar global is `(mem (symbol_ref))`, folded and
    cached.  Where the ROM reads `.x` through a register and `.y`/`.z`
    absolutely, the vector was an operand of one of the shared vector
    macros (VSUB, VADD, VDOT, VSCALE in include/maths.h), which take
    addresses: four sites, in cases 34, 35, 42 and 44.
  - Stack slots follow declaration order (vec 0x28, vec2 0x38, quat 0x48,
    quat2 0x58).

KNOWN ODDITIES (landed under an owner ruling of 2026-11-26, to be resolved)
The ruling, verbatim: "for a function this large, its okay for now to have
some oddities in my opinion. i would say start an agent and start including
that in the build please".  It covers this function, for now, and is not
a precedent for another function.  Twenty entries landed; these are what
is left after the follow-ups, each with what the ROM shows and what it does
not.  Each is tagged `ODDITY:` at its site; an entry comes off this list
when it is resolved.  (The fifth, the other files' declarations of the
objects this function shares, came off on 2026-12-09: gPlayer,
gPlayerStats and gBallState are declared once, in include/ball.h, the
camera object is the shared Camera everywhere, and no matched file
declares an address inside one of them as a global of its own except
gBallKind in src/game/ball.c's ballSetKind, a measured
FREE-STANDING EXCEPTION of that function, notes/reconcile/EXCEPTIONS.md.)

   1. Two object bases are inferred at their low end, not shown.
      `BallState gBallState`: from +4 on it is one object by two results (see
      its comment); that the word at +0 is its first member, and not a
      one-word aggregate of its own, rests on adjacency and alignment, and
      its end (+0x164) is the last related address rounded up.
      `Camera gCamera`: 0x8028F9C8 is inside it and the record ending at
      0x8028F9C4 is not, so the base is one of those two; the lower is never
      referenced.  This function matches either way in both cases.  Resolved
      by: an instruction relating the doubtful word to a neighbour;
      addrscan.py finds none in .text.
   2. `u8 sp68[0x18]`: 24 bytes of the frame that nothing touches.  The
      ROM's 0x68..0xCF is 104 untouched bytes; 80 are ten stack slots reload
      allocates for this source and abandons (shown in cc1's dump), 24 are
      unexplained: three more such slots, or an unused aggregate in the
      original.  Each of the ten is a pseudo whose only reference is a USE
      that combine left at a block head after folding its setter away (the
      sites are listed at the declaration).  Measured: unused scalars add
      nothing, `x--` / `x -= 1` spellings of the twelve increments change
      nothing.  Resolved by: a spelling, somewhere, that gives combine three
      more such folds without changing an instruction -- or never, if it
      was a declaration.
   3. Case 44 reads `pick` on a path where it was never assigned.  This is
      the ROM's: 0x8016F050 `bc1f 0x8016F16C`, 0x8016F174 `beqz $a2,
      0x8016F228`, and 0x8016F228 is `bltz $s6`, with $s6 written only at
      0x8016F160 and 0x8016F1B4, in the two arms that path skips.  Measured:
      `pick = -1` (or 0) ahead of the tests changes 4,239 words, an else arm
      assigning it changes 21.  The read is what the original source did; it
      is listed because the contract forbids the construct in general and
      the owner's ruling is what admits it here.
   4. Case 20's flag `chg`, assigned and tested once.  The ROM computes the
      comparison as a value (0x8016CD74 `xori $v0,$s0,3; beqz $v0`) where a
      test written in the `if` gives `li; beq` (as at 0x8016CD24).  Thirteen
      direct spellings of the test were measured and every one is the
      `li; beq` form, two words off.  So a value is the ROM's; a variable
      is the plainest thing that makes one.  Three spellings with a value
      are byte-identical and the ROM cannot choose among them.

History, measurements and the exclusion scripts behind the statements
above: notes/playerStateUpdate/HANDOFF.md, LINKING.md and reports/.  This file
is the source of truth; that workspace is no longer in step with it.
notes/playerStateUpdate/objcheck.sh compares this file's object with the ROM;
addrscan.py and bzscan.py are the searches the object bases rest on.
```

## Notes at the sites

### M1 -- playerCanEnterState, case PLAYER_STATE_LEDGE_GRAB:

```
UNINITIALISED READ, the ROM's own: `dir` is written only when
the probe's first plane is there.  With unk000[0] NULL and a
later one set, `bnez $s1` at 0x80166BE8 skips the stores at
0x80166BFC..0x80166C04, 0x80166C24 and 0x80166C34, and
vecXZAdd is handed &dir (0x80166C50) and reads it.
Computed ahead of the loop instead the function is 2206
words for 2214; inside the plane test but not under
`i == 0` it is 2216.
```

### M2 -- playerSetState, case PLAYER_STATE_CROUCH_END:

```
The ROM tests the condition in the positive, `and` of the two
compares and `beqz` to the block (0x801684B8..0x801684E4).  Negated
and without the else, in either spelling, it is `or` of the two
negations and a word more (2710).  A flag local, a goto, a
conditional expression and `(a && b) == 0 || c` are the same bytes
as this.
```

### M3 -- playerStateUpdate, its locals (ODDITY 2)

```
ODDITY: 24 bytes at sp+0x68 that nothing reads or writes; without them
the frame is 0x108 instead of the ROM's 0x120.  Frame map (ROM):
  0x10..0x27  outgoing arguments 5..10
  0x28 vec, 0x38 vec2, 0x48 quat, 0x58 quat2   (every access is here)
  0x68..0xCF  never touched: 104 bytes
  0xD0..0xF3  $s0-$s7, $ra;   0xF8..0x11F  $f20-$f29
80 of the 104 are the compiler's.  Without this array cc1 reports
`vars= 144` for the function: 64 for the four aggregates above and 80
of its own.  Its post-reload dump (-da, .greg) has ten
`(use (mem (plus sp N)))` insns, N = 132, 140, .. 204, and no
instruction that reads or writes those slots: ten 8-byte stack slots
at sp+0x80..0xCF that reload assigned and did not use in the end.
(The same dump has reload spilling $t8, $f28 and $f29; that this is
why the ROM saves $f28/$f29 without using them is a reading of the
dump, not traced.)
Where the ten come from (traced, 2026-12-09, in the .combine dump):
each USE is combine's, not reload's.  When combine folds away the insn
that set a pseudo and the pseudo's REG_DEAD note finds no insn to sit
on before the head of the block, distribute_notes (combine.c) parks it
on a new `(use (reg))` there.  That USE is then the pseudo's only
reference, global alloc gives it no register, reload gives it a slot,
and nothing touches the slot.  The ten pseudos, by kind:
  - four sign extensions, where an s16 member is tested and then
    decremented from the same load (`lh` is folded into the shift pair
    3->2, the HI copy kept for the store): the head's unk04 and
    unk504, and actionDelay in cases 6/16 and 4.  Case 36's actionDelay countdown
    makes none: an earlier test jumps into it, so the load is not
    reused and the fold is 3->1;
  - four entry tests of `for (i = 0; i < gNmeCount; i++)` (cases 44
    twice, 40, 42): loop copies the exit test, i = 0 turns `slt; beqz`
    into `blez`, and the slt's result is gone;
  - two element addresses in case 44, D_8029F398[unk12].x and .y, where
    the symbol is folded into the store's address (.z, where the
    symbol's register dies, makes none).
So three more slots need three more such folds in code that compiles
to the same instructions: a different RTL route to the same output,
not a different output.  None was found (unused scalars and the `--`
/ `-=` spellings measured earlier add nothing; on probes, an inline
function with six scalar arguments adds no frame, and one with a
struct argument, a struct result or a local aggregate adds frame only
with stores into it).  The other 24
bytes are not accounted for.  Three more such slots would fill the gap
exactly (13 x 8 = 104), and so would an aggregate the original
declared and never used; the instructions are the same either way and
the ROM cannot say which.  Declared here as bytes, not as variables.
```

### M4 -- playerStateUpdate, the head

```
Four evaluations of the jittered value, tested <0xA0, <0xC8,
<0xA0 (0x8016A278..0x8016A2F0): the macro clamp, as in case
33's writes to this slot.  All four reads are 0xC($s0) off the
block's unk04 anchor; $s1 = $s0+0xC is the store address,
made before the right-hand side is expanded.
```

### M5 -- playerStateUpdate, case PLAYER_STATE_PUSH:

```
One if / else-if chain, every arm storing gPlayer.gait itself.
The three arms that end with the store share one `sb $v0` at
0x8016B2EC (cross-jumping), each with its `li $v0` in a delay slot
(0x8016B18C, 0x8016B2DC); the other two store first and jump past
it (0x8016B234, 0x8016B2CC `j 0x8016B2F0`).  With the store first in
the three as well the function changes length (measured).
The `fv == 0.0f` arm comes ahead of the range tests: 0x8016B2DC is
`li $v0,2` AHEAD of `sh $zero`, i.e. the last arm falls into the
shared store with no jump.
```

### M6 -- playerStateUpdate, case 14:

```
One store with a clamp for a divisor.  fold distributes
the division into the conditional's arms (three div.d),
evaluates the numerator once ahead of them (the div.d by
$f20 in the delay slot at 0x8016C254), and the store's
address pseudo, made before the right-hand side, is the
`addu $v0,$s0,$zero` at 0x8016C24C: a copy of this
block's unk058.y anchor that the join block stores
through (0x8016C1B8..0x8016C2D8).
```

### M7 -- playerStateUpdate, case PLAYER_STATE_AIR:

```
The quotient is case 42's `w` (its horizontal length), not the
function-wide `fv`.  0x8016C84C divides into $f22 and 0x8016C870
negates it there with no call between, so the variable crosses a
call somewhere else; fv, hi, nearest and w are the four in $f22.
What picks w is the sqrt temporary: the ROM has it in $f14
(0x8016C824), and it takes its preferences from the variable it
is divided into (global.c expand_preferences).  Only w prefers
$f14, from `atan2Table(vec.y, w)` at 0x80170FB8.  With fv or
nearest the temporary is in $f2; with hi case 33 moves.
```

### M8 -- playerStateUpdate, case PLAYER_STATE_ON_BALL: (ODDITY 4)

```
ODDITY: single-use flag (accepted for now by the owner's ruling of
2026-11-26).  0x8016CD74 is `xori $v0,$s0,3; beqz $v0`.  mips.c
gen_int_relational emits the XOR only when the comparison's VALUE is
wanted; a branch on reg != const is `li; beq`, as at 0x8016CD24 for
-1.  Measured as li/beq, two words off: `if (prevGait != 3)`,
`!(prevGait == 3)`, `3 != prevGait`, `prevGait - 3`, `prevGait ^ 3`,
`(s8)prevGait != 3`, `(prevGait != 3) != 0`, `(prevGait != 3) == 1`,
`(prevGait == 3) == 0`, `!!(prevGait != 3)`, `(prevGait != 3) & 1`,
`prevGait != 3 ? 1 : 0`, `prevGait != gPlayer.gait`.  Byte-identical to
this: the flag computed before the store, and
`(prevGait == 3) != (gPlayer.gait == 3)`.  The ROM requires a value;
which of those three spellings it was is not decided.
```

### M9 -- playerStateUpdate, case PLAYER_STATE_LEDGE_DROP:

```
One compound assignment with the macro clamp.  0x8016D474 copies
the compared unk070 ($f2) into the += operand ($f6), the three arms
add into a fresh $f0 and one store at 0x8016D528 goes through the
unk0D8 loaded for the test ($v1), while the clamp's second
evaluation reloads everything (0x8016D4D0).
```

### M10 -- playerStateUpdate, case 30:

```
The += comes FIRST: ROM 0x8016D654 `la $a0,D_8029F9B0` + lwc1/swc1
0($a0), with unk058.* and flags absolute.  cse1 anchors a symbol at
the first member address it sees in the block, so unk034.y has to
be the first gBall member referenced; written after the
zeroing it comes out absolute.
```

### M11 -- playerStateUpdate, case 31:

```
The height difference and, below, the distance are ONE variable, and it
is not this case's own: the ROM keeps both in $f22 (0x8016DB4C,
0x8016DCE8), a call-saved register, although neither value crosses a
call here, and copies the sqrt result into it (`mov.s $f22,$f2`) rather
than computing it there.  A variable of this case's own that holds only
the distance is tied to the sqrt temporary and the copy disappears (the
section is then a word short); one that holds both keeps the copy but
is given a call-clobbered register.  It is the function-wide float,
which crosses calls in cases 1 and 20.  With it in $f22 the coordinate
temporaries fall into the ROM's registers by themselves ($f20 z, $f24 x,
$f26 60.0).
```

### M12 -- playerStateUpdate, case 31:

```
Scale, double y, add to one actor, clear y, subtract from the
other (0x8016DBCC..0x8016DC3C: vec.y is stored three times).
The ROM fixes: z scaled last, the doubling straight after the
scale, x and y added before z, every add before every subtract,
x subtracted before z.
```

### M13 -- playerStateUpdate, case 31:

```
Member stores, and that is why the ROM RELOADS all six coords
below (0x8016DC74..DCA4): a member's address is a pseudo set
inside this block, so when cse skips the block
(invalidate_skipped_set) the store's address "varies",
nonscalar is promoted to all, and every memory value is
dropped.  A scalar global store has a constant address and
leaves them cached.
```

### M14 -- playerStateUpdate, case 31:

```
y LAST, z before x.  The .y addresses are the cse anchors (first
referenced, in the 60.0 test: $a0/$v1 at 0x8016DB34).  When cse1
rescans this join block on its own, a .y access re-teaches it the
anchor's constant (REG_EQUAL on the fresh address pseudo) and any
sibling read AFTER it is rewritten to the sibling's old address
register -> 4($a0) instead of the ROM's absolute load; x,y,z and
every other order with y early does that.  x,z,y keeps them
absolute but swaps $f6/$f8 for the x and y differences.
```

### M15 -- playerStateUpdate, case 33:

```
No locals.  Each store's address pseudo is made before its right-hand
side (`la $a0` at 0x8016DF04, `addiu $a2,$a0,0xC` at 0x8016DF40, the
second related to the first by cse), and because the conditions read
gPlayer.unk50C from memory the conditional may not use the MEM as its
target (expr.c safe_from_p) -> one store per statement, after the join.
With unkE4 copied into a local first the MEM is the target and each arm
stores for itself (measured).
```

### M16 -- playerStateUpdate, case 33:

```
The two arms are separate copies down to the call; jump2 merges
only the tail from `addu $a1,$a0` (0x8016E680), which is where
arm 1's `j` lands.  One assignment per member, in x, y, z order:
the ROM has a single `swc1 ,0x3C($sp)` on each path (0x8016E6A4),
and flow.c drops a first store only when no MEM is read before
the second (last_mem_set), so `vec2.y = a; vec2.y = vec2.y + b`
leaves two.  The other five orders differ in registers.
blend / blendb: `mtc1 $v0,$f8; cvt.s.w $f8,$f8; div.s $f8,$f8,$f0`
in both arms is local-alloc tying the conversion to its
destination, which needs a pseudo confined to one basic block.
One variable set in both arms goes to global-alloc ($f10).  Two block-local variables and no variable at
all (the quotient written twice in the call) give the same
bytes.
```

### M17 -- playerStateUpdate, case PLAYER_STATE_TAKE_BALL:

```
The two positions go to VDOT as addresses.  ROM 0x8016E794..A8
hoists &gBall.pos ($s0) and &gPlayerActor.pos ($a0, with
&gPlayerActor derived as $a0-0x34), reads .x through them and .y/.z
ABSOLUTELY inside the loop: an address taken explicitly is a pseudo
whose constant cse1 knows, so x stays (mem (reg p)) and y/z fold to
constant addresses in find_best_addr.  Direct members would read
0/4/8 off one hoisted register.  (This site had two block-local
pointers until the shared macros existed; the bytes are the same.)
```

### M18 -- playerStateUpdate, case PLAYER_STATE_SLIDE:

```
VSCALE, with the vector's address as its operand: plain
members cannot give the ROM's 0($s0) / absolute /
absolute here (measured: the function changes length).
.z already has an address pseudo from the sqrtf test,
and when cse1 rescans from the label after that test a
plain `.x` access ahead of it turns `.z` into 8($s0)
(measured; z-first orders keep it absolute but emit z
first).  Through the taken address no member address
pseudo is created, so y and z fold to constants.
```

### M19 -- playerStateUpdate, case 44:

```
The element through its address again.  0x8016F1BC: `la $v1`
sits between the first shift and the rest of pick*12, and the
three members are 0/4/8 off the sum.  As an lvalue the base
is put in a register before the index is scaled;
`p = &D_8029F398[pick]` scales first and sched1's LUID
tie-break then emits the `la` last.  Plain
`D_8029F398[pick].x` is three instructions longer (measured).
Three sites in this function reach an array element this way
(two here, one in case 40); a macro or inline taking the
element's address would explain it, and the ROM cannot say
which.
```

### M20 -- playerStateUpdate, case 44: (ODDITY 3)

```
ODDITY: `pick` IS READ UNASSIGNED on one path (accepted for now by the
owner's ruling of 2026-11-26).  When the first test above fails and
D_8029020C is NULL neither arm runs and nothing has assigned pick.  The
ROM does exactly that: 0x8016F050 `bc1f 0x8016F16C`, 0x8016F16C..74
`lw $a2,D_8029020C; beqz $a2,0x8016F228`, and 0x8016F228 is
`bltz $s6,0x8016F360`, the loop's entry test on pick's register.  $s6
is written at 0x8016F160 (first arm) and 0x8016F1B4 (second arm) and
nowhere else outside case 1; on this path it still holds whatever the
caller left in it.  An initialisation of either kind (`pick = -1` ahead
of the tests, or an else arm) puts an instruction where the ROM has
none.
No `if (pick >= 0)` around the loop either: 0x8016F1B8 branches to the
entry test at 0x8016F228 instead of past it, which thread_jumps would
have done had `i = 0` not stood between the label and the test.
```

### M21 -- playerStateUpdate, case 44:

```
VADD with the player's position as an address, as in
case 34 (the else arm below matches with plain members).
ROM 0x8016F29C..2C0 reads all three player coords
ABSOLUTELY inside this loop.  A taken address does that in
a loop WITH a call: cse1 folds y and z to constant
addresses, and loop.c's single-use replacement (loops with
calls only) folds the one remaining use of the address
into x.  Direct members would hoist the anchor and read
0/4/8 off it.
```

### M22 -- playerStateUpdate, case 44:

```
0x8016F3F0: every access refolds `lui 0x802A; addu $at,$at,$s0` with the
0x80299700 base in the %lo, so $s0 is the byte INDEX, not a pointer --
the C indexes the array directly rather than walking a pointer. And
0x8016F408 recomputes unk030 + 10.0 AFTER the call, so it is not a
named temp.
```

### M23 -- playerStateUpdate, case 40:

```
No pointer local shared by this call and the test at 0x8016FFD8: the
ROM has unkDC in $a1 here and in $a0 there, and one variable is one
register (as one `cx` it conflicted with $v0..$a3 across both uses and
went to $t0).  Written in place at both, as case 41 writes the same
record; a local at either site alone is byte-identical.
```

### M24 -- playerStateUpdate, case 40:

```
0x8016FCAC..0x8016FCE4: the index is loaded first, scaled, the ActCol
pointer added to it, and three words copied from +0x58 off the sum.
That is the element reached through its address, as case 44 reaches
D_8029F398's; `unk058[gPlayer.rideSphere].unk00` adds the other way round and
ten instructions differ (measured).
```

### M25 -- playerStateUpdate, case PLAYER_STATE_LOCATE:

```
vec = the platform's position - the player's, by VSUB with both as
addresses: in the object loop the ROM hoists the ADDRESS of the
player's .x ($a3, `lwc1 0($a3)`) and the VALUES of .y/.z ($f4/$f6),
which a taken address gives and direct members do not.  It is
written out at every site of the loop (fifteen): the ROM's single
copies at 0x801709E4 / 0x80170D4C / 0x80170D98 are what
cross-jumping leaves of them.
```

### M26 -- playerStateUpdate, case PLAYER_STATE_LOCATE:

```
0x80170418..28: `lh unk18` after the multiply has
started, `addiu -0x30` on it, then the subtraction.  The
difference has to be a value of its own, made inside the
expression: without the assignment fold reassociates it
to `- unk18 + 0x30` (five instructions differ), and as a
statement of its own the load comes first (eight).  dd is
not read again; what the original had here (a variable
used in code that was since removed, an inline) the ROM
does not say.
```

### M27 -- playerStateUpdate, case PLAYER_STATE_LOCATE:

```
One chained assignment of the macro MAX: the ROM makes the call
twice (0x801704A4, 0x801704F4), once for the test and once
for the value, and stores unk18 through one register and
unk1A through a copy of it (0x801704D8 `move $s0,$s1`).
1.0 is in the variable that is $f20 everywhere in this case
(`mov.s $f12,$f20` at both calls): with the literal at both
calls the function is two instructions shorter (measured).
16.0f is a literal, shared by cse1 in a set-once temporary,
which is why sched1 puts its load last before the first jal
(0x8017049C).  With the chain the other way round
(unk18 = unk1A = ..) two instructions differ (measured).
```

### M28 -- playerStateUpdate, case PLAYER_STATE_LOCATE:

```
0x80170A24..0x80170DD4.  An if / else-if chain on
gGameState[0].level, the subtraction written out in every arm:
 - the `else` label after `unk018 == 6 && unk01 == 1` has two uses,
   so cse1 starts a new block at 0x80170BC0: unk01 and plat->unk018
   are re-read there, and the two 6s stay separate constants;
 - `unk01 >= 2 && unk01 <= 3` is a range test on the s8 itself
   (fold's range_test): QImode load `lbu $a0`, `addiu -2 / sltiu`,
   and `unk01 == 6` then sign-extends $a0 (sll/sra 24);
 - the two leading tests are separate ifs: each body then follows
   its own conditional jump, loop.c moves both out of the loop
   (absolute loads) and jump2 merges them at 0x801709E4;
 - gSaveSlots[gSaveSlotIndex].unk04 is the SaveSlot member: expand
   gives (mem (plus sym+4 reg)) with no address insn to hoist, so
   only the `lh gSaveSlotIndex` leaves the loop ($t4);
 - the slot word is the shift operand itself, not a local: it is
   loaded after the shift count is computed, which is the order
   sched1 needs for 0x80170AE4..B00.
```

### M29 -- playerStateUpdate, case PLAYER_STATE_LOCATE:

```
The macro clamp, stored through the member (0x80170F04..F60):
unk0DC is loaded once ahead of the tests and each arm
stores through it; the tests are rate<0.2, rate<3.0, rate<0.2
again, in double, and the stored 0.2f and 3.0f follow the
two doubles in the pool (0x80108168..0x8010817C).
MAX(rate, 0.2) compares the other way round and does not
match (measured).
```

### M30 -- playerStateUpdate, the tail

```
The jitter goes through the function-wide float: 0x801714CC..D4 is
mtc1/cvt.s.w/div.s all into $f22, a callee-saved register the value
never needs (no call between its set and its use), as the head's
own jitter at 0x8016A14C.  Converted first, divided in place: with
`(f32)(..) / t` in one expression the conversion lands in $f0.
```

### M31 -- playerUpdate

```
The number of headings the turn at the foot is snapped to on level
0xE.  A variable: the ROM loads 8 into $s2 in the first call's slot
(0x80171944) and converts it at run time, 1,700 instructions on
(`mtc1 $s2` / `cvt.d.w` / `div.d`, 0x80173038); written as a literal
the quotient folds and the function is 1829 words for 1841.
```

### M32 -- playerRideUpdate

```
trackRot IS READ UNASSIGNED when the rotation track has fewer than two keys
(the ROM's own; landed under the standing ruling on uninitialised reads
the ROM performs).  The path: `bnez $v0,0x801762B0` at 0x8017611C, taken
for unk12 < 2, lands behind the `jal quatSlerp` at 0x801762A8, the
only instruction that writes sp+0x30..0x3F; `addiu $a2,$sp,0x30` at
0x80176330 then hands the slot to vec3RotateQuat.  func_80145298
(src/game/draw.c), the same search, has an else arm there that
uses the track's first key; this function has none.  Placements of an
assignment that were built, each against the ROM's 378 words:
  else { trackRot = <the first key's four floats>; }      389 words
  else { trackRot = D_801ED3D0; }  (the identity)         390
  trackRot = D_801ED3D0; at the top of the function       388
  trackRot.x = trackRot.y = trackRot.z = 0.0f; trackRot.w = 1.0f; at the top   384
Every one adds its own loads and stores; none can be free.
```

## Function notes moved in the second pass

### playerLockInput

```
The parameter is s16: the compare narrows it (sll/sra 16) and the store
writes the register as it came.  unk1C is a member: the ROM forms its
address once and reads and writes 0($a1); as a global of its own both
references are absolute (notes/nearmiss had this at 4/16 for want of the
object, which playerInit gives).
Non-static __inline: func_80173F6C has a copy with 0x14 substituted.
```

### playerFindEdge

```
edge is the edge turned a quarter (x = -dz, z = dx); rel is used three
times.  The skipped edge is a `continue`: with the body inside
`if (pl->unk58[i] != -1.0f)` the first branch is a plain `bc1t` with an
empty slot where the ROM has `bc1tl` and the loop's first increment in it
(144 words for 145).  d1 and d2 serve both the dot products and the two
lengths ($f20 and $f6 throughout).
```

### func_80173F6C

```
Starts the countdown in gPlayer.unk502: the player's velocity and the
held-actor fields are cleared, the hands go to state 2 and, unless a fixed
shot is running, the camera is pointed back at the player.
The range test on the game mode and the max-update of unk1C are
playerLockInput(0x14), open-coded: the 0x14 is in a register of its own ahead
of the test (0x80173FF0) and unk1C is addressed absolutely at both
references, where the same two statements written out here give
`slti`/`li` in place and are 56/59.
```

### playerDie

```
`kind` is s16 (sll/sra 16 at 0x80174188; src/game/worldobj.c declares it
s32 and passes a constant).  The max-update of unk1C in modes 4 and 5 is
playerLockInput(0x3C) open-coded, as in func_80173F6C.  The three ways are a
switch with the sound's call written in each: the ROM has the three
`jal sfxPlayAt` apart and the first arm's play-or-stop ahead of it.
```

### playerLoseLife

```
The decrement and its test are two statements: the ROM forms &gPlayerStats[PSTAT_LIVES]
once for the pair (0x8017481C) and reads the element again, absolutely,
for the test behind the join (0x80174850).  `if (--gPlayerStats[PSTAT_LIVES] == -1)`
is one word short (76 for 77).
```

### playerDrivePlats

```
Everything is read through gPlayerActor.col each time; the ROM reloads the
chain after every call and at every join.  The gear's id list is an array:
the test at 0x80174918 is of its address (`addiu $v0,$v1,0xC` / `beqz`).
```

### playerBallInReach

```
The `addiu $s0,$zero,0x14` in the slot of the state test is the
else arm's first statement, taken by reorg.
```

### playerScaleSize

```
The ROM keeps the 0.05 in $f6 from the first division to the second, across
the join behind the zero test.  cse carries a register over a block the
branch skips only when that block is an `if` with no else, so the default
is an `if` on a local; as a conditional expression the constant is loaded
a second time (41 words for 37).
```

### playerThrowHigh

```
The constant is in the variable before the ratio is multiplied into it
(`lwc1 $f20` then `mul.s $f20,$f0,$f20`, 0x80175470): written as one
expression, in either operand order, or with the ratio assigned first, the
quotient takes $f20 and the constant $f0 (36/41, five spellings).
```

### playerThrowLong

```
Both products are computed before the store to vel.y (one load of each
mass serves both), so they are two locals.
```

### playerMakeBallCopy

```
The pointer is a member and is read again from memory after every store
made through it.  The flags are an if/else: as a conditional expression
the two arms share one store and the function is six words short.
```

### playerCheckSlide

```
moved (position minus the position before, 0x801757A0..0x801757CC) is
computed and stored and nothing reads it; the three stores are the ROM's.
The last test is written `y > D_801EF474`: the plane's y is loaded first
(0x80175884); with the operands the other way round the two loads swap
(93/97).
```

### playerLetGoRide

```
unk4F0 is a member and so is everything read through it: the index is
recomputed from memory at each of the five uses.  The release is written
out, not a call of playerLetGo: that function lies above this one, and
here &unk58.y stays in $s0 for the store behind the call.
```

### playerGloveChangeUpdate

```
CHOICE, each measured byte-identical: the two halvings as VSCALE or as
three member statements; the eight zeroes behind actorLink as these
four statements, as one chain, or with unk84 and unk78 apart (one zero
register serves them all either way).  Decided by the ROM: the eased value
is one chain x, y, z from the left (x is stored in each arm and the y and
z stores are shared, 0x801768F8), and unk058[0].unk1C is stored ahead of
unk18.
```

### playerRestoreGlove

```
The scale is one chained assignment: z is stored first and one zero serves
all three.
```

### playerOnBouncyPlat

```
The `&&` is the ROM's own shape, not a stylistic choice: the "false" value
is materialised in the `beqz` delay slot, which is what short-circuit
evaluation of a boolean-valued expression produces.  The 0.0f comparand
comes from `mtc1 $zero` rather than from a pool literal, which is how cc1
spells the float constant zero.
```

### playerMakeFootprint

```
footprintInit returns a value here (`beqz $v0` at 0x80176D38);
src/game/water.c declares it void.
The five stores behind the call: all 120 orders were built and four are
byte-identical (the y first, unk8A last, unk2F not the last of the other
three); this is the first of them.  unk2F is read back from memory for the quotient
(`sb` then `lbu`, 0x80176D5C), and the quotient goes to a u8 through the
unsigned conversion.
```

### playerThoughtBubble

```
The second sprite is written with the loop index although the arm is
`i == 1`: the ROM reaches it as 0x4($s1), off the array's hoisted address,
three times (0x80177408..0x80177420); with a literal [1] the second and
third reference are absolute (109 words for 107).  The `sll`/`addu` ahead
of the test is loop.c replacing `i == 1` by a compare of the reduced
pointer, with the 1 it shares with the store to unk21.
```

### playerFootsteps

```
randInt is called with integers only here.
```

### func_80177888

```
The sprite's address is written at both calls: cse
shares it and it is formed in the `beqz`'s slot.  A pointer local assigned
ahead of the stores is 26/34 (the constant 1 and the size swap $v0/$v1).
```

### playerCanTakeBall

```
The positions go to PLANE_SIDE as addresses: the ROM hoists &unk34 of each
actor out of the loop, reads x through it and y and z as values loaded
ahead of the loop from their absolute addresses (0x8017729C..0x801772C4),
the pointer-operand row of the table in notes/playerStateUpdate/HANDOFF.md.
playerStateUpdate's case 34 is the same test with two pointer locals.
```
