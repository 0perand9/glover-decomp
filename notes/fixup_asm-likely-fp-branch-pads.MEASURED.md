# notes/fixup_asm-likely-fp-branch-pads.patch -- measured (2026-12-07)

The patch file's own header says "NOT APPLIED AND NOT MEASURED". It is still
not applied. This is the measurement its last paragraph asks for, made for
`func_801B1B4C` (src/code_801AE510.c), the first function to reach one of its
nine sites. `tools/fixup_asm.py` in the tree was not touched: the patch was
applied to copies.

## What was measured

Tree: `feat/allc-high` at the commit that adds this file (all objects of a
from-scratch split and build, `make verify` OK).

1. **0 of 168 objects change.** Every `fixup_asm.py` command of a
   from-scratch build (168, read back from the build log, each with its own
   per-object flags) was replayed twice on the same `build/**/X.raw.s`: once
   with `tools/fixup_asm.py`, once with a copy that has the patch applied
   (`patch -p2`, applies cleanly). The two outputs are byte-identical for all
   168. (Comparing against `X.fixed.s` instead reports
   `src/code_80133E60` -- that is the Makefile's separate `.comm` -> `.lcomm`
   sed, not this patch.)
2. **The function is exact with it and short without.** The candidate in
   `notes/nearmiss/func_801B1B4C_191of191_NEEDS_FIXUP_RULE.c`:
   `tools/try_match.sh` 190 built / 191 with the tool as it stands; 191/191
   with the patched copy.
3. **The linked ROM is identical.** A scratch copy of the whole tree
   (`asm/`, `assets/`, `src/`, `include/`, `tools/`, `linker_scripts/`,
   `Makefile`, `glover.yaml`) with the patch applied to ITS
   `tools/fixup_asm.py` and the candidate body in place of the
   `func_801B1B4C` pragma: `make verify` from an empty `build/` reports
   "OK  build matches baserom byte-for-byte".

## The site

`0x801B1C0C`, the MIN of the function's last factor:

    ROM   c.lt.d $f4,$f0 / nop / mul.d $f0,$f2,$f0 / bc1fl +3 / nop / nop / mul.d $f0,$f2,$f4
    cc1   c.lt.d $f4,$f0 /       bc1fl L / mul.d $f0,$f2,$f0   /       mul.d $f0,$f2,$f4
    tool today:  c.lt.d / nop / bc1fl / mul.d (slot) / nop / mul.d     (no hoist: one word short)
    with patch:  c.lt.d / nop / mul.d / bc1fl / nop / nop / mul.d      (the ROM)

So the patch's model holds at this site: the mul->mul pad was decided on the
stream as cc1 wrote it and stays behind the emptied slot. The thing its header
flags as not modelled -- pass 1b adding a pad of its own in front of the
hoisted multiply -- does not arise here (the instruction ahead of the compare
is a `cvt.d.s`).

## What this does not cover

The other eight sites (func_80112F80 x4, func_801170DC x4) are in files this
branch does not own and were not built. The patch's second half, the same pad
at an INTEGER likely branch, has no site in the ROM and stays an
extrapolation; nothing here tests it.
