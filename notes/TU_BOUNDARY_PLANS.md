# Two TU splits, worked out and ready to execute

Both were derived and checked in the `feat/tu-boundaries` session. Neither was
executed, in both cases because another agent was inside the file at the time.
The evidence is in `notes/TU_MAP.md`; this file is the mechanics only.

Address conversion for this segment: `ROM = vram - 0x800FF000`.

---

## Plan A — `code_80181A40` splits at `0x80182090`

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
