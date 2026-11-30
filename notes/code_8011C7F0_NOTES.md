# code_8011C7F0 -- state and findings

`src/code_8011C7F0.c` is run 9's object, vram `[0x8011C7F0, 0x8012ACC0)`,
48 functions, `-O2 -G0`, assembled at `-O1`: the front end and the game's
state machine (title menu, level select, language select, summary screens,
level start and teardown, the per-frame game-state handlers).

## State

| function | insns | state |
|---|---|---|
| func_8012860C | 458 | C, 458/458 (the language select screen) |
| func_8011D88C | 437 | C, 437/437 (loads a level) |
| func_801246AC | 544 | C, 544/544 (a level exit's per-frame check) |
| func_8011CD50 | 720 | assembly |
| func_8011FF40 | 760 | assembly |
| func_80128F74 | 761 | assembly |
| func_80129AFC | 806 | assembly |
| func_80125794 | 830 | assembly |
| func_80121FF4 | 889 | assembly |
| func_8011EAB8 | 1000 | assembly |
| func_80123514 | 1161 | assembly |
| func_80120D18 | 1245 | assembly |
| func_8012643C | 1828 | assembly |

(The driver's counts include each function's rodata words; the counts here
are instructions to the function's `jr $ra` slot.)

## Tools

`notes/code_801779C0/score.sh <copy of the TU> func...` is the scorer used
throughout (whole TU, pragmas stripped, with the `[rcmp]` line resolving
relocations). Only a linked `make verify` is taken as proof.

## Rodata

Run 9 is ROM `0x1DC0..0x2890` (vram `0x80100DC0..0x80101890`), claimed whole
as `[0x1DC0, .rodata, code_8011C7F0]`. Each function still in assembly carries
its own strings, jump table and pooled floats in its migrated `.s`; strings
two functions name are pinned to the first by `function_owner:` in
`symbol_addrs.txt`. A function that becomes C while the owner of a string it
shares is still assembly names that string as an extern (`D_8010127C`,
"Backdrop", owned by func_80120D18).

## Objects, and where this file changed its view

* **`Pad190` is based at 0x801FAA90**, as `src/code_80133E60.c` fills it in.
  This file used to declare `Pad190 D_801FAA92[]` with the stick's y at +0;
  func_8012860C reads the stick's x (`lh` of `D_801FAA90 + 400x`,
  0x8012892C). `stick` is `stickY`, `unk34..unk37` are `unk036[0..3]`. Every
  function matched under the old spelling is byte-identical.
  `src/code_8010E0D0.c` still has the old one.
* **The per-world records start at 0x801E7390** (`World`, 0x18 bytes: object
  bank, texture bank, first and last level). func_8011D88C reads `lb` at
  `0x801E7390 + w * 0x18` and `0x801E7391 + w * 0x18`. The old `Band
  D_801E7392[]` was the same records based at the low bound; func_8012ABFC is
  byte-identical respelled.
* **`Level.unk28`** (s32, an object bank id) is named out of the name's
  ceiling: `lw` of `D_801E6910 + i * 0x38 + 0x28` at 0x8011DE10.
* **Seven globals this file declared as symbols of their own are members**
  of `Camera D_8028F9C8` (`unk004`, `unk100`, `unk12C`, `unk15C`; were
  `D_8028F9CC`, `D_8028FAC8`, `D_8028FAF4`, `D_8028FB24`), of `Unk5AC
  D_8028FBD8` (`unk20`, `unk574`; were `D_8028FBF8`, `D_8029014C`), of
  `Unk164 D_8029F468` (`unk124`; was `D_8029F58C`) and of `D_80290188[]`
  (`[22]`; was `D_802901E0`). All matched functions are byte-identical
  respelled except func_8011FB8C, whose last statements had been ordered to
  suit the scalar spelling: with the members the order is the one
  func_8011F9F4 has (120 orders built, two give the ROM).
  `src/code_8010E0D0.c` and `src/code_80139D70.c` still declare
  `D_8028FAF4` / `D_8028F9CC` / `D_8028FAC8` on their own.
* **`Plat` carries the shared `Actor` at +0x80** (as `src/code_80179810.c`'s
  `Obj`); `unk18` is the exit kind, `unk38` a record with an s16 at +0x50.
* **`Unk801E7530.unk58`** (`void *`, structs.h, commit `4b7003e`): the exit
  object func_801246AC last triggered.
* **`ActCol.unk178`** is a `Plat *` here (compared with the object at
  0x80124984), one of the four `Obj *` `src/code_80179810.c` has there.
