# Places that cannot share the shared declaration

The shared headers hold one declaration of each function, global and type.
This file lists every place that keeps a declaration of its own because its
object is byte-exact only with that one, with what was measured. Each is also
marked at the site (`grep -rn 'PROTOTYPE EXCEPTION\|FREE-STANDING EXCEPTION' src/`).
An entry here is an open question about the original source, not a settled
fact: it says the caller saw another declaration, or none.

## Prototypes

None.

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

None. Nothing in `src/` carries a FREE-STANDING EXCEPTION marker.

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

One site did not match as a direct member and is NOT listed as an exception,
because the ROM says what it is instead:

| site | free-standing | direct members | resolution |
|---|---|---|---|
| `func_8014CF98` (code_8014A5C0.c), the actor position at 0x8028F914/18/1C read in a loop with a call | matches | `.text` one word longer: 0/4/8 off one register, where the ROM has three absolute loads | read through a pointer to the member (`Vec3f *pos = &D_8028F8E0.unk34;`), byte-identical. That an access through a pointer is what the ROM shows follows from the mechanism in `notes/func_8016A058/HANDOFF.md` (a pointer whose value cse knows folds to a constant address; a member address does not). The pointer's SPELLING is ours: a block-local, an inline or a macro taking `Vec3f *` cannot be told apart. Same class as oddity 5 of `func_8016A058`. |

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
