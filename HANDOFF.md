# Handoff — Glover (USA) matching decompilation

State as of `7d4b41b`. Written for whoever picks this up next.

## The contract

The build must reproduce `baserom.z64` exactly. `make verify` is the only
authority. Two rules govern what may land:

1. **Nothing is committed unless `make verify` reports byte-for-byte
   identical.** A function that scores 246/247 keeps its `#pragma GLOBAL_ASM`
   and is reported as a near-miss. This is not negotiable and has been applied
   consistently — several complete, plausible functions are sitting unmerged
   because of it.

2. **Byte-exactness is necessary but not sufficient. The C must be plausible
   recovered source.** Four byte-exact functions have been *rejected* for
   reaching their match by means the original author would not have written:
   - `func_80184FC0` — 203/203 only by branching on an uninitialised local to
     act as a cse barrier. Preserved on `feat/parser-nearmiss` (`3701637`) if
     that judgement is ever reversed.
   - `func_8014D3AC` and others — 73/73 only by declaring a scalar as
     `extern u8 x[]` and reading `[0]`, purely to flip gcc 2.7's
     `MEM_IN_STRUCT_P` aliasing bit. Decisive evidence it is wrong: the
     neighbouring `func_8014BE1C` matches 142/142 with the *plain scalar* and
     only 107/142 with the array form. The ROM contradicts itself under one
     declaration, so the array spelling is a lucky wrong answer.

   Forbidden: uninitialised reads, dead branches, no-op constructs to steer the
   register allocator or defeat cse, scalar-as-array to flip aliasing,
   pre-reading constants into locals to move a load.

## Where it stands

```
ROM      sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4   IDENTICAL
coverage 9.28% of code (assets excluded)
pragmas  25 function pragmas, of which 2 are permanent (data, not code)
```

(The 10.95% previously quoted here was inflated: tools/progress.py expected a
size header on each nonmatching .s that splat's C-segment output does not
emit, so pragma'd asm inside C files was silently counted as decompiled and
the number never moved when a function graduated. Fixed at `7d4b41b`+; the
tool now sizes pragmas from the linker map. 9.28% is the honest figure for
the same tree.)

Clusters carved and their remaining pragmas:

| file | remaining | notes |
|---|---|---|
| `code_80139D70.c` | 0 | boot chain + game main thread |
| `code_80145680.c` | 0 | |
| `code_8014F400/F510/FE88.c` | 0 | |
| `code_8017F25C.c` | 1 | `func_801802D8` is ASCII data — **permanent** |
| `code_801802E0.c` | 0 | |
| `code_8015B524.c` | 1 | `func_8015C34C` is 4-byte filler — **permanent** |
| `code_801425D0.c` | 6 | model/actor asset loading |
| `code_8014A5C0.c` | 11 | sprite/HUD |
| `code_80181A40.c` | 6 | level/object script parser |

## Recently landed

**`func_80182090` (905 insn, parser) — matched 905/905 and merged**
(`7d4b41b`). The 895/905 state lost to the session-limit kill was recovered
from the dead agent's scratchpad; the last 8 words were a register-preference
tell: `func_8018B44C` actually takes the group pointer as an argument (it
reads `$a0` — doubly-linked-list unlink plus counter decrement). Three new
codegen facts from this work are now in tools/MATCHING_GUIDE.md (arg-register
copy-preference diffs, interior array aliases behind shifted `%lo` constants,
rodata chunk order around a switch). Note `D_802996E8 = &D_802993E8[1]` and
`D_80108CAC` were added to hardcoded_syms.txt. The `func_8014ED9C` work from
the same dead batch has since been recovered and is **not** a near-miss: its
best candidate scores 303/380 with the wrong length
(`notes/nearmiss/func_8014ED9C_303of380.c`). Treat it as untouched work.

## Do these next, in this order

