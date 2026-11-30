# code_80133E60 — working notes

Run 17's object, vram `[0x80133E60, 0x80139C34)`, nine functions, `-O0 -G0`.
It is the controller layer (start-up, per-frame read, demo record and
playback, the per-port state array `D_801FAA90`) and the player's per-frame
control function `func_801366E8` with its helpers. **All nine functions are
C and the file has no pragma: the `$Revision:` pair is two `#ident` lines.**
It is also the first game file that DEFINES its globals (`.data`
0x801EC740..0x801EC7A0, `.bss` 0x801FA9E0..0x801FB298): the extents are in
`notes/code_80133E60_GLOBALS.md`, the method and what it showed in
`notes/STITCH_FREE.md`. The declarations this note lists further down as
`extern` are definitions now, and `D_801FAA90` has five elements.

| function | insns | state |
|---|---|---|
| func_80133E60 | 135 | C |
| func_8013407C | 1339 | C (the controller read; 1339/1339 at the second build) |
| func_80135568 | 937 | C (the per-frame update and demo playback; 937/937 at the second build) |
| func_8013640C | 49 | C |
| func_801364D0 | 134 | C |
| func_801366E8 | 3209 | C (the target; 3209/3209 at the first complete build) |
| func_8013990C | 56 | C |
| func_801399EC | 56 | C |
| func_80139ACC | 90 | C |

## Tools (notes/code_80133E60/)

- `cc0.sh cand.c out.o [-da]` — strip pragmas, cpp, `cc1-sn0001 -O0 -G0`,
  fixup_asm, `as -O1`: the Makefile's commands for this object.
- `cmp0.py out.o func_X` — relocation-aware comparison against the ROM. Like
  `notes/code_8010E0D0/rcmp.py`, plus: a load from the object's own pool is
  compared by the pooled VALUE against the value the ROM loads at that
  instruction (so a wrong constant, or a float where the ROM has a double, is
  a mismatch and not a masked relocation); local `j` targets are compared
  function-relative; prints the positional prefix (first differing address)
  and a difflib-aligned score with the differing hunks.
- `dis.sh func` and `compress.py` — a compact listing of a pragma'd function
  and the folding of the three patterns that make `-O0` listings long.

## Rodata

The run is the period assembler's `li.s`/`li.d` pool, nothing else. At `-O0`
cc1 emits `li.s $f0,2.0e-3` / `li.d $f2,5.0e-1` exactly as at `-O2`, and
`tools/fixup_asm.py` pools them per function in first-use order with no
alignment; `0.0f` is never pooled (`mtc1 $zero`). So constants are written
as plain literals and the ROM's pool order is the order of the loads in the
text. Whether a constant is a float or a double is visible in the pool (4
bytes against 8) and in the code (`cvt.d.s` on the other operand).

Carve: `[0x6940, .rodata, code_80133E60]`, cut at the pair; the non-zero fill
word at 0x6B9C in its own subsegment; two 4-mod-8 cuts in `symbol_addrs.txt`
(0x80105968 | 0x8010596C and 0x80105B88 | 0x80105B8C).

## A label the linker needs that is not code

`linker_scripts/hardcoded_syms.txt` carries `.L80133F14 = 0x80133F14;`.
It is not a code label. `asm/main_seam_80132934.s` (yaml:
`[0x33934, asm, main_seam_80132934]`) is twelve bytes of SN object debris
between `code_801326F0` and `code_80132940`, the three words

    04000577 48050000 00001300

and spimdisasm decodes the first as `bltz $zero, .L80133F14`, a "branch"
into `func_80133E60` of this object. While that function was assembly its
`.s` defined the label; the link failed with `undefined reference to
.L80133F14` the moment it became C, and the line gives the name the address
it had so the PC-relative word still assembles to 0x04000577. **Whoever
converts the seams to data (so spimdisasm never decodes a branch out of
debris) should delete that line**: nothing else refers to the name. Owner
ruling, check-in 1: keep the line, leave the seam's yaml alone.

Before landing the first function of any object, grep the seams for labels
into it:

    grep -rn '\.L8013[3-9]' asm --include='*.s' | grep -v nonmatchings

