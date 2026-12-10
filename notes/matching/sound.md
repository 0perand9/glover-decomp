# src/game/sound.c: what the ROM decided

Measurements and derivations moved out of the source in refactor step 2
(2026-12-10); the source keeps a one-line pointer where a construct needs one.
Parameter names below are the ones the source has now (step 2 renamed them
from argN).

## The object

Object 0x801779C0-0x80179810, rodata run 30 (pair 0x80108570), 17
functions. -O2, measured: no `addu $fp,$sp,$zero` in the object.

Lower seam: FILL, the single NON-ZERO word 0x00000300 at 0x801779BC.
playerToIdle's jr $ra is at 0x801779B4 and its delay slot is the zero word at
0x801779B8, so the slot is already spent; cc1's nop is always 0x00000000, so a
non-zero word above a spent delay slot is linker fill. Upper seam: FILL,
"24360000 00000000" at 0x80179808 -- a boundary find_boundaries.py cannot
see, because 0x24360000 decodes as `addiu $s6,$at,0` and its is_code()
therefore discards the fill. notes/MAIN1D_CARVE.md has both derivations.

The head of the .rodata run (rcsid run 30, ROM 0x9570..0x9780) is the
unreferenced "$Revision:" pair every source file in this ROM emits, written as
the two `#ident` lines it came from. cc1 puts them at the head of .rdata,
unlabelled and unaligned: 0x24 bytes, the ROM's (src/game/input.c has the
measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
everything in the file that emits rodata. Until this was done the pair was a
GLOBAL_ASM pragma for D_80108570.

## Data

- **.bss**, vram [0x802903C0, 0x8029042C), in the order include/sound.h
  declares it (address order; COMM_IN_ORDER keeps it). The pointer bank
  gMusicBank is four bytes and the ladder puts a four-byte variable on 4, so
  the word at 0x80290414 is something nothing references: four unknown bytes,
  the type not known. The word at 0x8029041C is the ladder's padding ahead of
  the 8-byte Song. notes/DATA_HIGH_EXTENTS.md has the extent.
- **.data**, vram [0x801EF480, 0x801EFC74), defined in the ROM's order
  (glover.yaml; notes/DATA_HIGH_EXTENTS.md has the extent's evidence,
  notes/STITCH_FREE.md the rules). The two bytes at 0x801EF48E are cc1's
  `.align 2` ahead of the pointer. gSfxSlotsPlaying, gCueCount and gCueTable
  became `static` in step 2 (byte-identical; symcheck finds them at their
  addresses).
