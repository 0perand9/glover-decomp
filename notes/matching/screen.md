# src/game/screen.c: matching notes

The measurements and history that used to stand in src/game/screen.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## The three lists (file-level)

```text
Three circular doubly-linked lists. In each case the counter splat labelled
as a standalone global (D_80289310, D_8028DA34, D_8028F3C0) sits at
head + sizeof(element), so it is a member of the same object as the head --
screenSprDrawOver literally computes addiu $a0,$a1,-0x74 back from one of them.
The distinction is load-bearing, not cosmetic: a plain scalar counter is a
non-struct reference, which gcc 2.7's MEM_IN_STRUCT_P rule lets float above
the neighbouring link stores. As a member it stays where the ROM has it.

gScreenSprs's list is addressed in two visibly different shapes inside this
one file -- `la $r,SYM+off` + `0($r)` in screenSprListInit/AAB8/AB20/AD0C/B03C,
bare %hi/%lo in debrisSpawn/ED9C -- and that once looked like proof of two
declarations in two translation units, which is how this carve came to be
split at 0x8014E760 for a few hours. It is one declaration: screenSprUnlink
and screenSprLink are __inline and the upper two functions contain open-coded
copies of them, and expand_inline_function replays the callee's saved RTL
without ever reaching memory_address -> break_out_memory_refs -> force_reg,
so an inlined member reference keeps the constant address AND
MEM_IN_STRUCT_P at the same time. See notes/history/nearmiss/probe_member_vs_scalar4.py
and notes/history/nearmiss/README_split_code_8014A5C0.md section 5.
```

## The camera eye and target (backdropPlaceAll)

```text
The camera eye and target. Six separate f32 scalars rather than two Vec3f:
as structs, loop-invariant motion hoists the two base addresses into
callee-saved registers and grows backdropPlaceAll's frame, where the ROM keeps
the lui/%lo symbolic form on every load.
```

## The #ident pair

```text
This object owns ROM 0x7440..0x75F4 of .rodata (rcsid run 23), so every
byte of that run has to be emitted from this file, in ascending rodata
address order: a function pragma carries the literals splat migrated into
its .s, a decompiled function carries whatever cc1 pools for it.

The head of the run is the unreferenced "$Revision:" pair every source file
in this ROM emits, written as the two `#ident` lines it came from. cc1 puts
them at the head of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
They have to stay ahead of everything in this file that emits rodata. The
twelve-byte build stamp under the pair (0x80106434) is not the compiler's
and stays in the blob below this run, as it does for every other file that
spells its pair this way.
```

## screenSprUnlink

```text
__inline, and not static: this TU emits the out-of-line copy here *and*
open-codes the body into debrisSpawn / debrisUpdate. The two copies look
like two different declarations of gScreenSprs -- `la` + `0(reg)` here, bare
%hi/%lo there -- because expand_inline_function does not go through
expand_expr's force_reg of a COMPONENT_REF's constant address, so the
inlined MEM keeps both the symbolic address and MEM_IN_STRUCT_P. It is one
declaration. See notes/history/nearmiss/README_split_code_8014A5C0.md section 5 and
probe_member_vs_scalar4.py.
```

## hudDraw

```text
Per-frame HUD pass: emit the sprite-bank setup, walk the sprite list, run the
mode-specific HUD, then pulse the alpha of the three queued text entries.

The three 2147483648.0f entries this function's literal pool ends up holding
are gcc's float-to-unsigned bias for the implicit f32 -> u8 alpha store, not
constants the author wrote.
```

## screenSprDraw

```text
Draws one ListB node as a libultra sprite (screenSprDrawOver walks the list and
calls this for every node whose unk6C is clear).

Shape, in ROM order: bail out if the display-list cursor gScreenSprs.unk78
has already run past this frame's buffer end (D_80289218 / D_8028D718 are
the two double-buffered ends, picked by gFrameIndex), or if either scale is
zero; step the node's animation (unk70 / unk16); then spInit, point the
sprite's display list at the cursor, spMove/spColor/spScale, emit a
G_DL (0x06) branch to the list spDraw returns, write the advanced cursor
back, spFinish, and leave gDisplayListHead at the last Gfx written.

WHY each spelling is the one that matches (148/148, measured with
try_match.sh -O2 -G0, AS_OPT=-O1, game assembler):

- gScreenSprs.unk78, not a scalar extern D_8028DA38. It is ListB's member at
  +0x78 (see ListB). The ROM addresses it three ways inside this one
  function -- %hi/%lo at each of the two entry tests (single use per arm),
  and `la $s1` held in a callee-saved register across three calls for the
  read at 0x8014B230 and the write at 0x8014B328 -- and a member reference
  reproduces all three, because cse shares the member's constant address
  only between uses in one extended block.

