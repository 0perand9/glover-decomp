# func_8016A058 -- register rows as variable identity; `w varreg`

Workspace `/tmp/opencode/mega/regs/`. Every number is from the scratch harness
(`w`: real compiler, linked at the true address, compared with the ROM).
Nothing in the repository was written, built or verified. "Byte-identical"
between two variants means the md5 of the whole linked `.text` (`w md5x`, own
temp dir).

## Which base each number is on

* **OLD** = the 7640 workspace I was started on (`oldbase_work/base_7640/`).
  Only the tail was touched there before the rebase.
* **NEW** = repository commit 3333b42, same four files as
  `/tmp/opencode/mega/base7709/` (checked with `cmp`), now in `base/`. An
  untouched copy scores 7709 in this harness. `result.patch` is against NEW
  and was checked to reproduce `ws/` from the repo's files.

## Numbers

| | base | `w score` |
|---|---|---|
| start | OLD | `7734 rows, 7640 exact, 82 regs, 3 missing, 3 extra, 6 branch-len, 0 pool, 7640 effective` |
| tail jitter through `lim` (superseded: the merge has the same statements) | OLD | 7658 exact, tail 297/297 |
| rebased, untouched | NEW | `7731 rows, 7709 exact, 22 regs, 0 missing, 0 extra, 0 branch-len, 0 pool, 7709 effective` |
| sec40 | NEW | 7721 |
| + sec03 | NEW | 7727 |
| + sec02 | NEW | **7731** |

Final line, exactly as printed:

    7731 rows, 7731 exact, 0 regs, 0 missing, 0 extra, 0 branch-len, 0 pool, 7731 effective = exact + branches reaching the same code

`w rankreg` (NEW): baseline `sec40 422/434 REG 12`, `sec03 268/274 REG 6`,
`sec02 234/238 REG 4`, everything else exact. Final: all 41 sections exact, 0
REG, 0 fixable (`rankreg.final.txt`, `rank.final.txt`); `w brt`: 0 rows.
md5 of the final `.text`: `582528be9f46`.

## Changes (all in `sections.c`; `tail.c`, `head_wip.c`, `types.h` unchanged)

`exclude.py` re-applies every alternative below to the final file
(`python3 try.py exclude.py`, output in `exclude.out`).

### 1. sec40: no pointer local shared by the two `unkDC` sites (12 rows, 7709 -> 7721)

ROM: `lw $a1,0xDC($v0)` at 0x8016FBC8 (used to 0x8016FBFC), `lw $a0,0xDC($v0)`
at 0x8016FFD8 (used to 0x8016FFFC). Ours: one `cx`, in `$t0` at both.
`w varreg` section (a) on NEW:

    cx (pseudo 88, SI, ours $t0; refs 9, life 25, calls 0, global)
        ROM $a1  5 sites  sec40  8016FBC8 8016FBD0 8016FBD4 8016FBD8 8016FBFC
        ROM $a0  4 sites  sec40  8016FFD8 8016FFDC 8016FFE0 8016FFFC

Allocator fact (`w varreg -v cx`, `varreg.base7709.cx.out`): the one pseudo's
hard conflicts are the union over both uses, `$v0 $v1 $a0 $a1 $a2 $a3`, so
`find_reg` gives it the next register, `$t0`. Two pseudos each take the lowest
register free over their own life. The two temporaries next to it
(`$a1`->`$a2`, `$a0`->`$a1`, four rows) follow with no further change.

| spelling | exact | md5 |
|---|---|---|
| one `cx` at both (NEW base) | 7719 of the final's 7731 | a761ee51d9eb |
| in place at both (**in `ws/`**) | 7731 | 582528be9f46 |
| `cx` at the call only / at the test only / `cx` and a second local | 7731 | 582528be9f46 |
| test through case 42's `xp` | 7721, sec42 857/862 | |

Decided: the two sites are not one variable, and the second is not `xp`.
Undecided: local or in place at each site. I wrote both in place because case
41 writes the same record in place and nothing else in case 40 uses a local
for it; `Ctx *cx` is gone from the section.

### 2. sec03: `h = h + MIN(td / 2.0, 0.5);` (6 rows, 7721 -> 7727)

ROM 0x8016AB34 `div.d $f4,$f2,$f0`: the quotient goes to `$f4` although `td`
dies there and its `$f2` is free; 0x8016AB3C loads the 0.5 into `$f2`. Ours
had quotient `$f2`, constant `$f4`.

