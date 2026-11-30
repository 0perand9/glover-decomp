# code_80165340 -- state and findings

Run 29's object, vram `[0x80165340, 0x801779BC)`, 35 functions: the player's
per-frame state machine (`func_8016A058`, landed earlier; its history is in
`notes/func_8016A058/`) and everything it calls on. The object owns its
`.rodata` run (ROM `0x8710..0x9570`).

## State

| function | insns | state |
|---|---|---|
| func_80173CE8 | 16 | C, 16/16 |
| func_8017797C | 16 | C, 16/16 |
| func_80177910 | 27 | C, 27/27 |
| func_80177888 | 34 | C, 34/34 |
| func_80175388 | 37 | C, 37/37 |
| func_801766C0 | 38 | C, 38/38 |
| func_8017541C | 41 | C, 41/41 |
| func_801754C0 | 40 | C, 40/40 |
| func_80173F6C | 59 | C, 59/59 |
| func_8017479C | 77 | C, 77/77 |
| func_80176AFC | 80 | C, 80/80 |
| func_8017723C | 85 | C, 85/85 |
| func_8017574C | 97 | C, 97/97 |
| func_80175560 | 123 | C, 123/123 |
| func_80177390 | 107 | C, 107/107 |
| func_801764A8 | 134 | C, 134/134 |
| func_80176C70 | 139 | C, 139/139 |
| func_80174B58 | 125 | C, 125/125 |
| func_80173D28 | 145 | C, 145/145 |
| func_801748D0 | 162 | C, 162/162 |
| func_8017753C | 211 | C, 211/211 |
| func_80174058 | 212 | C, 212/212 |
| func_80176E9C | 232 | C, 232/232 |
| func_80176758 | 233 | C, 233/233 |
| func_801743A8 | 253 | C, 253/253 |
| func_801758D0 | 380 | C, 380/380 |
| func_80174D4C | 399 | C, 399/399 |
| func_801735E8 | 448 | C, 448/448 |
| func_80175EC0 | 378 | **assembly**: the C is the ROM's through cc1; blocked on `tools/fixup_asm.py` (below) |

## func_80175EC0: blocked on the tool, not on the C

`notes/nearmiss/func_80175EC0_376of378_TOOL.c` has the body.  cc1 puts an FP
multiply in the annulled slot of a `beql` (0x801762E4); the ROM has it in
front of the branch with a nop in the slot.  The period assembler emptied
likely slots too -- the guide already lists eleven bc1tl/bc1fl sites in
functions still in assembly -- and pass 0 of `fixup_asm.py` skips likely
branches.  `notes/fixup_asm-likely-hoist.patch` is the proposed change (not
applied; measured in a scratch copy: the function is 378/378 with it, and no
`.raw.s` of the verified build comes out different under the flags it is
built with).  The same body also reads `sp30` unassigned on one path, as the
ROM does; that is for the owner's ruling when the tool lets it land.

## Tools

`sh notes/func_8016A058/objcheck.sh` builds this file's object through the
Makefile's rule and compares its text and rodata with the ROM; it is the
quickest whole-object check and it does see pool constants and jump tables.
For one function at a time, `notes/code_8010E0D0/cc.sh` on the source with
its pragma lines removed and `rcmp.py` on the result.

## What is `__inline` here

* `func_80173CE8`, non-static: at its own address and open-coded in
  `func_80173F6C` (0x14), `func_80174058` (0x3C) and `func_801743A8` (0x14).
  `func_801735E8`, which stands ahead of it in the file, calls it with a
  `jal`; cc1 warns "declared inline after
  being called", which is the same fact from the other side. Out of line the member is `la` +
  `0($a1)` twice; in the copy both references are absolute, which is what an
  inlined member reference looks like (the same thing `code_801779C0`'s notes
  record for `func_801779C0`).

## What the functions decided (reusable)

* **A constant kept in one register across a join** is an `if` with no else
  (cse skips the block), not a conditional expression (`func_80175388`).
* **`f32 f = K; f *= ratio;` against `f = ratio * K`**: the same instructions
  with the two FP registers exchanged; local-alloc ties the variable to
  whichever operand is the variable itself (`func_8017541C`).
* **An address used at two calls needs no local**; cse shares it. A local
  assigned ahead of the block's stores changes which scratch register the
  block's constants get (`func_80177888`).
* **`if (x == K) continue;` against wrapping the body in `if (x != K)`**: the
  first branch of the loop is `bc1tl` with the loop's first increment in its
  slot only for the `continue` (`func_80173D28`, 144 words for 145 otherwise).
* **A switch's dispatch shows cases with no code.** `beq 1` / `slti 2` /
  `beql 0` is cc1's tree for three case values; with two it is `beql 0` /
  `bne 1`. So an empty `case N: break;` at 2 or above is in the source
  (`func_801743A8`, 249 words for 253 without).
