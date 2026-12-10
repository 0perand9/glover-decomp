# src/game/anim.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10). The code carries a
one-line pointer here where a construct needs one.

## The object and its boundaries

vram [0x80133900, 0x80133E60), 1376 bytes, six functions, -O2. It was
asm/main2z.s, the last of the old main2z blob.

THAT THESE SIX ARE ONE OBJECT IS NOT PROVED. It is one of three readings and
it is staged, not established; glover.yaml has the three side by side at this
segment. In short:

- the head, 0x80133900, is proved (FILL: "D.dll/  " at 0x801338F8);
- the end, 0x80133E60, is proved (optimisation level: run 17's object above
  is -O0, nine `addu $fp,$sp,$zero`, and there is none here);
- rodata run 16 (the pair at 0x80105910 and ONE literal, the -1.0f that
  animStep loads at 0x80133D9C) belongs to the object animStep is in;
- rodata run 15, directly below it, is 0x3940 bytes of message strings that
  no instruction references. If the file those strings come from has code,
  that code is the first two or the first four functions here and there is a
  seam at 0x80133B90 or at 0x80133BD0 (both FLUSH, nothing separates them).
  If it has none, there is no seam and all six are run 16's object. This file
  is that third reading.

The C is the same under all three: no function here touches a global, the
one call inside the range (animPlay -> animClearQueue) compiles the same with
the callee in this file or another, and every FP constant below animStep is
0.0f, so nothing in the code depends on where the seam is. Splitting this
file at either candidate later moves functions and changes no byte.

RODATA: run 16, ROM 0x6910..0x6938, owned: the `$Revision` pair and the
-1.0f, which the assembler pools from `anim->qSpeed[4] = -1.0f`. The eight
bytes behind it (00000000 06000102) are fill up to run 17's pair and belong to
no object.

## Per function

- **animReset**: one struct assignment (the 0x50-byte word loop) and then ten
  stores, each through a fresh `actor->anim`; the five queue slots are written
  out, not looped (animClearQueue is the loop).
- **animPlay**: `if (seg > anim->lastSeg) seg = 0;` is the ROM's
  `seg &= -(count >= seg)`; the two early tests are one `&&` chain (the ROM's
  `and` of two set-flags) followed by a nested `if`.
- **animStep**: the clamp is `MIN(MAX(frame, first), last)` as macros: the ROM
  has the comparison distributed over both arms (first < frame ? frame < last
  : first < last) and then the inner MAX evaluated again.
- **animAtFrame**: the sum is `speed + frame` in that operand order
  (`add.s $f0,$f0,$f2`).

## include/anim.h: where the members were found

ActAnim (0x50, "Act_Anim", Actor.anim):

| offset | member | evidence |
|---|---|---|
| 0x00 | lastSeg | named by nmeai.c; no instruction found: its matched code reaches seg, ended and loop, not this |
| 0x02 | seg | player.c, nme.c, nmeai.c |
| 0x04 | ended | player.c, nmeai.c |
| 0x08 | loop | player.c, nme.c, nmeai.c |
| 0x0C | speed | player.c, nmeai.c |
| 0x10 | qSeg[5] | animReset writes all five out (`sh` at 0x80133954..0x80133974) and animStep shifts them down; player.c reads [0] |
| 0x1C | qLoop[5] | animPlay: `sw` at 0x80133B70 |
| 0x30 | qSpeed[5] | animPlay: `swc1` at 0x80133B78; the -1.0f stored to [4] at 0x80133DA0; player.c's playerLetGoRide stores a segment's speed to [0] (`swc1 $f0,0x30($a0)` at 0x801765B0) |
| 0x44 | qLen | nmetype.c: `lh $v0,0x44($v0)` at 0x801A22D8 (nmeUpdateBabySpk) |
| 0x48 | segs | draw.c, player.c, nmeai.c (its `AnimClip`). It was an s32 in draw.c, which only tests it against zero, and is a pointer because playerStateUpdate indexes it (`segs[8].first`) |
| 0x4C | frame | draw.c, player.c, nme.c, nmeai.c |

AnimSeg (0x0C): the stride every indexed access uses. Five files had it, all
of this layout (player.c as `Seg`); none reaches +0x08. `speed` is a float:
nmeUpdateSamtex doubles entry [last]'s into ActAnim.speed; nmeUpdateSwish
reads entry 15's (`lwc1` 0xB8 off the table).

Prototypes:

- animPlay: the actor's anim is loaded off the first argument (`lw 0xDC`,
  0x801339B4). loop and queue are u8: the body masks both (`andi 0xFF` at
  0x801339CC and 0x80133A2C). speed is f32: `lwc1 0x38($sp)` at 0x801339B8.
  Eight files declared it, six with s32 for the two bytes and one with s32
  for the float; every caller is byte-identical with this.
- animClearQueue: an actor (`lw 0xDC` off it at 0x80133B9C). Two files
  declared the parameter as the 0x300-byte record that opens with one.
