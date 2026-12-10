# src/game/shadow.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10). Each section is the
comment that stood at that place in the code, verbatim, unless marked.

## The object

shadow.c -- vram 0x801A6820-0x801A8E30, 16 functions, 9744 bytes.

Object 8 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA.  This object owns rcsid run 44, ROM 0xC0E0..0xC200
(vram 0x8010B0E0..0x8010B200).  notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and
0x8010B104 is referenced by footprintInit -- the first
rodata-referencing function of this text range.  Reference closure over the
fourteen runs is exact in BOTH directions: across all 437 labels in main1f
not one function references two runs, and the runs' function ranges are
strictly monotonic and non-overlapping.

LOWER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814.

UPPER SEAM 0x801A8E30.  FILL -- 8 bytes at 0x801A8E28, " . `.ida" -- the tail of a PE ".idata"
section name. Also labelled a function by splat and also containing no
jr $ra.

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

(Written before shadowsDraw landed: every function is C now.)

## struct ObjPlane

One collision triangle, what findFloor hands back: the plane's normal first
(platform.c's Poly). `surf`, the surface kind: `lbu` at 0x801A8A1C,
0x801A8A64.

## gFootprintAlpha and gFootprintGrey

A footprint's opacity on the surfaces that take a full one, and the grey
it is drawn in there. This object's last .data, 0x801F0278 and 0x801F0279.
They end off a word boundary, in front of six bytes of debris, and until the
follow-up round of 2026-12-10 were a piece of src/sn/linker_debris.s (with
gFootprintGrey an offset line in hardcoded_syms.txt); since the link's gap
rule lets a piece start on any byte, shadow.c defines them after gShadQuad.
ROM and symbols identical; rom.ld still names the deleted
`.objdata.801F0278` piece, which matches nothing.

## The local display-list macros

The display-list macros drawSetTranslucent (func_801A7AC4) uses, in the shape
of screen.c's: each declares its own block-local Gfx pointer, which is what
lets every command be addressed off the first one and the two arms of the fog
test be cross-jumped into one tail.

## .data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F0230,
0x801F0278), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
the rules). The order of these lines is the layout.

UNKNOWN. Two zero bytes nothing in the ROM references; defined as bytes
because D_801F0232's address depends on them, the type is not known.
D_801F0232: footprintDraw stores the picture's fmt here. The four zero bytes
behind it are cc1's `.align 3` ahead of the 8-aligned quad. gShadQuad: the
square with corners at +-1 in x and z (y 0), texture coordinates 0 and 0x400
(32 texels in 10.5), and in cn[] the normal (0, 127, 0), straight up, with
alpha 0xFF.

## footprintListInit

The chained assignment with `next` inner is required. The value
&sentinel == &gFootprints goes into $v0 and is then both the value stored and
the base for the offset-0 store; the offset-4 store is a separate lui/%lo
macro that cse never relates to $v0. Two plain statements make cc1 anchor on
whichever member is written first and address the other off it, which is
seven instructions rather than the ROM's nine: prev-then-next 6/9,
next-then-prev 2/9, and putting the count first 2/9.

## Rodata run 44

THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 44, ROM 0xC0E0..0xC200,
declared as a ".rodata, shadow.c" subsegment in glover.yaml.  So a
function here writes its floating constants as ORDINARY C LITERALS and
fixup_asm appends them to that function's pool in first-use order with no
alignment, which is what the period assembler did; never as an extern,
which would make the constant a MEM instead of a CONST_DOUBLE and move it
to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
the rodata runs", has the mechanism.

Inside an owned block the order of the units in this .c is the order of
the bytes: the functions and the one pragma left (shadowsDraw) are
listed ASCENDING BY RODATA ADDRESS.

The head of the run is the unreferenced "$Revision:" pair every source file
in this ROM emits, written as the two `#ident` lines it came from: cc1 puts
them at the head of .rdata, unlabelled and unaligned, 0x24 bytes
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
They have to stay ahead of everything in this file that emits rodata.