**1. `code_801425D0` rodata ownership — DONE, merged `92ad715`.** The TU owns
`0x80105F74–0x801060E3` (evidence: the pool runs in exact first-use order
across `func_80144F0C` then `func_80145298`, two undeduplicated repeats, `0.1`
at the 4-byte-aligned `0x801060DC`). The declaration is now on main.

  Both functions it was meant to unblock have since been re-measured against
  current main. Their candidates live on `feat/nearmiss-candidates` in
  `notes/nearmiss/` — score them with `tools/try_match.sh`, do not rebuild them.

  - **`func_80144F0C` — 205/211, and it is the best remaining target.** The
    description of this function in the previous handoff was wrong on both
    counts: it was never at 209/211 on this tree (the file named there scores
    195/211), and the gap is not a 2^31 float→unsigned constant — there is no
    such constant in the diff. The 16 diffs were a six-word `mfc1`/`lhu` group
    and five words at each of two `idx[i][j]` address computations. Two facts
    (both now in MATCHING_GUIDE) closed ten of them: landing each call result
    in an `s32` temp before the `+=` moves the `mfc1` scratch register to
    `$a0`, which kills the six-word group outright, and the outer-loop
    `addiu $s5,$s5,6` proves `idx` is `s16 (*)[3]` indexed `[i][j]` rather than
    a flat array, which takes each index site from five words to three. What is
    left is **6 words, three at each of the two index sites**. The most informative candidate is
    `func_80144F0C_201of211_exactshape.c`: every one of its 211 instructions
    is correct and only `$v0`/`$v1` are swapped in ten of them, which pins the
    remainder to a single local-alloc tie between the base-pointer quantity and
    the `j*2` quantity. An 18-way sweep (index form × access spelling × temp
    shape) plus twenty hand-written variants produced nothing above 205; the
    two shapes that reach it fail differently, so both are kept.

  - **`func_80142A10` — 412/415, recovered, and the last 3 words look
    unreachable.** The 412/415 state lost to the session-limit kill was
    recovered from the dead agent's scratchpad and reproduces on current main
    (`notes/nearmiss/func_80142A10_412of415.c`). The previous handoff's
    diagnosis — "FP-register assignment for three pooled constants, revisit
    `extern const f32` vs `extern f32`" — is wrong. The registers are already
    right: `D_80106074`→`$f22`, `D_80106078`→`$f20`, `D_8010607C`→`$f0` in
    both builds. The only difference is the *order* in which the three `lwc1`s
    are emitted: the ROM has 6074, 6078, 607C; we get 607C first. All four
    const/non-const combinations were tried and none of them moves it, as did
    eight placements of the two statements that read the constants. The cause
    is sched1 priority (see MATCHING_GUIDE): the 607C load feeds three stores
    in the same block, which lengthens its dependency path and ranks it ahead
    of the two loads whose values are only used after the following calls.
    Source order cannot override it — the pre-sched RTL *does* flip when the
    statements are swapped, and sched1 puts it back. Same intractable class as
    `func_801857D4` and `func_8014B8F8` unless someone finds a source shape
    that shortens the store chain.

**2. `func_80186420` (1033 insn, parser).** Untouched, unblocked, the largest
remaining function.

**3. The HUD remainder** (`code_8014A5C0`, 11 pragmas). `func_8014ED9C` and
`func_8014E8B4` were blocked on splat mislabelling their constants; that is
fixed (see `symbol_addrs.txt`). The rest are register-allocation ties and
cross-jumping.

## Closed questions — do not re-litigate

- **`func_8014308C`** — 71/72, one bit: ROM has `beql`, cc1 emits `beqz`. Proven
  unreachable from C. The adjacent `bnel` matches because *its* annulled store
  would clobber on the fall-through; here the slot register is reset by the
  `jal`'s own delay slot, so cc1 proves annulling unnecessary.
- **`func_801877C0`** was closed at 818/825 *until* rodata ownership landed,
  then matched 825/825. Its constants were its own compiler pool. This is the
  pattern: if the remaining diff is register *names* around FP constants,
  suspect pool ownership rather than grinding on source shape.
- **`func_801857D4`** — 754/787. The C cannot reach both the hoisted load and
  the unfilled delay slot; the instruction multiset is right either way.
- **`func_8014B8F8`** (HUD, `code_8014A5C0`) — a `try_match.sh` **FULL MATCH is
  a trap here**. The candidate in the 05:xx scratchpad
  (`func_8014B8F8_final.c`, -O2) assembles to 166/166 modulo relocs, and its C
  is clean, plausible source — a `WidgetAnim` at Widget+0x24 plus two
  `step8`/`step16` inlines. Integrated into the TU (adopting `WidgetAnim`,
  which only touches sibling `func_8014B7F0` via same-offset field renames and
  keeps it byte-exact), a full `make verify` is **2 bytes off**: two internal
  `j` in the shared divide-by-`(frames-1)` block target the `nop` at
  `0x8014B998` in the ROM but the `div` one instruction later at `0x8014B99C`
  in our build. Every one of the 166 instructions is byte-identical; only the
  26-bit target field of those two jumps differs, which `try_match` cannot see
  because it treats jump targets as relocations. This is a cc1 jump-optimiser
  cross-jump-extent / delay-slot decision (does the merge label sit before or
  after the scheduling nop), same intractable class as `func_801857D4`. Do not
  re-attempt from a standalone full-match without a linked `make verify`.

