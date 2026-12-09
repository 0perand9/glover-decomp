# Revisiting what landed on the blanket instruction (2026-12-09)

README.md, "Landed on a blanket instruction", lists byte-exact functions merged
on the owner's "its okay if some results are weird. those will be fixed later"
(2026-12-07) without passing the admissibility test one by one. This round
took the C-side items (not the run 15/16 seam, `-O3` or the `fixup_asm.py`
rules). Branch `feat/blanket-revisit`. `make verify` identical before and
after; every row below is an annotation, no function's C changed.

Method: each candidate was built into its object and compared function by
function against the object built from the committed source (objdump of both,
an LCS over the instruction text, relocation names included). For a
declaration change, which moves only relocation names, the comparison was
the linked `make verify`. The LCS counts here include relocation names, so
they can sit a few words under the counts in the site comments, which were
taken on bytes.

## Outcome

| item | site | outcome |
|---|---|---|
| `D_8028FBB0[2]`, `D_802902D0[2]` | `func_8018C700`, `func_8018D39C` | **demonstrated**: aggregate required (site comments, measured earlier); NO larger struct shown (below) |
| `D_801F1AD8[3]` | `func_801AEE04` | **demonstrated**: aggregate required; extent not shown by the ROM (below) |
| `r` set in both arms | `func_801ABD38` | **demonstrated**: the 0xFF is loaded ahead of the merge label, so it is a pseudo live across it, i.e. a variable (same argument as the ruled `alpha` of `func_801835F4`) |
| `goto done` | `func_80157708` | **demonstrated**: it is the control flow (leave both walks AND skip the `D_801ED684` test); the only goto-free C is the flag, measured 1433 for 1423 |
| `Plane *p = NULL;` | `func_80162FF8` | **demonstrated in kind** (an earlier reference to `p` that flow deletes), not in letter |
| repeated `if (k >= 0.0f)` | `func_801B2B58` | **demonstrated in kind** (a second test of the one comparison), not in letter; not re-measured this round |
| single-use `g` | `func_801B4078` | still open: two more spellings ruled out (below) |
| `pl = &D_802902D8;` in the bullet loop | `func_801A7B8C` | still open: six more spellings ruled out (below) |

"Demonstrated in kind, not in letter" is the `i += nv;` situation of
`func_801BA84C`: the ROM requires a construct of the class, and cannot say which
statement of the class the source had. Those want the owner's eye, as that one
had.

## The pairs: a larger struct?

Every instruction in the ROM that touches `D_8028FBB0` or `D_802902D0` uses
the pair's own symbol (`%hi/%lo(D_8028FBB0)` and `+4`, likewise for
`D_802902D0`, 10 + 6 `%hi`s in the build). None reaches a neighbour from the
pair's base or the pair from a neighbour's: `D_802902D8-8` and
`D_802902D0+8` occur nowhere. The neighbours, `D_8028FBB8[2]` and the Actor
`D_802902D8`, are aggregates already, so their own codegen cannot tell a
larger record from separate globals. `func_80150168` records the same
words for three other materials, at addresses with no common offset:

    material   0xF5 (image)   0xE8 (colour)
    GShinL/R   D_8028FBB0     D_802902D0
    gball      D_8029F438     D_8029F96C
    cball      D_8029F45C     D_8029FA5C
    gbl_bt     D_8029F968     D_8029F5D0

so there is no per-character record that holds them at a fixed place. The
pair is the smallest aggregate the codegen requires and the largest its users
show.

## D_801F1AD8: the extent

Linked, `make verify`:

    three scalars D_801F1AD8 / D_801F1ADC / D_801F1AE0     not exact (LCS 2028/2038 here)
    Vec3f D_801F1AD8 (.x .y .z)                            identical
    f32 D_801F1AD8[3] (as committed)                       identical
    one struct over D_801F1AC8..D_801F1AE4, the three as
      an f32[3] member, every use in func_801AEE04
      respelled to members                                 identical

All of D_801F1AC8..D_801F1AE4 are read only by `func_801AEE04`, each by its
own symbol. The ROM therefore requires an aggregate and leaves its extent
anywhere between the three floats and the whole run. The array is kept: the
data shows no record (scalars, then the two s16 tables `D_801F1AA8` and
`D_801F1AB8` ahead, each its own object), and the three values (2.1, 4.1, 6.1)
are one set read by index.

## func_801A7B8C: ruled out this round

Counts are LCS of 615, the committed body being 615/615.

    no assignment in the bullet loop (baseline)                        607, 618 words: 360000.0f in $f20
    an inline `shadow_fade(struct ActShad *)` for the two equal fades  591, 622 words
      (and no assignment in the bullet loop)
    `a = &b->act;` heading the bullet loop, `a->` throughout it        597, 618 words
    the bullet test as `if (!A || !B) continue;`                       607 (= baseline)
    the bullet test as `if (!A) continue; if (B) {`                    607 (= baseline)
    `Actor *pl = &D_802902D8;` initialised, no assignments in loops    604, 618 words
    `pl = &D_802902D8;` once, ahead of the bullet loop                 605, 618 words

The loop.c reading in the site comment stands: 59 insns without the
assignment, so the threshold 61 moves the 360000.0f; the ROM needs a movable
ahead of it (61 - 3 < 60) or three more insns, and flow must remove either.
The inline fade adds insns but changes allocation everywhere else; `a = &b->act`
is not invariant. Nothing tried supplies a dead invariant.

## func_801B4078: ruled out this round

Without `g` (every row 531/535 by LCS, the plain-spelling result):

    the inner test as `(a == &D_8029F978) ? (D_802902D8.unkD4->unk04 == 0xE) : 0`
    the outer test as `(a == &D_8029F978) ? 1 : (a->unk20 == 4)`
    `&D_8029F978 == a` in the inner test, or in the outer one
    `4 == a->unk20` in the outer test

Each gives the plain-spelling body (`j` for the ROM's `bne $s0,$a1`): the two
compares still expand alike, so the first thread_jumps() still pairs them.
