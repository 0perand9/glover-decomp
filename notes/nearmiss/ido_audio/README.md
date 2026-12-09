# Near-misses in the IDO audio objects

Best attempts at the functions of `src/code_801BF800.c` still GLOBAL_ASM.
Each builds against that file's types (scored with IDO 7.1 -O2 -mips2, the
function compiled alone; relocated words compared on opcode/upper half).

| function | best | what differs |
|---|---|---|
| func_801C0B00 | 26/28 | `move $v0,$zero` (counter) and `lw $v1,%lo(D_802AB040)` swapped in the loop preheader |
| func_801C0C70 | 23/25 | same two instructions; 96 declaration/initialisation orders, `for`/`while`/index forms, if/else layouts tried |
| func_801C0CD4 | 25/27 | same |
| func_801C1C1C | 4/75 | the f32 argument (in $a2) is moved to $f14 in the ROM, $f12 here; everything after follows from the register choice. The C reads right (portamento, then pitch = 2^(semitones/12) through func_801C2314, clamped to 2.0) |
| func_801C249C | 23/115 | the bank-relocation loop; the ROM keeps two copies of the bank pointer ($a3, $t3: one for the loop bound) and a 0x30 frame; `b` and `tune` here get part of the way |
| func_801C2A84 | 0/40 (41 words) | IDO's 4x unrolled loop; same shape, but the base argument is moved out of $a1 here |
| func_801C15B8 | 85/273 (WIP) | the track step; the structure is right (handler loop, note/velocity/duration, instrument remap, voice start, FX mix); the frame is 8 bytes short and several branches still to settle |

func_801C0300 (the initialiser, 0x36C bytes) was not attempted.

func_801C3758 (`src/code_801C3710.c`) is byte-exact but held for a ruling:
`../func_801C3758_192of192_PENDING_RULING.c`.
