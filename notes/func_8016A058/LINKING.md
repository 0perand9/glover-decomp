# Linking func_8016A058 into the real ROM

**LANDED 2026-11-26.** The recipe below was executed (steps 1-5 and 7; step 4
by a commented placeholder line for `D_80290000` in `symbol_addrs.txt`, under
the owner ruling recorded in HANDOFF.md).  `linked.sh` needs the function to
still be a pragma and no longer runs against this tree.  Kept as the record
of how the link was made possible.

Dry run of 2026-11-26, on `feat/mega-link` (forked from `main` @ 3c125e6). The
function does not match yet, so nothing here is a landing; what is here is the
mechanics, a re-runnable linked comparison, and the list of what differs
between the standalone harness and the real build.

    sh notes/func_8016A058/linked.sh             # or ./w rom       ~1.5 min
    sh notes/func_8016A058/linked.sh --resplit   # landing-day order ~5 min

Both work from any checkout that has been split. Nothing is left swapped: the
source and `hardcoded_syms.txt` are restored on every exit path and the swapped
object, ELF and ROM are deleted. Artifacts are in `build/linked/`.

## Result

The whole ROM links with the wired C in place of the pragma.

    ROM vs linked build                                    differ    of
      TEXT  func_8016A058  0x8016A058..0x80171924          4017    7731 words (positional)
      POOL  its literals   0x80107B90..0x801081DC            33     403 words
      ELSE  the rest of the 8 MB image                        0   bytes
    linked build vs standalone build, same source
      text                                                    0    7730 words
      pool                                                    0     403 words
    ./w score on the LINKED function: 7750 rows, 7342 exact, 199 regs,
      20 missing, 19 extra, 170 branch-len, 0 pool, 7494 effective

* **ELSE is zero.** Every byte outside the function and its pool is the ROM's,
  including the 34 other functions of the object and all their literals.
* **POOL.** The pool sits at its ROM address and is the ROM's length. All 33
  differing words are jump-table entries (17 of 45 in the table at 0x80107BA8,
  all 16 in the one at 0x80107F50), and each differs by 4 or 8: they are code
  addresses, and the code is short. Every float and double literal and the
  "Blur" string are byte-identical to the ROM.
* **TEXT** is counted word against word, so the one-word deficit ahead of the
  tail costs every absolute `j` behind it; 4017 is not a progress number. The
  LCS-aligned score of the linked function is the last line, and it is exactly
  what `./w score` prints for the standalone one.
* The same numbers come out of `--resplit`, where the swap is made first and
  the split and build are done from scratch with the function already C.

The function is one word short of the ROM (30920 bytes against 30924). In a
real link that slides everything behind it: without compensation the run
reports 411,216 bytes differing in 97,832 ranges outside the function, and
1133 function words differing from the standalone build, all of it one
4-byte slide (`--no-pad` shows this). `linked.sh` therefore appends zero bytes
to the function, and to its pool, up to the ROM's lengths, when the C is
short. The pad is a measurement device, emitted from `build/linked/`, and is
not written when the lengths are right. If the C is ever LONGER than the ROM
nothing can compensate; the script says so and the ELSE bucket is then noise.

## Is the linked code the standalone code?

Yes: 0 of 7730 text words and 0 of 403 pool words differ, in both modes. So the
claim in HANDOFF.md ("the standalone harness == the real build") is now
measured rather than argued from the flags. What does differ between the two
builds, and why none of it reaches the bytes:

| difference | effect |
|---|---|
| The real TU holds two other C functions (`func_80165340` ahead, `func_80176C3C` behind) and 32 pragma'd ones | none. cc1's `$L` labels and fixup_asm's `$FP` pool labels are numbered file-wide, so their names differ; no instruction or literal does. |
| The real TU's own declarations (`D_801EEC44`, `Sub`, `Top`, `D_802903B0`) are in scope | none: no identifier is shared with the workspace's source (`Sub` was already renamed `Sub7530`). See "Reconciliations" for what that hides. |
| Pool placement: standalone pins a private `.rodata` at 0x80107B90; in the link the pool is at offset 0x480 of the object's 0xE60-byte `.rodata` | none. Both bases are 8-aligned, so the `.align 3` cc1 writes ahead of each jump table pads identically. The pool is not shared or merged with any other function's literals: cc1 and the assembler pool per function. |
| Symbol resolution: standalone gives every `D_`/`func_` name the address in its name; the link uses the real symbol table | identical for every symbol that exists. Two do not exist — see below. |
| `sqrtf` | standalone hardcodes 0x801C4030; the link uses the alias already in `hardcoded_syms.txt`. Same address. |
| `#include "types.h"` | not on the real include path (`-Iinclude -I. -Isrc/`). `linked_swap.py` inlines it. |
| `.text` placement | standalone needs `SUBALIGN(4)` to keep the function at 0x8016A058; in the link the preceding pragma ends there. |
| Flags | none differ: `cc1 -O2 -G0 -quiet`, no `FIXUPFLAGS`, `as -O1`, in both. |

