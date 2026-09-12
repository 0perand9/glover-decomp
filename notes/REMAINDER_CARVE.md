# Carving the remainder — and fixing the last two wrong boundaries

Two things happened in this pass and they should be read in that order,
because the first was the priority and the second is the bonus.

1. **The two remaining KNOWN-WRONG boundary declarations are fixed.**
   `tools/check_boundaries.py` reported **2 unaligned** at the start and
   reports **0** now. An unaligned address cannot be an object start, so
   those two declarations had been definitely wrong for several sessions.
2. **The five remaining uncarved CPU blobs are carved**, including the two
   that earlier agents investigated and *declined*. 88 KB of `.text` that had
   no translation unit now has one, in six new objects.

Nothing in here rests on a passing build. Every seam below is named with its
evidence class, and the three that are bets or declinations say so.

---

## Part 1 — the two wrong boundaries

### `code_8014FE88` (8 mod 16) → **`code_80150110`**

Three TUs had been carved over what is really **two** objects. Both of the old
interior seams are gone:

| old | verdict |
|---|---|
| `0x8014F510` | **spurious** — an interior function of run 24's object |
| `0x8014FE88` | **impossible** — 8 mod 16 |

The answer is `code_8014F400` = `[0x8014F400, 0x80150110)` (4 functions) and
`code_80150110` = `[0x80150110, 0x80155B84)` (15 functions).

Three mechanisms, and the first two *exclude* the alternatives rather than
outscoring them:

1. **The rcsid partition**, parsed from the ROM. Run 24's referencing
   instructions are `0x8014F550..0x8014FE4C`, run 25's
   `0x80150A64..0x80155B14`, run 26's `0x80155C3C..0x8015BA60`. No function
   references two runs; the ranges are strictly monotonic and
   non-overlapping. So the 24/25 seam lies in `(0x8014FE4C, 0x80150A64]`.
2. **16-alignment.** That window holds exactly four function starts —
   `0x8014FE88` (8 mod 16), `0x80150110` (0), `0x80150168` (8), `0x8015092C`
   (12). One is admissible.
3. **Reference closure**, which is what puts `func_8014FE88` in the *lower*
   object. `D_8028F780` and `D_8028F814` are referenced by `func_8014F400`,
   `func_8014F510` and `func_8014FE88` and by **nothing at or above
   0x80150110**. Straddle counts over every global referenced in
   `[0x8014F400, 0x80155B90)`:

   | candidate | globals straddling |
   |---|---|
   | `0x8014FE88` | **5** |
   | `0x80150110` | **3** |
   | `0x80150168` | 3 |
   | `0x8015092C` | 3 |

   The three that never go away are `D_8025D578` (the shared error-message
   buffer `TU_MAP` already calls a genuine cross-file global), `D_802846F8`,
   and `D_B02607C0` — a cart-domain hardware address, not an object-owned
   global at all. `0x80150110` is the closure minimum.

**Two oracles are silent here and that is stated in the files**, because a
later reader will reach for them:

* **optimisation level cannot help** — *both* objects are `-O0`. Four
  `addu $fp,$sp,$zero` below the seam (one per function, at `0x8014F408`,
  `0x8014F51C`, `0x8014FD04`, `0x8014FE90`) and fifteen above, also one per
  function. This is the first seam in the project where the opt-level oracle
  was tried and came back empty, and it is worth knowing that it can.
* **fill is silent too** — `func_8014FE88` ends flush and the lone zero word
  at `0x8015010C` is its `jr $ra`'s delay slot, so `check_boundaries.py`
  reports **SLOT** for `code_80150110` and will keep doing so. Same shape as
  `0x8017F200`.

All 19 functions were and remain byte-exact C; nothing became a pragma. The
merge was pure text movement, and the *reason* it was pure text movement is
itself corroboration: `code_8014F400.c` and `code_8014FE88.c` had
character-identical headers, and `code_8014F510.c`'s was theirs plus its own
typedefs. Three files generated from one.

