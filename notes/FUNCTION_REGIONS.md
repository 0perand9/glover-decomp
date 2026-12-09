# Every region of the ROM that is not C, and what it is (2026-12-09)

An audit of the claim that "every game and SDK function is C except
func_80191284, and everything else still assembled from .s is not
decompilation work". **The claim was wrong in two places, by 22,384 bytes of
CPU code:**

* **[0x801BF800, 0x801C4030), 18,480 B**, was counted as RSP microcode
  (the tail of `asm/main1f2.s`). It is CPU code, compiled by **IDO**, not by
  the game's SN cc1: three audio objects, 109 functions. Now carved
  (`src/code_801BF800.c`, `code_801C2C10.c`, `code_801C3710.c`), all
  `GLOBAL_ASM`.
* **[0x8010C920, 0x8010D860), 3,904 B**, was counted as "SN's hand-written
  host-comms and exception code". It is 24 functions compiled by this ROM's
  own cc1 at -O2: SN's PC file-server client. Now `src/code_8010C920.c`,
  **all 24 decompiled byte-exact** (`func_8010D170` landed once the object
  owned its switch table, the first nine words of `.rodata`).

Everything else checked out. Measurements, method and what was ruled out
follow. Coverage (`tools/progress.py`) went 80.52% -> 80.85%; the IDO bytes
still count as assembly because they are pragmas.

## The table

`.text` is vram 0x8010C920-0x801D41CC (ROM 0xD920-0xD51CC). Sizes are from
`build/glover.map` after this branch.

| range (vram) | bytes | what | decomp work? | evidence | confidence |
|---|---:|---|---|---|---|
| ROM 0x0-0x40 | 64 | cartridge header | no | format | certain |
| ROM 0x40-0x1000 | 4,032 | IPL3 boot code (Nintendo, runs from SP DMEM) | no | not linked by the game; checksum-bound | certain |
| 0x80100000-0x80100040 | 64 | `entry.s`: crt0 (set `$sp`, zero .bss, `jal` main, `break`) | no | no frame, writes `$sp`, ends in `break`; bss bounds are the README's | certain |
| 0x8010C920-0x8010D860 | 3,904 | SN PC file-server client, `code_8010C920.c` | **yes -- done bar one** | see "main.s" below | certain |
| of which `func_8010D170` | 556 | debugger command loop, still `GLOBAL_ASM` | yes, blocked on .rodata ownership | its `switch` table `jtbl_80100040` sits in `main_rdata`, owned by a blob | certain |
| 0x8010D860-0x8010E0D0 | 2,160 | `src/sn/exception.s` (was `asm/main.s`; section 6 below): SN exception vectors, vector installer, cache loops, `__osGetSR/__osSetSR`-shaped leaves, register dump, `eret` paths | no | 51 COP0 ops, 2 `cache`, 121 `ld/sd`, 153 `$k0/$k1` operands, 2 `eret`, 0 stack frames, 0 cc1 moves | certain |
| 0x8011C720-0x8011C7F0 | 208 | rspboot, now `src/rsp/rspboot.s` (armips; `notes/MICROCODE.md`) | no | RSP code (`mtc0` on RSP regs, IMEM jumps `09000419`..`09000402`), exactly 0xD0 bytes; both neighbours end/start with complete cc1 functions | certain |
| 0x801BC70C | 4 | zero pad before the RSP text | no | lone zero after `jr $ra` slot, next is 16-aligned | high |
| 0x801BC710-0x801BF800 | 12,528 | RSP microcode: gspF3DEX_fifo, gspSprite2D, aspMain text, now `src/rsp/*.s` (armips; `notes/MICROCODE.md`) | no | 171 j/jal with IMEM targets (0x040010xx-0x04001FFF), **0** with a CPU target; COP2 and LWC2/SWC2 throughout; ends `j 0x04001118; nop` + two zero words | certain |
| 0x801BF800-0x801C2C08 | 13,320 | IDO audio object 1: sequencer, 93 functions | **yes, needs IDO** | see "main1f2" below | certain |
| 0x801C2C10-0x801C3708 | 2,808 | IDO audio object 2: audio manager, 7 functions | **yes, needs IDO** | same | certain |
| 0x801C3710-0x801C4024 | 2,324 | IDO audio object 3: synth/FX construction, 9 functions | **yes, needs IDO** | same | certain |
| 0x801C2C08, 0x801C3708, 0x801C4024 | 28 | zero pads closing the three IDO objects | no | 2, 2 and 3 zero words after a spent `jr $ra` slot, next start 16-aligned; IDO's own `.text` padding to 16, now emitted by the objects (`notes/IDO_AUDIO.md`) | certain |
| libultra `.s` objects (18 files) | 4,448 | `sqrtf`, `getcount`, `invaldcache`, `parameters`, `setintmask`, `writebackdcache`, `writebackdcacheall`, `exceptasm`, `interrupt`, `getsr`, `invalicache`, `setfpccsr`, `setsr`, `maptlbrdb`, `setcompare`, `probetlb`, `bcopy`, `bzero` | no | every one is a `.s` in both `ultralib/src` and `libreultra/src` (checked file by file); 0 stack-frame prologues in any of them; `parameters.s` is 96 zero bytes of data | certain |
| 147 seam/pad subsegments (`main_seam_*`, `pad_*`, `main1*`, `main2*`, `main_after*`) | 1,228 | linker fill: zero pads (SDK region) and PE-image debris (`_imp_??_`, `.idata$4`, `INK 4.20`, `@streamb` ...) in the game region | no | each dumped: 4-12 bytes, all either zero or non-instruction ASCII/record words, none contains `jr $ra` or a frame | certain |
| `func_80191284` | 536 | the one game function left (`code_80191120.c`) | yes | known | -- |
| `.rodata`/`.data` blobs (`asm/data/*.s`) | ~152,264 | data | yes (as data, not functions) | 0 `jr $ra`, 0 stack-frame prologues in 0x80100040-0x8010C920 and 0x801D41CC-0x801F5680 | certain (no code) |
| ROM 0xF6680-0x800000 | 7,383,373 | asset pack | no | see "assets" below: no code raw or compressed | certain (no code) |

