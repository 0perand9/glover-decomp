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

(filled in by step 5)
