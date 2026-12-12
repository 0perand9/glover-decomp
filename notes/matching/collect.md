# collect.c: matching notes

Moved out of src/game/collect.c by the comment pass (2026-12-10): the carve's
evidence, the data's extents and the measurements behind the spellings. The
source keeps what each thing does. Names in the older text may be the
previous ones (unk0D for Garib.state and so on); notes/names/world.tsv maps them.

## The object: carve, seams, optimisation level

collect.c -- vram 0x8018B310-0x8018E380, 20 functions, 12400 bytes.

Object 2 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA.  This object owns rcsid run 38, ROM 0xA600..0xA7D0
(vram 0x80109600..0x801097D0).  notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and
0x80109624 is referenced by garibGpRelease -- the first
rodata-referencing function of this text range.  Reference closure over the
fourteen runs is exact in BOTH directions: across all 437 labels in main1f
not one function references two runs, and the runs' function ranges are
strictly monotonic and non-overlapping.

LOWER SEAM 0x8018B310.  FILL -- 0x5C8B0200 at 0x8018B30C, see wind.c.
  tools/find_boundaries.py does NOT report this boundary: its is_code()
  tests only the primary opcode, so a word with a legal opcode and an
  illegal reserved field reads as code and the fill is discarded. The
  measurement and the proposed fix are in notes/history/BOUNDARY_CANDIDATES.md.
  collectAdd and collectFree are declared by hand in
  linker_scripts/symbol_addrs.txt: because the fill word ahead of them is
  not an instruction, spimdisasm gave up on the whole stretch and emitted
  0x8018B30C..0x8018B3B8 as one data blob.

UPPER SEAM 0x8018E380.  FILL -- the 4 bytes at 0x8018E37C are the SN record "?str".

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

Nothing here is decompiled yet.  The point of the carve is that it can be:
a function in an uncarved blob cannot be worked at all, because its object's
rodata ownership and its neighbours are unknown.

## CollectList gCollectList;

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80299290,
0x8029947C), in the order include/collect.h declares them (address
order; COMM_IN_ORDER keeps it). Owner by position: the block lies between
wind.c's wind list and spike.c's spike list, and this is the
only object with text between those two (notes/DATA_HIGH_EXTENTS.md). The
collectibles (0x104 bytes) end at 0x80299394; the two words follow; the
garib list goes on 8 by the global ladder. src/game/game.c reads the
first word as D_80299394[], the second as a scalar of its own.

## static s16 gGaribSparkle = 6;

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFD60,
0x801EFDB8), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
the rules). The order of these lines is the layout.

The particle kind a garib throws (pclSpawn's first argument, in
garibsUpdate and once more below) and the third argument of the
combo sound (garibCollected, beside the pitch; 0x8C in the plain call).

## WidgetDesc gGaribSprites[4] = {

The four garib kinds' sprites, indexed by kind (sprAnimStart copies one
into the garib's sprite): each names one of the particle textures through
a cast, as the ROM holds the record's address. include/screen.h
declares it.

## extern s16 gComboPitchStep;

The pitch step per combo (garibsUpdate). This object's last .data, and
NOT DEFINED: it ends at 0x801EFDBA, off a word boundary, in front of fill
("@Z.?se"), where a `data` filler cannot start; it stays in
main_data_r39z (the landload.c precedent).

## extern Spr D_80289320;

The HUD sprite src/game/screen.c and src/game/game.c call ScreenSpr
D_80289320; garibsUpdate reads its position's x and y (0x8028932C, +0xC).

## A comment for a declaration since moved to a header

A texture's two palette words, as src/game/game.c reads them
(Unk8029F458).

## A comment for a declaration since moved to a header

Actor.unkD8 as far as this file reaches into it: the contact records at
+0x58, src/game/player.c's layout.

## A comment for a declaration since moved to a header

the ball kinds' behaviour records

## A comment for a declaration since moved to a header

src/game/game.c's layouts. gSaveSlots[gSaveSlotIndex] is the current save
slot, unk11 its difficulty; gDifficulties[] is indexed by difficulty and unk02
is the score per extra life.

## A comment for a declaration since moved to a header

Three separate registries live in this object, all the same circular
doubly-linked shape light.c and wind.c recovered byte-exact:
the List's own first two words are the sentinel's links, so (Node *)&list
is a usable node and the list is never empty-pointer-checked.

