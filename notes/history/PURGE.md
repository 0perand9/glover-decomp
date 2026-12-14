# Purging ROM-derived files from the git history (audit of 2026-12-12)

The audit behind the history rewrite the owner approved before publication.
Nothing here has been run on the real repository; the dry runs below were on
throwaway mirror clones. The driver runs the rewrite after every branch has
merged.

## What was looked at

Every path ever committed (`git log --all --name-only --format= | sort -u`:
1,560 paths over 3,029 commits) and every version of each (11,351 blobs),
scanned for: binary content, MIPS instruction lines (`addiu $sp, ...`),
hex-dump lines, `.word`/`.byte`/`.incbin` data, Ghidra output, and the paths
that must never be committed (`baserom.z64`, `*.z64`, `*.bin`, `asm/`,
`assets/`, `assets_dump/`, `boot_dump/`, `demotest_ref/`, `build/`).

Result: **no ROM image, extracted asset, boot code, splat output (`asm/`) or
build product was ever committed**, and no binary file at all. The
ROM-derived content in the history is two files of the func_8016A058 matching
workspace. Every other file with instruction lines quotes them in a
discussion (`src/game/maths.c` and its predecessor `src/code_80147000.c`, 111
quoted lines in 95 KB; `glover.yaml` comments; `tools/MATCHING_GUIDE.md`) and
stays.

No currently tracked file had ROM data in an old version only: the scan
finds no path whose earlier versions are listings while its current one is
not, so no `--blob-callback` or `--replace-text` pass is needed. The tree at
the tip of `feat/notes-tidy` is the same tree after every variant below
(checked: `rev-parse feat/notes-tidy^{tree}` is identical before and after),
so the rewrite changes no file anyone builds from.

## Required: ROM-derived

| path | versions | size (largest / all versions) | why |
|---|---|---|---|
| `notes/func_8016A058/asmdiff.html` | 16 | 2,087,005 B / 33.1 MB | a side-by-side page of the ROM's disassembly of func_8016A058 (5,935 instruction lines) against the build |
| `notes/func_8016A058/ghidra.c` | 1 | 111,014 B | Ghidra's decompilation of the ROM's func_8016A058 |

Both were removed from the tree on 2026-12-12 (`feat/notes-tidy`).

## Recommended: scratch and workspace (no ROM bytes)

Removed from the tree the same day; they hold no ROM content, so purging them
is housekeeping, not a requirement.

| path | versions | all versions | what |
|---|---|---|---|
| `w` | 6 | 23.6 KB | a workspace script for func_8016A058 at the top of the tree |
| `y6.c.out` | 1 | 105 B | a scratch compiler error log |
| `ws/` | 24 paths, 25 versions | 464 KB | scratch C (whole-object candidates, single functions, a symbol patch) |
| `tools/MATCHING_GUIDE.md.orig` | 1 | 65 KB | a stale copy of the matching guide |
| `notes/func_8016A058/sections.c`, `sections.c.*`, `head_wip.c.*`, `types.h.*`, `viewer.py.bak`, `wire.py.ok`, `func_8016A058.c` | 179 paths, 204 versions | 15.9 MB | timestamped snapshots of the function's candidate C |

Optionally the whole `notes/func_8016A058/` (275 paths, 51 MB over all
versions). Its five files still worth reading were moved to
`notes/history/func_8016A058/` (HANDOFF.md, LINKING.md, MAP.md,
ODDITIES_2026-12-09.md, addrscan.py); purging the old directory keeps their
current content and drops the versions from before the move.

## The paths file

`--paths-from-file` format (blank lines and `#` lines are ignored; a line
without a prefix is a literal path, a trailing `/` a directory):

```
# required: ROM-derived
literal:notes/func_8016A058/asmdiff.html
literal:notes/func_8016A058/ghidra.c
# recommended: scratch and workspace, removed from the tree on 2026-12-12
literal:w
literal:y6.c.out
literal:ws/
literal:tools/MATCHING_GUIDE.md.orig
glob:notes/func_8016A058/sections.c.*
glob:notes/func_8016A058/head_wip.c.*
glob:notes/func_8016A058/types.h.*
literal:notes/func_8016A058/viewer.py.bak
literal:notes/func_8016A058/wire.py.ok
literal:notes/func_8016A058/sections.c
literal:notes/func_8016A058/func_8016A058.c
```