The positional count against the ROM reads 3713 standalone and 3714 linked:
the pad word is a zero, and the ROM's last word is the `jr $ra` delay-slot nop.

## Findings the link produced

1. **Two symbols the C names do not exist in the link**: `D_80290000` and
   `D_802900E0f`. The standalone harness invents an address for any name that
   looks like one, so it could never report this. Neither should be fixed by
   adding a line to `hardcoded_syms.txt`:
   * `D_80290000` is `types.h`'s `Gbl`, whose own comment says the base "is NOT
     constrained by codegen ... 0x80290000 is a placeholder". No instruction in
     the ROM forms that address. It is an invented aggregate.
   * `D_802900E0f` is a second name (`f32 *`) for address 0x802900E0, which the
     same source also reaches as `D_80290000.unkE0` (`Ply *`), and which
     `src/code_80182090.c` declares as `CurPlat D_802900E0`.
2. **A prototype that contradicts a matched definition.** The workspace
   declares `void func_801BB064(void)` and calls it with no argument at three
   sites. `src/code_801B7B40.c` already defines it, byte-exact, as
   `void func_801BB064(NodeQ *n)`, and the ROM has the pointer in `$a0` at
   each call (loaded at 0x8016A36C and 0x8016A3A8, already there at
   0x8017002C). Passing
   `D_801EEBD0` / `D_801EEBD4` scores 7342 -> 7353 exact, 199 -> 191 regs,
   effective 7494 -> 7505. Not applied (the sources are being edited
   elsewhere): `reports/2026-11-26/prototypes_vs_repo_NOT_APPLIED.patch`.
3. **A second one, byte-neutral.** `func_801B7344`'s third parameter is `f32`
   (the callee does `mtc1 $a2, $f24`; `src/code_801A8E30.c` declares it so);
   the workspace says `s32` and passes `0`. Same bytes either way; in the same
   patch.
4. Remaining prototype differences against matched definitions are spelling
   only: `func_80147000(u32)` against `(s32)` with constant arguments,
   `func_8014915C(..., s8)` against `(..., s32)`, and struct names
   (`Vec3f`/`Vec3`, `Unk300`/`Scene`, `Anim *`/`void *`).
5. **Members still declared as their own externs.** Measured by compiling
   `sizeof` for every declared object: `Tmr D_8028FBD8` (0x24 bytes) overlaps
   five separately declared scalars the function uses (`D_8028FBE0/E4/E8/F0/
   F6`); `Gbl D_80290000` (0x1D4) overlaps twenty, `D_802900E0f` among them;
   `Scene D_802902D8` overlaps two (`D_80290308` is `unk030`, `D_8029034C` is `unk074`). HANDOFF
   open item 5 knows about the first group.
6. **`src/code_80165340.c` already does it too.** `extern Top *D_802903B0` is
   `D_802902D8.unk0D8`, a member of the `Scene` this function and
   `src/code_8011AB30.c` declare, and `Top` is the workspace's `Ctl` under
   another name with `unk178` typed `Sub *` where `Ctl` has `u32`. The fix was
   tried in the linked build and is byte-exact for `func_80176C3C` and neutral
   for this function: drop `Top` and the extern, read
   `D_802902D8.unk0D8->unk178`, make `Ctl.unk178` a `Sub *`.
7. The wired source declares 143 externs at addresses inside the function's
   own pool (`extern f32 D_80107B98, ...`, `extern char D_80107B90[]`). None
   is used in the body, and the `--resplit` link, where those symbols no
   longer exist, confirms it. They should go before landing; they describe
   the pool as someone else's data.

## What was changed to make it possible (committed, `make verify` byte-exact)

