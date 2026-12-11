# Naming convention

How the game's own symbols get names, now that the code is C and the
structure is understood (notes/CALL_TREE.md). This is the rule set the
phase-2 agents follow; tools/rename.py applies it mechanically and
notes/names/*.tsv records every name with its evidence.

## The one rule

**A name must be justified by evidence, and the evidence is recorded.** A
wrong confident name is worse than `func_XXXXXXXX` / `unkXX`: the address
name at least does not mislead. Every row of a table in notes/names/ carries
its evidence in the last column, in a sentence a reader can check against the
code (a string the function prints, the SDK call it makes, the caller that
uses the value, the structure it shares with SDK sample code). Where the
evidence is long or a judgement, put it as a comment at the definition too.

What counts as evidence, strongest first:

1. **The ROM's own words.** A debug message that names the routine or the
   object: `"DMAGetSize:%d\n"` printed by func_80141C2C, `"Jalloc
   initialised"`, `"NMEInitInstruction:error, unrecognised ..."`, an
   allocation tag passed to `jalloc` (`"Garib"`, `"Footprint"`,
   `"CamColSph"`: the function that allocates "X" builds an X), a profiler
   label (`profStart(2, "CONTROL")`), the label a function hands to
   `stopDrawing`/`startDrawing` ("domenu", "titlescn", "loadlevel" -- the
   message is "Stop Drawing Requested from '%s'", so the label is the
   requester's). Where the ROM spells a name (`Jalloc`, `DMAGetSize`), use
   its spelling; where it gives a lower-case label (`domenu`), camelCase it
   at the visible word boundaries (`doMenu`) and quote the label in the
   evidence.
2. **SDK identity.** A copy of SDK or SDK-sample code takes the SDK's name
   for the role (`schedAddClient` is the SDK's osScAddClient, written in the
   game's prefix style because the game's copy is not the SDK's object), and
   an SDK object's symbols keep the SDK's names exactly.
3. **Behaviour read off the body and its callers**: what it computes, what
   it is passed, what reads what it writes (`vec3Cross`, `randInt`,
   `gameLoop`). This is the common case. Say what the body does, not what
   you think the game uses it for, unless a caller shows that too.
4. **Position and role in the call tree** (`levelUpdate`: called by the game
   loop in the in-level modes, profiled as "Main").

Not evidence: a resemblance to another game, a guess at what a number
"probably" means, a name that reads well. If only part is known, name only
that part (`schedTimerLoop`, not `palRetraceEmulation`) or leave it.

## Partly known

- Keep `func_XXXXXXXX`, `D_XXXXXXXX`, `unkXX` until a use shows the
  meaning. There is no half-way prefix: no `maybeFoo`, no `unk_foo`.
- A struct member keeps its offset name (`unk3C`) until its type and one use
  explain it; then it is named, and the offset stays in the `/* 0x3C */`
  comment that every definition already carries.
- A struct type whose role is known but whose layout is not complete is still
  named (`Jalloc` has every member; `Actor` has many `unkXX`). Name the type
  first, members as they come.
- Two values whose meaning is shown but whose identity is not (two flags set
  together, never read apart) are named for what is shown (`gSaveSigned`,
  set when the EEPROM carries "GVR8"), not for the purpose you infer.

## Spelling

| what | form | examples |
|---|---|---|
| function | lowerCamelCase, verb-ish, subsystem prefix where one exists (below) | `jalloc`, `jfree`, `schedAddClient`, `vec3Cross`, `textPrint`, `gameLoop` |
| original name the ROM prints | as printed | `DMAGetSize`, `DMAMemory` |
| thread entry | `...Thread` / SDK-sample `...proc` | `boot`, `idleproc`, `mainproc`, `graphicsThread`, `schedGfxThread` |
| global variable | `g` + UpperCamelCase | `gJalloc`, `gGameState`, `gDisplayListHead`, `gSaveSlots` |
| file-scope (`static`) variable | `s` + UpperCamelCase | `sWindowPos` |
| file-scope function | as a function | |
| struct / typedef | UpperCamelCase, the ROM's tag where it allocates one (`jalloc(.., "Garib")` -> `Garib`) | `Jalloc`, `JallocBlock`, `Actor`, `Plat`, `ProfTimer` |
| struct member | lowerCamelCase; `unkXX` until known | `lastStatic`, `clientList`, `sentinel`, `count` |
| enum constant, macro | UPPER_SNAKE | `GAME_MODE_LEVEL` |
| inline helper in a .c | lowerCamelCase (as `vecSub`, `step8`, `loadModel` already are) | |
| local variable | short lowerCamelCase; `spXX`/`argN` until meaningful | |

Abbreviations in use, so they stay consistent: `vec3` (x, y, z),
`vecXZ` (ground plane: x and z only), `quat`, `mtx`, `gfx`, `dl` (display
list), `eep` (EEPROM transfer), `prof` (profiler), `lzss`, `crc`, `dma`,
`sched`, `text`, `save`, `jalloc`/`jfree` (the ROM's "Jalloc").

### Subsystem prefixes

Not compulsory, but where a subsystem has a clear owner record or a family of
calls, its functions share a prefix so that a call site reads its subsystem:

| subsystem | prefix | example |
|---|---|---|
| core: allocator | `jalloc`/`jfree` | `jallocStatic`, `jfreeDynamic` |
| core: scheduler | `sched` | `schedCreate`, `schedGetGfxTaskQ` |
| core: profiler | `prof` | `profStart` |
| core: save | `save` (queue requests), `eep` (the transfers) | `saveStoreSlots`, `eepWriteSlots` |
| core: maths | `vec3`, `vecXZ`, `quat`, `mtx`, `mtxStack`, `angle`, `box` | `vec3Normalize` |
| core: text | `text` | `textPrint` |
| core: graphics task | `gfx` | `gfxCloseTask` |
| physics | `actor` (one actor's motion and collision), `actors`/`physics` (all of them), `poly` (one collision triangle), `ball`, `vel` (velocity helpers); `platCarry`/`platVelocityAt` take world's `plat` because their subject is the platform | `actorUpdate`, `actorCollidePoly`, `polyInit`, `ballHit` |
| frontend | `menu` (state machine), `menuFade`, `fgObj`/`fgSwing` (the "FGObj" objects), a screen prefix per screen (`title`, `slotSel`, `options`, `records`, `credits`, `nameScr`, `difficulty`), `screenSpr`, `spr`, `backdrop`, `screenFade`, `hud`, `debris`; labels the ROM hands stopDrawing keep their spelling (`initTitleWait`, `slotSelDone`, `actContGame`, `cheatStart`, `actStNg`) | `menuNavigate`, `fgSwingArrive`, `screenSprDraw` |
| player: controllers | `pad` (port records, read-back, demo playback) | `padRead`, `padReadDemo` |
| player: Glover | `player` (the record `gPlayer`, the actor `gPlayerActor`, states `PLAYER_STATE_*`) | `playerSetState`, `playerDamage` |
| the others | chosen by their phase-2 owner from the records they own (`plat`, `garib`, `actor`, `nme`, `ball`, `cam`, `hud`, `sfx`, ...) and added to this table | |

## What is never renamed

- **SDK symbols**: everything defined by src/libultra/, src/libaudio/,
  src/sp/, src/libgcc/, src/rsp/, and the SDK names in
  linker_scripts/symbol_addrs.txt. Their names are the SDK's.
- **SN's symbols** (`sn_*`, src/sn/), named by the owner's ruling.
- **The game's address-named aliases of SDK routines** in
  linker_scripts/hardcoded_syms.txt (`func_801D0480 = osCreatePiManager;`)
  are NOT given new game names: they take the SDK's. A row whose old name has
  such a line collapses the alias (rename.py deletes the line); the game's
  callers keep their own declarations under the SDK name. The 20 the game
  used are done (notes/names/sdk.tsv, owner ruling 2026-12-11); the SDK
  objects that define those addresses lose the second name from their
  symbol digests, so their objcheck baseline entries are re-saved.
- **Section and segment symbols** splat and the linker scripts generate
  (`*_TEXT_START`, `main_BSS_START`, ...), and `jtbl_*`.
- **A function with a `#pragma GLOBAL_ASM`** (its .s file is named after it;
  only func_80191284 is left): rename.py refuses it.