The sentinel has to be declared as the whole Node rather than a two-word
stub, because `count` sits at the far end of it and the ROM reaches the
sentinel address by subtracting the count's offset from the count's own
address -- the "-0x100" at 0x8018B33C and the "-0xD8" at 0x8018B3E0. That
negative addiu only appears if the two are members of one object, so that
cse can treat the sentinel's address as a related value of the count's.

## A comment for a declaration since moved to a header

--- registry C: node 0xD8 bytes, count at +0xD8 -------------------------

## A comment for a declaration since moved to a header

The groups src/game/landload.c (Group/Node2) and src/game/player.c
(ONode/INode) walk: each carries an inner list whose sentinel is the two
words at +8, and every inner element holds a sprite whose position is the
element's position (+0x24 = unk18.unk0C).

## collectAdd

Appends at the tail. These two are the functions spimdisasm could not find:
the four bytes of linker fill ahead of collectAdd are not an instruction,
so it gave up on the whole stretch and emitted 0x8018B30C..0x8018B3B8 as one
data blob. They are declared in linker_scripts/symbol_addrs.txt.
collectAdd is non-static __inline: collectNew ends with an open-coded
copy of its body (0x8018DED8..0x8018DF24).

## collectFree

Unlinks, destroys the payload and frees the node. Non-static __inline:
collectsUpdate has an open-coded copy of the body (0x8018C0DC..0x8018C120).
jfree takes the
ADDRESS of the caller's pointer -- which is why the parameter is spilled to
0x18($sp) in the branch's delay slot at 0x8018B368 -- and is the same
free-and-clear helper light.c calls the same way.

## garibGpListInit

The chained assignment is REQUIRED by the ROM, not chosen for score. The
store to the member at offset 0 is "sw $v1, -0xD8($v0)", i.e. addressed off
the count's base, while the store to the member at offset 4 is a separate
lui/%lo macro -- and because a macro is two instructions that gas at -O1
will not split, it cannot fill the jr's delay slot, which is why the ROM's
delay slot here is empty and the function is nine words rather than seven.
All three plain two-statement orders were measured and all three give the
second store as "-0xD4($v0)", one instruction, which gas then moves into
the delay slot: count/prev/next 5/9, count/next/prev 4/9, prev/next/count
5/9. In "a = b = v" the outer assignment consumes the inner one's result, so
the address of `a` is materialised outside the sequence cse relates to $v0.
(The alternative that also reaches 9/9 -- declaring the +4 word as a
free-standing "extern NodeC *D_802993A4" while +0 stays a member -- is
rejected: garibGpAdd is byte-exact with it as a member, and two
declarations of one object in one TU is the move that got other candidates
thrown out.)

## garibGpAddGarib

The list alias `l` is read at five sites, and the ROM requires it: the
address &o->list is computed BEFORE the test (it is what fills the branch's
delay slot at 0x8018B494), which only happens if the expression is evaluated
outside the if. Spelled with every access as o->list.* the addiu lands after
the count increment and the delay slot stays empty, 4/14.

## The .rodata run and its $Revision pair

THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 38, ROM 0xA600..0xA7D0,
declared as a ".rodata, collect.c" subsegment in glover.yaml.  So a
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
Until this was done the pair was a GLOBAL_ASM pragma for D_80109600.  The
function pragmas that remain carry their own literals, and inside an owned
block the order of the units in this .c is the order of the bytes.

## vecSub

dst = a - b. A static inline, and not the three statements written out at
its two uses in garibsUpdate: there the ROM reads each component of the
ball's and the player's position by its own address (lui/lwc1 %lo, nine
loads from 0x8018BA58 on) and has no register holding the object's address,
which is what an inlined pointer parameter bound to a constant gives
(integrate substitutes the constant into every MEM). Written out as
gBall.pos.x and so on, cse shares one base register for the
object's members, loop.c hoists it and the function runs out of registers
(485/597 by LCS, `who` spilled to the stack); through a pointer variable
the x component stays on a register (564/597). Whether the inline also
returned the squared length the ROM does not say: that form is
byte-identical. It has no out-of-line copy in this object.

## garibsUpdate

The garibs' frame update, per group (registry C) and per garib in it.

gComboTimer is the combo timer and gComboCount the combo count: the count is
dropped when the timer runs out.

1. Every live garib (unk0D != 0; values above 1 count down to 1) records
   its squared distance from the camera, falls and bounces while its group
   is loose (unkD0 == 0) until the bounce is under half a unit, when it
   comes to rest (unk0D = -1), eases its size, and, for kind 2, sheds a
   circling particle a frame. The first garib of a group that is still
   falling carries the group's centre (unkC0.y) with it.
