# src/game/camera.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10). Each section is the
comment that stood at that place in the code, verbatim, unless marked.

## .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8028F8E0,
0x8028FB9C), in the order include/camera.h declares them (address
order; COMM_IN_ORDER keeps it): the scene's eye, the camera behind it (on
8 by the global ladder: the word at 0x8028F9C4 is the ladder's padding on
this reading, see Camera in include/camera.h for the open question of the
base), and a word only src/game/input.c reads, which lies in this block
because no block can start at 0x8028FB98 (notes/DATA_HIGH_EXTENTS.md).

## .data

0x00 */ Vec3f n;
} Plane;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EEB70,
0x801EEBC8), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
the rules). The order of these lines is the layout; the pads at
0x801EEB7A and 0x801EEBAD are cc1's `.align 2`.

The camera's height and distance (include/camera.h declares them, with
the zoom step gCamZoom, 0..2).

The other .data comments: gCamZoomScale is the zoom factor of each step.
main.c rescales the three from gCamZoomScaleBase, and names them as globals of
their own (D_801EEB80; input.c D_801EEB84): offsets in
linker_scripts/hardcoded_syms.txt. D_801EEB88: UNKNOWN. Three words nothing in
the ROM references, 0.2f, 0.5f and 0.7f by their bytes; defined as what the
bytes say because the next table's address depends on them. Whether they are
three more elements of the zoom table the ROM does not show. D_801EEBA0: the
same. D_801EEBB0: a word nothing references, 20.0f by its bytes.

## D_801EEBC8 and D_801EEBC9

This object's last two .data bytes, 0x801EEBC8 and 0x801EEBC9. Until the
follow-up round of 2026-12-10 they were not defined here (they end off a word
boundary, in front of the debris "?is_bo") but placed as a piece of
src/sn/linker_debris.s; since the link's gap rule lets a piece start on any
byte, camera.c defines them (`u8 D_801EEBC8 = 0; u8 D_801EEBC9 = 0;`, its
last .data). ROM and symbols identical; the object's .data is 0x5A bytes
and func_801648E0's relocations point into it, so its objcheck line was
re-saved. rom.ld still names the deleted `.objdata.801EEBC8` piece (it
matches nothing; rom.ld is not this round's to edit).
Two u8 globals, not `u8 D_801EEBC8[2]`: camSwing reads, decrements and
writes each back by absolute address (0x801649A0/D4, 0x80164A00/18); as an
array the first becomes `la $a0` and two 0($a0) (520/536).

## Rodata run 28

The head of this object's .rodata run (rcsid run 28, ROM 0x84A0..0x870C):
the unreferenced "$Revision:" pair every source file in this ROM emits,
written as the two `#ident` lines it came from. cc1 puts them at the head
of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
They have to stay ahead of everything in this file that emits rodata. Until
this was done the pair was a GLOBAL_ASM pragma for D_801074A0.

## camInit

Sets the two camera records up from nothing: the scene's eye (gCamEye,
through camReset) and the camera's own actor, which starts at
(33, 30, -48) following the player.
The two records' addresses are formed separately (0x80162BE8, 0x80162C1C):
see the note at Camera.

## camReset

The defaults of the scene's eye and of the camera's state, shared by the
set-up above and whatever resets the camera on its own.
unk70 is 0x3E888889, the float nearest 4/15; the ROM gives the value and
not its spelling (0.2666667f is one bit higher). CHOICE.
The level is read as the member gGameState[0].level: its load at 0x80162DDC
stays behind the three stores through unkD0 that precede the test, where a
global of its own (`extern s8 D_801E7531`) rises above them (86/101).

## camFixedShot

Sends the camera to a fixed shot: the scene's eye goes to (arg0, arg1,
arg2), stopped, looking at *arg3, with arg4 as the velocity the look-at
point is led by. What it replaces (the two pointers, the mode, the eye and
the look-at point) is saved beside it for camUpdate to put back. arg5
is how long the shot lasts.
The four saves are in the one order of the 24 that gives the ROM's loads
and stores (measured); the velocity is one chained assignment (stores in
z, y, x order).

## camUpdate

