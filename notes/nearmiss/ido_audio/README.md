# Near-misses in the IDO audio objects

Best attempts at the functions of `src/code_801BF800.c` still GLOBAL_ASM.
Each builds against that file's types (scored with IDO 7.1 -O2 -mips2, the
function compiled alone; relocated words compared on opcode/upper half).

| function | best | what differs |
|---|---|---|
| func_801C15B8 | LANDED 273/273 | Landed 2026-12-10 (feat/fn-801C15B8). The rotated temporaries were source order, read off ugen's `cc -S` output: ugen hands out $t registers from a queue in allocation order, so the ROM's numbering at the transpose says the base-pitch store was generated before the transpose product, and the FX-mix block's says the mix value was computed (into one variable, $a2) before the call's other arguments. The float test of the transpose stays: the ROM's `cvt.s.w`/`c.eq.s` require a float-typed condition, and the function carries it with the measurements at the site. The WIP file is kept for its history only |