**Checked again with all nine functions in C** (clean split of the final
tree): scanning every `.s` outside `asm/nonmatchings/code_80133E60/` for any
`.L`, `func_`, `D_` or `jtbl_` name with an address in
[0x80133E60, 0x80139C34) finds nine references. Eight are `jal`s to
`func_801364D0` and `func_801399EC` from functions still in assembly
(code_8012ACC0, code_8012C5E0, code_8011C7F0, code_80165340, code_80179810),
which the C definitions resolve. The ninth is the seam's `.L80133F14`
above. Nothing else names a label inside this object.

## func_801366E8

Landed. It is the player's controls for one frame (pause request, the
look-around view, stick to heading, the push on the player or the ball); the
header comment in the `.c` has the walk-through and what the ROM decided.

How it was worked, since it is the method for the two that are left:

1. `dis.sh` + `compress.py` fold the patterns that make `-O0` listings
   long: the `%hi`/`%lo` pairs into one line with the symbol, the
   multiply-by-constant expansions (`x * 0x190`, `* 6`, `* 0x1C`) into one
   line each, and the delay-slot nops away. 3209 instructions read as about
   2200 lines, func_8013407C's 1339 as 742.
2. The frame table first (below), then the body top to bottom in four
   sittings of 300..1000 instructions, compiling after each.
3. `cmp0.py` after each: the aligned score said 1028/1028, 2247/2264 and
   then 3209/3209. The only miss on the way was a call made before its
   prototype was in scope (`func_80139ACC`, floats promoted to double).

The positional prefix is 0 until the frame is right, and the frame is not
right until the whole body is there (the outgoing-argument area and the
call-saved FP registers both depend on code near the end). Use the ALIGNED
score while a function is partial, and put one scratch call with the
function's widest argument list at the end to fix the argument area early.

### Frame, 0x80

| slot | local | type | first touched |
|---|---|---|---|
| 0x10..0x17 | outgoing args 5 and 6 | | 0x80138684 (func_801628F4) |
| 0x18 | sp18 | f32 | 0x80136718 (`sw $zero`: the dead initialiser) |
| 0x1C | sp1C | f32 | 0x80138388 |
| 0x20 | sp20 | f32 | 0x801370CC |
| 0x24 | sp24 | f32 | 0x80136F90 |
| 0x28..0x33 | sp28 | Vec3f | 0x80136E94 |
| 0x34..0x37 | (sp28 rounded up to 16) | | never |
| 0x38..0x43 | sp38 | Vec3f | 0x80136E80 |
| 0x44..0x47 | (sp38 rounded up to 16) | | never |
| 0x48 | sp48 | Plane * | 0x80138570 |
| 0x4C | sp4C | s32 | 0x80138594 (address only: an out-parameter nothing reads) |
| 0x50 | sp50 | s32 | 0x80137358 |
| 0x54 | sp54 | f32 | 0x80139800 |
| 0x58, 0x5C | $fp, $ra | | |
| 0x60..0x7F | $f20..$f27 | | |

No unused local: at `-O0` an aggregate local sits on an 8-byte boundary with
its size rounded up to 8, which accounts for both untouched words.

`$f20` and `$f22` are the two `sp18 * 2.0f` (cc1 makes `x + x` of it and
saves `x`; a saved expression keeps its register to the end of the function
at `-O0`, so each gets its own). `$f24`/`$f26` are temporaries alive across
the second `sinf`/`cosf` call of a statement.

## Vectors: where the ROM forms an address and where it does not

Owner's question (check-in 1): the sites where a member vector's address is
formed in a register and its components are loaded or stored off it are
instances of macros taking a `Vec3f *`; collect them and the order they
evaluate in.

**This object has twelve such address formations, all in func_80139ACC
(three macro uses: one length, two scales), and func_801366E8 has none.**
(Check-in 1 said "eight sites"; that was a miscount of the same code.) Every vector func_801366E8 touches is a member of
a global (`D_802902D8.unk58`, `D_8029F978.unk58`, `D_8028F8E0.unk34`,
`D_8028FBD8.unk4A8`), a local (`sp28`, `sp38`), or a plane reached through a
pointer whose normal is at offset 0. For all three `(&v)->x` and `v.x`
assemble identically: `&global.member` is a constant, `*&local` folds in the
front end, and offset 0 adds nothing. So that function is evidence for the
ORDER inside each operation and not for whether a macro was there.

