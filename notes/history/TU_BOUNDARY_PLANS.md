# Two TU splits, worked out and ready to execute

Both were derived and checked in the `feat/tu-boundaries` session. The
evidence is in `notes/TU_MAP.md`; this file is the mechanics only.

Address conversion for this segment: `ROM = vram - 0x800FF000`.

**Plan A is EXECUTED** (`src/code_80180A80.c` + `src/code_80182090.c`, ROM
byte-for-byte identical). Everything it predicted about the split point, the
segment lines, the alignment and the `.text` seam was right. Four things it
did not predict are recorded in "What the plan got wrong" at the end of Plan
A — **read that before executing Plan B**, because three of the four are
properties of the plan *style*, not of this TU.

---

## Plan A — `code_80181A40` splits at `0x80182090` (EXECUTED)

### Why here and nowhere else

`0x80182090` is the only 16-byte-aligned function start between
`func_80181DC8` (last function referencing rodata run 34) and `func_80182090`
(first referencing run 35). The alternatives in that window are
`func_80181FC4` (4 mod 16) and `func_80182018` (8 mod 16), and every one of
the sixteen record-confirmed object starts in this ROM is 16-aligned.

The lower object also has to be extended *down* to `0x80180A80`: run 34's
first literal `D_801089F4` = pair + 0x24 is referenced by `func_80180A80`,
which is still in `asm/main1e.s`. The `_fin` record at `0x80180A7C` marks that
seam and `code_801802E0`'s empty run 33 confirms the object below ends there.

### Functions that move

Into the new lower TU `src/code_80180A80.c`:

| function | from | state |
|---|---|---|
| `func_80180A80` | `asm/main1e.s` | asm — needs a `GLOBAL_ASM` pragma |
| `func_80180B78` | `asm/main1e.s` | asm — needs a `GLOBAL_ASM` pragma |
| `func_80181A40` | `src/code_80181A40.c` | as-is |
| `func_80181B4C` | `src/code_80181A40.c` | as-is |
| `func_80181DC8` | `src/code_80181A40.c` | as-is |
| `func_80181FC4` | `src/code_80181A40.c` | as-is |
| `func_80182018` | `src/code_80181A40.c` | as-is |

Everything from `func_80182090` upward stays, in a file renamed
`src/code_80182090.c` (or keep the old name — renaming is cosmetic and costs a
Makefile line either way).

### Segment lines

`.rodata`, replacing

```yaml
      - [0x7D60, rodata, main_rdata2c]
      ...
      - [0x9AA0, .rodata, code_80181A40]
      - [0xA4F0, .rodata, code_80188F90]
```

with

```yaml
      - [0x7D60, rodata, main_rdata2c]        # now ends at 0x99D0
      # Run 34, the lower parser object. Cut at the "$Revision:" pair rather
      # than at the object's true section start (0x99C4 = pair - 0xC) because
      # the pair is 16-byte aligned and pair - 0xC is 4 mod 8, which would make
      # every .align 3 in the block resolve 4 bytes off. Same choice
      # code_80188F90 already makes at 0xA4F0.
      - [0x99D0, .rodata, code_80180A80]
      # Run 35, the upper parser object. Ends at 0xA4F0 rather than at its own
      # last byte 0xA4E4, so it carries code_80188F90's 12-byte build stamp --
      # exactly what code_80181A40 does today.
      - [0x9BA0, .rodata, code_80182090]
      - [0xA4F0, .rodata, code_80188F90]      # unchanged
```

`.text`, replacing

```yaml
      - [0x081370, asm, main1e]
      - [0x082A40, c, code_80181A40]
      - [0x089F88, asm, main1e2]
```

with

```yaml
      # Ends with the 4-byte "_fin" object record at 0x81A7C, which must stay
      # in an asm segment.
      - [0x081370, asm, main1e]               # now ends at 0x081A80
      - [0x081A80, c, code_80180A80]
      - [0x083090, c, code_80182090]
      - [0x089F88, asm, main1e2]              # unchanged
```

### Makefile

```make
build/src/code_80180A80.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/code_80180A80.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
build/src/code_80182090.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/code_80182090.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
```

(delete the `code_80181A40` pair if the upper file is renamed; both halves are
`-O2`, confirmed on both sides of the seam).

### Traps, in the order they will bite

1. **Each half now owns an unreferenced rcsid pair** (`D_801089D0` in the
   lower, `D_80108BA0` in the upper). Nothing references them, so rodata
   migration cannot place them and splat emits the pragma wherever its
   ordering falls. **Move each `D_<pair>.s` pragma to the top of its `.c` by
   hand** or every literal in the run lands 0x24 bytes early. This is the
   `code_80188F90` trap; it cost 59 bytes last time.
