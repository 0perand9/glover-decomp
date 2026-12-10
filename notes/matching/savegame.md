# savegame.c: matching notes

Moved out of `src/game/savegame.c` in refactor step 2 (2026-12-10).

## the object

vram 0x80132940-0x80133900 (0xFC0 bytes, 28 functions), -O0. COMPLETE.

The EEPROM save layer: a six-byte command queue every save operation goes
through, the block transfers themselves, and the checksum/backup logic that
repairs a block whose checksum does not match.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all before this. Method and oracles:
notes/MAIN_CARVE.md.

rodata run 14: 0x80101FA0-0x80101FC9, the 0x24-byte rcsid pair and
"GVR8", the string gSaveSignature's initialiser puts there (the code has no
literals of its own). The seven bytes behind it up to run 15, "unnamed",
are debris and stay in glover.yaml's main_rdata1b_r14z.

LOWER boundary 0x80132940 -- FILL, the 0x04000577 words described as
audioinit.c's upper seam. Corroborated by optimisation level.

UPPER boundary 0x80133900 -- FILL. jr $ra at 0x801338F0, delay slot
0x801338F4, then two words at 0x801338F8 reading "D.dll/  " -- a DLL
filename fragment from the linker's own import table.

THIS OBJECT IS -O0, which proves its lower seam independently: the object
below (audioinit.c) is -O2. Verified, not inferred -- 28 of the 43
symbols the raw split produced build a frame with "addu $fp, $sp, $zero".

Function count: those 43 symbols are 28 functions. At -O0 gcc gives each
loop its own epilogue block and reaches it with an unconditional `j`, so
spimdisasm sees a `j` + delay slot where a `jr $ra` would be and opens a
new function. The fifteen merges are declared in
linker_scripts/symbol_addrs.txt.

## the #ident pair

Run 14's "$Revision:" pair, written as the two `#ident` lines it came from
(src/game/input.c has the measurement): cc1 puts them at the head of
.rdata, ahead of the one string.

## .data

THIS OBJECT'S DATA, defined here (notes/code_80132940_DATA.md has the
extents and the evidence). .data, vram 0x801EA9E0..0x801EAB30, in the
ROM's order; every value is the ROM's.

One save slot, seven of them at gSaveSlots and the default behind them.
The 0x1C stride is not a guess: every access multiplies the index by 0x1C,
spelled ((i << 3) - i) << 2, and the block the checksum and the EEPROM
transfer cover is 0xA8 = 6 * 0x1C. The seventh, gSaveSlots[6], is the one
menu.c selects (gSaveSlotIndex = 6) for play that is not saved; it lies
outside the 0xA8. The individual member offsets are NOT proved by the
codegen -- the ROM reaches them as %lo(gSaveSlots + k), which assembles
identically whether the source said a struct member or a separate scalar
at that address. The struct is the plausible reading of a stride-0x1C
array, not a deduction.

## file

osEepromProbe's result, kept as a flag: every EEPROM access is guarded by
it, and the ROM loads it with lh.

## the blocks

The saved blocks, their backups, and their checksums.
  gHiScores  0x30 bytes, checksum in gSaveChecksums[6], backup gHiScoresDefault
  gBestTimes  0xC0 bytes, checksum in gSaveChecksums[7], backup gBestTimesDefault
  gSaveSlots  6 * 0x1C slots, checksums in gSaveChecksums[0..5], default gSaveSlotDefault
Every size here is a length argument the ROM passes. The high-score table
and its backup start out the same.

## gSaveSlotIndex

Which slot is in play (s16: lh everywhere, and the slot index).

## D_801EAB26

UNKNOWN: two zero bytes nothing in the ROM references. They are here
because the next address depends on them: a u8 behind an s16 would
otherwise land at 0x801EAB26. Their type is not known; s16 is the
smallest declaration that keeps gSaveQueueCount at 0x801EAB28 (a two-byte
array would be word-aligned).

## gSaveQueueCount

The command queue: gSaveQueueCount is the number of commands pending and
gSaveQueue the queue of command bytes; the ROM loads both with lbu, and
indexes gSaveQueue by a variable.

## gSaveSignature

The signature written to and compared against the EEPROM's first block:
run 14's one string, which is why that run is this object's.

## gInitials

.bss, vram 0x801FA9A8..0x801FA9D8, in the ROM's order, which is the order
include/savegame.h declares them in (the .bss rule at its top).

The player's three initials, which saveRecordSlot copies into the slot
gSaveSlotIndex selects. namescr.c and game.c index them and pass
their address, so they are one array; each use here is a constant index,
which reaches the same %hi/%lo as a scalar would.

## gSaveQueue

Six commands deep (saveQueuePop shuffles five down and clears the sixth),
declared eight: at six the next variable would sit at 0x801FA9BC, not
0x801FA9B8 (the .lcomm ladder aligns a 4..7-byte object to 4 and an
8-byte one to 8; notes/STITCH_FREE.md).

## gSaveChecksums

The eight checksums, written to and read from the EEPROM in ONE 0x20-byte
transfer (eepWriteChecksums, eepReadChecksums): [0..5] the slots, [6] the high
scores, [7] the best times.

## saveLoadScores

Nine requests, one per command code, each blocking until the queue drains.
Codes 3 and 8 are pushed from elsewhere.

## eepDelay

Spin for 20000 microseconds of wall clock. arg0 is stored and never read,
which is the ROM's doing: the stack slot at $fp+0x10 is written with sh and
nothing reloads it, and the 20000 is an immediate. The 1000000 is a
shift-and-add chain in the ROM -- 31 * 63 * 8 + 1 = 15625, times 64 -- i.e.
OS_CYCLES_TO_USEC expanded on a 64-bit value.

## eepWriteScores

The six block transfers. Note the asymmetry, which is the ROM's and not a
transcription slip: in the first pair the settling delay is issued
unconditionally, and in the other four it is inside the guard. The `beqz`
displacement is what says so -- 0xA words in the first pair, 0xD in the
rest, and the delay call is exactly three instructions. Written uniformly,
all six score 25/26 with only that displacement wrong.

## saveRepair

Verify every checksum and restore the backup of anything that fails. The
0xC0 block is restored as six 0x1E-byte rows rather than in one go, and
they are six separate statements in the ROM, not a loop.

## Statics (refactor step 2)

gEepromPresent, gSaveSlotDefault, D_801EAB26, gSaveQueueCount (.data),
gSaveChecksums (.bss), saveQueuePush and the two empty stubs func_80133558 /
func_80133580 are used by this file alone and are `static`. Measured: every
section and function unchanged; only the binding differs. gSaveChecksums is
the last of the three .bss variables, 0x20 bytes at 0x801FA9B8 behind the
8-byte gSaveQueue, so the static rule (align 4) puts it where the global rule
(align 8) did, and its first declaration is still its definition, after the
header's two externs: the .bss order is unchanged. -O0 still emits the
unreferenced static D_801EAB26.

The command codes (SAVE_CMD_*, savegame.h) are read off controllerThread's
switch in main.c; code 3 is used nowhere. The EEPROM block numbers and sizes
(EEP_BLOCK_*, SAVE_*_SIZE) are the arguments of the transfers.
