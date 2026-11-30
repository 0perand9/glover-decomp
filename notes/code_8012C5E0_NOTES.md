# code_8012C5E0 -- state and findings

`src/code_8012C5E0.c`, vram `[0x8012C5E0, 0x801326F0)`, 13 functions,
`-O2 -G0`, assembled at `-O1`.

| function | insns | state |
|---|---|---|
| func_8012C5E0 | 787 | pragma |
| func_8012D22C | 106 | pragma |
| func_8012D3D4 | 41 | pragma |
| func_8012D478 | 1750 | pragma |
| func_8012EFD0 | 1410 | pragma |
| func_801305D8 | 18 | C |
| func_80130620 | 23 | C |
| func_8013067C | 44 | pragma |
| func_8013072C | 94 | pragma |
| func_801308A4 | 736 | pragma |
| func_80131424 | 817 | pragma |
| func_801320E8 | 344 | pragma |
| func_80132648 | 39 | pragma |

## Flags

The `Makefile` had no line for the object (default `-O2 -quiet`, no `-G0`).
It now has the two lines every other game object has. Checked with
func_801305D8 and func_80130620, the two functions with no rodata: byte-exact
through a linked `make verify`.

## Tools

`/tmp`-style loop used throughout: `notes/code_8010E0D0/cc.sh` on the `.c`
itself (cc1 ignores the pragmas) and `notes/code_8010E0D0/rcmp.py` for one
function, then `make verify`.
