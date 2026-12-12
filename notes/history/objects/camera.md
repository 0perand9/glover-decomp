# code_80162BE0 — 7 of 8, with what it added to the method

`src/code_80162BE0.c` is run 28's object, vram `[0x80162BE0, 0x80165338)`: the
camera. Seven of its eight functions are C and the object owns its `.rodata`
run (ROM `0x84A0..0x870C`). `func_80162FF8` is a pragma that is byte-exact
through the link with one initialiser nothing reads, held for the owner
(`notes/history/nearmiss/func_80162FF8_1292of1292_NEEDS_RULING.c` and `.patch`; it
was 1280/1292 without). The per-function reasoning is
in the comments above each function; this file is the parts another object
can reuse.

## 1. The vector macro: `(&obj.member)->x` is not `obj.member.x`

    #define VSUB(d, a, b) { (d)->x = (a)->x - (b)->x; (d)->y = (a)->y - (b)->y; (d)->z = (a)->z - (b)->z; }
    VSUB(&sp10, &D_8028F8E0.unk34, &D_8028F9C8.unk004.unk34);

With every operand taken as a pointer, each address is a pseudo; cse shares
it within the extended block and combine folds it back into an absolute
access wherever it ends up with one use. So an object read at ONE site in the
block is three absolute loads, and one read at several sites keeps `0($reg)`
for x with y and z absolute — the "pointer temporary" rows of the table in
`notes/history/func_8016A058/HANDOFF.md`, without a pointer variable in the source.

Measured:

| site | direct members | macro |
|---|---|---|
| `func_80162FF8`, the eye's position at five sites | 11 words short | the ROM's |
| `func_8014CF98` (`src/code_8014A5C0.c`), camera position − eye position in a loop with a call, camera object declared as below | 207/261 | 261/261 (unlinked, relocations resolved) |
| same, camera members direct and the file's block-local `pos` for the eye | 211/261 | |
| `func_80165230`, `func_801648E0` (five statements) | byte-exact | byte-exact |

So the macro is required at two sites in two files and neutral everywhere
else it was tried; a block-local pointer matches `func_80162FF8` too but stops
matching `func_8014CF98` once the camera position is a real member. As
`static __inline` it is three words long, as `do { } while (0)` five short.

## 2. cse's canonical register depends on where the value is used LAST

`cse.c` `make_regs_eqv`: when `new = old` is seen, `old` stays the register
every later use is rewritten to, unless `new`'s last use lies beyond the end
of the path being scanned (or its first before the start) AND is later than
`old`'s last use. Paths are re-scanned with each followed branch not taken,
and those re-scans end at the branch's join label.

Consequence, closed two sites of `func_80162FF8`:

* `a = f(); sp20.z = a; if (ABS(a) < 0.05)` tests and negates `a`'s register
  when `a` is used again later in the function, and the ABS temporary's own
  register (the ROM's `c.lt.s $f20,$f0` / `neg.s $f0,$f0`) when it is not.
  **A value the ROM keeps in the call's return register through an ABS/MIN/MAX
  was not a function-wide variable.**
* A value in two different registers at two sites was two variables (the
  angle at 0x8016384C is in `$f6`, the function-wide one in `$f4`).

And the site that stayed open until 2026-12-07: a copy `n = T` survives both
cse passes as a separate, block-local pseudo if a label reached by more than
one jump stands between the copy and `n`'s last use during cse1 and cse2
(reproduced by experiment, but no ordinary source leaves such a label and no
instruction) -- **or if `n` was already assigned before the path cse is
scanning**. That is the other half of the same condition in `make_regs_eqv`
(`uid_cuid[regno_first_uid[new]] < cse_basic_block_start`), which the
paragraph above left out. With `Plane *p = NULL;` at the declaration the
copy stays, flow deletes the initialiser, the variable is a quantity of the
one block and local-alloc gives it `$s0`: all twelve words, linked.

**The general form, worth trying wherever a value the source "obviously"
keeps in one variable sits in a block-local register after being tested in
an earlier block: the variable was assigned twice.** An initialised
declaration is enough. Where the earlier assignment sits decides it: ahead
of the path cse scans it works, inside it the copy is merged again (the
near-miss file has the placement rows).

## 3. Reading register allocation off `.lreg`

`;; Register N in M.` lines are local-alloc's; it runs first and takes the
lowest free call-saved register for each block-local quantity that crosses a
call, in `qty_compare` order. A global pseudo then gets what is left. So when
a value the source obviously keeps across blocks sits in `$s0` and two
block-local address temporaries in `$s1`/`$s2`, the value was block-local too
at allocation time.

## 4. The rodata carve

Run 28 is the period assembler's pool (doubles at 4 mod 8, no strings, no
jump table). Two cuts in `symbol_addrs.txt` (0x801074FC, 0x801076FC) and the
hand-placed pair pragma; the eight fill bytes below it (0x8498) and the four
above (0x870C, non-zero) are standalone subsegments of their own, so no
`--pad-rodata16` is needed and nothing rides on a function's `.s`.

Pool constants no harness checks: 0x80107680 is `2.0 * 3.141592654 / 3.0`,
0x801074DC is the float nearest 4/15.

## Open, and not this object's to settle

- The camera object's base: 0x8028F9C8 or 0x8028F9C4 (see the declaration).
- `func_8015B524`'s fourth parameter is `Ctx *` in `src/code_80155B90.c`;
  `func_801648E0` passes the eye's `Actor.unkD8` there, so `Ctx` is the
  collision record (`struct ActCol`) under another tag.
- `Pad190` is based at 0x801FAA90 here and in three files, at 0x801FAA92 in
  `src/code_8010E0D0.c` and `src/code_8011C7F0.c`.
- `notes/history/func_8016A058/addrscan.py` reports 0x8028FABC as related to
  0x8028FB24 at 0x801642FC; it is a stale register, the access is 0x8028FB28.
