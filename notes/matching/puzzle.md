# puzzle.c: matching notes

Moved out of src/game/puzzle.c by the comment pass (2026-12-10): the carve's
evidence and the measurements behind the spellings. Older text may use the
previous member names (Action.unk0C for kind, ...); notes/names/world.tsv maps them.

## The object: carve, seams, optimisation level

puzzle.c -- vram 0x8018E660-0x80191120, 15 functions, 10944 bytes.

Object 4 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA.  This object owns rcsid run 40, ROM 0xA810..0xAA50
(vram 0x80109810..0x80109A50).  notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and
0x80109834 is referenced by puzzleNew -- the first
rodata-referencing function of this text range.  Reference closure over the
fourteen runs is exact in BOTH directions: across all 437 labels in main1f
not one function references two runs, and the runs' function ranges are
strictly monotonic and non-overlapping.

LOWER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658.

UPPER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114, 12 bytes.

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

Every function is decompiled.  The point of the carve was that it could
be: a function in an uncarved blob cannot be worked at all, because its
object's rodata ownership and its neighbours are unknown.

## Vec3f gPuzzleCamPos;

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802994A0,
0x80299698), in the order include/puzzle.h declares them (address
order; COMM_IN_ORDER keeps it). Every gap is the global ladder's: the
PuzzleList (0x54) ends at 0x80299504 and the array of a hundred words,
8 bytes or more, goes on 8 (notes/DATA_HIGH_EXTENTS.md).

## typedef struct CondSphere {

The shapes behind Condition.unk0C: a box (kinds 26, 28, 30; boxContains
takes it), the same record read as a centre and a radius at +0x18 (27,
29, 31), and an upright cylinder (32).

## A comment for a declaration since moved to a header

What conditionTest reads of a platform's parts (include/platform.h has the
tags; the layouts are src/game/platform.c's).

## A comment for a declaration since moved to a header

The pickup and garib registries of src/game/collect.c (its ListB and
ListC), as far as conditionTest walks them and actionDo sets up the
pickup collectNew hands back.

## typedef union Vec3fA {

A Vec3f read as three floats by index. THE ROM NEEDS THE ARRAY, and
conditionTest is where it shows: for `[i - 3]` on an array that is a
struct member, expand_expr adds the member's address FIRST
(`addu $v1,$s0,$v0` at 0x80190D5C, 0x80190DA4, 0x80190EE8, 0x80190F80),
because the index term (i * 4 - 12) is a sum and not a bare product when
it meets the base; through a pointer, as in `(&v.x)[i - 3]`, the C front
end has already moved the constant onto the pointer, the product stands
alone and goes first. Measured on that function: five pointer spellings
and a cast to `f32 (*)[3]` all give 1071/1077, an array member 1077.
So the original declared these three floats as an array, alone or beside
x/y/z. include/maths.h's Vec3f cannot say that (it is a plain struct
and the tree assigns it whole), so the array view is taken here; the note
at Actor.unk78 there lists this as open.

## A comment for a declaration since moved to a header

What actionDo reaches, each as far as it reads it. The registries
are the owning files' (the list types and their names are theirs:
src/game/worldobj.c's VentList and BuzzerList, src/game/sound.c's AmbSndList,
src/game/wind.c's List, src/game/game.c's ListC), cut down to the
members used here and padded to the owners' sizes.

## A comment for a declaration since moved to a header

Where the camera was last sent by action 19, and the frame it was.

## puzzleListInit

Two things the ROM forces here, both established by exclusion rather than
chosen for score:

 - the clearing loop must be a do/while with the index decremented INSIDE
   the subscript. The ROM carries two induction variables, the counter in
   $v1 and a pointer in $v0 stepping down by 4 in the branch's delay slot.
   "for (i = 99; i >= 0; i--) a[i] = 0;", the same as a while loop, the same
   with a separate pointer, and "do a[i] = 0; while (--i >= 0);" all give
   the indexed form "lui $at / addu $at,$at,$v0 / sw $zero,0($at)" with no
   giv at all: 2/9 each on the equivalent nmeClearTypeCounts.
 - the sentinel initialisation must be the chained assignment. The store to
   the member at offset 0 is addressed off the count's base (-0x50($v0))
   while the store to offset 4 is a separate lui/%lo macro, which gas at -O1
   will not split and so cannot move into the jr's delay slot -- hence the
   empty slot. Every plain two-statement order folds the second store into
   -0x4C($v0) and then into the slot. Same mechanism as garibGpListInit.

## The .rodata run and its $Revision pair

THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 40, ROM 0xA810..0xAA50,
declared as a ".rodata, puzzle.c" subsegment in glover.yaml.  So a
function here writes its floating constants as ORDINARY C LITERALS and
fixup_asm appends them to that function's pool in first-use order with no
alignment, which is what the period assembler did; never as an extern,
which would make the constant a MEM instead of a CONST_DOUBLE and move it
to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
the rodata runs", has the mechanism.

