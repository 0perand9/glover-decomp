# `func_80186420` — 1027/1033, and 1033/1033 only by a forbidden means

> **Renamed since this was written.** The TU was split at `0x80182090`;
> this function now lives in `src/code_80182090.c` and its asm under
> `asm/nonmatchings/code_80182090/`. Paths below that still say
> `code_80181A40` are historical.

`src/code_80181A40.c`, the level/object script parser. 1033 instructions,
`-O2 -G0`. Third (and last) of the `s32 f(s16 opcode, u8 **stream, Plat *plat)`
opcode handlers in this TU; a flat `if (arg0 == K)` chain over 21 opcodes
(0xB8 0xB3 0xB7 0xB5 0xB6 0xB4 0xB9 0xA8 0x69 0x68 0x9E 0x89 0x8A 0x8B 0x63
0x67 0xC7 0x6E 0x8E 0x5B 0x72), returning 1 when it consumed the opcode and 0
otherwise.

## Files here

| file | what it is |
|---|---|
| `func_80186420_1027of1033.c` | standalone candidate for `tools/try_match.sh` |
| `func_80186420_integration.patch` | the same thing integrated into `src/code_80181A40.c`, including every shared-TU change it needs |
| `func_80186420_1033of1033_INADMISSIBLE.c` | byte-exact, but only via the aliasing trick the contract forbids — kept as documentation of the mechanism, **do not merge** |

## State: everything except one 24-byte cluster is proven correct

With the integration patch applied, a full `make verify` reports

```
1 differing range(s), 24 bytes total (0.0003% of ROM)
[  0] rom 0x08804C-0x088064 (24 B)  vram 0x8018704C
```

So this is *not* an unvalidated standalone score. The whole rest of the
function, and everything the patch touches elsewhere in the TU, links and
matches byte-for-byte. In particular the following are all confirmed by the
linked build, not merely by `try_match`:

* **Rodata ownership works.** The TU owns this function's whole chunk and the
  C now emits it: ten strings (`Buzzer`, `Plat_Cat`, `Plat_Tele`, the TELEPORT
  warning, `Plat_Fan`, `Plat_Magnet`, `Plat_Rest`, `Plat_Crumb`, `Plat_Push`,
  `Plat_Conf`) in first-use order, then `.late_rodata` holding `0.5` (a
  *double* — the source writes `* 0.5`, giving cvt.d.s/mul.d/cvt.s.d), two
  undeduplicated `1.0f`, the 6-entry jump table, and 18 more floats. All land
  at the right addresses with no padding drift.
* **The `switch` is a real `switch`.** Opcode 0x63 dispatches on
  `s8 idx = D_801E7534 - 1;` over cases 0..5; each case stores a start vector
  into `plat->unkB4[0..2]` and calls `func_801496C8(<angle>)`, and cc1's
  cross-jumping merges the tails into the ROM's two shared labels
  (`0x80187034`, `0x8018703C`). Writing the call once after the switch does
  *not* reproduce it; it has to be written in each arm.

## The remaining 24 bytes

ROM, at `0x8018704C`:

```
sw   $s1, D_802900E0          # D_802900E0 = arg2;
lw   $v0, 0x54($s1)           # arg2->unk54
sw   $zero, 0x4($v0)          #   ->unk04.x = 0.0f;
lb   $v1, D_801E7531          # if (D_801E7531 == 0x29)
```

we emit the same four instructions as

```
lw   $v0, 0x54($s1)
lb   $v1, D_801E7531
sw   $s1, D_802900E0
sw   $zero, 0x4($v0)
```

Same multiset, same registers, only the order differs. Source order does not
decide it: the two statements were swapped, split, merged, moved across the
preceding `if`, and read back through the global (`D_802900E0->unk54->...`),
and **every permutation produces the identical schedule**. `volatile` does not
decide it either — cc1 does emit `#.set volatile` around the store, but gcc
2.7's `true_dependence` only forces a dependence when *both* MEMs are
volatile, so the scheduler ignores it.

**The `-da` dumps prove this, they do not merely suggest it.** `.flow`
(pre-scheduling) has the four insns in exactly the ROM's order:

```
insn 2164  (set (mem:SI (symbol_ref "D_802900E0")) (reg/v:SI 75))        <- nil deps
insn 2167  (set (reg:SI 599) (mem/s:SI (plus (reg/v:SI 75) (const_int 84))))
insn 2169  (set (mem/s:SF (plus (reg:SI 599) 4)) (const_double:SF 0))
insn 2172  (set (reg:QI 600) (mem:QI (symbol_ref "D_801E7531")))
```

so generation order is already right and no source rearrangement is needed
or possible. `.sched` (after sched1) has them as `2167, 2174, 2164, 2169` —
our wrong order. sched1 is the whole difference, and insn 2164 carries an
empty dependency list, which is why its priority is the lowest in the block
and it sinks.

Better still, cc1 annotates the aliasing decision itself. The struct
references print as `mem/s` — `MEM_IN_STRUCT_P` set — while the global prints
as plain `mem`:

```
(mem/s:SI (plus (reg/v:SI 75) (const_int 84)))     <- arg2->unk54, mem/s
(mem:SI (symbol_ref:SI ("D_802900E0")))            <- plain mem, no /s
```

That mismatched pair is exactly the one gcc 2.7's `true_dependence` exempts,
so no dependence is recorded and nothing can depend on the store. The fix
therefore has to put `/s` on `D_802900E0`, and nothing else will do.

What does decide it is aliasing. cc1's list scheduler ranks by length of the
dependency path to the end of the block; `sw $s1, D_802900E0` has no
dependents, so it sorts last. The ROM's order requires two memory
dependencies that gcc 2.7 only creates when both MEMs carry
`MEM_IN_STRUCT_P`:

1. `sw D_802900E0` → `lw 0x54($s1)`, which lifts the store to the top;
2. `sw 0x4($v0)` → `lb D_801E7531`, which pins the load to the bottom.

Both were verified by construction. Declaring `D_802900E0` as a one-field
struct *or* a one-element array fixes (1) and takes the score to 1030/1033;
additionally spelling `D_801E7531`/`D_801E7534` as `D_801E7530[1]`/`[4]` fixes
(2) and gives a clean 1033/1033. That combination is
`func_80186420_1033of1033_INADMISSIBLE.c`.

## Why that is not allowed to land

Both halves are the "declare a scalar as an array/struct to flip
`MEM_IN_STRUCT_P`" move the contract rejects, and in both cases the ROM
itself says the plain scalar is right:

* **`D_801E7530` — objection withdrawn, and this half is probably right.**
  An earlier draft of this file claimed the TU's existing
  `extern s8 D_801E7530;` ruled the array form out. That was measured
  afterwards and is **wrong**: rewriting the declaration to
  `extern s8 D_801E7530[];` and the two matched-code reads to
  `D_801E7530[0]` leaves `make verify` byte-for-byte identical
  (sha1 `270be17b…`). Unlike the `func_8014BE1C` precedent, the ROM does not
  discriminate between the two spellings here. `func_801835F4` independently
  needs the same array form for two of its own sites, and the dense run of
  individually-addressed bytes at `0x801E7530`–`0x801E7544` supports one
  multi-byte object. So this half is not the blocker.
* **`D_802900E0`** — the neighbouring `D_802900E4` is read with `lwc1`, i.e.
  it is a float, so `0x802900E0` is not an element of a `Plat *` array; the
  TU already declares `extern s32 D_802900F0;` as a plain scalar and
  `func_80182090` matches with it; and nothing anywhere in the ROM reaches
  into `0x802900xx` through a base register, only through per-symbol
  `%hi`/`%lo` pairs.

## The "nothing else will do" claim, now enumerated rather than asserted

Re-measured this session: **1027/1033 segment-aligned, 1030/1033 LCS** with
`SEGSCORE=1 bash tools/try_match.sh notes/history/nearmiss/func_80186420_1027of1033.c
func_80186420 '-O2 -G0'`, unchanged.

`sched.c:817`'s `true_dependence (mem = the store, x = the load)` returns
non-zero only if `memrefs_conflict_p` fires (it does — a `SYMBOL_REF` against a
`(plus (reg) (const))` falls off the end of `memrefs_conflict_p` and returns 1)
**and neither of two exemption clauses holds.** For dependence (1) the clause
that fires is the second one:

```
! (MEM_IN_STRUCT_P (x) && rtx_addr_varies_p (x) && GET_MODE (x) != QImode
   && ! MEM_IN_STRUCT_P (mem) && ! rtx_addr_varies_p (mem))
```

with `x` = `(mem/s:SI (plus (reg/v 75) 84))` and `mem` =
`(mem:SI (symbol_ref "D_802900E0"))`. There are therefore exactly **five** ways
to break it, and four are closed by the ROM itself:

| clause term | what the source would have to do | status |
|---|---|---|
| `MEM_IN_STRUCT_P (x)` false | spell `arg2->unk54` as a non-member deref, e.g. `*(Rest **)((u8 *)arg2 + 0x54)` | the TU's `Plat` already has `unk54` and 18 byte-exact functions use it; a raw cast here is contradicted by matching code |
| `rtx_addr_varies_p (x)` false | load at a fixed address | the ROM's `lw $v0,0x54($s1)` is register-based |
| `GET_MODE (x) == QImode` | the load is a byte | it is a pointer, `lw` |
| `rtx_addr_varies_p (mem)` true | store through a register | the ROM's `lui $at` / `sw ...%lo(D_802900E0)($at)` is a fixed symbol |
| `MEM_IN_STRUCT_P (mem)` true | declare `D_802900E0` inside an aggregate | **the flagged move** |

So the blocker is not "no spelling was found", it is that the dependence has a
five-term precondition and the ROM pins four of the five terms itself.

