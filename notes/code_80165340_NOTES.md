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
| func_80175EC0 | 378 | C, 378/378 (with `fixup_asm` pass 0b; reads `sp30` unassigned on one path, as the ROM does) |
| func_80171924 | 1841 | C, 1841/1841 (the player's frame; 1840 words at the first build, three sites to fix) |
| func_8016536C | 2214 (+ 45-entry jump table, pool) | C, 2214/2214 ("may the player go to state N"; 2216 words at the first build; a failed condition is `break`, not `return 0`) |
| func_80167604 | 2709 (+ two jump tables, "Light", pool) | C, 2709/2709 (enters the state func_8016536C approved; 2709 words at the first build, 2680 aligned) |

## func_80175EC0 and `fixup_asm` pass 0b

cc1 puts an FP multiply in the annulled slot of a `beql` (0x801762E4); the
ROM has it in front of the branch with a nop in the slot.  Pass 0b of
`tools/fixup_asm.py` models that for INTEGER likely branches; the count
(`notes/code_80165340/scan_mul_likely_slot.py`: 0 of 1033 likely branches
with a multiply in the slot, 14 with a nop there and a multiply in front, 3
of them integer) and the caveat (not behaviour-preserving in general) are at
the rule and in the guide, "The multiply in a likely branch's slot".  The
eleven `bc1tl`/`bc1fl` sites are not covered;
`notes/fixup_asm-likely-fp-branch-pads.patch` is the unmeasured rest.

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
* `func_801AE2E8` is called with four arguments at 0x80174FC0 and 0x80175184
  (`addiu $a3,$a3,-0x3E8` at 0x80174FB4 and 0x80175178); its matched
  definition in code_801A8E30.c takes three. PROTOTYPE EXCEPTION in this
  file: declared `void func_801AE2E8();`. Measured byte-identical with that
  and with a four-parameter prototype; the unprototyped form is kept. Not yet
  entered in `notes/reconcile/EXCEPTIONS.md` (the header agent's file).

## Members the large functions prove (for `include/structs.h`, not added locally)

Kept here until the shared `Unk5AC` / `Unk164` land and can be edited under
the padding rule.

* `Unk5AC` +0x540 is `s16 unk540[3]`, and this file's `unk544` is its `[2]`:
  func_80171924 forms &+0x540 (`addiu $s0,$v1,0x522` off &+0x1E, 0x80172474)
  and walks three halfwords with a variable index (`sll 1` / `addu` / `lh` /
  `sh 0($a1)`, 0x80172480..0x80172498, bound `slti 3` at 0x801724C0), then
  reads +0x544 absolutely (0x801724CC). func_80176758 is byte-identical with
  `unk540[2]` (measured).
* DONE at the merge of main @ b207e9f (the shared `Unk5AC` had `unk28`,
  `unk4E4`, `unk510` and `unk540[3]` already; `unk4E8`, `unk4EC`, `unk514`,
  `unk52C`, `unk560` and `unk572` were named out of its padding in the merge
  commit itself, because func_80171924 does not compile without them).
  From func_80171924:
  `s16 unk28` (lh 0x80171B18, sh 0x8017218C; the count of frames falling),
  `Plane *unk4E4` (sw 0x3C off &unk4A8 at 0x80172C2C; lw 0x80172C50),
  `s32 unk4E8` (lw/addiu 1/sw 0x80172C60), `s32 unk4EC` (lw 0x80172C84),
  `s32 unk510` (lw 0x80172024) and `s32 unk514` (lw 0x80172034),
  `s32 unk52C` (lw 0x80172F68), `s32 unk560` (lw/sw 0($v1) 0x80171E54),
  `s16 unk572` (sh 0x80171DA8).  `unk540[3]` is in the local copy now too.
* From the same function, in private types: `ActCol.unk044` is `s32[4]`
  (`lw 0x44` off unkD8 + i*4, 0x801728C0); the platform's `ObjSpin.unk44` is a
  `Vec3f` (lwc1 0x48 at 0x8017280C: last frame's angles); `SfxSlot.unk12` is
  compared with 0xA0 (lh 0x12($s0), 0x80171C14).
* `ActShad.unk04` and this file's `Plane`: func_80171924 loads
  `PL.unkCC->unk04` (0x80172E60), stores it to the same local that
  func_801B33A0 fills with an ActCol plane pointer (sw 0x48($sp),
  0x80172E98), compares it with `PL.unkD8->unk000[i]` (0x80172EB0) and
  passes it to func_8017574C (0x80172F30).  So `struct ObjPlane` and `Plane`
  are one record; the file casts until the header ties them.
* `D_801EEC14` is `f32[]`: indexed by `Unk5AC.unk510` at 0x8017204C and
  0x8017206C.  `D_801EEBE8` (f32) is read at 0x801719A4.
* `Unk5AC` +0x558 points at a "Footprnt" record (this file's `Ptcl`, 0x90
  bytes: func_80176C70 allocates it by that name and size, 0x80176CA4, and
  stores it at 0x80176E00). func_80176E9C reads through it: `+0xC` as a
  platform (`lw 0xC($v1)` at 0x80176EF4, then that platform's actor position
  at +0xB4), and the floats at `+0x38` and `+0x3C` (0x80176F80/84). It is the
  record `src/code_801B4010.c` calls `Ptcl` and `src/code_80179810.c` /
  `src/code_801A6820.c` call `NodeI` (0x90 bytes, an object at +0xC, linked
  by func_801A69F8 into the registry at 0x8029F170): one type.
* `func_80173D28(Actor *, Plane *)`, `func_80177390(void *desc)`,
  `func_80175388(f32 *, f32)`, `func_801754C0(Actor *)`,
  `func_80173CE8(s16)`, `func_80173F6C(s16)`.
* `func_801A9054` returns the record it makes (`addu $s1,$v0` at
  0x80171E8C, then `+0x64` and `+0x3C` of it): `Unk8029020C *` here.
* `func_80147704` and `func_80148000` take four pointers to quaternions and
  a float third (`Quat *, Quat *, f32, Quat *`); `func_8014A040(Actor *,
  Quat *out, Plane *)`.
* `func_80147000`: every call in the landed functions passes an integer
  (`func_80147000(0x14)`, `(0x24)`, `(0x38)`, `(3)`, `(4)`); no float is
  converted, so they say nothing about signed against unsigned.

## func_8016536C

* `break` against `return 0`.  The two differ before jump2 merges them, and
  cse sees the difference: a `return 0` ends its block in a jump, so the test
  that follows starts a new extended block and reloads what the first test
  loaded; a `break` is a conditional jump out, the block falls through, and
  cse follows the branch around it (`-fcse-skip-blocks`).  Case 0 is the
  witness (state in $v1 across 0x80165408..0x8016542C).  The whole function
  with `return 0` for each failed condition is 2215 words with 2196 of 2214
  aligned; worth trying first on func_80167604 and on any switch of early
  outs.
* A branch to the shared `v0 = 0` at the function's end takes only a
  `li $v0` in its slot from the fall-through (the `li $v0, 1` of the
  `D_801EC740 == 1` test that follows, ahead of that global's `lui`): reorg
  knows nothing of what is live at that label except that $v0 is set there.
  It shows which conditions wrap their case (`if (x) { ... } break;`) and
  which are guards.
* `Unk5AC`: `s16 unk4B4` (0x80167138) and `s16 unk532` (0x80165A58;
  code_80139D70's `D_8029010A`) named out of padding; `unk15` retyped
  `u8` -> `s8` (lb at 0x80165D28; this file is its only user).  That retype is
  the one `structs.h` edit of this run that is not a member named out of
  padding.
* The platform (`Obj` here) has a flag word at +0x14 (`& 0x200`,
  0x801666BC and 0x8016693C), as `src/code_80179810.c` has it.
* `func_8015B524(Vec3f *, Plane **, Obj **, struct ActCol *)` is called with
  a NULL fourth argument twice; `func_8015C1D4` and `func_80157708` each
  take the probe actor `&D_8028FBD8.unk114`.  `D_80290210` and `D_80290270`
  are `Vec3f[8]` each, the save area for `D_801ED6EC` / `D_801ED68C` around
  `func_80157708`; `D_8028FBD0` saves `D_801ED8D4`.
* It reads `dir` unassigned on one path of case 25, as the ROM does
  (comment at the site).
* `func_80147000` is not called; the platform's +0x54 pointee is not read.

## func_80167604

* The scheduler moves an assignment of a constant to a callee-saved register
  freely within its block, ACROSS CALLS: it has no dependence on a call (the
  register survives it, the pool is not written).  In case 32 the count
  (`li $s5`) and the rate (`lwc1 $f20`) are assigned after the arm's two
  calls in the source and stand, in the ROM, in the first call's delay slot
  and between the argument moves of the second.  Where the statement stands
  in the source decides only the tie-break (original insn order), so a load
  of a constant that sits oddly among argument moves is a statement written
  later in the block than it looks.
* Case 30 is the other scheduler site: 120 orders of five statements, two of
  them byte-exact.  Trying the orders was quicker than reasoning about them.
* `Unk5AC.unk24` is an `s16` (0x80167CD0..0x80167D18), named out of padding.
  `ActStats.unk0A` has its instruction now (0x80168950).
* `Actor` +0x64 is a `Vec3f`: copied whole to unk58 at
  0x80167D5C..0x80167D74.  structs.h has `f32 unk64, unk68, unk6C`
  (src/code_8019A990.c uses them); this file casts at the one site until the
  header is retyped.
* `Unk8029020C` (private) has a `Prop` at +0xEC; func_8016A058's `unk0F8`
  was its position.
* `func_80133B9C` is called with the player actor (0x80167A64, 0x80167824);
  src/code_80197360.c declares its parameter `Unk300 *`.  Declared
  `void *` here.
* `func_80147000`: five calls, all with an integer argument.
* Things a reader may take for mistakes, all the ROM's: `unk23 = 0` stored
  twice in case 3; func_80176C3C called twice in one condition in case 17;
  D_8029020C read through before its NULL test in case 44; case 10's
  if / else with nothing in the if.

## The object is complete

All 35 functions are C; the one pragma left is `D_80107710.s`, the
`$Revision` pair and the pad word at the head of the run.  No `.s` outside
`asm/nonmatchings/code_80165340/` names a label inside the object's text
(checked over every file of a clean split, `.L`, `L` and `func_` spellings
against the 35 entry points).  Run 29's nineteen entries in
`linker_scripts/symbol_addrs.txt` were all dead once func_80167604 was C
(each named an assembly owner for a string, or cut a pooled double between
two assembly functions) and are removed; the build is byte-exact from a
clean split without them.

