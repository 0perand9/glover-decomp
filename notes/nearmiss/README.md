# Near-miss candidates

Candidate C that is **not** byte-exact and therefore cannot land in `src/`, but
is close enough that throwing it away would cost another session to rebuild.
Two of these were already lost once to a session-limit kill and recovered from a
dead agent's scratchpad under `/tmp`; `/tmp` is not a place to keep them.

Score each with:

    nix-shell shell.nix --run "bash tools/try_match.sh notes/nearmiss/<file> <func> '-O2 -G0'"

| file | function | score | what is left |
|---|---|---|---|
| `func_80142A10_412of415.c` | `func_80142A10` | 412/415 | 3 words: the emission *order* of three pooled-constant loads |
| `func_80144F0C_205of211_rowptr.c` | `func_80144F0C` | 205/211 | 6 words: index-address base register + `sll`/`addu` order |
| `func_80144F0C_205of211_flat.c` | `func_80144F0C` | 205/211 | 6 words: giv scaled by 3 instead of 6 |
| `func_80144F0C_201of211_exactshape.c` | `func_80144F0C` | 201/211 | 10 words, **all of them a pure `$v0`/`$v1` swap** — every instruction is otherwise correct |
| `func_8014ED9C_341of380.c` | `func_8014ED9C` | 341/380 | 1 instruction short: cc1 always fills a `j` delay slot the ROM leaves empty |
| `func_8014C6B0_512of570.c` | `func_8014C6B0` | 512/570 | 3 instructions short: a post-reload cross-jump merge the ROM does not have |
| `func_8014D66C_992of1085.c` | `func_8014D66C` | 992/1085 | 2 instructions short: a pointer reload the ROM gets from `MEM_IN_STRUCT_P`, plus scheduling/regalloc noise |
| `func_8014E9F4_97of206.c` | `func_8014E9F4` | 97/206 | correct length; 2 root-cause defects, one of which needs a declaration that contradicts a matching sibling |

`func_80144F0C_201of211_exactshape.c` is the most informative of the three
`func_80144F0C` candidates even though it does not score highest: its
instruction stream is *identical* to the ROM and only the register names in the
index computation differ, which pins the remaining problem to one local-alloc
tie rather than to source shape.

## func_8014ED9C — 341/380 (was 303/380)

Supersedes `func_8014ED9C_303of380.c`, which had the wrong instruction count.
This one is **one instruction short (379 vs 380)** and roughly 26 of its 38
wrong words are just the resulting shift, so the real remainder is small.

The whole shortfall is one unfilled delay slot in the `p->unk8D & 4` tail:

    8014F320  mul.s $f0,$f22,$f0
    8014F324  j     func_8014F33C
    8014F328  nop            <-- the ROM leaves this empty

cc1 always fills that slot with the `mul.s`, in its own `.set noreorder`
block — confirmed in the raw cc1 `.s`, so this is *not* the `fixup_asm` /
`as -O1` layer. With the shipped shape the tail is otherwise
instruction-for-instruction identical to the ROM. **If someone finds the source
shape that leaves the slot empty this should go straight to ~367.** Fourteen
shapes were tried (f32 vs s32 temp, `+1` inside vs outside the arms, negated
and swapped condition, `0.0f <`, assigning through `p->unk18`, reusing `base`).

Two smaller residuals, both diagnosed:

* **6 words at `8014F208..F21C`**, the `D_8028DA34` decrement. The ROM wants
  two incompatible things at once: bare `%hi/%lo` addressing, which needs a
  non-struct scalar at offset 0 (any `COMPONENT_REF`/`ARRAY_REF` makes cc1
  emit `la`), *and* the load ordered below `sw $zero,0x0($s1)`, which needs a
  struct or array reference under gcc 2.7's `MEM_IN_STRUCT_P` rule. The
  sibling `func_8014AAB8` genuinely has the `la $v1,D_8028DA34` form from
  `D_8028D9C0.count--`, so the ROM really does spell the same variable two
  ways. Shipped with an offset-0 `Counter` struct (6 wrong words); the plain
  scalar is worse at 9. **This is the construct in the candidate least worth
  trusting** — if you prefer `D_8028D9C0.count--` for plausibility the score
  is unchanged at 341.
