# func_8014308C: five more shapes (allc-mid, second round)

Handed over with the function; these were measured after
`notes/nearmiss/func_8014308C_premises_tested.c` was last written and are not
in it.  ROM: 72 instructions.  Whole-TU build, `-O2 -G0`, scored against the
ROM at the function's address; the pair is (instructions built, words equal at
the same position).

| shape | source of the loop body | result |
|---|---|---|
| `A_ifelse`  | `if (p->unk20 == 0x3C) { alloc; work } else { p->unk1C = 0; }` | (73, 16) |
| `two_ifs`   | `if (== 0x3C) { alloc } else { unk1C = 0 }` then `if (== 0x3C) { work }` | (75, 25) |
| `two_ifs_b` | the same with the first test written `!= 0x3C` and its arms swapped | (77, 19) |
| `ptr_if`    | first `if` as in `two_ifs`, second test `if (p->unk1C != 0) { work }` | (75, 25) |
| `k_var`     | `A_ifelse` with `s32 k = 0x3C;` declared before the loop and `p->unk20 == k` | (73, 16) |

`alloc` is the `unkC8` test, `func_80141720` and the `func_8013FCDC(0x40, 1,
"statMtx")` store; `work` is the eleven matrix calls.  The exact text of each
is in `func_8014308C_round2_shapes.py` next to this file (it needs the scratch
helper `sw.score`, which builds the TU and compares; any whole-TU scorer does).

None reaches 72.  A pre-loop local for 0x3C (`k_var`) is folded back to the
literal and changes nothing, so the "0x3C is a pre-loop local" reading of the
loop.c threshold finding needs something cse cannot see through.  The old
71/72 body was NOT rebuilt in this round.