## 1. `asm/main.s` was half C

Counted over whole words, split at 0x8010D860:

| | [0x8010C920, 0x8010D860) | [0x8010D860, 0x8010E0D0) |
|---|---:|---:|
| mfc0/mtc0/eret | 0 | 51 |
| `cache` | 0 | 2 |
| `ld`/`sd` | 0 | 121 |
| `$k0`/`$k1` operands | 0 | 153 |
| `addiu $sp,$sp,-N` | 20 | 0 |
| `addu rd,rs,$zero` (cc1's move) | 164 | 0 |

The earlier "NOT C" verdict (glover.yaml, written when run 2's object was
carved) counted the two halves together. The one `break` in the lower half is
`break 1` inside `func_8010D39C`, between two calls of an otherwise ordinary
cc1 function: inline assembly in the original, and `__asm__("break 1")`
reproduces it.

Identification: commands 0x101..0x707 posted to the mailbox at
0xB1FFFFE0 are SN's `PCinit`, `PCopen`, `PCcreat`, `PCclose`, `PCread`,
`PCwrite`, `PClseek` (in that order: `func_8010D490` .. `func_8010D7F0`). The
game's demo recorder (`src/code_80180A80.c`) and `src/code_8011C7F0.c` call
`PCopen`/`PCwrite`/`PCclose`. Names are left as `func_` so no other file
changes; the header comment carries the identities.

One splat mis-split fixed: `func_8010C9FC` is a counted delay loop whose
body spimdisasm called `func_8010CA0C` (merged in `symbol_addrs.txt`).

Decompilation notes (all at the sites): `PCread`/`PCwrite` return on a zero
reply without restoring interrupts (the ROM's own bug); `end + 1 - addr` is
required over `end - addr + 1`; the memset fill word is built inside an
`if (n >= 4)` ahead of a `do`/`while`.

The caller files declare `func_8010D5FC` returning `void` and
`func_8010D728(s32, void *, s32)`; the definitions here return `s32` and take
`u8 *, u32`. Harmless to the bytes; worth reconciling into
`include/functions.h` with the other duplicate declarations.

## 2. main1f2 was 60% CPU code

Scanned in 1 KB windows, COP2/LWC2/SWC2 stop dead at 0x801BF800 and stack
frames, `jr $ra` and CPU `jal`s start there. The partition is exact:

| | [0x801BC710, 0x801BF800) | [0x801BF800, 0x801C4030) |
|---|---:|---:|
| j/jal to an RSP IMEM address | 171 | 0 |
| j/jal to a CPU address | 0 | 159 |

The CPU part calls `osCreateThread`, `osAiSetNextBuffer`, `alHeapDBAlloc`
(24 times), the `alSynSet*` setters, the drvrnew constructors, and one game
function (`func_8017F660`). `notes/SDK_REGION_MAP.md` had already called
0x801BF880-0x801C4030 "the game's audio front end", but the segment was
never split, so the README's "31,012 B RSP microcode" included it.

**It is not SN cc1 output.** Register moves are `or rd,rs,$zero` 357 times
and `addu` twice; everywhere else in `.text` (7,291 in the game's objects,
1,225 in the SDK's, 164 in `code_8010C920`) they are `addu` and never `or`.
Leaf functions store unused arguments to their home slots
(`sw $a1,4($sp)` at 0x801BF800). That is IDO. The SN-built objects
cannot share a translation unit with it, and decompiling it means building
these three files with IDO (`tools/ido`, `tools/ido53` in the primary), plus
IDO's own `.rodata`/`.data` placement (since done; `notes/IDO_AUDIO.md` has the
measured ranges, which correct the .data ones below): its pooled constants are .rodata
0x8010C170-0x8010C1F0 and 0x8010C200, its tables .data 0x801F3E00-0x801F43A0
(the handler table is 0x801F40C0, 43 entries), its
.bss 0x802AB010.., 0x802AD370 and 0x802B0000... The `.data` upper end was
first written here as 0x801F46D0; corrected to 0x801F43A0, where
`gu/rotate.c`'s data begins (the three objects reference nothing above
0x801F41F8; `notes/SDK_DATA.md`). **Owner's call (2026-12-09): IDO goes into
the build for these three files.** A second range first listed here, .data
0x801F0000-0x801F008C, is not theirs either: nothing references it, and it is
records 26..37 of code_80191120's `NmeType[59]` (0x801EFDE4 + 59 * 12 =
0x801F00A8, its name table; `notes/DATA_HIGH_EXTENTS.md`).