* **4 words**, `$a0` vs `$a1` in the two `else` arms of the `/2` clamps
  (`F0D4/F0D8`, `F154/F158`). Pure allocation. The symmetric spelling
  `d = -100; x = x - d` gives `bnel`+`li`, which is definitively *not* the
  ROM, so the asymmetric spelling shipped here is the right shape.

What moved it from 303 to 341, all reproducible and all worth keeping:

* `D_8028F958[1]` rather than `extern f32 D_8028F95C` — symbol+offset is not a
  legal MIPS address, so cc1 materialises it once into `$s0` and reads
  `0($s0)` twice, exactly as the ROM. Worth ~277 words on its own.
* `D_802AAFE0.unk06`/`.unk09` through an `Env` struct rather than the scalars
  `D_802AAFE6`/`D_802AAFE9` — the struct refs conflict with the `sh 0x82/0x80`
  stores, which stops sched1 interleaving the two statements. +26.
* `D_8028FB84[1]` rather than `D_8028FB88` — the array ref keeps the load below
  the `swc1 0xC($s1)`. +3.
* Block-scoped `s32 d` in each clamp arm; one function-level `d` is a single
  allocno spanning blocks and lands in `$a0`. +20.
* A temp for the rotated sum (`t = v.x*A + v.z*B;` then `... + t * D_801ED664`);
  the combined expression swaps `$f2`/`$f4`. +7.
* Split conversion `t = (f32)p->unk8F; ang = t / 2.0f;`. +4.

The literal pool comes out byte-identical to ROM `0x801065B4..0x801065F0`:
`1.0f, 360.0f, 400.0f, -40.0f, 400.0f, 10.0f, 256.0(d), 0.25(d), 240.0f,
0.9(d), 0.5(d), 2.0f`. (`1.5707964f` is the `lui`/`ori` integer-register
literal and is correctly *not* pooled.)

Integrating it needs `Slot` widened — `unk24[0x64]` currently swallows
`0x74..0x87`, and it has to become `unk24[0x50]`, `f32 unk74`, `f32 unk78`,
`pad7C[4]`, `s16 unk80/82/84/86` — plus `unk00`/`unk04` as `Slot *`, `unk08` as
`void *`, `unk0C`/`unk10` as `f32`, and `unk8C` as `u8` with new
`u8 unk8D/unk8E/unk8F`. `func_8014E760` was checked standalone at 85/85 under
both the old and the new layout, so the widening is safe. It also wants the six
texture-bank globals as `void *` with `&` at the `func_8014FCF8` call sites;
`func_8014E760` stays 85/85 under that too.

Five internal `j`s, targets `8014EEC0 -> 8014EEEC`, `8014F0B4 -> 8014F0DC`,
`8014F0EC -> 8014F160`, `8014F134 -> 8014F15C`, `8014F324 -> 8014F33C`. No
absorbed `.s` fragments — splat kept all five as `alabel`s inside the one file.

## func_8014C6B0 — 512/570

A HUD sprite blitter:
`void func_8014C6B0(Gfx **dlp, Widget *w, f32 x, f32 y, u16 arg4, s32 arg5, s32 arg6)`.
Emits `SETPRIMDEPTH`, then unless `w->unk08 == D_80289318` a
`switch (w->unk08->unk1A)` over cases 0..3 (CI4 / CI8 / 16b / 32b) building the
TLUT and tile load, then `TEXRECT` + `RDPHALF_1` + `RDPHALF_2`. `arg4` must be
`u16`: that is what makes gcc emit `lhu 0x1A($sp)` rather than `lw 0x18($sp)`.

