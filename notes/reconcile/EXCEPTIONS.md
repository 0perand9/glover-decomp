# Places that cannot share the shared declaration

The shared headers hold one declaration of each function, global and type.
This file lists every place that keeps a declaration of its own because its
object is byte-exact only with that one, with what was measured. Each is also
marked at the site (`grep -rn 'PROTOTYPE EXCEPTION\|FREE-STANDING EXCEPTION' src/`).
An entry here is an open question about the original source, not a settled
fact: it says the caller saw another declaration, or none.

## Prototypes

One.

| function | definition | caller | what it declares | measured |
|---|---|---|---|---|
| `func_801AE2E8` | `void func_801AE2E8(s16 arg0, Vec3f *arg1, u8 *arg2)` in code_801A8E30.c, matched | `func_80174D4C` in code_80165340.c | `void func_801AE2E8();`, unprototyped | The caller passes FOUR arguments at two sites (`addiu $a3,$a3,-0x3E8` at 0x80174FB4 and 0x80175178, ahead of the `jal`s). With the three-parameter prototype in scope the calls do not compile. Unprototyped and a four-parameter prototype `(s16, Vec3f *, Vec3f *, s32)` give the same bytes; unprototyped is kept as the smaller claim (no prototype was in scope there, not that a wrong one was). Found and measured by the agent on code_80165340.c |

**The mechanism**, for this and any later one: the caller has
`#define LOCAL_PROTOTYPE_<name>` ahead of `#include "functions.h"` and keeps
its own declaration under a comment that starts `/* PROTOTYPE EXCEPTION`;
`functions.h` wraps the definition's prototype in
`#ifndef LOCAL_PROTOTYPE_<name>`. `proto.py` recognises the marked
declaration, leaves it, and writes the guard; `func_801AE2E8` was moved to
`functions.h` that way. Every other file sees the definition's prototype.

For all the others:

Every caller of every function defined in C is byte-identical with the
definition's prototype in scope, in everything a caller's code depends on
(scalar widths, float against integer, the return type, the argument count).
Two candidates were resolved by changing the DEFINITION, whose own code left
the parameter's type open, instead of being listed:

| function | definition said | callers showed | resolution |
|---|---|---|---|
| `func_80189E78` | `u16 arg7` (its prologue loads it with `lhu`) | `func_801B889C` (code_801B7B40.c) loads the value it passes with `lh`; with a `u16` parameter in scope that is `lhu` | `s16 arg7`, decided by the ROM. The definition only stores the value to a 16-bit member and emits the same `lhu` for `s16`. Commit 328d141. |
| `func_80147000` | `u32 n` (the ROM divides with `divu`) | `func_801B9C44` (code_801B7B40.c) converts an f32 argument with a bare `trunc.w.s`, the signed conversion; with `u32 n` that object's `.text` is 0x30 bytes longer. `func_8018A050` (code_80188F90.c) has the UNSIGNED conversion at nine calls, from an explicit `(u32)step` in its source | **A CHOICE, not a ROM decision**: `s32 n`, with the state `D_801ED3F0` as `u32`. The definition is 31/31 with either pairing. One of the two callers carries an explicit cast whichever is right: the ROM cannot tell `u32 n` + `(s32)amp` from `s32 n` + `(u32)step`. `s32` is the one every matched source fits as written. Commit 630cc50; the wording there ("the callers decide") overstates it, the comment at the definition is the accurate one. |

## Globals: member against free-standing

One, found when the object at 0x8029F468 was shared:

| symbol | file | is | measured |
|---|---|---|---|
| `s8 D_8029F487` | code_801AE510.c | `D_8029F468.unk1F` (it was also `Party.mode` in that file, and every other function there reads it as the member) | `func_801B3BB8` does not match with the member, measured twice, the second time with every access in the file going through `D_8029F468`. The ROM reads and writes the byte there with four separate absolute accesses (`lui`/`lb %lo` three times, `lui $at`/`sb` once): a scalar global. As a member, cc1 forms the address once (`la $v0,D_8029F468+31`) and uses `0($v0)` for the last load and the store. Same length, 52 of 60 words equal in place (words 42..49 differ: the load takes one word more, the store one fewer, the six between sit one word later; an earlier version of this row said "four words", which counted instructions in the compiler's output, not words in place). `func_801B3EF4`, in the same file, needs the MEMBER form for the same byte (its comment: the address goes into `$s0` because two reads straddle a call, which a bare scalar does not do), so the ROM shows both behaviours for one address. What the original did in `func_801B3BB8` (a second symbol, an accessor, a copy) is not recovered |

Every spelling tried for `func_801B3BB8`, scored as words of the function
equal in place to the ROM's (60 words, linked, relocations applied):

| spelling of the byte in that function | score | |
|---|---|---|
| `s8 D_8029F487`, a global of its own (in the tree) | 60/60 | |
| `D_8029F468.unk1F` | 52/60 | words 42..49 |
| `(&D_8029F468)->unk1F` | 52/60 | byte-identical to the line above (the two objects compared). The form that made the vector sites come out absolute does nothing here |
| read into the `s32` local once at the top, compared from the local, written back once (`old = D_8029F468.unk1F; ... D_8029F468.unk1F = arg0;`) | 33/60 | the ROM re-reads the byte for each of the two tests and again after the loop; one read cannot give three loads |
| `s8 *m = &D_8029F468.unk1F;` and `*m` throughout | 12/60 | not looked into further |

So the two forms asked for do not close it, and the one that reads the byte
once is further away: the ROM's four accesses are four accesses.

What "the member" means for that measurement, and its limit: the member
form was `D_8029F468.unk1F`, with the object declared at 0x8029F468. The
two names resolve to one address only because the link pins every `D_`
name to a number (`undefined_syms_auto.txt`; `notes/STITCH_FREE.md`). So
this shows the function does not reach the byte as a member of an object
DECLARED AS WE DECLARE IT; it cannot show whether the original's object had
another name, base or extent there.

A warning about how these are measured: `member.py`'s batch reported a second
exception, `D_8029011C` in code_8011AB30.c, that was false. Re-run, that
file is byte-identical with the member (`D_8028FBD8.unk540[2]`) and has it.
The cause was not found: cc1 is deterministic when run alone (twelve
compiles of that file, one output), and nothing else in this tree was
building. `member.py` and `proto.py` now measure every "differs" a second
time from a clean object (all intermediates of that source deleted) before
they write a marker, take the second measurement, and log a disagreement to
`build/remeasured.log`. The exception above was measured that way by hand.

What was converted, each file tried on its own and accepted only if its
object links to the same bytes (`notes/reconcile/member.py`):

- **The three actor records** (0x802902D8, 0x8029F978, 0x8028F8E0): 23
  symbols that were globals of their own inside them are members now.
- **The game-state record** (0x801E7530): `D_801E7530` as a scalar,
  `D_801E7531`, `D_801E753C`, `D_801E753E`, `D_801E7541`, `D_801E7542`,
  `D_801E7584`, `D_801E7586`, `D_801E758C` in fourteen files are members of
  `D_801E7530[0]`. That includes the two-member struct `Fade` two files laid
  over 0x801E753C and 0x801E758C, and three "array spellings" that existed
  only to give a load MEM_IN_STRUCT_P (`s8 D_801E7531[]`, `u8 D_801E7584[]`,
  `s8 D_801E7530[]` indexed [1] and [4]): the real member carries the same
  flag and every one of those files is byte-identical with it.

**A caution about the absence of exceptions.** It is a result about the
objects tried, which are the two whose layout was already agreed. A
conversion is only attempted where the symbol's declared type is the member's
type; the ones below were NOT attempted, and some of them may well turn out
to be exceptions.

Not attempted, inside the actor records:

| symbol | file | why not |
|---|---|---|
| `u8 D_8028F914[]`, `u8 D_80290374[]` | code_801425D0.c | opaque byte arrays where the record has a Vec3f and a Quat; needs the call sites read |
| `f32 D_8028F958[]` | code_8014A5C0.c | indexed [0] and [1]: it is `unk78[]` of the record, the tool does not map an array onto an array |
| `Vec3f D_8029F9DC`, `Vec3f D_80290350` | code_80139D70.c | a vector where the shared struct has `unk64/68/6C` and `unk78[3]`; one of the two spellings is wrong and that file's use has to say which |
| `Blk D_80290300` | code_8019A990.c, code_801A8E30.c, code_801AE510.c | a second struct laid over the record at 0x802902D8 from +0x28; `Blk`'s members have to be mapped onto `Actor`'s |
| `Quat D_8029FA14`, `World D_8029F978` | code_801AE510.c | its `World` has a Vec3f + f32 at +0xAC where the shared struct has a Quat (an axis and an angle: both readings are of the same four floats) |
| `D_802903AC`, `D_8029F9AC` and the file's `Unk300` | code_80191120.c | held by another agent |

Not attempted, other objects (`inventory_globals.md` lists every address):
everything inside `D_8028FBD8` (0x5AC), `D_80290188`, `D_8029F468`, the
camera object, and the three actor-list sentinels at 0x80269F70, 0x8026A058
and 0x8026A148.

## Read through a pointer because direct members do not match

Sites where a vector member is read through a pointer to it, because the
ROM's addressing is what an access through a pointer gives and not what
direct members give (`notes/func_8016A058/HANDOFF.md`, "The vector-access
mechanism"). That a pointer is involved is the ROM's; its spelling is ours.

**The shared macro `VSUB(d, a, b)`** (`include/structs.h`, every operand an
address) is now the spelling at three sites, each byte-identical through
`make objcheck` and a linked `make verify`:

| site | file | was | with `VSUB` |
|---|---|---|---|
| `func_8014CF98`, camera position minus the actor's, in a loop with a call | code_8014A5C0.c | a block-local `Vec3f *pos` for the actor's position and three free-standing floats for the camera's | `VSUB(&sp90, &D_8028F9C8.unk004.unk34, &D_8028F8E0.unk34);` identical. No pointer variable left |
| `func_8015C924` | code_8015C350.c | its own `VEC3F_SUB`, the same body as a comma expression | identical with the brace form |
| `func_80162FF8` (near-miss, not landed) | code_80162BE0.c | - | measured by that file's agent, 1280-row neutral |
| `func_801B4D90` | code_801B4010.c | a block-local `Vec3f *eye` | `VSUB(&dir, &pos, &D_8028F8E0.unk34);` identical |

**Measured, not applied (the file is held):** all four pointer sites of
`func_8016A058` in code_80165340.c, its oddity 5, are byte-identical with
macros that take addresses and no pointer variable, one at a time and all
together (`make objcheck` on a scratch edit, then restored):

| site | in the tree | with the macro |
|---|---|---|
| case 34, the plane-side test | `Vec3f *vq`, `*vp`, two dot products written out | `(VDOT(&D_802902D8.unk34, &pl->unk00) + pl->unk0C) * (VDOT(&D_8029F978.unk34, &pl->unk00) + pl->unk0C) < 0.0f` |
| case 35 | `Vec3f *vp = &D_802902D8.unk58;` and three scalings | `VSCALE(&D_802902D8.unk58, dk);` |
| case 44 | `Vec3f *vp = &D_802902D8.unk34;` and three additions | `VADD(&sp28, &sp28, &D_802902D8.unk34);` |
| case 42, `VSUB42(o)` at 15 places | a macro declaring `Vec3f *vp` | `VSUB(&sp28, &(o)->unk0B4, &D_802902D8.unk34)` |

The patch is `notes/reconcile/func_8016A058_vector_macros.patch`; the macros
are in `include/structs.h`. With it applied no site of this class is left
in the tree: **one family of address-taking macros serves all seven**
(`func_8014CF98`, `func_8015C924`, `func_801B4D90`, the four here). What
that does not show is that the original had exactly these four macros;
`VSUB42`'s fifteen uses with the same second operand may have been a macro
of their own on top.

## Types the ROM has not decided

Members of shared structs whose type two files disagreed about, where every
object is byte-identical with the shared spelling and no matched code tells
the two apart. "Would decide it" is the kind of instruction to look for when
new code lands in these structs.

| member | shared | the other spelling | why undecided | would decide it |
|---|---|---|---|---|
| `ActBeh` +0x24, +0x25 | `s8 unk24[3]` (code_8015C350.c indexes it with a variable) | `u8 unk24; s8 unk25;` (code_80133E60.c, code_80162BE0.c) | +0x25 is read with `lb` (0x80136950), which agrees with s8. +0x24 is only ever stored | a LOAD of +0x24: `lbu` would make element 0 unsigned and the member not one `s8[3]` |
| `ActStats.unk18` | `union { s32 i; f32 f; }` | `f32` (code_80191120.c) | code_801425D0.c stores an integer zero (`sw $zero`) and reads a float; code_80191120.c stores a float zero | nothing contradicts the union; a third file reading it as an integer would confirm it is not simply an f32 with one odd store |
| `ActBeh.unk44` | `u32` (code_801AE510.c) | `s32` (code_80191120.c) | no signed or unsigned compare, shift or conversion of it in matched code | `slt` against `sltu`, `sra` against `srl`, or a conversion to float |
| `ActStats.unk03` | `s8` (code_8015C350.c) | `u8` (code_80133E60.c, which never reaches it) | one file reads it | a second file loading it: `lb` or `lbu` |
| `Actor.unk28` | `u32` | `s32` in five files | only masked and tested for zero | as `ActBeh.unk44` |
| `Actor.unk22` | `s8` (`lb 0x22($v0)` in func_8016A058) | `u8` in code_801425D0.c and code_80191120.c, which only store | decided for now by the one load | an `lbu` of it elsewhere would be a contradiction, not a choice |
| `Unk801E7530.unk04`, `.unk05[]` | `s8` (code_80182090.c and func_8016A058 read with `lb`) | `u8` in code_8011C7F0.c, which only stores | as `Actor.unk22` | an `lbu` |
| `func_80147000`'s parameter | `s32` | `u32` | a float argument is converted unsigned in two files and signed in two; one side carries an explicit cast whichever it is | nothing in a caller can; only a caller passing a value whose promotion differs |
| `Actor.unk90` | `f32[3]` (code_8015C350.c indexes it with a variable) | `Vec3f`, like `unk78` and `unk84` beside it | nothing copies it whole | an aggregate copy (three consecutive lw/sw or lwc1/swc1 of +0x90/94/98) |
| `Actor` +0x24, +0x25 | `s16 unk24` (code_80165340.c counts it down: `D_802902D8.unk24 - 1`; code_80182090.c stores a halfword there through its `UnkFCF0`) | `u8` at +0x25 (and something at +0x24) | ONE instruction in the ROM reads +0x25 as a byte: `lbu $a1,0x25($s0)` at 0x80182B7C (func_80182090, passed on as func_80182F0C's `u8` argument). On the s16 it is written `((u8 *)&actor->unk24)[1]`. A halfword whose low byte is read alone, or two bytes that other code moves together: not decided | a second byte access to +0x24 or +0x25, or a signed halfword load of +0x24 used as a number |
| `Plat.unk14` | `u32` (code_80179810.c, code_8011AB30.c, code_8012C5E0.c, code_80180A80.c, code_801B4010.c, code_80165340.c) | `s32` (code_8011C7F0.c, code_80155B90.c, code_8015C350.c, code_80182090.c) | flag bits: only masked, or-ed and tested (`lw 0x14` / `andi`), in all nine | as `ActBeh.unk44` |
| `Plat.unk74`, `unk75`, `unk76` | `u8` (code_80182090.c) | `s8` | stored only (`sb` at 0x80182EDC, 0x80187264, 0x80187278) | a load: `lb` or `lbu` |
| the demo cursor's pointee (`D_801FB260`, `D_801EC768`) | `u16 *` (code_80133E60.c defines both; it reads through the cursor with `lhu`: 0x801355E4, 0x801357A8, 0x801357D4) | `s16 *` | code_80180A80.c stores the end marker -1 through it with `li $v0,-1` / `sh` (0x80181858, 0x8018185C); through `u16 *` cc1 loads the constant as `li $v0,0xFFFF` (measured, one word), so that store carries a `(s16 *)` cast. With an `s16` pointee the three reads would need a cast to give `lhu`. Decided only up to "one of the two files carries a cast" | a second signed or unsigned use on either side: another constant stored through it, or a load in a file that does not also define it |

`ActStats.unk00` (beside `unk03` above) was never on this list, because only
one file used it; it is DECIDED all the same: `s8`, by the branch
feat/tu-8012C5E0 on the owner's instruction, from seventeen `lb` loads in
func_801308A4 and func_8012D478 (code_8012C5E0.c). The addresses are at the
member in `include/structs.h` and the row is in `RENAMES.md`.

`Actor.unk78` and `Actor.unk84` were on this list and are decided: both are
`Vec3f` (each is copied whole by matched code, and the code that indexes
them is byte-identical on the struct). The comment at `Actor` has the
instructions.