- `.bss` statics are not possible here as the file stands: sound.h (which
  the .bss block's types come from) declares the block's globals above it,
  so a static in the block would be first-declared out of order
  (include/README.md, the .bss rule). D_80290414 therefore stays a global.

## The sound registry (gAmbSnds)

A circular doubly-linked registry with an embedded sentinel -- the idiom
notes/MAIN1F_CARVE.md documents. The node layout is not guessed: the
already-matching src/game/worldobj.c declares this very sentinel as
`extern AmbSnd gAmbSnds;` with prev at +0x00, next at +0x04 and sizeof 0x4C.
This object is the one that touches the count, and the count sits at
0x8029040C = 0x802903C0 + 0x4C, exactly one node past the sentinel.

The count MUST be a member of the same object as the sentinel. ambSndUnlink
references the count twice in one basic block and the ROM forms its address
as `lui`/`addiu` into $v1 and then uses `0($v1)` twice -- the `la` + offset
shape that cc1 emits for a struct member referenced two or more times in an
extended basic block. A bare `extern s32 D_8029040C;` gives `lw $2,SYM` /
`addiu` / `sw $2,SYM`: the same five words but a different five instructions.
The cc1 rule is tabulated in notes/TU_MAP.md under screen.c.

## gMusic is one record

The ROM forms `la $s0, 0x80290424` and reads 0($s0) three times across two
calls, and does the same for 0x80290420 around DMAMemory -- the
address-in-a-register shape cc1 gives only to a member of an aggregate.
Measured: with `extern u8 *gMusic; extern s32 D_80290424;` every one of
those sites is a symbolic `lw $a0, SYM`, $s0 is never used and the function
is 408/456. The two words also share one 8-byte slot of .bss between objects
that each occupy a slot of their own (0x80290410, 0x80290418, 0x80290428), so
the object is this pair and nothing wider is claimed for it.
src/game/sched.c declares 0x80290424 as `extern void *D_80290424;`; its one
reference cannot tell the two forms apart.

## Function by function

**ambSndUnlink** is `__inline`, and ambSndUpdate is what shows it. That
function unlinks a node with these same three statements, and there the count
is decremented through two symbolic `lui`/`%lo` macros, not through the
register this body uses out of line. Written out in place the three
statements give the register form in ambSndUpdate as well (328/337); a call
to this function, inlined, gives the ROM's (337/337).

**ambSndInit**: the chained sentinel assignment, and the ROM fixes its
direction. `prev = next = &sentinel` evaluates `next` first, so the store to
+0x04 precedes the store to +0x00 -- the ROM's order. The other way round
reverses the two stores. The empty jr $ra delay slot needs no device: the last
instruction is the second half of the `sw $zero, D_8029040C` macro, whose
cc1 length is 2, and MIPS's define_delay requires length == 1.

**musicPlay**: the 60 arms only pick a ROM range; the load and the start are
written once, after the switch. The ROM's arms are `la $a1` / `la $a2` / `j`
to one tail, i.e. two locals that the tail passes on, and their order in the
text -- 28..33, 1..27, 42..45, 34..41, 46..60 -- is the order of the case
labels in the source, kept. gMusicSong is read and written in one block as
two separate `lui`/`%lo` macros: a bare scalar.

**sfxPlayAt**: other files declared this `void sfxPlayAt(s32, Vec3f *, s32,
s32)`; the body says otherwise: $v0 carries the handle out on every path, and
sound, vol and pitch are each sign-extended from 16 bits (sll/sra 16) before
use. What the ROM decides about the locals:
- the square root is a statement of its own, not part of the subtraction:
  written as one expression the conversion of gSfxRange is evaluated first
  and has to survive the sqrtf() call in a callee-saved register (144/157
  LCS, $f24 saved). Whether it is assigned back to `dist` or to a local of
  its own the ROM does not say (157/157 both ways); `dist` is what
  sfxSlotUpdate does;
- the fall-off is built in two steps in one register (sub.s then div.s in
  place) and that same register later carries the pan, so they are one
  variable (`t`) assigned three times;
- `dist` is reused for the bearing, which has to outlive a call;
- the pan scale is the pooled double 0x40544AD13D509D71. That is not 255/pi;
  it is 255.0 / 3.141592654 to the last bit, the same nine-decimal pi the
  heading offset 1.570796327 is half of, so the source divided and the
  compiler folded;
- the volume passed to the player goes through `unsigned`, the
  compare-against-2^31 conversion, and is then masked to a byte: a (u8) cast.
  sfxPlayAtRadius has a plain trunc.w.s in the same place.

**sfxPlayAtRadius**: the clamp calls vec3Dist twice, once to test and once to
keep, which is what a MAX() of the usual two-evaluation kind expands to.
`dist` is a local and NOT `radius` reassigned, although both live in $f20:
the ROM keeps the 0.0f and the fall-off in $f14, a register no local would get
by default, and the only route to it is global-alloc's preference
propagation -- `dist` is copied to $f14 as angleDist's second argument, and
that preference passes to a pseudo whose set kills `dist` without conflicting
with it. The 0.0f copied into `dist` and `t = max - dist` both qualify. With
`radius` as the distance the zero conflicts with it (still live in the other
arm) and stays in $f2: 136/142 LCS.

**sfxSlotStart**: other files declared the three numeric arguments s32; the
body sign-extends each from 16 bits. `__inline`: ambSndAddAt and ambSndUpdate
each carry an open-coded copy. Both copies reach sfxSlotStop with a jal even
though that function is `__inline` too, because it is defined below this one.
The scaled volume is assigned back to `vol` rather than to a local, and it is
the copy in ambSndUpdate that says so: there the argument is loaded from
memory into $s0 and the scaled value comes back in $s0; with a separate local
it lands in $a0 (334/337). Out of line, and in ambSndAddAt's copy, the
parameter's first life is folded into the register it arrived in, so those two
cannot tell the difference.

**sfxSlotStop**: gSfxSlotsPlaying is a bare scalar: every one of its
read-modify-writes in this object is the two-macro `lw SYM` / `sw SYM` form.
`__inline`, not static: the body exists out of line and is also open-coded
inside ambSndStopAll and ambSndUpdate, field for field. The two callers above
the definition (sfxSlotStart, and ambSndAddAt through its inlined copy of
sfxSlotStart) reach it with a jal.

**sfxSlotUpdate**: one float does every job ($f20 throughout: distance,
fall-off, bearing, pan). The out-of-range block is written in both arms; the
ROM keeps the second copy and jumps to it from the first (cross-jumping). The
`max - f` and the division are written once, after the arms join. The ROM's
radius arm appears to skip them (bc1fl with the sub.s in its slot, straight to
the div.s) but that is reorg: the conversion of gSfxRange at the join is
redundant on that path, so the branch is threaded past it. Written inside
each arm the square root is folded into the subtraction and never reaches
$f20 (177/186 LCS).

**ambSndAdd**: the new node goes in front of the registry's first node, whose
address is read before the allocation (it sits in $s0 across the call). The
count here is two symbolic macros, not the `la` of ambSndUnlink, from the same
member declaration: this function has already formed &gAmbSnds in the block,
cse rewrites the count's address as that register plus 0x4C, and the sum folds
back to a constant address. `sound` is an int: the ROM passes it on without
the sll/sra pair, and stores its low half.

**ambSndAddAt**: `sound` and `vol` are ints and `pitch` is s16, measured over
the four combinations for sound and pitch: only this one gives the ROM's
$s3/$s4/$s5 for sound, pos and pitch (166/166; the others 60, 146 and 47).
`vol` is stored to slot.level as a whole word with no extension.

**ambSndStopAll**: the guard is in the source: without it the three clearing
stores of sfxSlotStop would run for every node, and the ROM skips them (beql)
when the node has no handle.

**ambSndUpdate**: `n` lives on the stack because the free takes its address;
`next` is read first for the same reason. The level scale is `/ 0x8000` on
the product, as src/game/game.c's RESCALE_SFX has it. `n->delay != 0 ||
n->delayRand != 0` is the ROM's single `lw` of the two adjacent halves.

**sfxPlay**: the u8 parameters are the ROM's `andi 0xFF` on each; the pitch
offset is divided in double, by a bare 10.0. `__inline` for the same reason as
sfxSlotStop: cueUpdate carries an open-coded copy of this body.

**cueReached**: `__inline`: cueUpdate carries two open-coded copies, and they
decide most of the spelling, because out of line several forms give the same
41 words:
- the result is `return 1` / `return 0`, not the value of the comparison:
  the ROM branches and loads 0 or 1 where an `==` used as a value would be
  xor/sltiu, and it loads gModeFrames once in each arm with the two compares
  cross-jumped into one tail;
- the tick count is assigned back to the parameter `pos`. A parameter that is
  never assigned is substituted into an inlined body as the caller's own
  expression; one that is assigned gets a register and a copy. With a separate
  s16 local the first loop of cueUpdate is short enough for loop.c to hoist
  the 0.8 into $f20, which the ROM does not do (166/185 LCS, a 0x48 frame);
- the sub-unit part goes through an f32 local (cvt.s.d before the add.s).
  Folded into the sum as a cast, the second copy in cueUpdate allocates $f0
  and $f2 the other way round (173/185). Whether `f` is computed before or
  after `pos * 20` the ROM does not say: both orders are byte-identical here
  and in both copies.

**cueUpdate**: the pan default is inside the argument list. sfxPlay's
parameters are never assigned, so the inlined body takes the caller's
expressions as they stand: the id is loaded where the arguments are
evaluated, ahead of the test on the pan, and the volume only where the body
uses it, after it. With the default applied in a statement before the call the
id load comes after the test. The test against -1 after a start reads the
entry that was just started, before the loop steps on.