- `sp` is &obj->unk28 held in its own variable ($s2), but the animation
  branch reaches Sprite+0x28 / +0x34 through `obj` (0x50($s0), 0x5C($s0))
  while the draw half reaches Sprite+0x3C through `sp` (0x3C($s2)). Spelling
  the first two as sp-> costs two words.

- 1024.0f and 2.0f are plain literals: this object owns its .rodata, and the
  ROM's D_801064C0 (1024.0) / D_801064C4 (2.0) are cc1's own pool entries in
  first-use order. As literals, 1024.0 is a single pseudo that crosses the
  three calls and lands in $f20 (the only FP callee-saved pair this
  function saves); as `extern f32` it would be a MEM reloaded after each
  call.

- The spMove position is built in FOUR statements with hw/hh first and
  px/py each assigned twice. This is the load-bearing part:
    * px/py being set twice makes them non-local (global.c) pseudos, so the
      `obj->x - px` subtract is NOT tied to the obj->x load: obj->x lands in
      $f0 and the result reuses the product's register, giving the ROM's
      `sub.s $f6,$f0,$f6` / `sub.s $f4,$f0,$f4`. The one-expression form
      ties the result to obj->x instead, which frees $f0 early, lets sched2
      fill the mul.s->mul.s gap with that lwc1, and loses the assembler's
      hazard nop at 0x8014B288 -- that is the old 147-vs-148 length error.
    * hw and hh computed first, before either scale divide, is what gives
      local-alloc the ROM's quantity priorities (sx/1024 -> $f2,
      unk0C/2 -> $f6, unk0E/2 -> $f4, sy/1024 -> $f0). Every other
      interleaving of the six statements was measured: those starting
      hw,hh score 148, everything else 136-140.

- spScale recomputes obj->unk18 / 1024.0f instead of reusing the spMove
  scale: the ROM reloads and redivides after the two intervening calls
  (memory is clobbered by a call, and only the constant survives in $f20).

- `g = gfx++` then two stores through g: the block-local Gfx pointer per
  macro site (gSPDisplayList), matching the post-increment the ROM does on
  the stack slot.
```

## sprAnimStep (and step8/step16)

```text
The sprite's per-frame animation step.

ASSEMBLER RULE: byte-exact in the LINKED ROM only with tools/fixup_asm.py's
rule 10 (a label stays in front of the HI/LO hazard nop).  All 166
instructions are the ROM's with or without it; what differs is the target
of the two `j` into the shared divide of each helper, which land on the
hazard nop in the ROM (0x8014B998, 0x8014BA28) and, with GNU as unaided, on
the `div` behind it: 2 bytes, rom 0x04C96F and 0x04C9FF.  cc1 writes
`mflo $2 / #nop / addu $4,$4,-1 / $L36: / div $2,$2,$4`: the label is on
the div and the nop is the assembler's, so no source shape can move it.
No unlinked comparison sees this (jump targets are relocations there).

What the body needed, each measured:
- The two interpolations are an inline helper each, with the STORE inside
  and written in BOTH arms. The ROM skips the store when from == to, so
  the helper cannot return the value; and the divide, the add and the store
  are one shared tail that the if-arm jumps into, which is jump2
  cross-jumping two identical tails. Written with `num`/`den` locals and
  one divide after the if/else the multiply is cross-jumped too (164
  instructions), or `den` becomes a pseudo of its own (170).
- `from` is a u8 (u16) PARAMETER and `to` is an int. The ROM masks `from`
  once (`andi $a2,$t1,0xFF`) for the compare and the subtraction and adds
  the raw load at the end; `to` is used straight off its `lbu`. That is a
  promoted-subreg parameter (MATCHING_GUIDE), on one of the two only.
- The helpers take `self` and the anim pointer; with the value returned
  and stored by the caller `self` comes out in $a3 instead of $t0.
- The 8-byte frame with nothing in it is the inliner's (it falls out of
  the two inlined calls; nothing in the source asks for it).
- `a` is the WidgetAnim at +0x24 (include/screen.h): the ROM addresses the
  count, the frame index and the timer off the same base register as the
  WidgetDesc copy (`lhu $v1,0x10($a1)`, `lbu 0x12($a1)`, `lb 0x13($a1)`).
```

## sprDraw

```text
Projects one billboard, culls it against the near/far radii, the frustum and
the screen rectangle, then emits its prim/fog colour and hands the rest to
sprDrawRect.