## footprintsDraw

The records' frame: draws them, then ages them.
Drawing sets the render state once (with or without fog) and walks the
list, loading a picture (texLoad) only when it differs from the one
before -- which is why footprintLink keeps records of one picture
together.
Ageing, per record: counts unk42 up; retires one that has faded out;
counts the lifetime unk40 down and at zero starts the fade (flag 8) or
retires it; steps the alpha unk2F towards unk30 by unk8A; sizes it --
platShadowSize for one on a platform with a rest block, otherwise towards
unk3C by the fraction unk34, or (unk34 not positive) by a clamped step;
and hands a flat blast ring that is not the player's to nmeRingPush
(not in level 0x28).
`last` is initialised where it is declared: the ROM clears it ahead of the
fog test (the `beqz`'s delay slot at 0x801A6C88), not at the loop.

## footprintDraw

Draws a record: a textured quad of half-size 10 lying in the plane of its
normal, scaled by unk38, tinted by its colour and alpha. One riding a
platform that has no rest block is carried by it (its offset turned by
the platform's rotation and added to its position, and the stored normal
pointer used); the platform's collision is rebuilt first if it is stale.
The four vertices are the record's own and are filled in here every time,
in the order written: with more than 32 stores pending sched1 gives up
tracking them, which is what scatters the ROM's order (0x801A71F0..
0x801A72D0). unk88 is the texture's extent in s and t. The second triangle
is drawn only for flag 0x20.

## platShadowSize

Sizes the shadow of a record that rides a platform (unk0C): 3 * (150 - h)
/ 150 of the platform's scale, at least half, where h is the height above
the ground -- probed now, with the record moved down onto the ground and
turned to its normal, when the platform's rest block says so (+0x17), and
the rest block's stored one (+0x10) otherwise.
The clamp is MAX() with the expression as an argument, so written twice:
the ROM keeps the quotient in $f2 from the divide through the compare and
on to the multiply while the 0.5 it is compared with goes to $f4, which is
a block-local quotient copied into `s` behind the compare -- what cse
leaves of the macro's second copy. With the quotient assigned to `s` and
clamped by an `if`, or by MAX(0.5, s), `s` is one pseudo across the branch
and lands in $f6 (59 and 58 of the 67 words).

## shadowsDraw

0x00 */ struct Pool *prev;
/* 0x04 */ struct Pool *next;
/* 0x08 */ Actor *unk08;
} Pool;
Pool *waterFind(s32 id);

