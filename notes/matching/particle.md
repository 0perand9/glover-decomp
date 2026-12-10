# src/game/particle.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10).

## The object

vram 0x801B6370-0x801B7B40, 10 functions, 6096 bytes. Object 12 of the
fourteen carved out of the main1f blob, which was the single largest uncarved
region in the ROM (235 KB, 23% of the code budget). The carve is derived in
full in notes/MAIN1F_CARVE.md; the short form:

RODATA. This object owns rcsid run 48, ROM 0xCCC0..0xCDB0 (vram
0x8010BCC0..0x8010BDB0). notes/TU_MAP.md's stamp oracle says a file's
literals begin at its "$Revision:" pair + 0x24, and 0x8010BCE4 is referenced
by pclInit -- the first rodata-referencing function of this text range.
Reference closure over the fourteen runs is exact in BOTH directions: across
all 437 labels in main1f not one function references two runs, and the runs'
function ranges are strictly monotonic and non-overlapping.

LOWER SEAM 0x801B6370. FILL -- 12 bytes at 0x801B6364.

UPPER SEAM 0x801B7B40. FILL -- 12 bytes at 0x801B7B34, "ta$5" -- a ".idata$5"
fragment.

WHY FOURTEEN. Fourteen rcsid runs sit between light.c's (run 36) and the
first library rodata, and there are exactly fourteen object starts in
0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs. Nothing
is left over on either side.

-O2, verified for the whole subsegment and not inferred from a neighbour:
there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
uses.

## Rodata

This object owns its .rodata run (declared as a ".rodata, particle.c"
subsegment in glover.yaml). So a function here writes its floating constants
as ORDINARY C LITERALS and fixup_asm appends them to that function's pool in
first-use order with no alignment, which is what the period assembler did;
never as an extern, which would make the constant a MEM instead of a
CONST_DOUBLE and move it to a different callee-saved FP register.
notes/MAIN1F_CARVE.md, "Carving the rodata runs", has the mechanism. Inside
an owned block the order of the units in the .c is the order of the bytes:
the functions are listed ascending by rodata address.

The head of the run is the unreferenced "$Revision:" pair every source file
in this ROM emits, written as the two `#ident` lines it came from: cc1 puts
them at the head of .rdata, unlabelled and unaligned, 0x24 bytes
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe). They
have to stay ahead of everything in the file that emits rodata.

## Data and .bss

.data, vram [0x801F1B20, 0x801F20E4), defined in the ROM's order (glover.yaml
carves the range out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md
has the extent's evidence, notes/STITCH_FREE.md the rules). The order of the
definitions is the layout. A variable holding zero is in .data because the
source gave it an explicit `= 0`.

- gPclTex: 38 records at 0x801F1B24 (`slti $v0,$s5,0x26` at 0x801B6534). The
  frames pointer is NULL in the ROM, and so is every count but the one
  texture whose count is given (11: four frames of "fardus", flagged in
  fixedCount not to be counted); pclInit fills the rest in at start-up.
  options.c points sprites at [33] and [34], and menu.c and game.c release
  every [i].frames (their Unk801F1B24 names only that member).
  PclTex members: frames (`sw` at 0x801B6470; indexed at 0x801B6508), count
  (`lh` at 0x801B63D4, `sh` at 0x801B6438), fixedCount (`lh` at 0x801B63C8),
  name (sprintf's %s: 0x801B63F8).
- gPclSprites: indexed like gPclKinds (`sll $v1,$a0,4` at 0x801B6920); it
  sits directly behind the 38 textures, whose records its entries point at.
  The pointer is a WidgetSub * (a frames pointer and a count, the head of a
  PclTex), so each entry names a texture record through a cast: the ROM has
  the record's address, 0x801F1B24 + k * 0x10, in the word (raw in the old
  blob; the four zero words of entry 4 are a kind with no sprite).
- gPclKinds: PclKind, 0x14 bytes, indexed by Pcl.kind. pclSpawn reads the
  first five members: actFlags into act.flags, life plus a randInt roll of
  lifeRand into life, radius into act.radius, damping into the damping.
  `next` is the kind a dying particle is replaced by (pclRetire); 0x18
  (PCL_NONE) means none.

.bss, vram [0x8029FA80, 0x802AA700): the particles' ActBeh records, one each
(120 * 0x50 bytes end where the pool begins), and the pool, 120 * 0x120
bytes, ending at 0x802AA700 where worldobj.c's block begins.

