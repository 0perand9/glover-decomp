# code_801B7B40 -- state and findings

All 35 functions are C and byte-exact through a linked `make verify` from a
clean split.

func_801BA84C (456/456) landed on 2026-11-26 under an owner ruling. It is
byte-exact only with `i += nv;` in the remainder arm of its batch loop, a
store nothing reads; without it the function is 430/456. The ROM shows that
the batch index is assigned a second time inside the loop (loop.c would
otherwise strength-reduce it, and the ROM keeps it a plain counter); it
cannot show which statement did so, because flow deletes the dead store
before code is emitted. The owner's ruling: "i += nv; does seem like it would
be added by a developer". The evidence is in the comment at the function.
Spellings ruled out, each scored against the ROM:

| spelling | score |
|---|---|
| no second assignment to `i` | 430/456, built 454 words |
| remainder block moved out behind the loop (while-style) | 441/456; loses the reduced `nv * 16 - 1` and the shared 0xB1000000 |
| `i += k; nv -= 28;` after the 27-step loop | 455/456; the ROM's 0x1C is an immediate, this adds the register |
| `nv` reused for the triangle count | 404; `nv` stops being a biv |
| `i` reused as the remainder's triangle counter | 407; that loop is in `$a3` in the ROM |
| increments in a for-header or at the loop's foot | 427; the continue block is laid out after the remainder |
| `while (nv != 0)`, do/while, early `return` for the break, explicit `if (nv == 0) break;` | 402..430 |
| a separate `base` variable instead of reusing `i` | 430; same reduction |

func_801B9974 (180/180) landed once `tools/fixup_asm.py` gained pass 0a. Its
near-miss file and the proposed patch are gone; the rule's evidence now lives
in the tool's own comment and in `tools/MATCHING_GUIDE.md`, "The hoisted
multiply".

## The fixup_asm gap -- closed for three sites, open for eleven

When cc1 puts an FP multiply in the delay slot of a `bc1t`/`bc1f` that
directly follows its compare, the period assembler padded the compare and
THEN hoisted the multiply: `c.cond / nop / mul / bc1x / nop`. 14 of 14 sites
in the game's `.text` have the nop.

**Correction.** The first version of this note, and the patch header, said two
of the fourteen were likely branches. It is ELEVEN; the figure came from
reading two dumps instead of classifying all fourteen. Pass 0a therefore
reaches three sites (func_8016536C, func_801B10B8, func_801B9974) and not
twelve. The eleven likely sites (func_80112F80 x4, func_801170DC x4,
func_801A77D8 x2, func_801B1B4C) need the hoist pass to take a multiply out of
an annulled slot, and nine of them a second, pre-hoist mul->mul pad as well;
the guide entry has the ROM at those sites and what a rule would need. None of
that is implemented.

## Rodata

Run 49 is assembler-pooled, first use first, no alignment. Three
function-to-function boundaries fall at 4 mod 8 and were cut in
`linker_scripts/symbol_addrs.txt` (0x8010BE94, 0x8010BEAC, 0x8010BEE4) so that
each function's pool migrates whole; every function was then landed with plain
C literals. The standalone `D_8010BE10` unit is gone: it was func_801B80A4's
`"\xA3"`.

## What is `__inline` here, and how each was established

Non-static, so both copies exist:

* func_801BA5BC, open-coded in func_801BAF8C (written out instead: 48 words
  against 54).
* func_801BB064, open-coded in func_801BB128 (written out: one word long).
* func_801B9894, open-coded at the end of func_801B9974.
* func_801BA030, open-coded three times in func_801BA0E0. Its
  `if (...) return 1; return 0;` is decided by the inlined copies; the
  out-of-line copy matches with `return a <= b;` as well.

## Objects and how they disagree with other files

* **0x802AA918 holds `Tip`s** (hint-givers), not `NodeP`s. `NodeP` (id at
  0x4A) is kept only for the list at 0x802903C0 that func_801B9824 searches.
  src/code_80182090.c walks the same list as `Decal`, with offset 0 named
  `next`; this file's other lists call offset 0 `prev`. Layouts agree.
* **`NodeN.unk0E`/`unk0F` are two bytes.** This file and src/code_8011C7F0.c
  both carried one unverified `s16 unk0E`. No matched code in either read it.
* **`NodeQ` is src/code_80182090.c's `Blur`**, with one unreconciled point:
  that file's Blur is 0x580 bytes with an f32 at 0x578; the list head here is
  0x578 bytes of node followed by an s32 count at 0x578.
* **0x802AA708 is one object** (`Quake`), where src/code_8019A990.c has
  `extern s32 D_802AA708`. That file reads it once, which cannot tell.
* **0x801E7531, 0x801E7542 and 0x801E7586 are members of `Sub`** at
  0x801E7530 (src/code_8011C7F0.c's type; `unk12` and `unk56` are named inside
  its padding). func_801B7C0C reads two of them off one hoisted register.
  src/code_8011C7F0.c still declares the language as `extern s16 D_801E7586`
  and src/code_8019A990.c the level as `extern s8 D_801E7531[]`.
* **The two actors** at 0x802902D8 and 0x8029F978 are declared with
  src/code_801425D0.c's names (`Actor`, `Beh`, `Stats`, `Col`);
  src/code_8011AB30.c calls the same storage `Scene`/`World` with `Mode` and
  `Ctl` at 0xD4/0xD8. Offsets agree.
* **Prototypes this object's call sites pin:**
  * `func_80147000` takes a SIGNED int (func_801B9C44 passes a float through
    a bare `trunc.w.s`); its definition in src/code_80147000.c says `u32`,
    and other files say `s16`.
  * `func_80189E78`'s eighth parameter is signed (an `lh` at 0x801B8D6C);
    src/code_80188F90.c defines it `u16`.
  * `func_801BA644`'s last four parameters are `u8` (read as `lbu` off the
    stack); src/code_80182090.c declares them `s32`. Its call passes
    constants, so its own code cannot tell.
  * `D_8028FAC8` is handed straight to a Vec3 distance function
    (func_801B9974); it is `void *` and `u8 *` elsewhere.

## Codegen facts measured here that are not in the guide

* An s16 local is NOT sign-extended when it is assigned; the `sll`/`sra`
  pair appears at each use that needs it. (func_801BB1DC's counter,
  func_801B889C's colours.)
* `if (x < 0) x = 0;` on an s16 becomes the branchless `x & (~x >> 31)`.
* `!(a == K1 || a == K2)` is rewritten by fold into `a != K1 && a != K2`
  (`sltu`/`and`/`beqz`); `(a == K1 || a == K2) == 0` keeps the
  `sltiu`/`or`/`bnez`.
* Zeroing a counter at its declaration, ahead of an `if`, is not the same as
  zeroing it in the `for`: only the second lets cse fold the entry test.
* loop.c reduces two identical givs of one biv (combined benefit 4, less 2)
  and leaves a single one alone (2 less 2). So whether a scaled index is
  strength-reduced says how many times it is used INSIDE the loop -- and a
  biv that is also stored to non-incrementally in the loop is no biv at all.
  This is the whole of func_801BA84C's residual.
* `for (;;) { if (c) {...} else {...; break;} }` keeps its test at the top
  with a `j` at the foot; `while (c)` is rotated.
