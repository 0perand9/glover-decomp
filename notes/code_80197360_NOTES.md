# code_80197360 -- state and findings

All 22 functions are C and byte-exact through a linked `make verify` from a
clean split. Nothing is left as a near-miss. The object is the enemy AI's
instruction layer: the loader (`func_80197360` and the three `NMEADD*`
wrappers), the per-frame interpreter (`func_80198C20`, `func_80198A58`,
`func_80198310`, `func_8019787C`, `func_80197794`, `func_801982F0`) and twelve
per-kind enemy routines. The per-function reasoning is in the comment above
each function; this file is the parts another object can reuse.

`notes/code_80197360/` holds the two scripts behind the tool rule below.

## The fixup_asm gap -- closed (pass 2a)

`func_80198310` was 466 of 466 instructions and two words long: two nops
behind the `mfhi` at 0x8019887C, in front of the load of a pooled 0.01.
`tools/fixup_asm.py` pass 2 writes a pool entry as a section switch
(`.rdata` ... `.text`) in front of the load, and GNU as pads a section switch
for the worst instruction that could follow (`s_change_sec` ->
`mips_emit_delays`, binutils 2.46). Under the game objects' assembler
invocation that costs two nops directly behind an `mfhi`/`mflo`, one with an
instruction between, and nothing behind anything else
(`notes/code_80197360/probe_pool_switch.py`). The ROM has four pooled loads
directly behind an `mfhi`/`mflo` and none is padded
(`notes/code_80197360/scan_pool_after_hilo.py`): 0x80115F30 (`func_80115CE4`),
0x80118C04 (`func_80118B70`), 0x801730B8 (`func_80171924`), 0x80198880 (this
one). The other three are in functions still in assembly.

Pass 2a writes such an entry behind its own load. From an empty `build/`,
0 of 168 `.raw.s`, 0 of 168 `.fixed.s` and 0 of 168 C objects differed from
the saved verified build. The rule's comment in the tool and the guide entry
"The pool entry behind an `mfhi`" have the table and the count.

**A measuring trap that cost an hour:** `objdump -d` replaces a run of two or
more zero words by `...`. The first version of the table said "no nops behind
`mfhi`, one with an instruction between" because of it. Use `-z`, or compare
`.text` sizes.

## Rodata

Run 42 (ROM 0xB480..0xB830) is assembler-pooled, first use first, no
alignment, with three cc1 jump tables in it (0x8010A540, 0x8010A5C8,
0x8010A630), each 8-aligned by cc1's own `.align 3`.

* Three function-to-function boundaries fall at 4 mod 8 and were cut in
  `linker_scripts/symbol_addrs.txt` (0x8010A6F4, 0x8010A6FC, 0x8010A7B4) so
  each function's pool migrates whole.
* Two words are the pads of the `.align 3` (0x8010A53C, 0x8010A62C). While the
  table's function was assembly each was a pragma of its own (a pragma'd `.s`
  carries no alignment); they went when `func_8019787C` and `func_80198C20`
  became C. They used to ride on the string and the float in front of them,
  which is what had kept `func_801976F0` out of C.
* 0x8010A82C is `00083C44`, debris between the object's last literal and the
  next object's `$Revision:` pair. It is the one data pragma left besides the
  pair itself.
* "Error: too many instructions\n" was a standalone extern (`D_8010A4E8`) on
  the theory that a literal would be pooled once per function. cc1 merges
  identical strings within a file; the three wrappers write the literal.

## What is `__inline` here, and how it was established

* `func_80197794`, non-static: at its own address, and open-coded in
  `func_80198A58` (with `arg2` 1, so no search loop) and at the end of
  `func_8019787C` (with 0). The copy in `func_80198A58` decided its second
  parameter: an `s16` receives the caller's `s16` counter as it stands, where
  an `s32` parameter is handed the counter sign-extended from a register of its
  own (109/114 LCS). Out of line the two spellings are byte-identical.

## Objects, and how they disagree with other files

* **One enemy type.** `Unk300` here is `{ Actor actor; NmeCfg ai; }`, 0xE4 +
  0x21C. The file used to carry three views (`ObjK`, `NmeCfg`, a padded
  `Unk300`) and an array `NmeCfg D_802994CC[]`, which was member `ai` of
  `D_802993E8[]` declared as a symbol of its own; `&D_802993E8[i].ai` gives the
  same `%lo(D_802993E8 + 0xE4)`. The other files that touch the records
  (`code_80182090.c`, `code_80191120.c`, `code_8019A990.c`, `code_801B7B40.c`)
  each have a partial `Unk300`; offsets agree. `NmeCfg` is a struct of its own
  because the ROM takes its address and keeps it in a register beside the
  enemy's.
* **`Instr`** (0x48, "Instruct"): +0x04 is a union of an `s32` and a `Vec3f`,
  +0x1C of an `s32` and an `f32`; the evidence is at the type. +0x30 and +0x3C
  are floats.
* **`ActCol` is word-aligned.** `unk188 == 1 && unk189 == 0` comes out as one
  masked word compare (`lw 0x188` / `and 0xFFFF0000` / `== 0x01000000`) in
  `func_8019993C` and `func_801990D4`; with byte padding in front it is two
  byte tests (82/88).