2. Unless both the player and the ball are further from the group's centre
   than unkCC, every garib at 1 or -1 is tested against the nearer of the
   ball (radius * 1.5, worth double with gBallState.kind == 6) and the
   player, and collected within radius + 15: the combo count goes up by
   one for the player and two for the ball, the score and the particle
   depend on the count (10, 20, 50, 100, then 500, times the multiplier),
   and a garib of kind 1 or 2 scores 500 and counts towards gPlayerStats[3].

What the ROM fixes that is not obvious:
 - `r` is one variable: the rest height looked up in the first pass
   (gGaribRestHeight[kind]) and the collecting radius in the second are both in
   $f22, and with two variables the second lands elsewhere (588/597).
 - the fall speed is clamped in an expression and then stored: the ROM
   has the -15.0 twice, as a double for the test and as a float for the
   value (0x8018B784, 0x8018B798), which is fold moving the conversion
   into the arms of `a > -15.0 ? a : -15.0`, and one store behind the
   merge (0x8018B7B0), which needs the temporary `vel`; assigned straight
   to the member there is a store in each arm.
 - `q`, the first pass's particle, is not `p`: the ROM uses the call's
   result where it is ($v0, 0x8018B99C) while `p` lives in $s1 across the
   second pass's calls; one variable for both is copied into $s1 here too.
 - `rPlayer` is read ahead of the comparison: 0x8018BB50 loads the
   player's radius between the compare and its branch and the taken path
   only copies it (0x8018BB60). Read inside the if it is one instruction
   short (586/597).
 - `best` is computed first and copied to `dBall` (add.s into $f20 at
   0x8018BACC, mov.s $f28,$f20 in the slot at 0x8018BADC).
 - READS OF UNASSIGNED LOCALS, each one the ROM's own. With
   gBallState.lostTimer set the ball block (0x8018BA58..0x8018BAE0) is skipped
   and `dPlayer < dBall` at 0x8018BB48 reads $f28 as an earlier garib left
   it; with the player in state 3 as well (branch at 0x8018BAF4) the
   radius test at 0x8018BB7C reads `r` ($f22) as the first pass left it,
   and `who` and `mult` ($s6, $s3) at 0x8018BBC0 and 0x8018BC6C likewise;
   and the fifth-garib test `best == dPlayer` at 0x8018BE0C reads $f24
   when the player block was skipped.

## collectsUpdate

The pickups' frame update, three passes.

1. Every pickup spins. unk10 is its timer: positive while it is being
   collected (it shrinks over ten frames, bursts, scores 300 and is freed,
   or, with a respawn time in unk12, starts counting up from -unk12), and
   negative while it is away (it grows back over the last ten frames and
   becomes collectable at zero; a pickup with no target size holds one
   frame short of that). A collectable one eases its size towards unkF8 and
   act.unk26 towards unkFC, by half the difference and at most 15 a frame,
   and sheds a particle a frame circling it.
2. Every collectable pickup within its radius of the player is taken:
   powerUpStart applies it at once when one of six conditions holds,
   otherwise the player goes to state 0x20 with the pickup's unk0E parked
   in gPlayer.unk556.
3. The fifteen power-up timers at gPlayerStats[5..19] run down, and
   powerUpEnd ends an effect when its timer reaches 1.

What the ROM fixes that is not obvious:
 - collectFree is open-coded at 0x8018C0DC..0x8018C120, its parameter
   spilled to 0x28($sp) for jfree as in the out-of-line copy, so it
   is `__inline` (not static) above, like collectAdd.
 - `f` is one float scratch for all three size computations and the
   brightness step. It is a single pseudo, so it gets the one register free
   at all its sites: the eased size is built in it from a load
   (0x8018C1C4, $f2, with the quotient in $f0), and that is why the two
   timer-driven sizes convert into $f2 as well (cvt.s.d $f2,$f0 at
   0x8018C0A4 and 0x8018C18C). With the eased size written as one
   expression of n->act.unkBC.x, or chained into the three members, the
   timer sizes convert into $f0 (354/366 and 358/366).
 - the act.unk26 step is converted to float in a statement of its own:
   0x8018C214 converts the step before 0x8018C21C converts act.unk26, and
   in one expression (`unk26 = (f32)unk26 - (f32)d`, or `-= (f32)d`) the
   left operand goes first (353/366 against 358). Which float it was held
   in the ROM does not say; reusing `f` and a variable of its own are
   byte-identical.
 - in the second pass the player's position is read through a pointer set
   at the top of the loop body. The ROM holds &gPlayerActor.pos in $s3,
   loaded ahead of the loop (0x8018C358), reads x through it (0x8018C398)
   and reads y and z by their own addresses (0x8018C3A4, 0x8018C3BC): that
   is cse folding `reg + 4` and `reg + 8` back to symbols while it knows
   what the register holds, which it can only do for a pointer set in the
   same block, and loop.c then moves the set out, which it only does for
   one outside the if. Spelled gPlayerActor.pos.x/.y/.z all three go
   through the register (335/366); with the pointer set inside the if the
   set stays in the loop (328/366).
 - the three position components are stored to `v` although nothing reads
   them back (0x8018C3AC, C4, DC): the body of vec3DistSq, written out.