The object had no `.rodata` of its own: run 29 was inside the verbatim
`main_rdata2c` blob, whose jump tables are `.word .L8016XXXX` references to
assembly labels. That is the link failure `./w rom` used to stop at. Commit
`a3cb3d5` (hashes are `feat/mega-link`'s, before any rebase) gives the object its run, with all 35 functions still as they were:

* `glover.yaml`: `[0x8710, .rodata, code_80165340]` and
  `[0x9570, rodata, main_rdata2c_r30]` after `[0x7D60, rodata, main_rdata2c]`.
  Cut pair to pair; both ends 16-aligned.
* `src/code_80165340.c`: the `D_80107710.s` pragma ahead of the first function
  (the unreferenced `$Revision:` pair plus the zero word that 8-aligns the
  first jump table).
* `linker_scripts/symbol_addrs.txt`: 21 entries, of two kinds —
  `function_owner` for each of the 14 strings in the run, and an `f32` cut at
  each place where an assembler-pooled double at 4 mod 8 made splat put two
  functions' words in one symbol.

With those, every literal in the run migrates into the `.s` of the one function
that references it, in ROM order, and the function's pool is exactly the
rodata half of `func_8016A058.s`. Replacing that pragma by C therefore removes
the pool and cc1 emits it again in the same place. No change is needed at swap
time and none to the Makefile or the link.

Commit `e33d350` goes with it and must not be separated from it: 25 workspace
tools read `func_8016A058.s` with a regex that also matched the 403 rodata
words now at the top of that file (`./w score` read 7955 rows, 225 missing,
7342 effective), and four looked literals up in `asm/data/` only.

## Landing recipe

Already done by the two commits above; they can merge now, together.

On the day `linked.sh --resplit` prints `short by 0` twice and
`TEXT 0 / POOL 0 / ELSE 0`:

1. `src/code_80165340.c`: replace
   `#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8016A058.s")` with
   the function. Its typedefs and declarations go in the `.c` (inline, as
   every game TU here does); `#include "types.h"` does not resolve.
2. Same file: remove `Top` and `extern Top *D_802903B0`; `func_80176C3C` reads
   `D_802902D8.unk0D8->unk178`; `Ctl.unk178` is `Sub *`. Keep both `Sub`
   (0x70, f32) and `Sub7530`; they are different structs.
3. Remove what finding 7 lists, and wire.py's header comment ("BLOCKER:
   jtbl_80107BA8 is 45 words ... Fix glover.yaml"), which is no longer true.
4. `linked.sh` must print no "symbols the C names that the real link does not
   define". Today it prints two (finding 1). Resolve them in the source.
5. `linker_scripts/symbol_addrs.txt`: delete the `D_80107B90` and
   `D_80107C5C` lines; they name `func_8016A058` as owner and are dead once it
   is C. `D_801081DC` must stay: it is what keeps `func_80171924`'s first
   literal out of this function's last 8 bytes.
6. `glover.yaml`, `Makefile`, `hardcoded_syms.txt`: no change.
7. `rm -rf asm assets build linker_scripts/glover.ld linker_scripts/undefined_*_auto.txt`,
   split (check its exit status and that every pragma has its `.s`), verify.

## Traps

* **An addend-only reference ends rodata migration for the function and drops
  everything behind it, with no message.** splat labelled the table's 45th
  slot `D_80107C58`; the only reference to that symbol is `D_80107C58 + 0x4`,
  the high word of the double behind the table. spimdisasm stops migrating at
  the first symbol that is referenced but not at its base, so 0x80107C58..
  0x801081E0, 1416 bytes, were emitted nowhere. Check coverage of the run
  after any `.rodata` carve, by address, not by the absence of warnings.
* **Strings do not migrate under `compiler: IDO`.** Every one needs
  `function_owner`.
* **splat cuts symbols at 8-aligned addresses; this object's doubles are at
  4 mod 8.** A symbol can hold the last word of one function's pool and the
  first of the next. While both are assembly the bytes still come out in
  order, so verify passes and hides it. It matters the moment one of the two
  becomes C.
* **The pair pragma has to be in the `.c` before the split** that should
  generate its `.s`. splat writes a standalone `D_*.s` only for a symbol the
  `.c` already names.
* **`build/%.c.o` depends on the `.c` only.** A re-split that changes a
  pragma'd `.s` does not rebuild the object. Verify from an empty `build/`.
* **After a `--resplit` run, `asm/` belongs to the swapped source** and has no
  `func_8016A058.s`. The script re-splits the restored tree; if it is
  interrupted there, run `make split` before anything else.
* A short function is not a local problem (see "Result").

## Verified by breaking it

* Recipe step 5: with the two dead `symbol_addrs.txt` lines deleted,
  `--resplit` gives the same result (TEXT 4017, POOL 33, ELSE 0, linked ==
  standalone).
* Without the `D_801081DC` cut, the swapped build does not link:
  `D_801081D8` is undefined, because the 8-byte symbol splat makes there
  holds this function's last pool word and `func_80171924`'s first, goes into
  `func_8016A058.s`, and leaves with the pragma. `linked.sh` refuses to paper
  over an undefined name below 0x801F5680 for that reason: there the missing
  thing is bytes, not a name.
* A build failure (make made to fail) restores the tree; `make verify` after a
  run is byte-exact.

## Not verified

* A function LONGER than the ROM's. The script's handling of it (report the
  slide, exit 1) has not been exercised; only the short case has, with
  `--no-pad`.
* Recipe steps 1 and 3 as an actual edit of `src/code_80165340.c`. Step 2 was
  built and compared. Steps 1 and 3 are what the swap does mechanically, but
  with `types.h` inlined at the pragma's position rather than moved to the
  top of the file, and with the unused pool externs still present.
* That the two prototype fixes in the NOT_APPLIED patch survive whatever the
  sources have become by the time it is read. It was measured against the
  sources at 3c125e6, standalone only.
* The emulator. Nothing here was run, only compared.
