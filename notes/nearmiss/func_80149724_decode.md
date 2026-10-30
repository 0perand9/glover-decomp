# func_80149724 (0x80149724, code_80147000 TU) — 11 words, decode in progress

Truth (asm/nonmatchings/code_80147000/func_80149724.s):
```
mtc1 $a2,$f0 / cvt.s.w $f0,$f0 / add.s $f0,$f0,$f14        ; sum BEFORE call, into $f0
addiu $sp,$sp,-0x18 / sw $ra,0x10($sp)
jal func_801C6000 (=sinf)   dS: div.s $f12,$f0,$f12
lw $ra,0x10 / addiu $sp,0x18 / jr $ra / nop
```
Established: (1) the float-addend pair lives with NO spill -> the sum's home IS an
argument/return register; (2) div.s sits in the call's delay slot and its target is
$f12 (the quotient lands in f12, NOT f0 -- the caller's mul reads the value the
sinf return path overwrites, so the argument order/roles need re-derivation from
the actual call-site asm, not the landed extern's arg-order guess); (3) the landed
142A10-era extern `(f32 phase, f32 arg, s32 table)` vs truth's $a2/$f14/f12
pattern implies a signature where the table-int arrives in $a2 (two int slots before
it? or a different arg ORDER than the caller's extern text suggests -- the landed
caller compiles byte-exact either way, its extern TEXT does not pin register order);
(4) sinf == func_801C6000 (per other TUs' externs). Candidates scored: C1
`((float)table+arg)/sinf(phase)` with double-phase: 16 insn (+5: fp callee-save
spills f20/f21 + cvt.s.d $f12 -- double padding; ALL-FLOAT, no-spill forms tried
next); C2 (local t): 15 insn. Frame 0x18, ra@0x10, no callee-saves in truth.
