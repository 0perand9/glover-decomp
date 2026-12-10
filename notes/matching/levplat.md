# levplat.c: matching notes

Moved out of src/game/levplat.c by the comment pass (2026-12-10): the carve's
evidence, the two aggregates the object recovers, and the measurements behind
the spellings. Function names in the older text are the address names
(func_8011AB30 is the carnival bonus level's, ...; notes/names/world.tsv).

## The object: carve, seams, assembler level, the recovered aggregates

vram 0x8011AB30-0x8011C720 (0x1BF0 bytes, 7 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.

rodata run 8: 0x80100C30-0x80100DC0. First literal 0x80100C54 (= pair +
0x24), last one referenced from this text range 0x80100DBC. Nothing
outside 0x8011AB30-0x8011C720 references into the run, and no function in
this object references outside it. CLAIMED in glover.yaml as a `.rodata`
subsegment at ROM 0x1C30..0x1DC0, which is what unblocked the five
functions below: every one of them pools a literal, and a literal has
nowhere to live while the run sits in main_rdata.

LOWER boundary 0x8011AB30 -- FILL, the ".idata$5" tail described as namescr.c's upper seam.

UPPER boundary 0x8011C720 -- LANGUAGE, corroborated by FLUSH. 0x8011C720 is the start of the RSP boot
microcode, the SDK's rspboot (src/rsp/rspboot.s, armips; glover.yaml's
`o` segment rsp/rspboot): it programs the RSP's coprocessor-0 registers
(SP_MEM_ADDR, SP_DRAM_ADDR, SP_RD_LEN, SP_DMA_BUSY, SP_SEMAPHORE), ends
in `break 0`, and jumps to IMEM addresses. cc1 cannot emit mtc0 or
break, so it cannot be part of this or any C object. Independently,
gfxTaskSetMicrocode in the already-matching main.c stores
&rspbootTextStart into an OSTask with &rspbootTextEnd -
&rspbootTextStart as its length, so both of its ends are named by
matching C.
The last function of THIS object ends flush: jr $ra at 0x8011C718, delay
slot 0x8011C71C, no fill. Taken alone that would be a ~78%% bet; the
language argument is what makes it a proof.
NOTE: find_boundaries.py reports 0x8011C780 here instead, which is
INSIDE the microcode blob. It is a false positive -- see
notes/MAIN_CARVE.md.

THE ASSEMBLER MUST STAY AT -O1, and that is measured here rather than
inherited from a neighbour: all seven functions end with an unfilled
`jr $ra` delay slot, which gas -O2 fills with the stack adjustment.
func_8011BCB8 reads 39/42 at gas -O2 and is byte-exact at -O1. The
Makefile pins it.

WHAT THE OBJECT IS. Three of its functions are per-scene tick handlers
dispatched from levelCodeUpdate's `switch (gGameState[0].level - 0xD)`:
atBonus is case 1 (scene 0xE), func_8011AB30 case 6 (scene 0x13),
func_8011BB3C case 0x15 (scene 0x22). func_8011BBD0 and func_8011BCB8 are
the shared enter/leave pair those handlers call.

TWO AGGREGATES ARE RECOVERED HERE, and both are codegen results rather
than inferences from adjacency:

  - The camera object, `Camera gCamera` (include/camera.h, where
    src/game/camera.c's evidence for its base is). What THIS object
    contributes: func_8011BB3C forms 0x8028FA00 as
    "addiu $a3,$s0,-0x17C" off a register holding 0x8028FB7C, and
    func_8011BBD0 forms the same address as "addiu $a3,$a3,-0xF8" off a
    register holding 0x8028FAF8. cse's use_related_value can only relate
    two values that share a symbol base -- it has no way to subtract one
    global's address from another's -- so 0x8028FA00, 0x8028FAF4,
    0x8028FAF8 and 0x8028FB7C are one object. This file took 0x8028FA00
    for that object's start and called it `Aud`; it is +0x38 of the
    camera object, the position of the actor record at its +4.
    0x8028FAC8 and 0x8028FAD0 fall inside the span, so the `Hud` that two
    files declared as an object of its own at 0x8028FAC8 is this object's
    members unk100 and unk108. func_8011C36C forces that from this side:
    with the pair declared separately, sched1 pulls both stores past the
    12-byte copy into unk134, and the 0x46 block comes out in the wrong
    order (206/237). As members of one object they stay put and it is
    237/237.

  - `Actor` at 0x802902D8. func_8011C36C forms 0x8029030C as
    "addiu $a0,$a2,-0x54" off &D_80290360 and 0x802902D8 as
    "addiu $a0,$s0,-0x34" off &D_8029030C; func_8011BD60 forms 0x8029030C
    and 0x80290330 as -0x88 and -0x64 off &D_80290394. Same argument: one
    object, and it starts at or below 0x802902D8. This EXTENDS the
    0x80290300..0x802903B3 object src/game/ball.c calls `Blk` down by
    0x28 bytes; that file's own derivation (+0xC/+0x30 off 0x80290300 in
    bulletSnowballEnd, -0xA4/-0x80 off 0x802903B0 in func_801B13CC) is
    consistent with the larger extent, it just never saw a reference
    below 0x80290300.

A FLOAT CONSTANT PASSED IN A GPR IS NOT POOLED. func_8011C36C's
"lui $a2,0x3F33 / ori $a2,0x3333" is the f32 0.7f reaching vec3Combine's
third parameter: plain o32 puts only the first two FP arguments in
$f12/$f14, and the first two here are pointers, so every later f32 travels
in a GPR and cc1 materialises it with lui/ori instead of allocating a pool
entry. That is why the ROM's run has no 0x3F333333 in it.

DUPLICATED CONSTANTS INSIDE THE RUN ARE EXPECTED. 15.0f appears at both
0x80100DA0 and 0x80100DA4 and 4.0f at both 0x80100D9C and 0x80100DB8, all
four inside func_8011C36C's own pool. That is the period assembler pooling
one entry per `li.s` macro in first-use order, which fixup_asm reproduces,
so the C writes plain literals and does not try to share them.

platFind's parameter is s32, and that is read off this object rather
than assumed: func_8011AB30 passes a loop counter to it and the ROM has a
bare "addu $a0,$s0,$zero" with no sll/sra pair, which an s16 parameter
would cost. func_8011C36C only ever passes constants, so it cannot see the
difference and does not constrain it.

func_8011AB30 IS THE SCENE-0x13 TICK, 1027 words, and the last thing it
needed was a variable it does NOT declare. The particle base angle
`(f64)(f32)(rand() / 10)` lives in $f20 across the first particle loop, and
the ROM does the int->f32 step in $f20 as well. Written with its own local
that is impossible: the f32 is block-local, local-alloc runs before
global-alloc and hands it $f0 (`.lreg`: ";; Register 82 in 32."), while the
double is a global allocno global-alloc later puts in $f20. Reusing `speed`
-- dead since the sound block, and already a global allocno holding $f20 --
makes the whole chain one quantity and the function byte-exact. Three
separate spellings of a dedicated local were measured and none of them can
reach it; this is the same "reuse the existing variable" allocation the
guide records for sfxApplyVolume's loop counter.

All seven functions in this translation unit are C.

## The .rodata run and its $Revision pair

The head of this object's .rodata run: the unreferenced "$Revision:"
pair every source file in this ROM emits, as the two `#ident` lines it
came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.

## static Vec3f sCarnivalLookAt;

THIS OBJECT'S .bss, vram 0x801F7D40..0x801F7D8C (notes/code_8011AB30_DATA.md),
defined above include/levplat.h because two of it are static, which a header
cannot declare ahead of the definition, and its order is the order of
first declaration. include/levplat.h declares the nine globals.

sCarnivalEyeOffset and sCarnivalVec are static: each is a 12-byte Vec3f at 4 mod 8
directly behind another, which only a static's alignment allows
(notes/BSS_ALIGNMENT.md); this file alone uses them.

## A comment for a record since dropped from the file

One stop of a path, as far as this file reads it: the float at +4, which
atBonus sets to the platform's y (src/game/platform.c and
src/game/landload.c have the stop whole; +4 is the y of its position).
This file had used `Node`, its view of the "Plat_Push" block, for both.