**And the aggregate has no independent support.** The neighbours were surveyed
this session (`grep -rn 'D_802900E[048C]\|D_802900F0' asm/ src/`): `D_802900E4`
is read with `lwc1` **and has its address taken** and passed as an argument at
three sites (`0x8016DF74`, `0x8016E048`, `0x8016E144`); `D_802900E8` is
`lw`/`sw`-ed as an integer and *also* has its address taken separately
(`0x801720A8`); `D_802900EC` is a plain `lw`. Four differently-typed objects,
two of which are addressed individually, and **not one reference anywhere in
the ROM reaches any of them through a base register at a non-zero offset** —
which is the only thing that would be positive evidence for one aggregate. A
struct declaration here would be a `MEM_IN_STRUCT_P` flip with nothing behind
it, which is exactly the construct the contract rejects.

**The whole objection therefore rests on `D_802900E0` alone**, and that one
holds: it is the flagged aliasing flip, with no supporting evidence and three
independent facts against it. Since fixing `D_801E7530` alone only reaches
1027/1033 (measured), the function stays a near-miss of the same intractable
class as `func_801857D4` and `func_80142A10`: the C cannot express the
dependence the ROM's schedule was built from.

## Codegen facts proved on the way (all new, all worth keeping)

* **Two uses of the same stack-buffer address in one block are CSE'd into a
  callee-saved register, but only if a pointer holds it.** Opcode 0xB5 reads
  into `sp18` twice; the ROM materialises `&sp18` once into `$s1` and copies
  it to `$a0` at each call (one instruction *longer* than recomputing). Plain
  `func_801D211C(sp18, ...)` at both sites recomputes `addiu $a0,$sp,0x18`
  each time and is 1 word short; a local `s16 *hdr = sp18;` assigned
  immediately before its first use reproduces the ROM exactly. Assigning
  `hdr` earlier in the block gets the two instructions in the wrong order.
* **`&p->arr[i]` cannot produce the ROM's `(base + i*size) + offset`.** The C
  front end rewrites `&x[y]` to `x + y` and fold then reassociates
  `(p + K) + i*s` into `p + (i*s + K)`, emitting `addiu` on the *index* and
  `addu` for the base. Passing the array as a pointer, or making the elements
  a struct and taking `&arr[i].field`, changes nothing. The spelling this TU
  already uses elsewhere —
  `(f32 *)((s16)sp48[0] * 4 + (s32)arg2->unk2C + 0x38)` in `func_801877C0` —
  is the one that works, because written-out integer arithmetic associates
  left to right and keeps the constant outermost. Worth 4 words here.
* **A short-circuit guard followed by an error path puts the error block
  where the source puts it.** Opcode 0x89 is
  `if (tele != NULL || sp18[1] == 0) { ...normal... } else { ...warning... }`,
  not `if (tele == NULL && sp18[1] != 0) { warning; return 1; } normal;`. The
  negated spelling inlines the warning and shifts everything after it by one
  instruction. The `sp18[1]` load is CSE'd into `$a3`, which is also the
  4th argument of the warning's `func_801D2150` — that is how the format's
  second `%d` is supplied.
* **`s16 sp18[8]` explains both `lh` and `lhu` on the same slot.** Uses that
  need the full sign-extended value (`sw` to an `s32`, a `beqz`, a call
  argument) emit `lh`; uses where only the low bits matter (`sb`, `sh`,
  `andi`) emit `lhu`, because `force_to_mode` rewrites the sign-extend to a
  zero-extend. One `s16` array, no `u16` alias and no casts.
* **The frame proves the array length.** `0x40` frame = `0x18` outgoing args
  (`func_801785E0` takes 5) + 16 bytes of locals + 5 saved registers, and the
  -O2 rule rounds a BLK local up to 8, so `s16 sp18[8]` and not `[4]`.

## Shared-TU changes the patch makes (all verified byte-exact)

* `Mesh` gains `u16 unk32` at 0x32; `UnkFCF0` grows out to `Model *unkC8` at
  0xC8 plus `unk23`/`unk28`.
* `Plat` gains `s32 unk18`, `f32 unk1C`, typed pointers at 0x3C–0x54
  (`Crumb`, `Push`, `Conf`, `Fan`, `Tele`, `Cat`, `Rest`), `f32 unk5C[3]`,
  `unk68`, `unk70`, the three `u8` flags at 0x74–0x76, and `unkA3`/`unkA6`.
* New types `Cat Fan Rest Crumb Push Conf Tele Buzzer`, named after the tags
  the allocator is given (`Plat_Cat`, …, and `Buzzer`).
* **`D_80297C10` must be `extern s16` (a scalar), not `u8 []`.** The counter
  access `if (++D_80297C10 == 1)` needs symbolic `%lo` addressing; with the
  array declaration cc1 materialises the address into a register and the
  function drops to 1018/1033. `func_80182090`'s `*(s16 *)D_80297C10 = 0`
  becomes `D_80297C10 = 0`.
* **…and `func_80188A5C` then needs `(u8 *)&D_80297C10 + 8` where it had
  `&D_80297C10[8]`.** The ROM materialises `0x80297C18` twice in that
  function without CSE, so the two references must be structurally different
  expressions. Spelling both `D_80297C18` makes cc1 share one register and
  costs 47 bytes there. This was caught only by the linked `make verify`;
  `try_match` cannot see it.
