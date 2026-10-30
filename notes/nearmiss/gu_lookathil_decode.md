# `gu/lookathil.c` — full structural decode (landed as C 2026-10-30, byte-exact on the first pass; kept as the record of what was read off the ROM)

`guLookAtHiliteF` at 0x801C48A0 (609 instructions) and `guLookAtHilite` at
0x801C5224 (55), vram 0x801C48A0–0x801C52F8. One object; no pad between the two
functions, and both seams are pad-proofs (12 bytes at 0x801C4894 below, 8 bytes
at 0x801C52F8 above), so the grouping is certain.

This is the only object in `gu/` left undecompiled for want of work rather than
for want of a mechanism. Everything below was read off the ROM. It is written
down so the next attempt starts from a map instead of from the disassembly —
and because its neighbour `gu/lookat.c`, whose first half this function repeats
instruction for instruction, matched 449/449 on the first try once the
assembler's hazard rules were settled. Nothing new is needed from the build.

## Signature, resolved from `guLookAtHilite`

`guLookAtHilite` (0x801C5224) forwards `$a1`, `$a2` and `$a3` through
untouched and copies sixteen incoming stack words from `0xC8..0x104($sp)` to
`0x10..0x4C($sp)`, so both functions take the same twenty arguments and differ
only in the first. Frame 0x78 in `guLookAtHiliteF`, so its incoming stack
arguments begin at `0x78 + 0x10 = 0x88`.

    void guLookAtHiliteF(f32 mf[4][4],   /* $a0 -> $s1 */
                         LookAt *l,      /* $a1 -> $s0 */
                         Hilite *hilite, /* $a2 -> 0x14($sp) */
                         f32 xEye,       /* $a3 -> 0x1C($sp), read back as float */
                         f32 yEye, f32 zEye,        /* 0x88, 0x8C */
                         f32 xAt, f32 yAt, f32 zAt, /* 0x90, 0x94, 0x98 */
                         f32 xUp, f32 yUp, f32 zUp, /* 0x9C, 0xA0, 0xA4 */
                         f32 xl, f32 yl, f32 zl,    /* 0xA8, 0xAC, 0xB0 */
                         f32 xl2, f32 yl2, f32 zl2, /* 0xB4, 0xB8, 0xBC */
                         s32 twidth, s32 theight);  /* 0xC0, 0xC4 */

The up vector's assignment is fixed by the cross product, not guessed: at
0x801C49BC the first term is `0xA0($sp) * zLook`, and `guLookAtF`'s xRight is
`yUp*zLook - zUp*yLook`, so `0xA0` is yUp, `0x9C` xUp and `0xA4` zUp.

`twidth`/`theight` are integers, not floats — `cvt.s.w` at 0x801C4C9C and
`sll $v0,$v1,2` / `sll $v0,$v1,1` on the same slots.

## Body

1. `guMtxIdentF(mf)`.
2. The three Gram-Schmidt steps of `guLookAtF`, instruction for instruction,
   with the same double literals: −1.0 (0x8010C2A0) for the first reciprocal
   square root and 1.0 (0x8010C2A8) for the second and third. The 1.0 lives in
   `$f26` here where `gu/lookat.c` keeps its own in the GPR pair `$s6/$s7` —
   different pressure, same source.
3. Then, once per light (0x801C4B1C for the first, 0x801C4D28 for the second):
   * normalise the caller's direction vector **in place** — the `swc1` back to
     `0xA8/0xAC/0xB0($sp)` at 0x801C4BA4 and to `0xB4/0xB8/0xBC($sp)` at
     0x801C4D94 write over the argument slots, so the parameters themselves are
     the destination;
   * add the look axis to the normalised direction (the half-angle vector) and
     take that vector's length;
   * `if (len > 0.1)` — 0x8010C2B0 for the first light and 0x8010C2C0 for the
     second, both as `c.lt.d 0.1, len` — normalise the half vector, project it
     onto the right and up axes, scale by `twidth`/`theight`, **double it**
     (`add.s $f0,$f0,$f0`), add `(twidth << 2)` / `(theight << 2)` and truncate
     into the Hilite;
   * `else` store `twidth << 1` and `theight << 1`, the texture centre.
   The first light writes `0x0`/`0x4` of the Hilite and the second `0x8`/`0xC`.
   In the taken branch the store is `swc1` of a `trunc.w.s` result and in the
   untaken one a plain `sw` of an integer, which is what four `s32` fields
   assigned from a float and from an int respectively look like.