2. **No `.text` padding to worry about.** `func_80182018` ends with
   `jr $ra` at `0x80182088` and its `nop` at `0x8018208C`, so
   `0x80182090` follows immediately — there is no alignment word riding inside
   the last function's `.s` for `SUBALIGN(1)` to strand (contrast `main1b2` at
   `0x046674`).
3. **The `_fin` record stays in `main1e`.** It already does; just do not let
   the shortened `main1e` stop before `0x081A80`.
4. **Both new `.rodata` pieces start 16-aligned**, so `.align 3` before each
   `.double` resolves the same section-relative as absolute and no
   `symbol_addrs.txt` retyping is needed. Do not move either boundary to
   `pair - 0xC` without re-typing every 8-byte constant as an `f32` pair.
5. `main_rdata2c` shrinking hands `0x99D0..0x9AA0` to a `c` segment. The
   literals in there (`0x801089F4..0x80108A9C`) are referenced only by
   `func_80180A80` and `func_80180B78`, which are pragma'd asm in the new
   segment, so migration lands them in `asm/nonmatchings/code_80180A80/*.s`.
   The apparent outside reference from `func_801C9D24` is a flow-insensitive
   `%hi`/`%lo` tracking artefact and is not real.
6. Verify from `rm -rf asm && make split && make verify`, checking the split's
   exit status separately. Rearranging segments is the change that silently
   shifts the ROM.

### What the plan got wrong

Executed on `feat/parser-recarve`. The split point, the seven-function lower
object, all four segment lines, both Makefile entries, the `-O2` level, trap 2
(no `.text` padding at the new seam -- confirmed against the ROM: `jr $ra` at
`0x80182088`, `nop` at `0x8018208C`, `0x80182090` = `addiu $sp,$sp,-0x70`),
trap 3 and trap 4 were all correct as written. Trap 5's prediction was also
right: run 34's front migrated into `asm/nonmatchings/code_80180A80/
func_80180A80.s` and `func_80180B78.s`, as `.late_rodata`. The
`func_801C9D24` reference was checked by hand and **is** an artefact -- that
function's only rodata references are eight adjacent `%hi`/`%lo` pairs into
`D_8010C530..D_8010C578`, nothing in run 34.

Four things the plan did not say, in the order they bit:

1. **Trap 1 is not symmetric, and "move the pragma to the top" is only half
   of it.** splat writes a standalone `D_*.s` for an unreferenced symbol
   **only if the `.c` already names it in a pragma** (the point
   `src/code_8014A5C0.c` already makes in its own comment). A *new* `.c`
   that splat generates from scratch gets one for free; an *existing* `.c`
   does not, and splat silently emits nothing at all -- no warning, no
   missing-file error, just a short object. So:
   - the lower object's `.c` was generated fresh and did contain a
     `D_801089D0` pragma, but splat placed it **after** `func_80180A80`,
     whose migrated literal is 0x24 bytes later. That is the trap as
     described, and hand-moving it to the top fixed it.
   - the upper object's `.c` already existed, so its `D_80108BA0` pragma had
     to be **written by hand before the split that generates the .s**. The
     method that makes this safe: temporarily move the existing `.c` aside,
     run the split, and read the pragma list splat generates from scratch --
     it is the authoritative ordering, and for the upper it put
     `D_80108BA0` first by itself.

2. **The upper half's unreferenced blob is 0x194 bytes, not 0x24.** The plan
   said "an unreferenced rcsid pair". `D_80108BA0` spans `0x9BA0..0x9C6C`:
   the pair plus 0x170 bytes of unreferenced model-name strings
   (`"vanish.ndo"`, `"boomer.ndo"`, ...). Before the split those strings were
   carried by the `D_80108B98` blob, which began at a *referenced* address
   (`func_80181DC8`'s last pool entry) and ran to the next known symbol at
   `0x80108D34`. Cutting at `0x9BA0` destroys that blob and orphans the
   strings with it. Cost if missed: 0x194 bytes, not 59.

3. **`D_80108B98` must NOT be pragma'd in the lower half.** Its two words are
   the tail of `func_80181DC8`'s pool, so once the lower object owns run 34
   they migrate into `func_80181DC8.s`. The generated `.c` inherits a
   `D_80108B98` pragma from the old file; leaving it in emits those bytes
   twice.

4. **A trailing-pad deficit is waiting for whoever decompiles
   `func_80181DC8`.** Not a split problem -- the split verifies -- but it is
   latent in this object. The ROM's run 34 ends `... 4F000000 00000000` at
   `0x9B98`/`0x9B9C`, where the second word is the section's alignment pad
   bringing run 35 to 16. splat's migrated `.s` emits that word; `cc1` plus
   `fixup_asm.py` does not, so turning `func_80181DC8` into C makes the
   object's `.rodata` 4 bytes short. Because this segment's physical layout
   is data -> text -> data, that deficit shifts `.text` too and the *whole
   ROM* moves 4 bytes, which reads at first like a `.text` bug 0x1000 bytes
   into the file. Diagnose it by `cmp`, not by `diff_func.py`: a 4-byte
   `.rodata` shift makes `diff_func` report 127/127 differing for a function
   that is 103/127.

---

## Plan B — `code_8014A5C0` splits at `0x8014E760`

### Why here

See `notes/TU_MAP.md`: `D_8028D9C0`/`D_8028DA34` are spelled as struct members
by every function up to `func_8014B110` and as bare scalars by
`func_8014E9F4` and `func_8014ED9C`, and no single declaration can produce
both (proved by compilation, nine spellings, seven flag settings).
`0x8014E760` is the reference-closure minimum: only four globals straddle it
(`D_8010646C`, `D_8025D578`, `D_8028D9C0`, `D_8028DA34`) against 10–15 at
every other 16-aligned candidate inside the TU.

### Functions that move

Into `src/code_8014E760.c`: `func_8014E760`, `func_8014E8B4`,
`func_8014E9F4` (pragma), `func_8014ED2C`, `func_8014ED9C` (pragma),
`func_8014F38C`. Also the six rodata data pragmas `D_80106548`,
`D_80106554`, `D_80106564`, `D_80106574`, `D_80106580`, `D_80106588`
(the `.bmp` name strings, all `force_not_migration:True`).

`func_8014B110` stays in the lower object, so this does not collide with the
sprite-TU work on its FP pool.

### Segment lines

```yaml
      - [0x7434, .rodata, code_8014A5C0]      # now ends at 0x7548
      # The upper object's rodata: the six .bmp name strings, func_8014E8B4's
      # and func_8014E9F4's literals, and func_8014ED9C's assembler li.s/li.d
      # pool. No "$Revision:" pair -- this object does not emit one, which is
      # the one anomaly the two-object verdict has to accept.
      # Starts 8-byte aligned (0x7548), so unlike the piece below it nothing
      # here needs the f32-pair retyping; the constants already carry it.
      - [0x7548, .rodata, code_8014E760]
      - [0x75F4, rodata, main_rdata2a1b]      # unchanged
      ...
      - [0x04B5C0, c, code_8014A5C0]          # now ends at 0x04D760
      - [0x04D760, c, code_8014E760]
      - [0x0503F4, asm, main2b]               # unchanged
