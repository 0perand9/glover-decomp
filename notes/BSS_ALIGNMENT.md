# How the game's `.bss` is aligned: globals and statics differ

Measured on the game objects whose `.bss` is defined in C. The rule is what
the Makefile's COMM_IN_ORDER implements.

| kind | cc1 writes | alignment in the ROM |
|---|---|---|
| global (file scope, not `static`) | `.comm name,size` | 8 if 8 bytes or more, 4 if 4 or more, 2 if 2 or more (gas's own `.lcomm` ladder) |
| `static` | `.lcomm name,size` | the largest power of two that DIVIDES the size, at most 4 (was "at most 8" until code_8011C7F0, below) |

Both kinds go in ONE list, in the order the file first declares them
(`notes/STITCH_FREE.md`).

## The two objects that force it

**code_8012ACC0**, 0x801F95C0.. (globals: other files use the Joints):

    95C0 Vec3f *   95C4 Vec3f *   95C8 Joint (0x24, code_80139D70/80182090)
    95F0 Joint (0x24, same)        9618 Vec3f      9628 SeqList (0x64, six files)

The second Joint is on 8 directly behind the first's end at 0x801F95EC.
Under the divisibility rule it would sit at 0x801F95EC, the Vec3f at
0x801F9614 and the SeqList at 0x801F9624: three 4-byte holes, each to be
explained by an unreferenced variable.

**code_8012C5E0**, 0x801FA6A0..:

    A6A8 Vec3f  A6B4 Vec3f  A6C0 Vec3f  A6CC Vec3f  A6D8 Vec3f  A6E4 Vec3f  A6F0 f32[3]

Twelve-byte objects back to back, three of them at 4 mod 8. gas's ladder
would put each on 8 (measured: `.lcomm a,12` then `.lcomm b,12` puts b at
0x10). They are separate variables in the code (func_80189E78 is passed
`&D_801FA6B4, &D_801FA6A8`), and only this file uses them.

No rule on size alone fits both objects: the first needs a 12- or
0x24-byte object on 8, the second needs a 12-byte object on 4. The split by
kind fits both, and every other object measured so far:
- code_80133E60, code_80132940, code_8012C2B0, code_801326F0, and
  data-high's code_801B4010, code_801B6370, code_801BB710 are
  byte-identical under it;
- in code_8012C5E0 it also explains the four unreferenced bytes at
  0x801FA83C: they are the ladder's padding in front of the global Actor
  `D_801FA840` (0xE4 bytes, on 8), not a variable.

## What it lets the ROM say, and what not

- **`static` becomes recoverable in places.** A 4-mod-8 object of 8 bytes or
  more that is not a multiple of 8 must be static. In code_8012C5E0 that is
  `D_801FA6B4`, `D_801FA6CC` and `D_801FA6E4`. A global's position says
  nothing either way unless its size is ambiguous.
- A static cannot be declared `extern` in a header ahead of its definition.
  A file with statics in its `.bss` therefore defines its `.bss` above its
  `#include "variables.h"`, which is the header's second way out; the header
  still lists its globals.
- Not shown: why the original toolchain treated the two kinds differently.
  It is the behaviour of an assembler and linker nobody has; the rule is a
  description, like the rest of the emulation.
- An earlier version of this note and of the Makefile used the divisibility
  rule for both kinds (commit 9ed761b). That needed an unknown 4-byte
  variable at 0x801FA83C and would have needed three more in code_8012ACC0;
  it is superseded.

## Third object: code_8011C7F0 (2026-12-09, after the ruling)

`TextEntry *D_801F8414[2]` must be one 8-byte aggregate (cse needs it; see
the note at the definition). It sits at 4 mod 8, directly behind a Vec3f.
No 8-aligned rule allows that, so a static's alignment is capped at 4. Three
s32 arrays with sizes that are multiples of 8, and a 0x1C SfxSlot, are at
4 mod 8 the same way. All eight are used by that file alone and are
`static`. The 57-variable block fits the revised rule exactly, and every
other object that uses COMM_IN_ORDER is byte-identical under it.
