# Carving `main1d` — the derivation

`main1d` was the last large uncarved blob in the ROM: **141,624 bytes of
`.text`, vram `0x8015C924`–`0x8017F25C`**, with no translation unit at all.
Nothing in it could be worked, because a function in an uncarved blob has no
known object, so its rodata ownership, its optimisation level and its
neighbours are all unknown.

It is now **five `c` subsegments** plus four small `asm` subsegments carrying
the seam fill. One of the five is an extension of the existing
`code_8015C350`; four are new.

## The answer

| # | object | end | size | run | fn | lower-seam evidence |
|---|---|---|---|---|---|---|
| 1 | `code_8015C350` | 0x80162BE0 | 0x6890 | 27 | 36 | FILL, the 4-byte SN record at 0x8015C34C (pre-existing) |
| 2 | `code_80162BE0` | 0x80165340 | 0x2760 | 28 | 8 | FILL 12B `00000000 00000400 00009601` |
| 3 | `code_80165340` | 0x801779C0 | 0x12680 | 29 | 35 | FILL 8B, ASCII `"      0 "` |
| 4 | `code_801779C0` | 0x80179810 | 0x1E50 | 30 | 17 | FILL 4B, one **non-zero** word `0x00000300` |
| 5 | `code_80179810` | 0x8017F200 | 0x59F0 | 31 | 23 | FILL 8B `24360000 00000000` — **tool-invisible** |
| — | `code_8017F25C` | — | — | 32 | — | no fill; proved by **optimisation level** |

All five starts are FILL or PAD proofs under `tools/check_boundaries.py`.
There is **no FLUSH bet and no SLOT bet among them**. The sixth row is the
correction to the neighbouring object's head, argued at the end.

`asm` subsegments `main1d1`–`main1d4` carry the four fill blobs, because splat
silently **drops a trailing data symbol at the end of a `c` segment**. splat
disassembles each blob back to the same bytes, so the ROM is unaffected;
`main1d1` comes out as a `dlabel`, the other three as "handwritten
functions", which is the same treatment `pad_801802D8` and `main1c2` already
get.

## Oracle 1 — the rcsid runs partition the text, so the object count is fixed

This is the load-bearing step and it came **before** any fill was looked at.
Every `%hi`/`%lo` pair in `.text` `0x8015C350`–`0x80180400`, parsed from the
**ROM** and matched only within three instructions, maps back to exactly one
rcsid run of `notes/TU_MAP.md`:

| run | pair | ROM | first literal | first ref fn | last ref fn | ref fns |
|---|---|---|---|---|---|---|
| 27 | 0x801071C0 | 0x081C0 | 0x801071E4 | func_8015C350 | func_80162A38 | 16 |
| 28 | 0x801074A0 | 0x084A0 | 0x801074C4 | func_80162BE0 | func_80165230 | 6 |
| 29 | 0x80107710 | 0x08710 | 0x80107734 | func_8016536C | func_80177390 | 24 |
| 30 | 0x80108570 | 0x09570 | 0x80108594 | func_80177A14 | func_80179524 | 11 |
| 31 | 0x80108780 | 0x09780 | 0x801087A4 | func_80179810 | func_8017E49C | 11 |
| 32 | 0x80108960 | 0x09960 | 0x80108984 | func_8017F200 | func_8017F200 | 1 |

Two checks, both clean:

* **no function references two different runs** — zero, out of 113;
* the runs' referencing-function ranges are **strictly monotonic and
  non-overlapping** — run *n*'s last referencing function is below run
  *n+1*'s first, for all five adjacent pairs.

So runs 27–31 partition this text and **the object count is five**, before any
fill is consulted. Each seam is thereby pinned to the window between one run's
last referencing *instruction* and the next run's first:

| seam | window | width | 16-aligned fn starts in it |
|---|---|---|---|
| 27/28 | (0x80162ABC, 0x80162C40] | 0x184 | **0x80162BE0** only |
| 28/29 | (0x801652F8, 0x801653F4] | 0x0FC | **0x80165340** only |
| 29/30 | (0x80177434, 0x80177AA4] | 0x670 | **0x801779C0** only |
| 30/31 | (0x80179750, 0x80179868] | 0x118 | **0x80179810** only |
| 31/32 | (0x8017F1A0, 0x8017F29C] | 0x0FC | **0x8017F200** only |

Exactly one candidate per window, and four of the five carry fill. That is
what makes the fill oracle decisive rather than suggestive — the same shape
`notes/MAIN_CARVE.md` and `notes/MAIN1F_CARVE.md` both report.

**Parse the ROM, not `asm/main1d.s`.** spimdisasm bails to `.word` at each
fill blob and swallows the following function into the blob's label, which is
how `func_80165338` and `func_801779BC` come to exist at all (see below).

## Oracle 2 — the fill, and a boundary the tool cannot see

`tools/find_boundaries.py` proposes exactly **three** starts in this region:
`0x80162BE0`, `0x80165340` and `0x801779C0`. All three are right. The other
two it cannot report, for two different reasons.

### 0x80179810 — the `is_code()` bug, a second instance

The fill is eight bytes, `24360000 00000000`, after `func_80179524`'s
`jr $ra` at `0x80179800` and its delay slot. `0x24360000` decodes as
`addiu $s6, $at, 0` — a perfectly legal instruction — so the tool's
`is_code()` accepts the word, rule 2 concludes the "fill" looks like code, and
the fill is discarded with it. **This is the same bug
`notes/history/BOUNDARY_CANDIDATES.md` already records for `0x8019A990` in `main1f`**,
where the fill was `0000C800 00000000`. The reserved-field patch proposed
there does *not* fix this one either, since `addiu` has no reserved fields.

Four independent facts condemn it as code:

* splat labels the pair `func_80179808` and **there is no `0x03E00008` in
  it** — a compiled function always returns. This is the cheap check
  `MAIN1F_CARVE` recommends, and it fires here on 1 of main1d's 115 labels,
  with no false positives among the real functions.
* it is the target of **no `j`, `jal` or branch anywhere in the ROM** (scanned
  `0x8010C920`–`0x801D4200`), so nothing can reach it;
* **no ROM word anywhere equals `0x80179808`**, so it is not in any function
  pointer table either;
* `$at` is the assembler's own temporary and is never a source operand in
  compiled code, so `addiu $s6,$at,0` is not something cc1 emits.

So the honest generalisation for the tool is not another field check but the
`jr $ra` test plus reachability. Both are cheap and both are decisive here.
**No patch is proposed, and `tools/` is left alone.**

### 0x801779C0 — one non-zero word is a proof; one zero word would not be

The fill is a single word. `func_8017797C`'s `jr $ra` is at `0x801779B4` and
its delay slot is the zero word at `0x801779B8`, so **the delay slot is
already accounted for**; the word at `0x801779BC` is `0x00000300`, above a
spent slot. cc1's nop is always `0x00000000`, so a non-zero word there can
only be linker fill.

This is worth stating because `check_boundaries.py`'s SLOT verdict — "a lone
zero word is `03E00008`'s delay slot, not padding" — is a *bet*, and the
project rule is that **a one-word pad is not a proof**. That rule is about a
one-word *zero* pad. A one-word **non-zero** pad above an already-spent delay
slot is a proof, and the checker agrees, reporting
`FILL, 1 word(s) of non-zero fill after a jr $ra -- proof`. Same reasoning
distinguishes `0x80197360`'s two zero words in `main1f`.

### splat swallows the function above two of the blobs

`func_80165338` (0x34 bytes) and `func_801779BC` (0x34 bytes) are not
functions: each is a fill blob with the **real** function's body appended,
because spimdisasm ended the previous function at its `jr $ra` and started a
new label at the first fill word. Giving each blob its own `asm` subsegment
splits them, and splat then names the real functions `func_80165340` and
`func_801779C0` by itself — no `symbol_addrs.txt` entry is needed, the
segment boundary is sufficient.

