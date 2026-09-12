# `func_80180B78` — structural decode, not yet attempted as C

969 instructions (`0xEC8`) at `0x80180B78`, in `src/code_80180A80.c`. It is the
second of the two functions the `code_80181A40` re-carve moved into this object
out of raw `asm/main1e.s`, and the only caller is `func_80180A80`, which is now
byte-exact C right above it.

**Nothing was compiled for this function.** What follows is a map read off the
disassembly so the next agent starts from structure instead of 969 raw
instructions. Every claim below is stated at the confidence it deserves;
the uncertain ones are marked.

## What it is

A debug/free-camera update. Three independent things are stacked in one
function:

1. a "cycle to the next/previous object" selector over the `D_802904D4`
   circular list, gated on `D_801FB110 & 0xFFFF0000`;
2. three near-identical camera-follow blocks that recompute a camera's
   position/target from the selected object;
3. a long run of one-line debug-key handlers on the `D_801FB0Dx`/`D_801FB0Ex`/
   `D_801FB10x` byte flags, one of which writes a file (a screenshot or a state
   dump).

## Top-level control flow

```
if (D_801FB110 & 0xFFFF0000) {          /* lw, and with 0xFFFF0000, beqz */
    count = 0; found = 0;
    for (p = D_802904D4.next; p != &D_802904D4; p = p->next) {
        if (!(p->unk14 & 0x80)) count++;     /* sltiu $v0,$v0,1 then addu  */
        if (p == D_801EFCB4) found = 1;
    }
    if (count == 0) goto epilogue;           /* beqz $t1, func_80181A10 */

    save D_8029030C[0..2] to sp10..sp18;     /* three lw/sw, a Vec3 copy */

    if (D_801FB111) {                        /* forward: walk ->next (+0x0) */
        ... selector, see below ...
    } else if (D_801FB110) {                 /* lbu! backward: ->prev (+0x4) */
        ... same selector on +0x4 ...
    }
    D_801EFCB4 = p;                          /* the new selection */

    mode = D_802903AC->unk04;                /* lh */
    if (mode == 3 || mode == 14) {
        ... camera block A, base D_8029F978 ...
    }
    ... camera block B, base D_802902D8 ...
    ... camera block C (0x801810BC..0x80181158) ...
}
/* 0x80181158: the debug-key handlers, always reached */
...
/* 0x80181A10: epilogue */
```

Note the asymmetry in the guard: the outer test reads `D_801FB110` with `lw`
and masks `0xFFFF0000`, while the inner `else if` reads the *same address* with
`lbu`. So `D_801FB110` is at least a 4-byte object whose low byte is one flag
and whose upper half-word holds others — very likely a packed set of debug
bits. `D_801FB111` is its second byte. Recovering that object's real
declaration is probably the first thing to do, because the `lw`-versus-`lbu`
pair has to come out of one type.

## The selector, which appears four times

This is the shape to get right once and then reuse; it is about 90 of the 969
instructions. Per direction (`->next` at +0x0, `->prev` at +0x4) there are
**two** copies — an entry copy and a loop copy — which is what a `while` whose
condition is a three-term `&&` compiles to when cc1 duplicates the test. In C
it is roughly

```c
if (found) {                        /* beqz $t0 skips this */
    for (p = D_802904D4.next; p != D_801EFCB4; p = p->next)
        ;
}
while (p != (X *)&D_802904D4
       && ((p->unk14 & 0x80) || (p == D_801EFCB4 && count >= 2)))
    p = p->next;
```

The ROM spells the second conjunct without branches:

```
slti  $v1,$t1,0x2        ; count < 2
xori  $v1,$v1,0x1        ; !(count < 2)  ==  count >= 2
xor   $v0,$a3,$v0        ; p ^ D_801EFCB4
sltiu $v0,$v0,0x1        ; p == D_801EFCB4
and   $v0,$v0,$v1
```

so `p == D_801EFCB4 && count >= 2` is written as a plain `&&` of two
comparisons with no side effects and cc1's `fold` turns both into the
`xori`/`sltiu` forms. Do **not** try to reproduce those five instructions with
bit arithmetic in the source; they are what `&&` gives when neither operand can
trap and both are cheap.

## The camera blocks

Three copies, ~60 instructions each, over three different bases
(`D_8029F978`, `D_802902D8`, and a third at `0x801810BC` using `D_8029030C` /
`D_80290310` / `D_80290314`). One copy, with `cur = D_801EFCB4`:

```c
D_8029F9AC[0] = cur->unkB4;  /* three lw/sw -- a Vec3 struct assignment */
D_8029F9AC[1] = cur->unkB8;
D_8029F9AC[2] = cur->unkBC;
if (cur->unk30 != 0) {
    f32 lim = <pooled float>;                 /* D_80108A20 / D_80108A24 / ... */
    f32 d   = cur->unk30->unk04;
    if (!(lim < d)) d = lim;                  /* c.lt.s + two mov.s = fmin */
    cam->unk38 += cam->unk30 + cur->unkC * cur->unk140 / d;
} else {
    D_8029F9B0 += D_8029F9A8 + cur->unkC;
}
cam->unk40 = cam->unk34;  /* three-word copy again */
cam->unk44 = cam->unk38;
cam->unk48 = cam->unk3C;
cam->unk58 = D_801ED3C4[0]; cam->unk5C = D_801ED3C4[1]; cam->unk60 = D_801ED3C4[2];
cam->unk5C -= D_801ED680;
if (!(cur->unk14 & 4)) {
    cam->unkD8->unk17C = cur;
    cam->unkD8->unk178 = cur;
}
```

The `c.lt.s` + `mov.s` + `mov.s` triple is a two-armed min written as a
statement, not a ternary — the guide's entry on ternary arm placement applies,
and the ROM's `bc1t` with `mov.s $f4,$f0` in the delay slot is the
fall-through-on-false arrangement.

Each of the three copies has its **own** pooled float (`D_80108A20`,
`D_80108A24`, ...), which is why this object's rodata run carries several
4-byte constants close together; they are three source literals, not one shared
one.

## The debug-key section (0x80181158 onward)

About a dozen independent `if (D_801FB1xx) { ... }` blocks over consecutive
byte flags — `D_801FB10A`, `D_801FB108`, `D_801FB0EC`, `D_801FB0D0`,
`D_801FB0D2`, `D_801FB0EB`, `D_801FB0EA`, `D_801FB10C`, `D_801FB0F1`,
`D_801FB10D`, `D_801FB0F2`, `D_801FB0F3`, `D_801FB10B`, `D_801FB107`,
`D_801FB0F6`, `D_801FB0F7`, `D_801FB109` — each read with `lbu`. They are
independent, so they can be brought up one at a time and scored
segment-by-segment; `SEGSCORE=1` will bound each one between the `jal`s.

Two worth calling out:

* `0x80181168`: `D_801EAA4C[i] = D_801EAA48[i] = -1` where
  `i = D_801EAB24` (an `lh`) and the index is scaled by 28
  (`sll 3` / `subu` / `sll 2` = `i*28`). So `D_801EAA48` is an array of a
  28-byte struct with two adjacent `s32` at +0x00 and +0x04, and the two
  symbols splat invented are one struct's two fields.
* `0x801811A8`: `mult` by `0x55555556` then `mfhi`/`sra`/`subu` is cc1's
  signed **divide by 3**; the source is `(D_801EFCA0 + 1) / 3` or a `% 3`
  built from it. Do not write the reciprocal multiply out.

The file-writing path at `0x80181894`..`0x80181950` is
`func_801D2150` (sprintf) into `D_801FB260`, then `func_8010D4DC` (open),
`func_8010D728` (write), `func_8010D5FC` (close) — the same four-call idiom
`func_80181B4C` in this file already uses in matched C, so copy that
function's spelling rather than re-deriving it.

## Callees whose prototypes are already known in this tree

| callee | prototype | where it is already written down |
|---|---|---|
| `func_80189BE8` | `(Group *g, s32 id, f32 du, f32 dv)` | `src/code_80188F90.c`, byte-exact |
| `func_801D2150` | `(void *buf, void *fmt, ...)` | `src/code_80180A80.c` |
| `func_8010D4DC` | `(char *name, s32 mode)` | `src/code_80180A80.c` |
| `func_8010D728` | `(s32 fd, void *buf, s32 n)` | `src/code_80180A80.c` |
| `func_8010D5FC` | `(s32 fd)` | `src/code_80180A80.c` |
| `func_80141720` | `(T **)` | `src/code_80188F90.c` |

`func_80177A14`, `func_801B760C`, `func_8015C4C8`, `func_801963AC`,
`func_8011CCF0` and `func_801AEC14` are not declared anywhere in the tree yet;
read their entry code for the argument registers before guessing arity. The
lost-argument tell in `tools/MATCHING_GUIDE.md` ("a lone `$v1`-for-`$a0`
register diff") is the thing to watch for here, since six unknown callees is a
lot of exposure.

## Suggested order of attack

1. Settle `D_801FB110`'s declaration from the `lw`-plus-mask and `lbu` pair.
2. Write the selector once, in a scratch file, against the first of its four
   copies only, until those ~22 instructions are exact.
3. Write one camera block until exact, then clone it twice and fix the bases.
4. Bring up the debug-key handlers one at a time; they are independent and each
   is a handful of instructions.
5. The `0x801FB0Dx` group at `0x801811EC`..`0x8018148C` is eight blocks of the
   same shape and should fall together once one of them is right.
