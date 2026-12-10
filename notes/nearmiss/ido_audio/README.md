# Near-misses in the IDO audio objects

Best attempts at the functions of `src/code_801BF800.c` still GLOBAL_ASM.
Each builds against that file's types (scored with IDO 7.1 -O2 -mips2, the
function compiled alone; relocated words compared on opcode/upper half).

| function | best | what differs |
|---|---|---|
| func_801C15B8 | 230/273 | the track step; everything to 0x238 is exact. From the transpose computation on, the same instructions with ugen's temporaries rotated (t4/t1 in the ROM where this builds t9/t6): ugen numbers temporaries round-robin, so the ROM spent a different number of them somewhere above with identical final code. The transpose test is a float compare against 0.0 in the ROM, which the WIP writes as `(f32)(x & 0x80) ? ...` (or, the same bytes, `(x & 0x80) != 0.0f ? ...`); an integer test costs six words (171/273, 267 words) and an if/else four more (151/273). Needs the owner's eye even if the rest is found |



