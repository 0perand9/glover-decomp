# src/game/water.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10). Each section is the
comment that stood at that place in the code, verbatim.

## The object

water.c -- vram 0x801B4010-0x801B6370, 12 functions, 9056 bytes.

Object 11 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA.  This object owns rcsid run 47, ROM 0xCAC0..0xCCC0
(vram 0x8010BAC0..0x8010BCC0).  notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and
0x8010BAE4 is referenced by waterActorUpdate -- the first
rodata-referencing function of this text range.  Reference closure over the
fourteen runs is exact in BOTH directions: across all 437 labels in main1f
not one function references two runs, and the runs' function ranges are
strictly monotonic and non-overlapping.

LOWER SEAM 0x801B4010.  FLUSH, AND THE ONE BET IN THIS CARVE. See the note below.

UPPER SEAM 0x801B6370.  FILL -- 12 bytes at 0x801B6364.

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

STATE: notes/history/objects/water.md.  All twelve functions are C;
waterActorUpdate with one construct that waits for a ruling, marked RULING
NEEDED at the function.

## The lower seam

THE ONE BET IN THIS CARVE -- 0x801B4010 vs 0x801B4030.

Run 46's last referencing function is ballShrink and run 47's first is
waterActorUpdate, which is 8 mod 16 and so cannot be an object start.  The
16-byte-aligned function starts in the window are exactly two,
waterListInit and waterAdd, and there is no fill at either: both are
flush.  check_boundaries.py reports SLOT for 0x801B4010.

0x801B4010 is chosen on the structure of the two functions.  They are the
init and the insert of one doubly-linked registry: waterListInit zeroes the
count at D_8029928C and points both gWaters and D_80299254 at the
sentinel, waterAdd increments that count and links a node in.  The
same init/insert pair opens object 1 of this very carve -- windListInit
(init of D_8029924C, setting D_80299244 and D_80299248) followed
immediately by windAdd (insert) -- at the head of the object, and
that object's head is record-proved by "@streamb".  Below the window,
ballShrink is called only from 0x801AECB4, 0x801AED4C, 0x801AFB30 and
0x801AFB68, every one of them inside ball.c, so the cut cannot go
any lower.

WHAT WAS TRIED AND DID NOT SETTLE IT.  D_8029928C is referenced by both
candidates and by freeLevel2 outside; gWaters by waterAdd and
three functions higher in water.c, but also by func_801AC2F4 and
bulletUpdateAll in bullet.c and by two functions outside main1f.  Those
are .bss globals, so crossing an object seam proves nothing about it --
unlike a rodata literal.  The member-vs-scalar codegen oracle that settled
screen.c cannot speak here either: waterAdd reaches gWaters
both as -0x3C($v1) off a D_8029928C base and as a bare %lo, and for a
member at offset 0 those two spellings assemble to identical bytes.
waterListInit's five callers are all in the `main` subsegment, so it is
non-static either way.

WHY THE BET IS CHEAP.  Neither waterListInit nor waterAdd references
any rodata, so whichever way it falls the rodata ownership of both objects
is unchanged and no other function's spelling is affected.  The cost of
being wrong is one 0x20-byte function sitting in the wrong file.  If a
contradiction ever shows up in ball.c or water.c, come here
first.

## The records

The registry's layout differs from the one src/game/wind.c owns even though
both lists are 0x40 bytes with the count at sentinel+0x3C: there the node's
links are at +0x34/+0x38, here they are at +0x00/+0x04. They are separate
record types in separate modules.

`struct ObjPlane` here is one of the 0x78-byte records Actor.planes points at
("Obj_Planes", src/game/landload.c's PolyInfo); its corners are a flat float
array in this file (owner ruling 2026-12-09: the local definitions stay,
notes/reconcile/EXCEPTIONS.md).

## .data and .bss

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F1B00,
0x801F1B18), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
the rules). The order of these lines is the layout.

The cap on the ball's upward step (waterActorUpdate), the particle kind
waterUpdate throws and the push it gives it.

D_801F1B0C: UNKNOWN. Four bytes nothing in the ROM references, 00 00 FF 00.
Defined as bytes because the variables behind them depend on them; the type
is not known.

gUnderwaterFogMin and gEyeUnderwater: the two bytes between them are cc1's `.align 2` ahead of the s32.