/* The shadow pass: binds the shadow picture (gTexShadow, an IA16 block
load) and draws a shadow quad with shadowDraw under every bullet, every
actor, the player's water-level shadow and the platforms above the water
in level 0x18, every blob node, the actor at gPlayer.unk518 and every
record of gTipList. A shadow's opacity (unk0C) moves towards its target
(unk0D) by unk0E a frame, the nodes' by 10; actors of kinds 3..0x3A and
the nodes lose their shadow beyond 570 units (324900 is 570 squared) and
nothing further than 600 is drawn, the player and the ball excepted. The
player's own shadow lies on the plane gPlayer.unk4E4 when there is one,
and an actor whose shadow names a hit sphere (unk50) has it under that.

What the ROM fixes that is not obvious:
 - The fade, three times:
       if (cur > target)      cur = MAX(target, cur - step);
       else if (cur < target) cur = (cur + step < target) ? (u8)(cur + step) : target;
   The first arm is a MAX_EXPR with the TARGET first (move res,target /
   slt / bnel / move res,diff); MAX(cur - step, target) is the mirror
   image. The second is NOT a MIN_EXPR: the ROM compares the int sum and
   then picks between the BYTE sum of the raw loaded bytes and the raw
   target (addu $v0,$t0,$a1 / addu $v0,$a3,$zero), a conditional whose arm
   is not the compared operand -- the (u8) cast. MIN(cur + step, target)
   loses the two `andi 0xFF`; an if/else of two assignments is two stores.
 - shadowDraw's register arguments are expanded before the stack ones,
   which is why the shadow pointer is reloaded once, for the vertices.
 - `up` is assigned and never read; the ROM stores it (0x801A8240..4C).
   The zero goes through an FP register, so x and z are one chain.
 - The picture is bound with the SDK's gDPLoadTextureBlock, spelled like
   src/game/objbank.c's (MIN and MAX in the LoadBlock word).
 - Hit.unk0C is a sphere's second vector (the actor loop passes it).
 - `pl`. Two things in the ROM, one variable:
   (1) the actor loop. At 0x801A80C0 the actor is compared with a
       register holding &gPlayerActor ($s3, loaded ahead of the loop at
       0x801A7F94) and on the equal path its members are still read off
       the loop pointer (lw 0xCC($s0), lw 0x30($s0), addiu $a0,$s0,0x34).
       Compared with the address itself, cse records a == &gPlayerActor at
       the jump and folds every a->member behind it into an absolute
       address (589 of the 615 instructions). So what `a` is compared with
       was a register whose value cse did not know there: a variable, set
       in an earlier block. It is set in the loop's body and not ahead of
       the loop, since the load stands behind the loop's entry test, where
       loop.c puts what it moves (set in the for's first clause: 599).
       Unparenthesised in the first test, `a == pl` is two simple operands
       and fold makes the OR unconditional (606).
   (2) the bullet loop. It rebuilds all four of its constants every pass
       (360000.0f at 0x801A7EA0, -1.0f at 0x801A7F1C, &D_801ED3E0 at
       0x801A7F44, the list's head at 0x801A7F70). loop.c moves a constant
       out of a loop that calls while 61 - 3 * (already moved) >= the
       loop's instruction count, and this loop has 59 without the
       assignment: the 360000.0f is then moved to $f20 (605 of 615, a
       frame 8 bytes larger). With `pl` assigned first in the body the
       assignment is what loop.c moves (60 instructions; then 58 < 60 for
       the rest), and flow deletes it, nothing in or behind the loop
       reading it before the actor loop assigns it again. Assigned inside
       the `if` it is not moved and the constant is (605).
   Revisited 2026-12-09, still open: an inline fade helper, `a = &b->act`
   heading the bullet loop, `continue` forms of its test, `pl` initialised
   in its declaration or assigned once ahead of the bullet loop -- none
   exact (notes/BLANKET_REVISIT.md has the counts).

## footprintStep

The player's step, `arg0` to the side of it. In water (ActStats.unk09 1
or 2) it throws a kind 3 particle, half size, up and along the player's
velocity. On the ground (0) it leaves a footprint: as dark as
gPlayer.unk572 says, up to 40, or gFootprintAlpha on surface kinds 10 and 11
and none elsewhere; never on kind 5.
The record's colour is set before its unk8A (the ROM reads gFootprintGrey
ahead of the `sb` at 0x801A8D00, and a byte store through a pointer pins
every later load behind it).

## footprintInit, footprintLink, footprintFree

`inline` without `static`: platShadowsCreate and footprintStep each carry
footprintInit's whole body, the Quat on their own frames (0x28($sp) and
0x38($sp)), and neither calls it. Both functions that make a footprint have
footprintLink's body open-coded (0x801A75B0 and 0x801A8D18). footprintReap
carries a full copy of footprintFree's body, down to `p` being stored to a
fresh stack slot (0x801A6BAC) so that its address can go to jfree, and -O2
does not inline on its own.

## drawSetTranslucent (was func_801A7AC4)

No andi on `alpha`: the parameter is a u8, which the callers have already
narrowed (an s16 member reaches it as `lbu` of its low byte).

## The records the file declares itself

- What hangs off Plat+0x54 ("Plat_Rest"), as landload.c and platform.c have
  it, plus the two members platShadowSize reads: the byte at +0x17 (`lbu` at
  0x801A76E4) and the f32 at +0x10 (`lwc1` at 0x801A776C).
- The nested list at gGaribGpList, as landload.c walks it (`GaribGp`,
  `Garib`): an outer list whose nodes carry an inner list, sentinel at +8.
- `Pool`: a water surface, water.c's Water as far as this file reads it: the
  actor it moves with. waterFind finds one by id.
- shadowDraw's types and callees. Vtx is the SDK's (PR/gbi.h); a Footprint
  carries four of its Vtx_t. Mtx is the SDK's (PR/gbi.h); PR/gu.h is not
  included, its MtxF typedef colliding with include/maths.h's, so the gu
  prototypes are spelled as maths.c spells them. gShadQuad is the ShadQuad
  (include/draw.h) draw.c copies into every new ActShad.quad; the only use
  here is the address.

## Refactor step 2

`static` (each used only here; objcheck sections and functions unchanged,
symcheck 0 moved): D_801F0230, D_801F0232, footprintRetire, footprintDraw,
platShadowSize, shadowDraw.

## include/shadow.h before refactor step 2 (the evidence per member, verbatim)

```c
/* 0x90 bytes, and the size is the ROM's: it is allocated as
 * jalloc(0x90, 1, "Footprint") (0x801A73F4, 0x801A8A78, 0x801AD808,
 * 0x801B5348, 0x801B6214) and (0x90, 1, "Footprnt") (0x80176CAC,
 * 0x801A02D8). footprintInit fills one in and footprintLink links it into
 * the list at 0x8029F170 (FootprintList below); Player.unk558 points at one.
 *
 * Named after what the ROM calls the allocation (notes/names/render.tsv has
 * the name it had before: three of the five files that had a view of it,
 * player.c, nmetype.c, water.c, shared it; `NodeI` in
 * the two that only walk the list, platform.c, shadow.c).
 *
 * Something that hangs off a platform by an offset: the platform is at +0xC.
 * nmetype.c reads it as a ground particle (where it is, how long it has
 * left and how big); the position at +0x14 is from playerMakeFootprint, which
 * copies it out as one aggregate and adjusts its y.
 * footprintLink compares the word at +8 and reads +0x31 and +0x42;
 * footprintInit writes +0x08, +0x31, +0x40, +0x42 and +0x88.
 * footprintRetire (shadow.c) takes one: footprintLink walks this
 * list and calls it with the node it picked (the node goes to $a0
 * at 0x801A6AC4, the call is at 0x801A6AD4). That file had the argument as a
 * type of its own, `ObjL`. */