## Things that will bite you

- **A failed `make split` can still produce a green `make verify`**, because
  verify reuses stale artifacts. Always check the split's exit status
  separately. Anything touching `glover.yaml` must be verified from
  `rm -rf asm && make split && make verify`. It cuts the other way too: `main`
  at `d441829` was found with an `asm/` missing
  `code_8014A5C0/func_8014B8F8.s`, so `make verify` failed on a commit that is
  in fact byte-exact. **Before believing a red verify, re-split from scratch.**
  The commit verified clean immediately afterwards.
- **`git` does not always name every file it left conflict markers in.** After
  a merge, grep every tracked file for markers rather than trusting
  `git status`.
- **`try_match.sh` assembles but never links.** It now reports undefined
  symbols, but a construct can still relocate to the right address for the
  wrong reason — the successful link is the evidence, not the harness score.
- **Agents must generate their own split** inside their worktree (`ln -s`
  `baserom.z64` and `tools/sn272`, then `make split`). Sharing the primary
  `asm/` means one agent re-splitting destroys it under the others. The
  Makefile's `PYTHON` default is relative and resolves wrongly in a worktree —
  pass it absolutely.
- **A 4-byte-aligned double means the *assembler* pooled a literal**, because
  cc1 always 8-aligns its own. Three mislabelled constants have been found this
  way (`D_801060DC`, `D_8010659C`, `D_801065CC`/`D_801065D4`). Expect more.

## Method that works

To find a translation unit: map the rodata symbols each function references,
then grow the function set until nothing outside it references anything inside
its rodata range. This converges in one or two rounds.

It does **not** always settle the boundary — twice it was underdetermined. The
tiebreakers, in order of reliability:
1. **Optimisation level.** An `$fp` frame with args spilled to stack is `-O0`;
   values held in `$s0-$s7`/`$f20+` across calls with no `$fp` is `-O2`. A
   different optimisation level cannot be the same object. This ROM genuinely
   contains both, in adjacent files — verify, never infer from a neighbour.
2. **`$Revision:` rcsid pairs.** Every source file emits an unreferenced
   12-byte build stamp plus two `$Revision:` strings at the head of its own
   `.rodata` run, always 16-byte aligned, `0x30` bytes before the next file's
   first literal.
3. **A string referenced at the same address by two functions.** One literal
   means one copy per object, so both functions are in one TU.

`tools/MATCHING_GUIDE.md` has the codegen idioms. Read it before writing any C.

## Unmerged branches

- `feat/parser-nearmiss` — 2 commits. `ec45968` is merged; `3701637` is the
  rejected uninitialised-variable `func_80184FC0`. Kept deliberately.
- `feat/model-load-rest` — 1 commit, documentation only (`9774426`), recording
  that the cluster owns a rodata block. Worth merging with item 2 above.
- `feat/nearmiss-candidates` — 1 commit, `notes/nearmiss/` only: the candidate
  C for `func_80142A10` (412/415), `func_80144F0C` (205/211 two ways, plus the
  201/211 exact-shape one) and `func_8014ED9C` (303/380), with a README giving
  each score and what is left. Deliberately not merged: none is byte-exact, so
  none may enter `src/`. It exists because two of these were lost once
  already — an agent is killed at its session limit and everything in `/tmp`
  goes with it. **Put a near-miss on this branch rather than in `/tmp`.**

Everything else is fully merged; the `worktree-agent-*` branches are artifacts
and can be deleted.

---

# The workflow

Work is done by subagents that each own a git branch in an isolated worktree.
The driving session dispatches, relays between them, merges, and verifies. This
is what the `feat/*` branches and `.claude/worktrees/` are.

## Repo layout

Tracked: `src/`, `include/`, `tools/` (the Python and shell tooling only),
`Makefile`, `glover.yaml`, `linker_scripts/hardcoded_syms.txt`,
`linker_scripts/symbol_addrs.txt`, `shell.nix`.