- **Address-named symbols the assembly still needs** are renamed only through
  rename.py, which adds the new name to linker_scripts/symbol_addrs.txt so
  that the next split writes it into the assembly. Never rename one by hand.

## Mechanics

1. Put the rows in a table under notes/names/ (one per subsystem:
   `core.tsv`, `player.tsv`, ...; the format is in tools/rename.py's
   docstring). One table per agent avoids textual conflicts between tables.
2. `python tools/rename.py check notes/names/X.tsv`: refuses a new name that
   is already used in code (comments do not count), in the linker scripts or
   in the linked ELF, a keyword (or `main`, which gcc treats specially), a
   duplicate row, a pragma'd function.
3. `python tools/rename.py apply notes/names/X.tsv`, then `make objcheck`
   (objcheck.py maps renamed symbols back through the tables, so the baseline
   stays valid), then a clean split and `make verify` when linker_scripts/
   changed (rename.py says so).
4. Commit the table with the renames. After a merge conflict in a renamed
   file: take either side, then `rename.py apply --merge` every table, which
   re-applies whatever rows the merged text still spells the old way.
   Member rows already applied (the definition has the new name and no
   access spells the old one) are skipped; `--force-members` re-runs them all.
   A chain may continue in another table: every table under notes/names/
   links chains, so one table checks clean on its own.
5. Members: `member` rows go through notes/reconcile/retype.py's type-aware
   renamer and need pycparser (notes/reconcile/README.md has the shell).
6. Renaming a symbol in include/*.h is a change to a shared declaration: add
   a line to notes/reconcile/RENAMES.md pointing at the table.
