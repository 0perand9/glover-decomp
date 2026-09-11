# `func_8014B110` (code_8014A5C0, 148 insn) — the aggregate at `D_8028DA38` is found

`func_8014B110_structure_84of148.c` is a **standalone** candidate (own copies
of the types, so `tools/try_match.sh` can score it). It is not a drop-in for
`src/code_8014A5C0.c`; see "integrating" below.

## What the blocker was, and what it actually is

The previous diagnosis was right about the mechanism and had not found the
object. Both halves are now settled.

### 1. The enclosing object is `ListB D_8028D9C0`, and `D_8028DA38` is its member at +0x78

`src/code_8014A5C0.c` already declares `extern ListB D_8028D9C0;` with
`ObjB head` (0x74 bytes) followed by `s32 count`. That puts

    &D_8028D9C0 + 0x74 == 0x8028DA34   (count, already identified)
    &D_8028D9C0 + 0x78 == 0x8028DA38

so `D_8028DA38` is simply the next member. The type is `Gfx *`: the global
display-list write pointer.

Why this is not the forbidden one-field wrapper:

* `ListB` already has two members. Adding a third is not a wrapper.
* The sibling list object in the same file, `ListA D_802892D8`, demonstrably
  carries members past its own counter — `D_802892D8.unk3C` and
  `.unk40`, both used by `func_8014D66C`'s callers in this very file. A member
  after the counter is this file's established shape, not an invention.
* The object provably extends past `0x8028DA3C`: `D_8028DA40`
  (= `&D_8028D9C0 + 0x80`) is referenced as an array base from
  `func_8014D66C` and from `0x8011CF74` / `0x8012041C`. So the unreferenced
  word at +0x7C is an interior member, not a wrapper's tail padding.
* Nothing contradicts it. Every other reference to `D_8028DA38` in the ROM is
  a single use in its basic block (`0x8011CF18`, and the `-O0` files
  `code_80139D70.c` and `code_80145680.c`), and a single use compiles
  identically under either declaration — see the probe below. This is the
  opposite of the `func_8014BE1C` situation that killed the scalar-as-array
  spelling, where the ROM contradicted itself under one declaration.

The type also reads correctly against the library: `code_80145680.c` already
has the SDK's documented idiom, `ctx->unk3C = D_8028DA38; ... D_8028DA38 =
ctx->unk3C;`, and `src/sprite.c`'s `func_801CD578` is the other end of it —
it builds a display list and leaves the advanced pointer in the sprite's
`+0x3C`. So `ctx` there is a `Sprite *` and `unk3C` is its display-list field.

### 2. The codegen rule, proved with a probe

Compiled with `tools/sn272/cc1-sn0001 -O2 -G0`:

| source | code |
|---|---|
| `extern Gfx *SCAL;` read and written in one block | `lw $2,SCAL` / `sw $2,SCAL` (→ `lui $at,%hi` + `%lo($at)` each time) |
| `GL.glistp` (member at +0x78) read and written in one block | `la $17,GL+120` once, then `lw $2,0($17)` / `sw $2,0($17)`, with `$17` **callee-saved and held across the call** |
| `GL.glistp` used once per block, in two arms of an `if` | `lw $3,GL+120` in each arm — i.e. back to the plain `lui`/`%lo` pair |
| a genuine one-field wrapper at offset **0**, twice in one block | *also* `la $17,WR` + `0($17)` |

The ROM does all three of these to `D_8028DA38` inside `func_8014B110`: the
two entry-test reads at `0x8014B140` and `0x8014B158` are single uses in
separate arms and use the `lui`/`%lo` form, while the read at `0x8014B230`
and the write at `0x8014B328` share `$s1 = lui/addiu %lo(D_8028DA38)` held
across three calls. One declaration explains all four references; the
apparent inconsistency is just CSE scope.

Note the last row: offset 0 gives the register form too, so the codegen alone
cannot tell a one-field wrapper from a real member. The wrapper is ruled out
on evidence, which is the right reason.

## What is still wrong: 3 words, and a second TU-level cause

With the object right, the candidate reproduces the function's whole
structure. The first divergence is at `0x8014B240` and everything after it
shifts by one word, which is what drags the reported score down to 84/148.
The actual residual is:

* **`code_8014A5C0` does not own its FP constant pool.** `D_801064C0` =
  1024.0 and `D_801064C4` = 2.0 are cc1's own literals, not externs. Written
  as `extern f32`, cc1 must reload them after every call and the divisor never
  reaches `$f20`; written as the literals `1024.0f` and `2.0f`, cc1 puts
  1024.0 in `$f20` and holds it across all three calls — exactly the ROM.
  Both addresses lie inside that TU's rodata run `[0x80106434, 0x801065F4)`,
  which the yaml currently declares as belonging to no object. This is the
  `func_801877C0` pattern from HANDOFF: the diff was register *names* around
  FP constants, and the cause was pool ownership. **Declaring that run as
  `code_8014A5C0`'s `.rodata` is a prerequisite for this function** (and
  probably for others in the TU).
* **A local-alloc tie between two symmetric subexpressions.** After the pool
  fix, the two position arguments are computed in the right order with the
  right opcodes; only `$f2` and `$f4` are exchanged between
  `obj->sx / 1024.0f` and `img->unk0E / 2.0f`. In the ROM that assignment
  leaves the `mul.s`/`mul.s` hazard slot at `0x8014B288` empty, so sched1
  emits a `nop`; under the swapped assignment the `lwc1 obj->x` becomes
  schedulable into that slot, which both fills the nop and shortens the
  function by one word. Fixing the register pair fixes the length too.

## Integrating

The candidate's private types must be folded into `src/code_8014A5C0.c`'s
existing ones. Three of them need extending, and each extension is forced by
this function alone:

* `ListB` gains `/* 0x78 */ Gfx *dl;` — the whole point above.
* `ObjB`'s `pad0C[8]` / `pad16[0xA]` must resolve into
  `f32 x; f32 y;` at 0x0C/0x10 and `s32 sx; s32 sy;` at 0x18/0x1C, and
  `pad70[4]` into an `Anim *`.
* `Sprite` gains `Gfx *dl` at 0x3C. `Sprite`'s existing `unk34` (`Tile *`) is
  the field the animation branch writes through as `obj->sprite.rects->unk08`.

Watch the base-register spellings: the ROM reaches `Sprite+0x28` and
`Sprite+0x34` through `obj` (`0x50($s0)`, `0x5C($s0)`) but `Sprite+0x3C`
through the `&obj->sprite` pointer (`0x3C($s2)`). Spelling the first two as
`sp->...` costs two words.