The camera's update, once a frame: the scene's eye (gCamEye) follows
the look-at point at the distance unk000 and the height unk0F8.
 - a fixed shot (camFixedShot) counts down and what it replaced is put
   back;
 - button 13 steps the zoom (gCamZoom, three steps, into gCamZoomScale),
   or only makes a sound while gCamZoomLocked is set;
 - unk16C turns the eye sideways until its bearing is unk170;
 - the height follows the ground under the player (or under the ball, when
   the player's state is 3, 5 or 0x14): the eye's distance to a point one
   unit above the actor is compared with its distance to the point one
   ground normal away, so a slope facing the eye raises it (gCamSlopeRise);
 - mode 1 (unk130) glides the eye to unk134; otherwise it is pushed along
   its bearing to keep the distance, turned towards unk150 on request
   (unk14C), turned behind the player while he runs, and levelled.
 - while unk1C8 counts, unk160 (the height) grows towards 500, and with
   no ground under the player (unkCC->unk00 == -1) unk15C (the distance)
   halves down to 10; otherwise both come from the zoom step.

RULING NEEDED: `Plane *p = NULL;`, an initialised declaration whose value
nothing reads (first entry below). THE ROM SHOWS THAT THE PLANE IS A
SECOND PSEUDO, A QUANTITY OF ONE BLOCK, WHICH cse KEEPS ONLY IF THE
VARIABLE WAS ALREADY ASSIGNED EARLIER IN THE FUNCTION; WHICH EARLIER
ASSIGNMENT IT WAS IS NOT RECOVERED. The initialiser is the plainest
statement that gives the ROM's bytes, not a recovered one: a dead load
(`Plane *p = gPlayerActor.shadow->unk04;`) and `p = NULL;` as the function's
first statement give the same bytes. Same class as blurDraw's
`i += nv;`.

What the ROM decided (notes/history/objects/camera.md has the method):
 - `p` IS ASSIGNED BEFORE THE BLOCK THAT USES IT, and that is the only
   thing the ROM shows about the initialiser below: it leaves no
   instruction. The ROM has the ground plane in $s0, loaded straight into
   it for the NULL test at 0x801633C0, with &gCamEye.pos in $s1 and
   &sp30 in $s2. local-alloc hands out $s0 first, so the pointer was a
   quantity of the block 0x801633DC..0x80163488 like the two addresses,
   which a value tested two blocks earlier is not: it was a second pseudo,
   copied from the tested one. cse merges such a copy into the older
   register (cse.c make_regs_eqv) unless the new one's last use lies past
   the end of the path being scanned or ITS FIRST BEFORE THE START, i.e.
   unless the variable was already assigned earlier in the function. A
   later use keeps the copy but makes the variable global ($s2, 1257 of
   1292); an earlier one that flow can delete is all that is left, and an
   initialised declaration is the plainest. Without it: 1280 of 1292, the
   three registers rotated ($s2, $s0, $s1). As a statement `p = NULL;`
   it is byte-identical as the function's first and directly ahead of the
   `who` selection, and 1280 again directly ahead of the `unk130 == 0`
   test and at three places inside it (the path cse scans). WHAT the
   earlier assignment was is not recoverable.
 - The eye's position is read through VSUB: 0($s0) for x and absolutely
   for y and z at 0x801635F0, 0x80163680, 0x80163768/94 and 0x801637D8.
   Direct members are 11 words short.
 - 0x8016325C: the turn is `sp20.z = angleDiff(...)` and ABS(sp20.z),
   no local; through the function-wide `a` the test and the negate use the
   copy in $f4 (2 words).
 - 0x8016384C: the turn back to unk150 is a variable of its own (`b`, $f6
   where `a` is $f4), and `unk158 = unk150` is not the last of the four
   statements ahead of the call (five of the 24 orders give the ROM;
   CHOICE of this one). `b * 3.0f` is inside the MIN.
 - The two clamps of unk000 are MIN(difference, lim) with the difference
   written in place; `d` is a variable of its own; the last arm negates
   `a` in place.
 - The eight bytes at 0x50..0x57($sp) that nothing touches come without a
   declaration (cc1 reports vars= 72).

Status (refactor step 2): `Plane *p = NULL;` is now an owner ruling of
2026-12-09 (HANDOFF.md: "required in kind but not in letter", func_80162FF8);
the RULING NEEDED above is that construct.

## camPushOffWalls

Pushes the scene's eye off the walls it touches. The up-to-four contact
planes of its collision record are summed, each weighted by how deep the
eye is in it (unk188[i], against half the record's radius); what happens
to the sum depends on how the eye's velocity and the line to the camera's
look-at point lie against it. Head on and close (returns 1): the eye
stops, and unk19C becomes how much nearer than unk000 it has to keep to
the player. Otherwise the sum joins the velocity, six times over unless
the eye is already moving away. unk198 trails unk19C at an eighth a call.
The double at 0x80107680 is 0x4000C1523836D8E0, which is not the nearest
double to any nine-digit decimal; 2.0 * 3.141592654 / 3.0 gives it, and so
do other quotients of the same pi (CHOICE of spelling). The square root is
taken into `d` because the clamp is the MIN macro, which names its argument
twice: written inside it, the root is computed twice (324 words for 302).

## camSwing

Lets the player swing the scene's eye round the look-at point with the two
shoulder buttons: a sideways push of 16 units, plus, while unk1AC is set, a
push that takes the eye's bearing from the look-at point back to unk158.
The push is turned along the walls the eye touches (the sum of its contact
planes' normals) or dropped if it runs straight into them, in which case
the button is held off for 20 calls (D_801EEBC8/9 count them down).

TWO THINGS HERE ARE THE ROM'S AND NOT TIDY SOURCE. Both landed on standing
owner decisions (an uninitialised read the ROM itself performs is recovered
source; an unused aggregate the frame requires is declared), 2026-11-29.

1. sp50 is read on a path where nothing assigned it. The only stores to
   0x50/0x54/0x58($sp) are at 0x80164C10..18 (the copy `sp50 = sp60`),
   inside the block guarded by `bnez $v0` on unk14C at 0x80164AF4, whose
   target 0x80164C1C is the instruction after the copy. The only reads are
   at 0x80164D68/74/80, guarded by unk1AC == 1 alone (0x80164D5C). So
   unk1AC == 1 with unk14C != 0 reads three stack words the function never
   wrote. It is the shape a compiler warns "may be used uninitialized"
   about and not a bug the ROM shows happening: unk14C == 1 has returned at
   0x80164964, and the five stores to 0x8028FB14 in .text (0x8012DA30,
   0x8012F230, 0x801643D0, 0x8018F650, 0x8018F6A8; by absolute address, a
   store through a pointer would not show) write 0 or 1.
   Every spelling that assigns sp50 on that path was built:

     as below                                          536/536
     sp50 zeroed beside sp40 and sp60                  539 words
     `else { sp50.x = sp50.y = sp50.z = 0.0f; }`       542 words
     the copy moved behind the unk14C block            535/536: the branch
         at 0x80164AF4 then targets the copy (offset 0x43), the ROM's
         skips it (0x49)
     the sum guarded by unk1AC == 1 && unk14C == 0     540 words
     `if (unk14C != 1)` for `== 0`                     537 words
     no sp50, the sum taken from sp60                  530 words

   flow does not delete a store to a frame aggregate, so an initialisation
   in the source would be three instructions in the ROM; they are not there.

2. sp30 is declared and never used. The frame has six 16-byte aggregate
   slots at 0x10..0x6F and the code touches five: nothing reads or writes
   0x30..0x3F($sp). Aggregates get their slots in declaration order, so
   without the declaration every slot above moves down (461/536). Its size
   is recoverable only modulo 8 and its type not at all; Vec3f is its five
   neighbours' type and nothing more.

Also decided by the ROM: `d` (the turn left to make) and `h` (the height
over the ground) are locals of their own -- as the function's `a` they sit
in $f20 where the ROM has $f4 and $f6 (520/536); the four early returns
are four `if`s; unk12C is tested twice (0x801648E4, 0x80164990).

## camGlideFrom

Makes the camera follow *arg0 from the player's side: the point at arg0's
x and z and the player's height, pushed unk15C further along the line from
it to the player and raised by gCamHeight, becomes unk134.
sp10 is filled x, z, y: that order makes the player's y the first of his
three coordinates the block sees, which is why the ROM's base register
holds &gPlayerActor.pos.y and reads x at -4 (the other five orders that
keep each subtraction behind its operand score 49..52 of 60).

## camFaceLookAt

Turns the scene's eye to face the camera's look-at point: yaw from the
horizontal offset, pitch from its length against the height. The angles it
replaces are kept in unk1C0 and unk1BC.
Each bearing is taken into `a` before the old angle is saved: nested in
the call, the save is emitted ahead of atan2Table (24/66), and the ROM
has it behind (0x801652A4, 0x80165314).

## findFloor

Defined in collide.c as (Vec3f *, Poly **, Plat **, Ctx *). The fourth
argument here is the eye's Actor.col, so that file's `Ctx` is the collision
record under another tag; the two out-parameters are not read.

## Refactor step 2

`static` (each used only here; objcheck sections and functions unchanged,
symcheck 0 moved): camReset, camPushOffWalls, D_801EEB88, D_801EEBA0,
D_801EEBB0, gCamRunTurnSpeed, gCamRunTurnFactor, gCamRunTurnWindow,
gCamRunTurn, gCamSlopeRise.