| operation | shape (evaluation order) | sites | address formed? |
|---|---|---|---|
| length, XZ | `sqrtf(v.x * v.x + v.z * v.z)`; each factor loaded separately, x product first | func_80139ACC 0x80139AE8 (`&a->unk58`) | **yes**, four times: `a + 0x58` for each factor |
| | | func_801366E8: sp28 at 0x801384B0, 0x801385F8, 0x80138974, 0x80138F3C, 0x80139320; player's velocity 0x8013851C; ball's velocity 0x80138CEC, 0x80139670, 0x801397C8 | no (global / local) |
| length | `sqrtf(v.x * v.x + v.y * v.y + v.z * v.z)` | func_801366E8: sp28 at 0x80136F58, 0x8013731C, 0x80137624 | no (local) |
| scale, XZ | `v.x *= s; v.z *= s;` x first, `s` evaluated again for z; the product is `v.x * s` (vector first) | func_80139ACC 0x80139B64 (`arg1 / len`), 0x80139BBC (`0.9`, in double) | **yes**: `a + 0x58` formed for the store, again for the load, per component |
| | | func_801366E8: ball's velocity by `unkD0->unk0C / sp54` at 0x80139824; sp28 by a constant or a global at 0x80137E90, 0x80137EF0, 0x80137FF8, 0x80138180, 0x80138CAC, 0x80138D44, 0x80139620 | no |
| add into | `d.x += s.x; d.y += s.y; d.z += s.z;` d loaded, then s | func_801366E8: sp38 += player's position 0x80136EE0, 0x801372A4, 0x801375AC; velocity += sp28 0x80138908, 0x8013921C, 0x801392B4, 0x80139728 | no |
| subtract into | `d.x = a.x - b.x;` ... three statements | func_801366E8: sp28 = sp38 - eye 0x80136F1C, 0x801372E0, 0x801375E8; unk4A8 = velocity - sp38 0x80138894, 0x801391CC; velocity -= sp28 0x801396D8 | no |
| dot with a plane | `v.x * p->unk00.x + v.y * p->unk00.y + v.z * p->unk00.z`, the pointer reloaded for each component | func_801366E8 0x801373B4 (three components), 0x80138738, 0x80138800, 0x80139088, 0x80139120 (x and z) | offset 0: cannot tell |
| dot, XZ | `a.x * b.x + a.z * b.z` | func_801366E8 0x80137FC0 (two locals) | no |
| copy | `d = s;` three words through `$t0..$t2` | func_801366E8 0x801376B0, 0x8013863C, 0x80138950, 0x80139028, 0x80139264, 0x801392FC | aggregate assignment, not a macro |
| zero | `v.x = v.y = v.z = 0.0f;` one `mtc1`, z stored first | func_801366E8 0x80136E5C, 0x801388E4, 0x80139290, 0x801398B8 | no |

Measured, both ways byte-exact (3209/3209 and 90/90):
`VEC_LEN_XZ(&D_8029F978.unk58)`, `VEC_LEN_XZ(&sp28)` and a three-component
`VEC_LEN(&sp28)` at all twelve length sites of func_801366E8, and
`VEC_SCALE_XZ(&D_8029F978.unk58, ...)` at 0x80139824, against plain
members. Owner ruling, check-in 2: the thirteen sites use the macros, one
spelling per file, marked CHOICE at the definitions; the ROM requires them
only in func_80139ACC.

What `-O0` does NOT discriminate, measured on func_80139ACC:

- `(v)->x *= (s)` against `(v)->x = (v)->x * (s)`: both re-form the address
  (the compound assignment does not keep it) and are byte-identical.
- the operation macro against an accessor (`#define VEL(a) (&(a)->unk58)`
  used as `VEL(a)->x`): same tokens after expansion.

What it does: `a->unk58.x` is 78 instructions for 90.

The macros, as landed in `src/code_80133E60.c` (VEC_LEN is VEC_LEN_XZ
with the y term between; no site in the ROM requires it):

    #define VEC_LEN_XZ(v) sqrtf((v)->x * (v)->x + (v)->z * (v)->z)
    #define VEC_LEN(v) sqrtf((v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z)
    #define VEC_SCALE_XZ(v, s) { (v)->x *= (s); (v)->z *= (s); }

## -O0 findings (reusable)

