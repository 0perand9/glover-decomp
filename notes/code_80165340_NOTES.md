# code_80165340 -- state and findings

Run 29's object, vram `[0x80165340, 0x801779BC)`, 35 functions: the player's
per-frame state machine (`func_8016A058`, landed earlier; its history is in
`notes/func_8016A058/`) and everything it calls on. The object owns its
`.rodata` run (ROM `0x8710..0x9570`).

## State

| function | insns | state |
|---|---|---|
| func_80173CE8 | 16 | C, 16/16 |
| func_8017797C | 16 | C, 16/16 |
| func_80177910 | 27 | C, 27/27 |
| func_80177888 | 34 | C, 34/34 |
| func_80175388 | 37 | C, 37/37 |
| func_801766C0 | 38 | C, 38/38 |
| func_8017541C | 41 | C, 41/41 |
| func_801754C0 | 40 | C, 40/40 |
| func_80173F6C | 59 | C, 59/59 |
| func_8017479C | 77 | C, 77/77 |
| func_80176AFC | 80 | C, 80/80 |
| func_8017723C | 85 | C, 85/85 |
| func_8017574C | 97 | C, 97/97 |
| func_80175560 | 123 | C, 123/123 |
| func_80177390 | 107 | C, 107/107 |
| func_801764A8 | 134 | C, 134/134 |
| func_80176C70 | 139 | C, 139/139 |
| func_80174B58 | 125 | C, 125/125 |
| func_80173D28 | 145 | C, 145/145 |
| func_801748D0 | 162 | C, 162/162 |
| func_8017753C | 211 | C, 211/211 |
| func_80174058 | 212 | C, 212/212 |
| func_80176E9C | 232 | C, 232/232 |
| func_80176758 | 233 | C, 233/233 |
| func_801743A8 | 253 | C, 253/253 |
| func_801758D0 | 380 | C, 380/380 |
| func_80174D4C | 399 | C, 399/399 |
| func_801735E8 | 448 | C, 448/448 |
| func_80175EC0 | 378 | **assembly**: the C is the ROM's through cc1; blocked on `tools/fixup_asm.py` (below) |

## func_80175EC0: blocked on the tool, not on the C

`notes/nearmiss/func_80175EC0_376of378_TOOL.c` has the body.  cc1 puts an FP
multiply in the annulled slot of a `beql` (0x801762E4); the ROM has it in
front of the branch with a nop in the slot.  The period assembler emptied
likely slots too -- the guide already lists eleven bc1tl/bc1fl sites in
functions still in assembly -- and pass 0 of `fixup_asm.py` skips likely
branches.  `notes/fixup_asm-likely-hoist.patch` is the proposed change (not
applied; measured in a scratch copy: the function is 378/378 with it, and no
`.raw.s` of the verified build comes out different under the flags it is
built with).  The same body also reads `sp30` unassigned on one path, as the
ROM does; that is for the owner's ruling when the tool lets it land.

## Tools

`sh notes/func_8016A058/objcheck.sh` builds this file's object through the
Makefile's rule and compares its text and rodata with the ROM; it is the
quickest whole-object check and it does see pool constants and jump tables.
For one function at a time, `notes/code_8010E0D0/cc.sh` on the source with
its pragma lines removed and `rcmp.py` on the result.

## What is `__inline` here

* `func_80173CE8`, non-static: at its own address and open-coded in
  `func_80173F6C` (0x14), `func_80174058` (0x3C) and `func_801743A8` (0x14).
  `func_801735E8`, which lies BELOW it in the file's address order but above
  its definition, calls it with a `jal`; cc1 warns "declared inline after
  being called", which is the same fact from the other side. Out of line the member is `la` +
  `0($a1)` twice; in the copy both references are absolute, which is what an
  inlined member reference looks like (the same thing `code_801779C0`'s notes
  record for `func_801779C0`).

## What the functions decided

* `func_80175388`: a constant the ROM keeps in one register across a join is
  an `if` with no else (cse skips the block), not a conditional expression.
* `func_8017541C`: `f32 f = 5.25f; f *= ratio;` and `f = ratio * 5.25f` are
  the same instructions with the two FP registers exchanged; local-alloc ties
  the variable to whichever operand is the variable itself.
* `func_80177888`: an address used at two calls needs no local; cse shares
  it. A local assigned ahead of the block's stores changes which scratch
  register the block's constants get.