Two shapes here are load-bearing rather than cosmetic. The fade is clamped
with a conditional expression because the ROM keeps the unclamped value and
the clamped one in separate registers (`mov.s $f24,$f4` ahead of the branch),
which `if (a < 0.0f) a = 0.0f;` on a single variable does not produce. And
the two texture scales start from a copy of one another: spelled as two
independent `((s32)(d * gViewFov) << 8) / ...` expressions cse folds the
two shifts into one and the function comes out a word short.
```

## sprDrawRect

```text
Emits one SprList node's textured rectangle (sprDraw is the only
caller): G_SETPRIMDEPTH from depth, then -- only when the node's Texture differs
from the one last loaded, gSprs.lastPic, which the caller updates right
after this returns -- the TLUT/tile load chosen by Texture.unk1A (0 = CI4,
1 = CI8, 2 = 16b, 3 = 32b), then G_TEXRECT + G_RDPHALF_1 + G_RDPHALF_2.
scaleS/scaleT are the s/t scales (dsdx/dtdy, 1<<10 = 1:1) the caller derived
from the node's size; unk21 bits 2 and 4 mirror the rectangle in s and t.

WHY each spelling is the one that matches (570/570, try_match.sh -O2 -G0,
AS_OPT=-O1, game assembler):

- dtdy/dsdx are s32 locals, declared dtdy FIRST, and every signed use is
  spelled (s16)dsdx / (s16)dtdy.
    * s32, because with s16 locals `dsdx = scaleS` is a subreg copy and cse
      rewrites the later `-dsdx` as `-scaleS`: that is `negu $t7,$t8` instead
      of the ROM's `addu $t7,$t8,$zero` / `negu $t7,$t7`, and the extra
      reference of scaleS/scaleT reorders global.c's allocno priorities (the
      old prologue diff: dlp in $s0 and scaleT in $t9, ROM has dlp in $t9,
      scaleT in $s1, the -16 in $s0). With s32 copies scaleT has exactly 3
      references and the ROM's order falls out.
    * (s16) at the uses, because the ROM sign-extends at each use
      (`sll 16 / sra 16` before the bgez tests and the multiplies), which
      is what a 16-bit view of a 32-bit variable costs.
    * dtdy declared first: the two have the same integer allocno priority
      (5 refs over 637 vs 641 insns), so global.c breaks the tie by pseudo
      number, i.e. declaration order; dtdy must win to take $t6 (ROM) and
      leave $t7 to dsdx.

- depth is s32 (the prototype sprDraw is compiled against) and is
  narrowed with (u16) at its one use; the ROM reads only the low half of
  the stack slot (`lhu 0x1A($sp)`), and the cast gives exactly that.

- gSprs.lastPic, not a scalar D_80289318: same address (SprList head +
  0x40), and sprDraw already stores the node's Texture there under this
  name; a single use per block compiles to the same bare %hi/%lo load
  either way.

- Each Gfx command is a block-local `Gfx *g = dl++;` (one per macro site),
  as everywhere else in this file.

- lrx/lry are built in place, one operation per statement, starting from
  the integer (unk0C - 1). Because each is assigned four times it is a
  global.c pseudo from the very first statement, so the int->float
  convert, the multiply, the divide and the add all target lrx/lry
  directly and there is no block-local quantity for the chain. That leaves
  only the 4096.0f pseudo and the two int->float conversions of scaleS/scaleT
  for local-alloc, which then gives the literal $f2 (ROM). In the
  one-expression form the two chains are local quantities of 6 refs each
  and outrank the 3-ref literal, which drops to $f6 -- 8 words of FP
  register swap. 4096.0f is a plain literal for the same pool-ownership
  reason as in screenSprDraw (this object owns D_801064E0).

- The G_RDPHALF_1 word is ONE expression with the s and t selections as
  nested conditionals -- the gSPTextureRectangle shape, where s and t are
  macro arguments. fold distributes the `<< 16` and `& 0xFFFF` into the
  conditional arms, so every arm carries its own shift/mask exactly as the
  ROM does. Written as if/else statements into s and t instead, the two
  dtdy arms end in the same and/subu/andi triple and jump2's cross-jumping
  merges them (-3 words; the ROM keeps both copies), and sched1 also hoists
  the next `dl++` above the w1 store. As one expression the arms' RTL is
  not identical at jump2 time and the store order stays as in the ROM.
```

## backdropPlaceAll

```text
Per-frame placement pass over the ListC chain. A node with unk62 set is a
cylindrical scroller: its horizontal position comes from the bearing of the
camera-to-target vector, wrapped into +-one strip width, and its vertical
position from the camera pitch vector rotated by gCamEye.rot.x, clamped so it
never sinks below hh + D_801ED638. A node with a parent (unk08) is placed
relative to the parent's already-computed unk68/unk50 and culled against the
1280x960 screen box. unk60 is the "draw me" flag backdropDrawAll tests.