**567 of 570 instructions, three short**, and that deficit accounts for ~55 of
the wrong words. In the ROM the two arms of the inner `if (dtdy < 0)` in the
t-coordinate block each carry their own `and / subu / andi 0xFFFF` tail —
`8014CF0C..CF1C` and `CF44..CF50` are identical word for word. gcc's
post-reload cross-jumping in `jump2` merges them under every spelling tried.
The *s*-coordinate block twenty instructions earlier **is** merged in the ROM
(`func_8014CEB8`), so cross-jumping was enabled in the original build: the two
blocks are structurally identical in the source yet the ROM merged one and not
the other. cc1's `-dj`/`-dJ` RTL dumps confirm the merge happens after reload
with hard registers already assigned, so no source-level register or
pseudo-numbering change can reach it. Fifteen spellings were tried (duplicated
vs shared tail, `if (v<0) v=0` vs `MAX`/`MIN` macros, `u16 t`, a `(u16)` cast,
`t &= 0xFFFF` split out, `&&`/`else if` flattening, pre-initialised `t`,
separate per-arm variables); all give 567. **Reported as a near-miss rather
than reaching for a no-op construct to defeat the merge.** Same intractable
class as `func_801857D4` and `func_8014B8F8`.

Two allocation residuals on top:

* **10 words at `8014C6B4..C748`**: three GPRs rotated. ROM has `dlp`->`$t9`,
  `xoff`->`$s0`, `arg6`->`$s1`; the candidate has `dlp`->`$s0`, `xoff`->`$s1`,
  `arg6`->`$t9`. Same three registers, different assignment — `dlp` ranks too
  high. Declaration-order permutations, `xoff = yoff = -16`, moving and
  splitting the `-16` initialisers, and a separate `Gfx *dl;` assignment all
  stay at 512.
* **10 words at `8014CD34..CDF4`**: the `4096.0f` literal and `lry` swapped
  between `$f2` and `$f6` (`lrx`->`$f4` is right in both). Splitting the
  multiply/divide/add, putting `4096.0f *` on the left, extra parens and
  reordering the `f32` declarations change nothing.

Everything else matches exactly, including the whole four-case switch (~300
words), the `lrx`/`lry` float math, the `uls`/`ult` mirror tests, the `TEXRECT`
word and the entire s-coordinate block with its cross-jump merge.

`MAX`/`MIN` are `#define`d in the candidate and their inline use is
load-bearing: it produces the ROM's interleaved `andi 0xFFF` / `sll 12`
scheduling in the `TEXRECT` word and the in-place `sra $v0,$v0,7`. Writing them
as separate `if (v < 0) v = 0;` statements costs 13 words.

Integrating it would need `Widget.unk08` as `Src *` (it is `s32` in `src/`) —
the disassembly does `lw $a0,0x8($t4)` then reads `0x0C`/`0x0E` (`lhu`), `0x18`
(`lhu`), `0x1A` (`lh`), `0x1C`/`0x20` (`lw`) off it, which is exactly `Src` —
and `WidgetSub.unk00` as `Src **` at the same time, or the last line of the
already-matching `func_8014B7F0` breaks. Both spellings emit the same `lw`, so
that function keeps matching, but the two edits have to land together.

Ten internal `j`s; nine targets agree. The odd one out is
`8014CF18 -> func_8014CF58`, which is the cross-jump residual above. No
absorbed `.s` fragments — all eight interior labels are `alabel`s inside the
one file.

**`Widget` and `ObjA` are the same 0x38-byte object.** `func_8014C054` passes
its `ObjA *` straight to this function's second parameter, and the field types
this function reads off it (`Src *` at 0x08, `s16` at 0x18/0x1A, `u8` at
0x1F/0x20) are exactly what `func_8014C054`'s `ObjA` now declares. The two
typedefs in `src/code_8014A5C0.c` are two partial views of one struct and
should be unified — `ObjA.unk29` is `WidgetDesc.unk05` of the `unk24` member.
That unification is not what is blocking this function, so it was left alone.

See HANDOFF.md for the full diagnosis of each.

## func_8014D66C — 992/1085