Objects: three, both inner seams pad-proved (two zero words after a spent
delay slot, next start 16-aligned): 0x801C2C10 and 0x801C3710. Upper end is
a 3-word zero pad before `gu/sqrtf.s`. spimdisasm split all 109 functions
cleanly once the range was a `c` segment; every one ends in `jr $ra`.

`tools/find_boundaries.py` now reports exactly two candidates, both inside
the RSP text (0x801BCD20 is mid-microcode `lwc2` words; 0x801BDDB0 is the
zero tail of one microcode before the next). Neither is CPU.

## 3. The libultra `.s` objects

All 18 are `.s` in both `ultralib` and `libreultra`, function sets as the
references (`exceptasm.s`: the preamble at 0x801C6620 is labelled
`__osException` by splat, and `handle_CPU`/`__osNop` have no labels of
their own). No prologue anywhere in them. Nothing to carve.

## 4. Data blobs and the asset pack: no code

* Raw scan: 0 occurrences of `jr $ra` (0x03E00008) at any byte alignment and
  0 `addiu $sp,$sp,-N` + `sw $ra` pairs in the asset pack; same in both data
  regions of the main segment.
* Compressed files: the loader (`func_80141DD8`, `src/code_8013FBC0.c`)
  recognises a `FLA2` header and runs the LZSS decompressor
  `func_8012C3BC`. A Python port of it (`/tmp` script; ten lines, same window
  and flag rules) finds **76** `FLA2` files in the ROM, every one
  decompresses to exactly its declared size (10,081,072 B total), and none
  contains `jr $ra` or a stack-frame prologue.