### `code_8015B524` (4 mod 16) → **`code_80155B90`**, which is the `main1c` carve

`code_8015B524` was the *tail* of run 26's object. Its real head is
`0x80155B90` and the 22944 bytes below it were `asm/main1c`. Fixing the
boundary and carving `main1c` were the same piece of work, as the brief said.

**Three independent proofs:**

1. **FILL.** `func_80155AE4`'s `jr $ra` is at `0x80155B78`, its delay slot at
   `0x80155B7C`, and the twelve non-zero bytes `14000000 03000000 0A000000`
   at `0x80155B84` pad that object up to `0x80155B90`. Three words, non-zero,
   above an already-spent delay slot — neither a delay slot nor a one-word
   pad. `check_boundaries.py`: *FILL, 3 word(s) of non-zero fill after a
   jr $ra — proof*.
2. **Optimisation level**, measured for both objects rather than inherited:
   `addu $fp,$sp,$zero` occurs **15 times** in `[0x80150110, 0x80155B90)` and
   **not once** in `[0x80155B90, 0x8015C350)`. `func_80155B90` saves
   `$f20`–`$f25` and `$s0`/`$s1` with no frame pointer, which SN cc1 never
   does at `-O0`.
3. **The rcsid partition** puts the 25/26 seam in
   `(0x80155B14, 0x80155C3C]`, and `0x80155B90` is the only function start in
   that window.

**A fourth thing the old declaration got wrong, found while executing it.**
With `main1c` starting at `0x80155B84`, splat emitted a **sixteen**-byte data
label `D_80155B84` and opened the first function at `0x80155B94`. So
`func_80155B94` — a symbol present in every previous split — was **never a
function start**. `0x80155B90` is `addiu $sp,$sp,-0x48`, an ordinary
prologue whose first word was being swallowed into the record. Giving the
record its own 12-byte `asm` segment splits them and splat names
`func_80155B90` by itself, with no `symbol_addrs.txt` entry.

That is the third time this session that a **declared segment boundary alone**
recovered a function spimdisasm had hidden inside a data blob
(`func_80155B90`, `func_80139C40`, `func_8010E0D0`). It is the cheapest fix
for that class and it needs no hand-declared symbol.

---

## Part 2 — the carves

| object | extent | fns | opt | lower-seam evidence |
|---|---|---|---|---|
| `code_8010E0D0` | 0x8010E0D0–0x80110518 | 24 | -O2 | **LANGUAGE** (392 privileged instructions below, 0 above) |
| `code_80133E60` | 0x80133E60–0x80139C34 | 9 | -O0 | **OPT LEVEL** (9 frames above, 0 below) |
| `code_80139C40` | 0x80139C40–0x80139D70 | 3 | -O2 | **FILL** `.idata$4` + **OPT LEVEL** |
| `code_8013FBC0` | 0x8013FBC0–0x801425C8 | 13 | -O0 | FILL, the 8-byte record at 0x8013FBB8 (pre-existing) |
| `code_80147000` | 0x80147000–0x8014A5C0 | 57 | -O2 | **FILL**, 12-byte record at 0x80146FF4 |
| `code_80155B90` | 0x80155B90–0x8015C34C | 13 | -O2 | **FILL** + **OPT LEVEL** + partition |

Every one of the six was derived from the rcsid partition **first**, parsed
from the ROM and not from `asm/*.s`, and the fill or the opt level only
confirms it. The partition also fixed each object *count* before any seam was
looked at:

| region | runs referenced | objects |
|---|---|---|
| `main` remnant 0x8010C920–0x80110518 | run 2 only (0x8010E1C8..0x801104B0) | 1 C object + the asm below it |
| `main2z` 0x80133900–0x80139D70 | runs 16 (one ref) and 17 (140 refs) | 2 declared + 1 residual |
| `main1b` 0x8013FBB8–0x801425D0 | run 19 only, 26 refs, 0x8013FCAC..0x80142524 | **1** |
| `main2` 0x80146FF4–0x8014A5C0 | run 22 only, 168 refs, 0x80147118..0x8014A2BC | **1** |
| `main1c` 0x80155B84–0x8015C350 | run 26 only, 156 refs | **1** |

