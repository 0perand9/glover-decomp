# func_80142A10 — 412/415, re-examined under the corrected sched1 model

The candidate is `func_80142A10_412of415.c`.  Three `lwc1`s of pooled
constants are in the right registers; only their emission order differs:

    ROM     lwc1 $f22, D_80106074   lwc1 $f20, D_80106078   lwc1 $f0, D_8010607C
    ours    lwc1 $f0,  D_8010607C   lwc1 $f22, D_80106074   lwc1 $f20, D_80106078

Everything else in the neighbourhood — `addiu $a0,$sp,0x10`, `la $a1,D_80105FF4`,
`la $s0,D_80297940`, the three `swc1`, the `jal` and its delay slot — is already
identical.

## The old reason was wrong

It was closed as *"sched1 ranks a load by the longest dependency path to the end
of the block; the 607C load feeds three stores so it outranks two loads whose
values are only used after the following calls."*

`priority()` in gcc-2.7.2.x `sched.c` walks **`LOG_LINKS`**, i.e. the insns an
insn depends **on**.  It is the longest path from the block **start**, not to the
end.  All three of these loads read a symbolic address and have no predecessors
at all, so `.sched`'s own trace prints

    ;; insn[ 336]: priority =    1, ref_count =    1     <- D_80106074
    ;; insn[ 339]: priority =    1, ref_count =    1     <- D_80106078
    ;; insn[ 342]: priority =    1, ref_count =    4     <- D_8010607C

**priority 1 for all three.**  Priority does not order them; it cannot.

## The real mechanism

`schedule_block` runs backwards — the first insn taken off the ready list is
emitted last — and `adjust_priority()` promotes any *birthing* insn to
`LAUNCH_PRIORITY` (0x7f000001) at the moment it becomes ready, so it is taken
immediately and planted right in front of its first consumer.  All three loads
are birthing insns: single-set pseudos that are live at that point.

What separates them is therefore only **when each one becomes ready**:

* 336 / 339 (the two locals) have exactly one in-block consumer, the
  anti-dependence from the next call, `jal func_801D2150`.  Going backwards,
  that call is reached first, so both are promoted and taken at once — planted
  immediately in front of the call, i.e. late in the block.
* 342 (the 607C load) has four consumers: the three `swc1` and the same call.
  It only becomes ready after the last of the three stores, and then
  `queue_insn` holds it a further 3 cycles (the load's function-unit
  READY-DELAY), so it is taken much later in scheduling time — i.e. planted
  much **earlier** in the block.

`sched2` runs afterwards with `INSN_LUID` = sched1's output order and with the
birthing promotion disabled (`birthing_insn_p` returns 0 once
`reload_completed`), so all five insns tie at priority 1 and the LUID tie-break
simply preserves what sched1 decided.  Read the tie in `x.i.sched2`:

    ;; ready list at T-74: 357 (1) 355 (1) 336 (1) 339 (1) 342 (1), now 339 336 342 357 355

## Source *can* change it — but not enough

The promotion is source-controllable: `birthing_insn_p` requires
`reg_n_sets[R] == 1`.  Give the two locals a second assignment and the promotion
stops firing, the three stores (priority 3) win the ready list, and the loads
come out in **ROM order**.  Measured: reusing the same two locals for the second
loop instead of reading `D_80106080`/`D_80106084` directly gives

    l.s $f22,D_80106074   l.s $f20,D_80106078   l.s $f0,D_8010607C     <- ROM order

(see `probe_sched1_model.py` case 2 for the same effect in eight lines).

But it trades three wrong words for twelve.  Unpromoted, the two loads fall into
the priority-1 tail group, which sched1 empties in **descending LUID**, i.e.
emits in **generation** order.  The ROM has them *after* `addiu $a0,$sp,0x10` and
`la $a1,D_80105FF4` — the argument setup of `func_801D2150` — so they would have
to be *generated* after that setup.  The setup is generated at the call, and any
statement placed after the call picks up an anti-dependence on it and inherits
its priority 3, which lands the loads between the call groups instead.  The same
squeeze appears a second time in the second loop's preheader, where the ROM's
`addu $s3,$zero,$zero` precedes the two loads — only loop-invariant hoisting puts
insns after a `for`'s own initialisation, and a hoisted load in this block picks
up the priority-3 anti-dependence on the last call and sinks to the block end.

So: **closure survives, with a different reason.**  Order and position are both
reachable, but not simultaneously, and the obstruction is `adjust_priority`
plus generation order in the tail group — not dependency-path length.

Scores for the record (`SEGSCORE=1`, `-O2 -G0`, `as -O1`):

| variant | seg | notes |
|---|---|---|
| `func_80142A10_412of415.c` (as committed) | 412/415 | 3 words: load order |
| same, two constant statements swapped | 412/415 | identical output; sched1 undoes the swap |
| both loops share the two locals (kills the promotion) | 403/415 | load **order correct**, 12 words: load position |
| second loop reads the globals directly, first loop too (both hoisted) | 396/415 | hoisted loads sink to the end of the block |