The mode-specific HUD: inventory tints, the boss bar, the numeric readouts and
the fill rectangles. The harness reports **544/1085**, which badly understates
it — the candidate is **1083 instructions against the target's 1085**, so
everything past the deficit is compared against the wrong window. Aligned for
the shift, **992 of 1085 words are identical**. Four whole regions are
byte-exact: 0x8014D66C..0x8014DDF4 (the first 483 instructions),
0x8014DE64..0x8014DF08, 0x8014DFB8..0x8014E374 and 0x8014E5AC..end.

Note the function is 1085 instructions (`nonmatching func_8014D66C, 0x10F4`),
not the ~270 the dispatching brief guessed. One `.s` file, no absorbed
fragments.

The literal pool comes out in the ROM's exact order, which independently
confirms the control-flow reconstruction: the three format strings `"%8d"`,
`"%2d"`, `"%d/%d"` in `.rdata` ahead of the `.ent`, then double `2.0`, double
`2.0` again **undeduplicated**, `210.0f`, `280.0f`, `3.0f`, `64.0f`, `127.0f`,
and `2147483648.0f` (gcc's float-to-unsigned bias, not authored).

All nine internal `j` targets are structurally correct — every one is the ROM's
target shifted by exactly the one 2-instruction deficit.

### What is left, in order of size

* **The entire 2-word deficit is at 0x8014DF5C**, in the boss bar. The ROM
  reloads the *pointer* `D_802997BC` (`lui`/`lw`) before its second `->unk30`
  read; the candidate keeps it in a register. The candidate does reload the
  *field*, so the intervening `D_8028DA40[i].unk18/unk1C` stores are
  invalidating in-struct loads but not the plain non-struct global pointer
  load — gcc 2.7's `MEM_IN_STRUCT_P` rule again. **Flipping it would mean
  declaring `D_802997BC` as an array or struct member purely to change the
  aliasing bit, which is the explicitly forbidden hack, so it was left
  alone.** Reordering the four statements in that block and turning the early
  return into a wrapping `if` are all neutral or worse. Costs 2 words directly
  and about 10 more in consequent scheduling order.
* **~65 words, 0x8014E378..0x8014E5A8** (fill rectangles): scheduling and
  allocation noise. The `lw D_80202240` sits two slots later than the ROM's,
  and inside the cross-jumped tail the ROM reuses one register for both `w0`
  and `w1`, creating an anti-dependence that pins the `andi`/`sll` pair after
  the `w0` store; the candidate gets distinct registers and hoists them. All
  same-opcode/different-register or adjacent reordering.
* **~12 words, 0x8014DDF8..0x8014DE60** (the `"%2d"` strlen append): same
  instruction count, but the ROM evaluates the store's base pointer *before*
  `func_801D20F8` so it lands in `$s0`, where gcc's `preexpand_calls` puts it
  after. Four spellings tried.
* **1 word at 0x8014E6F0**: `$a1` vs `$v0`, register only.

### Source shapes that were each worth a lot — keep these

* The eight inventory tints written out longhand with the constant **stored
  into the fields in both arms**, not via a shared `u8 c`. With a temp,
  `jump.c` if-converts the inner test to a branchless `xori`/`negu`/`ori`.
  **Worth 344 words.**
* `Gfx` emit macros with a **block-local `Gfx *_g`** rather than one
  function-wide `gfx`: a shared pseudo lives across every emit site and
  local-alloc inserts a `move` at each one. Worth ~70 words.
* The skip test spelled **positively**, `if (D_8029F5C8 == 0 || i < 7 || i >= 13)`,
  rather than a negated `continue` guard — fold merges the first two terms
  into the ROM's single bitwise `or` + `bnez` and leaves the third separate.
* `for (i = 0, j = 0; ...)` rather than `j = 0;` ahead of the loop, for the
  ROM's `i`-then-`j` zeroing order.
* Separate locals for the inner-loop x and the bar offset (`d = h + 1`).
  Sharing one temp lengthens its live range into a callee-saved register, and
  `y - (h + 1)` written inline folds to `(y - 1) - h` where the ROM computes
  `h + 1` and then subtracts.
* `abs()` — the gcc builtin, expanding inline to `bltzl`/`negu`. No call and
  no linker alias.

### A latent bug in the original, forced by the frame layout

`s16 sp10[4]`, not `[5]`. gcc rounds the BLK slot up to a multiple of 8, and
only 4 elements or fewer reproduce the ROM's frame (0x68, spills at
0x1C/0x34/0x38). The loop writes `sp10[0..4]`, so **the original overruns this
array by one halfword into frame padding.** That is what the ROM's frame
layout forces, and it is flagged here because it looks like a bug rather than
a recovery error.

