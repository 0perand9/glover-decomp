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
