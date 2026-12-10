# src/game/title.c: matching notes

The measurements and history that used to stand in src/game/title.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (the carve)

```text
vram 0x80112830-0x80114740 (0x1F10 bytes, 6 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles:
notes/MAIN_CARVE.md.

rodata run 4: 0x80100400-0x80100600. First literal 0x80100424 (= pair +
0x24), last one referenced from this text range 0x801005DC. Nothing
outside 0x80112830-0x80114740 references into the run, and no function in
this object references outside it. Claimed in glover.yaml as
[0x80100400, 0x801005F8): the pair is the `#ident` lines below, and the
non-zero debris from 0x801005F8 to the next pair is an asm subsegment.

LOWER boundary 0x80112830 -- FILL, the 0x0A00CCA8 word described as slotsel.c's upper seam.

UPPER boundary 0x80114740 -- FILL. jr $ra at 0x80114730, delay slot 0x80114734, then two words at
0x80114738 reading "ength.__" -- the tail of _tcslen/wcslen next to
__imp_.
/
```

## The #ident pair

```text
The head of this object's .rodata run: the unreferenced "$Revision:"
pair every source file in this ROM emits, as the two `#ident` lines it
came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.
```

## titleUpdate

```text
The title menu's per-frame draw and input: the four entries, the banners'
sway, the idle timeout into the demo.

ASSEMBLER RULES: byte-exact only with tools/fixup_asm.py's passes 0c and
0d.  At each of the four selected-entry alphas cc1 writes
    bc1fl / mul.s A (annulled slot) / j / mul.s B (slot) / $L: mul.s C
and the ROM has
    mul A / bc1fl / nop / NOP / mul B / j / nop / $L: NOP / mul C
The first is pass 0c's pad behind the emptied `bc1fl` slot (0x801137E8,
0x801139C8, 0x80113BAC, 0x80113D90), the second pass 0d's pad behind the
multiply hoisted out of the `j` (0x801137F8, 0x801139D8, 0x80113BBC,
0x80113DA0).  Without either the function is 1409 instructions for 1417;
with pass 0c alone, 1413.

What the ROM decided (each measured with the tool as it stands, LCS/1417):
 - the selected entry's brightness is `sTitleItemBright[i] / 255` in all four
   arms, not `[0]`..`[3]`: 1374 against 1124. cse folds the index inside
   each `if (i == k)` (the ROM's absolute `lw %lo(sTitleItemBright + 4k)`), but
   the address pseudos they leave behind are loop.c movables: with them
   sTitleItemBright's address has savings 5 and life 5, which at the threshold
   it meets (61 less 3 for each of the four moved before it) is
   49 * 25 = 1225 against the loop's 1191 insns, so it is moved and the
   clamps get the walking pointer in $s5. With constant indices it has
   savings 2 and stays. One more move is also what keeps 3.14 in the loop
   (life 88 at threshold 10 or 13); it is then loaded there into $f20,
   and the 0.0f sits in $s7 (`mtc1 $s7,$f14` at every compare with zero),
   as the ROM has both. (.loop: "Insn 447: regno 252 (life 5), move-insn
   savings 5 moved", "Insn 2611: regno 1192 (life 88) ... not desirable".)
 - every entry's y is `i * 35 + K` (53, 63, 73, 83), in the dim arms too:
   1382 against 1374 with the literals 53/98/143/188 there. In the dim
   arms cse folds all four sums to constants in pseudos. loop.c moves the
   first two out of the loop (life 79 at thresholds 43 and 19), where they
   get no register and are rebuilt at the call, last (`addiu $a1,$zero,
   0x35` at 0x8011335C, 0x62 at 0x80113480); by the last two the
   threshold is 13 (79 * 13 < 1191) and they stay where the sum was
   computed, ahead of the alpha (0x801134EC, 0x80113614). A literal is
   loaded last in all four. In the lit arms cse has lost `i` by then (its
   path is ten branches long) and the sum is the ROM's
   `addiu $a1,$t0,K` off the i * 35 induction variable.
 - the two clamps test `sTitleItemBrightTarget[i] < sTitleItemBright[i]` and `>` with the
   target on the left: 1395 against 1382. The later of the two loads is
   the giv loop.c reduces first, and the ROM steps sTitleItemBright's pointer
   ahead of sTitleItemBrightTarget's (0x801140E8, 0x80114108).
 - both clamps have an `else` that stores the target, so the second undoes
   the first's step: the ROM's own logic.
 - `state->cur > 0` is a signed test (blez at 0x801143A8), as
   optionsUpdate's and difficultyUpdate's are.
 - D_801F69D0 is six ScreenSpr directly ahead of gMenuCallOnLeave (0x801F69D0 +
   6 * 0x74 = 0x801F6C88); the ROM walks their unk0C from 0x801F69DC in
   steps of 0x74. Nothing else in the ROM references them.
 - the cursor's easing in the `else` of `gMenuFadeDone != 0` is the head of
   menuNavigate (src/game/menu.c) written out again.
 - D_801E7584 is gGameState[0].exitFlags and D_801FB108 is
   gPads[4].pressed[2] (notes/reconcile/BLOCKERS.md).
```

## titleDemoStart

```text
cse folds the save-table index to the 6 just stored, as in
src/game/menu.c's practiceStart.
```
