# code_8010E0D0 — complete (24/24), with what it added to the method

`src/code_8010E0D0.c` is run 2's object, vram `[0x8010E0D0, 0x80110518)`. All
24 functions are C and the object owns its `.rodata` run (ROM
`0x10A0..0x1220`). Nothing is left as a near-miss. The per-function reasoning
is in the comments above each function; this file is only the parts another
object can reuse.

## 1. Early return and block order (jump.c:1800)

`gcc-2.7.2.3/jump.c:1800`, "Look for `if (foo) bar; else break;`", swaps
`range1` and `range2` when

    insn = condjump label1;  range1;  jump label2;
    label1:  range2;  jump somewhere unconditionally;  BARRIER
    label2:

A `return` in the middle of a function is exactly that unconditional jump, so
for a function of the shape "guard, short arm, long arm" the block the ROM has
LAST is the one the source wrote FIRST:

| source | cc1 emits |
|---|---|
| `if (c) { long; return 1; } short; return 0;` | short arm first |
| `if (!c) { short; return 0; } long; return 1;` | long arm first, short arm at the bottom (`func_8010E0D8`, `func_8010E174`) |
| `if (c) { long; r = 1; } else { short; r = 0; } return r;` | long arm first too, but `r` is a pseudo: block-local constants take `$v0` and `r` lands in `$v1` (69/80 on `func_8010E174`) |

Measured in all three spellings on `func_8010E174`; `func_8010E0D8` cannot
tell the second from the third (no constants after its last call).

## 2. Non-static `__inline`, and how to spot it

`func_8010E2B4` and `func_8010E2F4` each exist at their own address and
open-coded inside a later function (`func_8010EBE8`; `func_8010E400` and
`func_8010E560`). The tell is the addressing of `&D_801F6440[0]` /
`&D_801F6440[1]`: out of line cse relates the pair and the ROM has `$s0` and
`addiu $a0,$s0,0x74`; in the open-coded copies they are two independent
`lui`/`addiu` pairs. `func_8010E400` and `func_8010E560` (169 words) reached
their final form at the first attempt once the shared prefix was recognised
as a call, apart from the store order they inherit from `func_8010E2F4`
(section 4).

## 3. `0x10($s2)` names the symbol

`func_8010F520` reads the word splat labels `D_801F6138` as `lw $v0,0x10($s2)`
with `$s2 = &D_801F6128[0]` hoisted out of the loop. cse only expresses one
address as a register plus offset when both are `(const (plus (symbol_ref X)
k))` of the same `X`, and cse2 cannot fold it back once the anchor has left the
block. So the word is `D_801F6128[4]`:

| spelling in `func_8010F520` | words |
|---|---|
| `D_801F6128[4]` | 267/267 |
| `struct { s32 stage[4]; s32 unk10; }` member | 267/267 |
| separate `extern s32 D_801F6138` | 270, 2/267 |

and the other three functions that touch it were respelled to agree. That had
a consequence worth knowing: in `func_8010F9C0` the array-element store no
longer sinks below the varying load of `.count`, so its two stores had to be
written in the opposite order (81/92 otherwise). The first spelling of that
function was byte-exact and wrong.

## 4. The harness masks relocation addends

`tools/try_match.sh` compares a relocated word on opcode and registers only.
`func_8010E2F4` scored a full match with its two colour-byte store chains
swapped — six `sb $zero,%lo(sym+k)($at)` differing only in `k` — and so did
both of its open-coded copies; the linked verify reported 123 differing bytes.

`rcmp.py` in this directory compares one function of an unlinked object
against the ROM after resolving every `R_MIPS_HI16`/`LO16`/`26` whose symbol
is a `D_`/`func_`/`jtbl_` name or is listed in the linker scripts, and masks
only what it cannot resolve (the object's own `.rdata`). `cc.sh` is the
compile-and-assemble half, the same commands `try_match.sh` runs. It also
selects the named function out of the object, so a candidate file may contain
the `__inline` function its target open-codes.

    cc.sh cand.c out.o && python rcmp.py out.o func_8010E400

It is still not a link: pool order and jump tables are only checked by
`make verify`.

## 5. Small spellings the ROM decided here

- Range tests the ROM keeps as two compares are two nested `if`s; `a && b`
  folds to one `addiu`/`sltiu` range check (`func_8010E86C`,
  `func_801100B8`).
- `p->byte += k` in one arm and `p->byte = K` in the other: cross-jumping
  merges the two stores, and the QImode load shared between the test and the
  add is what leaves an `andi` after the `lbu`. A `u8` local never has one.
- A conditional expression assigned straight to a member loads the object
  pointer before the first test and stores in every arm (`func_8010F23C`);
  the same logic as if/else statements is 190 words against the ROM's 185.
- A store written at the end of both arms shares its address pseudo with an
  earlier store to the same member; written once after the join it does not
  (`func_8010FC84`, `$s1` and eight bytes of frame).

## Open, and not this object's to settle

- `D_801E753C` is `Fade` here and in `code_8011C7F0.c`, and
  `D_801E7530[0].unk0C/unk0E` in `code_8014A5C0.c`. Both spellings are
  byte-exact in every function of this object that touches it.
- `D_801F613C`, the word after `D_801F6128[4]`: nothing shows which object it
  belongs to; `func_8010F9C0` matches with it as a scalar and as
  `D_801F6128[5]`.
- The two RGBA quads at `0x801F6330` and `0x801F63A8` (`func_8010EB14`) are
  written here and named nowhere else; their records are unknown.
- `Actor` is 0xE4 bytes here (the size `func_8010EEF8` allocates) and in
  `code_801425D0.c`; `code_8011C7F0.c`'s copy stops at 0xE0.