`main1b` and `main2` are the clean cases: one run each, no interior seam to
find, both ends already record-proved or already declared. They were the
cheapest 24 KB in the ROM and had simply never been claimed.

### The two DECLINED regions, and what unlocked each

**`main2z` — unlocked by the optimisation level.** `MAIN_CARVE` declined it
because "the two internal seams have NO fill at all" and each was a ~78%
FLUSH bet. The opt-level oracle did not exist then. Measured:

    addu $fp,$sp,$zero  in  [0x80133900, 0x80133E60)   0
                            [0x80133E60, 0x80139C34)   9   <- one per function
                            [0x80139C40, 0x80139D70)   0
                            [0x80139D70, 0x8013FBC0)  26   <- code_80139D70

So the region is `-O2 / -O0 / -O2 / -O0`, and two of `MAIN_CARVE`'s three
open seams fall exactly on an opt-level change. The `-O0` side is the easy
half of the argument; the load-bearing half is that `-O0` is **excluded**
below `0x80133E60`, not merely unobserved: `func_80133900`'s *first*
instruction is `addu $a3,$a0,$zero` with no stack adjustment anywhere, and
`func_80133B90` is three instructions (`lw 0xDC($a0)` / `jr $ra` / move). At
`-O0` this cc1 allocates a frame and spills every parameter to it before use,
so neither shape is reachable.

**The `main` remnant — unlocked by LANGUAGE.** `MAIN_CARVE` named
`0x8010E0D0` and called it a bet. Counting whole-word decodings on each side:

| | `[0x8010C920, 0x8010E0D0)` | `[0x8010E0D0, 0x80110518)` |
|---|---|---|
| COP0 (`mfc0`/`mtc0`/tlb) | 51 | 0 |
| `cache` | 2 | 0 |
| `break` | 1 | 0 |
| `ld` / `sd` | 121 | 0 |
| `$k0`/`$k1` as an operand | 217 | 0 |

392 below, **zero** above. `cc1 -mabi=32` emits none of them: `$k0`/`$k1` are
reserved for the exception handler and are never allocatable, `ld`/`sd` are
not generated for 32-bit scalars, and COP0 moves, `cache` and `break` have no
C spelling. The function immediately below the seam settles it alone — it
ends `ld $t0,0x208($k0)` / `sd $t0,0x110($k0)`, restoring saved registers
through the kernel-reserved base register.

> **Caveat on that scan, because it will be re-run.** Four hits *above* the
> seam are false positives: `0x8010EF40`, `0x8010EF44`, `0x8010F08C`,
> `0x8010F090` are `swc1`/`lwc1` on `$f27`/`$f26`, where the `rt` field holds
> an **FP** register number, not a GPR. Mask COP1 out before counting
> `$k0`/`$k1`.