## static f32 sCarnivalYawDiv = 2000.0f;

THIS OBJECT'S .data, vram 0x801E6730..0x801E6784 (ROM 0xE7730..0xE7784),
in the ROM's order: 16-aligned and flush against namescr.c's last
word below (no debris there; the seam is the 16-byte boundary and the two
objects' references, which do not overlap), "streambuf_it" debris above.
notes/code_8011AB30_DATA.md.

## func_8011BBD0

The 5.8 is a bare double: the ROM has cvt.d.s / add.d / cvt.s.d around it,
where the f suffix would give add.s and a 4-byte constant.

## func_8011BCB8

`gPlayerActor.unk0BC.x = ... = ... = 0.0f` is one chain, not three
statements: the ROM stores .z first and .x last, which is the
right-to-left order a chained assignment gives, and it hoists the zero
into one register.

## func_8011BD60

The chain comes FIRST, and that is not cosmetic. Its head's address is
what cse anchors on: the ROM materialises &gPlayerActor.unk0BC into $v1 and
derives both of the addresses below it as -0x88 and -0x64. Written after
the two assignments, cse anchors on unk034 instead and the function comes
out 1/32.

## atBonus

`pushKind` is a real local, not a lever. The ROM compares against $s3 --
a callee-saved register loaded with 1 in the loop preheader and paid for
with a save/restore pair in the frame -- and no compiler spends that on a
bare comparison literal. Written `kind == 1`, loop.c reports the constant
as `regno N (life 1), move-insn savings 1 not desirable` and leaves it in
the loop: threshold * savings * lifetime must reach insn_count (109 here)
and life 1 cannot. A local assigned a few statements earlier gives it
life 4, which clears the bar and produces the preheader `addiu $s3,1`.
The alternative mechanism is excluded three ways -- plain `kind == 1`, a
switch, and an s16 `kind` all fail to emit $s3 at all. What is recovered
is that a local existed and held 1; its original name is not recoverable,
and `pushKind` names the role the comparison gives it.

The third argument of platPlace is f32, which is what makes the two
calls in the second arm reuse the hoisted 0.0f as `mfc1 $a2,$f20` while
the first arm, in the other branch, folds its own copy to `move $a2,$0`.
src/game/landload.c defines the function that way already.

The second loop reads unk06C directly rather than through a variable: a
variable would survive in a callee-saved register, and the ROM re-loads
into $v0 both times. The first loop does need one -- its value has to
outlive the jalloc call that follows it.

## func_8011C36C

D_80299A40 is &D_802999E8[0x58] reached through its own symbol, which is
why the two arms each materialise the address instead of sharing one: two
references in opposite arms of an if/else do not merge. Declared as a bare
f32 it emits lui/lwc1 %lo instead and the arms come out 31 words short.
