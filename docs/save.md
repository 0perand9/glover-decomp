# The save: EEPROM layout

Glover saves to a 4 Kbit EEPROM on the cartridge: six save slots, the high
scores and the best times, each protected by a CRC-32 and restored from
defaults when the check fails.

Main sources: [`../src/game/savegame.c`](../src/game/savegame.c) (the queue,
the EEPROM transfers, checksums, repair),
[`../include/savegame.h`](../include/savegame.h) (`SaveSlot`, `HiScore`),
[`../include/records.h`](../include/records.h) (`LevelBest`),
[`../src/game/game.c`](../src/game/game.c) (`gameInitNew`,
`gameInitFromSlot`, `levelEndSave`, `bonusLevelOpen`),
[`../src/game/crc.c`](../src/game/crc.c).

## How saving runs

EEPROM access is serialised through the **controller thread**, which owns
the SI bus. Game code pushes a one-byte command onto `gSaveQueue` (six
deep) with `saveQueuePush` and spins until the queue is empty. The
controller thread ([main.c](../src/game/main.c)) executes one command per
frame after reading the pads, and marks itself busy while it does.

| code | command | function |
|---|---|---|
| 1 / 2 | write / read the high scores | `eepWriteScores` / `eepReadScores` |
| 4 / 5 | write / read the best times | `eepWriteTimes` / `eepReadTimes` |
| 6 / 7 | write / read the save slots | `eepWriteSlots` / `eepReadSlots` |
| 8 | check the signature | `eepCheckSignature` |
| 9 | write the signature | `eepWriteSignature` |
| 10 / 11 | read / write the checksums | `eepReadChecksums` / `eepWriteChecksums` |

The blocking wrappers are `saveLoadScores`, `saveStoreScores`,
`saveLoadTimes`, `saveStoreTimes`, `saveLoadSlots`, `saveStoreSlots`,
`saveStoreSignature`, `saveLoadChecksums` and `saveStoreChecksums`. Each
transfer is followed by a 20 ms wait (`eepDelay`).

**At boot** (`gameLoop`): `saveProbe` probes for the EEPROM and checks the
signature. If it matches (`gSaveSigned`), everything is loaded and
`saveRepair` runs. Otherwise the defaults are written along with the
signature and checksums.

**When a level ends** (`levelEndSave`, [game.c](../src/game/game.c)), and on
RETURN TO CASTLE: a new best time is stored if the exit counts, the level's
completion bits are set, the slot's score is updated
(`saveRecordSlot`: initials, score, lives), and the slots, times, scores
and checksums are written.

## The layout

The EEPROM is addressed in 8-byte blocks (`osEepromLongRead`/`Write`'s
block argument). The game uses 56 blocks, 448 bytes:

| block | bytes | contents | in RAM |
|---|---|---|---|
| 0 | 0x000..0x007 | signature: the four characters "GVR8" (`gSaveSignature`) and four more bytes of the 8-byte buffer | |
| 1..6 | 0x008..0x037 | high scores: 6 x `HiScore` (0x30) | `gHiScores` |
| 7..30 | 0x038..0x0F7 | best times: 32 x `LevelBest` (0xC0) | `gBestTimes` |
| 31..51 | 0x0F8..0x19F | save slots: 6 x `SaveSlot` (0xA8) | `gSaveSlots[0..5]` |
| 52..55 | 0x1A0..0x1BF | checksums: 8 x s32 (0x20) | `gSaveChecksums` |

`eepCheckSignature` compares only the first four bytes. `eepWriteSignature`
`sprintf`s the string into an 8-byte buffer, so bytes 5..8 are whatever the
buffer held after the terminator.

**Checksums** (`eepWriteChecksums`): `gSaveChecksums[0..5]` are the CRC-32 of
each 0x1C-byte slot, `[6]` of the high scores, `[7]` of the best times.
`crcBuffer` ([crc.c](../src/game/crc.c)) uses polynomial 0x04C11DB7 with
initial value 0 and no final xor, the same CRC the asset ids use.
`saveRepair` replaces any part whose CRC fails with its default:
`gSaveSlotDefault` for a slot, `gHiScoresDefault`, and `gBestTimesDefault`
(copied as six 0x1E-byte rows).

