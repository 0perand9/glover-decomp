# code_80147000: the object's .data

`.data` vram 0x801ED3C0..0x801ED3F4 (ROM 0xEE3C0..0xEE3F4), in the ROM's
order. Below it code_80145680's .data ends exactly at 0x801ED3C0; above it
lie the word 0xFFFFFFFF at 0x801ED3F4 and the debris "DD@Z..?do" at
0x801ED3F8, both left in `main_data_r20e`. No text object lies between
code_80145680 and this one (its file comment's boundary proof).

- **`D_801ED3F0`**, the random-number state (u32 0x6151F): func_80147000
  steps it, func_8014707C resets it to the same constant.
- **`D_801ED3E0`**, a `Quat` (+Y, angle 0): func_8014A040 sets its angle;
  four other files read it.
- **`D_801ED3C4`** (zero `Vec3f`, seventeen files) and **`D_801ED3D0`**
  (identity `Quat`, twelve files): this object does not use them.
- **UNKNOWN** `D_801ED3C0`, a word nothing references (0x1E6D3457).

OWNERSHIP OF 0x801ED3C0..0x801ED3E0 IS BY POSITION AND SUBJECT, not
evidence. No fill or debris separates it from code_80145680 below or from
`D_801ED3E0` above, so the stretch 0x801ED3C0..0x801ED3F8 reads as one
object, and the constants are the maths layer's (Vec3f and Quat are its
types). It could equally be code_80145680's tail or a text-less object;
nothing in the ROM decides it.

-G 0 for gas (Makefile); cc1 already had -G0. Verified from a clean split;
no pins.

Shift test (`SHIFT_DATA0=801ED3C0 SHIFT_DATA_END=801ED3F4`,
notes/stitchfree/shift_result_80147000.txt): every symbol moved +16, 196 of
196 references followed, no raw word holds an address of the block.
