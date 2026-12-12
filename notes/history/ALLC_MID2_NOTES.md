# feat/allc-mid2 -- session notes (2026-12-07)

Two functions, `func_80162FF8` (src/code_80162BE0.c) and `func_8014308C`
(src/code_801425D0.c). `func_80143AFC` was reassigned to another branch
before any work was done on it here; nothing below concerns it.

Everything is measured in this worktree. The per-function reasoning is at the
site (`func_8014308C`) or in the near-miss file (`func_80162FF8`); this file
is the parts another function can reuse.

## 1. Results

| function | state | where |
|---|---|---|
| `func_8014308C` | **landed**, 72/72, `make verify` byte-for-byte | src/code_801425D0.c, commit `947e61e` |
| `func_80162FF8` | 1292/1292 **through the link**, held as a pragma for a ruling: it needs `Plane *p = NULL;`, an initialiser nothing reads | `notes/history/nearmiss/func_80162FF8_1292of1292_NEEDS_RULING.c` and `.patch` |

## 2. func_8014308C: the "four source facts" were one

The near-miss file on record (`func_8014308C_premises_tested.c`, removed with
this commit) listed four things the ROM had and no body gave: `beql` at the
second test, `bnel` at the first, the list address re-formed at the loop's
bottom, and the allocation result stored ahead of guTranslateF's argument
loads. It read them as four missing source facts. They are one:

    if (p->unk20 == 0x3C) {
        if (p->unkC8 != NULL) func_80141720(&p->unk1C);
        p->unk1C = func_8013FCDC(0x40, 1, "statMtx");
    } else {
        p->unk1C = 0;
        continue;
    }
    /* the matrix work, behind the if/else */

What that file had right, and what it had wrong:

* **Right: `beql` is reachable**, and it depends on how the source reaches
  the block. The mechanism it gave (find_basic_block and the BARRIER) is not
  the one, though. Traced with an instrumented cc1 (section 4):
  `mark_target_live_regs` scans forward from the branch's fall-through. The
  call's own `a0 = &p->unk1C` kills `$a0`, but further on the scan meets the
  `(use (insn))` marker `update_block` left where reorg took `a0 = m2` away
  into guTranslateF's delay slot, and "any registers set by the underlying
  insn are live" puts `$a0` back. That is the state in every body. The only
  thing that takes it out again is the second method at the end of that
  function: if the scan passed an unconditional jump, the result is ANDed
  with what is live at the jump's target. With the work inside the arm there
  is such a jump (round the else arm, to the loop's bottom, `$a0` dead):
  `beqz`. With no jump, or with the arm's jump landing on the work: `beql`.
* **Wrong: "the loop was at least 62 insns".** loop.c's `move_movables` does
  `threshold -= 3` for every invariant it moves (two places, one per kind of
  move). The threshold starts at 61 here, so the four movables in order face
  61, 58, 55 and 52 (printed from an instrumented loop.c, section 4). The
  address is the fourth: it moves at 52 insns and not at 53. The ROM's loop was one insn longer than the if/else body, not ten,
  and that insn is the arm's jump to the join. **When a note says "the loop
  must have been N insns bigger", count the invariants moved before the one
  in question.**
* **Wrong: "the store went through a second pointer".** sched1 puts the store
  behind the loads only when they share a basic block: the call depends on
  the three argument loads with a latency of 3, so they are queued and the
  two cycles ahead of the call are filled with what is ready, the store
  first (`schedule_select`'s potential-hazard pick). With a label between
  store and loads there is nothing to reorder. No dependence is involved.
* `bnel` needs the clearing store to be a block of its own that only the
  first branch reaches (reorg lifts it into the annulled slot and deletes
  the block). That excludes `if (!= 0x3C) { clear; continue; }` written
  first, where the store is the fall-through.

Measured (cc1-sn0001 `-O2 -G0`; `-O3 -G0` gives the same numbers):

| loop body | built | LCS |
|---|---|---|
| `if (== 0x3C) { alloc; work } else { clear }` | 73 | 61/72 |
| `if (!= 0x3C) { clear; continue; } alloc; work` | 75 | 62/72 |
| `if (!= 0x3C) { clear; continue; } else { alloc } work` | 75 | 62/72 |
| `if (== 0x3C) { alloc } else { clear; continue; } work` | **72** | **72/72**, linked |

The 71/72 body HANDOFF.md describes was not rebuilt. Nothing on record says
what it was, no shape built here or listed in the earlier rounds scores 71,
and the function landed before it was needed.

## 3. func_80162FF8: the other half of `make_regs_eqv`

`notes/history/objects/camera.md` section 2 has it in place. Short form: a copy
`n = T` survives cse as a pseudo of its own when `n`'s last use lies beyond
the path being scanned **or its first reference lies before it**. The notes
on record quoted only the first half, so seven families of source were tried
for a label that would end the path, and none for the simplest reading: the
variable had been assigned before. Flow then has to delete that assignment
for local-alloc to treat the variable as block-local, so it is a store
nothing reads, which is why the function is held and not landed.

The body on record also carried a `goto skip` over the last block. It was
never needed: `else if (unk12C == 0) { ... }` is byte-identical (jump.c
threads the second test of unk12C), and the held body and patch are
goto-free.

## 4. An instrumented cc1 that reproduces cc1-sn0001

`oldgcc/gcc-2.7.2.3` (the stock tree the README's compiler table mentions)
builds a native cc1. Run as

    cc1 x.i -o x.s -O2 -G0 -quiet -w -mgas -meb -mips3 -mcpu=r4000

it wrote the same assembly as cc1-sn0001 for the three bodies of
`func_8014308C` that were diffed (the two near-miss bodies and the landed
one: 0 differing lines once the ` #` header comments and the SN build's
carriage returns are dropped). `-w` because this build crashes printing a
warning. That makes three things cheap that are not under Wine:

* tracing a pass. A copy of the tree with `fprintf`s in `reorg.c`
  (`mark_target_live_regs`, `fill_slots_from_thread`), rebuilt by compiling
  the one file and relinking the existing objects, is what settled the
  `beql` question above in two runs after three rounds of reading the code.
* trying shapes: about 0.1 s a compile.
* `-da` dumps, identical in structure to the SN ones.

It is a finding aid only, and only where it has been shown to agree: on
`func_80162FF8` (floating point throughout) the same build scores 251/1292
where cc1-sn0001 scores 1292, so diff the two compilers' output for the
function in hand before trusting a trace. Every number in a note or a
comment here was re-measured with cc1-sn0001, and the landing is the linked
`make verify`.
The copy used was in the session scratch directory and is not kept; the
recipe is `oldgcc/build272f.sh` plus the flags above.

## 5. Left for the driver

* `src/code_8018A9D0.c` line 323, in the comment above `func_8018B2D4`, still
  says "Contrast func_8014308C, where the ROM's beql is NOT reachable from
  C". It is reachable and landed. Not edited here (outside this branch's two
  files).
* `tools/MATCHING_GUIDE.md` is not this branch's to edit. Sections 2 and 3
  above (the `threshold -= 3` rule, the USE marker in reorg's liveness, the
  first-reference clause of `make_regs_eqv`) belong there.
