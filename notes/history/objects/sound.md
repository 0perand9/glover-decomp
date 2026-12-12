# code_801779C0 — complete (17/17), with what it added to the method

`src/code_801779C0.c` is run 30's object, vram `[0x801779C0, 0x80179810)`: the
game's sound-effect layer (positional sounds, the registry of ambient sounds,
the song loader, the cue table). All 17 functions are C and the object owns its
`.rodata` run (ROM `0x9570..0x9780`). Nothing is left as a near-miss. The
per-function reasoning is in the comments above each function; this file is
only the parts another object can reuse.

`score.sh` here is a whole-TU scorer (see its header); `rtlview.py` prints a
`cc1 -da` dump one insn per line for one function.

## 1. An inlined copy sees the callee's parameters two different ways

`integrate.c` marks a parameter that is never assigned `TREE_READONLY`, and
`expand_inline_function` then substitutes the caller's expression for it as it
stands — a MEM is not loaded where the arguments are evaluated but wherever
the body uses it. A parameter that IS assigned gets `copy_to_mode_reg`: a
register, a load at the call site and one more insn.

Out of line the two spellings can be byte-identical, so the open-coded copies
are the only evidence, and they are sensitive:

| `func_80179480` body | out of line | `func_80179524` (two copies) |
|---|---|---|
| `s16 t = arg0 * 20; t = t + (f32)((f32)arg1 * 0.8);` | 41/41 | 166/185 LCS — loop 1 is 55 insns and loop.c hoists the 0.8 to `$f20` (its bar for a life-1 movable is `1 + n_non_fixed_regs`, 61 by mips.h; measured only as "moved at 55, not at 93") |
| `arg0 = arg0 * 20; arg0 = arg0 + (f32)((f32)arg1 * 0.8);` | 41/41 | 173/185 — no hoist, `$f0`/`$f2` swapped in copy 2 |
| `arg0 = arg0 * 20; f = (f32)arg1 * 0.8; arg0 = arg0 + f;` | 41/41 | 185/185 |

The same thing decides WHERE a load sits. `func_80179524` passes
`e->unk0B ? e->unk0B : 0x80` in `func_801793DC`'s argument list: the id (an
`s16` converted to the `s32` parameter, so it is expanded at once) loads ahead
of the test, the volume (a `u8` MEM substituted lazily) after it. Applying the
default in a statement before the call moves the id load below the test.

And it decides register choice: `func_801785E0` scales its volume argument
and stores it. Assigned back to the parameter (`arg2 = (f32)arg2 * 1.8`), the
copy in `func_80178E98` — where the argument is a memory load — keeps both
lives in `$s0`, as the ROM does; with a separate local the second life gets
`$a0` (334/337). Out of line, and in the copy whose argument is a register,
the first life is folded into the incoming register and nothing shows.

## 2. `D.count--` inlined is not `D.count--` written out

`func_801779C0` unlinks a node and decrements a count that is a member of the
list object. Out of line the ROM has `la $v1` and two `0($v1)`. In
`func_80178E98` the same three statements appear open-coded and the count is
two symbolic macros. Written out in place they give the `la` form again
(328/337); as a call to the function, inlined, they give the ROM's (337/337).
So a difference in addressing form between a function and what looks like its
open-coded copy is not evidence against the copy being an inline — try the
call first.

## 3. A local in `$f14`: global-alloc's `expand_preferences`

`func_801783A8` keeps a 0.0f and a scale factor in `$f14`, which no pseudo
gets by default (`find_reg` takes the lowest free register, `$f4` here).
`global.c`'s `expand_preferences` merges the hard-register preferences of two
allocnos when one dies in the insn that sets the other and they do not
conflict. The distance variable `d` is later copied to `$f14` as a call's
second float argument — a preference it cannot use itself, since it lives
across a call — and passes it to the 0.0f copied into it and to
`t = max - d`. That only works if `d` is a local of its own: with the incoming
`arg4` reused as the distance, the zero conflicts with `arg4` (still live in
the other arm) and stays in `$f2` (136/142 LCS).

**Read as an oracle:** a call-clobbered argument register holding a local that
is never passed anywhere names the variable it was computed from or copied
into, and says that variable is what the call receives.