```

### Makefile

```make
build/src/code_8014E760.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/code_8014E760.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
```

### The declarations the new file must carry

```c
extern ObjB *D_8028D9C0;     /* the list head's next pointer, a bare scalar */
extern s32   D_8028DA34;     /* the counter, a bare scalar */
extern char  D_8010646C[];   /* "oo la la\n", defined in the lower object */
extern u8    D_8025D578[];   /* the shared message buffer */
```

and the insertion loop spelled against them:

```c
    p = D_8028D9C0;
    while (p != (ObjB *)&D_8028D9C0) { ... }
    D_8028DA34++;
```

which reproduces the ROM's four-word head load
(`lui $s0 / lw $s0,%lo / lui $v0 / addiu $v0`) and five-word counter update
register for register. The lower object keeps
`extern ListB D_8028D9C0;` unchanged — its five functions are already
byte-exact that way and must stay so.

### Traps

1. **No `.text` padding.** `func_8014D66C` ends `jr $ra` at `0x8014E758`,
   `nop` at `0x8014E75C`, so `0x8014E760` follows immediately.
2. **The upper piece needs no rcsid pragma** (no pair in it), so Plan A's
   trap 1 does not apply here. The lower piece keeps `D_80106434`, whose
   pragma is already at the top of `code_8014A5C0.c`.
3. `0x7548` is 8-byte aligned, and the two 4-byte-aligned doubles in the range
   (`0x8010659C`, `0x801065CC`/`0x801065D4`) plus the 8-aligned
   `0x801065E0` are already typed as `f32` pairs in `symbol_addrs.txt`. Do not
   remove that typing.
4. The lower piece still starts 4 mod 8 at `0x7434`, so its existing `f32`
   pair typing must also stay.

### Bonus: what is actually left on `func_8014E9F4`

The recorded 97/206 is **not** mostly the declaration. The candidate's length
is right only because two errors cancel: it is one word long in the
`kind == 0 || kind == 6` arm and one word short at the tail, and the long arm
shifts 100 words out of alignment.

The real diff in that arm is a delay-slot decision at `0x8014EAE0`. The ROM
stores `unk8D = 5` *before* the branch and fills the `bnez $a1` slot with
`li $v0,21`:

```
    sb    $v0,0x8D($s1)      ; unk8D = 5
    bnez  $a1, L
    li    $v0,21             ; delay slot
    li    $v0,7
L:  sb    $v0,0x8D($s1)
```

The candidate instead lets `reorg` take the `sb` into the slot and then needs
an unconditional `j` around the else arm — six words where the ROM has five.
Fix that first, *then* switch the declaration; switching the declaration alone
scores 47/206 because it changes the length offset again.