### Integration would need

`ObjB` given named fields in place of padding: `pad0C[8]` becomes
`f32 unk0C; f32 unk10;` and `pad16[0xA]` becomes `pad16[2]; s32 unk18;
s32 unk1C;`. Offsets, the 0x74 size and the alignment are unchanged, so the
matching siblings are unaffected. Keep the TU's existing `Src *unk08` /
`Tile *unk24` / `Sprite unk28` types — the standalone candidate uses `void *`
and `pad28[0x44]` only because those types are not in the file, and the
substitution changes neither size nor alignment. **The `func_8014B110`
candidate independently recovered the same `ObjB` fields, which corroborates
them.**

New types the candidate introduces, none conflicting with the TU's: `Meter`
(0x18 — the `D_80284DC0[9]` readout array, of which `D_80284DD4`,
`D_80284DC8`, `D_80284DEC` and `D_80284E08/10/1C` are all members), `Stats`
(0x190, `D_801FAA90[]` indexed by `D_80202218`, with `unk1A[]`/`unkE0[]`
paired), `Boss` (`*D_802997BC`) and `Rgb` (0x08, `D_801F19C0[]`). Also
`D_801F8FF0`/`D_801F8FF4`/`D_801F8BDC`/`D_801F8BE0` are `D_801F8BD0[9].unk0C`
/`.unk10` and `[0].unk0C`/`.unk10` — the same addresses reached through the
array, so the `%lo` relocations resolve identically.

No `sqrtf`, `fmodf` or 64-bit division. The `r`/`g`/`b`
"may be used uninitialized" warnings are the ROM's own `$s4`/`$s5`/`$s6`
save-and-restore, with both halves guarded by the same `unk30 >= 0x14` test.

## func_8014E9F4 — 97/206, and the score badly understates it

Claims a debris slot out of the 40-entry `D_8028DCD0` table, initialises it per
`kind`, calls `func_8014A5C0`, then inserts it into the `D_8028D9C0` list sorted
by the `unk14` halfword.

**The length is correct (206/206 instructions)** and there are only **two
root-cause defects, each exactly one instruction**. They cancel in length, so
the build is shifted +1 from `0x8014EAE0` to `0x8014EC64` and re-aligns after —
which is the whole reason the word score reads 97. Do not read this as "a third
of the function is wrong".

A byte-exact 206/206 build is reachable but only through three devices that are
exactly what the rules forbid, so it was **not** shipped. The devices are
described below precisely enough to reconstruct, and deliberately not committed
as a file, so nobody lifts one into `src/` by accident.

### Defect 1 — the delay slot at 0x8014EAE0. Diagnosed from the period sources, and not a source-shape problem.

The ROM's `kind == 0 || kind == 6` arm is five instructions:

    8014EAE0  sb    $v0, 0x8D($s1)      # $v0 == 5
    8014EAE4  bnez  $a1, .L8014EAF0
    8014EAE8   addiu $v0, $zero, 0x15   # delay slot, always executed
    8014EAEC  addiu $v0, $zero, 0x7     # fall-through only, overwrites
    8014EAF0  sb    $v0, 0x8D($s1)

i.e. reorg stole the branch *target's* first instruction into the delay slot and
redirected past it, which let the arm's trailing `j` die as a fall-through. Any
candidate instead gets six, because `fill_simple_delay_slots` grabs the
preceding `sb` and blocks the eager fill.

