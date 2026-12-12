# platform.c: matching notes

Moved out of src/game/platform.c by the comment pass (2026-12-10): the carve's
evidence and the "WHY THIS SPELLING" measurements. Older text may use earlier
names (Plat+0x30's driver is PlatStr, the ObjRest is PlatRest, sp* locals have
names now); notes/names/world.tsv maps the symbols.

## The .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80290430,
0x80290654), in the order include/platform.h declares them (address
order; COMM_IN_ORDER keeps it): the rope table (Chain, include/platform.h)
and the platform list behind it, every gap the global ladder's
(notes/DATA_HIGH_EXTENTS.md).

## The object: carve, seams, optimisation level

Object 0x80179810-0x8017F200, rodata run 31 (pair 0x80108780), 23
functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.

Lower seam: FILL at 0x80179808, "24360000 00000000" after cueUpdate's
jr $ra (0x80179800) and its delay slot.  tools/find_boundaries.py does NOT
propose this boundary: 0x24360000 decodes as `addiu $s6,$at,0`, so its
is_code() accepts the word and rule 2 discards the fill with it -- the same
bug notes/history/BOUNDARY_CANDIDATES.md records for 0x8019A990 in main1f.  What
condemns it as code: splat labels the pair func_80179808 and there is no
0x03E00008 in it; it is the target of no j, jal or branch anywhere in the
ROM and no ROM word equals its address, so nothing can reach it; and $at is
the assembler's own temporary, never a source in compiled code.

Upper seam: 0x8017F200, where sched.c begins.  That seam emits no
fill at all and is proved by the optimisation level instead -- see
glover.yaml and notes/MAIN1D_CARVE.md.

## A comment for a record since moved to a header

One stop on an object's path.

## A comment for a record since moved to a header

What hangs off Plat+0x58, handed to blurAddSeg with two points; one
float of it is read here.  (src/game/worldobj.c's BlurTrail / `Blur` is 0x578
bytes of node with a count or a float behind it.)

## A comment for a record since moved to a header

What hangs off Plat+0x54: a scale the object eases towards, an armed flag,
a flag the rest of the game reads at +0x02 (platCrumbUpdate here,
src/game/player.c through gPlayer.unk508) and a saved position.

## A comment for a value since dropped (the zero vector)

the zero vector

## The .data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFC80,
0x801EFC88), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md). The byte at 0x801EFC83 is cc1's `.align 2`
ahead of the float.

The order the three Euler axes are applied in (src/game/actor.c's
eulerToQuat: `arg1[gEulerOrder[i]]` for i < 3); src/game/nmetype.c reads
it too, and include/platform.h declares it. This object does not read it:
it is placed here because it lies in this object's block, in front of
gPlatGroundMargin with no fill between, and a block starts on a 16-byte boundary
(notes/DATA_HIGH_EXTENTS.md).

## A comment for a declaration since dropped

collision-registry sentinel

## The .rodata run and its $Revision pair

The head of this object's .rodata run (rcsid run 31, ROM 0x9780..0x9960): the unreferenced "$Revision:"
pair every source file in this ROM emits, written as the two `#ident`
lines it came from. cc1 puts them at the head of .rdata, unlabelled and
unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
pragma for D_80108780. Behind the pair the
run is nothing but floating constants, pooled by the period assembler per
function in first-use order, so the functions below write theirs as plain
literals.

## platsUpdate

WHY THIS SPELLING:
- randInt's argument at the three jitter calls (0x80179A48,
  0x80179AA0, 0x80179AF8) goes through the UNSIGNED float conversion: the
  compare against 2147483648.0f, a second trunc.w.s and the `or` with
  0x80000000.  include/maths.h declares the parameter s32 (a CHOICE,
  notes/reconcile/EXCEPTIONS.md), so the conversion is the explicit (u32)
  here, as in ribbonDraw (src/game/light.c).  This is the second
  file that needs the unsigned one; without the cast the function is 387
  instructions for 423.  The other eighteen calls pass constants.
- The first walk is counted against the list's count and starts again
  from the head after each destruction, like the children walk in
  platDestroy.  Its successor goes through `next`: the ROM computes it
  into $a0 in both arms and moves it to $s1 in the loop branch's slot
  (419/423 assigning `o` directly).
- The second walk's pointer is a variable of its own: it is in $s0 where
  the first walk's is in $s1 (410/423 with `o` reused).
