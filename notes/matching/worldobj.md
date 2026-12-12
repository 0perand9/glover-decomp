# worldobj.c: matching notes

Moved out of src/game/worldobj.c by the comment pass (2026-12-10): the carve's
evidence, the data's extents and the measurements behind the spellings.

## The object: carve, seams, optimisation level

worldobj.c -- vram 0x801B7B40-0x801BB710, 35 functions, 15312 bytes.

Object 13 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA.  This object owns rcsid run 49, ROM 0xCDB0..0xCF40
(vram 0x8010BDB0..0x8010BF40).  notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and
0x8010BDD4 is referenced by tipsUpdate -- the first
rodata-referencing function of this text range.  Reference closure over the
fourteen runs is exact in BOTH directions: across all 437 labels in main1f
not one function references two runs, and the runs' function ranges are
strictly monotonic and non-overlapping.

LOWER SEAM 0x801B7B40.  FILL -- "ta$5" at 0x801B7B34.

UPPER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704, 00000800 00000700 8C003F3F. The third
  word is "lw $zero, 0x3F3F($zero)".

WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
the first library rodata, and there are exactly fourteen object starts in
0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
Nothing is left over on either side.  A fifteenth game object hiding in
here would have to emit no stamp, and no stampless game object has ever
been demonstrated in this ROM.

-O2, verified for the whole subsegment and not inferred from a neighbour:
there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
uses.

All 35 functions are C.  blurDraw carries one store nothing reads,
landed under an owner ruling; the evidence is at the function.

What lives here: the hint-givers (Tip) and their text panel, the beams
(BuzzerNode), the launchers (VentNode), the screen shake (Quake), the blast, the
motion-blur trails (BlurTrail, "Blur" to its allocator) and the weather.

## The registries

Four registries, all the circular-doubly-linked-with-embedded-sentinel shape
this whole region is built out of. They differ in the node's size and in
where the count sits past the sentinel, and each difference is visible in the
codegen, so they cannot share a type.

## VentNode

A launcher: fires something of kind unk0C from unk38 along unk2C, on a
duty cycle of up to six on/off spans. The 0x70-byte layout is
src/game/game.c's; the members are read off ventUpdate.

unk0E and unk0F are two bytes -- ventUpdate tests and clears the first
with lbu/sb and divides by the second -- where both this file and that one
had carried a single unverified s16.

## BuzzerNode

The 0x80-byte layout is src/game/game.c's (SfxSlot at 0x58); the members
between are read off buzzersUpdate and buzzerUpdate.

## Quake

The timed shake quakeStart arms and quakeUpdate runs. One object:
quakeUpdate reads and decrements the countdown through a single
`la $v1` and 0($v1), three words, where a bare scalar -- which is how
src/game/nmetype.c, reading it once, has it -- costs four and never puts
its address in a register.

## gAmbSnds

gAmbSnds is sound.c's list of the same node type; this file
reaches its sentinel.

## Weather

The emitter state weatherSet fills in and weatherUpdate runs every frame.
One object, not thirteen scalars: weatherUpdate's spawn loop reads nine of
these members off a single hoisted register (0x802AAFE8, offsets -0xE..+2).

## The .data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F20F0,
0x801F2180), DEFINED here in the ROM's order (glover.yaml carves the range
out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
layout. A variable holding zero is in .data because the source gave it an
explicit `= 0`.

Set while a hint is being read (tipsUpdate stores 1 and 0);
src/game/game.c and src/game/input.c hold the player still on it.
include/worldobj.h declares it.

## extern u8 gWeatherDropSize;