Refactor step 2: gPclOff and gPclKinds became `static` (byte-identical,
symcheck 0 moved). gPclBeh, used only here, stays global: the .bss block needs
particle.h's Pcl, so the header must come before it, and then the header's
`extern` for gPcls would be the first declaration and reorder the block if
gPclBeh were static (include/README.md, the .bss rule).

## Per function

- **pclInit**: `while (more == 1)`, not do-while: the 1 it is compared with is
  loaded in the else arm (0x801B63E8), which is where loop.c leaves the
  invariant of a loop entered at its test; a do-while's is hoisted to the top
  of the function. The last loop counts in `n`: its counter is in $s1 like
  the two frame counters, not in $s5 like `i`.
- **pclSpawn**: the four chained assignments are the ROM's store order (right
  to left): beh->damping before damping, inUse before unk22, life before
  timer, and the collision radii +0x1C before +0x18.
- **pclRetire**: `__inline` without `static`: pclUpdateAll has this body
  open-coded twice (0x801B6C6C and 0x801B7000) and the ROM has the function
  itself here as well, for the other files.
- **pclUpdateAll**: kind PCL_BURSTER's scale goes through a pointer: the ROM
  forms the scale's address once (lui/addiu/addu $v0 at 0x801B6D24) and
  reads and writes 0/4/8 off it. Spelled gPcls[i].act.scale.x like the
  velocity below, each of the six accesses is its own symbol-plus-index, nine
  words longer.
- **pclRingScaled, pclRing, pclRingRandom, pclBurst**: the 4.0f radius is a
  variable, not a literal in the loop: the ROM loads it (D_8010BD44 before
  `blez $s2` at 0x801B718C; D_8010BD54 at 0x801B73C0; D_8010BD60 at
  0x801B7510; D_8010BD80 before `blez $s3` at 0x801B77FC) BEFORE the
  duplicated loop-entry test, where loop.c never hoists a literal. Landed by
  owner ruling 2026-12-01 (HANDOFF.md).

## include/particle.h: Pcl

A particle, what pclSpawn returns: an actor, four bytes and a sprite, 0x120
bytes. draw.c's drawScene walks the pool by that stride and draws each record
whose inUse is set; water.c reads kind. The actor is shown by playerMakeBallCopy (was func_80175560),
which copies the ball's 0x50-byte ActBeh into the one at +0xD0, sets flags at
+0x28 and an owner at +0x2C and writes ActCol members through +0xD8; the
sprite by func_80177888, which passes +0xE8 to the sprite list's functions.
Ten views in nine files: Pcl in six, Rec120 in two, Obj120 and Obj. Five of
them had the actor's or the sprite's members flattened to their offsets in
the record. CHOICE of name: Pcl, six files; `act` is what three of the five
files that had the actor as an Actor called it.

| member | evidence |
|---|---|
| inUse | draw.c (the pool walk), platform.c, water.c |
| kind | `lbu` at 0x801B50D0 |
| life | nme.c: `sh` at 0x801962C4 |
| spr | player.c had it whole; the others by offset: +0xF8 is its pos.y (`lwc1` at 0x801298D4), +0x100 (`lh` at 0x8019C7BC), +0x114, and so on |

pclSpawn's prototype was read off the body while it was assembly: $a0 is
compared as a signed word (`slti 0x17` at 0x801B67E0); $a1 and $a2 are copied
whole, three words each, to +0x34 and +0x58 of the record (0x801B6894,
0x801B67C8); $a3 and the word at 0x38($sp) are kept whole; the result is an
element of gPcls[] (index * 0x120) or 0. Twelve files declared it, with five
return types.

## pclBurst's prototype (follow-up round, 2026-12-10)

The definition's `s16 kind` is the ROM's: with `s32 kind` func_801B7764
changes (the callee narrows the argument). Its eight callers (ball, bullet,
cameo, collect, game, levelcode, puzzle, nme) declare it `(Vec3f *, s32,
s32)` themselves. Measured: with `void pclBurst(Vec3f *pos, s32 n, s16 kind);`
in include/particle.h and every local declaration dropped, all 185 objects
are byte-identical (objcheck). The header line cannot land alone (it
conflicts with the callers' locals, which are groups B and C's files), so it
is staged as notes/patches/pclburst_footprintstep_prototypes.patch, to be
applied in one commit with the callers' side. Since group B's merge, ball,
bullet, collect, nme and puzzle declare `s16 kind` themselves; cameo.c,
game.c and levelcode.c (group C) still declare `s32 arg2`, and they are what
keeps the line out of include/particle.h.