The two `#ident` lines below are the unreferenced 0x24-byte "$Revision:"
pair at the head of the run, the one every source file in this ROM emits.
cc1 puts them at the head of .rdata, unlabelled and unaligned
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe),
so they have to stay ahead of everything in this file that emits rodata.
Until this was done the pair was a GLOBAL_ASM pragma for D_80109810.
Inside an owned block the order of the units in this .c is the order of
the bytes.

## actionDo

Carries out one action of a puzzle: a->unk0C is what to do, a->unk0E what
to do it to (a platform id, a variable, a group), a->unk10 the value and
a->unk20 flag bits; the camera kinds (actionHasCamAction) carry a CamAction
instead. Kinds 11..42 other than 16, 17, 30 and 37 are things of their
own; everything else is done to every platform with that id.

What the ROM fixes, each read off it and not chosen for score:
 - the cases stand in the order of their code (0x8018EBEC on for the
   outer switch, 0x8018F850 on for the inner), which is not numeric.
 - `it` and `p` are two variables: the platform is in $s3 for the walk
   and the three unk78/unk7A/unk7C arms and in $s0 for the inner switch,
   copied at 0x8018F788. One variable cannot be in both (measured:
   1317/1339, the 22 words being the $s0 uses).
 - `r` and `q` likewise: the sound's pointer is in $s0 and in the slot at
   0x48($sp), whose address goes to jfree (0x8018EE00); the loop
   is tested on $s0 after that call has cleared the slot.
 - kind 0 with a negative id: a->unk10 is loaded once (0x8018EA30),
   stored to the speed and added to the height, so the stored value is
   what is added -- the chained assignment. As two statements the value
   is loaded again behind the first store (1340 or 1341 words built).
 - statement orders, where a load cannot have crossed a store:
   case 41 reads unk14.w[4] ahead of the fog copy (0x8018EC3C) and stores
   it behind (0x8018EC6C) -- sched can sink the store to a third global
   past a copy between two others, but cannot lift a load through `a`
   over it; case 14 reads unk10 ahead of the three scale stores
   (0x8018EEAC); case 29 negates ahead of clearing unk1B4 (0x8018F680);
   case 32 fills v as x, z, y (the second read of a->unk24, 0x8018F49C,
   is behind the store of v.x and ahead of that of v.y; of the ninety
   orders of the six statements only x, z, y for v is exact).
 - the registry walks are do/while with the test inside (bottom `bnez`
   at 0x8018EAEC and 0x8018EBB4), case 23's is a while (no bottom test,
   0x8018F3EC), and case 1's three-element loop is a plain for (a
   do/while puts the shift in the branch's delay slot instead of the
   annulled increment, 0x8018FA64).
The object builds the same 1339 words at -O3.

## conditionTest

Evaluates one condition. Kinds 18..35 are about the world: a script
variable against a value or against another variable (18..21; an id of
100 or more means gPuzzleVars[id - 100] against gPuzzleVars[value]), the
enemies of a group all dead or not (24), the player, the ball or the
camera inside a box or a sphere (26..31), the player inside a cylinder
(32), a pickup or a live garib of a group present or not (34), a power-up
running or not (35). Every other kind is about the platforms with the id
unk09, all of which have to pass: where a platform is on its path (0, 3),
how far a spinner or an orbiter has turned (1, 2, 4, 5), who stands on it
or touches it (6..17: the player, the ball, any enemy; each alone or
"this and not that"), and where it sits against its limits (22, 23).

What the ROM fixes that is not obvious:
 - `it` AND `p` are two variables. The ROM keeps the platform in $a2 for
   the call and the loop test and copies it to $s0 for the cases
   (0x801904BC, 0x801904D4, 0x80190FF0). With one variable there is one
   register (1076 instructions for 1077, in a do loop or a while loop).
   `while ((it = ...) != NULL) { p = it; ... }` is 1065/1077; testing
   `it == NULL` and returning at the top is byte-identical to this.
 - WHICH tests are joined with || and which are statements of their own is
   read off the ROM. A `return 0` reached by a jump shares the function's
   one `v0 = 0; j ret` block (0x80190430), and jump.c cannot merge the
   jumps to that block with each other afterwards, because the block's
   label did not exist when it listed the jumps: the ROM has such a tail as
   `b.. cont / move v0,zero / j ret / nop` per case (0x80190614,
   0x801906F4, 0x80190754, 0x801907B8, 0x80190E58...). A `return 0`
   falling out of its own `if` is an original jump, and identical ones are
   merged: cases 0, 1 and 22 share theirs (0x80190DB0). The same rule
   separates `if (a || b) return 1; return 0;` in cases 6..9 and 12..15,
   which the ROM keeps apart case by case, from nested ifs with a return
   in each arm, which jump.c merges across the cases (measured on a
   four-case reduction and on the first candidate here, 997 instructions
   for the ROM's 1077).
 - case 34 runs on into case 18 when its value is not 0..3: the inner
   switch's default is a jump to 0x80190158.
 - cases 22 and 23 index the positions through VEC_AT (see there). In
   case 22 the operand order of each of the four `!=` is the ROM's: all
   sixteen combinations were built and only this one is exact (c.eq.s
   comes out with the operands swapped for the two `[i]` tests and in
   source order for the two `[i - 3]` ones, 0x80190D84, 0x80190DB0).