Which of three sizes the next drop is (weatherUpdate). NOT DEFINED HERE:
it is a byte at 0x801F2180 and the next eleven bytes and the word behind
them (00004010, fill in front of cheat.c's .data at 0x801F2190) are
nobody's, and a `data` filler cannot start off a word boundary, so it stays
with them in main_data_r49z (as landload.c's s16 at 0x801EFD44 does).

## The .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802AA700,
0x802AAFEC), in the order include/worldobj.h first declares them (one
run in address order; the Makefile's COMM_IN_ORDER keeps it). Every gap
is the global ladder's (8 for 8 bytes or more, 4, 2) but one, at
0x802AA9D4.

## u8 D_802AA9D4[4];

UNKNOWN. The TipList above is 0xBC bytes and ends at 0x802AA9D4; the hint
table pointer behind it is at 0x802AA9D8, where the ladder (4 for a
pointer) would have put it at 0x802AA9D4. So four bytes nothing in the
ROM references lie between: an unused variable of four bytes or less, or
a TipList declared larger than its members (its type is shared and not this
file's to change). Defined as four bytes, the smaller claim; the type is
not known.

## tipAdd

The local `h`, read at four sites, is required, AND so is having the count be
a member of the same object as the sentinel. Both were established by
exclusion:

 - with the head spelled out at each of its four uses, cc1 reloads it
   through a fresh lui/%lo every time, 0/15;
 - with the count as a free-standing "extern s32 D_802AA9D0" and the local
   kept, sched1 hoists the count's load into the middle of the link stores
   and reorg then fills the jr's delay slot with the last store, 14 words
   against the ROM's 15 (5/15). Statement order cannot override it -- count
   first, count last and an explicit "= count + 1" all give the identical
   14-word schedule, the same shape as loadCommonModels's closed case.

As a member the count's load carries MEM_IN_STRUCT_P and so conflicts with
the stores made through Tip *, which is what pins it after them.

## The .rodata run and its $Revision pair

THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 49, ROM 0xCDB0..0xCF40,
declared as a ".rodata, worldobj.c" subsegment in glover.yaml.  So a
function here writes its floating constants as ORDINARY C LITERALS and
fixup_asm appends them to that function's pool in first-use order with no
alignment, which is what the period assembler did; never as an extern,
which would make the constant a MEM instead of a CONST_DOUBLE and move it
to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
the rodata runs", has the mechanism.

The two `#ident` lines below are the unreferenced 0x24-byte "$Revision:"
pair at the head of the run (cc1 puts them at the head of .rdata,
unlabelled and unaligned; src/game/input.c has the measurement). They
were a GLOBAL_ASM pragma for D_8010BDB0, the last standalone D_* unit this
file had; the other, the four bytes at 0x8010BE10, was tipPanelUpdate's
"\xA3" string and comes out of cc1 with that function.  Inside an owned
block the order of the units in this .c is the order of the bytes, so the
functions stay in address order, and the pair stays ahead of them.

## tipsUpdate

What the ROM decided:
 - `dir` is declared before `pos`. The first aggregate's address is never a
   pseudo and is formed again at each use (0x18($sp), three times); the
   second's is one, and lives in $s3 for the whole loop;
 - the level and the flag beside it are members of src/game/game.c's
   GameState. Both are read off one hoisted register (0($s2), 0x11($s2)); as two
   scalars neither is hoisted and the function is two words short;
 - in the heard arm the image is assigned before the two bytes. The other
   way round the 0x8C is at the head of the block and is what reorg copies
   into the conversion's `j`, where the ROM has the unk98 store.

## tipPanelUpdate

What the ROM decided:
 - `i` is zeroed at its declaration. Zeroed in the for's own first clause
   the entry test is folded to `p->unk18 <= 0`; the ROM compares the
   register;
 - in the reset block the first panel's position is set before the second
   panel's is cleared, and the third's after: the ROM loads 80 and 60 into
   $f6/$f8 ahead of 180 and 160 in $f2/$f4, and of the 24 orders of those
   four statements only this one (with the flag anywhere) gives that;
 - the clear is chained, so that one 0.0 in $f0 feeds both stores; written
   twice it is two `sw $zero`;
 - the scale is written 0x40 and then 0x400. Both pairs of stores are in
   the ROM;
 - the page's lines count with `line++` inside the call's argument, which
   is what puts the y step at the top of the loop.

## buzzerListInit

Chained, with `next` inner: see the note on footprintListInit in
src/game/shadow.c. Two plain statements make cc1 address one member off
the other and the function comes out a word short.

## clamp

A colour channel held to 0..255. The floor is applied to the s16 and the
ceiling to an int copy of it, and that split is what the ROM shows at each
of buzzerUpdate's three channels: mask the 16-bit value, sign-extend it
into a fresh register, compare and overwrite THAT. Both tests on the s16
itself give 324/442 there; on s16 temporaries, 435, three words long. An
int local in the caller per channel matches as well as this helper does;
the ROM does not say which it was.

## buzzerUpdate

What the ROM decided:
 - the segment count is MIN(MAX(len / 10.0, 5.0), 13.0) with the length
   spelled out in the macro argument: the ROM takes the square root four
   times, once per expansion, and pools 10.0 and 5.0 twice;
 - the flash is one chained assignment, blue innermost;
 - ribbonQueue's eighth parameter is signed. unk28 goes to it through an
   lh; with a u16 parameter that load is an lhu. The definition in
   src/game/light.c used to say u16 and now says s16: its own code only
   stores the value into a 16-bit member and is the same either way.

## actorTouchesSegment

`inv` and `t` are two variables. With the reciprocal kept in `t` until the
projection overwrites it the projection lands in $f0, not the ROM's $f4.

## ventUpdate

The ROM divides for the next span's index before it reads the current
span's length, which looks like a temporary and is not one: the three
statements in the obvious order, index advanced last, are what sched1 turns
into that (the same 368 words with or without a temporary, so there is
none). A zero-length "on" span restarts the cycle by calling this function
again, and returns without the tail call the other paths share.

## ventFindNext

The three searches below all take an s32 key even though the field is s16,
for the reason given on waterFind in src/game/water.c: an s16
parameter forces a sign-extending sll into the loop-guard branch's delay
slot and the beql degrades to beq.

## quakeStart

__inline and not static, as blurClear: it is open-coded at the end of
quakeStartAt. The three doubles are its own pool, at 4 mod 8, and are
written as the decimal literals they round from (2*pi and 3*pi to ten
figures); 2.0 really is pooled and divided by.

## quakeStartAt

What the ROM decided:
 - `lo = near - d; lo *= 0.2;` is two statements. As one expression the
   difference stays in $f0 and the distance goes to $f10; the ROM has the
   difference in the variable's own register and the distance in $f12
   (168/180 against 180/180);
 - the clamps are MIN(MAX(x, lo), hi), both macros on `<`. fold distributes
   the outer comparison over the inner ?:, which is the ROM's second test
   of `x < lo` after `x < hi` has passed (0x801B9AA8, 0x801B9AEC);
 - the tail is quakeStart open-coded.

This was one word short until tools/fixup_asm.py's pass 0a: `hi *= 5.0f`
lands in the delay slot of the first clamp's bc1t, the assembler hoists it,
and the ROM has the compare's nop ahead of it (0x801B9A80).

## quakeUpdate

What the ROM decided:
 - `v` is never used. The frame is 0x30 where the code accounts for 0x20,
   and an aggregate local is given its slot when it is declared, used or
   not; what it was, beyond 9 to 16 bytes, is not recoverable;
 - randInt takes a SIGNED int in this object: `amp` reaches it through
   a bare trunc.w.s, where the u32 of its definition in src/game/maths.c
   makes cc1 expand the float-to-unsigned sequence (13 words longer);
 - a vector is indexed by a random axis through the address of its first
   member, the struct form being what every other file matches these same
   objects with.

## actorWithin

__inline and not static: blastAt has it open-coded three times. Those
copies are also what decide how the result is spelled. `return *dist <=
range;` matches here just as well (44/44 either way), but inlined it builds
the flag in a scratch register and copies it, `bc1t` over a `li 1`/`li 0`
pair, where the ROM sets the caller's variable directly, `bc1f` over
`li 0`/`li 1`.

## blastAt

What the ROM decided:
 - the three distance tests are actorWithin open-coded, so that function
   is __inline, and its result is `if (...) return 1; return 0;` -- see
   there;
 - the first actor's velocity is cleared through a pointer. Cleared as three
   members of gPlayerActor, the y store comes out as 4($s0) off the register
   the x store uses; the ROM has y and z absolute and only x through the
   register, which is what cse leaves of `v->y` when it knows what `v` is;
 - "in neither mode 8 nor 0x15" is `(a == 8 || a == 0x15) == 0`. Spelled `!(...)`, fold
   turns it into `a != 8 && a != 0x15` and the two sltiu/or/bnez become
   sltu/and/beqz. An inline predicate would do as well; the ROM does not
   say which.

## blurClear

Clears a trail: no segment visible, every vertex the template. __inline
and not static: it exists at its own address and is also open-coded in
blurAdd, where the template is read through four absolute loads
instead of the hoisted register it gets here.

## The display-list macros

The display-list macros blurDraw is written with. gSPVertex is the
F3DEX one, through gDma1p: the ROM builds `(n << 10) | (16n - 1)` and masks
it ONCE to 16 bits (`andi 0xFFFF`). The later form masks the count to 6
bits and the size to 10 separately, which is not what the ROM has.

## blurDraw

Draws one trail: collects the live cross-sections of the ring, tail to
head, into this frame's vertex buffer, then emits them as a triangle strip
in batches of thirty vertices that overlap by two.

What the ROM decides:

 * The batch loop is for (;;) with the test first; a `while (nv > 30)` is
   rotated and tests at the foot.
 * `i`, the collection loops' index, is the batch index too ($t2
   throughout). A separate variable for the batch base scores 430/456.
 * The remainder block is INSIDE the loop: moved out behind it, cc1 loses
   the strength-reduced `nv * 16 - 1` ($t3) and the one 0xB1000000 the two
   triangle loops share, 441/456.

`i += nv;` in the remainder arm is a store nothing reads. It is here
because the ROM keeps `i` as a plain counter (`addiu $t2,$t2,0x1C` at
0x801BAE5C) and scales it at each use (`sll $v1,$t2,4` at 0x801BADE0 and
0x801BAEB4), where cc1 otherwise strength-reduces it into a byte offset
stepped by 0x1C0 (430/456). loop.c leaves an induction variable alone only
if it is set a second time in the loop, has two increments there, or has
one of its two uses outside it; the last is the 441 variant above, and a
second increment of 28 changes the immediate (455/456). So the original
assigned `i` once more inside the loop. WHICH statement did it the ROM
cannot say -- flow deletes the dead store before any code is emitted -- and
advancing the cursor past the vertices just loaded, as the other arm does
with `i += 28;`, is the reading taken. Owner ruling, 2026-11-26: "i += nv;
does seem like it would be added by a developer". Ten alternatives are
scored in notes/history/objects/worldobj.md.

The first arm looks unreachable: this object keeps both ring indices below
15 (blurStart, blurAddSeg and SEG wrap them), so at most fourteen
cross-sections and twenty-eight vertices are collected and `nv > 30` is
never true. It is in the ROM all the same (its 27-step loop tests at
0x801BAE4C, `slti $v0,$a3,0x1B`).

## blurRemove

__inline for the same reason as blurClear: blursUpdate has it
open-coded.

## blursUpdate

Fades every trail, and unlinks one whose unk577 has run past 10 (0xFF marks
one that is still being fed). The unlink is blurRemove open-coded: written
out here instead, loop.c hoists the count's address into a fourth
callee-saved register and the function comes out a word long.

## weatherUpdate

What the ROM decided:
 - each pair of equal s16 stores is one chained assignment, upper member
   inner. Four plain statements reload the colour byte for the second store,
   and it is the chain's extra reference to 0x400 that gets that constant,
   alone of the three sizes, hoisted into $s3;
 - in the two smaller sizes the scale follows the stores. Scale first, and
   sched1 interleaves the second multiply ahead of the first store.
