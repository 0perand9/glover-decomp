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
Two candidates turned out to be the definition's error, not the caller's, and
were settled by the ROM instead of being listed:

| function | definition said | callers showed | resolution |
|---|---|---|---|
| `func_80147000` | `u32 n` (the ROM divides with `divu`) | `func_801B9C44` (code_801B7B40.c) converts an f32 argument with a bare `trunc.w.s`, the signed conversion; with `u32 n` that object's `.text` is 0x30 bytes longer | `s32 n`, and the state `D_801ED3F0` is `u32`. The definition is 31/31 with either pairing; only this one fits the caller. Commit 630cc50. |
| `func_80189E78` | `u16 arg7` (its prologue loads it with `lhu`) | `func_801B889C` (code_801B7B40.c) loads the value it passes with `lh`; with `u16` that is `lhu` | `s16 arg7`. The definition only stores the value to a 16-bit member and emits the same `lhu` for `s16`. Commit 328d141. |

## Globals: member against free-standing

(filled in by step 5)
