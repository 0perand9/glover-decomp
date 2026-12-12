# notes/history: the matching era, kept for reading

Everything here is historical: true when written, superseded since, and not
the authority for anything (the source comments, `notes/matching/` and the
documents one level up are). Counts, "next steps" and "still open" in these
files are stale. Notes written before 2026-12-10 name the game's files
`code_XXXXXXXX`; `notes/FILES.md` maps them to today's names. Everything
deleted from `notes/` in the 2026-12-12 tidy is in git history.

| file | what it is |
|---|---|
| `HANDOFF_HISTORY.md` | the chronology split out of HANDOFF.md: what each round did, superseded plans, the old "do these next" lists, closed questions, unmerged-branch notes |
| `PURGE.md` | the audit of ROM-derived paths in the git history, and the filter-repo list for the rewrite before publication |
| `ALLC_LOW_REPORT.md` | feat/allc-low (2026-12-07): the eleven front-end pragmas it landed |
| `ALLC_MID_NOTES.md` | feat/allc-mid (2026-12-07): mechanisms found (pool padding, ...) not written at a site |
| `ALLC_MID2_NOTES.md` | feat/allc-mid2 (2026-12-07): func_80162FF8 and func_8014308C, how the latter closed |
| `allc-8018_NOTES.md` | feat/allc-8018 (2026-12-07): the parser objects' data pragmas and functions |
| `BOUNDARY_CANDIDATES.md` | a snapshot of `tools/find_boundaries.py` over the then-uncarved code, and why fill finds boundaries |
| `ESCALATION_WORKFLOW.md` | the model-escalation dispatch tiers used from 2026-10-31 |
| `FOLLOWUP_REQUESTS.md` | the cross-module requests collected after refactor step 2 (2026-12-10) |
| `IO_REST_NOTES.md` | libultra `io` 0x801CF410..0x801D1C50: carving, codegen facts, the `.bss` COMMON chain |
| `LIBAUDIO.md` | libaudio's four objects while three functions were blocked on assembler rules |
| `RODATA_LAST_BLOBS.md` | the last eight `.rodata` blobs of C objects moved into C (2026-12-09) |
| `SDK_LIBRARIES.md` | how the original build organised the SDK code: evidence vs inference (before notes/LIBRARIES.md) |
| `TU_BOUNDARY_PLANS.md` | the two TU split plans: A executed, B (screen.c) superseded |
| `reconcile_CHECKIN_step3.md` | the reconcile check-in after the prototype pass |
| `func_8016A058/HANDOFF.md` | the largest function's matching log (playerStateUpdate, 7,731 instructions), session by session; "The vector-access mechanism" is cited from include/maths.h |
| `func_8016A058/LINKING.md` | how it was linked into the ROM; cited from linker_scripts/symbol_addrs.txt |
| `func_8016A058/MAP.md` | its shape: head, the 45-slot switch, tail, the cases |
| `func_8016A058/ODDITIES_2026-12-09.md` | the measurements behind resolving fourteen of its twenty ODDITY tags |
| `func_8016A058/addrscan.py` | the search the player object's member bases rest on (include/player.h) |
| `objects/<file>.md` | per-object "state and findings" notes from matching, named by today's file: camera (also cited from include/maths.h), game, input (cited from include/input.h, maths.h), levelcode, menu, nme, nmeai, nmetype, platform, player, sound, water, worldobj |
| `nearmiss/` | the near-miss archive: rule-2 rejected candidates (`*_INADMISSIBLE*`, `*_REJECTED_*`), probes and decodes the matching guide cites, diagnoses; `nearmiss/README.md` is its (stale) inventory. Every function in it has landed |
| `patches/REJECTED-fixup_asm-sdk-narrow-shift.patch` | an assembler rule that worked and was refused as the wrong kind of rule (README.md, "Compiler") |
| `patches/fixup_asm-mulmul-label.patch` | the multiply->multiply-across-a-label rule as first proposed (applied since; cited from env.c) |
| `patches/find_boundaries_strict_is_code.py` | the COP0-aware instruction validator proposed for find_boundaries.py, deliberately not applied |