* **0x802978F4** is `Vec3f D_802978F4` here and in `code_80180A80.c`, and
  members 0xC..0x14 of the object at 0x802978E8 in `code_8011C7F0.c`. Three
  symbolic stores either way.
* **0x8029F468 and 0x8028FBD8** are declared with reduced copies of
  `code_80165340.c`'s `Unk164` and `Unk5AC` (same names, the members this file
  reads: `unk00`, `unk04`, `unk1F`, `unk104`; `unk1E`, `unk4F0`). Every access
  here is one read per block, so nothing in this object tests the extents.
* **0x802AA708** is `code_801B7B40.c`'s `Quake`; this file reads `unk00` once.
* **`D_8029F100`** (s32) is referenced by this object only.
* **Prototypes this object's code pins:**
  * `func_801B70F8`'s third parameter is `f32` (`mfc1 $a2,$f20` at
    0x80199614, the hoisted 0.0f); `code_801A8E30.c` declares it `s32`.
  * `func_801936CC` is `s32 (Unk300 *, Vec3f *, f32, u32)`: the callee opens
    with `mtc1 $a2`, the caller leaves the flags in `$a3` and compares the
    result with 1. `code_8019A990.c` declares `void (..., s32, s32)`.
  * `func_80193298` returns a value (`== 1` at 0x80197B38); `void` in
    `code_8019A990.c`.
  * `func_80193FC8` is `s32 (Unk300 *, u32 flags)`; it tests `$a1 & 0x40`
    in its first instruction.
  * `func_80197794`'s second parameter is `s16` (above); four files declare
    it `s32`. Their calls pass a `u8` or a constant, which cannot tell.
  * `func_801B10B8` takes an `Actor *` first (called with `&D_8029F978`).
  * `func_8019A2C8` and `func_801992E0` take the `Actor *`, see below.

## Codegen facts measured here that are not in the guide

* **A parameter and a copy of it are two variables, and the ROM shows which
  is which.** In `func_8019A2C8` the parameter never leaves `$a0` (it is
  still there, unreloaded, for a call 60 instructions in) while the body works
  off `$s0`; the call takes an `Actor *`, so the parameter is the Actor and
  `Unk300 *o = (Unk300 *)a` the copy. With one variable the call reloads `$a0`.
  Inside the first extended basic block cse turns every read through the copy
  back into the original, so the split only shows behind the first label
  (`func_801992E0`).
* **Which of two equal pointers is "the copy" says which is used last.**
  `c = &o->ai; in = &c->instr;` is `addiu` + `addu`. cse (`make_regs_eqv`)
  makes the register that lives longer the canonical one and rewrites the pair
  so the other is the copy. In `func_8019787C` that is how a forwarded byte
  store showed up 600 instructions away: with `c`'s last read gone, `in`
  outlived it and the `addiu` moved to `$s3`.
* **Cross-jumping keeps the LAST copy, and a second round needs an old
  label.** Identical tails ending in a jump to one label are merged into the
  last of them in the function (the jump chain is searched newest first). The
  code in front of the merged tails (`li $v1,1` / `beq`) is merged in a second
  round only if the surviving copy starts at a label that existed before the
  pass: a new label is not on the jump chain. So the survivor's position names
  the last instance in the source, and whether the second round happened says
  whether that instance was an else arm (`func_8019787C`, opcode 23).
* **Identical first statements of both arms end up in the test's delay slot.**
  `if (c) { done = 1; ... } else { done = 1; ... }` and `done = 1; if (c) ...`
  are the same instructions (reorg takes the target's first instruction and
  deletes the fall-through's twin), but the first form is one more reference
  to `done`, and with two variables level in global-alloc's priority that is
  what orders them (`func_8019787C`, opcode 20: 640/669 against 669/669, every
  difference a swapped `$s4`/`$s5`).
* **sched1 keeps the entry block's loads in declaration order.** Where a
  function's first instructions are initialisers, their order in the ROM is
  the order of the declarations (`func_8019787C`).
* **A common tail written in every arm, or a goto: the ROM may not tell.**
  `func_80197360`'s five trailing reads appear once, behind the last arm, with
  the error block after them. Written once behind the chain the layout is
  wrong (135/146); written in every arm, and with a `goto` from the last else,
  it is byte-exact both ways. Written out was chosen (the guide's rule for
  switch arms); the comment says so.
* **`a == 1 && x` followed by `a != 1 && y` is not an if/else.** The second
  test re-reads `a` and compares it with the register the first read left,
  which cse knows holds 1 (`func_80198F60`).
* **Fold merges two adjacent byte tests into one word compare only when the
  struct's alignment allows the wider mode** (`ActCol`, above).

## Open, and not this object's to settle

* `func_8019A47C` is not reached from `func_80198C20`'s switch and has no
  caller in C; whoever calls it is still assembly.
* The three address-level questions above (0x802978F4, the extents of
  0x8029F468 and 0x8028FBD8) are other objects' to decide.
* `func_80197360` passes a 0x100-byte local it never writes to `sprintf` as
  the `%s` of its error message. The ROM does (`addiu $a2,$sp,0x10` with no
  store), so it is in the source as the original's bug.