Language gives a lower bound and the rcsid partition an upper one
(`0x8010E1C8`, run 2's first reference). There is **no function boundary at
all** between `0x8010DFD4` and `0x8010E0D0`, and the only function starts in
`(0x8010E0D0, 0x8010E1C8]` are `0x8010E0D8` (8 mod 16) and `0x8010E174`
(4 mod 16). One admissible address.

---

## The finding that costs something elsewhere: a **stampless** object

`code_80139C40` is `[0x80139C40, 0x80139D70)` — three functions, 304 bytes —
and **it references no rcsid run at all**. Scanned over all 304 bytes, not
one `%hi`/`%lo` pair lands in any of the 50 game runs.

Its boundaries are nevertheless proved **four** ways, and not one of them is a
codegen argument:

1. lower seam **FILL** — twelve non-zero bytes `30C02E69 64617461 24340000`,
   ASCII `.idata$4`, after `func_80139ACC`'s `jr $ra` at `0x80139C2C` and its
   spent delay slot;
2. lower seam **OPT LEVEL** — nine `$fp` frames below, none here;
3. upper seam **PAD** — two zero words at `0x80139D68`/`0x80139D6C` after
   `func_80139D14`'s `jr $ra`; `check_boundaries.py` already called this one
   *PAD, proof*;
4. upper seam **OPT LEVEL** — `code_80139D70` above is `-O0`, 26 frames, the
   first at `0x80139D78`.

`-O2` between two `-O0` objects with a fill proof at each end.

**So the premise "every game object emits a `$Revision:` pair" is FALSE.**
That matters because `TU_MAP` counted "the upper object would emit no pair"
as *the price* of its two-object verdict on `code_8014A5C0`. That verdict was
reversed for a better and unrelated reason (`__inline`), so nothing has to be
reopened — but the completeness premise must not be used again as if it were
established.

A plausible reason this object carries no pair, offered as **explanation and
not as evidence**: `func_80139C40` loads the CRC-32 polynomial `0x04C11DB7`
and a base of `0x80000000`, so it is a RAM checksum utility rather than one of
the game's own source files, and need not include the header that carries the
pair. `MAIN_CARVE` gives the same reason for the SN host-comms layer lower
down, which also emits none.

`MAIN_CARVE` had already found this fill and could not declare it precisely
because "the object it starts owns no run in the table". That is now the
answer rather than the obstacle.

---

## Declined, with the measurement that declines it

**The run 15/16 seam inside what is left of `main2z`** —
`[0x80133900, 0x80133E60)`, six `-O2` functions, 1376 bytes. Not declared, and
**all four oracles are measured silent**:

* run 15 is the 0x3940-byte localised UI string table and **no `%hi`/`%lo`
  anywhere in the ROM references it** — it is reached through a pointer array;
* run 16 holds exactly one literal, `-1.0f` at `0x80105934`, referenced
  exactly once, from `0x80133D9C` inside `func_80133BD0`. So the seam is in
  `(0x80133900, 0x80133D9C]` and the only 16-aligned function starts in it are
  `0x80133B90` and `0x80133BD0` (`0x80133B9C` is 12 mod 16);
* both are **FLUSH** — a ~78% bet each;
* **optimisation level cannot help**: all six functions are `-O2`;
* **reference closure cannot help either, and this was measured rather than
  assumed**: **no global straddles either candidate**, because none of the six
  functions reaches a global through a `%hi`/`%lo` pair at all — they are
  struct accessors on pointer arguments. Zero at `0x80133B90` and zero at
  `0x80133BD0` does not discriminate.

Two FLUSH candidates and nothing to separate them, so nothing is declared.
One *soft* observation for whoever returns, offered as a hint and not as
evidence: `func_80133B90` and `func_80133B9C` are a pair of three-instruction
accessors that both load offset `0xDC` of their pointer argument, so they are
almost certainly the same object as each other — which means the seam is at
one end of the pair, not inside it.

---

## Correction to `TU_MAP`'s stamp table: rows 51–55 are not rodata

`TU_MAP` lists 55 `$Revision:` stamps and gives rows 51–55 the vram addresses
`0x801F5680`–`0x801F5740`, computed as `ROM + 0x800FF000`.

**`0x801F5680` is `main_bss`.** `glover.yaml` declares
`{ start: 0xF6680, type: bss, vram: 0x801F5680, name: main_bss }`, and
`0xF6680` is also where the `assets` bin segment begins — the loaded data ends
there. So the five byte patterns at ROM `0x0F6680`–`0x0F6740` are **inside the
asset blob**, not in any rodata run, and the `ROM + 0x800FF000` arithmetic
that produced their vram column does not apply to that segment.

This was found the hard way, and it is worth recording as a trap rather than a
footnote: scanning `%hi`/`%lo` pairs in the `main` remnant appeared to show
**seven references into "run 51"** from the SN host-comms layer, which would
have been a striking result. They are ordinary BSS accesses —
`lui $at,0x801F` / `sw $zero,0x5680($at)` at `0x8010C9FC`/`0x8010CA00` and
five more like it, plus `lui $k0,0x801F` / `addiu $k0,0x5690` at `0x8010D9CC`.
A stamp-run mapper must therefore **bound the last run of each cluster** or it
will absorb every `.data`/`.bss` address above it. The game's rodata region
ends at the first library rodata, `env.c`'s assert name at `0x8010C480`.

So the real count of game-source rcsid runs is **50**, which is what the rest
of `TU_MAP` already says; only the table rows disagree.

---

## Method notes worth carrying forward

**The `-O0` frame count is a function counter, and it is exact.** The
`-O0` loop-epilogue mis-split is the single most expensive trap in this
repo, and there is now a cheap independent check on every merge:

| object | splat labels | real functions | `addu $fp,$sp,$zero` |
|---|---|---|---|
| `code_8013FBC0` | 40 | 13 | **13** |
| `code_80133E60` | 22 | 9 | **9** |
| `code_80150110` (already carved) | — | 15 | **15** |
| `code_8014F400` (already carved) | — | 4 | **4** |

Every occurrence lies within the first four instructions of a declared
function start and **none** lies inside a fragment. At `-O0`
`frame_pointer_needed` is true for every function, so the count of frame
setups *is* the count of functions — which means a merge list can be checked
for over- and under-merging at once, without trusting the `jal` heuristic.

That matters because the `jal` heuristic **misfires**, and it misfired again
here: `func_801420E0` in `code_8013FBC0` is the target of no `jal` and of no
function pointer anywhere in the ROM, yet `0x801420C8` is a complete epilogue
(`addu $sp,$fp,0` / `lw $ra` / `lw $fp` / `addiu $sp` / `jr $ra` / nop) and
`0x801420E0` is `addiu $sp,$sp,-0x28` with its own frame setup at
`0x801420EC`. `MAIN_CARVE` lists six such addresses in the `main` blob; this
is the seventh.

**`code_8013FBC0` contains a jump table and its rodata must not be cut at the
pair.** `func_80141874` dispatches a switch through `jr $reg` at
`0x80141A70`. Per `MAIN_CARVE`, jump tables are emitted **before** the rcsid
pair, so run 19's real rodata head is further back than `0x80105D60` by the
size of its tables. Cutting at the pair — the convention everywhere else —
would leave the table in `code_80139D70`'s run and make `func_80141874`
unmatchable by construction. `code_80147000` has the same problem (run 22 is
large and the object contains switches) and both file headers say so.

**Rodata was deliberately not claimed for any of the six objects**, for the
reason `MAIN1D_CARVE` and `MAIN1F_CARVE` both give: ownership only pays when
someone is matching a function that uses a pooled literal.

---

## Where to start next

1. **`code_80147000`** (57 functions, `-O2`) is the best matching target in
   the ROM right now. It is the vector / matrix / quaternion maths layer,
   roughly half of it small float leaves whose first instruction is an
   `lwc1`, and **four of its functions already have recovered prototypes in
   already-matching files**: `src/code_80155B90.c` declares
   `func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b)`,
   `func_801499A0(Vec3f *dst, Unk58 *src, f32 *mtx)`,
   `func_80148C3C(Quat *dst, Quat *src)` and
   `func_801488C0(Quat *dst, Quat *a, Quat *b)`. Per `HANDOFF`'s rule, those
   spellings are given, not guessed.
2. **`code_80139C40`** — three functions, 304 bytes, and `func_80139C40` is a
   recognisable CRC-32 over RAM. The smallest whole object in the ROM.
3. **`code_80155B90`** already has five byte-exact functions and a worked-out
   type vocabulary; its eight new pragmas are the same subsystem.
4. **`code_8013FBC0`** has three prototypes given from outside, but it is
   `-O0` with a jump table, so claim the rodata first.