All values are big-endian, as the N64 stores them.

### `HiScore` (8 bytes)

| offset | type | meaning |
|---|---|---|
| 0x00 | s32 | score |
| 0x04 | char[4] | three initials and a terminator |

`hiScoreInsert` ([game.c](../src/game/game.c)) inserts a run's score. The
defaults are in `gHiScoresDefault`.

### `LevelBest` (6 bytes)

| offset | type | meaning |
|---|---|---|
| 0x00 | s16 | the best time, in seconds (the end-of-level screen prints it as m:ss) |
| 0x02 | char[4] | initials |

Indexed by the level's `progressIndex` (`gLevels`, [game.c](../src/game/game.c)):
the six worlds' levels take 0..29 in order (world w, level i at (w-1)*5 + i,
where i is 0..2 for the stages, 3 for the boss, 4 for the bonus level).
SPACE BOSS 1 and 2 share 28. Every other level (hubs, cave, assault course,
wayroom, cutscenes, SPBTWEEN) uses 30, and no level uses 31. The defaults
(`gBestTimesDefault`) come with their own initials.

### `SaveSlot` (0x1C bytes)

Most members have no name yet. Their meaning comes from the code that reads
and writes them:

| offset | member | meaning | evidence |
|---|---|---|---|
| 0x00 | `unk00..unk02` | the player's three initials. `unk00 == 13` marks an empty slot | `saveRecordSlot`, `gSaveSlotDefault`, `saveSlotIsEmpty` |
| 0x04 | `unk04` | **levels completed**, bit `progressIndex`. A world's boss bit (3) marks the world done | `levelEndSave`, `gameInitFromSlot`, `slotSelUpdate` |
| 0x08 | `unk08` | **levels completed with every garib**, bit `progressIndex`. All three stages' bits of a world open its bonus level. Bit 29 is tested by the end credits | `levelEndSave`, `bonusLevelOpen`, `setFlythr2` |
| 0x0C | `unk0C` | the score shown for the slot: score + garibs x 10 | `saveRecordSlot`, `levelEndSave` |
| 0x10 | `unk10` | lives (a continued game starts with at least 3) | `saveRecordSlot`, `gameInitFromSlot` |
| 0x11 | `unk11` | difficulty: 0 EASY, 1 NORMAL, 2 TIME TRIAL | [frontend.md](frontend.md#the-13-screens) |
| 0x12 | `unk12` | crystals earned: incremented the first time a world's end warp is taken (exit 3) | `levelTransition` |
| 0x13 | `unk13` | crystals placed in the cave, which is also the hub level (HUB 1..8 = 0..7) the slot returns to | `caveUpdate`, `gameInitFromSlot`, `levelSetup` |
| 0x14 | `unk14` | levels visited, bit `progressIndex` | `stNewLevel` |
| 0x18 | `unk18` | sound-effect volume (0..160) | `gameInitNew`, `gameInitFromSlot` |
| 0x1A | `unk1A` | music volume (0..160) | same |

`gSaveSlots` has a seventh entry, index 6, which is not saved. Practice,
level select, time trial and the attract sequences select it (`gSaveSlotIndex = 6` in
[menu.c](../src/game/menu.c), [game.c](../src/game/game.c),
[cameo.c](../src/game/cameo.c)), so play there never touches the six real
slots.

## Open questions

- What `levelEndSave` compares the garib count with for the all-garibs bit:
  `D_80299394[1]` is unnamed.
- `SaveSlot.pad03`, and the two words `unk04`/`unk08` beyond the 30
  per-level bits. Bit 29 is the SPACE BONUS level's index, which agrees
  with the flow notes' finding that the credits' loop ends up testing only
  world 6.
- Every non-world level shares progress index 30, so their "visited" and
  "completed" bits do not tell them apart. Whether anything reads bit 30 or
  31 is not established.
