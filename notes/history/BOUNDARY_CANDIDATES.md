# Undeclared object boundaries in the uncarved code

`tools/find_boundaries.py` proposes object starts inside the `main*` blobs that
still have no TU. Run it; it is re-runnable and reads the ROM, so this list is
a snapshot, not the authority.

## Why it works

The period linker padded each object up to a 16-byte boundary and did **not
zero the fill** -- it emitted whatever was in its buffer. That is why pads in
this ROM read as `_imp_??_`, `tor@DU?$`, `?str`, `@QAEAAV1`, `ackfail@stdi`:
fragments of the build host's own linker string table, MSVC-mangled names
among them. Fill exists only at an object's END, so finding fill finds a
boundary.

## The two rules, and why each is load-bearing

Both came from calibrating against the 144 declared object starts in the SDK
library region and the 42 in the game's code, then tightening until the false
positives hit zero.

1. **The fill must be non-empty.** A function ending exactly on a 16-byte
   boundary proves nothing -- that is `check_boundaries.py`'s FLUSH case, a
   ~78% bet. Without this rule, 80 of 228 hits landed *inside* objects that are
   byte-exact single TUs.
2. **The fill must look like fill** -- all zeros, or containing a word that
   cannot be an instruction, or >=75% printable. Without this rule the scan
   mistakes the code after an early-return `jr $ra` for padding, because a
   mid-function return is followed by a block reached from a branch.

## Calibration

| region | declared starts | fired | matched | false positives | precision |
|---|---|---|---|---|---|
| SDK library 0x801C4030-0x801D4200 | 144 | 102 | 97 (67%) | **0** | 100% |
| game code 0x80100000-0x801BB6A0 | 42 | 37 | 7 (17%) | **0** | 100% |

"False positive" means it fired strictly inside a carved `c` object, i.e.
somewhere we already know is one TU. Recall differs between the regions
because the game's objects are larger and fewer of them are declared yet.

**RECALL IS INCOMPLETE AND SILENCE IS NOT EVIDENCE.** An object whose last
function ends flush on a 16-byte boundary emits no fill and cannot be seen
this way -- that is most of the 33% missed in the SDK region. The tool
proposes boundaries; it never rules one out. A boundary it does not report is
simply unknown.

## Why this matters more than its size suggests

Three subsegments hold **562 KB, 56% of the entire 1,005,248 B code budget**,
with no TU at all: `main1f` (235 KB), `main` (185 KB), `main1d` (142 KB).
Nothing in them can be worked until it is carved, and every carve needs a
boundary. These candidates are the queue.


## What the fill proves about the build host

The debris is not random. Collected across the candidates it reads:

    "INK 4.20"      a LINK 4.20 version banner
    "idata$4"       .idata$4 -- a PE/COFF import-table section name
    "D.dll/  "      a DLL filename fragment
    "_imp_??_"      the PE import-thunk prefix, plus MSVC name mangling
    "tor@DU?$"      more MSVC mangling (?$, @DU)
    "tcstok._"      _tcstok, the MSVC CRT TCHAR-macro form of strtok
    "cspbrk._"      strcspn / strpbrk
    "len.__im"      ...len next to __imp_
    "?str" "$bas"   fragments of mangled names

So the tool that laid this fill was a **Windows-hosted linker**, and what
leaked into its output buffer was pieces of its own executable image: its PE
import table, the CRT functions it imports, and its version string. That is
independent corroboration of the oracle -- this content cannot be program
data, cannot be MIPS code, and cannot be anything but uninitialised buffer, so
every place it appears is genuinely the end of an object.

It also dates and places the toolchain, which is worth having on the record
separately from the boundary question.