- vel is assigned the offset and then scaled in place, three statements
  each: the ROM stores each difference before it stores the fifth of it.
  Its y is then overwritten.
- The shake converts the integer to float before dividing by the double
  10.0 (cvt.s.w, cvt.d.s).

## platListInit

`prev = next = &sentinel` and not the other way round: the chain evaluates
`next` first, which is the ROM's store order (+0x08 before +0x04).

## platAdd

Insert at the head.  `&sentinel` is reached as `&count + 4` -- the single
`addiu $v1,$v1,4` after the count store -- which is the related-value
evidence that the count and the sentinel are one object.

## platUnlink

The test reuses the loaded `n->prev` as the value stored one instruction
later, which is why the guard is on prev rather than on next.

__inline, not static: platDestroy carries an open-coded copy, with the
count there as two symbolic macros where this body has `la` and two
`0($v1)` -- the difference notes/history/objects/sound.md section 2
describes for ambSndUnlink.

## platDestroy

- `o` has its address taken for the last free, so it lives in its home
  slot and is reloaded after every call.
- The children walk restarts from the head, with the counter back at 0,
  after each recursive call (the list has changed under it); the counter
  is zeroed where it is declared, at the very top of the ROM's body.
- In the loop over the 120 records the two guards index the array and the
  four tests go through `a`, the previous loop's variable: the ROM has the
  guards as symbol-plus-index and the tests as 0xD8 off a walking pointer.
  Indexing throughout makes the walking pointer &unkD8 itself (252/268).
- +0x44 is freed twice.  That is the ROM (0x8017A320 and 0x8017A32C).

## platStrUpdate

WHY THIS SPELLING:
- The 0.0001 is a double and loop-invariant, so loop.c hoists its one load
  into $f6/$f7 as the ROM does.