## The correction: `code_8017F25C`'s head was 12 mod 16

`notes/TU_MAP.md` condemns three declared object starts as UNALIGNED, and
`0x8017F25C` is one of them (12 mod 16; no object start in this ROM is
unaligned, 16 for 16 across every record-confirmed seam). **It is now
`0x8017F200`**, and `check_boundaries.py` reports two unaligned where it
reported three.

The mechanism is the **optimisation level**, which `HANDOFF.md` names as the
strongest tiebreaker available, and it is *measured for this region* rather
than inferred from a neighbour:

    addu $fp, $sp, $zero  (0x03A0F021, SN cc1's -O0 frame setup)

occurs **12 times** in `[0x8017F200, 0x801802E0)` and **not once** anywhere in
`0x8015C350`–`0x8017F200`. `func_8017F200`'s third instruction pair is
`03A0F021` followed by argument spills to the frame pointer — an `-O0` frame.
The function ending at `0x8017F1F8` restores `$s0`–`$s3` and `$f20`/`$f21`
and has no frame pointer at all — `-O2`. **A different optimisation level
cannot be the same translation unit**, so `func_8017F200` is
`code_8017F25C`'s first function, not run 31's last.

The rcsid partition agrees and was derived independently: run 31's last
referencing instruction is at `0x8017F1A0` (inside `func_8017E49C`) and run
32's first is at `0x8017F29C`, so the seam lies in
`(0x8017F1A0, 0x8017F29C]`, and `0x8017F200` is the only 16-aligned function
start in that window.

**By fill class this seam is only a bet and the checker says so** — it reports
SLOT, because the lone zero word at `0x8017F1FC` is the delay slot of the
`jr $ra` at `0x8017F1F8` rather than padding, so no fill was emitted here at
all. The fill oracle is simply silent; the opt-level argument is what makes
the boundary a proof. Expect that row to keep reading SLOT.

`func_8017F200` moved from `asm/main1d.s` into `src/code_8017F25C.c` as a
hand-written `GLOBAL_ASM` pragma. That file had been complete (0 pragmas); it
now has one, which is a truer statement than a wrong head.

## Optimisation level, measured per object

| object | opt | evidence |
|---|---|---|
| `code_8015C350` … `code_80179810` | **-O2** | not one `0x03A0F021` in 0x8015C350-0x8017F200 |
| `code_8017F25C` | **-O0** | 12 of them in 0x8017F200-0x801802E0 |

The **assembler** stays at `-O1` for all four new TUs, as it does for every
other game TU. This is not cosmetic: at the default `-O2` gas splits a
store-to-global macro so its second half fills the preceding `jr $ra` delay
slot, and the function comes out four bytes short of the ROM's. In `main1f`
that presented as 7587 differing ranges beginning in `.rodata`, nowhere near
the functions involved.

Because the whole region is `-O2`, the splat `-O0` loop mis-split trap does
**not** apply here: checking all 115 labels in `asm/main1d.s`, none begins
`addu $sp,$fp,$zero` and only the one fill blob lacks a `jr $ra`. There are no
epilogue fragments to merge, and no `symbol_addrs.txt` changes were needed for
the whole carve.

## What this carve deliberately does NOT do

**The five rodata runs are not carved as `.rodata` subsegments.** The table
above records each object's run exactly, so adding them is mechanical, but it
is left out on purpose for the reason `MAIN1F_CARVE` gives: ownership only
pays when someone is matching a function that uses pooled literals (the
`func_801877C0` case, 818 → 825 the moment ownership landed). None of the nine
functions matched below references rodata at all.

Whoever needs it should cut each run **at its pair**, not at `pair − 0xC`:
every pair here is 16-aligned, `pair − 0xC` is 4 mod 8, and run 35 is the
standing proof that those twelve bytes can belong to the object below. Expect
the two traps `TU_MAP` documents — splat drops the unreferenced `$Revision:`
pair wherever its own ordering falls, so the `D_<pair>.s` pragma must be
hand-placed at the top of the `.c` *before* the split that generates it.

Note also that run 29 is large (0xE60) and run 31's object contains a
`switch`; per `MAIN_CARVE`, **jump tables are emitted BEFORE the rcsid pair**,
so for any object with a `switch` the run's real head is further back than the
pair by the size of its jump tables. That has not been checked here and
matters the moment rodata is claimed.

## Functions matched so far — 9 of 114

All measured with `tools/try_match.sh` at `-O2 -G0`, `AS_OPT=-O1`, and then
confirmed by a linked `make verify`, which is the evidence that counts.

    code_80165340  func_80165340  11/11    func_80176C3C  13/13
    code_801779C0  func_801779C0  12/12    func_801779F0   9/9
    code_80179810  func_80179EAC   8/8     func_80179ECC  20/20
                   func_80179F1C  16/16    func_8017DBA0  14/14
                   func_8017DBD8  14/14

Coverage 14.95% → 15.00%.

Nothing is matched yet in `code_8015C350`'s new 30 functions or in
`code_80162BE0`.

## The idiom, again: the registry with an embedded sentinel

Six of the nine are two more instances of the **circular doubly-linked
registry with an embedded sentinel** that `MAIN1F_CARVE` identifies as the
shape this part of the game is built from — one keyed on
`D_802903C0`/`D_8029040C`, one on `D_802904D0`/`D_802904D4`. Both use
**prev at +0x00 and next at +0x04**.

The node layout was **not guessed**. `src/code_801B7B40.c`, already matching
over in `main1f`, declares `extern NodeP D_802903C0;` with prev at +0x00, next
at +0x04 and `sizeof` 0x4C, and remarks that it is "a fourth sentinel of the
same node type, this one not adjacent to a count that any function here
touches". This object is the one that touches the count, and the count is at
`0x8029040C` = `0x802903C0 + 0x4C` — exactly one node past the sentinel.
Taking the already-matching declaration as given produced 12/12 and 9/9 first
try. That is the `HANDOFF` rule ("a spelling contradicted by already-matching
code is wrong regardless of score") paying out in the positive direction.

Three codegen facts, each established by exclusion:

1. **The count is a struct MEMBER, and the ROM proves it rather than merely
   permitting it.** `func_801779C0` references the count twice in one basic
   block and the ROM forms `lui`/`addiu` into `$v1`, then uses `0($v1)`
   twice. A bare `extern s32 D_8029040C;` is *excluded*: it gives
   `lw $2,SYM` / `addiu` / `sw $2,SYM`, which is the same **five words** but a
   different five instructions — two `lui`/`%lo` macro pairs instead of one
   address computation. **So the word count cannot discriminate and the
   instruction sequence can.** This reproduces, independently and on a
   different list, the member-vs-scalar rule tabulated in `TU_MAP` under
   `code_8014A5C0`. `func_80179ECC` corroborates it from the other side:
   there `&sentinel` is reached as a single `addiu $v1,$v1,4` off the register
   already holding `&count`, which only happens when the two are one object.

2. **The chained sentinel assignment's DIRECTION is fixed by the ROM.**
   `prev = next = &sentinel` evaluates `next` first, so the store to the next
   field precedes the store to prev — which is the ROM's order in both
   `func_801779F0` (+0x04 before +0x00) and `func_80179EAC` (+0x08 before
   +0x04). Spelling it `next = prev = ...` reverses the two stores.
   `MAIN1F_CARVE` reports the chain as required; this adds which way round.

3. **An unfilled `jr $ra` delay slot can be a macro-length fact, not a
   source-shape fact.** `func_801779F0`'s slot is empty and needs no device:
   its last instruction is the second half of the `sw $zero, D_8029040C`
   macro, whose cc1 length is 2, and MIPS's `define_delay` requires
   `length == 1`, so a two-word absolute store can never be pulled into a
   delay slot. `func_801779C0`'s final store has a register base, is length 1,
   and `reorg` duly fills the slot with it. Worth recording because an
   unfilled slot has previously been read as a source-shape problem when it is
   only a macro-length one.

Two smaller facts:

* `func_8017DBA0`/`func_8017DBD8` take the search key as **s32 while the node
  field is s16**, which is required: an s16 key needs narrowing, and the
  resulting `sll`/`sra` lands in the loop-guard branch's delay slot, which
  stops `reorg` annulling the guard into the ROM's `beql`. Same mechanism as
  `MAIN1F_CARVE`'s third fact, on a different list.
* `func_80176C3C`'s `&&` is the ROM's own shape: the false value is
  materialised in the `beqz` delay slot, which is what short-circuit
  evaluation of a boolean-valued expression produces. Its `0.0f` comparand
  comes from `mtc1 $zero`, not from a pool literal — which is how cc1 spells
  the float constant zero, and is why this object needs no rodata for it.

## Blocked, and by what

**`func_80173CE8` — 4/16, preserved at
`notes/history/nearmiss/func_80173CE8_4of16.c` with its body and full diagnosis.**
The instruction multiset and the length are right. The ROM keeps
`&D_8028FBF4` in `$a1` and dereferences it twice at offset zero, which by the
rule established in fact 1 above means **`D_8028FBF4` is an aggregate member,
not a bare scalar**; this candidate declares it a scalar and emits the
absolute macro at both references.

It is deliberately **not closed**, and that is the interesting part. The ROM
says `D_8028FBF4` is a member; it does not say *of what*. The `la` folds the
field offset into the relocation, so every offset within a containing struct
produces the identical two instructions — the base is unrecoverable from this
function. Inventing an aggregate to obtain the codegen is the forbidden move:
`HANDOFF` rejects declaring a scalar as an array or a one-field struct to flip
gcc 2.7's `MEM_IN_STRUCT_P`, and `func_8014D3AC` is the standing precedent.

What would close it is an **independent pin** of the kind
`src/code_801B7B40.c` supplied for `D_802903C0`: a function anywhere in the
ROM that forms one base register and dereferences it at two *different*
offsets inside the `0x8028FB94`–`0x8028FBF4` cluster. That cluster is dense
and mixed-type (the near-miss file lists all 22 referenced offsets) and
`0x8028FBF4` is its top. Note the complication: `src/code_8015C350.c`
currently declares `extern u8 D_8028FBFB;` — `0x8028FBF4 + 7` — as a bare
scalar, which does **not** settle it (that function reads it once, so member
and scalar are indistinguishable there), but is a hint that the cluster may be
separate named globals rather than one record.

**The `D_801EF48C`/`D_801EF490`/`D_801EF494` cluster** blocks
`func_80179468` (6 words) and `func_80178A48` (4 words), neither attempted.
`func_80179480` shows `D_801EF490` holding a pointer compared against
`&D_801EF494`, so those two are related and the setters' types are not yet
determined. `D_801EF480` is separately odd: it is stored from an **integer**
register (`sw $a0`) by `func_80178A48` but read by `lwc1` at four sites, so it
is not a plain `f32` parameter, and the `lwc1` readings should be re-checked
against the flow-insensitive-tracker artefact `TU_MAP` warns about before any
type is assigned.

## Where to start next

1. **`code_80162BE0`** — 8 functions, 0x2760, the smallest object and nothing
   matched in it yet.
2. **`code_801779C0`**'s remaining 15 — the list idiom is already recovered
   here, so the registry functions around `D_802903C0` should go quickly.
3. **`code_8015C350`**'s new 30 functions — the object already has six matched
   functions and a worked-out type vocabulary in its header.
4. `code_80165340` is the big one, 35 functions and 0x12680, and it is the
   object whose run (29) is large enough that claiming rodata will matter.
