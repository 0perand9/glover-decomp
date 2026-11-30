# code_80133E60 — working notes

Run 17's object, vram `[0x80133E60, 0x80139C34)`, nine functions, `-O0 -G0`.
It is the controller layer (start-up, per-frame read, the per-port state
array `D_801FAA90`) and the camera's per-frame control function
`func_801366E8` with its helpers.

| function | insns | state |
|---|---|---|
| func_80133E60 | 135 | C |
| func_8013407C | 1339 | pragma |
| func_80135568 | 937 | pragma |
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

## func_801366E8

Landed. It is the player's controls for one frame (pause request, the
look-around view, stick to heading, the push on the player or the ball); the
header comment in the `.c` has the walk-through and what the ROM decided.

How it was worked, since it is the method for the two that are left:

1. `dis.sh` + `compress.py` (scratch) fold the three patterns that make
   `-O0` listings long: the `%hi`/`%lo` pairs into one line with the symbol,
   the eight-instruction `D_801FAA90[D_80202218]` index into `PADIDX`, and
   the delay-slot nops away. 3209 instructions read as 2188 lines.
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

**Pad190** (`D_801FAA90[]`, 0x190 a port)
- `s16 stickX` +0x0 (lh 0x801370F8; lhu/negu/sh 0x801377C4), `s16 stickY`
  +0x2 (lh 0x80137158). Same as src/code_8011AB30.c.
- `f32 unk004` +0x4 (lwc1 0x8013772C), `f32 unk008` +0x8 (swc1 0x80137878),
  `f32 unk18C` +0x18C (lwc1 0x801379F0).
- **The per-button members are arrays of fourteen**: `u8 unk01A[14]`,
  `u8 unk028[14]`, `u8 unk036[14]`, `u8 unk060[14]` (func_8013407C forms
  each base and adds a loop index: 0x801342E4, 0x801342B4, 0x8013434C; +0x60
  as `addiu` of 0x801FAAF0), `s32 unk0E0[14]` (func_80133E60, 0x80133F6C)
  and `s32 unk118` behind it (0x80134008). src/code_80165340.c's scalar
  `unk036..unk039`, `unk01A..unk01C`, `unk060/unk061` and `s32 unk0E8` are
  elements of these. func_8013407C also forms +0x70 and +0xA8 the same way
  (two more s32 arrays, not declared yet).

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

**func_80147000** (the random-number function) is not called from this
object.

**Nothing in this object contradicts a shared declaration** (`Actor`,
`Vec3f`, `Unk801E7530`, the prototypes in functions.h): every load and store
the six landed functions and the target make through them has the declared
width. The disagreements are between private views in other files, listed
above.
