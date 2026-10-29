# Section-fixing agent workflow (func_8016A058, Glover decomp)

You are refining ONE case body (`secNN`) of func_8016A058 (0x8016A058..0x80171920,
44-slot switch on `D_802902D8.unk0D4->unk04`) so it compiles (gcc 2.7 / sn272 cc1,
-O2 -G0) to the same instruction SCHEMA as the ROM section. You work in your own
directory W (given in your prompt), a copy of the shared toolkit. NEVER modify
anything under /path/to/glover or the shared mon/ directory.

## Setup (do this first)

    for _d in /nix/store/*-mips-unknown-linux-gnu-binutils-2.46/bin; do [ -d "$_d" ] && PATH="$_d:$PATH"; done; export PATH
    cd glover        # ALL commands run from here

## The loop

1. Extract + score your section (probe = preamble externs + your one function):

       read CF LO HI < <(${PYTHON:-python3} W/probe.py secNN)
       bash W/build.sh $CF W/secdiff.py asm/nonmatchings/code_80165340/func_8016A058.s $LO $HI

   (QUIET=1 env for score only.) secdiff prints `schema X/Y (target N insn, Y after
   frame filter; built M/Z)`. GOAL: Z == Y and X as close to Y as a probe allows.

2. Read the ROM asm for your range:  `bash W/sec.sh <LO> <HI>`  (ignore the label
   dump after the last real instruction).

3. Read the Ghidra pseudocode for your case: `python3 W/gsec.py <caseNumber>`
   (it is a structural aid, NOT source: globals are unnamed DAT_*, types wrong).

4. Edit YOUR function body in W/sections.c (only the `void secNN(void)` function
   and, if needed, the extern preamble / W/types.h). Re-run step 1. Repeat.

## What the probe can and cannot match

- Register NUMBERS, frame layout, prologue/epilogue: wrong by construction,
  already masked by secdiff. Do not chase them.
- A real body ends `j func_80171480; nop`; your probe `return`s: 2 words short
  per exit point, and a trailing diff at the end is expected. One exit's worth
  is normal residue; do not fight it.
- Cross-case arms: some sections branch into ANOTHER case mid-body
  (0->38, 4->30, 5->39, 6/16->30+42, 7->20+17, 11->39, 23->17, 26->42, 28->8,
  31->17, 36->40, 44->36). Write the arm's SETUP code (the loads/stores the ROM
  does before the jump), then `/* TAIL-> case NN at 0xADDR */ return;`. The
  jump itself becomes a goto at assembly time.
- Everything else IS matchable in a probe: opcode sequence, control-flow shape,
  struct offsets, immediates, call arguments, float vs double arithmetic.

## Case number <-> section

sec01 serves cases 1 and 29; sec16 serves cases 6 and 16. Everything else
secNN = case NN. For gsec.py use the case number (for sec01 read case 29 —
case 1's entry in ghidra.c is empty/shared; for sec16 read case 16).

## Hard rules (a "match" that breaks these is a FAILURE — HANDOFF.md rules)

- FORBIDDEN: uninitialised reads, dead branches, no-op constructs to steer the
  allocator, declaring a scalar as `extern u8 x[]` to flip aliasing,
  pre-reading constants into locals to move a load, a single-use local holding
  a literal added only because it scores better.
- Every D_8029_03xx "global" is a member of `Scene D_802902D8` (see W/types.h).
  NEVER declare one as its own extern. D_802903AC=.unk0D4, D_802903B0=.unk0D8,
  D_802903B4=.unk0DC, D_802903A8=.unk0D0, D_80290300=.flags, D_8029030C=.unk034,
  D_80290330=.unk058, D_80290334=.unk058.y, ...(offset = addr - 0x802902D8).
- Struct edits in W/types.h: NEVER change sizeof() of Seg, Rec, Pad190, SfxSlot
  (guarded by negative-array asserts); put new fields at their true offset and
  keep pads consistent. Note every struct change in your final report.

## Codegen idioms (read tools/MATCHING_GUIDE.md sections "-O2 idioms",
## "What invalidates a cached global load" when stuck; these recur):

- `cvt.d.s` + `c.xx.d` against an 8-byte rodata constant = the C compares a
  float to an UNSUFFIXED double literal (`x <= 0.92`). `c.xx.s` with a 4-byte
  constant = `f` suffix (`0.92f`). Rodata values: grep asm/data/*.rodata.s for
  the D_801xxxxx symbol.
- Address materialised once (`lui+addiu` = la) then the SAME word loaded twice
  into two regs = the global is a MEMBER OF AN AGGREGATE (MEM_IN_STRUCT_P loses
  the fixed-scalar cse exemption). Plain scalar spelling folds to ONE load.
  `Gbl D_80290000` in types.h exists for the 0x80290094/0xA8 pointers.
- A store through any pointer, or ANY byte store through a pointer, kills
  cached global loads (the byte store kills the whole cse table) -> the ROM
  reloading a global after such a store is the C reloading it naturally.
- Two identical address computations in one basic block ALWAYS merge; if the
  ROM did not merge, the addresses were different symbols/objects.
- f32 passed as the 3rd+ arg travels in a GPR via lui/ori, not the pool.
- `(f32)` casts of f64 expressions cost cvt.s.d; watch where the ROM converts.
- s16/u8 fields loaded with lh/lbu + used in arithmetic show sll/sra pairs
  only when the C type is narrower than int at that point.

## Finishing

When schema is converged (or you are truly stuck), write:
- W/final_secNN.c : the complete final `void secNN(void) { ... }` function
  exactly as it should appear in sections.c.
- W/report_secNN.md : final schema score; every extern you added/changed;
  every types.h change (exact diff); remaining diffs and WHY each is probe
  residue (return-vs-j, allocation-only) or unresolved; anything you learned
  that other sections will need.
Return a short summary as your final text: score before -> after, files written.
