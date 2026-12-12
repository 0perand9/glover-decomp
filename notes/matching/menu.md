# src/game/menu.c: matching notes

The measurements and history that used to stand in src/game/menu.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (the carve of run 2's object)

```text
RUN 2'S OBJECT: vram [0x8010E0D0, 0x80110518), 24 functions, 5192 bytes.
The LOWEST C object in the ROM -- everything below it is SN's hand-written
host-comms and exception plumbing.

ALL 24 FUNCTIONS ARE C. It is the front end: the two "fade" sprites that
slide across the screen between states (menuFadeLoad..menuFadeUpdate), the
boot logo screens (logoScreens), the teardown (killTitle), the
foreground actors that swing in and out (fgObjCreate..fgObjsFree), and
the menu state machine with its handler table (menuRunState..end).

Four things found here that are not this object's alone:

  - `if (c) { ...; return 1; } rest; return 0;` and its mirror image do NOT
    lay out in source order. jump.c's "if (foo) bar; else break;" rewrite
    (gcc-2.7.2.3 jump.c:1800) swaps the two ranges whenever the second ends
    in an unconditional jump, which a `return` is, so the block
    the ROM has LAST is the one the source wrote FIRST. timeTrialStart and
    practiceStart are `if (!c) { short; return 0; } long; return 1;` and
    the ROM has the short arm at the bottom. A result variable also gives
    that layout but costs $v0 for the block's constants (practiceStart).
  - menuFadeFree and menuFadeLoad are non-static `__inline`: each exists
    at its own address and open-coded in a later function. The tell is
    addressing -- out of line the two sprites are $s0 and $s0 + 0x74, in
    the copies they are two separate `la`s.
  - An address held in a hoisted register says which SYMBOL the access was
    spelled against. fgSwingArrive reads the word at 0x801F6138 as
    0x10($s2), $s2 being &gFgSwingStage[0]; a separate extern cannot become
    that, so the word is gFgSwingStage[4] everywhere in this file.
  - tools/try_match.sh reported menuFadeLoad as a full match with two
    store chains in the wrong order: the six `sb` differ only in their
    relocation addends, which it masks. The linked verify caught it.
    A relocation-aware compare (rcmp.py, git history) resolves D_/func_ relocations against the
    ROM before comparing and was used for everything after that.

notes/MAIN_CARVE.md investigated this region and DECLINED it, naming
0x8010E0D0 as "the best available seam for run 2's object ... That is a
bet, so it is not declared." It is no longer a bet. The mechanism is
LANGUAGE -- the one already accepted for main_asmblob_8011C720 higher up:
cc1 cannot emit these instructions, so a blob containing them cannot share
a translation unit with C.

MEASURED ON BOTH SIDES, by whole-word decoding of every instruction:

                             below the seam      this object
    COP0 (mfc0/mtc0/tlb)           51                 0
    cache                           2                 0
    break                           1                 0
    ld / sd (64-bit)              121                 0
    $k0 or $k1 as an operand      217                 0

392 below, zero here. cc1 -mabi=32 emits none of them: $k0/$k1 are
reserved for the exception handler and are never allocatable, ld/sd are
not generated for 32-bit scalars, and mfc0/mtc0/cache/break have no C
spelling at all. The function immediately below the seam settles it by
itself -- it ends `ld $t0,0x208($k0)` at 0x8010E0BC and
`sd $t0,0x110($k0)` at 0x8010E0C4, restoring saved registers through the
kernel-reserved base register.

The four apparent $k0/$k1 uses the same scan reports inside this object
were checked and are FALSE POSITIVES of a crude decoder: 0x8010EF40,
0x8010EF44, 0x8010F08C and 0x8010F090 are swc1/lwc1 on $f27 and $f26,
where the rt field holds an FP register number, not a GPR. Recorded
because the same scan will report them again.

THE SEAM IS UNIQUE, and that is what turns the language partition into an
address. The language argument puts it above 0x8010DFD4, the last mfc0.
The rcsid partition puts it at or below 0x8010E1C8: run 2 is the only run
this text references, and 0x8010E1C8 is its first referencing instruction.
Between 0x8010DFD4 and 0x8010E0D0 there is no function boundary at all --
the COP0-register dump runs through its jr $ra at 0x8010E0C8 -- and the
only function starts in (0x8010E0D0, 0x8010E1C8] are 0x8010E0D8 (8 mod 16)
and 0x8010E174 (4 mod 16), both excluded because object starts in this ROM
are 16-byte aligned without exception. One admissible address.

By fill class the seam is FLUSH, and that is deliberately not what is
relied on.

menuItemNop AND menuFadeWait ARE C BECAUSE splat MADE THEM C, not
because anything was reverse-engineered: each is `jr $ra` + nop, an
eight-byte empty stub, and spimdisasm recognises that shape and emits
`void f(void) {}`. Neither had a label before this carve -- both are the
target of no jal, so spimdisasm folded their two words into the end of the
function above. Declaring the segment at 0x8010E0D0 is what made the first
one a symbol, the same way the segment boundary alone recovered
actorConfineToSphere and crcInit.

OPT LEVEL: -O2, measured -- not one `addu $fp,$sp,$zero` in the range.
Assembler at -O1.

NO SPLAT MIS-SPLIT: all 22 of the remaining labels are preceded by
jr $ra + delay slot and each contains a jr $ra of its own.

RODATA: run 2, ROM 0x10A0..0x1220 (vram 0x801000A0..0x80100220), CLAIMED in
glover.yaml as a `.rodata` subsegment cut pair to pair. Strings are cc1's
(identical literals merged per file, emitted in the chunk of the first
function that names them); every float and double was pooled by the period
assembler from a `li.s`/`li.d` in first-use order with no merging, which is
why four of the six doubles sit at 4 mod 8 and why 1.0f appears four times.
So the C writes plain literals, and functions that share a string have to
come out of assembly in text order.
/
```

## The .bss block

```text
The object's .bss, 0x801F6040..0x801F652C (notes/data/frontend.md),
in address order. Its statics need the block ahead of include/menu.h,
which declares the globals (the header's .bss rule), and so ahead of
game.h, which includes it. A static is aligned on the largest power of
two dividing its size, at most 4, a global on 8 from 8 bytes up
(notes/BSS_ALIGNMENT.md): gHighlightB (0x801F6388) and D_801F6408
(0x801F6408) sit on 8 behind objects that end at 4 mod 8, so they are
global.
```

## sMenuCursorScale

```text
The cursor's target scale and x offset, and the integer position it is
easing towards (also written by titleUpdate in the next object).
```

## The #ident pair

```text
The head of this object's .rodata run (rcsid run 2, ROM 0x10A0..0x1220): the unreferenced "$Revision:"
pair every source file in this ROM emits, written as the two `#ident`
lines it came from. cc1 puts them at the head of .rdata, unlabelled and
unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
pragma for D_801000A0.
```

## timeTrialStart

```text
Leaves the fade screen once gMenuFadeDone is set: black background, both fades
to 300, both framebuffers cleared, then on to game mode 0xF. Written as an
early return: jump.c's "if (foo) bar; else break;" rewrite then swaps the
two ranges, which is the ROM's layout with the short arm last. The opposite
spelling puts the short arm first. practiceStart below has the same shape
and cannot be spelled with a result variable instead (its constants would
take $v0); this one could, and follows its sibling. Two statements for the
fade pair (unk0C, unk0E), in this order: a chained assignment stores the
target first.
```

## practiceStart

```text
As timeTrialStart, into the practice level: slot 6 of the save table is
cleared and made current. cse folds the index of the first gSaveSlots
reference to the 6 just stored; the second, across the call, reloads it.
```

## menuFadeLoad

```text
Loads the two fade sprites and parks them off screen, left and right.
__inline and not static: the ROM has this body out of line here AND
open-coded in menuFadeClose and menuFadeOpen, where the two sprite
addresses are separate `la`s instead of $s0 and $s0 + 0x74. One source,
both shapes: MATCHING_GUIDE's note on expand_inline_function is the likely
mechanism, the measurement is that all three copies match from this body.
The colour bytes are one chain, like the two
scale chains: it stores right to left, which is the ROM's [1] b, g, r then
[0] b, g, r (two chains in [0], [1] order store [0] first; the harness
cannot see that, the link can).
```

## menuFadeUpdate

```text
Moves the fade sprites: both at y 520 (120 once gMenuExitFade is set), x
stepping apart or together by a speed that grows 16% a tick. gMenuFadeDone is
set while the move has finished. Closing in also steps gMusicVolumeNow down by
1000 a tick into sndSetMasterVolume(2, ...) and, until x reaches 160, the alpha
at gMenuFadeAlpha down by 10.

The y stores are written in both arms: cross-jumping merges them below the
join, which is where the ROM has them, and the join is what makes it reload
gMenuExitFade. One assignment from a selected value becomes a branchless
load-520 / bnez / load-120 and keeps the flag in a register (108 words).
1.16 is a double.
```

## logoScreens

```text
The boot logo screens, one call a tick, returning 1 when done. Tick 1
builds the backdrop -- the N64 logo, or the licence screen straight away
when osTvType is non-zero -- which fades in over ticks 2..69. A press after
tick 125 swaps in the licence screen, a second after tick 250 leaves.

Forced by the ROM, each with the alternative measured:
 - `goto done`: the non-zero osTvType path enters the one copy of the
   teardown directly. A flag tested by the second `if` is not threaded away
   (174 words), and writing the teardown twice leaves two copies of both
   loops (189), because cross-jumping stops at a label.
 - the tick window is two nested tests: `>= 2 && < 70` folds to one range
   check (addiu -2 / sltiu 68).
 - the alpha step re-reads the member in each arm; cross-jumping merges the
   two byte stores and the shared QImode load is what leaves the ROM's
   `andi`. A u8 local is promoted to SImode and has none.
 - the ternary names "n64.bmp" first: that is the pool order, and the
   opposite test sense flips the `bnez` to `beqz`.
```

## killTitle

```text
Tears the front end down: sprites, backdrop, the foreground actors, every
bank's allocations and both sprite lists, then hands the upper region back
to the heap. The second half is src/game/game.c's freeScn nearly
statement for statement and is spelled as that file spells it. The first
three calls after textQueueReap are menuFadeFree open-coded: its two
sprite addresses are separate `la`s here, $s0 and $s0 + 0x74 out of line.
```

## fgSwingLeave

```text
The foreground objects swinging away from rest as a screen is left, once a
tick (the exit handlers run it until the fade is done): each takes its
alpha from slot 0's amplitude (opaque at 0, clear past 110), is displaced
from its rest position along the axis and
sign its kind (gFgSwingDir) names -- 0/1 plus/minus in y, 2/3 minus/plus in x
at 1.6 times the amplitude -- with unk78[0] displaced to match, and has its
amplitude grown by a speed that itself grows 0.8 a tick, up to 500.

The alpha is one conditional expression assigned to the member: the ROM
loads the actor pointer before the first test and stores in every arm. As
if/else statements it is 190 words. 111.0f in the first test and 110.0f in
the others are the ROM's two literals. gFgSwingStage[4] is discussed at its
declaration. 1.6 and 0.8 are doubles.
```

## fgSwingArrive

```text
The same objects swinging in to rest, from the amplitude fgSwingInit
set (every screen's update runs it): as fgSwingLeave (at 1.2 times the
amplitude), but each slot waits for its own start tick (sFgSwingDelay against
the sFgSwingTick counter), shrinks its amplitude, and on reaching 1 reverses
its speed scaled by sFgSwingBounce and moves to the next stage -- a bounce. At
stage 3 the actor is put back at rest; the `j` loop that does it indexes
with `i`, as the ROM does (its five pointers are copies of the outer
loop's and none of them advances). gMenuReady reports the last slot done.

`sFgSwingTick > sFgSwingDelay[i]` is spelled in the ROM's load order; the other
way round the two loads swap.
```

## menuRunState

```text
One tick of the front-end state machine: gMenuState picks the State,
gMenuStep the handler within it. Empty handler slots are stepped over, and
a handler returning non-zero advances to the next. The handler is passed
the State as well as the input code -- the ROM builds the State's address
in $a1 and indexes funcs[] off that same register.

The count is stored before gFgSwingStage[4] is cleared. Written the other way
round the clear is emitted ahead of the index multiply and the `.count`
load, 81/92; the ROM has it after them. (With the word declared as a scalar
of its own the opposite statement order is the one that matches -- a scalar
store sinks below that load and an array element's does not, presumably
MEM_IN_STRUCT_P; not confirmed in a dump. fgSwingArrive rules the scalar
declaration out.)
```

## menuNextStep

```text
Advances a sub-state counter; running off the end of the seven-entry
handler table queues state 0xD and remembers the state being left. The load
and the increment are two statements on one variable -- `v = *step + 1`
puts the load in $v0 and the sum in $a2 -- and the two exclusions are
nested ifs, since `&&` folds them into one xori/sltu/and test.
```

## doMenu

```text
The front-end menu, once a tick. Tick 0 sets the scene up -- light, ambient,
fog and, for every state but 0, the "backgr.bmp" backdrop -- and the rest
turns the pad into an input code for the state machine: 0/1 stick down/up
(with a six-tick repeat delay), 4 select, 5 back, 6 nothing.

Forced by the ROM, each with the alternative measured:
 - `input` is assigned 6 twice, by its initialiser and again after the
   setup block: both `sw` are in the ROM, and dropping the initialiser
   loses the first (267 words).
 - the fog colour is three statements in the backdrop arm (stores r, g, b)
   and one chain in the other (stores b, g, r). Spelled alike the two arms
   cross-jump into one copy (262 words).
 - `enable = 1` is written once, after the join. Written at the end of both
   arms it shares an address register with the `enable = 0` above, which
   costs $s1 and a larger frame.
```

## menuNavigate

```text
The menu handler: eases the cursor sprite a third of the way to the current
item each tick, steps its scale towards sMenuCursorScale by 120, and then acts on
the input code -- 0/1 move down/up over the kind-3 items, 2/3 step to the
next/previous item if it is selectable, 4 select, 5 back.

Read off the opcodes: the item's x goes through the unsigned int-to-float
path (cvt.d.w, bgez, add 4294967296.0) and its y through cvt.s.w, and `cur`
is compared with sltu, so unk04 and cur are u32. Each range test on the
item kind is two nested ifs; `> 0 && < 4` folds to addiu -1 / sltiu 3. The
jump table has seven slots, so input 6 has a case of its own. Case 3's
wrap stores `count`, not count - 1, as the ROM does.
```

## The .data block

```text
THIS OBJECT'S .data, vram 0x801E5890..0x801E659C (ROM 0xE6890..0xE759C),
defined here in the ROM's order, below every function it names
(notes/data/frontend.md). It starts behind asm/main.s's memory map
(gSnMemMap, 0x50 bytes); "@@8" debris at 0x801E659C ends it. Every slot
of the state table is called as a MenuHandler, (MenuInput *, State *),
and the screens' handlers are declared so in their headers. Two are
not: titleEnter (state 1, slot 0) genuinely takes and returns nothing,
and its initialiser draws gcc's "incompatible pointer type" warning;
the ROM cannot show whether the original cast it, so it is not cast
here. cameo.c's setPresent (state 0, slot 1) was defined (void) and
declared here without a prototype (owner ruling 2026-12-01); since the
follow-up round (2026-12-10) it is defined as a MenuHandler,
(MenuInput *, State *), using neither argument, and cameo.h declares it:
cameo.c and menu.c are byte-identical so, as func_8010E0D8 was.
Pieces nothing references are marked UNKNOWN where they stand.
```

## From include/menu.h

## MenuInput (include/menu.h)

```text
What a front-end state handler is handed as its first argument (State's
funcs[], src/game/menu.c): the tick's input code -- 0/1 stick down/up,
2/3 next/previous, 4 select, 5 back, 6 nothing -- as the first member of a
record, not as a bare `s32 *`.

The ROM shows it at one site, slotSelUpdate (src/game/slotsel.c) at
0x80111CF8: `input->code = 6; sSlotPicking = 0; state->cur = sSlotAction;`
reads sSlotAction AHEAD of the store through input. sched1 lifts a fixed
scalar's load over a varying store only when that store is a member store
(true_dependence's MEM_IN_STRUCT_P exemption). Through `s32 *input` the
.sched dump has the load depending on the store, and all six orders of the
three statements leave it behind (1893 of 1896 words at best); through the
member the dependence is gone and the source order above is exact. The one
other spelling that reaches the ROM's order is the forbidden one, reading
sSlotAction into a single-use local first.
Nothing contradicts it: with the record every handler of the five screen
objects, menuNavigate and the two callers that own the word
(doMenu's `input`, func_801282BC's `mode`) are byte-identical
(make objcheck, 170 of 170 objects; recordsUpdate's two store pairs
included), and so are the two complete bodies held in notes/history/nearmiss
(optionsUpdate, titleUpdate).
Only the first word is shown: no handler reads past it.
```

## gFgSwingStage (include/menu.h)

```text
[0..3] are the swing stages. [4] is the word splat labels D_801F6138, and
it has to be reached through this array: fgSwingArrive loads it as
0x10($s2) off the register holding &gFgSwingStage[0], which only an address
expressed against the same symbol can become -- as a separate
`extern s32 D_801F6138` that function is 270 words against 267. Whether the
original was a longer array or a struct of {s32[4]; s32} the codegen does
not say (both spellings are byte-identical). Nothing shows the word after
it, sMenuItemCount, to belong to the same object, so that one stays a scalar. (menu.c)
```