Gitignored, and must stay that way: `baserom.z64` (the user's own dumped
cartridge), `asm/` `assets/` `linker_scripts/glover.ld`
`linker_scripts/undefined_*_auto.txt` (all generated by `make split`),
`build/`, the vendored period toolchains under `tools/` (~62 MB of binaries),
and `.claude/` (agent worktrees — they are checkouts of this same repo, not
content belonging to it).

## Dispatching an agent

Use the Agent tool with `isolation: "worktree"`. Each agent gets its own
checkout and cannot disturb the others. The brief must contain:

1. **Setup.** The worktree is missing everything gitignored, so:

   ```
   ln -sfn "$PRIMARY/baserom.z64" baserom.z64
   ln -sfn "$PRIMARY/tools/sn272"  tools/sn272
   nix-shell "$PRIMARY/shell.nix" --run \
       'make PYTHON=/path/to/venv/bin/python split'
   ```

   with `PRIMARY=/path/to/glover`. `shell.nix` is tracked —
   leave it alone. **Every agent generates its own split.** Symlinking the
   shared `asm/` means the first agent to re-split destroys it under all the
   others; generating locally also caught a reproducibility bug that a shared
   stale tree had been hiding.

2. **The absolute `PYTHON`.** The Makefile default is `../.venv/bin/python`,
   which resolves to `/tmp/.venv` inside a worktree. Pass it explicitly.

3. **`git add` prohibitions.** Commits contain only `src/*.c`, `glover.yaml`,
   `Makefile`, `linker_scripts/hardcoded_syms.txt`,
   `linker_scripts/symbol_addrs.txt`.

4. **Both rules from the contract above**, stated in full. Agents have reached
   byte-exact output by disallowed means more than once; they stop when told
   plainly that such a result will be rejected at merge and the work wasted.

5. **Everything already known about their targets** — prior best scores, what
   was ruled out, which obstacle each is blocked on. Four separate agents
   independently rediscovered the same codegen facts before those went into
   `MATCHING_GUIDE.md`; that was expensive.

6. **"Commit whatever is byte-exact before you stop."** Agents killed mid-run
   lose everything uncommitted. Two near-complete functions were lost this way.

Agents may spawn their own subagents; that works well, one per function.

## Merging

Never fast-forward blindly. The procedure, in order:

```
git merge --no-commit --no-ff <branch>
git status --short | grep -E '^(UU|AA)'          # git's own report
git ls-files | xargs grep -l '^<<<<<<< \|^>>>>>>> '   # and verify it
```

The second check is not redundant: git has left conflict markers in a file it
did not name in its summary, which then broke a `make split` while `make
verify` still reported OK from stale artifacts.

Then resolve, and verify:

```
../.venv/bin/python -c "import yaml; yaml.safe_load(open('glover.yaml'))"
rm -rf asm assets linker_scripts/glover.ld linker_scripts/undefined_*_auto.txt build
../.venv/bin/python -m splat split glover.yaml   # CHECK THE EXIT STATUS
nix-shell shell.nix --run 'make verify'
```

A clean split is mandatory for anything touching `glover.yaml`, and the
split's exit status must be tested separately from verify's.

## Conflicts, in practice

Nearly every conflict has been **additive**: two branches appending extern
declarations or typedefs at the same anchor. Keep both sides and drop
duplicate declarations (check they agree first — twice they differed only in a
parameter name, which is compatible).

Two that are not additive and need judgement:

- **A branch that forked before a function landed will re-pragma it.** If HEAD
  defines a function the branch still has as `#pragma GLOBAL_ASM`, HEAD wins.
- **Two branches fixing the same bug differently.** Take one, drop the other
  entirely — do not keep both. This happened with the 8-byte `_imp_??_` blob
  (one added a segment, one moved the next segment's start) and with the
  FP-multiply hazard rule.

After a type rename during integration, check that sibling typedefs were
updated too: `integrate.py` renames a colliding type but a struct captured
earlier can still point at the original, which compiles fine when the two
happen to share the fields in use and silently picks the wrong layout when
they do not.

## Branch hygiene

After merging, release the worktree and delete the branch:

```
git worktree remove --force .claude/worktrees/agent-<id>
git worktree prune
git branch -d feat/<name>            # -D for a branch with no commits
```

The `worktree-agent-*` branches are artifacts of the isolation mechanism and
can be deleted freely. Keep a branch only if it holds work deliberately not
merged — currently `feat/parser-nearmiss`, for the rejected `func_80184FC0`.
