# Workspace — func_8016A058

Everything runs through `./w` from the glover repo root. It puts `make` and the
mips binutils on PATH for you (neither is there by default — that is why plain
`make` says "command not found").

    ./w                 list the commands
    ./w ui              start the live viewer -> http://localhost:8765
    ./w score           rebuild + score ("effective" is the length-independent number; see HANDOFF)
    ./w brt             branch rows whose TARGET is different code (real control-flow bugs)
    ./w rank            every section ranked by what is actually fixable
    ./w diag sec42 -v   one section, categorised, with the offending rows
    ./w win LO HI       aligned ROM-vs-ours window
    ./w gaps 8          worklist: missing/extra clusters of >= 8 instructions
    ./w rom             build the REAL rom with this C in place
    ./w verify          build+verify the repo as-is (passes today)

## The loop

1. `./w ui`, open http://localhost:8765
2. Edit `notes/func_8016A058/sections.c`
3. Save. The page rebuilds and reloads itself, keeping your scroll position.

That is a real compile every time: `tools/sn272/cc1-sn0001 -O2 -G0`, linked at
the function's true address (0x8016A058) so branches and %hi/%lo resolve exactly
as the ROM's. Nothing is mocked or masked.

## Reading the page

Left column is the ROM (the target), right is what we compiled. Row colours:

    grey    exact         byte-identical
    yellow  regs/imm      right instruction, wrong register -> allocation
    red     missing       the ROM has it, we don't          -> REAL BUG
    blue    extra         we emit it, the ROM doesn't       -> REAL BUG
    purple  branch len    right branch, wrong displacement  -> NOT a bug
    dim     rodata pool   differs only in the pool offset   -> NOT a bug

The last two matter: **690 of the 1412 rows that used to read as "wrong
registers" are actually these two classes.** Branch displacements fix themselves
once block lengths match, and the pool offset is an artifact of building this
one function standalone — neither is something to chase. The **real problems**
button hides exact rows *and* those two classes.

Orange `±N` next to a branch target = how many instructions our block is too
long (+) or short (-).

## Where the work actually is

`./w rank` (one build, ~3s). 16 of 39 sections are at zero fixable rows already. The remainder
concentrates in sec42, sec40, sec14, sec33, sec44, sec01.

## Building the real ROM

`./w verify` builds and verifies the repo as it stands — it passes, because
`src/code_80165340.c:37` still has the `#pragma GLOBAL_ASM` and the build uses
the hand-written assembly.

`./w rom` swaps the compiled C in for that pragma, builds, verifies, and always
puts the pragma back (even if it fails). Today it **compiles clean** and fails
at link:

    undefined reference to `.L8016DE50'   (main_rdata2c.rodata.s)

That is the jump-table blocker. `jtbl_80107BA8` in rodata is still the original
table of 44 `.word .L8016XXXX` entries pointing at assembly labels; once the
function is C, gcc emits its own table with its own labels. The old table has to
come out of `asm/data/main_rdata2c.rodata.s` and be left to the compiler. (The
function needs 45 entries, not 44 — `D_80107C58` should start at 0x80107C5C.)

Two integration fixes already made: `types.h` is copied to the repo root during
`./w rom` so `#include "types.h"` resolves against the build's `-I.`, and our
`Sub` was renamed `Sub7530` because `code_80165340.c` declares a different
struct by that name.

## Files

    sections.c   39 case bodies — most edits go here
    head_wip.c   dispatch, 0x8016A058..0x8016A874
    tail.c       shared tail at 0x80171480
    types.h      struct layouts
    MAP.md       everything learned so far — read this before changing anything