The rewrite, on a fresh clone (filter-repo refuses anything else) after every
branch is merged:

```
git clone --no-local --mirror /path/to/glover /tmp/glover-purge.git
cd /tmp/glover-purge.git
nix-shell -p git-filter-repo --run \
    'git filter-repo --invert-paths --paths-from-file /path/to/purge-paths.txt'
git reflog expire --expire=now --all && git gc --aggressive --prune=now
git rev-list --all --objects | grep -E 'asmdiff\.html|ghidra\.c'   # must print nothing
```

Then check the tip: a clone of the result, `baserom.z64` and the two
toolchains linked, `make verify`, and compare `main^{tree}` with the
unrewritten repository's (identical, since the purged paths are no longer in
the tree). Every commit hash changes: open worktrees and branches made before
the rewrite must be recreated from the rewritten repository, not merged into
it, or the purged blobs come back with them. Clear the stash first (`git stash clear`: the
primary holds 2 entries from matching-era branches, and the older ones live
only in the stash reflog, which this audit and filter-repo do not see; both
hold source edits only, checked); `refs/remotes/origin/*`
needs the same treatment on the remote (force-push, or publish from the
rewritten mirror only).

## Dry run (mirror clone of the primary, all 6 branches, 2026-12-12)

| variant | commits | pack after `gc --aggressive` |
|---|---|---|
| as is | 3,029 | 10.95 MiB |
| required only | 3,029 | 10.73 MiB |
| required + recommended (the file above) | 3,025 | 10.42 MiB |
| required + `w`, `ws/`, `y6.c.out`, `.orig`, all of `notes/func_8016A058/` | 3,007 | 10.21 MiB |

The two ROM-derived files are small once packed (the sixteen asmdiff.html
versions delta against each other), so the purge is about content, not size.
The repository is small either way: the largest contributors are the source
itself and `glover.yaml`'s 300 versions.

## Currently tracked, ROM-derived, and part of the build: owner's decision

Not proposed for purging, because the build needs them and a matching
decompilation normally carries them; listed so that publishing them is a
decision rather than an accident. Purging any of these means first changing
the build to extract the bytes from `baserom.z64` instead, as it does for the
IPL3, and then purging both the current and the old paths.

| path (old paths in the history) | what |
|---|---|
| `lib/ucode/src/{rspboot,gspF3DEX_fifo,gspSprite2D,aspMain}.s` (`src/rsp/*.s`) | Nintendo's RSP microcode as armips source that rebuilds it byte for byte: a disassembly of SDK binaries, 87 KB (notes/MICROCODE.md) |
| `lib/libultra/src/**/*.s` (`src/libultra/**/*.s`) | libultra's hand-written assembly objects, generated once from the ROM's disassembly and maintained by hand |
| `lib/libsn/src/exception.s` (`src/sn/exception.s`) | SN Systems' exception code, from the disassembly |
| `src/linker_debris.s` (`src/sn/linker_debris.s`) | the bytes SN's linker left between objects, as `.word`/`.byte` data |
| `src/header.s` | the cartridge header |
| `src/game/acostab.c`, `atantab.c`, `messages.c`, `sfxdata.c`, and the initialisers in every game file | the game's data written as C (tables, every message string, sound-effect streams): the ordinary content of a matching decompilation |

## Personal data and paths (report only)

- **Author e-mails** in commit metadata: the owner's personal address (2,969
  commits), an agent's personal address (26, author name "agent"), `agent@local`
  (8), `noreply@anthropic.com` (26, plus one as committer). If any should not be public, add
  `--mailmap` to the same filter-repo run. (Done before publication: every
  commit now carries the owner's GitHub no-reply address.)
- **Home paths**: the owner's home-directory path appears in 132 diff lines
  (the venv, the primary checkout, the SDK reference checkouts) and in
  current files (HANDOFF.md's dispatch brief, `notes/reconcile/proto.py`'s
  default `PYTHON`, `notes/assets_build/shift_test.sh`, `sprite.c` and
  `notes/SDK_REFERENCES.md` naming the local reference checkouts).
  `/tmp/claude-1000/...` scratch paths appear 9 times (diff headers of old
  patches). Expected; nothing else personal.
- **No secrets**: no key, token, password or private-key pattern anywhere in
  the history.
- The game's own debug path `c:\n64\oddballs\incbins\records\%s.moo` is a
  string in the ROM (debug.c), not ours.