## Current snapshot

    main  (185424 B, vram 0x8010C920-0x80139D70)  14 candidate(s)
        0x8010D9C0   3 word debris |@.`.........|
        0x80110520   2 word debris |len.__im|
        0x80114740   2 word debris |ength.__|
        0x80117020   2 word debris |cspbrk._|
        0x80118B70   2 word debris |tcstok._|
        0x8011AB30   3 word debris |$5..........|
        0x8011C780   3 word debris |4.R.@. .....|
        0x8012ACC0   2 word debris |INK 4.20|
        0x8012C2B0   2 word debris |.......t|
        0x8012C5E0   2 word debris |.......w|
        0x801326F0   3 word debris |............|
        0x80132940   3 word debris |...wH.......|
        0x80133900   2 word debris |D.dll/  |
        0x80139C40   3 word debris |0..idata$4..|
    
    main1d  (141624 B, vram 0x8015C924-0x8017F25C)  3 candidate(s)
        0x80162BE0   3 word debris |............|
        0x80165340   2 word debris |      0 |
        0x801779C0   1 word debris |....|
    
    main1f  (235112 B, vram 0x8018A9C8-0x801C4030)  20 candidate(s)
        0x8018E380   1 word debris |?str|
        0x8018E660   2 word debris |@QAEAAV1|
        0x80191120   3 word debris |ackfail@stdi|
        0x80197360   1 word zero   |....|
        0x801A6820   3 word debris |  `.L....3.1|
        0x801A8E30   2 word debris | . `.ida|
        0x801AE510   2 word debris |........|
        0x801B6370   3 word debris |............|
        0x801B7B40   3 word debris |ta$5........|
        0x801BB710   3 word debris |..........??|
        0x801BC710   1 word zero   |....|
        0x801BCD20   2 word debris | ..`....|
        0x801BD670   2 word debris |@.(..`..|
        0x801BD690   2 word debris |....@...|
        0x801BDCC0   2 word debris |@.(..`..|
        0x801BDCE0   2 word debris |....@...|
        0x801BDDB0   2 word zero   |........|
        0x801C2200   1 word debris |<.@P|
        0x801C2C10   2 word zero   |........|
        0x801C3710   2 word zero   |........|
    
    main1f0c  (272 B, vram 0x801C61A0-0x801C62B0)  1 candidate(s)
        0x801C6270   3 word zero   |............|
    
    main_after0b2  (192 B, vram 0x801CC010-0x801CC0D0)  2 candidate(s)
        0x801CC030   2 word zero   |........|
        0x801CC050   3 word zero   |............|
    
    main_after2h  (1644 B, vram 0x801D3B60-0x801D41CC)  1 candidate(s)
        0x801D41A0   1 word debris |$bas|
    
    41 undeclared object-boundary candidates.
    Recall is incomplete: an object ending flush emits no fill and is
    invisible here. This proposes boundaries; it never rules one out.


---

# `main1f` is carved — and the tool missed two of its boundaries

`main1f`'s 20 candidates are gone from the snapshot above: the whole
235 KB is now fourteen `c` subsegments plus one `asm` subsegment for the RSP
microcode at the top. The derivation is in `notes/MAIN1F_CARVE.md`. What
belongs *here* is what the carve found out about this tool.

## The bug: `is_code()` only tests the primary opcode

Rule 2 discards a candidate whose fill "looks like code". `is_code()` decides
that from the primary opcode (and, for SPECIAL, the funct field plus a check
that `rd != 0`). It never checks the fields a MIPS instruction requires to be
zero, so a word with a legal opcode and an illegal reserved field reads as
code and the fill is thrown away with it.

Two real boundaries in `main1f` are lost that way, and both were then
confirmed independently by the rcsid-run oracle:

* **`0x8018B310`** — fill is the single word `0x5C8B0200`. Opcode 0x17 is
  BGTZL, which requires `rt == 0`; this has `rt = 11`. **spimdisasm already
  agrees it is not an instruction** — splat emits it as a `.word` carrying its
  own "invalid instruction" comment — so the tool is contradicting the
  disassembler it shares a repo with.
* **`0x8019A990`** — fill is `0000C800 00000000`, i.e. `sll $t9, $zero, 0` and
  a zero. That one *is* a decodable instruction, so no field check saves it;
  what condemns it is that splat labelled the pair `func_8019A988` and **there
  is no `jr $ra` in it**. A compiled function always returns. cc1's nop is
  always `0x00000000` and it has no reason to shift `$zero` into `$t9`.

## The patch, and its measurements

`notes/history/patches/find_boundaries_strict_is_code.py` is a standalone re-scan with
the reserved-field checks added to `is_code()` — REGIMM `rt` restricted to the
eight legal values, `rt == 0` required for blez/bgtz/blezl/bgtzl, `rs == 0` for
`lui`, `sa == 0` on the SPECIAL forms that require it, `rs == 0` on the
shift-by-constant forms, and the COP1 `rs` field restricted to the real
sub-opcodes. It takes a vram range on the command line and prints the same
lines the tool does.

Calibrated exactly as the tool was — a hit strictly inside a carved `c` object
is a false positive, since a carved `c` segment is known to be one TU:

| | false positives | SDK 0x801C4030-0x801D4200 | game 0x80100000-0x801BB6A0 |
|---|---|---|---|
| `tools/find_boundaries.py` | **0** | fired 102, matched 96 of 142 (68%) | fired 37, matched 17 of 39 (44%) |
| with the strict validator | **0** | fired 102, matched 96 of 142 (68%) | fired 36, matched 18 of 39 (46%) |

So it is a strict improvement: precision is unchanged at 100%, recall rises,
and it fires *fewer* times — it adds two real boundaries in the game region and
drops four hits that fall inside RSP microcode data blobs
(`0x801BD670`, `0x801BD690`, `0x801BDCC0`, `0x801BDCE0`, which come in two
pairs 0x20 apart carrying identical debris, the signature of a data table
rather than of two object seams).

**Caveat, stated because it matters:** the game-region recall numbers include
this session's own fourteen `main1f` declarations, so that part of the
measurement is not independent of the carve it came from. The independent
results are the zero false positives and the unchanged SDK-region recall.

Not applied: `tools/` is off limits to this agent. Dry-run clean, both scanners
run over the whole ROM, no exceptions raised.

## A second check that costs nothing: fill has no `jr $ra`

Whatever happens to `is_code()`, the cheapest way to tell "splat called this a
function" from "this really is a function" is to ask whether the label's body
contains `0x03E00008` anywhere. Over `main1f`'s 437 labels the test names
exactly the object seams and the microcode, with no false positives among the
real CPU functions. Five fill blobs in `main1f` had been labelled `func_*` by
splat and every one of them fails it: `func_8019A988`, `func_801A8E28`,
`func_801AE508`, `func_801BB704`, and (as a `dlabel`) `D_8018B30C`.

## And a warning the other way

`0x801BC710` upward is **RSP vector code**, not CPU code. `03E00008` occurs in
RSP data and microcode by coincidence, so every candidate the tool reports
inside `main1f2` should be treated as unproven until someone establishes that
the surrounding words are CPU instructions at all. Nine of the remaining
candidates in the current snapshot are in that region.


---

# `main1d` is carved — and the tool missed two of its five boundaries

`main1d`'s three candidates above (`0x80162BE0`, `0x80165340`, `0x801779C0`)
are gone from the snapshot: the whole 141 KB is now five `c` subsegments plus
four `asm` subsegments for the seam fill. The derivation is in
`notes/MAIN1D_CARVE.md`. All three of the tool's proposals were **right**;
what belongs here is the two it could not propose, and one correction to how
its verdicts should be read.

## `0x80179810` — the `is_code()` bug again, and the field patch does NOT fix it

The fill is eight bytes, `24360000 00000000`, after `func_80179524`'s `jr $ra`
at `0x80179800` and its delay slot. `0x24360000` is `addiu $s6, $at, 0`: a
fully legal instruction with **no reserved fields**. So `is_code()` accepts
it, rule 2 concludes the fill "looks like code", and the boundary is never
proposed.

This is the same failure as `0x8019A990` in `main1f` (`0000C800 00000000`),
and it matters because **the reserved-field patch proposed above does not
catch either of them.** `addiu` and `sll` are both well-formed. Tightening
`is_code()` field-by-field is therefore not the fix for this class; the two
checks that *do* separate fill from code here cost nothing and are already
recommended elsewhere in this file:

* **no `jr $ra` in the blob.** A compiled function always returns. Over
  `main1d`'s 115 labels this fires on exactly one — the fill blob — with no
  false positives among the 113 real functions.
* **unreachability.** `0x80179808` is the target of no `j`, `jal` or branch
  anywhere in `0x8010C920`–`0x801D4200`, and **no ROM word anywhere equals
  its address**, so it is in no function-pointer table either. Nothing can
  reach it.

A third, weaker signal: `$at` is the assembler's own temporary and is never a
source operand in compiled code, so `addiu $s6,$at,0` is not something cc1
emits at all.

**No patch is proposed and `tools/` is untouched.** The measurement offered is
only the negative one: the existing strict-validator patch in
`notes/patches/` would still miss this boundary, so anyone adopting it should
not expect recall here to improve.

## `0x8017F200` — invisible to this oracle in principle, not by a bug

The fifth seam emits **no fill at all**: the function below ends flush on the
16-byte line. `check_boundaries.py` reports SLOT for it, correctly — the lone
zero word above it is a `jr $ra` delay slot. So both fill oracles are
genuinely silent, and the boundary is proved by the **optimisation level**
instead (`addu $fp,$sp,$zero` occurs 12 times above it and not once below).
This is the case the calibration table's "recall is incomplete" warning is
about, and it is worth having one worked example on the record: the boundary
was found by the rcsid-run partition, and confirmed by a mechanism the fill
scan has no access to.

It also resolves one of the three UNALIGNED starts in
`notes/TU_MAP.md`: `code_8017F25C`'s head was 12 mod 16 and is now
`0x8017F200`. `check_boundaries.py` reports **2 unaligned** where it reported
3.

## One clarification on reading the verdicts

`0x801779C0`'s fill is a **single** word. The project rule that "a one-word
pad is not a proof" is about a one-word **zero** pad, which is really a delay
slot — that is the SLOT verdict, and it is a bet. Here `func_8017797C`'s
delay slot is the zero word at `0x801779B8`, already spent, and the word at
`0x801779BC` is `0x00000300`, **non-zero**. cc1's nop is always
`0x00000000`, so a non-zero word above a spent delay slot can only be linker
fill. The checker agrees and prints
`FILL, 1 word(s) of non-zero fill after a jr $ra -- proof`. So: one zero word
is a bet, one non-zero word is a proof, and the two must not be conflated.

## splat swallows the function above a fill blob

Two of `main1d`'s blobs had the **real** function's body appended to them by
spimdisasm, because it ended the previous function at its `jr $ra` and opened
a new label on the first fill word: `func_80165338` and `func_801779BC`, both
0x34 bytes where the fill is 8 and 4. Giving each blob its own `asm`
subsegment splits them and splat then names `func_80165340` and
`func_801779C0` by itself — **no `symbol_addrs.txt` entry is needed**, the
segment boundary is sufficient. (`main1f` needed hand-declared symbols for the
equivalent case only because the blob there was left inside a larger segment.)
This is another reason to parse the ROM rather than `asm/*.s` when mapping
`%hi`/`%lo` to runs: two whole functions are hidden inside data labels.

## What the fill scan structurally cannot see (measured, not conjectured)

Two real boundaries are invisible to `find_boundaries.py` and will stay so:
`0x8019A990` in main1f and `0x80179810` in main1d. **Tightening `is_code()`
further is NOT the fix, and this is a negative measurement rather than a
guess:** their fill words are `addiu $s6,$at,0` and `sll $t9,$zero,0`, which
are perfectly well-formed instructions. No field-by-field validator can reject
them, because there is nothing wrong with them as encodings.

So the reserved-field patch that recovered `0x8018B310` does not generalise to
this class. Both things are true and it is worth keeping them apart: that
patch was worth applying — it recovered one real boundary with zero false
positives, measured — and it does nothing for these two.

What identifies this class instead is **unreachability**: no `j`, `jal` or
branch anywhere targets the address, and no word in the ROM equals it, so the
"code" after the `jr $ra` cannot be entered. That is a different test from
"is this a legal instruction", and implementing it would mean a reachability
pass rather than a validator tweak. Not built; recorded so nobody reaches for
`is_code()` again.

### One verdict distinction now worth stating explicitly

`check_boundaries.py` already separates these correctly, but the reasoning was
not written down:

* **one ZERO word** above a branch or jump is that branch's delay slot, so a
  SLOT *bet* — cc1's nop is always `0x00000000`, so a zero word there is
  exactly what a filled slot looks like;
* **one NON-ZERO word** above an already-spent delay slot is a *proof*, since
  cc1 would have emitted a nop and did not. `0x801779C0` is the worked case,
  where the single fill word is `0x00000300`.




---

# The game region is EXHAUSTED — every remaining candidate is library or RSP

After the carves in `notes/REMAINDER_CARVE.md`, `tools/find_boundaries.py`
proposes **nine** candidates ROM-wide and **not one of them is in game code**:

    main1f2        (RSP vector microcode -- NOT decompilation work)
        0x801BCD20  0x801BDDB0  0x801C2200  0x801C2C10  0x801C3710
    main1f0c       0x801C6270
    main_after0b2  0x801CC030  0x801CC050
    main_after2h   0x801D41A0

`main`, `main1b`, `main1c`, `main1d`, `main1f`, `main2`, `main2z` and the
`code_*` segments are all clean. The 14 candidates the `main` snapshot above
lists are all resolved: twelve became declared object starts, `0x8010D9C0` is
the COP0 false positive `MAIN_CARVE` diagnoses, and **`0x80139C40` is now
declared** (`src/code_80139C40.c`).

`main1f2`'s five should still be treated as unproven for the reason already
recorded above: `03E00008` occurs in RSP data by coincidence, so the `jr $ra`
test is not valid there.

## `0x80139C40` — the tool was right and the blocker was elsewhere

`MAIN_CARVE` reported this one as "real fill and 16-aligned, but it sits above
run 17's last reference and below `code_80139D70`, so the object it starts
owns no run in the table. … Not resolved; not declared."

It is declared now, and the fill was never the problem. The object is
`[0x80139C40, 0x80139D70)`, three functions, and it genuinely **owns no run**
— it references no rodata at all. What made that acceptable is a second
mechanism at each end: it is `-O2` and **both** neighbours are `-O0`
(nine `addu $fp,$sp,$zero` below it, twenty-six above), so the opt-level
oracle proves both seams independently of the fill. Four proofs on three
functions.

The general point for this file: **when the fill oracle fires and the
reference oracle is silent, that is not a reason to doubt the fill.** It can
be a reason to go looking for a third oracle, and the cheapest one is the
optimisation level.

## Two more instances of splat swallowing the function above a blob

`notes/MAIN1D_CARVE.md` records that spimdisasm ends the previous function at
its `jr $ra` and opens a new label on the first fill word, appending the real
function's body to the blob. Two more, both fixed the same way — by giving the
blob its own `asm` subsegment, with **no `symbol_addrs.txt` entry needed**:

* **`D_80155B84`** (`main1c`'s record). The record is 12 bytes but splat
  emitted a **sixteen**-byte label and opened the first function at
  `0x80155B94`. So `func_80155B94`, a symbol present in every previous split,
  was never a function start; `0x80155B90` is `addiu $sp,$sp,-0x48`.
* **`func_80139C34`** (the `.idata$4` fill). Twelve bytes of fill with the
  real `func_80139C40` appended. The blob contains no `03E00008`, and the
  `jr $ra` test fires on it exactly as this file predicts.

And one case that is the same *shape* but not a blob: **`func_8010E0D0`** and
**`func_8010E558`** are each `jr $ra` + nop, eight-byte empty stubs that are
the target of no `jal`, so spimdisasm folded their two words into the end of
the function above and never labelled them at all. Declaring a segment at
`0x8010E0D0` recovered the first; splat then emitted **both** as
`void f(void) {}` in C by itself.

So: **a declared segment boundary alone recovers a hidden function**, three
times in one pass, and it is strictly cheaper than a hand-declared symbol.
Reach for it before `symbol_addrs.txt`.

## The two structurally invisible boundaries — a third and fourth instance

This file already records that `0x8019A990` and `0x80179810` are invisible to
the fill scan because their fill words (`sll $t9,$zero,0`, `addiu $s6,$at,0`)
are well-formed instructions, and that tightening `is_code()` is **not** the
fix. Two of this pass's seams are invisible for a different and more basic
reason, and they belong on the same list:

* **`0x80150110`** — no fill at all. `func_8014FE88` ends flush and the lone
  zero word at `0x8015010C` is its `jr $ra`'s delay slot.
  `check_boundaries.py` correctly reports SLOT.
* **`0x80133E60`** and **`0x8010E0D0`** — no fill at all, FLUSH.
  `func_80133E24`'s `jr $ra` is at `0x80133E58` with its slot at `0x80133E5C`
  and no padding; same shape at `0x8010E0D0`.

None of these is a tool bug and none of them is fixable in `is_code()`. They
are the "recall is incomplete" case this file warns about, and what settled
them was, respectively, reference closure, optimisation level, and language.
**The fill scan's job is to propose; three of this pass's six new objects were
proved by mechanisms it has no access to.**

No patch is proposed and `tools/` is untouched.
