# `func_801835F4` — 1118/1160 instructions correct, six address-hoist sites short

`src/code_80181A40.c`, `-O2 -G0`, 1160 instructions (0x1220 bytes). The
largest remaining function in the project. Candidate:
`func_801835F4_1118of1160_aligned.c`.

`tools/try_match.sh` reports **47/1160**, which is misleading: the positional
score collapses because the earliest of six ±1-word shifts is at instruction
46, so almost everything after it is compared against the wrong slot. Aligned
with a difflib pass, **1118 of 1160 instructions are byte-correct**. The link
check is clean.

## What it is

The opcode handler for level scenery: 17 `arg0` cases covering camera
tips (0xBB), lights (0x97/0x98), the ambient/fade vectors (1/2/3), fog
(0xA5), camera collision spheres (0xBF), background and land actors
(0x91/0x92/0xBC), actor orientation/scale (0x93/0x94), wind (0x8C), water
(0xA0) and the backdrop (0x99). 15 of the 17 cases are exactly right.

The rodata is confirmed correct against the ROM block: nine strings in
first-use order (`tip`, `Light`, `CamColSph`, `Bkg_Actor`, `Land_Actor`,
`Wind`, `Water`, `Wtr_Actor`, `Backdrop`) followed by the nine-entry float
pool `1.0, 0.2, 100.0, 1.0, 1.0, 1.0, 1.0, 25.0, 1.0` at
`D_80108DEC..D_80108E64`.

## What blocks it: six sites, all one mechanism

At each, cc1 hoists a twice-used address into a pseudo where the ROM
recomputes it. Net +2 words.

| ROM addr | what | ours | ROM |
|---|---|---|---|
| `801836AC`/`801836F4` | `&sp38` in case 0xBE | `addiu $s0,$sp,0x38` + two `addu` | two `addiu $aN,$sp,0x38` |
| `801841C8` | `&sp38` in case 0x93 | same | same |
| `80183A68`/`80183A8C` | `&D_801EFCC0` in case 1 | one pseudo shared by the memcpy and the block copy | two separate `la`s |
| `80183C98`/`80183D20` | `&D_801ED400` in case 0xA5 | memcpy pseudo reused as the `Fog *` | memcpy `la` plus a separate `la $s0` |
| `80183894`/`801838E4`/`80183860` | the `0xFF` constant and early return in 0xBB | constant rematerialised, extra `nop`, `beql` | `0xFF` held in `$s1` across the call, plain `beq` |
| `80183E90` | the `D_80297C20` increment | `addiu $v0,$a1,1` | `addiu $a1,$a1,1` |

Knock-on: sign-extended `arg0` lands in `$s0` instead of `$s2`, which
accounts for most of the residual register renames. Raw `arg0` in `$s3` and
`pp` in `$s1` already match.

The `&sp38` pair is argued to be **unreachable from C**: the first BLK local's
address is the virtual-stack-vars register itself and so never becomes a
pseudo, while every later local's address does. `sp28[8]` has to be the first
BLK local (its `lh 0x28($sp)`…`lh 0x36($sp)` reads pin it), which puts `sp38`
at frame offset 16 where a twice-used address unavoidably gets a pseudo.

## Codegen facts proved, each with its experiment

1. **`-fno-expensive-optimizations` is not this TU's flag.** It does reproduce
   the ROM's repeated `la`s in a micro test, but recompiling the whole TU with
   it changes 416 lines inside *already-matched* functions — `func_80181B4C`
   loses a `la $16,D_8025D578` that the ROM does have at `80181C40`. Flags
   stay `-O2 -G0`.
2. **Two references to the same global in one cse extended basic block are
   always merged into a pseudo.** Bare symbol, `&arr[0]`, sized array,
   `volatile` and a struct field all merge. A conditional branch does not end
   the EBB.
3. **But two references in the two arms of an `if`/`else` are not merged,
   unless a reference before the branch seeds the table.** This was the single
   biggest gain: spelling the 8-byte name read as `&D_80297C10[8]` — the
   spelling the already-matched `func_80188A5C` uses for that same address —
   rather than `D_80297C18` de-seeds the table and gives five independent
   `la`s. Aligned score 999 → 1118.
4. **The first BLK local's address never becomes a pseudo; later ones do.**
   A twice-used address at frame offset 0 is recomputed; at offset 16 it is
   merged.
5. **Frame size pins the counter idiom.** `ch->unk3C = &D_801E76B0[D_80297C20];
   D_80297C20 = D_80297C20 + 1;` costs an 8-byte phantom slot (vars 64 vs 56)
   and emits `lh`. Splitting it into `n = D_80297C20; D_80297C20 = n + 1;
   ch->unk3C = &D_801E76B0[n];` gives vars=56 *and* the ROM's `lhu` plus
   `sll`/`sra`.
6. **`a == 0 && b == 0xE` goes branchless when `b` is a simple local**
   (`simple_operand_p` lets fold turn `TRUTH_ANDIF` into `TRUTH_AND`). Nesting
   the two `if`s restores the ROM's two branches.
7. **The three model-setup sites must be a `static __inline` helper.** The
   `lwc1 $f20/$f22/$f24` loads land *before* `func_80151FD0`, which only
   happens for inlined parameters — a call clobbers address-taken locals, so
   post-call reads cannot hoist. The three separate `1.0f` pool entries
   (`D_80108E50/E5C/E64`) confirm three instantiations.

## Shared-TU changes it would need — one of them needs a decision

* `extern UnkFCF0 *D_801EFCF0;` becomes `Act *` (an actor type); `Act` needs
  `s16 unk20` at 0x20 and `u16 unk24` at 0x24 so the existing
  `D_801EFCF0->unk24` at the other use site still works.
* `Mesh` needs `u16 unk32` at 0x32 — the same field `func_80186420` needs.
* Many new externs and prototypes (two of them 10-argument), listed in the
  agent report.
* No absorbed fragments: `func_801835F4.s` covers all 0x1220 bytes and the
  internal branch targets are `alabel`s inside it, so only the one pragma
  would be deleted.
* **`extern s8 D_801E7530;` would become `extern s8 D_801E7530[];`**, with the
  two existing scalar reads in matched code rewritten to `D_801E7530[0]`.
  See the note below — this is now measured, and it is not the blocker it
  looked like.

## The `D_801E7530` declaration, measured

This came up independently in `func_80186420` and again here, so it was
tested against the whole TU rather than argued about:

**Rewriting `extern s8 D_801E7530;` to `extern s8 D_801E7530[];` and the two
matched-code reads to `D_801E7530[0]` leaves `make verify` byte-for-byte
identical** (sha1 `270be17b…`). So unlike the `func_8014BE1C` precedent in
HANDOFF.md — where the ROM contradicted itself under one declaration and that
settled it — here the ROM does **not** discriminate: both spellings keep every
currently-matched function byte-exact.

That removes the objection, and there is now positive evidence for the array
form from two directions: it is what this function needs for the
`la $a0,D_801E7531; lbu; lb; lb` sequence in case 0x99 *and* the lone
symbolic `lb %lo(D_801E7531)` in case 2, from one spelling; and it is what
`func_80186420` needs to order its `lb` after a struct store. A dense run of
individually-addressed bytes at `0x801E7530`–`0x801E7544`, with `addiu`
taking interior addresses at 7530, 7531, 7534, 7536, 753B, 753C and 7544,
independently suggests one multi-byte object.

It was **not** landed here, because on its own it changes no bytes and neither
function that wants it is byte-exact yet. It is a decision for whoever lands
one of them.