## 4. A branch that skips join code can be reorg, not source

`func_80178760` computes `f = max - f; f = f / max` once, after an if/else
joins. In the ROM one arm appears to bypass the join's `lwc1`/`cvt.s.w` of
`max` and its `sub.s` (`bc1fl` straight to the `div.s`, with the `sub.s` in
the slot). That is `fill_slots_from_thread` stepping over insns that are
redundant on that path — the arm had just computed the same `(f32)max` into
the same register. Writing the two statements inside each arm, which is what
the ROM looks like, folds the other arm's `sqrtf` result into the subtraction
and loses a move (177/186 LCS).

## 5. Float → `u8` is the unsigned conversion

`(u8)f` expands through `fixuns_truncsfsi2` (the compare against 2^31, a
second `trunc.w.s`, `or` with `0x80000000`) and then `andi 0xFF`; `(s32)f`, or
a float passed to an `int` parameter, is one `trunc.w.s`. `func_80178134` has
the first where `func_801783A8` has the second, in otherwise identical code.

## 6. Pool constants are not checked by any harness

`try_match.sh`, `rcmp.py` and `score.sh` all mask the object's own `.rdata`.
`func_80178134` scored FULL with `81.16902097` where the ROM's double is
`0x40544AD13D509D71`; only `make verify` saw the three wrong bytes. The value
is `255.0 / 3.141592654` exactly — the nine-decimal pi the game uses
elsewhere — so when a pooled double has no short decimal form, try it as a
quotient or product of the literals around it before copying 17 digits.

## 7. The run's tail

cc1's part of the run ends at `0x977C`; the four zero bytes up to the next
object's pair came from `func_80179524`'s migrated `.s` until that function
became C, at which point the whole image above moved down by four (703
differing ranges). `FIXUPFLAGS := --pad-rodata16` for the object supplies
them. A `Makefile` change does not rebuild the object by itself: delete
`build/src/<tu>.*` before believing the next verify.

## Open, and not this object's to settle

- `0x8028F914` / `0x8028F95C` / `0x8028F9B4` are members `unk034` / `unk07C` /
  `unk0D4` of a `Scene` at `0x8028F8E0` here (that address is passed to
  `func_8015D020` beside `D_802902D8` and `D_8029F978`). Seven files declare
  `D_8028F914` as a global of its own (`code_8011AB30.c`, `code_80139D70.c`,
  `code_801425D0.c`, `code_8014A5C0.c`, `code_80180A80.c`, `code_80182090.c`,
  `code_80188F90.c`) and three of them `D_8028F95C` as well. Every reference in
  this object is byte-identical under both spellings.
- `0x80290420` / `0x80290424` are one object here (`Song { data, handle }`):
  `func_80177A14` is 408/456 with them as two scalars. `code_8017F25C.c`
  declares `extern void *D_80290424;` and references it once, which cannot
  tell. `func_801326F0` (still assembly, another object) addresses
  `0x80290418` through a register across a call in the same way, so that word
  is probably an aggregate too; this object reads it once and declares it a
  scalar.
- Prototypes other files carry for this object's functions, against what the
  bodies show: `func_80178134` returns the handle and takes `s16` for
  arguments 0, 2 and 3 (declared `void (s32, Vec3 *, s32, s32)` in five
  files); `func_801785E0` takes `(SfxSlot *, s16, s16, Vec3 *, s16)` (declared
  with `s32` for the three numbers in `code_8011AB30.c`, `code_80182090.c` and
  `code_8019A990.c`, and as `(Sub *, s16, s16, s32, s32)` in
  `code_801A8E30.c`).
- The player these functions drive (`func_801C08E4`, `func_801C0B70`,
  `func_801C0C1C`, `func_801C0C70`, `func_801C0CD4`, `func_801C0D40`,
  `func_801C0DAC`, `func_801C0E3C`, `func_801C0EE0`, all in `main1f2`) is
  unnamed. From here: start an effect (id, volume, pan, 0, -1) returning a
  handle; stop (handle, fade); is-playing; set volume; set pan; set a float
  frequency offset; set tempo/pitch; one more per-handle setter; start a song
  (bank, data). `code_8017F25C.c` declares the handle `void *`, this file and
  `code_8011AB30.c` `s32`.
