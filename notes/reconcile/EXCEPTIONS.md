# Places that cannot share the shared declaration

The shared headers hold one declaration of each function, global and type.
This file lists every place that keeps a declaration of its own because its
object is byte-exact only with that one, with what was measured. Each is also
marked at the site (`grep -rn 'PROTOTYPE EXCEPTION\|FREE-STANDING EXCEPTION' src/`).
An entry here is an open question about the original source, not a settled
fact: it says the caller saw another declaration, or none.

## Prototypes

- `sndInit` in `src/game/audioinit.c`: not a codegen exception but an owner
  ruling (2026-12-10, follow-up round): audioinit.c describes the sequencer's
  configuration as its own `AudioConfig` and keeps
  `extern s32 sndInit(AudioConfig *config);`; include/sequencer.h's
  `sndInit(struct SndConfig *c)` is guarded by `LOCAL_PROTOTYPE_sndInit`.
  Unifying the two views would need a cast, which the ruling rejects.

Before that, none.

`func_801AE2E8` was the one: `func_80174D4C` (code_80165340.c) passes it four
arguments, and its definition in code_801A8E30.c had three parameters, so the
caller kept an unprototyped `void func_801AE2E8();`. The definition has since
been given its fourth parameter (`s32 arg3`, unread; all four callers in the
ROM load `$a3`), and code_80165340.c.o is byte-identical with that prototype
in scope (objcheck, 170 of 170), so the exception is gone.

**The mechanism**, for any later one: the caller has
`#define LOCAL_PROTOTYPE_<name>` ahead of `#include "functions.h"` and keeps
its own declaration under a comment that starts `/* PROTOTYPE EXCEPTION`;
`functions.h` wraps the definition's prototype in
`#ifndef LOCAL_PROTOTYPE_<name>`. `proto.py` recognises the marked
declaration, leaves it, and writes the guard. Every other file sees the
definition's prototype.

For all the others:

Every caller of every function defined in C is byte-identical with the
definition's prototype in scope, in everything a caller's code depends on
(scalar widths, float against integer, the return type, the argument count).
Three candidates were resolved by changing the DEFINITION, whose own code left
the parameter's type open, instead of being listed:

| function | definition said | callers showed | resolution |
|---|---|---|---|
| `func_80189E78` | `u16 arg7` (its prologue loads it with `lhu`) | `func_801B889C` (code_801B7B40.c) loads the value it passes with `lh`; with a `u16` parameter in scope that is `lhu` | `s16 arg7`, decided by the ROM. The definition only stores the value to a 16-bit member and emits the same `lhu` for `s16`. Commit 328d141. |
| `func_80147000` | `u32 n` (the ROM divides with `divu`) | `func_801B9C44` (code_801B7B40.c) converts an f32 argument with a bare `trunc.w.s`, the signed conversion; with `u32 n` that object's `.text` is 0x30 bytes longer. `func_8018A050` (code_80188F90.c) has the UNSIGNED conversion at nine calls, from an explicit `(u32)step` in its source | **A CHOICE, not a ROM decision**: `s32 n`, with the state `D_801ED3F0` as `u32`. The definition is 31/31 with either pairing. One of the two callers carries an explicit cast whichever is right: the ROM cannot tell `u32 n` + `(s32)amp` from `s32 n` + `(u32)step`. `s32` is the one every matched source fits as written. Commit 630cc50; the wording there ("the callers decide") overstates it, the comment at the definition is the accurate one. |
| `func_8014D61C` | `u8 arg0, u8 arg1, u8 arg2` (its body masks each with `andi 0xFF`) | `func_801ABD38` (code_801A8E30.c), the one caller that passes variables, sign-extends them (`sll`/`sra` 16 at 0x801ABEC8..D4); with `u8` in scope they are masked and it is 365 words for 367 | `s16` for all three. The definition is 20/20 with `u8`, `s16` or `s32` (the masks are the conversion to `func_8012A738`'s `u8` parameters), and every other caller passes constants. **s16 against s32 is a CHOICE**: both give the ROM's bytes in the definition and in `func_801ABD38`. This replaces the prototype exception the candidate for `func_801ABD38` asked for. |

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

**What has not been converted** is listed, per file and symbol, in
`BLOCKERS.md`, which is generated from the tree; the hand-kept tables that
stood here were out of date. A row there whose member column says "no member
of that type there" is a symbol whose declared type disagrees with the
shared struct at that offset: one of the two is wrong, and that is where the
next exception, if there is one, will come from.

## Read through a pointer because direct members do not match

Sites where a vector member is read through a pointer to it, because the
ROM's addressing is what an access through a pointer gives and not what
direct members give (`notes/history/func_8016A058/HANDOFF.md`, "The vector-access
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

**Two checks before a row goes here.** Both have removed a row that I had
put in:

1. *Is the odd-width access an argument?* A parameter narrower than the
   member makes cc1 load only the part it needs: `func_80182F0C(actor,
   actor->unk24)` with a `u8` parameter is the ROM's `lbu 0x25` of an s16 at
   +0x24, and `func_801A7AC4(q->unk26)` the same at +0x27. A byte read
   inside a halfword member is first of all a missing prototype.
2. *Does the load's sign say anything?* A 16-bit value copied to a 16-bit
   place is loaded with `lhu` whatever its sign (measured: the demo cursor's
   three reads are byte-identical through `s16 *` and through `u16 *`). Only
   a load whose value is then used wider (extended, compared, added) shows
   the member's sign.

| member | shared | the other spelling | why undecided | would decide it |
|---|---|---|---|---|
| `ActBeh` +0x24, +0x25 | `s8 unk24[3]` (code_8015C350.c indexes it with a variable) | `u8 unk24; s8 unk25;` (code_80133E60.c, code_80162BE0.c) | +0x25 is read with `lb` (0x80136950), which agrees with s8. +0x24 is only ever stored | a LOAD of +0x24: `lbu` would make element 0 unsigned and the member not one `s8[3]` |
| `ActStats.unk18` | `union { s32 i; f32 f; }` | `f32` (code_80191120.c) | code_801425D0.c stores an integer zero (`sw $zero`) and reads a float; code_80191120.c stores a float zero | nothing contradicts the union; a third file reading it as an integer would confirm it is not simply an f32 with one odd store |
| `ActBeh.unk44` | `u32` (code_801AE510.c) | `s32` (code_80191120.c) | no signed or unsigned compare, shift or conversion of it in matched code | `slt` against `sltu`, `sra` against `srl`, or a conversion to float |
| `ActStats.unk03` | `s8` (code_8015C350.c) | `u8` (code_80133E60.c, which never reaches it) | one file reads it | a second file loading it: `lb` or `lbu` |
| `Actor.unk28` | `u32` | `s32` in five files | only masked and tested for zero | as `ActBeh.unk44` |
| `Actor.unk22` | `s8` (`lb 0x22($v0)` in func_8016A058; since then compared with a constant, through the shared member, in matched code of code_8012C5E0.c, code_80197360.c, code_8019A990.c and code_801B7B40.c: none is an argument) | `u8` in code_801425D0.c and code_80191120.c, which only store | no longer open in practice: five files load it signed | an `lbu` of it elsewhere would be a contradiction, not a choice |
| `Unk801E7530.unk04`, `.unk05[]` | `s8` (code_80182090.c and func_8016A058 read with `lb`) | `u8` in code_8011C7F0.c, which only stores | as `Actor.unk22` | an `lbu` |
| `func_80147000`'s parameter | `s32` | `u32` | a float argument is converted unsigned in two files and signed in two; one side carries an explicit cast whichever it is | nothing in a caller can; only a caller passing a value whose promotion differs |
| `Actor.unk90` | `f32[3]` (code_8015C350.c indexes it with a variable) | `Vec3f`, like `unk78` and `unk84` beside it | nothing copies it whole | an aggregate copy (three consecutive lw/sw or lwc1/swc1 of +0x90/94/98) |
| `Instr.unk28` | `u32` (code_80197360.c, code_8019A990.c) | `s32` (code_80191120.c) | flag bits: masked and tested (`lw 0x10C` / `andi`), 78 uses in the three files, none an argument | as `ActBeh.unk44` |
| `NmeAi.unk198` | `s32` (code_80191120.c, code_8019A990.c, code_80182090.c) | `u32` (code_80165340.c) | flag bits: masked, or-ed and tested | as `ActBeh.unk44` |
| `Plat.unk14` | `u32` (code_80179810.c, code_8011AB30.c, code_8012C5E0.c, code_80180A80.c, code_801B4010.c, code_80165340.c) | `s32` (code_8011C7F0.c, code_80155B90.c, code_8015C350.c, code_80182090.c) | flag bits: only masked, or-ed and tested (`lw 0x14` / `andi`), in all nine | as `ActBeh.unk44` |
| `Plat.unk74`, `unk75`, `unk76` | `u8` (code_80182090.c) | `s8` | stored only (`sb` at 0x80182EDC, 0x80187264, 0x80187278) | a load: `lb` or `lbu` |
| `Ptcl.unk08` | `s32` (func_801A6844 stores an `s32` argument to it) | a pointer: no other spelling existed, the member was padding | stored (`sw` at 0x801A688C) and compared for equality between two nodes (0x801A6A1C); both functions are byte-identical with `void *` | a load used as an address, or arithmetic on it |
|  | **DECIDED 2026-12-09 (feat/data-low): `Src *`.** The member is a load used as an address after all -- `((Src *)p->unk08)->unk18` (code_801A6820) and handed to func_80154300 (Src *) -- and the three values ever stored in it are D_80297908/10/3C, which func_8014FCF8 fills. Those three are `Src *` in every file now, func_801A6844 takes `Src *arg5`, and the casts are gone; byte-identical. |  |  |  |
| `Ptcl.unk31` | `u8` | `s8` | flag bits, only masked (`lbu`/`andi`); func_801A6844 and func_801A69F8 are byte-identical with `s8` | a load used wider than a mask: compared, extended or added |
| `Ptcl.unk88` | `s16` | `u16` | stored only (`sh` at 0x801A6888); func_801A6844 is byte-identical with `u16` | a load: `lh` or `lhu` used wider |

`ActStats.unk00` (beside `unk03` above) was never on this list, because only
one file used it; it is DECIDED all the same: `s8`, by the branch
feat/tu-8012C5E0 on the owner's instruction, from seventeen `lb` loads in
func_801308A4 and func_8012D478 (code_8012C5E0.c). The addresses are at the
member in `include/structs.h` and the row is in `RENAMES.md`.

The demo cursor's pointee (`D_801FB260`, `D_801EC768`) was on this list and
is DECIDED: `s16 *`. code_80180A80.c stores the end marker -1 through it with
`li $v0,-1` (0x80181858), which a `u16` pointee does not give. I had read
code_80133E60.c's three `lhu` loads through it as evidence for `u16`; they
are not (check 2 above: each is stored straight to a 16-bit global), and
that file's own comment had said so. With `s16 *` every object is identical
and no file casts.

`Actor` +0x24 / +0x25 was on this list for one round and is DECIDED: the one
byte read of +0x25 in the ROM (`lbu` at 0x80182B7C) is `Actor.unk24`, an
s16, passed to `func_80182F0C`'s `u8` parameter: cc1 narrows at the call by
loading the low byte. Written `func_80182F0C(actor, actor->unk24)` it is
byte-identical; the cast spelling `((u8 *)&actor->unk24)[1]` that stood
there was mine and was not needed. The same shape is worth trying wherever
a byte inside a wider member is read on its own.

`Actor.unk78` and `Actor.unk84` were on this list and are decided: both are
`Vec3f` (each is copied whole by matched code, and the code that indexes
them is byte-identical on the struct). The comment at `Actor` has the
instructions.


## State.cur: signed in the screens, unsigned in the menu driver

`State.cur` (structs.h) is compared signed by the four menu screens
(code_80110520.c, code_80112830.c, code_80117020.c, code_80118B70.c: bgtz,
blez and slti, eleven sites, 0x80111114 the first) and unsigned by
code_8010E0D0.c's func_801100B8 (sltu at 0x8011027C against
`D_801F613C - 1`, at 0x80110328 against `D_801F6128[4]`). No one spelling
gives both: as `u32` (how it was shared first) the screens needed eleven
`(s32)` casts; as `s32` func_801100B8 needs two `(u32)` casts. Making the
other operands unsigned instead is contradicted: `D_801F6128` as `u32[]`
changes five objects. CHOICE: `s32`, the two casts at the driver's bound
tests. The original very likely had two views of the record (or of the
count it is compared with); the ROM does not say which.

## Light, Ambient: the SDK's alignment (measured, no exception)

`PR/gbi.h` has the SDK's `Light`/`Ambient` unions with `long long` fillers.
code_80188F90.c had them with `s32` fillers (4-aligned) and
code_801B4010.c had `Ambient` as a plain struct (1-aligned). All 182 objects
are byte-identical with the SDK's spelling, so the ROM's code does not
decide; the objects of these types are at 8-aligned addresses (0x80297C38,
0x802991A0, 0x802988C0), which the SDK's alignment agrees with.

## Src.unk1C / Src.unk20 stay s32 (owner ruling of 2026-12-09, second set)

The ruling: `u8 *` / `u16 *` if the users can be written as ordinary pointer
code, byte-identical; not if it takes a cast at every use. Measured:
`u8 *`/`u16 *` is byte-identical in all objects, but nearly every use is
writing the picture's address into a display-list word, which this
repository spells as integer words:
- `*D_8029F438 = src->unk1C` and its five siblings (code_8018B310.c 24
  sites, code_801AE510.c 12): the six slot globals are `s32 *` into the
  words code_80150110.c's loader relocates as integers (`pp = (s32 *)(p +
  4); t = *pp; ... *pp = t`);
- `g->w1 = src->unk1C` (code_8014A5C0.c 6, code_801A6820.c 1), and
  func_801C6270's two `s32` texture arguments (code_8014A5C0.c 4).
That is about 37 `(s32)`/`(u32)` casts. Retyping the six slot globals as
pointers to pointers instead moves ten casts into code_80150110.c's
relocation code, which is to keep its s32 view. So both stay `s32`.

The one file that reads the texels and the palette as arrays,
code_801AE510.c (func_801B392C), reads them through a view of the word:
`((u8 *)D_8029F440[n]->unk1C)[k]`, `((u16 *)D_8029F440[n]->unk20)[i]`
(nine sites; byte-identical). `D_8029F440` is `Src *[]` in variables.h; it
had been `Grid *[]` there and `Pal *[]` in code_8018B310.c.

## Blur and NodeQ stay two types (owner ruling of 2026-12-09, second set)

`NodeQ` (0x578, structs.h) is the motion-blur trail node of the list at
0x802AA9E0, whose count is at +0x578; `Blur` (0x580, structs.h) is what a
platform allocates under the same name, with an f32 at +0x578. No code shows
one containing the other (code_80182090.c writes the f32 at +0x578 of its
0x580-byte allocation and passes the pointer to code_801B7B40.c's trail
functions, which never read past +0x577). They stay separate types.

## ObjPlane: the twelve local definitions stay (owner ruling of 2026-12-09, second set)

The collision triangle's corners at +0x10: code_80165340.c
(func_80173D28), code_80179810.c and code_801A6820.c walk them as
`Vec3f[3]` with a 12-byte stride; code_80155B90.c and code_801B4010.c index
21 floats flat (`unk10[i * 3]`, `unk10[18 + edge]` for the edge lengths at
+0x58, `unk10[axis]`), and code_801B4010.c measured `Vec3f unk10[3]`
indexed `[j]` at 323/331 (the 0x10 is folded into the index instead of
riding on the loads). Measured for this ruling: with `Vec3f` corners,
code_801B4010.c's site written `((f32 *)p->unk10)[k * 3]` is
byte-identical. One definition is therefore reachable only with a cast
chosen for the codegen on one side (every flat site of code_80155B90.c, or
the reverse in the three Vec3f files). The tag `struct ObjPlane` stays
completed per file under the files' names (`Plane`, `Poly`, `Floor`,
`PolyInfo`).

## ObjBank: the base is 0x8028F828 (measured, no exception)

The object-bank table was `Bank` at 0x8028F828 in two files and
`Unk8028F82C` at 0x8028F82C in four, the same 16-byte records seen from two
bases. func_80151FD0 is unoptimized and loads +0x00 of each record from
0x8028F828 (`lw v1,0(at)` against `%lo(D_8028F828)`), so the records start
there; the four files' spelling, rebased, is byte-identical (including
code_8011C7F0.c's optimized teardown, whose loop pointer is
&D_8028F828[i].unk08). The entry's object is `ActSkel *` (func_80151FD0
hands it out as one): the loader func_80150EA4, which relocates it as an
integer, takes `(s32)` and `(ActSkel *)` at its two relocation sites, and
the three teardown loops lose their `(Unk80150EA4Obj *)` casts.

## Src +0x10/+0x12 are u16 (measured)

`Src` had `s16` at +0x10/+0x12 with no instruction found for the sign.
code_80150110.c's `Unk80154300`, the view func_80154300 draws a picture
through, had `u16`, and that function (unoptimized) needs it: as `s16`
the G_SETTILE words take `sll 16; sra 16` where the ROM has `andi 0xffff`.
Every other object is byte-identical with `u16`, so `Src` has `u16`.

The three files that pass `Src.unk1C` to func_80181A40 (`u8 *`) take a
`(u8 *)` view of it (code_8011C7F0.c one site, code_80139D70.c two), as
code_801AE510.c does: the owner's Src ruling keeps the member `s32`.

## Mtx, LookAt, Hilite: the SDK's, in PR/gbi.h (measured, no exception)

`Mtx` was in PR/gu.h (`union { s32 m[4][4]; s16 i[16]; }`, 4-aligned) and
copied into code_801A6820.c and code_801425D0.c (a plain struct), which
cannot include gu.h (its `MtxF` typedef collides with structs.h's). PR/gu.h
also had its own `Light_t`/`Light` beside gbi.h's. All of them, and `LookAt`
and `Hilite`, are now the SDK's spelling in PR/gbi.h (`Mtx_t`, `long long`
alignment), gu.h includes gbi.h, and all 182 objects, the thirteen gu ones
included, are byte-identical.