The float constants are written as plain literals because this object owns
its own .rodata block (ROM 0x7440..0x75F4); as externs they become MEMs and
the global allocator ranks them differently. 3.141592654 is a double, hence
the cvt.d.s / div.d / cvt.s.d around the divide.
```

## screenFadeDraw

```text
Renders the pause/menu view: the HUD flag is cleared for the duration and
restored on the way out.

Two spellings here are load-bearing and were read back off the ROM.

The flag is taken through a pointer. With the plain `saved = D_801ED403;
D_801ED403 = 0;` the two accesses are bare-symbol macros, each two words,
and a two-word store cannot fill the jal's delay slot -- the function comes
out 74 instructions with a nop there. The ROM materialises the address once
(`la $v0`) and fills the slot with `sb $zero,0($v0)`, which is what the
pointer gives. The restore is spelled as the symbol again, and that is not
an inconsistency in the recovery: writing `*flag = saved;` keeps the pointer
live across all six calls, costing a second callee-saved register.

unk3C is assigned separately in each arm of the outer test rather than
through one store after it. The ROM has a single `swc1` ahead of the
`la $s0`, which is a cross-jumped tail: cross-jumping runs after reload, so
the merged store lands in front of the address load that the scheduler had
already placed first in that block. Written as one store after the if/else
the store is in the block from the start, the scheduler ranks the address
load above it (its result feeds the call argument, the store's only
successor is the call itself, an anti-dependence of cost zero), and the two
come out in the opposite order.
```

## screenFadeSet

```text
arg4 is s16, not u16: the call sites in src/game/game.c (outroSummary)
and at 0x801312D8 (prehistBossUpdate, still assembly) pass -30/-20 and reach the
callee as `addiu $v0,$zero,-0x1E`/`-0x14`, which only a signed declaration
emits. This function's own bytes do not prove either width (an `sb` stores
the low half either way).

r, g and b are not u8, which is what they were declared until bulletBombUpdate
(bullet.c): the `andi 0xFF` on each here is the conversion to
fadeSetRgb's u8 parameters, and this function is 20/20 with u8, s16 or
s32.  Every other caller in matched code passes constants and is identical
under all three.  bulletBombUpdate passes variables and the ROM sign-extends
them (sll/sra 16 at 0x801ABEC8..D4) where a u8 parameter is masked: with
u8 it is 365 words for 367.  CHOICE between s16 and s32, which give the
same bytes there too: s16, as the two parameters behind them.
```

## hudDrawStatus

```text
The whole per-frame HUD: the pause/inventory screen when gShowPadSprites is set,
otherwise the in-game readouts -- the eased counters and their text, the
lives row, the boss health bar on boss levels, and the multi-bar gauge the
remaining modes draw with fill rectangles. 1085/1085 (0x8014D66C-0x8014E760).

The float constants are plain literals: this function's .rodata ("%8d",
"%2d", "%d/%d" at 0x80106510..) and .late_rodata (from 0x80106520) are its
own, emitted in reference order. The two 2.0s are doubles, hence the
cvt.d.s / div.d / cvt.s.d around each smoothing divide, and they are not
deduplicated because the period assembler pooled each reference
separately. The 2147483648.0f in the pool is gcc's float-to-unsigned bias
for the u8 colour store, not a constant the author wrote.

The decisive late fixes (notes/history/nearmiss/func_8014D66C_933of1085.c has the
earlier history): strlen as the compiler builtin (1068 -> 1079), the
second-pass x expression's grouping (-> 1080) and the conditional spelling
of the lives clamp (-> 1085). Each is explained at its statement.
```

## debrisBurst

```text
Spreads `count` debris sprites evenly around a circle, one call to
debrisSpawn each. `v` is only ever read back through .x and .z, which is
why .y is never initialised -- vec3RotateY copies it through untouched and
nothing downstream looks at it.

The three constants here are this object's own literals rather than externs,
and that is load-bearing rather than cosmetic: as `extern const` they are
MEMs, which ranks them differently in the global allocator and exchanges
$f24 and $f26 between `step` and the hoisted 3.0f. See glover.yaml.
```

## debrisSpawn

```text
debrisSpawn landed 2026-10-30. The list insert is the inlined copy of
this TU's own __inline screenSprLink (line 633) -- which is why the counter
update comes out symbolic and struct-pinned here (see the gScreenSprs note).
The kind==0/6 arm is a FLAG OR: p->unk8D = 5 THEN |= 2 (kind 0) / |= 0x10
(kind 6); cse folds 5|2/5|0x15 to the constants, but the |= keeps the equiv
note off the second setter's pseudo, which is what lets jump2 cross-jump the
two sb stores and drop the j. A register local instead reaches the ROM load
order but 190/206; every plain-store spelling keeps the j.
```