* Nothing executes a loaded buffer: `osInvalICache` has exactly one caller
  (`osInitialize`, copying its own preamble from `.text`); the only writes to
  the exception vectors are `osInitialize` and SN's installer
  (`func_8010D8D0`/`func_8010DD0C`), both copying stubs that are in `.text`;
  every `jalr` in game code goes through a function-pointer table or struct
  member (`D_801F0330[kind].unkB8`, menu items' `unk0C`).

## 5. Mis-splits inside the C files

* **Every `jal` target in `.text` is a FUNC symbol start** (scanned the ROM,
  RSP ranges excluded, against the linked ELF's 1,384 FUNC symbols): none
  lands mid-function.
* **Every word in `.data`/`.rodata` that points into `.text`** is either a
  function start (67) or a `switch` case label (852 words, all in jump
  tables whose dispatching function contains them). The IDO table at
  0x801F40C0 was the only one whose targets were not function starts before
  this branch; they are now its 43 handler functions.
* Every FUNC symbol not preceded by a function end is an `alabel` inside an
  asm file (libsn, `main.s`, `exceptasm.s`) or a seam record. None is in a C
  file.
* `undefined_funcs_auto.txt` is splat's list of branch targets it labelled;
  none is a call target (above), so none marks a missed function.
* The "thirteen fragments" in `notes/STITCH_FREE.md` are the `-O0` loop
  epilogues already merged in `symbol_addrs.txt`.

## What is left, by kind

* ~~`func_8010D170`~~ (556 B): DONE on feat/data-low; the table needed a
  `case 0x10:` that does nothing (nine words based at 0x10).
* The IDO audio objects (18,480 B, 109 functions): needs IDO in the build.
* `func_80191284` (536 B), as before.

## 6. The exception code is now readable source (2026-12-09)

[0x8010D860, 0x8010E0D0) is built from `src/sn/exception.s` (cpp for the
names, then GNU as; glover.yaml's `o` segment `sn/exception`), byte-for-byte.
One file: no fill, pad or seam record anywhere inside, so no object boundary
is shown. No string or record names any routine, so the names are from
behaviour: `sn_exc_vector_stub`/`sn_exc_vector_saved` and the TLB pair (the
five-word stubs and the five words they displace), `sn_install_vectors`
(func_8010D8D0), `sn_remove_vectors`, `sn_dcache_writeback_invalidate_all`,
`sn_icache_invalidate_all`, `sn_get_sr`/`sn_set_sr` (func_8010D9B4/9C0),
`sn_exception_handler` with its break functions `break 0x400`..`0x408`, and
`sn_save_registers`. COP0 registers are named, the save area at D_801F5690 has
a named layout, and each routine has a comment saying what it saves, what it
talks to and how it returns. The file's header has the whole flow.

Two things the ROM does that the source states rather than tidies: the break
range test admits code 0x409, one past the nine-entry table, and `break
0x408`'s result in $v0 is overwritten by the common exit before the caller
sees it.

The three names code_8010C920.c calls (func_8010D8D0, func_8010D9B4,
func_8010D9C0) stay defined, as aliases; renaming them in the C is left for a
commit of its own. That file's header comment still says "asm/main.s".

