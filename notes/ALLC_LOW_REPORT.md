# feat/allc-low: working report

Scope: the eleven function pragmas of code_80110520 / 80112830 / 80114740 /
80117020 / 80118B70 / 8012ACC0, and `asm/main2z.s` as a stretch.

## Landed (each after a linked `make verify` reporting IDENTICAL)

| function | insns | commit | what it is |
|---|---|---|---|
| func_80114784 | 310 | a7b23b4 | story text page draw |
| func_801128C8 | 340 | c047c7a | title screen setup |
| func_80118590 | 374 | 5ef5392 | sound options screen setup (claims rodata run 6 in glover.yaml) |
| func_801190BC | 517 | b8012bb | the two-choice screen, per frame |
| func_8011541C | 562 | 27d2ecf | best-times table |
| func_8012B048 | 792 | 385a3d2 | sequence (cutscene) step interpreter |
| func_801198D0 | 903 | c9e0ff0 | name entry screen |
| func_80115CE4 | 1178 | baaf546 | records screen |

code_80114740.c, code_80118B70.c and code_8012ACC0.c have no pragma left.

## Not landed

- `func_801170DC` (code_80117020.c, 1321): **complete in C, held by the
  assembler layer.** notes/nearmiss/func_801170DC_1321of1321_NEEDS_FIXUP_RULE.c.
  With tools/fixup_asm.py as it stands it is one `nop` short at each of four
  `bc1fl` sites (1317 instructions, LCS 1305/1321, nothing else differs).
  With notes/fixup_asm-likely-fp-branch-pads-jump.patch it is 1321/1321 and a
  linked `make verify` reports the ROM identical; the patch is the earlier
  unmeasured one plus the arm that makes it fire (the second multiply sits in
  the slot of a `j`, not directly behind the branch), and its header has the
  measurement: 168 of 168 objects' fixup output unchanged, the function exact
  with it and short without. The tool is not this branch's to change.
- `func_80112F80` (code_80112830.c, 1417 instructions): **complete in C, held
  by the assembler layer.** notes/nearmiss/func_80112F80_1417of1417_NEEDS_FIXUP_RULE.c.
  1409 instructions with the tool as it stands, 1413 with the pending rule
  above, 1417/1417 with that and a SECOND rule,
  notes/fixup_asm-jump-slot-mul-pad.patch (stacked on the first): the
  mul->mul pad at the head of the block behind a `j` whose slot held a
  multiply. It is the count the guide left unexamined (`mul / j / nop / nop /
  mul`, ten sites in the ROM, none without the second nop;
  notes/code_80112830/scan_mul_jump_slot.py). Measured the same way as the
  first: 168 of 168 objects' fixup output unchanged, and with both rules, the
  function in the source and `D_801F69D0` in symbol_addrs.txt a from-scratch
  split and `make verify` report the ROM identical. Nothing of that is
  committed: the pragma stands.
- `func_80110598` (code_80110520.c, 1896 instructions): **near-miss, two
  sites.** notes/nearmiss/func_80110598_1877of1896.c (1894 instructions
  built, LCS 1877/1896, not linked). (A) the third button's text row,
  fifteen instructions: the ROM multiplies by three in both arms of the
  condition and reuses the flag it tested in the false arm; no spelling
  found. (B) one load of D_801F6860 that the ROM schedules ahead of a store
  through `arg0`: exact when that store is a member store through a struct
  pointer, which would make the handlers' first argument a record -- a
  question for the owner, not for one function.

## main2z

All six functions are written and each assembles to the ROM's words under
tools/try_match.sh (38/38, 126/126, 3/3, 13/13, 149/149, 15/15); none is
linked, because the seam is not mine to declare. notes/nearmiss/main2z/README.md
has the functions, the scores, and the seam question -- including a third
reading (run 15's object, a pure string table, has no text at all, so all six
functions are run 16's object and the boundary is the already-proved
0x80133900) that is an inference, not a measurement.

## Edits to shared files

- `glover.yaml`: rodata run 6 claimed for code_80117020 (`main_rdata_r6`
  became `main_rdata_r5z` + `[0x1840, .rodata, code_80117020]` +
  `main_rdata_r6z`), comment updated.
- `include/structs.h`: `SeqStep` gained unk0A, the operand union at 0x0C and
  unk18 (appended); `Camera.pad0E8` became `f32 unk0E8`.
- `include/variables.h`: `D_801E6850` and `D_801EAA14` are records, not
  `u8[]` (func_80115CE4's inline copies need the alignment; the reasoning is
  at the declarations).
- `linker_scripts/hardcoded_syms.txt`: `memset = 0x8012C2B0` (cc1's own call
  for `char buf[20] = "M";`).
- `linker_scripts/symbol_addrs.txt`: `D_801E6714` (size 4).
- `src/code_80132940.c` (not one of my files; complete, -O0): six
  `&D_801E6850[0x1E * k]` became `&D_801E6850[5 * k]`, the same addresses
  under the record type. `make objcheck`: only my five objects differ from
  the baseline.

## Things worth the owner's eye

- func_801190BC: an unused `char buf[2]` (frame evidence at the site; the
  standing ruling on unused aggregates) and `case 2: break;` in a switch on
  `(s32)arg1->cur` (the ROM's three-label decision tree with a signed index;
  the label's value is not recoverable).
- func_8012B048: an empty `else if (step->unk00 == 4) { }` arm, which the ROM
  has as a compare-and-leave at 0x8012BC18.
- func_801198D0: `D_801E6700[strlen(D_801E6700) + 1] = 0`, the ROM's own
  off-by-one.