Allocator fact, from `.greg`/`.lreg` of both states: the quotient and the
constant conflict with each other and with nothing else relevant, so whichever
`global.c` allocates first gets `$f2`. The quotient is always first (priority
1.0 against 0.6; the constant's live length is doubled by `update_equiv_regs`
because it has a REG_EQUIV note). With the if/else on a local nothing is in
its way. With the conditional inside the addition, fold distributes the `+`
over it and `(f64)h` is converted once ahead of the test (insn 1503 before the
jump; both arms set the same sum). That conversion and the sum are allocated
earlier still (order 43 and 44, the quotient 79, the constant 149), the
conversion is in `$f0` and conflicts with the quotient, all four carry the
preference set `$f0 $f4`, and the quotient takes `$f4`; the constant gets the
lowest register left, `$f2`. I read the order, conflicts and preference sets
in the dump; I did not trace which insn puts `$f4` into that preference set.

| spelling | exact | |
|---|---|---|
| `step = td / 2.0; if (step < 0.5) h = h + step; else h = h + 0.5;` (NEW base) | 7725 of 7731 | sec03 268/274 |
| the same with the quotient written twice, no `step` | 7725 | same md5 as the row above |
| `h = h + MIN(td / 2.0, 0.5);` (**in `ws/`**) | 7731 | |
| `step = td / 2.0; h = h + MIN(step, 0.5);` / `h += MIN(..)` / the `?:` written out | 7731 | byte-identical |

Decided: a conditional expression inside the addition. Undecided: macro or
written out, `step` local or not. `MIN` is the macro the file already uses for
its other clamps; `f64 step` is gone.

### 3. sec02: the quotient is case 42's `w`, not `lim` (4 rows, 7727 -> 7731)

ROM: `sqrt.s $f14,$f12` (0x8016C824), `mov.s $f14,$f0` after the `sqrtf` call,
`div.s $f22,$f14,$f0` (0x8016C84C), `neg.s $f22,$f22`. Ours had the sqrt
temporary in `$f2`.

The quotient is in `$f22` with no call crossed, so it is a variable that
crosses calls elsewhere: `lim`, `hi`, `v2`, `w` are the four in `$f22`. The
temporary decides which. It dies in the division, so `expand_preferences`
gives it the quotient variable's preferences. `w varreg` section (c) on NEW:

    t1774 SF  $f2->ROM $f14 x5  sections sec02
        preferences after pruning: $f2 $f4
        div   into lim (ours $f22, ROM $f22)
        copied to/from $f14 somewhere, so preferring it: *w(ROM $f22) ...
        * = same ROM register as the variable this temporary is tied to

`w` is copied into `$f14` as the second argument of
`func_80147460(sp28.y, w)` (ROM 0x80170FB8 `mov.s $f14,$f22`). With the
quotient in `w` the temporary's pruned preference set in `.greg` is `$f14`
alone and it is allocated there.

| quotient in | exact | |
|---|---|---|
| `lim` (NEW base) | 7727 of 7731 | sec02 234/238 |
| `v2` | 7727 | sec02 234/238 |
| `hi` | 7715 | sec33 546/556, sec02 232/238 |
| a private variable | 7577 exact / 7724 effective | sec02 223/238: one word SHORTER (1 missing, 6 REG), which shifts everything after it |
| **`w`** | **7731** | |
| `w = sqrtf(..); w = w / 4.0f;` or `w = -w; f(w)` | 7718 | sec42 852/862, sec02 235/238 |
| case 42's `w` renamed to `lim` everywhere | 7715 | sec31 284/288, sec01 373/381 |

Decided: sec02's quotient and case 42's length are one variable, it is not
`lim`, and sec02 assigns it once. This corrects the 2026-11-26c report's "the
quotient is the function-wide float": that gave the right `$f22` for the wrong
reason and left the temporary unexplained.

### Undecided, recorded so nobody settles it by score

All byte-identical to the final file (md5 582528be9f46):

* `v2` (case 42) and `hi` (case 33): each its own variable (as in `ws/`), or
  `lim`, or `w`; and `hi` as `v2`.
* sec40: a local at either `unkDC` site. sec03: `step`, `+=`, macro or `?:`.

## Part 1: `w varreg` (`ws/varreg.py`)

    w varreg                 summary
    w varreg -s secNN        restrict to rows in a section (repeatable)
    w varreg -v NAME|PSEUDO  one variable: allocator inputs, order, conflicts, preferences, copies, every site
    w varreg --names         every named local: pseudo, our register, ROM registers

### How it reads our build

It runs as a `bytes.sh` script, so it describes exactly the build that was
scored, and it stops if any of these checks fails:

1. `x.i` is compiled again with `-g -dp -da` into `varreg/`. `-g` makes this
   cc1 emit an SDB record per local (`.def NAME; .val HARDREG; .scl 4`) and
   `.loc` lines; `-dp` appends the insn UID to every instruction; `-da` gives
   the dumps. Check: the instruction text equals the plain build's (5622
   lines here).
2. Name -> pseudo: `expand_decl` gives function-level scalars consecutive
   pseudos in declaration order. The declarations are read from `x.i`, and
   every pair is checked against the SDB register and the `.greg`
   disposition. Here: 72 scalars declared, 64 with a register, all 64 agree.
   I used both methods the brief suggested, one as the check on the other.
   Block-scoped locals cannot be placed by declaration order; they are
   matched by register and nearest line and printed as `~NAME@line` (3 here).
3. Word -> insn: a comment marker goes in front of every instruction line,
   the file goes through `fixup_asm.py` and gas with a listing. Checks: the
   fixed-up file minus markers equals the scored `y.s`, and the object's
   `.text` equals the scored one. 7731 of 7731 words carry a UID.
4. Word field -> pseudo: the pseudos the `.lreg` dump shows in that insn whose
   disposition is the field's register; when two share it, read/written role
   separates them.

ROM side: the alignment `rank_reg.py` uses. Liveness for "never live
together" is rebuilt from `.lreg` (block live-in sets, REG_DEAD/REG_UNUSED)
plus `.greg` conflict lists.

### What it reports

* (a) pseudos whose sites pair with more than one ROM register.
* (b) per call-saved ROM register: which of our pseudos cross calls there, and
  any value that crosses none where ours is in a different register, with the
  non-conflicting variables it could belong to. Values that cross no call and
  are in that register in our build too are counted, not listed (they are
  explained by a preference or by pressure).
* (c) REG rows on temporaries: allocator inputs, pruned preferences, the
  copies and tied first operands, and which pseudos are copied to or from the
  ROM's register. A `*` marks one that shares its ROM register with the
  variable the temporary is tied to. That line is what found item 3.
* A separate list of rows where the ROM has the same registers permuted. On
  OLD it printed 0x8016C578 in sec02, the reversed comparison the other agent
  fixed as a logic error.

Output on the final file is `varreg.final.out` (sections (a), (c): `none`;
`total REG rows: 0`; (b) lists only the undecided same-register groups above)
and `varreg.final.names.out`. Output on untouched NEW is
`varreg.base7709.out`. `varreg.oldbase_7658_earlytool.out` is an early version
on OLD; it flagged `v_02` (ROM `$f2` and `$f22`), `prev` in case 20, `b` in
case 27 and the sec41 temporaries, all since fixed by the other agent.

### What it cannot see

* Rows that do not align (REAL/ADD/REM) have no pairing.
* A ROM variable that is an expression in our source has no pseudo to name.
* (b) shows a register needs an owner, not which one when several fit.
* Two ROM variables spelled as one are caught only if the ROM's registers differ.
* It did not flag sec03: both pseudos there had one ROM register each and no
  copy. (c) said "preference only by conflict/priority order", which was
  true; the fix came from reading the priorities, not from the tool.
* "Never live together" is our build's liveness.
* Reuse: section names come from `ranges.txt`/`probe.py`; head and end are
  derived from the listing. `--asm` and `--func` select another function, but
  `bytes.sh` itself still hardcodes this function's file, address and pool
  address, so the three other functions need their own `bytes.sh` first. I
  did not run it on any other function.

## Changes for the other agent's sections

None are needed now; they are merged in NEW. On OLD, the tail change I
measured (7640 -> 7658) is the same three statements the merge has.

## Constructs I would flag as not obviously original source (not changed)

Lines are in the final `ws/` files. Three have a measured byte-identical
plain spelling, in `NOT_APPLIED_byte_identical_cleanups.patch` (applied
together: 7731, md5 582528be9f46):

| where | what | plain spelling measured |
|---|---|---|
| sec35, sections.c:1061, 1067, 1091 (extern at :146) | `D_8029034C`, `D_80290308` are `D_802902D8.unk074` / `.unk030` declared as their own externs | members: byte-identical |
| sec40, sections.c:1253-1267 | two gotos into the arms of an if/else, locals `t_40`, `df`, `+ 0.0f` | `v_40 = MIN(MAX(t, 0.0f), hi - lo) + lo;` byte-identical (`lo + MIN(..)` is not: 432/434) |
| tail, tail.c:140-154 | triple-nested clamp with a redundant re-test, locals `tt`, `n` | `(s16)MIN(MAX(0.0f, -unk068 * 15.0f), 128.0f)` as the argument: byte-identical |