This was settled by reading gcc 2.7.2.3's `reorg.c`, `sched.c` and
`config/mips/mips.md` rather than by guessing. `fill_simple_delay_slots`' backward
scan takes `prev_nonnote_insn(branch)` if it clears three resource tests and
`eligible_for_delay`. For `bnez $a1`, `set = {}` and `needed = {a1}`; the
`sb $v0,0x8D($s1)` sets only memory and has length 1, and MIPS's `define_delay`
demands only `dslot == no && length == 1` — stores qualify, since only
`branch,jump,call,xfer,hilo,fcmp,load` carry `dslot=yes`. **That store is
therefore unconditionally eligible and always wins the slot. No permutation of
the arm can change it.**

A survey of all 26 sites of this idiom in the ROM backs that up: in every one of
the 12 inspected, the instruction before the branch is *ineligible* — a two-word
global store (`lui`+`sh`/`swc1`), an insn setting the branch's own compare
register, a `slt`/`andi`/`lb` (loads are `dslot=yes`), or a `CODE_LABEL` /
filled `SEQUENCE` immediately before the branch, which makes `stop_search_p`
abort the scan. The ROM shape was reproduced in a lab file from two consecutive
`?:` whose first join label lands just before the second branch. **So the ROM's
five-instruction form requires an ineligible insn or a label immediately before
the branch — and here the ROM shows a plain, eligible `sb` there.**

Ruled out with measurements, so nobody redoes them:

* **"default then conditional override"** (`mode = 0x15; if (kind == 0) mode = 7;
  p->unk8D = mode;`) is the right *pre-reorg* shape — the `li 0x15` sits
  immediately before the branch, the backward scan picks it, and the result is
  exactly the ROM. But gcc 2.7's `schedule_insns` is a **backward** list
  scheduler and a dangling `li` always sinks to the front of the block: in the
  `-dS` dump it stays in the ready list from T-2 to T-15 because
  `potential_hazard` promotes a store over an `li` at every step. Reorg then
  steals the hoisted `li` for the *outer* `beqz`'s slot, costing an instruction.
  All spellings: 137-139/206.
* WAR/WAW pinning of that `li` keeps the relative order but hoists the whole
  chain: 138/206.
* Ternary, inverted tests, two separate `if`s (gcc threads them into the
  if/else), `switch`, pointer-to-field: 98-99/206.
* **Whole-struct or whole-pointer `volatile` is definitively wrong: 35/206**, so
  it is not a blanket qualifier.

The one lever that reproduces `0x8014EAD8..0x8014EB00` byte for byte is making
*that single store* a volatile MEM: `resource_conflicts_p` returns 1 whenever
either side's `volatil` flag is set, so the whole backward scan is rejected and
the eager fill happens. `volatile u8 unk8D` alone takes the candidate to
**154/206** with that window exact. **A lone volatile byte in the middle of a
debris record is not credible recovered source, so it is not shipped.**

### Defect 2 — the list prologue at 0x8014EC68, and a hard contradiction with a matching sibling

ROM: `lui $s0 / lw $s0,%lo(D_8028D9C0)($s0)` — the bare-symbol macro — **then**
a separate `lui $v0 / addiu $v0` for the sentinel. Four instructions.
Candidate: `la $v0, D_8028D9C0` then `lw $s0, 0($v0)`, reusing `$v0` as the
sentinel. Three.

Cause: `memory_address()` calls `force_reg` on any `CONSTANT_ADDRESS_P` address
"to get a chance to cse them", and every `COMPONENT_REF`/`ARRAY_REF` on a static
object goes through it. Only a top-level scalar `VAR_DECL`'s `DECL_RTL` survives
as `(mem (symbol_ref))`. So the ROM wants `extern Slot *D_8028D9C0;` with
`q = D_8028D9C0;`, not `D_8028D9C0.head.next`. Making just that change: **196/206.**

