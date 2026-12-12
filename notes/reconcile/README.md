# notes/reconcile

Making the game's files (src/game/, src/audio/; tools/refactor/files.tsv) agree on their structs, globals and
prototypes without changing a byte of the ROM. Read `STATUS.md` first.

| file | what it is |
|---|---|
| `STATUS.md` | what is reconciled, what is left and in what order |
| `EXCEPTIONS.md` | every place that keeps a declaration of its own, and why; the choices the ROM did not make |
| `../history/reconcile_CHECKIN_step3.md` | the check-in after the prototype pass (historical) |
| `INVENTORY.md`, `inventory_functions.md`, `inventory_globals.md`, `inventory_structs.md` | generated: every disagreement between declarations |
| `inventory_classes.md` | generated: struct definitions grouped by the object they describe |
| `objcheck.baseline` | digest of every C object of a verified build |

The shared declarations are the module headers, `include/<module>.h` (until
2026-12-10 `structs.h`, `functions.h` and `variables.h`); the rules are in
`include/README.md`, and `tools/refactor/headers.py` says which header a
declaration belongs in.

## Tools

All run from the repository root. `objcheck.py` needs nothing; the others
need the project's nix-shell, and those that parse C need pycparser as well:

    nix-shell shell.nix --run "nix-shell -p 'python3.withPackages(p: [p.pycparser])' --run '...'"

| tool | does |
|---|---|
| `inventory.py` | the inventory. `--check-cc1` verifies its layout rules against the compiler |
| `classes.py` | groups struct definitions by shared address, shared parameter, shared member; `--group NAME` drafts a merged layout |
| `objcheck.py`, `make objcheck` | rebuilds the C objects and compares each, as linked, with the baseline |
| `proto.py` | one function's prototype into its defining file's header, out of every file (`land`, `auto`); or callers brought into agreement where the type is not shared yet (`align`) |
| `var.py` | one global into its object's header; `check`: the .bss rule, measured on the built objects |
| `retype.py` | one file adopts a shared struct: by name (`adopt`) or by offset (`fit`) |
| `member.py` | a free-standing global becomes the member of its object, file by file |
| `orphans.py` | comments left behind by removed declarations |

Each of `proto.py`, `var.py` and `member.py` undoes its own change when an
object differs or `make verify` fails, so a failed run leaves the tree as it
was. They never write a file listed in `proto.FROZEN`.

## How a struct is reconciled

1. `classes.py --group Name`: which definitions are the same object, the
   members each file's code reaches, where they conflict.
2. Settle each conflict from the code that reaches the bytes (the load and
   store instructions; a struct copy against an indexed access). Where
   nothing decides, pick one and write CHOICE at the member.
3. Write the definition in its owner's header (`tools/refactor/types.tsv`; the typedef in `include/types.h`) with the evidence. `make objcheck`
   (nothing uses it yet).
4. `retype.py fit FILE Local Shared` per file, `make objcheck`, commit.
5. `var.py land` for the objects of that type; `member.py` for the symbols
   inside them.
6. `orphans.py`, and read what the deleted definitions' comments said: the
   evidence in them belongs at the shared definition.

## Traps met

- A second identical `typedef` is an error under this cc1, so a name in
  a module header cannot also be defined in a `.c`; a generic name (`Actor`) that
  a file used for something else has to be renamed there first.
- `tools/asm_processor.py` takes a prototype wrapped over two lines for a
  definition. One line each.
- zsh does not word-split `$var`: a loop over "A B" pairs passes one
  argument. Cost one wasted run.
- cpp reports a multi-line macro call's contents on its first line, and a
  member access written in a macro body on the line of the macro's use.
  `retype.py` handles both and says so when it renames by name only.
- Comparing raw objects is too strict for member conversions (see
  `objcheck.py`'s docstring).
