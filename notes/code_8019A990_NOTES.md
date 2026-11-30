# code_8019A990 -- state and findings

`src/code_8019A990.c` is run 43's object, vram `[0x8019A990, 0x801A6820)`,
36 functions: per-kind enemy routines (each takes the 0x300-byte enemy record)
and the effects they spawn. It owns its `.rodata` run (ROM `0xB830..0xC0E0`).

The per-function reasoning is in the comment above each function; this file
is the parts another object can reuse, and the state of what is not landed.

## Rodata

Run 43 was two verbatim blobs with a 32-byte island (func_801A6170's jump
table) between them, and the 17 functions that were C read their constants
through 86 `extern f32 D_8010xxxx` (three of them `const` to get a hoist).
It is one `.rodata` subsegment now and every constant is a literal. Nothing in
any of the 17 functions had to change besides the spelling of the constants:
cse shares a literal used twice (`func_8019A990`'s 1.2f, one `lwc1` into
`$f20` and an `mfc1 $a2` per call), so the `const` externs were not needed.

The run is assembler-pooled, first use first, no alignment; three cc1 jump
tables (0x8010AE50, 0x8010AFF8, 0x8010B080) each 8-aligned by cc1's `.align 3`
and three strings (`bomb.ndo`, `panel.ndo`, `HubChick%d`) plus `Footprnt`.

* Two function-to-function boundaries fall at 4 mod 8 and were cut in
  `linker_scripts/symbol_addrs.txt` (0x8010A8A4, 0x8010A9EC).
* `func_801A02A0`'s `"Footprnt"` (12 bytes with padding) and the 0.5 behind
  it at 4 mod 8 came out of splat as two standalone units; typed and given an
  owner they migrate.
* 0x8010B0DC is `0002178A`, debris between the object's last literal and the
  next object's `$Revision:` pair. It and the pair are the two data pragmas.
* The three `hardcoded_syms.txt` names for 4-mod-8 doubles (0x8010A924,
  0x8010A93C, 0x8010AC2C) are gone.

`func_801A41B4` (174/174) was byte-exact and blocked on exactly this: its
four float -> `u16` conversions pool 2147483648.0f four times, and a
conversion constant has no symbol an extern could name.
