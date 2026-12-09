# Near-misses in the IDO audio objects

Best attempts at the functions of `src/code_801BF800.c` still GLOBAL_ASM.
Each builds against that file's types (scored with IDO 7.1 -O2 -mips2, the
function compiled alone; relocated words compared on opcode/upper half).

| function | best | what differs |
|---|---|---|
| func_801C1C1C | 52/75 | Structure now right: the portamento store is common to both arms (the ROM's `bnezl` carries it in its delay slot) and one variable serves pitch and ratio. What remains is register choice: the f32 argument arrives in $a2 (the callers' prototype is (SeqTrack *, s32, f32)) and IDO homes it in $f14 in the ROM, $f12 here, with t->unk04C in $f12 in the ROM. Measured on small files: IDO picks $f14 for such an argument unless a double-precision operation sits under a branch later in the function (the `pitch * (1.0 / 12)`); every spelling of the ROM's computation tried keeps $f12 |
| func_801C249C | 28/115 | the bank-relocation loop. The frame (0x30) and the second copy of the bank pointer the ROM keeps for the loop bound ($t3, a local `b`) are right; the two signed-byte conversions are not: the ROM converts to float in each arm of the test (`cvt.s.w` twice, through a copy of the byte), neither an if/else on an f32 nor a ternary reproduces it |
| func_801C2A84 | 0/40 (41 words) | IDO's 4x unrolled loop; same instructions, but uopt moves the base argument out of $a1 (`move $a3,$a1`) and every register after is permuted. Unchanged across 25 element/base type pairs, `+=` and explicit forms, `i < n`/`i != n`/do-while/continue forms, a value temporary, and one-line layouts |
| func_801C15B8 | 230/273 | the track step; everything to 0x238 is exact. From the transpose computation on, the same instructions with ugen's temporaries rotated (t4/t1 in the ROM where this builds t9/t6): ugen numbers temporaries round-robin, so the ROM spent a different number of them somewhere above with identical final code. The transpose test is a float compare against 0.0 in the ROM (`(f32)(x & 0x80) ? ...`), which is what the WIP writes |

func_801C3758 (`src/code_801C3710.c`) is byte-exact but held for a ruling:
`../func_801C3758_192of192_PENDING_RULING.c`.