4. Six clamped byte stores into the `LookAt`, the two lights' directions, at
   `+0x8/+0x9/+0xA` and `+0x18/+0x19/+0x1A`. Each one is

       v = 0x7F;
       if (x * 128.0f < 254.0f) v = (s32)(x * 128.0f);

   with both constants inline `lui`/`mtc1` pairs (0x43000000 and 0x42FE0000),
   so they are `li.s` and not pool entries. **The 254.0 is the thing to get
   right**: it is the clamp bound, not a rounding constant, and writing 127.0
   or 128.0 changes the compare's immediate.
5. The two lights' colour bytes, all `sb`: zero across `+0x0..+0x7`, then
   `{0, 0x80, 0}` for the second light — zero at `+0x10`, 0x80 at `+0x11`, zero
   at `+0x12`, `+0x13`, `+0x14`, 0x80 at `+0x15`, zero at `+0x16`, `+0x17`.
   That gives the 16-byte-per-entry `LookAt` layout the ROM implies:

       typedef struct { u8 col[3]; u8 pad1; u8 colc[3]; u8 pad2;
                        s8 dir[3]; u8 pad3; } Light;   /* 0xC, padded to 0x10 */
       typedef struct { Light l[2]; } LookAt;          /* 0x20 */

   `+0x11` and `+0x15` being the same 0x80 in `$v0` is one `addiu $v0,$zero,0x80`
   shared between two stores, so the source writes the literal twice and cse
   shares it.
6. The matrix, exactly as `guLookAtF` writes it: right in column 0, up in
   column 1, look in column 2, `-(eye . axis)` along row 3 at
   `0x30`/`0x34`/`0x38`, zeros at `0xC`/`0x1C`/`0x2C` and 1.0 at `0x3C`. The
   three dot products are accumulated left to right from `0x1C($sp)` (xEye),
   `0x88($sp)` and `0x8C($sp)` and then negated.

## .rodata

Owns 0x8010C2A0–0x8010C2D0: −1.0, 1.0, 0.1, 1.0, 0.1 and eight bytes of
trailing zero. Five doubles for one function — the period assembler pooling
each `li.d` where it met it with no deduplication, the same shape
`gu/perspective.c` has. The run is 0x30 long and the five doubles are 0x28, so
the last eight bytes are the NEXT object's alignment and must stay in the
surrounding asm rodata subsegment, exactly as with `cosf.c` and `sinf.c`.

## What it will need from the build

Nothing new. `CC1FLAGS := -O2 -G0`,
`ASFLAGS_C := ... -march=mips2 -G 0 --no-construct-floats -O2`,
`FIXUPFLAGS := --sdk`. Add it to `SDK_GU_TUS`, turn
`- [0x0C58A0, asm, main1f0a]` into `- [0x0C58A0, c, libultra/gu/lookathil]`
followed by `- [0x0C62F8, asm, pad_801C52F8]`, and split the rodata as

    - [0xD2A0, .rodata, libultra/gu/lookathil]   # 0xD2A0..0xD2C8, 40 bytes
    - [0xD2C8, rodata, <new asm run>]            # the 8 bytes of next-object pad

## The risk to watch

Not the arithmetic — that is all above — but the **ordering of the ~25 stores
in steps 4 to 6**, which sched1 interleaves heavily (the byte stores to the
LookAt are emitted in among the matrix's float multiplies). `gu/lookat.c`'s
equivalent block came out right from plain row-then-column source order, which
is the first thing to try here too.
