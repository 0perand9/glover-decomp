# func_8016A058 -- 7,731 instructions, the largest function in the ROM

0x8016A058..0x80171920, in src/code_80165340.c (GLOBAL_ASM at line 37).
Frame 0x120. Saves $s0-$s7 and $f20-$f29 -- every callee-saved register the
ABI has, which is the first sign of how much is live at once.

## Shape

    head (519 insns)          prologue .. dispatch at 0x8016A86C
    switch (D_802903AC->unk04)   44 slots, jtbl_80107BA8, 39 distinct bodies
    tail (297 insns)          0x80171480, shared default + epilogue

A second, small switch is nested inside case 33's body:
`switch (D_802901E4 + 1)`, 16 slots at jtbl_80107F50, but only three
distinct bodies (.L8016DE18 / .L8016DE50 / .L8016DE88), dispatching at
0x8016DE10.

## Open question: jtbl_80107BA8 is one slot short

The bound is `sltiu $v0,$v1,0x2D` -- 45 cases, indices 0..44 -- but splat
emits 44 words (0x80107BA8..0x80107C54) and starts D_80107C58 immediately
after. Either the table is 45 words and D_80107C58's first word belongs to
it, or case 44 is unreachable. Settle before assembling: getting it wrong
moves every rodata symbol after it.

## Section map

case(s)               start     end       insns
3                     8016A874  8016ACBC    274  
0                     8016ACBC  8016AF64    170  
21                    8016AF64  8016AFB8     21  
1,29                  8016AFB8  8016B5AC    381  
28                    8016B5AC  8016B5CC      8  
8                     8016B5CC  8016B634     26  
9                     8016B634  8016B8FC    178  
6,16                  8016B8FC  8016B9D4     54  
5                     8016B9D4  8016BAD0     63  
11                    8016BAD0  8016BD34    153  
4                     8016BD34  8016BE90     87  
7                     8016BE90  8016BF6C     55  
14                    8016BF6C  8016C3EC    288  
18                    8016C3EC  8016C46C     32  
19                    8016C46C  8016C508     39  
2                     8016C508  8016C8C0    238  
20                    8016C8C0  8016CED0    388  
22                    8016CED0  8016D054     97  
23                    8016D054  8016D0EC     38  
24                    8016D0EC  8016D224     78  
26                    8016D224  8016D318     61  
25                    8016D318  8016D420     66  
17                    8016D420  8016D444      9  
27                    8016D444  8016D604    112  
30                    8016D604  8016D8C4    176  
31                    8016D8C4  8016DD44    288  
32                    8016DD44  8016DEE0    103  
33                    8016DEE0  8016E790    556  
34                    8016E790  8016EAFC    219  
35                    8016EAFC  8016EDD0    181  
36                    8016EDD0  8016F908    718  
37                    8016F908  8016F9B8     44  
38                    8016F9B8  8016FA98     56  
39                    8016FA98  8016FBC0     74  
40                    8016FBC0  80170288    434  
41                    80170288  8017035C     53  
42                    8017035C  801710D4    862  
43                    801710D4  80171480    235  
10,12,13,15           80171480  80171924    297  <- default/tail

head (prologue+dispatch): 519 insns    cases+tail: 7212

## Method

Per-section probes cannot be byte-exact: compiled alone, a section has none of
the register pressure of the whole function, so `$f22` comes out `$f4` and
`$s0` comes out `$v0`. What a probe *does* validate is control flow, call
arguments, and instruction selection. Byte-exactness only arrives once the
whole function exists and the allocator sees real pressure -- so the plan is to
write all 39 sections first, then iterate on the assembled whole.

`secdiff.py` does the measuring: an LCS over (opcode, registers) with
immediates and jump targets masked on *both* sides, so a missing word does not
desynchronise everything after it. Mask one side only and the alignment is
garbage. Usage, via build.sh:

    bash build.sh cand.c secdiff.py <func.s> <startAddr> <endAddr>

## Progress

- head (0x8016A058..0x8016A848, 508 insn): written, 344/508 aligned in probe.
  Residual is mostly the 18 missing prologue saves ($s2-$s7, $f20-$f29), which
  only appear once the case bodies use those registers.
- One real finding already: `func_80147000(5) - 2` is a single call whose
  result lives in $f22 across both uses, not two calls.
- One open structural question at 0x8016A608: the ROM re-loads both
  D_8029FA50 and D_802903B0 for each of the five field copies (30 insns).
  A store through a u32 member can alias the global pointers themselves, so
  gcc 2.7 must reload -- the C has to be spelled so it does.

## Types recovered so far

Stat (*D_802903AC, s16 unk04 = the state selector), Ctx (*D_802903B4, s16
unk02), Hud (*D_802903B0 and *D_8029FA50, words at 0x178..0x184 + byte 0x188),
Cam (*D_802903A8, f32 unk28), Ply (*D_802900E0, Ctx* at 0x54), SfxSlot
(D_80290168 -- same 0x1C record as src/code_8011AB30.c), Pad190 (u8 at 0x1B,
stride 0x190, indexed by D_80202218 -- same array as code_8011AB30.c).

## The globals are not globals

Every `D_8029 03xx` symbol this function touches is a **member of the Scene
object at 0x802902D8**, not a free-standing global:

    D_802902FC -> unk024    D_80290334 -> unk05C    D_802903A8 -> unk0D0 (Cam*)
    D_80290300 -> flags     D_80290340 -> unk068    D_802903AC -> unk0D4 (Mode*)
    D_80290304 -> unk02C    D_80290374 -> unk09C    D_802903B0 -> unk0D8 (Ctl*)
    D_8029030C -> unk034                            D_802903B4 -> unk0DC (Ctx*)