.bss: the one word at 0x8029FA70 (underwaterUpdate's shake phase).

Refactor step 2 made every one of these `static` (each used only in this
file), byte-identical (objcheck sections and functions equal,
symcheck 0 moved).

## Rodata run 47

THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 47, ROM 0xCAC0..0xCCC0,
declared as a ".rodata, water.c" subsegment in glover.yaml.  So a
function here writes its floating constants as ORDINARY C LITERALS and
fixup_asm appends them to that function's pool in first-use order with no
alignment, which is what the period assembler did; never as an extern,
which would make the constant a MEM instead of a CONST_DOUBLE and move it
to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
the rodata runs", has the mechanism.

The head of the run is the unreferenced 0x24-byte "$Revision:" pair every
source file in this ROM emits, written as the two `#ident` lines it came
from: cc1 puts them at the head of .rdata, unlabelled and unaligned
(src/game/input.c has the measurement).  Everything below is in
ascending rodata order -- inside an owned block the order of the units in
this .c is the order of the bytes.

While waterActorUpdate, the first rodata-carrying unit here, was a pragma the
pair had to be a pragma too (D_8010BAC0): asm_processor splices a
pragma's .s in ahead of everything cc1 wrote, so as `#ident` the pair
landed behind that function's pool and the object's .rodata came out
eight bytes long (measured 2026-12-07 as 520 for 512, the run's four fill
bytes then still a unit of this file).  With the function in C the
section is the run's 508 bytes, 0xCAC0..0xCCBC, unchanged from what the
pragma gave.

## waterActorUpdate

Status (refactor step 2): `Actor *g = &gPlayerActor;` landed on the blanket
instruction (README.md, "Landed on a blanket instruction") and HANDOFF.md's
rulings of 2026-12-09 leave it open (func_801B4078 there, waterActorUpdate
now). The code carries a one-line pointer here. In the text below, "RULING
NEEDED" is that construct.

What a surface does to an actor inside its box (waterTestActor calls it every
frame, waterUpdate for the kind-0xD records, platWaterUpdate in
src/game/platform.c): classifies it (stats unk09 = 1 above, 2 afloat, 3
under, 4 for an actor with flag 0x200000), adds the current, damps it,
splashes, lifts a floater and, on the way out, bleeds off the vertical
speed. Every literal of its pool comes out of this source in the ROM's
order (25 entries, 0x8010BAE4..0x8010BB78).

RULING NEEDED: `Actor *g = &gPlayerActor;`, a block-local pointer assigned at
the head of the "ball or type 4" block and read ONCE (the second read of
the same member, two lines down, is the plain global).  A single-use local
holding an address is on the contract's forbidden list.  THE ROM SHOWS
THAT THE TWO TESTS OF `a == &gBall` IN THAT BLOCK DID NOT EXPAND TO
THE SAME INSNS; WHICH STATEMENT MADE THEM DIFFER IS NOT RECOVERED.  This
local is one of two single-use address locals that each give the ROM's
bytes (the other: `Actor *ball = &gBall;` declared in the block and
read by the second compare only); neither leaves an instruction, a
register or a frame slot the ROM could show, so it cannot say which, if
either, the original had.  Without any such statement the function is
531/535: `j` for the ROM's `bne $s0,$a1` at 0x801B47EC, and the ball's
address in $v0 for $a1 at 0x801B47D0..D8.

WHAT THE ROM SHOWS (0x801B47D0..0x801B47F0)

    801B47D0  lui/addiu $a1, gBall
    801B47D8  beq   $s0,$a1, 0x801B47F4     a == ball: straight to the mode test
    801B47E0  lh    $v1,0x20($s0)
    801B47E4  bnel  $v1,$v0, 0x801B486C     not type 4 either: the else arm
    801B47EC  bne   $s0,$a1, 0x801B4820     a == ball AGAIN, same register
    801B47F4  ...mode test...

Three facts: (1) the ball's address is in one register across both
compares; (2) the second compare is there at all, although on the only path
that reaches it the first one has just failed; (3) the first branch goes
past the second compare.

WHY THAT NEEDS A STATEMENT IN FRONT OF THE SECOND COMPARE

Read from the -da dumps (`.jump`, `.cse`) of both bodies:

 - toplev runs thread_jumps() before cse1. With `if (A || B) { if (A &&
   ...` and nothing between the block's label and the second `A`, it walks
   back from both branches, finds `tmp = &gBall` on each side, reaches
   the label and redirects the first branch past the second compare. The
   label then has no user and is deleted, the second compare is reached by
   fall-through only, cse1 knows `a != ball` there (record_jump_equiv) and
   folds it into a jump. That is BODY B: `j` where the ROM has `bne`, and
   the address dead after the first compare, so it sits in $v0 (4 words).
 - with ONE real insn between the label and the second compare's operand,
   the backward walk meets that insn on one side and the previous jump on
   the other and gives up (jump.c, thread_jumps: "if either of these is not
   a normal insn ... we fail"). The label stays. cse1 carries its table
   over the skipped `|| B` test (-fcse-skip-blocks, the AROUND case), so
   the second `&gBall` becomes the first one's register -- fact (1) --
   but nothing is known about `a` at a label, so the compare stays -- fact
   (2). The second thread_jumps(), after cse2, then finds identical
   operands and redirects the first branch -- fact (3).

So the ROM's source had a statement there that compiled to an insn at
expand and to nothing by the end. A statement whose result is never used
is not emitted at all (measured: `st = a->unkD4;` unused gives BODY B's
bytes), so it assigned a variable that is read afterwards, and every read
folded away. What it was the ROM cannot say. Scored:

  BODY B, nothing there                                         531/535
  `Actor *ball = &gBall;` read by BOTH compares            531/535
       (same register on both sides: thread_jumps succeeds at once)
  `ball` read by the first compare, the literal in the second   535/535
  the literal in the first, `ball` in the second                535/535
  `Actor *g = &gPlayerActor;` read by the first mode test only    535/535  (BODY A)
  `g` read by both mode tests                                   533/535, 536 words
       (the second is behind a label; `g` survives in $a2)
  `Stats **gs = &gPlayerActor.stats;` read by both                531/535
  `Stats *st = a->unkD4;` read by the store in the 0.8 arm      533/535
       (the compare is right; `st` then holds $a0 across the reload at
       0x801B481C, which the ROM makes into $a0: lw $v0 / lbu 9($v0))
  `st` read by the unk09 test as well                           534 words, no reload
  the three tests restructured (nested, negated, one `&&`)      522..531/535
  `Actor *ball = &gBall;` declared INSIDE the block and
       read by the second compare                               535/535
  an inline `isBall(a)` (return a == &gBall) at BOTH       531/535
  the same inline at the first compare only, or the second only 535/535
  an inline `floats(a)` for the whole `a == ball || type 4`     523..525/535, 542+ words

Every byte-exact row is the same thing: the two tests of `a == ball` do
NOT expand to the same insns, so the first thread_jumps() cannot pair
them, and whatever made them differ folds away in cse. Written the same
way twice (literal twice, variable twice, inline twice) they always pair
and the second compare is lost. So the original spelled the two tests
differently, or had a statement between them; which, the ROM cannot say.
The `st` row is the only one that reads like ordinary code and it is two
words off. Nothing in the ROM shows an out-of-line `isBall`.
Revisited 2026-12-09: either test as a `?:`, and either operand order in
either test, give BODY B too (notes/BLANKET_REVISIT.md).

RESULT. No plain spelling is byte-exact, at -O2 or at -O3 (this object is
byte-identical at -O3 with its `inline` keywords deleted, so -O3 is a real
candidate for its flags; it changes nothing in this function, because the
object has no earlier function this one could have had expanded into it:
only waterListInit and waterAdd stand above it). Every plain row is
the same four words: `j` for the ROM's `bne $s0,$a1` at 0x801B47EC, and
the ball's address in $v0 for $a1 at 0x801B47D0..D8.
WHAT THE ROM REQUIRES, AND WHAT IT DOES NOT. Required, by the exclusion in
the section above and by these rows: the two tests of `a == ball` did not
expand to the same insn sequence. Not required: any particular statement.
The two byte-exact rows put a different single-use address local in a
different place and give the same bytes, and neither local leaves an
instruction, a register or a frame slot behind that the ROM could show.
So the ROM demonstrates a difference in kind between the two tests and
cannot identify the construct -- the same situation as `i += nv;` in
blurDraw, without that statement's resemblance to a neighbour.

WHAT ELSE THE ROM DECIDED (both bodies)

 - `t` for the lift is not `lo`: reusing `lo` moves the sum into $f20 and
   swaps lo and hi over the whole function (514/535);
 - the classification is an if / else-if chain storing in every arm. As
   one conditional expression the pointer is copied and the branches are
   the other way round (524/535); through an `s32 st` local the store
   reloads unkD4 (522/535);
 - inside `if (a == &gBall)` the ROM addresses the ball absolutely
   (0x8029F9A8, 0x8029F9D0, ...): that is cse folding `a->` once it knows
   what `a` is, not a second spelling. Behind the labels at 0x801B46BC and
   0x801B481C it is back to 0x58($s0);
 - waterRipples's fourth argument is `(s32)(a->unk30 / 8.0f + 1.0f)`
   converted back (trunc.w.s / cvt.s.w at 0x801B439C);
 - actorTopPlane (src/game/ball.c: the plane of the four in unkD8 with
   the largest second float) hands back a pointer that goes straight to
   vec3AccScaled as a vector: the planes open with their normal;
 - the offset `a->unk30 / a->unkD0->unk2C` is written out in both
   subtractions; through a temporary the two results swap registers
   (525/535);
 - `up` is three stores (x and z as `sw $zero`); the chain
   `up.x = up.z = 0.0f` builds the zero in an FP register (536 words).
   x, z, y and x, y, z are the same bytes;
 - randInt is called once, with the integer 10.

## waterSplash

The splash an actor makes crossing the surface at height y (waterTestActor
calls it on the frame an edge of the actor passes through): "Footprint"
particles from waterRipples at the actor's x and z, sized by its speed
unk68 clamped to 1..5, a sound for all but type 4 when that is 2 or more,
and pclRingRandom when it is 3 or more. An actor whose unkCC says -1 makes
none. A type-3 actor's size is half its speed; any other's is scaled by
unkD0's first float, at most 10, over 15.

What the ROM decided:
 - ABS is the macro, with the whole expression as its argument
   (src/game/collide.c has the same one): the ROM tests `0 < v` and
   negates in the slot of a bc1fl (0x801B4968, 0x801B4A3C). `v = ABS(v)`
   as a second statement is six words longer;
 - the first arm passes the clamped value without storing it, so the test
   at the foot sees the unclamped one there ($f0 into $a3 at 0x801B49E4,
   $f20 untouched) and the clamped one from the second arm;
 - `t` is not `w`: with one variable for both, five words differ. And the
   MIN is a statement of its own: written inside ABS's argument it is
   expanded twice (221 words);
 - pos is stored x, z, y: the ROM loads z ahead of the store of y
   (0x801B4930); x, y, z puts three words elsewhere;
 - `v + 0.0f`: the ROM adds a zero it has just built (mtc1 $zero,$f0;
   add.s $f2,$f20,$f0 at 0x801B4B60) and cc1 may not fold that away for a
   float. Without it the function is two words short. A tuning constant
   that was 0 in the shipped build is the likely source;
 - the foot is two nested ifs: `flag && v >= 3.0f` is two words longer.

## meshAnimateAll

Once a frame (src/game/main.c calls it): every actor of the list at
0x8026A148 standing on a type-12 plane has its unk26 eased toward 0x50 by
a factor of 2.5; every deforming mesh (MdlNode flag 0x20), in that list and in
the table gFgObjs, is advanced with meshWaveUv; and each registry
node with flag 0x200 and unk68 at rest pushes its own mesh back with
meshScrollUv, once per frame (the MdlNode's first word is the frame stamp).

The 2.5 is a double at 0x8010BBAC, 4 mod 8, straddling what spimdisasm
reads as waterSplash's last "double" (see symbol_addrs.txt).

## waterUpdate

The per-frame pass over the water (src/game/main.c calls it): runs the
emitter (weatherUpdate) and underwaterUpdate, then
 - every actor of the list at 0x8026A148 with planes and a period unk23
   throws, every unk23 frames, one particle from a random corner of a
   random plane, pushed out from the eye at 0x8028F8E0 by D_801F1B08;
   and every actor's "wet" flag (stats unk09, which waterTestActor reads
   back) is cleared, and the one of gPlayer.unk518's actor too;
 - every surface of the registry moves its level toward unk34 by a quarter
   of the difference, at most 1 a frame, keeps its box 25 either side of
   it and carries unk08 along; is tested against every listed actor that
   has flag 0x200010 and not 0x10000 (waterTestActor); and against each of
   the 120 records at 0x802A2000 that is in use and not of kind 0 or 0x15:
   kind 0xD is flagged (unk24 = 1) when it sinks through and always gets
   waterActorUpdate; any other gets the splash and pclRetire on the frame
   it crosses, kind 0x10 silently, and kind 0x14 pclRetire for as long
   as it is above the level.

What the ROM decided:
 - the random plane index is not a function-scope variable: the ROM keeps
   it in $s0 across the second call while the actor is in $s1, which is
   local-alloc handing a block-local value the first callee-saved register
   before global-alloc sees the actor. Assigned to the `i` the last loop
   counts with, the actor takes $s0 (274/331);
 - a corner is reached through the flat float array the plane record has
   in src/game/collide.c (`f32 unk10[21]`): j * 12 is added to the
   record's address and the 0x10 rides on the loads. As `Vec3f unk10[3]`
   indexed [j] the 0x10 is folded into the index (323/331);
 - the two splash calls are written out in each arm, as in waterTestActor,
   and differ only in the last argument: the ROM has one `jal` reached
   with $a3 = 0 or 1 from four places;
 - `e->actor.unk34.y > n->unk30`, that way round (0x801B5178 loads the
   record's y first);
 - the table's in-use byte is read off the table itself and everything
   else through `e`: the ROM has `lbu D_802A20E4($s1)` with the index
   scaled into $s1, then forms `e` in $s0. With `e` formed first the
   function is two words short; and the two guards are `continue`s, where
   one nested `if` over `!= 0 && != 0x15` tests them with and/beqz
   (327/331).

## pos = *(Vec3f *)&a->planes[randInt(a->model->root->mesh->count)].v[randInt(3) * 3];

VSUB (include/nmetype.h): every operand an address. The three
             * loads of the eye's position are absolute in the ROM (lui/lwc1
             * at 0x801B4EA0, 0x801B4ED4, 0x801B4EE4) inside a loop that has
             * calls in it; direct members give 0/4/8 off one register
             * hoisted out of the loop (330 words).

## waterRipples

Throws `count` "Footprint" particles up from (x, y, z), the i-th at
i * arg3 / 2 -- along `dir`, or straight up when the caller passes none.
What footprintInit's last five arguments mean is that function's to say
(src/game/shadow.c, still assembly); arg6 is compared with gTexAiRipple
and handed on, arg7 goes through sign-extended.

What the ROM decided:
 - the string leads this function's pool (0x8010BBC4, ahead of the 2.0f at
   0x8010BBD0): cc1 emits a string with the first function to use it, so
   waterWake's "Footprint" is this one;
 - `buf` is never used. The frame is 0xE8 and has 0x68 bytes nothing
   touches between `vel` (sp+0x20) and `pos` (sp+0x98); an aggregate local
   gets its slot when it is declared, used or not, in declaration order
   (actorInRange and quakeUpdate are the precedents). Its size is
   recoverable only as 0x61..0x68 and what it was is not. waterWake
   has the same 0x68 bytes, behind its two vectors;
 - `vel.x = vel.z = 0.0f`: the chain stores z first and from one register
   (swc1 $f22 at 0x801B538C/90, the zero hoisted out of the loop). Three
   statements give two `sw $zero` and no $f22, so the frame is 0xE0.

## waterFind

The parameter is s32, not s16, and the ROM proves it: with an s16 parameter
cc1 has to sign-extend it (sll/sra), the sll takes the delay slot of the
loop-guard branch, and the branch comes out "beq" instead of the ROM's
"beql" -- 4/14. With s32 the slot carries the zeroed return value, which on
the fall-through path would clobber the sentinel address the next
instruction copies into $a1, so reorg must annul and the beql appears.
Same mechanism as windFindNext in src/game/wind.c.

## underwaterUpdate

The underwater look, once a frame (waterUpdate calls it). The eye at
0x8028F8E0 is under water when it is inside a surface's box and below its
level; that is gEyeUnderwater, and the eye's own stats unk09 at the end. From
it: the fog colour, its near distance and the HUD's alpha are eased a
quarter of the way to the underwater values or back to the level's own
(D_8028D7E0); the music is ducked and filtered (sndSetFxMix,
sndSetVolume), the player now and then makes one of five bubble sounds
while under, the vector gViewUp sways about gViewUpRest on a 20-frame
wave started when the eye went under, the scrolling textures of the list
at 0x802991A8 are driven or put back to rest, and the two ambient colours
at 0x802991A0 are eased like the fog.

What the ROM decided:
 - every easing step is `d = cur - target; if (ABS(d) > 1.0f) { d = d /
   4.0f; cur = cur - d; }` with the ABS of waterSplash: the ROM tests
   `0 < d` and compares d or -d with its own 1.0f in each arm (two 1.0f in
   the pool per step). `d > 1.0f || d < -1.0f` is 666/697. `d / 4.0f` is
   assigned back first: divided in the subtraction the quotient is in
   another register (693/697), and the ambient steps use it twice;
 - the u8 members are converted from float as unsigned (the compare with
   2147483648.0f around trunc.w.s), the s16 fog distance as signed;
 - `dist` is an s16 local: loaded lhu and sign-extended where it is used
   (sll/sra at 0x801B580C). As an s32 the load is the extending one and
   the function is two words short. r, g and b are the same bytes as s32
   and as u8;
 - `gCamEye.pos.y - 0.0f`: a zero the ROM subtracts (sub.s $f0,$f0,
   $f20 at 0x801B5510, the zero hoisted out of the loop), as waterSplash
   adds one. Without it the function is two words short;
 - the bubble sound is a switch with the call written in every case: one
   `jal` behind five `addiu $a0` (0x801B5A00..0x801B5A24). An id set in
   the switch and one call after it is three words longer;
 - the music level for the dry case is an if/else with a store in each
   arm; as a conditional expression the value is in $v1 and the test is
   the other way round (693/697);
 - `v` is never used: the frame is 0x58 and the code accounts for 0x48.
   An aggregate local of 9 to 16 bytes, as in quakeUpdate
   (src/game/worldobj.c); what it was is not recoverable;
 - the jump table sits in the middle of this function's pool, at
   0x8010BC28, behind the literals used ahead of the switch: the order of
   use, as the guide says for cc1's `.rdata`.

## waterTestActor

One actor against one node of the registry: a box with a level surface at
height unk30 inside it (the callers walk gWaters with every actor that
can get wet -- func_801AC2F4 in src/game/bullet.c, platWaterUpdate in
src/game/platform.c). Inside the box the actor gets waterActorUpdate every
frame, waterSplash on the frame its top or bottom edge crosses the
surface, and, if the caller asks (arg2), waterWake while it straddles
it. Returns whether any of that happened or the actor's stats say so.

What the ROM decided:
 - waterSplash's first argument is the surface height, a float: the ROM
   never loads $a0 for that call, puts the actor in $a1, and keeps
   n->unk30 in $f12 through both compares of each arm;
 - the two crossing tests are an if / else-if with the call written in
   each arm. Each arm reloads y, the radius and the height (0x801B6014),
   which one `(A && B) || (C && D)` does not: cse follows the fall-through
   into the second half and shares all three (84/118). Cross-jumping then
   merges the two calls into the one the ROM has;
 - the early return is `return 0`, not `return ret`: the ROM zeroes $v0 in
   the delay slot at 0x801B5FD8 instead of copying $s1.

## waterWake

The ripple an actor leaves while it straddles a surface: every third
frame, and only within twice gViewFarSq of the actor at 0x8028F8E0, one
"Footprint" particle at pos + vel, lifted to the surface height y, sized by
the actor's horizontal speed clamped to 1.5..2.0, and fainter (0x32 against
0x5A) when the actor is nearly still. Called only by waterTestActor, which
passes D_801ED3E0 for q; arg2 is not used.

What the ROM decided:
 - the clamp is assigned back to the parameter. A parameter that arrives on
   the stack and is set once carries a REG_EQUIV note, and local-alloc
   doubles the live length of such a register (update_equiv_regs), which
   drops `speed` behind `y` in global-alloc's order: y in $f22, speed in
   $f24, nine words. The ROM has them the other way round, so `speed` is
   set twice. A separate local for the clamped value is 125/134;
 - `slow` is a signed char: the ROM copies it out of $s2 before testing it
   (addu $v0,$s2,$zero at 0x801B62F0). An s32 is tested in place
   (133 words), a u8 or a u16 is masked (andi);
 - MIN(MAX()) and not two `if`s: the ROM evaluates `1.5 < speed` twice
   (0x801B6244, 0x801B6288), once for each expansion of MAX's argument;
 - the two early returns, where one nested `if` gives c.le.s/bc1f for the
   distance test instead of the ROM's c.lt.s/bc1t;
 - `buf` is never used: the same 0x68 untouched bytes of frame as
   waterRipples, here behind the two vectors (sp+0x40..0xA8);
 - the 0.6f is the last literal of the object's pool; the word after it is
   fill (see the pragma below).