**But that contradicts the already-matching sibling `func_8014AB20`.** Its ROM at
`0x8014AB44` is:

    8014AB44  lui   $v0, 0x8029
    8014AB48  addiu $v0, $v0, %lo(D_8028D9C0)
    8014AB4C  lw    $s0, 0x0($v0)
    8014AB50  beql  $s0, $v0, ...

— the member form, address materialised once and `$v0` reused as the sentinel,
which is exactly what `D_8028D9C0.head.next` gives and what it is currently
written as. Under the pointer spelling it would be one instruction short; under
the struct spelling `func_8014E9F4` is one instruction short. Both fits are
natural under their own declaration and irreconcilable under a single one. No
context lever flips either form while keeping the other spelling (tested
`while`/`for`/`do`, `&D_8028D9C0` vs `&D_8028D9C0.head`, a flattened `ListB`,
`*(Slot **)&D_8028D9C0`, a one-field struct, and early-return restructuring of
the `if (p->unk00 == NULL)` guard).

**This is the single most important open question about this cluster.** The two
functions both reference the string at `0x8010646C`, which is inside this
object's own rodata run, and one literal means one copy per object — that is the
evidence the yaml cites for putting them in one TU. Yet the ROM spells the same
global two ways. Either the TU boundary is wrong, or one of the two current fits
is coincidentally right rather than right. **Settle that before spending more on
this function**; it is all that stands between the shipped candidate and ~196.

### Defect 3 — the counter at 0x8014ECE4..0x8014ECF4 (7 words)

ROM: `lui / lw %lo(D_8028DA34) / addiu / lui $at / sw %lo(D_8028DA34)` — direct
symbol addressing **and** ordered after both link stores. Those two are mutually
exclusive in gcc 2.7:

* member/array/one-field-struct gives the correct *order* (the memory dependence
  is retained) but `la` + `0(reg)` addressing;
* a standalone `extern s32 D_8028DA34;` gives the correct *addressing* but
  floats above the link stores, because `sched.c`'s `true_`/`anti_`/
  `output_dependence` exempt a fixed-address non-struct MEM from conflicting
  with a varying-address in-struct MEM. This is exactly what the TU header
  comment already warns about. It also flips the whole `$s0`/`$s1` allocation:
  132/206. The statement's position is irrelevant — all five placements give 132.

The only resolution found is the standalone scalar counter **plus** making
`q->unk04 = p;` a non-`MEM_IN_STRUCT_P` store via
`*(Slot **)((u8 *)q + 4) = p;`. That reaches 206/206. Only the *last* link store
matters. `func_8014AB20` again does the identical `p->prev = node;` as a plain
member store and matches, so this is the same contradiction as defect 2.

### Genuine source finding, shipped

`p->unk88 = 1;` comes **before** `p->unk0C = x;`, not between it and
`p->unk10 = y;` — the ROM schedules `li $v0,1` ahead of the
`mtc1 $s0,$f0`/`cvt.s.w` pair. Worth +3 words in every aligned context
(196 -> 199, 154 -> 157).

### Other notes

Six internal `j`s, all verified byte-exact in the full-match build:
`8014EA70 -> 8014ED00`, `8014EAFC -> 8014EC1C`, `8014EB44 -> 8014EBA8`,
`8014EB68 -> 8014EB90`, `8014EBAC -> 8014EC1C`, `8014EC04 -> 8014EC1C`. The
shipped candidate emits the same six, uniformly +4 from `8014EAE4` onward, plus
one spurious `j` at `8014EAE8 -> 8014EAF4` which *is* defect 1.

No field type differs from `src/code_8014A5C0.c`; all are opcode-confirmed.
`"SCREEN DEBRIS"` is a plain literal (this object owns its rodata),
`D_8010646C` stays an extern because the copy is shared with `func_8014AB20`,
and the `i == 39` / `i` reaching 40 latent bug is reproduced verbatim. The
`(ObjB *)p` cast for the `func_8014A5C0` call is cosmetic — embedding `ObjB` in
`Slot` changes no codegen.