struct Footprint {
    /* 0x00 */ struct Footprint *prev;    /* 80179810, 801A6820 (8011C7F0 walks the list through +0 and
                                      * calls it `next`). lw at 0x8017A008; sw at 0x801A6830 */
    /* 0x04 */ struct Footprint *next;    /* named by 80179810 and 801A6820; the store at 0x801A682C
                                      * is to the sentinel's, by absolute address */
    /* 0x08 */ struct Texture *tex;         /* 801A6820: the particle's picture -- one of the three
                                      * Texture pointers texFind loads (gTexShadow, gTexBlastRing, gTexGlovePrint); handed to
                                      * texLoad (Texture *) and read through as a Texture (->unk18,
                                      * 0x801A6820's func at line 420); sw at 0x801A688C, compared for
                                      * equality between nodes at 0x801A6A1C */
    /* 0x0C */ struct Plat *plat;   /* 80165340, 80179810: lw at 0x8017A018, 0x8016F528. An s32
                                      * in 801B4010, which only stores zero (0x801B535C,
                                      * 0x801B6234) */
    /* 0x10 */ Vec3f *normalRef;         /* 80179810: lw at 0x8017A080, sw at 0x8017A0A8 */
    /* 0x14 */ Vec3f  pos;         /* copied whole by playerMakeFootprint (lw at 0x80176E0C, 10, 14) */
    /* 0x20 */ Vec3f  normal;         /* 80179810, 8019A990 (assigned whole, nmeSpawnRing:
                                      * sw at 0x801A0400) */
    /* 0x2C */ u8     r;         /* sb at 0x80176DEC, 0x801B6314. Stored only, as are g, */
    /* 0x2D */ u8     g;         /* b, unk30 and unk8A below: their sign is the files' */
    /* 0x2E */ u8     b;         /* spelling (three agree) */
    /* 0x2F */ u8     alpha;         /* lbu at 0x801A0088, 0x80176D60 */
    /* 0x30 */ u8     alphaTo;         /* sb at 0x80176D88, 0x801A03C0, 0x801B53D4 */
    /* 0x31 */ u8     flags;         /* flag bits: 801A6820 tests 0x2, 0x4 and 0x10 (lbu/andi at
                                      * 0x801A6908, 0x801A6928, 0x801A6AA0); sb at 0x801A68D8.
                                      * Only masked: the sign is CHOICE (EXCEPTIONS.md) */
    /* 0x32 */ u8     pad32[2];
    /* 0x34 */ f32    sizeRate;         /* 8019A990: lwc1 at 0x8019B224 */
    /* 0x38 */ f32    size;         /* lwc1 at 0x801A0128, 0x80174990; swc1 at 0x801B62F8 */
    /* 0x3C */ f32    sizeTo;         /* 80165340: lwc1 at 0x80176F80 (playerFootprintUpdate) */
    /* 0x40 */ s16    life;         /* 801A6820: sh at 0x801A68FC of a bare trunc.w.s of an f32;
                                      * signed by the ROM (as u16 footprintInit is 41/109) */
    /* 0x42 */ s16    age;         /* signed by the ROM: lh at 0x801A6AB0, slt against an s32 */
    /* 0x44 */ u8     pad44[4];
    /* 0x48 */ Vtx_t   vtx[4];     /* 801A6820: the quad it is drawn with. footprintDraw fills the
                                      * four in (sh 0x48..0x82, sb 0x54..0x87 off the record) and
                                      * hands their address to the RSP (addiu 0x48 at 0x801A72C8).
                                      * Vtx_t and not the Vtx union: nothing shows the record
                                      * 8-aligned */
    /* 0x88 */ s16    texExtent;         /* 801A6820: sh at 0x801A6888 from an int argument. Stored
                                      * only: the sign is CHOICE (EXCEPTIONS.md) */
    /* 0x8A */ u8     alphaStep;         /* sb at 0x80176DE8, 0x801A03D0, 0x801B53F4 */
    /* 0x8B */ u8     freeDelay;         /* 801A6820: sb at 0x801A6FCC (footprintRetire). Stored only */
    /* 0x8C */ u8     pad8C[4];
}; /* 0x90 */

/* The list of them at 0x8029F170: a sentinel, then the number linked.
 *
 * THAT THE SENTINEL AND THE COUNT ARE ONE OBJECT is the ROM's: footprintLink
 * holds &count (0x8029F200) in $a1 and forms the sentinel's address as
 * `addiu $v0,$a1,-0x90` (0x801A6A90), reading its first word as
 * `lw $v1,-0x90($a1)` (0x801A6A94). As with the other lists, only the
 * sentinel's two links are ever touched (0x8029F170 and 0x8029F174). */
struct FootprintList {
    /* 0x00 */ Footprint sentinel;
    /* 0x90 */ s32  count;
}; /* 0x94 */
```

## footprintStep's prototype (follow-up round, 2026-12-10)

The definition's `s16 side` is the ROM's: with `s32 side` func_801A87CC
changes. player.c declares it `void footprintStep(s32 a);`. Measured: with
`void footprintStep(s16 side);` in include/shadow.h and player.c's line
dropped, all 185 objects are byte-identical. Staged with pclBurst's in
notes/patches/pclburst_footprintstep_prototypes.patch (it touches player.c,
group B's).