* **`(A && B && ABS(e1) <= K1) || ABS(e2) <= K2` with one call behind it**:
  fold distributes each comparison over ABS's conditional; where the two arms
  then end identically cross-jumping merges them again (`bc1fl` to the next
  instruction, `neg.s` in the slot), where layout inverts one branch they
  stay two (`func_80176E9C`). Do not read the merged form as a variable.
* **Operand order of a float comparison is the order of the loads**:
  `y > D` against `D < y` (`func_8017574C`, `func_80176E9C`).
* **A loop index where the arm is `i == 1`**: `D.arr[i]->m` in that arm is
  `0x4($base)` off the array's hoisted address; a literal `[1]` is absolute
  from the second reference on (`func_80177390`).
* **`--p->m` inside a test** compares the decremented register; the decrement
  as a statement and the test after it read the member back
  (`func_801735E8`). The other way round for a global array element:
  `func_8017479C` needs the statement and the test apart.
* **A value assigned from a member inside the test of that member**
  (`if (D.m != NULL) { o = D.m;`) is tested in `$v0` and copied in the
  branch's slot; assigned ahead of the test it is loaded into its own
  register (`func_801735E8`).
* **`x = a; x.y = f(...); x.z = K;` with a call in the middle**: the store
  before the call goes to its slot and a constant used as an argument and
  stored after the call is one call-saved register (`func_80174D4C`).
* **Where the order of independent stores is open, enumerate**:
  `func_80176C70`, 120 orders, four byte-identical.
* **An if/else with the whole statement in each arm, against a conditional
  factor inside one statement**: after jump2 merges the tails they are the
  same instructions, but the merged form is two blocks at sched time, which
  keeps the statement's own computation ahead of what follows it
  (`func_80175EC0`, 376 against 368 of 378).

## Types and objects this file now states (for the shared headers)

* `Unk5AC` (`D_8028FBD8`): five actor records at 0xE4 spacing from +0x30
  (`unk030`, `unk114`, `unk1F8`, `unk2DC`, `unk3C0`), ending at +0x4A4.
  Members named this round: `unk1C` (s16), `unk4B8` (`Obj *`, the catapult),
  `unk4C0` (Vec3f) / `unk4CC` (`Obj *`), `unk502`, `unk544`, `unk554`,
  `unk570` (s16), `unk518` (`Pcl *`), `unk548` (Vec3f), `unk558` (`Ptcl *`).
* `Pcl` (func_801B66D4's result) is `{ Actor; u8[4]; Prop sprite; }`, 0x120.
* `Obj` (the platform) and the old `Sub` were one record; it carries an
  `Actor` at +0x80, `ObjSpin *` at +0x2C, `ObjGear *` at +0x34, `ObjPath *`
  at +0x38 and `ObjCat *` (a catapult's arm) at +0x50. `ActCol.unk178` is an
  array of four `Obj *`.
* `Plane`: `Vec3f unk10[3]` (corners) and `f32 unk58[3]` (per-edge, -1 for an
  edge not tested). It is probably `struct ObjPlane` (0x78 bytes, the kind
  byte at +0x74 in both); nothing in this file ties a contact plane to an
  actor's `unkE0`, so it stays a private type.
* `Mdl` (what `ActSkel.unk0C` points to): three key tracks, counts at
  +0xE/+0x10/+0x12 and pointers at +0x1C/+0x20/+0x24; `u16 unk32`; a
  `Hit *` at +0x3C.
* `Hit.unk22` (u16), `ActCol.unk010` (Vec3f), `ActCol.unk054` (u8),
  `Ptcl.unk14` (Vec3f) and `unk3C` (f32), `Rec.unk248` (s16).
* `void *D_8028FBB8[2]`, `ActBeh D_801EEB10` and `D_801EE4D0`,
  `Quat D_801EEBD8`, `s32 D_8028F1FC[]`, `SurfType D_801ED74C[]`.

## Prototypes this object's code pins

* `func_80174058(s16)`: sll/sra at 0x80174188 (`s32` in code_801B7B40.c).
* `func_801743A8(s32, s16)` (`s32, s32` in code_801A8E30.c, code_801B7B40.c).
* `func_801A6844` returns a value (`beqz $v0` at 0x80176D38; `void` in
  code_801B4010.c).
* `func_801AE2E8` is called with four arguments at 0x80174FC0 and 0x80175184;
  its matched definition in code_801A8E30.c takes three.
* `func_80173D28(Actor *, Plane *)`, `func_80177390(void *desc)`,
  `func_80175388(f32 *, f32)`, `func_801754C0(Actor *)`,
  `func_80173CE8(s16)`, `func_80173F6C(s16)`.
* `func_80147000`: every call in the landed functions passes an integer
  (`func_80147000(0x14)`, `(0x24)`, `(0x38)`, `(3)`, `(4)`); no float is
  converted, so they say nothing about signed against unsigned.