- The |x| test is the ternary `x > 0.0f ? x : -x` (the project's ABS idiom):
  with x a single-assignment local dead after the test, cc1 emits the in-place
  branch-likely `c.lt.s $f8,$x ; bc1fl ; neg.s` rather than the copy form.
- The interpolation step `(b[i]-a[i])/count` is written out IN BOTH the + and
  - arms: the ROM recomputes the divide in each arm (cross-jumped to a shared
  tail), which a single hoisted temp would not reproduce.
- `arg->drv->...` is respelled at each reference rather than cached in a
  local: the `if (cc==1)` branch splits the cse extended-basic-block, so the
  driver pointer is reloaded once per EBB (once for the step, once for the
  snap) exactly as the ROM does.
Scored 98/98 FULL MATCH.

## platCrumbUpdate

`t` is only the pointer the guards read through; everything after the
reset arm reloads o->unk3C at each use, as the ROM does.  The count is
compared BEFORE it is incremented (`slt` against the value loaded for the
guards, the sum stored from a copy), which is the post-increment inside
the test.

## platPathUpdate

WHY THIS SPELLING:
- The three countdowns are tested on the decremented value itself (`sh`,
  then sll/sra or sll of the same register): `if (--x == K)`.  A separate
  `x--; if (x == K)` reloads the member (446/469 with the item below).
- `act.unk74 = 0.0f;` is a statement of its own ahead of the chain that
  copies it into the velocity: the ROM stores `$zero` and loads the float
  back.  As the innermost link of the chain the zero is one register.
- `speed * sinf(angle)`: the path pointer is loaded before the call and
  its member after.  This cc1 treats sinf/cosf as built-ins, so
  preexpand_calls leaves them where they stand and the left operand is
  still an unloaded MEM when the call is emitted.
- The speed clamp is platWaterUpdate's, statement for statement.

## platFollowParent

`par = o->unk20` after the walk is a statement of its own.  The ROM's
entry test branches past that reload (it would be redundant there), which
is reorg threading the branch over an insn it can prove does nothing on
that path, not a second copy of the loop in the source.

## platSpinUpdate

WHY THIS SPELLING:
- `unk0C == 1 && unk0E == 0` is the ROM's one word load masked with
  0xFF00FFFF: fold merges the tests of the adjacent byte and halfword.
- `x < ABS(speed)` is the distributed form the ROM has (the compare in
  both arms of the sign test), the same macro as platSetupPlanes.
- The two stop angles are written out in full in both arms of the sign
  test; the ROM shares only the `+ unk30` tail, which is cross-jumping.
- The turn is stored in two places (after the `++`, and for a zero
  countdown): the zero arm stores through the Spin pointer the test
  loaded, the other reloads it past the `sh`.

## platOrbitUpdate

WHY THIS SPELLING:
- rel is two floats, not three: the frame has 0x18 bytes of locals with
  it and 0x20 with a three-float array or a Vec3f.
- The first loop tests `== 0` with the axis in the else arm (the ROM's
  `bnel` takes `axis = i` in its slot); the other way round costs a jump.
- The angle difference is a call in each of the four arms.  The ROM keeps
  two copies of `ang - unk14` and one of `unk14 - ang`, which is what
  cross-jumping leaves of four.
- With no parent the velocity is stored and then added to (two `swc1`
  to the same word in the ROM); with one it is a single expression.

## platMove

WHY THIS SPELLING:
- The corner probes change one coordinate at a time, so probe carries the
  other from the previous probe; each test is `a || b` on two float
  compares, which fold turns into the ROM's two flags and an `or`.
- `lim` is computed first and probe.y is assigned ahead of probe.x (the ROM
  loads the half height before its first store to probe).  Twelve orders
  of the five opening statements were built; this is the only one that is
  the ROM's (the next best, y / lim / x / z, is 225/235), and it is also
  what puts `par` in $s2 and &floorPlane in $s3.
- In the clamp loop `-=` and `+=` on the value just stored are what keep
  it in one register across the `par` test.  The second parent access is
  indexed (`addu $v0,$a1,$s2`) where the first walks a pointer; that is
  loop.c's own choice between two givs, with the source the same.

## platTurn

WHY THIS SPELLING:
- `tgt` is cleared ahead of the guard: the ROM has the zero in the guard
  branch's delay slot (863 LCS and a word long with it after the guard).
  As an initialiser or as a statement there is byte-identical.
- The acceleration is `+= MIN(d, acc)` / `-= MIN(d, acc)`: one load of
  the turn ahead of the compare and the add or subtract in each arm,
  which is fold distributing the operator over the conditional.
- The wrap is two conditional expressions, not two `if`s: the second
  builds its result in $f0 and copies it to d ($f20) at the join, which
  is what a conditional whose target appears in its own arms expands to
  (848/865 with both as `if`, 854 with only the first).
- `a`, the snap's intermediate angle, is not `d`: it never leaves $f0.
- `n`: the path's stop index is read once and kept ($v1) across the three
  stores to p0, which a byte member re-read through the pointer is not
  (854 LCS and four words long).  s32 and u8 are byte-identical.
- The two limit blocks are written out twice; the ROM has both copies.
- The 2.0f handed to vec3AccScaled twice sits in $f20 across the first
  call; that is cse keeping one constant, d being dead there.

## platUpdate

moved is written and never read: the ROM stores the three differences at
$sp+0x28 before squaring them.  The two vectors are BLK locals and take
their slots in declaration order, which puts the stop position (target,
handed to platFollowParent and platPathUpdate) first.

## platWaterUpdate

WHY THIS SPELLING:
- gGravity is 1.2f in main .data, referenced extern.
- sqrtf is a cc1 builtin: the call expands to an inline `sqrt.s` plus a
  NaN-path `jal sqrtf` (aliased to 0x801C4030 in hardcoded_syms.txt).
- The clamp stores len into unkF4 unconditionally, then inside the clamp
  divides unk1C by unkF4 three times (once reusing the live `len` register,
  twice reloaded): cc1-sn0001 at -O2 does not CSE the float divide, so the
  three `unk1C / unkF4` expressions each emit their own `div.s`, matching the
  ROM.

## platSetupPlanes

- The scratch triangle is a whole Poly of which only the corners are
  written: the ROM walks it from `$sp+0x10` with the corners at 0x10 off
  that, and the 0x78 bytes are what the frame has room for.
- Each ABS is evaluated twice, once for the test and once for the store
  (the ROM reloads the component and repeats the compare in between).
- lift is only handed on.  The call needs platBuildPlanes's prototype in
  scope for more than the argument's width: with the float in $a1 that
  register is set twice in the function, which is what stops sched1
  promoting the last loop's `lw $a1` over the `sll` beside it.

## platBuildPlanes

The vertex is indexed afresh for each component -- cse merges the three --
rather than through a pointer: `verts[k].x` adds base to the scaled index
(`addu $v0,$v0,$a0`), a pointer temp the other way round.

## platUpdatePlanes

The first arm writes each corner three times (copy, scale, move) through
memory, as platSetupPlanes does with its scratch triangle; the second
computes in registers.  Both are what the ROM does.

## platFind

Find the object with this id.  __inline, not static: platChainsUpdate below
carries five open-coded copies, and other files call it.

The key is s32 while the field is s16.  That is required, not cosmetic: an
s16 key would need narrowing, and the resulting sll/sra pair lands in the
loop-guard branch's delay slot, which stops reorg annulling the guard into
the ROM's `beql`.  The same mechanism is recorded in
notes/MAIN1F_CARVE.md.

## platChainsUpdate

WHY THIS SPELLING:
- Every search by id is platFind, open-coded: that function is
  __inline (it also exists out of line, for other files).
- A pull's component is `(&pull[n])->x`, not `pull[n].x`.  The ROM adds
  the scaled index and the array's address as index-then-base
  (`addu $v0,$v0,$s7`, nine such sites); a member of an indexed element
  expands base-then-index (444/453) and a pointer variable holding the
  array is worse (406 LCS).  Pointer arithmetic on the array is what gives
  it, and `(pull + n)->x` is the same tree.  The repeated index, reloaded
  for each of x, y and z, reads like a three-statement vector macro taking
  a pointer; the ROM cannot show the macro.
- The neighbour's slot is `id - 1 - first` and `id + 1 - first`; fold
  moves the constant onto `first` (the ROM's `first + 1`, then the
  subtraction).  Written `id - (first + 1)` it is 441/453.
- The outer counter lives on the stack (0x4D4($sp)) for want of a
  register; nothing in the source asks for that.

## platRestUpdate

The counter is a u8: the ROM masks it with 0xFF for the `sltiu 6`.  The
8.0f of the divide and of dir.x is one pool entry, loaded once into
$f20.

## platRestSequence

WHY THIS SPELLING:
- `d`.  At 0x8017ED44 the ROM converts the pooled DOUBLE 0.05 to float at
  run time (`cvt.s.d $f0,$f0`, the register the division beside it has
  just loaded) to fill v, and the pool has no float 0.05 there
  (0x801088EC 1.257f, 0x801088F0 the double, 0x801088F8 9.0f).  A literal
  assigned to a float is folded to a float constant by the front end
  (0.05, 0.05f and (f32)0.05 were built): that is a `li.s`, one pool word
  more and 856/857 LCS.  So the value assigned was a double the compiler could not
  fold when it parsed the statement, which is a variable: a local holding
  0.05, read here four times.  It is at function scope (declared in the
  block it is 850 LCS).  Whether the three divisions read it or repeat the
  literal the ROM cannot say; both are byte-identical.  The evidence, with
  every spelling built, is in notes/history/objects/platform.md section 6.
- `k` is one variable: the puffs' speed, then the 9.0f of the second
  actor's steering range.  Both are in $f20.
- The seven level tests are one `&&` chain; fold pairs them off into the
  ROM's three `and`s and a lone compare.
- Chained assignments store right to left, which is the order of every
  group of stores here (unk74 before unk70, unk84 before unk78, z before
  x) but one: on level 0x28 the scale is stored x, y, z (0x8017E7AC), so
  those are three statements.  As an `x = y = z` chain the scorer still
  reads 857/857, because it masks the three addresses; the linked build
  is 17 bytes off.  (`z = y = x = 0.5f` is the other spelling that gives
  the ROM's order.)
- `--t->unk02 == 0` tests the decremented value in its register.
- v = (d, d, d) is copied into the player's scale as an aggregate and
  scaled there, where the last block assigns 0.05f to the three members
  directly: the ROM has the stack copy in one and not in the other.

## include/platform.h: struct Plat

A platform: the level's moving, standing-on things. 0x180 bytes, and the
name and the size are the ROM's: it is allocated as
jalloc(0x180, 1, "Platform") (0x80182684, 0x80182808) and
jalloc(0x180, 1, "Plat") (0x8011C0DC). A node of the list at
0x802904D0 (PlatList below), what an actor's ActCol names in unk178[] as
the things it stands on, and what Player.unk4B8/unk4CC/unk4D0/unk508
point to.

Thirteen files had a view of it (as `Obj` in six, `Plat` in six, `NodeS`
in one, and three more per-function views in landload.c); platform.c had the
whole record and the evidence that AN ACTOR SITS AT +0x80: platDestroy
hands &plat->act to actorFree, which destroys an actor; the Quat
eulerToQuat and quatToMtx are given is that actor's unk9C; the
triangles are its unkE0 ("Plat_Plane", stored at +0x160: 0x801827A8); and
the sound slot at +0x164 starts on the byte the actor ends. So what some
files called a platform's unkB4 is act.unk34, and so on down the record.

THE BLOCKS THAT HANG OFF IT are named as the ROM names them: each tag
below is the allocation name landOpPlatAttach and its neighbours pass to
jalloc, without the underscore, with the size they ask for and the
store of the result. The blocks themselves are still defined per file
(under these tags), each file with the members it reaches.

THE LINKS. platAdd inserts a node n as n[0] = &sentinel,
n[4] = sentinel[4], sentinel[4][0] = n, sentinel[4] = n (0x80179EF0..
0x80179F10), so +4 runs newest to oldest from the sentinel and +0 oldest
to newest; most walks in matched code go through +0. Three files called
+0 `prev` and +4 `next`, three called +0 `next`, three `unk00`: the ROM
names neither, so they are unk00 and unk04 here, as the Actor's links are.
(The other names are by offset except where one name had most of the tree's
uses: `act` and `id`.)

## include/platform.h: struct PlatMvSpn

What hangs off Plat+0x34, "Plat_MvSpn" (0x40 bytes): three couplings to
other objects, each a factor and the id of the objects driven. This
object's turn times unk10 scales a velocity (unk00 plus the driven object's
own unk34) given to the objects with id unk14; its turn times unk18 becomes
the PlatSpin speed of the objects with id unk1C; and its movement along
unk28 times unk20 the PlatSpin speed of those with id unk24.
platform.c's Gear (whose description that is), landload.c's Rec40 (the loader, which indexes the two vectors
as f32[3]; `(&v.x)[i]` here, byte-identical) and player.c's
ObjGear. +0x0C is an array: player.c tests its address against
NULL (0x80174918) and reads [0] as an id; the loader memcpy's two bytes to
it. CHOICE of its length: two, all the room there is before the f32 at
+0x10 (player.c had four, running over it).

## include/platform.h: struct PlatSpin

What hangs off Plat+0x2C, "Plat_Spin" to its allocator (0x98 bytes,
jalloc in thirteen places in landload.c's loader): the
platform's own rotation state. A speed, per-axis "this axis turns" flags,
the angles this frame and last and the turn applied to each, either a
number of equal stops round the circle (unk0C of them, unk0D the next) or
an arc to swing through (unk14 either side of unk30), a countdown that
holds it at a stop (unk0E, reloaded from unk0A), and its sounds.
platTurn adds the rest: per-axis "seek the angle in unk5C" flags
(unk68) with an acceleration (unk1C) and a speed limit (unk2C), a spring
back to zero (unk18), limits either side of unk30 (unk28, or fractions of
unk24, chosen by the bits of unk10) and a damping factor (unk6C).
(platform.c's description.)
Twelve views in twelve files (Spin, Orbit98, View, PlatView, ObjSpin,
PlatSpin, two bare completions of the tag). What decided them:
 - +0x38..+0x5C are Vec3f: platform.c copies unk38 into unk44 whole;
   the files that had f32[3] index them, `(&v.x)[i]` here;
 - +0x04 is a union: landload.c copies it as one word, the others
   index its bytes;
 - +0x90 is a word: the loader stores an s16 into it with `sw`;
   platform.c passes it to sfxPlayAt's s16 parameter, which cc1
   narrows to `lh 0x92`, as Stop's +0x10;
 - +0x20 is an s32 counter (platform.c increments it and compares
   it, collide.c clears it);
 - the loader's +0x78..+0x86 are the SfxSlot's members, stores only; its
   other u16 views (+0x0A, +0x94, +0x96) are stores of what the other
   files read signed.
CHOICE of names: the typedef after the allocation and the tag, as
PlatCrumb; `sfx` as there.

## include/platform.h: platFind's s32 parameter

The parameter is s32 here, and that is forced rather than chosen.
src/game/landload.c declares this callee `platFind(s16)`, but
levelSetup passes an ordinary int loop counter with a bare
`addu $a0,$s0,$zero` and no truncation -- the s16 spelling makes cc1 insert
`sll 16 / sra 16` and the function comes out one instruction long (129/129
with s32, 51/129 with s16). The sibling is not contradicted: both of its
call sites pass a value loaded out of s16 storage, which emits the same
`lh` into $a0 whichever width the prototype has, so its own bytes do not
prove s16. (game.c)
