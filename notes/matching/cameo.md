# cameo.c: how it was matched

The measurements and history that used to stand in src/game/cameo.c's
comments, moved here in refactor step 2 (2026-12-10).

## The object (was the file header)

vram 0x8012ACC0-0x8012C2B0 (0x15F0 bytes, 10 functions), `-O2`.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.

rodata run 10: 0x80101890-0x80101998, owned (glover.yaml,
`[0x2890, .rodata, cameo.c]`). First literal 0x801018B8 (= pair + 0x28: the
jump table is 8-aligned behind a zero word), last one referenced from this
text range 0x80101994. Nothing outside 0x8012ACC0-0x8012C2B0 references into
the run, and no function in this object references outside it. The eight
bytes from 0x80101998 to the next object's pair are not this object's; they
stay in main_rdata1b.

LOWER boundary 0x8012ACC0 -- FILL, the "INK 4.20" banner described as
game.c's upper seam.

UPPER boundary 0x8012C2B0 -- FILL. jr $ra at 0x8012C2A0, delay slot
0x8012C2A4, then two words at 0x8012C2A8 -- 0x01000000 0x03002E74, the
second of which is not an instruction and ends in ".t", a section-name
fragment. Corroborated by optimisation level: the object above is -O0 (see
lzss.c) and this one is -O2, and a different optimisation level cannot be
the same object.

## The data

.data, vram 0x801E76B0 (notes/code_8012ACC0_DATA.md), one word between two
runs of linker debris ("AEXW4eve" below, "@@Z?_Clocpt" above), so the whole
of an object's .data; this object is the only one with text between game.c
and lzss.c. Its code does not use it: game.c and landload.c do (the
"CamColSph" records of the landscape model). OWNERSHIP IS BY POSITION ONLY:
nothing in this object references the word, and it is this object's only
because no other object can sit between those two debris runs (accepted by
owner ruling, 2026-12-09, second set).

.bss, vram 0x801F95C0..0x801F968C, in the order include/cameo.h declares it
(the .bss rule). All six are globals on the ladder (notes/BSS_ALIGNMENT.md):
the second sphere, the position and the list each sit on 8 behind an end at
4 mod 8.

Refactor step 2, measured and NOT done:
- gCameoCamPos cannot be static: as a 12-byte static it would be 4-aligned
  and move from 0x801F9618 to 0x801F9614, directly behind gCamColSphLook's
  end.
- gCameoSavedCamFollow / gCameoSavedCamFollowVel (only this file uses them)
  could be static by alignment (4 either way), but a static in the block
  means the file must include its own header below the block, and the block
  needs CameoList, which include/cameo.h defines. They stay global.

## cameoLink: the list's count (owner ruling 2026-12-01)

The count is a member of the list's record (CameoList, include/cameo.h): the
ROM keeps its lw/addiu/sw behind the `seq->next->prev = seq` store, which
sched1 hoists above that store for a scalar of its own (12/19).

## cameoRunInst

What the ROM decided:
- the blocks are in the ROM in the order 6, 0, 1, 3, 5, 2, 4, and case 2's
  inner ones -7, -6, -5, -4, -2, -1, 0, default: cc1 lays switch blocks out
  in source order.
- case 4's copy takes the sphere's ADDRESS (VCOPY, src/game/nmetype.c's
  macro): the ROM adds the base to the scaled index, index first
  (addu $v0,$v0,$a0 at 0x8012BB3C); assigned as a member,
  `*pos = ...->unk58[n].unk00`, the base comes first and the sum lands in
  the base's register (783/792). playerStateUpdate (player.c) has the same
  access, written the same way.
- the tail's `== 4` arm is empty in the ROM too: 0x8012BC18 compares the
  opcode with 4 and leaves, and only then with 5.
- `step->unk02++` (frame) is the then-arm and the reset the else-arm: the
  ROM branches on unk04 (length) == 0 with the reset in an annulled slot
  (beql at 0x8012BC5C), which reorg takes from the arm the branch jumps to.
- the two ABS tests are doubles (0.1 and 0.05 are unsuffixed), and the ROM
  pools 0.05 once per arm of each: the comparison distributed over ABS's two
  arms.