- `(&a->unk58)->x` against `a->unk58.x`. The ROM forms `a + 0x58` in a
  register and loads `0x0`/`0x8` off it; the plain member access folds the
  offset into the load. Only a pointer expression gives the ROM's shape
  (`&a->member` is built as pointer arithmetic, so `*&` does not fold back).
  For a global or a local the two are identical. func_80139ACC, twelve
  address formations.
- `x = x * k` and `x *= k` both form the address twice at `-O0` (store, then
  load): the ROM cannot tell them apart.
- **expand_binop swaps a commutative operation's operands when only the
  second is in a register.** `P->x + F->x / 2.0f` comes out as
  `add.s (F/2), (P->x)`; what survives of the source order is the order the
  POINTERS are loaded in (P's first). Read operand order off the address
  computations, not off the `add.s`/`mul.s`. Comparisons the same:
  `a->x >= b + 8.0f` loads a's pointer first and emits `c.le.s sum, x`.
- **A SAVE_EXPR keeps its register to the end of the function.** `x * 2.0f`
  (which cc1 makes `x + x`) and a product distributed over `?:` each take a
  call-saved FP register that is never reused, call or no call. So N saved
  `$f2x` pairs = (saved expressions) + (most temporaries alive across one
  call), not N `register` locals.
- An aggregate local (a Vec3f) is put on an 8-byte boundary and rounded up
  to 8: 4 untouched bytes behind each is the rounding, not a local.
- A local's address is `addiu $v0,$fp,K` then a move into the argument
  register, except for the local at the bottom of the frame, whose address
  goes straight into the argument register (func_801364D0's sp10).
- `f = 0.0f;` alone is `sw $zero`; chained (`a = b = c = 0.0f`) it is one
  `mtc1 $zero` and the stores right to left.
- `ABS(x)` (`(x) > 0.0f ? (x) : -(x)`): x computed into the result, computed
  again for the test, negated in place on the false side.
- `MIN(a, 0.2)` with a float `a`: compared in double, but each arm is
  narrowed separately, so the constant arm loads a FLOAT 0.2f from the pool
  and the pool holds both (0x801059FC double, 0x80105A08 float).
- A call to a function defined later in the file needs its prototype above:
  without one the float arguments are promoted (`cvt.d.s`, a 6-word
  argument area) where the ROM has `lw $a1` / `lw $a2`.
- A float argument in an integer register is loaded with `lw` straight from
  its slot or member (`lw $a2,0xC($v0)`), or moved with `mfc1` if computed.
- **`x = sqrtf(...)` expands the left side BEFORE the call; `x = f(...)`
  expands it after.** sqrtf is a built-in to this cc1 (at `-O0` still a
  plain `jal`), and expand_assignment's call-first path is not taken for it.
  With an indexed left side that puts the index in a call-saved register:
  `$s0` in func_8013407C and func_80135568 (0x8013510C, 0x801361EC) is that
  and not a `register` local. Measured on a two-line probe.
- `p++` on a pointer is `lw / addiu size / addu / sw`; `p += n` is `lw /
  addiu / sw`. So `++` on a global pointer gives away its pointee's size.
- `arr[i]++` as a statement forms the element's address three times.
- `MAX(x, k)` / `MIN(x, k)` with a constant: the operand is moved into the
  result, tested once, and the constant moved over it (fold makes MAX_EXPR
  / MIN_EXPR of the conditional). On an `s8` the MAX is done in a byte
  (`lbu`, `sll`/`sra 24` around the test).
- `abs(x)` on an int is the one place a delay slot is filled at `-O0`:
  `bgez / move (in the slot) / negu`, cc1's own pattern.
- A last `&&` term is ONE branch to the else label; `if (c) return;` right
  behind a condition is a branch over a jump. That is how a trailing test
  can be told from a term of the condition before it.
- `if (c) { ...; return; }` and `if (c) { ... } else { rest of function }`
  assemble identically; so do `return` and falling off an if/else chain
  that ends the function. Mark these CHOICE.
- `if (c) return 1; else return 0;` leaves a second, unreachable `j` to the
  epilogue behind the first return (the if/else's own jump over the else
  part). Without the `else` it is not there.
- A `u8` parameter gets a byte slot of its own in the frame (`sb` at
  0x0($fp), read back with `lbu`), not its home slot in the caller's
  argument area.
- `k * MIN(MAX(lo, x), hi)` in double: fold distributes the product over the
  conditional and the shared operand is saved in a call-saved FP register
  ($f20) across the tests, with no call in sight. So a saved `$f2x` at `-O0`
  does not need a call: a SAVE_EXPR whose value crosses a branch gets one.
- An unused local still takes its slot. func_80133E60's frame is 8 bytes
  larger than the locals it touches.
- At `-O0` `sqrtf()` is a plain `jal`: no inline `sqrt.s`.

## Types and prototypes this object establishes (for the shared headers)

Each with the instruction that shows it; the declarations in the `.c` carry
the same citations.

### Pad190 (`D_801FAA90[]`, 0x190 a port): the evidence table

This object fills the record in, so it shows every member the game writes
per frame. Stride: `((i * 3) << 3 + i) << 4` at every indexed site. Addresses
are of the load/store itself.

| off | member | width / access | instruction | what it is |
|---|---|---|---|---|
| 0x000 | `s16 stickX` | sh; lh; lhu+negu+sh | 0x80134218; 0x801370F8; 0x801377C4 | stick x after clamp and dead zone |
| 0x002 | `s16 stickY` | sh; lh | 0x80134240; 0x80137158 | stick y |
| 0x004 | `f32 unk004` | swc1; lwc1; `sw $zero` | 0x801351E0; 0x8013772C; 0x80134268 | the stick's length, `sqrtf(x*x + y*y)` |
| 0x008 | `f32 unk008` | swc1 | 0x801352B4, 0x80137878 | its angle (func_80147460, wrapped by func_801496C8) |
| 0x00C | `f32 unk00C` | lwc1 / swc1 | 0x801348D4 / 0x80134930 | the angle one frame back |
| 0x010 | `f32 unk010` | lwc1 / swc1 | 0x80134884 / 0x801348E0 | two frames back |
| 0x014 | `f32 unk014` | swc1 | 0x80134890 | three frames back |
| 0x01A | `u8 unk01A[14]` | lbu/sb off base + i | base 0x801342E4, +i 0x801342F4 | button is down |
| 0x028 | `u8 unk028[14]` | sb off base + i | base 0x801342B4, +i 0x801342C4 | was down the frame before |
| 0x036 | `u8 unk036[14]` | sb off base + i | base 0x8013434C, +i 0x8013435C | went down this frame |
| 0x044..0x05F | not touched by this object | | | |
| 0x060 | `u8 unk060[14]` | lbu/sb off base + i | base 0x801344A8, +i 0x801344B8 | ignore the button until it is let go |
| 0x070 | `s32 unk070[14]` | lw/sw off base + (i<<2) | base 0x80134C64, +i 0x80134C70 | frames in its present state |
| 0x0A8 | `s32 unk0A8[14]` | sw off base + (i<<2) | base 0x80134D24, +i 0x80134D30 | how long the state before lasted |
| 0x0E0 | `s32 unk0E0[14]` | lw/sw off base + (i<<2) | base 0x80134E14, +i 0x80134E20; func_80133E60 0x80133F6C | frames since the last press (999999 at start-up) |
| 0x118 | `s32 unk118` | sw | 0x80134008 | a controller is plugged in |
| 0x188 | `f32 unk188` | lwc1 / swc1 | 0x801340D4 / 0x80134130 | unk004 a frame ago |
| 0x18C | `f32 unk18C` | swc1; lwc1 | 0x801340E0; 0x801379F0 | unk004 two frames ago |

Array length: every loop over them is `i < 14` (slti 0xE: 0x80134274,
0x8013493C, 0x801353BC, 0x80135A30, and func_80133E60's inner loop), and 14
elements is exactly the gap from each array to the next named member. The
element index is the index into the mask table `u16 D_801EC74C[14]`
(0x80134460).

Constant-index elements this object reads or writes (they assemble as
symbol + offset, like a member of their own): `unk036[3]` 0x80136744,
`unk036[12]` 0x8013692C, `unk036[13]` 0x80136988, `unk036[0..2]`
0x801369F0.., `unk01A[13]` 0x80136B18, `unk01A[0..2]`, `unk060[13]`
0x80136AEC, `unk060[0..2]`, `unk0E0[13]` 0x80136B78, `unk0E0[0..2]`;
`unk01A[6..9]` (the stick from buttons) 0x80135058, 0x801350BC, 0x80134F98,
0x80134FFC; `unk01A[0]`, `[1]`, `[3]` in func_8013990C and `unk036[0]`,
`[1]`, `[3]` in func_801399EC.

**Other files' scalars that are elements of these arrays:**

| file | its member | is |
|---|---|---|
| src/code_80165340.c | `u8 unk01A`, `unk01B`, `unk01C` | `unk01A[0]`, `[1]`, `[2]` |
| src/code_80165340.c | `u8 unk01F` | `unk01A[5]` |
| src/code_80165340.c | `u8 unk029` | `unk028[1]` |
| src/code_80165340.c | `u8 unk036` .. `unk03B` | `unk036[0]` .. `[5]` |
| src/code_80165340.c | `u8 unk060`, `unk061` | `unk060[0]`, `[1]` |
| src/code_80165340.c | `u8 unk069` | `unk060[9]` |
| src/code_80165340.c | `s32 unk0E8` | `unk0E0[2]` |
| src/code_80165340.c | `f32 unk004` | the same member |
| src/code_80165340.c | `u8 unk055`, `unk056`, `unk057` | in 0x44..0x5F, which this object does not touch |
| src/code_8011AB30.c, src/code_801B7B40.c | `s16 stickX`, `stickY`; `u8 unk036`, `unk037`; `u8 unk060` | the same; `unk036[0]`, `[1]`; `unk060[0]` |
| src/code_8011C7F0.c, src/code_8010E0D0.c | `Pad190 D_801FAA92[]` with `s16 stick` at +0 and `u8 unk34..unk37` | the array based two bytes in: `stick` is `stickY`, `unk34..unk37` are `unk036[0..3]` |

**Unk5AC** (`D_8028FBD8`), three members out of src/code_80165340.c's padding
- `s16` at +0x1C (lh 0x801367B8); that file has `u8 unk1C[2]`,
  src/code_8011AB30.c a separate `D_8028FBF4`.
- `Plane *` at +0x4E4 (lw 0x801367E8; lwc1 0x4 off it 0x801367FC; passed as
  a plane 0x80138698).
- `s16` at +0x570 (lh 0x80137F4C); that file has `u8 unk570[4]`.

**Camera** (`D_8028F9C8`): `s32` at +0x17C (sw 0x80136684), inside
src/code_80162BE0.c's `u8 unk178[0x10]`.

**ActBeh** (Actor.unkD0): `s8 unk25` (lb 0x80136950; src/code_80162BE0.c has
it as padding behind `u8 unk24`), `f32 unk00`, `unk04`, `unk08`, `unk0C`
(lwc1 0x80137DCC, 0x80137DB4; lw as a float argument 0x80139798; lwc1
0x80138368), `f32 unk28`.

**ActStats** (Actor.unkD4): `s16 unk04` (lh 0x80136424), `u8 unk09` (lbu
0x801368C0). Agrees with src/code_80165340.c.

**ActShad** (Actor.unkCC): `f32 unk00` (lwc1 0x80138418). Agrees.

**ActCol** (Actor.unkD8): `Plane *unk000[4]` indexed (0x8013737C), `u8
unk188` (lbu 0x80136838). `unk070`/`unk074` are stored as two floats
(0x801364A0); src/code_80165340.c reaches the same words as
`unk058[0].unk18/.unk1C`. Not reconciled, and this object cannot decide it.

**Plane**: `Vec3f` at +0 (lwc1 0x0/0x4/0x8, 0x801373B8..), `u8 unk74` (lbu
0x80138280) indexing `D_801ED74C`.

**SurfType D_801ED74C[]**, stride 0x1C: `f32 unk00` (0x8013829C), `f32
unk10` (0x801386D4). Agrees with src/code_8015C350.c.

**SaveSlot D_801EAA44[]**: `u8 unk11` of slot `D_801EAB24` (lbu 0x801396CC).
src/code_80182090.c reaches the same byte as `D_801EAA55[D_801EAB24 *
0x1C]`, a member declared as a global of its own.

**OSContStatus D_801FAA08[]**: lbu at +3 off a 4-byte stride (0x80133FC4).

**OSContPad D_801FB280[]** (as src/code_8013FBC0.c): 6-byte stride, `u16`
at +0 (lhu 0x80134474, sh 0x801358E4), the stick bytes at +2 and +3 (lbu
0x80134628, 0x80134744; signed: sll/sra 24 around the clamp).

**The demo record's pointers contradict src/code_80180A80.c.** That file
has `extern u8 *D_801FB260; extern u8 *D_801EC768;` and writes
`*(s16 *)D_801FB260 = -1; D_801FB260 += 2;`. Here the cursor is stepped by
`lw / addiu 2 / addu / sw` (0x801354C8, 0x8013550C, 0x801355EC, 0x801357B0,
0x801357DC): the post-increment of a pointer to a 16-bit type. `+= 2` on a
byte pointer is one instruction shorter (measured), and that file is `-O2`,
where the two spellings cannot be told apart. So `u16 *D_801FB260` (or
`s16 *`; the ROM does not say which) with plain `*D_801FB260` and
`D_801FB260++`; `D_801EC768` is the same type by assignment (0x801355D4).
`*D_801FB260++ = x` is excluded: it advances before the store (1333 for
1339, measured).

**`func_8013990C` and `func_801399EC` take a `u8`.** The callee copies
`$a0` to a byte slot of its own and reads it back with `lbu` (0x80139918..
0x80139920). src/code_80139D70.c and src/code_8011C7F0.c declare them
`(s32 arg0)`; their call sites pass `D_80202218`, a u8, and are byte-exact
either way.

**Demo state, declared here for the first time**: `s32 D_801EC744` (the
recorded port), `u16 D_801EC74C[14]` (button masks), `u16 D_801EC76C[2]`
(the recorded port's button mask, this frame and last; CHOICE of one array
over two adjacent u16), `u16 D_801EC770` (frames since it changed), `s16
D_801EC772` (the frame the next recorded pair is due), `s16 D_801EC774`
(count-down to the demo's end), `s32 D_801FA9E0`, `D_801FA9E8` (the frame
each function last ran in), `u16 D_801FA9E4` (the buttons being played
back).

**Globals declared on their own here**: `D_8028FB98` (s32, 4 bytes past the
last member Camera names), `D_8028FBCC` (f32, as src/code_801AE510.c),
`D_801EC748`, `D_801EC749`, `D_801EC7D3` (u8), `D_801EC778`, `7C`, `80`,
`84`, `88`, `94`, `98`, `9C` (f32), `D_801EC78C` (s32), `D_801EF474`,
`D_801F1A94`, `D_801FAA1C` (f32). The run 0x801EC778..0x801EC79C is read one
at a time and never related; whether it is one tuning table is not shown.

**Prototypes that belong in functions.h** (defined in C, called from here):
- `void func_80132DFC(s16 arg0);` (code_80132940.c)
- `void func_801492D4(Vec3f *v);`, `void func_80149350(Vec3f *a, Vec3f *b);`
  (code_80147000.c)
- `void func_801628F4(Actor *, Vec3f *, f32, f32, f32, s32);`
  (code_8015C350.c declares the first parameter over its private `Ent`). The
  calls at 0x801386A4, 0x801387A8, 0x80138868, 0x80139110 and 0x801391A0 pass
  &D_802902D8 or &D_8029F978 and a contact plane's normal.
- `void func_801B33A0(Actor *o, Plane **best, s32 *bestIdx);`
  (code_801AE510.c declares it over private `ObjB` and `Cand`). Called at
  0x801385A8 and 0x80138F98 with an actor record; `Cand` is the plane (its
  f32 at +4 is the normal's y, which is what the function maximises).
- still assembly: `f32 func_80147460(f32 y, f32 x);`, `void
  func_8016049C(Actor *a, f32 b, f32 c);`, `void func_80167604(s32 a);`.
- this object's own, as defined: `s32 func_80133E60(void);`,
  `void func_8013407C(s32 pad);`, `void func_80135568(s32 pad);`,
  `void func_8013640C(void);`, `void func_801364D0(void);`,
  `void func_801366E8(void);`, `s32 func_8013990C(u8 pad);`,
  `s32 func_801399EC(u8 pad);`, `void func_80139ACC(Actor *a, f32 arg1,
  f32 arg2);`.

**func_80147000** (the random-number function) is not called from this
object.

**Nothing in this object contradicts a shared declaration** (`Actor`,
`Vec3f`, `Unk801E7530`, the prototypes in functions.h): every load and store
the six landed functions and the target make through them has the declared
width. The disagreements are between private views in other files, listed
above.