The ROM proves it at 0x801716F4: it holds `&unk068` in $s0 and reaches the
object base as `addiu $s0,$s0,-0x68`. Offsets 0x028/0x034/0x09C/0x0D4/0x0D8
independently agree with the Scene already recovered in src/code_8011AB30.c,
so this is corroboration rather than a guess. It matters twice: spelling them
as separate externs is what README rule 2 rejects outright ("declaring one
struct field as a separate global"), and it is also what makes the address
arithmetic come out wrong.

The switch selector is therefore `D_802902D8.unk0D4->unk04` -- a Mode*, the
same Mode already in src/code_8011AB30.c.

## Scores (schema = semantics only; registers and frame excluded)

    head   390/472   83%
    tail   236/251   94%

Residual in the tail is four classes, all deferred to assembly because they
are allocation-driven and cannot converge in a probe:
  - an address held in a callee-saved register across calls ($s0 = &D_8028FBEE,
    $t0 = &D_8029F468) where the probe rematerialises it
  - a float constant kept in $f20 across three calls, rematerialised here
  - `beql` branch-likely where the probe emits `bnez`/nop
  - expand-vs-cse: whether a member address is folded into the load's offset
    or derived from a live base register

Settled semantically: the float->int clamp at 0x801717AC is an if/else-if
chain, not a nested ternary -- the ROM tests `t < 0` a second time on the
convert path, worth 3 words.

## Length-first pass

Per the "approximate length per section" strategy: draft every section, measure
body length, move on. Byte-exactness is deferred to assembly.

Measuring this took two corrections, both worth recording because both made
correct sections look broken:

1. **Count machine words, not assembly lines.** `la`, `li.d`, and `l.s`/`s.s`
   against a symbol are macros that expand to 2-3 words. Counting lines made
   sec08 read 18/26 when it was already exact.
2. **Exclude the probe's own frame.** A standalone probe that calls anything
   carries a prologue/epilogue the real case body does not, which added a flat
   ~7 words to every section containing a call. Filter frame traffic on both
   sides -- the same rule the schema differ uses.

A real case body ends `j func_80171480; nop`, where a probe returns, so the
probe is 2 words short by construction; measure.py adds those back.

    section  target  body  delta
    sec08        26    26    +0
    sec17         9     8    -1
    sec18        32    32    +0
    sec19        39    37    -2
    sec21        21    21    +0
    sec23        38    36    -2
    sec28         8     9    +1
                7/7 within +/-2

More Scene members recovered along the way: unk058 is a Vec3 (0x58/0x5C/0x60 --
the D_80290330/334/338 "globals"), unk07C and unk088 are f32, unk0D0 is a Cam*
with an s32 at 0x08, unk0DC is a Ctx* with s16 at 0x02 and s32 at 0x04.
unk058 and unk088 both agree with src/code_8011AB30.c.

Case 28 does not return to the tail -- it branches into case 8's body at
.L8016B8E8. Shared tails between cases will need care when assembling.

## Cases jump into each other

At least 9 of the 39 sections do not end at the tail -- they branch into the
middle of another case's body, carrying live registers with them:

    0 -> 38      4 -> 30      6/16 -> 30, 42
    5 -> 39     11 -> 39      23 -> 17
   26 -> 42     31 -> 17      36 -> 40

(Lower bound: the scan only catches targets it can attribute, and case 7's two
cross-jumps -- into case 20 at .L8016CAA4 and case 17 at func_8016D434 -- are
not in that list.)

This is the main structural constraint on assembly. A plain
`switch { case N: ...; break; }` cannot express it; the entangled cases need
either `goto` into a shared label or an ordering where the fallthrough is
natural. It also means those sections read short in a probe by the omitted
setup-plus-jump (case 26 is -17, of which ~5 is exactly this), so their length
is not meaningful until the switch exists.

## Length-first standing

    13 sections drafted, 11 within +/-2 words
    total target 505, built 474

The two outliers are both explained and neither is a defect:
  sec07  -10  three early exits; each real one is `j func_80171480; nop`
              where the probe returns. schema 42/50.
  sec26  -17  tails into case 42. schema 40/50.

## RESOLVED: jtbl_80107BA8 is 45 words, and splat's split is wrong

The open question at the top of this file is settled. Ghidra's decompile
recovers a `case 44`, and the ROM bytes confirm it:

    [43] 80107C54: 801710D4   code, in func_8016A058
    [44] 80107C58: 8016F02C   code, in func_8016A058   <- splat calls this D_80107C58
    [45] 80107C5C: 40260000   float bits, not an address

So the table runs 0x80107BA8..0x80107C5B (45 entries, matching the
`sltiu $v0,$v1,0x2D` bound exactly), and the symbol currently named
D_80107C58 should begin at 0x80107C5C. Fixing this moves a rodata boundary,
so it has to be done in glover.yaml before this function can link.

Case 44 enters at 0x8016F02C, which is INSIDE the range this map had
attributed to case 36 (0x8016EDD0..0x8016F908). That is why case 36 measured
718 instructions -- it actually contains case 44's entry point. So the
entanglement list grows: 44 -> 36 (shared tail), and case 36's true body is
smaller than 718.

## Ghidra cross-check

Decompiled via the connected Ghidra MCP (the project already has a proper N64
memory map -- .ram 80100000-808fefff -- so VRAM addresses work directly; the
ROM-offset translation I tried first was wrong). Output kept as ghidra.c,
2769 lines, indexed by case.

It independently agrees with this map on the case structure: `case 1` and
`case 0x1d` (29) share one body, `case 6` and `case 16` share one, and
cases 10/12/13/15 are bare jumps to the default. Line counts per case track
the instruction counts here. It is pseudocode against unnamed globals
(DAT_802903ac etc.), so it is a structural aid for the remaining 24 sections,
not source -- but it settles control flow fast, which is the expensive part.

## Drafting pass complete (all 39 case bodies present)

Every case now has C. The assembled function compiles to 4,084 machine words
against the ROM's 7,731 -- roughly 53%. Ten cases are drafted from the head of
their block only and are marked PARTIAL in func_8016A058.c:

    1/29 (381)  2 (238)  3 (274)  14 (288)  20 (388)
    33 (556)   36 (718)  40 (434)  42 (862)  44 (286)

Those ten are where the remaining ~2,800 words live. Everything else measured
within a couple of words of target.

Types recovered this pass: Ent (*D_802900C8, the followed actor), Prop (the
two D_80290140 entries), Plane (Ctl's first four words, read as a Plane*[4] in
case 34 but as a Sub* in the tail), Ply (*D_802900E0), plus Scene.unk02C which
is itself a Scene* -- the World* already in src/code_8011AB30.c.

Three things Ghidra corrected that hand-reading had wrong:
  - the nested 16-way switch is in case 32, not case 33
  - Ctl+0x74 is an f32 (func_80175388 takes &unk074, not &unk01D)
  - Cam.unk08 is f32, not s32

### Cross-case entanglement, final list

    0->38   4->30   5->39   6/16->30,42   7->20,17   11->39
    23->17  26->42  31->17  36->40        44->36

Eleven arms. All are written as `return` in the draft, which is why those
sections measure short; they need goto into shared labels when the switch is
assembled for real.

## Section map correction: case 36 vs case 44

The map over-attributed case 36. Ghidra shows case 36's body ending in
`goto LAB_80170238` (a tail into case 40), and case 44 enters at 0x8016F02C
which is INSIDE the range this map gave case 36. Corrected split:

    case 36: 0x8016EDD0..0x8016F02C = 151 insns   (map said 718)
    case 44: 0x8016F02C..0x8016F908 = 567 insns   (map said 286)

Total unchanged at 718. This matters: case 36 measured -567 against a target
that was never its own. Against the real 151 it is -21.

## Tooling note

Three body edits in a row silently did nothing because they anchored on
interior text that an earlier rename had already changed -- the same failure
mode as the `a_scalars.c` edit recorded in MATCHING_GUIDE. putsec.py replaces
a whole secNN body by anchoring on the function header, which always exists.
Use it instead of string-patching bodies.

## Struct size guards (added after a silent corruption)

types.h now ends with negative-array-size asserts on Seg, Rec, Pad190 and
SfxSlot. They exist because two edits during the fill-in pass silently broke
indexing that had been correct:

  - adding a field to Seg took sizeof(Seg) from 0x0C to 0x254, which changes
    every `Ctx.unk48[Ctx.unk02]` index in cases 38, 40 and 41. The ROM's
    `*(Ctx.unk48 + 0x250)` is a byte offset off the ARRAY BASE, not a member
    of the element -- it is spelled as a cast now.
  - Pad190 gained unk060 appended AFTER its trailing padding rather than at
    offset 0x60, so sizeof went past 0x190 and every
    `D_801FAA90[D_80202218]` index in a dozen sections was wrong.

Neither produced a compile error or an obviously wrong length; the second only
surfaced when the guard was added. Any struct the ROM indexes with a
hard-coded stride needs one of these.

## Fill-in progress

    6,137 / 6,915 words (89%)   14/39 sections within +/-2

Largest remaining: 42 (-178), 40 (-76), 33 (-70), 44 (-58), 01 (-50).
Everything else is within ~30 words.

## Session: the aggregate-member signature, and what it was worth

Whole-function score went **4692/7444 -> 5060/7444** schema (63.0% -> 68.0%),
built length **6889 -> 7112** filtered words against a 7444 target. Per-section
aggregate went **5049/6710 -> 5647/6710** (75.2% -> 84.2%). The function now
assembles and compiles clean (no warnings) via `wire.py`.

### The lever that paid for most of it

**A global the ROM reaches as `la $r,sym` + `lw/lh/lwc1 0($r)` is a MEMBER of
an aggregate, not a free-standing scalar.** gcc 2.7 exempts a fixed scalar at a
`SYMBOL_REF` from a varying-struct store's invalidation, so cse folds repeated
references to one load; a `MEM_IN_STRUCT_P` load loses that exemption and gets
reloaded, and keeps an address pseudo. So the two spellings are distinguishable
from the ROM alone, and the reload count is the evidence.

`aggr.py` does the scan over the whole function and prints, per symbol, the
`la`-then-`0(reg)` count against the folded `%lo(sym)($at)` count. It validates
on knowns: every already-recovered aggregate (Scene, the Vec3/Quat globals,
`D_802904D4`) comes out MEMBER, and the scan found these new ones:

    D_8028FBDC/DA/EA/EE  -> Tmr at 0x8028FBD8 (unk04/unk02/unk12/unk16)
    D_8028FBFA           -> Tmr.unk22
    D_80290094/A8        -> Gbl.unk94/unkA8
    D_802900DC/E0/E4     -> Gbl.unkDC/unkE0/unkE4
    D_80290168           -> D_8029014C[1] (the SfxSlot array, not a new object)

`D_8028FBEA` alone was 55 sites; converting it is what took sec44 from 396/555
to 433/555 and moved several other sections at the same time. `D_802900E4` as
`Gbl.unkE4` is worth +22 schema on sec33 while costing 2 words of length --
**when length and schema disagree, believe schema**; length is the cruder
proxy and a member conversion often trades a word for a correct reload.

Gbl's base (0x80290000) is a placeholder: no site in this function forms the
object's base address, so only base+offset is constrained. Same for Tmr's
0x8028FBD8. Both are recorded as such in types.h.

`convert.py` re-applies every one of these renames to a C fragment, for porting
older drafts forward. Run it over anything written against the old spellings.

### Chained zero-assignment is a real distinction

`a = b = c = 0.0f;` keeps the zero in an FP register and emits three `swc1`;
three separate `= 0.0f` statements each emit `sw $zero`. The ROM's choice is
visible, and the store ORDER settles the spelling: chained `a = b = c` stores
**c, b, a**. Converting the runs that wanted it was worth +40 schema on sec44,
+10 on sec02, +4 on sec36, +13 on sec16. sec40's run genuinely wants the
separate form -- it is not a blanket rewrite, A/B each one.

### Distinct exit paths must not be collapsed into a flag

sec42's object-list walk was drafted with a `hit` flag set at each match and
one assignment block after the loop. The ROM has **three** destinations --
assign+break (0x801709E4 and 0x80170D4C), assign+continue (0x80170D98), and
bare continue (0x80170DC0) -- so the assignment sequence appears three times.
gcc cross-jumps every `hit = 1` into one block, which is where 99 instructions
went. Rewritten with the ROM's gotos: **524/817 -> 648/817**.
sec40 had the same disease in miniature: `if (v > 0 && v < lim)` where the ROM
also enters the block when `v <= 0` but `lim > 0` (+24 schema).

### Rodata: a second mis-split, same family as jtbl_80107BA8

sec35 compares against the **f64 at 0x80108094** (`3FB999999999999A` = 0.1).
splat labels 0x80108090 as a `.double` and 0x80108098 as a `.float`, so the
real literal straddles that boundary and neither label names it. Spelled as the
literal `0.1` in the C. Worth re-running the boundary check over the whole
rodata run before linking -- jtbl_80107BA8 is now two known cases, not one.

### Prototypes settled from the ROM

  - `func_801754C0` takes a pointer. Two call sites looked argument-less
    because `$a0` still held the value from the preceding null test
    (0x8016BAB0..BAC0): the call is `func_801754C0(D_802900F0)`.
  - `func_801B66D4` returns `Pcl *`.
  - `Sub.unk00` is f32 (`lwc1 0x0($v1)` at 0x8016EBC8).
  - `Scene.unk074/unk078` are f32; `Pad190` gains unk01A and unk029.

The draft had been carrying `x`/`p`-suffixed alias declarations
(`func_801754C0x`, `D_80107B90x`, ...) so that per-section probes could hold
contradictory prototypes. Those are merged now -- but note the merge is what
*exposed* the two real conflicts above, so do not reintroduce them.

### Still open

  - `D_802900E0f` reads 0x802900E0 as `f32 *` while the head reads it as
    `Ply *`. One is wrong; nothing in this function forces it yet.
  - Cross-case arms are still `return` in the section drafts. `wire.py` emits
    `Lcase_NN` labels but the four arms that land MID-body (4->30, 5/11->39,
    6/16->42, 7->20) still target the case head.
  - jtbl_80107BA8 remains 45 words vs splat's 44; glover.yaml must be fixed
    before this function can link.
  - Worst remaining sections by schema: sec30 (123/176), sec35 (130/174),
    sec01 (266/370), sec40 (305/419), sec11 (108/144), sec36 (110/148).

## Wiring round: case ORDER is the whole ballgame

Whole function **5060/7444 -> 6643/7444** (68.0% -> 89.2%) and **7112 -> 7532**
of 7731 words. Combined with the previous round, this function has gone
**4692 -> 6643** (63.0% -> 89.2%) and now compiles clean.

### The single biggest error was the switch's source order

`wire.py` emitted `case 0:` through `case 44:` in numeric order. **gcc lays
case bodies out in SOURCE order**, so a numerically-ordered switch puts every
body at the wrong address and nothing after the first case can align -- the
differ was reporting 500-word phantom holes that were pure misalignment.
Sorting the case bodies by their ROM start address (which `CASES` already
records) took the score from **5060 to 6407 in one change**. The ROM's order is

    3, 0, 21, 1/29, 28, 8, 9, 6/16, 5, 11, 4, 7, 14, 18, 19, 2, 20, 22, 23,
    24, 26, 25, 17, 27, 30, 31, 32, 33, 34, 35, 36, 44, 37, 38, 39, 40, 41,
    42, 43, then 10/12/13/15 + default -> tail

If a body ever moves, re-sort; do not hand-maintain the order.

### `return` in a case body is wrong in the wired function

A probe returns; a real case body does `j func_80171480` -- the shared **tail**,
which is 297 instructions that still have to run. In the switch that is
`break`. `wire.py` now translates every `return;` in a case body to `break;`
(47 of them). This *lowered* the score by 16 when first applied, because the
tail was not yet aligned; it is still correct and must not be reverted.

### The eleven cross-case arms are gcc CROSS-JUMPING, not source gotos

This was the "main structural work left" and it turned out not to need gotos at
all. `arms.py` lists every j/jal whose target lands in another case's range.
All eleven are jump.c merging an identical *tail* of two call sites:

    0 -> 38      both end `func_80133998(&Scene, N, 0, 1, 0.0f)`; only $a1 differs
    5,11 -> 39   both end `func_80133998(&Scene, N, 0, 0, f)`
    6/16,26 -> 42  all three end `if (unk0DC->unk04 == K) func_8017797C();`
                   with K = 0x48 / 0x23 / 0x33
    4,6/16 -> 30 both end `if (D_802901D0 != 0) D_8029F482 = 1;`
    23,31 -> 17  case 17's whole body / its bare `func_8017797C();`
    36 -> 40     both end the Pad190 `unk038` test at 0x80170238
    44 -> 36     shared tail

So each case writes its **own** statement with its **own** constant and gcc
merges the common suffix. That is both simpler and far more plausible as
original source than a goto -- and it is what the ROM's differing immediates
prove. A `/* LABEL */`+`goto` mechanism was built and then removed; the markers
are still supported by `wire.py` if a genuine mid-body entry ever turns up.

Two arms were being *called as functions*: the draft had
`func_8016FBAC(...)` and friends, which are **alabels inside this very
function**, not callees. Check any `func_8016[A-F]`/`func_8017` name against
`alabel` in the .s before believing it is external.

### splat's rodata labels are wrong for this entire run

`dbl2.py` finds every f64 the ROM materialises **from the instructions** -- two
`lwc1` into a consecutive $f(even)/$f(odd) pair 4 bytes apart, big-endian so
the constant lives at the lower address. It found **98 distinct doubles and not
one of them is correctly labelled.** Some start mid-`.double`, some between two
labels, some at an address with no label at all (0x80107D24 = 1.5 straddles
`D_80107D20`'s `.double` and `D_80107D28`'s).

Reading half of one as an f32 is what the draft was doing at **77 sites**.
Fixing them (write the literal; delete the extern) was worth ~+140 schema.
**Do not trust a `D_801xxxxx` float label in this range** -- run `dbl2.py` and
use the literal. `dbl.py` is the older label-driven version and is superseded;
it only caught the subset where splat happened to label the low half.

### Types read off the opcodes

`hist.sh`/`hist.py` diff the opcode histogram, ROM vs built. A class that is
systematically short is a type error, not a codegen difference:

  - `lb` 29 vs 12 -> signed-char fields declared `u8`. Fixing D_8029F486/487,
    Mode+0x2 and Tmr+0x14 closed most of it.
  - `trunc.w.s` present in ours and absent in the ROM -> a float argument
    declared `s32`. o32 puts the 3rd-and-later float args in **GPRs**, so the
    ROM just does `lw $a2,0x8($v0)`; an `s32` parameter turns that into a real
    conversion. Fixed `func_8016049C`'s 3rd param and `func_80133B90`'s 2nd.
  - `c.le.s` +8 / `c.lt.s` -9 -> the arms of an if/else are swapped relative to
    the ROM. `if (x <= k) A else B` and `if (k < x) B else A` are the same
    program and different code; the ROM picks the latter. 7 sites remain.

### D_801E7531 belongs to an object matched code already names

`src/code_8014A5C0.c` (matched) declares `extern Sub D_801E7530[]`, 0x60 bytes.
The ROM here holds `&D_801E7530[0].unk01` in `$t1` and reads +2/+6/+7/+8/+9 off
it -- i.e. D_801E7533/7537/7538/7539/753A are `unk03/unk07/unk08/unk09/unk0A`,
all inside that file's `pad02[0xA]`. types.h now carries that struct with the
padding split into the named s8 fields; **size 0x60 and alignment 4 are
unchanged**, which that file's own comment says is load-bearing. Our unrelated
local `Sub` (Ctl.unk000) was renamed `Path` to make room. Per the HANDOFF rule,
matched code settles the spelling.

### Where the remaining 1,179 words of divergence live

    case 42  201   case 40  149   case 36  143   case 1/29 110
    case 30   75   case 14   74   case 33   51   case 31    39
    case 20   38   head     33    case 3    33   case 2     30

433 hunks, none larger than 25 words -- the endgame is now a long tail of
small, individually-diagnosable differences rather than missing structure.
Biggest single known item: case 42's bit-test chain is hoisted out of the
object-list loop by loop-invariant motion where the ROM recomputes it inside
(25 words at 0x80170A8C).

### Still blocking a real match

  - jtbl_80107BA8 is 45 words, splat emits 44; glover.yaml must be fixed
    before this can link at all.
  - Registers and frame layout are still unscored -- `secdiff.py` masks them
    deliberately. Nothing here has been checked for register allocation yet,
    and that is the last mile.
  - `D_802900E0` is read as `f32 *` in one place and `Ply *` in another.

## The honest measurement: 2.6% byte-exact, and why that is not 89.2%

`secdiff.py` masks registers and frame layout **by design**, so its 89.2% is a
semantics score. `bytes.sh` is the measurement that predicts `make verify`: it
links the candidate **at its real VRAM (0x8016A058)** so internal jumps,
branches and %hi/%lo resolve exactly as the ROM's, and compares every bit.

    exact            203/7731   2.6%
    mod-frame        217/7731   2.8%   (normalising $sp displacements)
    mod-frame+hilo   291/7731   3.8%   (also masking lui/addiu/ori immediates)

Normalising the frame and the relocations moves it from 2.6% to 3.8%, so the
gap is **not** an addressing artefact -- it is register allocation, which is a
whole-function property and does not converge gradually.

**But the runs say it is reachable.** `runs.py` reports the longest
exactly-matching stretches:

    36 words @ 8016AE64      17 @ 8016AF0C      8 @ 8016AF60
    26 words @ 8016AFB4      11 @ 8016AF84

All five are case 0's tail and case 1/29's head -- roughly 100 near-contiguous
words where the allocator, the frame references and the instruction selection
all agree with the ROM. That is proof the pipeline and the frame handling are
right; it is not yet true anywhere else (median run length: 1).

## The frame is 0x30 short, and 0x28 of that is undetermined

    ROM   frame 0x120 = 9 GPR (ra,s0-s7) + 10 FP (f20-f29) + 40 args + 168 vars
    ours  frame 0x0F0 = 9 GPR            +  8 FP (f20-f27) + 40 args + 128 vars

Two FP registers short ($f28/$f29 -- i.e. the ROM has more simultaneously-live
doubles than our body does) and 40 bytes of locals short.

The locals layout otherwise **agrees exactly**: both take the address of
locals at 0x28, 0x38, 0x48 and 0x58 and nowhere else. `func_8015C350(Quat *,
f32 *)` in the already-matched src/code_8015C350.c identifies the 0x58 local as
a Quat, and 0x28/0x38 as Vec3s.

The catch: the ROM's highest *touched* local offset is **0x54**, yet it
reserves locals out to 0xCF. So ~104 bytes are aggregates the original source
declared and optimisation left unused -- gcc still allocates their slots. Ours
has 64 bytes of the same. The 40-byte difference is therefore a set of declared
locals whose **total size is known exactly and whose types and names are not**.
Do not invent them to close the frame: that is a lever, and rule 2 rejects it.
It should fall out of completing the body, or stay open.

## Order of work, and what is actually gating

1. **Finish the body.** 199 words are still missing. Liveness is wrong
   everywhere until the code exists, so no register-level work can pay off
   before this. This is the only gating item.
2. Then re-measure with `bytes.sh`, not `secdiff.py`.
3. `glover.yaml`'s jtbl_80107BA8 fix is required before `make verify` can be
   run at all -- until then there is no end-to-end check of any of this.

## Flagged for review under HANDOFF rule 2

`sec42`'s object-list walk is currently spelled with `goto L42_far` /
`goto L42_near` into two shared assignment blocks. It reproduces the ROM's
three exit paths and was worth +124 schema, but a goto-laden loop is exactly
the shape rule 2 is suspicious of. The control flow is certainly right; the
*spelling* may not be what the original author wrote, and it should be
revisited before this function is ever proposed for merge.

## The measurement that actually matters: aligned-exact

`bytes.sh` links at the real VRAM and compares every bit, but it compares
**positionally**, so one missing word shifts everything after it and correct
code scores zero. That is why the absolute number (2.7%) and the semantic
number (89.9%) look irreconcilable. `alignreg.py` settles it: align first with
secdiff's LCS, then ask how many ALIGNED words are bit-identical.

    aligned          89.9%   of ROM words find a partner
    exact-of-aligned 79.7%   5,334 words already byte-correct, registers and all
    absolute exact    2.7%   what make verify sees today

**Registers were never the main problem.** 80% of the code already has the
right registers, offsets and immediates. The 2.7% is almost entirely positional
drift from the ~170 words still missing. Close the drift and a large fraction
should snap to exact; the residual ~20% is then genuine allocation work.

Corollary for anyone reading the old numbers: `secdiff.py`'s schema score masks
registers and frame layout **by design** and must never be quoted as
distance-to-match. Use `alignreg.py` for progress and `bytes.sh` for truth.

### Three classes this harness structurally cannot match yet

`score.py` separates them. They are not defects in the C:

    POOL    584 words  lui/lwc1 against the literal pool. fixup_asm pools this
                       function's literals into its own .rodata, which lands
                       after .text here, not at the ROM's 0x80108xxx.
    BRANCH  992 words  j/jal/branch displacements depend on total length.
    FRAME   358 words  $sp traffic; the frame is 0x30 small.

Excluding all three only moves 2.6% -> 3.0%, which is the proof that drift, not
these artefacts, is what dominates.

## The drafts were written with PLACEHOLDER constants

`0.75` appears 40 times in the section drafts. The f64 0.75 occurs **once** in
the entire rodata run. `consts.py` audits it properly: for each case it lists
the f64 values the ROM actually materialises in that address range against the
unsuffixed literals the draft writes there. Where a case materialises exactly
one f64 and the draft says 0.75, the answer is forced. Corrected so far:

    case  8  -> 0.8     case 30  -> 0.9 (unk058), 13.5 and 3.0 (the two divides)
    case 11  -> 0.5     case 32  -> 0.6
    case 14  -> 0.4     case 34  -> 13.0
    case 37  -> 0.25    case 41  -> 0.6
    case 39  -> 0.25    case 22  -> 0.95
    case 23  -> 3.141592654  (the f64 at the unlabelled 0x80107ECC)

Still carrying placeholders, and NOT forced -- each needs the ROM read at the
specific site: cases 0 (pi / 600.0), 2, 4 (0.7 / 10.0), 9 (1.05 / 1.4 missing).
Case 1/29 is missing the f64 2.8 entirely, and case 36 is missing 1.4.

Run `python3 consts.py` with no arguments for the full table. It only considers
**unsuffixed** literals -- a trailing `f` makes it an f32 and irrelevant here.

## Other fixes this round

  - sec40 0x8016FCB4: the ROM copies a Vec3 out of a 0x24-stride record array
    based at `rig + 0x58` (`rig + D_802900D8*0x24 + 0x58`); the draft zero-filled
    `unk034` instead. `D_802900D8` is `lh`, so s16, not s32.
  - sec40 0x8016FEB0: the `unk02 == 0xF` arm operates on the **Ent's** unk28
    (cleared around the call, set after), not the Scene's flags, and calls
    func_8016049C with `unkD0[1]` / `unkD0[3] * v`. Four statements, not one.
  - Pad190: the drafts used `unk056`/`unk057`, which the ROM **never touches**;
    it uses `unk036`/`unk037`. But the swap is per-site -- case 20 wants
    `unk03A`, case 36 wants `unk01A`, case 42 wants `unk01B`. Ground truth is in
    the per-case scan at the top of this section; do not blanket-replace.
  - `func_8016049C`'s 3rd param and `func_80133B90`'s 2nd are f32, not s32:
    o32 passes the 3rd-and-later float args in GPRs, so the ROM does a plain
    `lw $a2,0x8($v0)` where an s32 parameter forces a `trunc.w.s`.

## What the remaining work looks like

Case 1/29 is the largest drift target: 78 missing words -- but spread across
**37 runs of 2-6 words each**, not one missing block. That is the shape of the
whole endgame now. `caseexact.py <lo> <hi>` prints an aligned word-by-word diff
for one case and marks each word exact / differs / MISSING; that is the tool for
grinding these out.

A check that is now exhausted: globals the ROM touches that the C never
mentions. After excluding the modelled aggregates there are 13, accounting for
43 references, and nearly all are aggregate members (Vec3 fields, SfxSlot[1],
Prop[1]). The missing code is missing *statements* using globals already
referenced -- there is no undiscovered data structure hiding.

## Crunch round: constants finished, case 42's convergence found

    schema           6689 -> 6724 / 7444
    aligned-exact    5334 -> 5370 words (79.9% of aligned)
    absolute          212 -> 225 / 7731
    built            7560 -> 7593 of 7731 words

### The rest of the placeholder constants, all forced by their ROM site

`constsite.py <lo> <hi>` prints each f64/f32 load in a range with its address
and the next few instructions, which ties a draft literal to one site:

    case 0  @0x8016ADE4  pi      -- the func_801496C8(x + pi) idiom, same as case 23
    case 0  @0x8016AE10  600.0   -- `600.0 < (f64)<int>`, via mtc1/cvt.d.w
    case 4  @0x8016BDDC  0.7     -- chained: `x * 0.7 * 10.0`
    case 4  @0x8016BDF0  10.0

Case 36's "missing 1.4" was an artefact of the stale range table (it sat in
case 44's range). `ranges.txt` is now corrected to the 36/44 split this file
documents, and is checked in next to the scripts -- the measurement tools read
it, so a stale copy silently misattributes whole cases.

Still carrying placeholders and NOT forced: cases 2 and 9. Both have more f64
sites in the ROM than the draft has literals, i.e. the code itself is missing,
not just the numbers.

### Case 42: .L80170650 is reached two ways

The 19-word hole at 0x80170604 was the second arm. `.L80170650` (the
`unk0DC->unk02 == 0x31` test) is reached either when

    D_8029013C == 0 && Pad190.unk01B == 0 && D_8029F486 != 2

or, at `.L8017060C`, when `D_8029013C == 1 && Pad190.unk01F == 0`. The draft had
only the first. Writing the disjunction was worth **+23 schema on its own** --
the largest single gain of the round.

### Two experiments that FAILED, recorded so they are not retried

  - **sec30's `bc1tl` is not a ternary.** MATCHING_GUIDE says an annulled slot
    on MIPS can only come from the target thread, which suggested rewriting the
    `tm = 5.0; if (...) tm = ...;` pair as `tm = cond ? ... : 5.0`. It scored
    *worse*: 120 -> 112 exact, schema 6701 -> 6696. The if-statement is right.
    Reverted.
  - Reordering sec30's `unk034.y` RMW after the flags update gained exactly one
    word. Kept, but it is not the mechanism behind the `la`+`0($a0)` form.

### A line of attack that is exhausted

Case 42's Rec[] walk (0x8017077C) uses **two induction variables** -- `$s0`
striding 0x300 through `Rec.unk01C` and `$s2` as a byte offset into
`Rec.unk264` -- where the draft's `r = &D_80299700[i]` yields one. That is
gcc's strength reduction, not a source-level difference, and it is not
directly forceable. Leave it until the surrounding code is exact.

## The frame: locals were 56 bytes short, and that was measurable

Reading the two prologues side by side settles it exactly:

    ROM   frame 0x120   $ra @ 0xF0   $f20 @ 0xFC
    ours  frame 0x0E0   $ra @ 0xB8   $f20 @ 0xC4
                        ^ both saves uniformly 56 (0x38) low; frame differs 64

Locals live at the BOTTOM of the frame (0x28 upward) and ours were already at
the ROM's offsets, so adding storage above them moves only the callee-saved
area. 56 bytes of locals puts every save exactly where the ROM has it; the
remaining 8 of the 64 is the `$f28`/`$f29` pair.

`wire.py` now emits a **PROVISIONAL** 56-byte block
(`Vec3 z1; Vec3 z2; Vec3 z3; f32 z4[2];`). Result:

    all 9 GPR saves      $ra 0xF0, $s7 0xEC ... $s0 0xD0   EXACT
    all 8 FP saves       $f20 0xFC, $f21 0xF8, $f22 0x104  EXACT
    $sp accesses matching:  267 -> 276 -> 302 of ~317

**This block is not recovered source and must not ship as-is.** What IS measured
is its total size: the ROM reserves locals out to 0xCF and never touches
anything above 0x68, so the original declared ~104 bytes of aggregates that
optimisation left unused; we account for 48 of them. The names and types are
unknown. Replace with real variables as they are identified.

### Why the absolute score barely moved anyway (109 -> 118)

The ROM's prologue has two instructions we do not emit (`swc1 $f29`, `swc1
$f28`). Everything after is therefore 2 words out of position, and the absolute
comparison is positional. The prologue is now correct and still scores almost
nothing, which is the same cascade lesson as before -- the byte score cannot
move until the instruction COUNT matches, not just the offsets.

### The $f28/$f29 pair cannot be forced

Confirmed by counting: `$f28` and `$f29` each appear exactly twice in the whole
function -- the prologue save and the epilogue restore -- and never in the body.
gcc allocated the pair to a pseudo whose uses were folded away after register
allocation. A 5th callee-saved FP pair only appears when the body has a 5th
long-lived float, i.e. it is downstream of the 531 missing instructions. Do not
pad the frame further to chase it; that would overshoot `vars` while still being
two FP registers short.

## branchdelta.py: every branch measures the block it jumps over

A conditional branch encodes its target as a signed count of INSTRUCTIONS from
the delay slot. So the same branch appearing in both builds with different
immediates is a direct measurement of how far off that block's size is:

    0x8016A0B4   ROM 1440009F  bnez $v0, .+4+(0x9F<<2)   -> 159 instructions
                 ours 144000A5                            -> 165
                 => our block is 6 instructions too long

`branchdelta.py` prints all of them, earliest first (drift is cumulative), and
filters out long-range branches whose targets are in genuinely different places
(a case body branching to the tail vs breaking out of the switch). 213 local
branches currently carry a size error. This complements the LCS: the differ can
only say "these words did not pair", while a branch delta says "this specific
block is N instructions too long/short", which localises the fix.

Current shape: the head runs +1..+7 (slightly too much code), case 1/29 runs
-2..-25 (missing code), which matches what the missing-word scan says.

### Rejected: the SfxSlot base pointer

At 0x8016A280/0x8016A2A0 the ROM holds `&D_8029014C[1].unk04` in `$s0`
(callee-saved, so a global allocno) and reads the slot as `-0x4($s0)` and
`0xC($s0)`, while we fold every access to an absolute `%lo(D_8029014C+44)`.
That looks exactly like a `SfxSlot *` variable in the original, so it was tried:

    head branch 0x8016A0B4 delta   +6 -> -1     (block size much closer)
    head exact words              414 -> 411    (worse)
    aligned-exact                5367 -> 5364   (worse)
    schema                       6726 -> 6718   (worse)

Block size improved, content got worse. Reverted. Whatever produces the `$s0`
base, it is not a plain pointer local -- do not retry this spelling.

## Branch polarity: the ROM tests the POSITIVE form

`branchdelta.py` pointed at three holes in case 1/29 and all three were the same
mistake -- the draft wrote a negated condition with the arms swapped:

    draft   } else if (d >= 3.5 || Mode.unk09 == 3) { two } else { one }
    ROM       c.lt.d; bc1f skip;  lbu unk09; beq 3, skip;  <one>
    fix     } else if (d < 3.5 && Mode.unk09 != 3)  { one } else { two }

Logically identical, different code: the ROM branches OUT of the positive test
and falls into the arm, where the negated spelling builds the condition up and
branches in. Result at 0x8016B250: block size **-25 -> +1**.

Same again at 0x8016B0C8, which also had a field error -- the ROM reads
`0x188($v0)` (Ctl.unk188) where the draft had `unk062`:

    fix     } else if (Ctl.unk188 == 0 && (flags & 0x1000) != 0) { x2+z2 }
                                                            else { x2+y2+z2 }

That hole disappeared from the list entirely.

**When a block is too SHORT and its condition is a disjunction with `== 0` /
`>=` terms, try the positive form with the arms swapped before hunting for
missing statements.** It has been right three times out of three.

### The 2.8 ternary

`consts.py` had flagged case 1/29 as missing the f64 2.8. It lives at
0x8016B1F0: `m = (d < 2.8) ? (f32)(d * D_80107CE0) : D_80107CE4;`. The `bc1tl`
with `mov.s` in the annulled slot is the tell -- on MIPS an annulled slot can
only come from the target thread, which is the ternary, not an if-statement.
(Contrast sec30, where the same reasoning was tried and measured WORSE; the
difference is that here the constant was genuinely missing, there it was not.)

    schema 6726 -> 6739 across these four fixes

## SOLVED: the SfxSlot block at 0x8016A1FC -- a pointer to the FIELD

The ROM reaches `unk10` through a live base for all four reads and derives a
second base for the store:

    8016A280  lh    $v1, 0xC($s0)      x4, one instruction each
    8016A294  addiu $s1, $s0, 0xC      &unk10
    8016A2F0  sh    $v1, 0x0($s1)

Ours rematerialised the address every time -- `lui`+`lh` (and once
`lui`+`addiu`+`lh`), six instructions more across the block.

**What works:**

    s16 *tp = &D_8029014C[1].unk10;
    ti = *tp + func_80147000(0xD) - 6;
    ...
    *tp = ti;

    block  ROM 31 instructions, ours 37 -> ours 31   EXACT SIZE
    head exact words      414 -> 428
    aligned-exact        5381 -> 5395
    schema               6739 -> 6745
    head block deltas  +6/+7/+5 -> -1/-1

**What does NOT work, and why** -- a pointer to the STRUCT:

    SfxSlot *sfx = &D_8029014C[1];      /* tried twice, both worse */

gcc materialises the variable's own value, so the base lands at `&slot` (+28)
where the ROM's cse base is `&slot.unk04` (+32); every offset is then wrong by
4, converting missing instructions into wrong immediates. absolute 148 -> 114.

The distinction is the lesson: point at the FIELD the code actually hammers,
not at the object containing it. A struct pointer competes with cse's own base
choice; a field pointer gives gcc a pseudo it keeps and indexes from.

Residual in the block is one register (`sh $a0` vs `sh $v1`) and the `bnel`
vs `bnez` at 0x8016A2D0.


## func_80178704 takes the slot -- and matched code already said so

`src/code_8011AB30.c:373` declares `void func_80178704(SfxSlot *arg0);` and
calls it as `func_80178704(D_8029014C)`. Our draft had `void func_80178704(void)`
in TWO places (head_wip.c and sections.c), which is exactly the failure mode
HANDOFF warns about: **a spelling contradicted by already-matching code is wrong
regardless of its score.** Grep the tree for a callee's prototype before
writing the call.

The ROM shows it plainly once you look: `$a0` is loaded with `&slot` at
0x8016A2F4 and is never clobbered before `jal func_80178704` at 0x8016A324 --
it is still live at the call because it IS the argument.

With the prototype corrected the whole else-branch went **16/16 exact,
including registers**:

    8016A2F4  lui   $a0, 0x8029        exact
    8016A2F8  addiu $a0, $a0, 0x168    exact
    8016A2FC  lw    $v0, 0x0($a0)      exact
    ...       all 16 words             exact

    head exact words   428 -> 441      aligned-exact  5395 -> 5411
    absolute exact     102 -> 236      schema         6745 -> 6747

## Rule of thumb for address rematerialisation

Three attempts settled when gcc keeps a base register vs folds the address:

  - **gcc folds when the pointer has ONE use.** A `SfxSlot *sfx` read once was
    constant-folded straight back to `lui`+`lw` -- `&D_8029014C[1]` is a
    link-time constant, so a single-use pointer buys nothing.
  - **gcc keeps it when the pointer PAYS.** `s16 *tp = &D_8029014C[1].unk10`
    with four reads and a store stayed in a register and indexed from it.
  - **Point at what the code hammers.** A pointer to the STRUCT competes with
    cse's own base choice (it landed at slot+0 where the ROM's cse base was
    slot+4, putting every offset out by 4). A pointer to the FIELD gives gcc a
    pseudo it will keep.
  - **And check the callee's prototype first** -- here the base was live only
    because it was an outgoing argument, which no amount of pointer-juggling
    would have produced.

## Working the branch-delta list, earliest first

`branchdelta.py` gives a ranked, localised worklist; `win.py <lo> <hi>` shows a
windowed side-by-side that includes OUR extra instructions (caseexact.py walks
ROM rows only, so extras are invisible there). Fixes this pass:

  - **Tmr.unk23 (D_8028FBFB).** The ROM holds `&it` in `$a1` and does
    `lbu/sb 0($a1)` across 0x8016A7D0..0x8016A820. Converting removed two
    `lui`+`sb` pairs; the head's three deltas (+2/+1/+1) collapsed to one -1.
    This also SETTLES the deferral noted on Tmr.unk22: the three matched TUs
    declaring it `extern u8` all touch it once per block, where the member and
    scalar spellings are indistinguishable.
  - **Tmr.unk20 (D_8028FBF8).** Case 0's very first instruction (0x8016ACBC)
    puts `&it` in `$s1` and works off that base for the whole case. Converting
    took case 0 OFF the delta list entirely -- block 69/69, and case 0 is now
    **145/159 words exact (91%)**.
  - **sec01's 2.8 test is on the PRODUCT.** 0x8016B1F0 forms `d * D_80107CE0`
    into `$f6` and 0x8016B218 does `cvt.d.s` on *that* before comparing, so the
    test is `(d*CE0) < 2.8`, not `d < 2.8`.
  - **sec01's Plane scan walks a cursor.** 0x8016B390 advances `$v1` by 4 in
    the loop's delay slot and 0x8016B368 loads through it, so the source walks
    `Plane **ppl` rather than indexing `[i]`. (Neutral on score, faithful to
    the ROM -- kept.)

    schema 6747 -> 6757     aligned-exact 5411 -> 5427
    branch size errors 168 -> 164

### wire.py bug found here

`DECL` only matched a single `*`, so `Plane **ppl;` was emitted as a *statement*
in the body instead of being hoisted. Widened to `\*{0,2}`. Note the dedup is
by NAME across all sections, so a new local must not reuse an existing one --
`pp` already existed as a `Prop *` and silently took the wrong type.

## What is actually left (cls.py)

Walking the binary top to bottom and classifying every ALIGNED word:

    exact                        5651   80.7%
    REAL (registers/immediates)   610    8.7%   <- the actual remaining work
    BRANCH (length-dependent)     362    5.2%   <- fixes itself as counts converge
    POOL (rodata placement)       345    4.9%   <- harness; needs the real link
    FRAME                          38    0.5%

Plus ~507 missing and ~377 extra words that do not align at all.

**Read per-case percentages with this in mind.** Case 3 scores 202/274 = 74%,
which looks poor, but its size is already right (274 vs 273) and nearly every
mismatch is `lui $at, 0x8010` vs our `0x8017` -- the literal pool sitting in our
own .rodata after .text instead of at the ROM's 0x80108xxx. Those cannot match
until this links against the real rodata, and they are not defects.

So the honest remaining total is **610 wrong words + ~880 unaligned**, not the
~2000 the raw exact count implies.

### 0x8016A844: a fold we cannot force (1 word)

At 0x8016A7F8 and 0x8016A820 the ROM stores through the `$a1` base
(`sb 0($a1)`); at 0x8016A844 it rematerialises (`lui $at` + `sb %lo`). Both
paths reach that store -- outer else and inner else, cross-jumped into one block
-- so `$a1` is live there and gcc simply chose to fold. Ours uses the base at
all three, so we are one word short. Spelling the same variable two ways to
force it would be a lever; left alone.

## SOLVED: 0x8016A844 -- the ROM has ONE store, not two cross-jumped ones

Earlier this file called the fold at 0x8016A844 unforceable. It is not.

The ROM uses the `$a1` base three times (`lbu 0($a1)` 0x8016A7D0,
`sb 0($a1)` 0x8016A7F8 and 0x8016A820) and FOLDS the fourth
(`lui $at` + `sb %lo` at 0x8016A840/844). No single spelling of the variable
reproduces that mix -- member gives 31 words in that window, scalar gives 33,
the ROM is 32 -- because it is not a spelling question at all.

**Cross-jumping runs AFTER register allocation.** Two stores can only be merged
if they are already bit-identical, so the ROM's single folded store cannot be
the merge of two. The original has exactly ONE `unk23 = 0`, reached from both
the outer else and the inner else. Our draft had two, which gcc allocated
independently (both to the live `$a1` base) and then merged.

Restructuring so the `= 0` appears once makes the whole window exact, including
the `j func_8016A848` target:

    if (unk23 != 0 && F978.unk02C == &Scene) { ... }
    else if (unk23 != 0 && Scene.unk02C != 0) { ... }
    else { unk23 = 0; }

    window        ours 31 -> 32 = ROM      head exact  448 -> 456
    schema       6757 -> 6762              aligned     5427 -> 5436

A goto version (`goto Lfbfb_done` past a single trailing store) measured
**identically** -- gcc cse's the repeated `unk23 != 0` test -- so the
structured form is used and the goto discarded.

**Generalise this.** When the ROM has ONE copy of a statement where we emit two
that gcc cross-jumped, the original had one. Look for it whenever a trailing
store or call appears folded in the ROM but based in ours.

## Operand order in a comparison is not free

`A < B` and `B > A` are the same predicate and DIFFERENT code: the operand order
sets evaluation order, which sets both the schedule and the register
assignment. Two blocks became exact (registers included) purely by flipping:

    if (F978.unk0D8->unk070 + 11.0 < *F978.unkCC)      <- ours
    if (*F978.unkCC > F978.unk0D8->unk070 + 11.0)      <- ROM   (0x8016A8AC, 0x8016BFB4)

The ROM loads BOTH base pointers first, then both values; our order loaded a
base, its value, the next base, its value. Same instruction count, wrong order,
so the differ shows one red + one blue at each slot -- which looks like two
defects and is actually one ordering bug.

**Not every comparison responds.** The outer test at 0x8016AC18 is canonicalised
by gcc: flipping it produced byte-identical output. Test, do not assume.

## A fixed scalar can be hoisted across a pointer store; a member cannot

0x8016AA90: the ROM leaves a `nop` in the branch delay slot because the `lb`
sits immediately before the branch and defines the tested register, so reorg
cannot use it. Ours hoisted that `lb` far earlier and reorg took the store.

The reason it could hoist is the aliasing table in MATCHING_GUIDE: a **fixed
scalar at a SYMBOL_REF is exempt from a varying-struct store**. As
`extern s8 D_8029F5C8` it was exempt from `unk0D8->unk074 = ...` and free to
move. As a MEM_IN_STRUCT_P member it loses the exemption, the load becomes
dependent on the store, and the `nop` appears by itself.

`Flg` at 0x8029F5C4 (`unk00` = the f32 D_8029F5C4, `unk04` = D_8029F5C8) now
models it. Note the ROM FOLDS every access to it -- folding never proved it was
a scalar, exactly as with D_8028FBEA.

## The Plane scan: one test, two compares

0x8016B330 tests `0.0f < b` ONCE and branches to one of two compares, with the
`neg.s` riding the annulled `bc1fl` slot at 0x8016B338; `pick = i` sits in the
bc1t delay slot at 0x8016B37C, i.e. BEFORE the negation. Our `||` disjunction
retested `b <= 0` redundantly:

    (b > 0.0f && b < best) || (b <= 0.0f && -b < best)     ours
    (0.0f < b) ? (b < best) : (-b < best)                  ROM

    loop block ours 31 -> 28 (ROM 29)    schema 6784 -> 6793

## Also this pass

  - `func_80149318` takes the PLANE, not `&sp28` (matched prototype in
    src/code_80147000.c is `func_80149318(Vec3f *dst, Vec3f *src)`; the plane's
    a/b/c are read as x/y/z).
  - The plane is RE-INDEXED at each use (0x8016B40C via sc->unk0D8, 0x8016B45C
    and 0x8016B4A0 via D_802902D8.unk0D8), not cached in a local. Caching
    collapsed three lookups into one. Case 1/29's tail: 115 -> 126 of 131.

### Reading the viewer correctly

A REORDER shows as one red + one blue row. The counts line at the bottom of
`win.py` is the honest signal -- if ROM and ours are equal, nothing is missing,
only misplaced. Do not chase red rows without checking the count first.

## Three more source-level levers (all found by chasing red/blue rows)

The differ marks a REORDER as one red + one blue. That is not noise -- three
separate mechanisms move it, and all three are reachable from the C:

1. **Operand order in a comparison.** `A < B` and `B > A` are the same predicate
   and different code: operand order sets evaluation order, hence the schedule
   AND the register assignment. Flipping
   `unk070 + 11.0 < *unkCC` to `*unkCC > unk070 + 11.0` made 0x8016A8AC and
   0x8016BFB4 exact including registers. NOT universal -- gcc canonicalises
   some (0x8016AC18 was byte-identical either way). Test each.

2. **Naming a subexpression forces its evaluation first.** At 0x8016AC5C the
   ROM converts the LHS before the RHS's `+5.0`, so reorg takes the `add.d`
   into the bc1f delay slot; ours evaluated the RHS first and put the
   conversion there. Hoisting the LHS into a local made the block 9/9 exact.

3. **An `||` chain and two nested `if`s are not interchangeable** when a global
   is read between them. At 0x8016B028 the ROM loads D_8028FBEC into the
   callee-saved $s0 BETWEEN the `unk04 == 1` test and the `unk02 == 0x50`
   test -- impossible inside one `||` expression. Splitting:

       if (unk0DC->unk10 != -1) { if (unk0D4->unk04 == 1) return; }
       prev = D_8028FBEC;
       if (unk0DC->unk02 == 0x50 || unk0DC->unk02 == 0x34) return;

   made that block 20/20 exact. Writing `prev` earlier did NOT work -- gcc
   sinks the load; it is the position BETWEEN the two branches that matters.

## D_802900C8 is a Gbl member (offset 0xC8)

Case 40 reloads it at 0x8016FBCC/FD50/FEA0/...; a fixed scalar stays cached
across the intervening pointer stores, a member cannot. One conversion
recovered **12 of case 40's 15 missing instructions** (419 -> 431 of 434).

## Case 20: two blocks that were conflated

0x8016CA80 tests Pad190.unk03A != 0 and calls `func_80167604(3)` before
returning -- ours returned with no call, and that call is where case 7
cross-jumps in (.L8016CAA4). Separately 0x8016CB28 reads **unk01A**, not
unk03A, for the `Tmr.unk22 = 0` store. 382 -> 386 of 388.

## Per-case sizes now

    head 517/519   case 3 274/274   case 0 170/170   case 1/29 377/381
    case 14 295/288  case 20 386/388  case 40 431/434  case 44 559/567
    case 42 860/862  tail 293/297

    schema 6757 -> 6830     exact 5651 -> 5808     REAL wrong 610 -> 536

## secdiag.py / diagall.sh -- the diagnostic that actually ranks work

`bash diag.sh secNN [-v]` aligns one section and CATEGORISES every row instead
of dumping it. `diagall.sh` ranks all 39. Categories:

    EXACT   byte-identical
    REG     right instruction, wrong register    -> allocation, downstream
    POOL    differs only in the rodata %lo       -> harness artifact
    BRANCH  right branch, different displacement -> self-fixes with lengths
    REAL    different opcode or immediate        -> a genuine bug
    ADDED / REMOVED                              -> a genuine bug

Only REAL+ADDED+REMOVED is worth chasing. **NOTE**: the first version mis-
classified COP1 register differences as REAL, because for op==17 the register
fields are ft[20:16] fs[15:11] fd[10:6], NOT rs[25:21]/rt[20:16]. That inflated
REAL roughly 3x (sec33 read 36, truth is 11). Fixed in `regs()`.

`gaps.py N`  -- address-ordered worklist of insert/delete clusters >= N.
`swaps.py`   -- an INS cluster whose contents match a DEL cluster elsewhere is
                a swapped if/else arm.

## THE BIG ONE: a fixed global array must be indexed, not walked

    r = &D_80299700[i];   r->unk264 |= 0x400;      /* WRONG */
    D_80299700[i].unk264 |= 0x400;                 /* RIGHT */

The ROM refolds `lui 0x802A; addu $at,$at,$s0; lw -0x669C($at)` at EVERY access:
the array base is in the %lo and `$s0` holds the byte INDEX (i*0x300), not a
pointer. A pointer temp makes gcc keep base+index in one register instead.
Three loops converted: **sec44 405 -> 459 exact (actionable 111 -> 69)**, and
+37 more from the two sites in other sections. Single biggest fix of the run.

Same site: `lim = r->unk018 + D_801080C4;` then `f(...) < lim*lim` kept lim in a
callee-saved reg across the call; the ROM RECOMPUTES it after the call, so the
expression is written inline in the comparison, not named.

## Lever 4: if/else ARM ORDER controls block layout

sec42 had the constant-quaternion build emitted before the div.s block; the ROM
has it after. `if (w == 0.0f) {A} else {B}` -> `if (w != 0.0f) {B} else {A}`:
**565 -> 580 exact, actionable 181 -> 149**. `swaps.py` finds these.

## sec01's D_8028FBEC: per-arm stores, NOT one store at the merge

Ground truth: the ROM has exactly 3 `sb` to D_8028FBEC in sec01, one of them
`sb $zero` at 0x8016B214. A literal-zero store only exists if the C assigns 0
at that point, so the C has a store in EVERY arm (5 of them) and cross-jumping
merges the three that share a tail. Rewriting to a single store at the merge
scored worse (74 -> 78 actionable). What DID help was the if/else restructure:

    if ((D_80290134 & 1) != 0) { ev = 2; m = D_80107CD4; }   /* not defaults- */
    else                       { ev = -1; m = d; ... }       /* then-override */

plus hoisting `D_8028FBFE++` above the 1.4 test. 0x8016B288: 19/19, 11 exact.

## Things that did NOT work (do not retry)

- sec01 0x8016B2C4 as a ternary: gcc emits an extra `j`. bc1tl+annulled is the
  IF form here, not a ternary. (It IS a ternary at 0x8016B1F0 -- test each.)
- sec30 `tm = cond ? x : 5.0`: 121 -> 113 exact. The default-then-override form
  is right; only the 5.0 const load sits early. Scheduling, ~4 rows, unforceable.
- sec05's 16 missing rows: NOT a source bug. Everything through
  `slti $v0,$v0,0x15` is exact (15 rows) and gcc then places the rest +0x87
  words away. `||`-chain and positive-nested spellings are identical/worse.

## State

    8041 rows   5950 exact   374 missing   311 extra
    16 of 39 sections at ZERO actionable rows:
      sec00 03 07 08 09 17 18 19 21 23 24 25 26 28 37 38
    ~168 genuinely-wrong instructions function-wide (REAL, corrected classifier)
    Work concentrated: sec42 128, sec40 77, sec14 70, sec33 66, sec44 61, sec01 56
