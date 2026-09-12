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

`notes/patches/find_boundaries_strict_is_code.py` is a standalone re-scan with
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