Not measured, listed only:

* sec44, sections.c:2197: `pick` is read with no assignment on the path where
  the first test fails and `D_8029020C == NULL` (assigned only at :2177, :2181).
* sec01, sections.c:1553, 1570, label at :1579: two gotos; `ev` (:1487,
  assigned :1526, :1540, :1572, stored :1578).
* sec04 -> sec30, sections.c:576 -> :465: goto into another case's body.
* sec20, sections.c:1178-1179: `chg = prev != 3; if (chg)`, a single-use flag.
* sec02, sections.c:876: `(ec = D_801EC740) == 1` in a condition, stored at the end.
* Range tests as unsigned subtraction: sections.c:494 (sec22), :623 (sec09), :863 (sec02).
* Locals holding a literal: `lim = 131.0f` (sec40 :1279, used twice), `k = 13.0f`
  (sec40 :1286, two calls; it is what gives `lim` its `$f20` conflict),
  `t = 1.0e1f` (tail.c:35).
* sec03, sections.c:1466: `dy`, single use; its comment says it is there to
  force evaluation order.
* Pointer locals: `fp` (tail.c:32, 57; its own comment says it should go),
  `vl` (sec35 :1077), `sfx` (head_wip.c:139), `hs` (sec42 :1979), `ve`
  (sec44 :2221), `Vec3 *vp`/`vq` blocks (sec34 :792, sec44 :2213, :2222) and
  the `VSUB42` macro (:1868).
* `(&D_8029F398[i])[1].x` and `(&D_8029F398[pick])->x`: sections.c:2174-2176, 2188-2190.
* Raw-offset casts: sections.c:1229, 1245, 1272, 1328 (sec40), 1971-1972, 2096
  (sec42), `*(s32 *)D_801EEBD4` :1292, `(Plane **)` casts :793, :1590, :1610-1626,
  `(Scene *)`/`(Rec *)D_80290000.unkC8` :1274, :1310, :1326-1327.
* Scalar externs at addresses inside declared objects: 17 symbols inside
  `Gbl D_80290000`'s declared extent (0x8029007C .. 0x802901C4; e.g.
  `D_802901B0` head_wip.c:95, `D_80290134` sections.c:357, `D_802900F0`
  :383), and `D_8028FBE4`, `D_8028FBE8`, `D_8028FBF0`, `D_8028FBF6` inside `Tmr`.
* Declared and unused: `sg`, `r` (sec40 :1215-1216), `rad`, `vy` (sec14
  :1339-1340), `best` (sec01 :1480); `wire.py:114` adds `Vec3 z1; f32 z2[2];`
  marked PROVISIONAL to make the frame size.
* sections.c:121 `extern s32 D_80107F4C_;`, the duplicate extern lines
  (:67-73 against :91, :171-172), and the pool externs the header says are unused.

## Not verified

* No ROM build, no `make verify`; the repository is untouched.
* The harness compares `.text`; "0 pool" is its row class, I did not compare
  `.rodata` bytes separately.
* Pass statements come from reading `global.c`/`local-alloc.c` and this
  compiler's own dumps, then measuring the prediction. I did not instrument
  the compiler or use the `gccdbg` build. Open inside that: the origin of the
  `$f4` preference in sec03.
* sec02 now ties a case 2 value to a case 42 variable on register evidence
  alone; I did not study what either case does.
* The flag list is from grepping and reading, not a full audit of 2,300 lines.
* `varreg.py` was run on this function only.

## Files

    ws/                       final state; ws/varreg.py, ws/md5own.py are new
    result.patch              diff -u base/ ws/ (sections.c only differs), against NEW
    NOT_APPLIED_byte_identical_cleanups.patch   the three measured plain spellings, relative to ws/
    sections.final.c          copy of ws/sections.c
    base/                     NEW (3333b42)      oldbase_work/   OLD base and my tail diff on it
    w                         harness; added `varreg` and `md5x`
    try.py, exclude.py, exclude.out             variant runner and the exclusions on the final file
    probes/                   the variant sets used on the way (v40, v03, v02*, v40g, vtail, v35, vall)
    varreg.final.out, varreg.final.names.out, varreg.base7709.out, varreg.base7709.cx.out,
    varreg.oldbase_7658_earlytool.out
    score.final.txt, rankreg.final.txt, rank.final.txt, brt.final.txt
    dump/                     `w dumps` of the final state; varreg/ holds the tool's own -g dumps