## powerUpLoadModel

Shape of actorLoadModel (draw.c). The second actor tested is
gBallState.unk020, which mirrors the player's gPlayer.unk1F8: the one
loaded second is turned to face away from the other. Non-static __inline:
powerUpStart has four open-coded copies, and they are why the turned
angle is stored through `a` (see there). The three unkBC
stores are separate statements: the ROM stores BC, C0, C4, and the chained
form gives C4, C0, BC.

## powerUpStart

What the ROM fixes that is not obvious:
 - powerUpLoadModel is open-coded four times (0x8018C9F8, 0x8018CB40,
   0x8018CF0C / 0x8018D050 cross-jumped, 0x8018D214), so it is `__inline`
   above, and its two turn-to-face arms store through `a`: here the arms'
   tails are cross-jumped into one call and one store (0x8018CC3C), which
   two different global lvalues do not allow (832 instructions for 807).
 - the pick-up effect `func_801B760C(pos); sfxPlayAt(0x92, pos, 100,
   200);` is written in each of cases 3..6; jump2 merges the four tails
   (0x8018CCE0).
 - `default` shares the block of kinds 0..2 and stands last: the block is
   the last in the ROM (0x8018D1DC), behind case 14.
 - D_8028FBB0 and D_802902D0 are arrays of two (include/player.h has
   the evidence, which is this function's and powerUpEnd's).

## powerUpEnd

What the ROM fixes that is not obvious:
 - case 6, `col`: the ROM loads gPlayerActor.col once (0x8018D914), stores
   zero through it and loads the float straight back through the same
   register (0x8018D91C, 0x8018D920). That is a pointer held in a variable
   and the ROM shows it apart from any score: written
   `gPlayerActor.col->... = 0.0f;` and then read through
   `gPlayerActor.col->...` again the pointer is loaded twice (609
   instructions for 607), because a store through a pointer drops every
   structure member cse has in its table, gPlayerActor.col with it -- as
   the ROM itself does three instructions earlier, where the `sh` to the
   flags makes it reload the same pointer; and as the innermost link of the
   chain the zero is one register and nothing is read back (605/607 by
   LCS). The store-then-load is src/game/platform.c's `act.unk74 = 0.0f;`
   idiom (platPathUpdate), where the base is a parameter. What the ROM does
   not show is the variable's type: an `f32 *` to the member is
   byte-identical.
 - the trail actors are reset with an ascending loop; loop.c reverses it
   (0x8018D544). Written descending the counter and the offset are two
   registers.
 - cases 3 and 4: the order of the stores to unrelated objects is not the
   ROM's order of statements; these are the orders, of 12 and 120 built,
   that give it.

## gainLife

Extra life: lives up, flash the lives meter, two jingles. Non-static
__inline: scoreAdd open-codes it (with the lives address as a plain
%hi/%lo rather than the base register used here), and playerStateUpdate calls
this copy.

## include/collect.h: gGaribTotal is a scalar

A BARE SCALAR here, not D_80299394[1], even though the two are adjacent
words and levelEndSave needs the aggregate for its own neighbour. Spelling
this store as an array element costs gameInitFromSlot 14 words (104/118):
expand_expr sets MEM_IN_STRUCT_P on an ARRAY_REF, which defeats the
true_dependence exemption and lets sched1 pull the store above the two `lh`
loads. Different symbols at different addresses, so this is not a
contradiction -- the same per-TU divergence the file already records for
gInitials. (game.c)
