# code_8011C7F0 -- state and findings

`src/code_8011C7F0.c` is run 9's object, vram `[0x8011C7F0, 0x8012ACC0)`,
48 functions, `-O2 -G0`, assembled at `-O1`: the front end and the game's
state machine (title menu, level select, language select, summary screens,
level start and teardown, the per-frame game-state handlers).

## State

| function | insns | state |
|---|---|---|
| func_8012860C | 458 | C, 458/458 (the language select screen) |
| func_8011D88C | 437 | C, 437/437 (loads a level) |
| func_801246AC | 544 | C, 544/544 (a level exit's per-frame check) |
| func_8011CD50 | 719 | C, 719/719 (frees a level) |
| func_8011FF40 | 724 | C, 724/724 (starts a level) |
| func_80128F74 | 738 | C, 738/738 (the ending) |
| func_80129AFC | 783 | C, 783/783 (the hub's cutscene) |
| func_80125794 | 810 | C, 810/810 (the hub's per-frame update) |
| func_80121FF4 | 861 | C, 861/861 (the end-of-world screen); has an unused 8-byte local the frame requires, see below |
| func_8011EAB8 | 975 | C, 975/975 (the time-trial screen) |
| func_80123514 | 1126 | C, 1126/1126 (the per-frame step of a level being played); landed on `Unk801E7530.unk11` as `s8` (fed2344) and `fixup_asm.py`'s SYMBASE taking a signed offset (f36a243), both owner-approved |
| func_80120D18 | 1197 | C, 1197/1197 (the end-of-level screen) |
| func_8012643C | 1784 | C, 1784/1784 (the two volumes and the pause menu) |

(The driver's counts include each function's rodata words; the counts here
are instructions to the function's `jr $ra` slot.)

## Tools

`notes/code_801779C0/score.sh <copy of the TU> func...` is the scorer used
throughout (whole TU, pragmas stripped, with the `[rcmp]` line resolving
relocations). Only a linked `make verify` is taken as proof.

## Rodata

Run 9 is ROM `0x1DC0..0x2890` (vram `0x80100DC0..0x80101890`), claimed whole
as `[0x1DC0, .rodata, code_8011C7F0]`. Each function still in assembly carries
its own strings, jump table and pooled floats in its migrated `.s`; strings
two functions name are pinned to the first by `function_owner:` in
`symbol_addrs.txt`. A function that becomes C while the owner of a string it
shares is still assembly names that string as an extern (`D_8010127C`,
"Backdrop", owned by func_80120D18).

The run's last literal is func_80129AFC's 8.0f at 0x80101888; the word behind
it (0x8010188C, zero) is padding up to the next object's pool. It rode in
that function's `.s` under `D_80101888`; with the function in C,
`FIXUPFLAGS := --pad-rodata16` in the `Makefile` makes the section's own
trailing `.align` emit it (the first verify without it moved the image by
four bytes, 689 differing ranges). Verified from a clean split.

A string two functions name, when the FIRST becomes C before the second:
"%d:%02d" (0x801010F0) is func_8011EAB8's and func_80120D18's. cc1 emits it
with func_8011EAB8; func_80120D18's `.s` then names a symbol nothing defines
(the link fails with `undefined reference to D_801010F0`), so
`linker_scripts/hardcoded_syms.txt` gave the name its address, as it
already did for `D_801010C0`. func_80120D18 is C now and the line is gone (and with func_8012643C C the
`D_801010C0` line is gone too);
"Backdrop", "titleboxb.ndo" and "titleboxbf.ndo" (func_80120D18's, named as
externs by the three later functions that landed first) are literals
everywhere. The
`function_owner:` lines in `symbol_addrs.txt` for functions that are C now
are left in place: they do nothing once the owner has no `.s`.

## Objects, and where this file changed its view

* **`Pad190` is based at 0x801FAA90**, as `src/code_80133E60.c` fills it in.
  This file used to declare `Pad190 D_801FAA92[]` with the stick's y at +0;
  func_8012860C reads the stick's x (`lh` of `D_801FAA90 + 400x`,
  0x8012892C). `stick` is `stickY`, `unk34..unk37` are `unk036[0..3]`. Every
  function matched under the old spelling is byte-identical.
  `src/code_8010E0D0.c` still has the old one.
* **The per-world records start at 0x801E7390** (`World`, 0x18 bytes: object
  bank, texture bank, first and last level). func_8011D88C reads `lb` at
  `0x801E7390 + w * 0x18` and `0x801E7391 + w * 0x18`. The old `Band
  D_801E7392[]` was the same records based at the low bound; func_8012ABFC is
  byte-identical respelled.
* **`Level.unk28`** (s32, an object bank id) is named out of the name's
  ceiling: `lw` of `D_801E6910 + i * 0x38 + 0x28` at 0x8011DE10.
* **Seven globals this file declared as symbols of their own are members**
  of `Camera D_8028F9C8` (`unk004`, `unk100`, `unk12C`, `unk15C`; were
  `D_8028F9CC`, `D_8028FAC8`, `D_8028FAF4`, `D_8028FB24`), of `Unk5AC
  D_8028FBD8` (`unk20`, `unk574`; were `D_8028FBF8`, `D_8029014C`), of
  `Unk164 D_8029F468` (`unk124`; was `D_8029F58C`) and of `D_80290188[]`
  (`[22]`; was `D_802901E0`). All matched functions are byte-identical
  respelled except func_8011FB8C, whose last statements had been ordered to
  suit the scalar spelling. With the members, 120 orders of its last five
  statements were built and two give the ROM: `[3] = 3; [22] = 15;
  [0] = ...unk0C;` followed by the camera's `unk100` and `unk15C` in either
  order. The ROM does not pick between the two. The source has `unk100`
  first, then `unk15C`, because func_8011F9F4, forty lines above and setting
  the same members to the same values, is byte-exact only that way round
  (its two stores come out 0x8028FAC8 then 0x8028FB24 with nothing between
  them to reorder).
  `src/code_8010E0D0.c` and `src/code_80139D70.c` still declare
  `D_8028FAF4` / `D_8028F9CC` / `D_8028FAC8` on their own.
* **`Plat` carries the shared `Actor` at +0x80** (as `src/code_80179810.c`'s
  `Obj`); `unk18` is the exit kind, `unk38` a record with an s16 at +0x50.
* **`Unk801E7530.unk58`** (`void *`, structs.h, commit `4b7003e`): the exit
  object func_801246AC last triggered.
* **`ActCol.unk178`** is a `Plat *` here (compared with the object at
  0x80124984), one of the four `Obj *` `src/code_80179810.c` has there.
* **`Unk300` is `{ Actor actor; NmeAi ai; SfxSlot sfx[2]; }`** here too:
  func_8011CD50 forms `&D_802996E8[0].ai` (0x802997CC) and reaches the slots
  as that + 0x1E4. `NmeAi` names the three pointer arrays at +0x4C, +0xC4,
  +0xEC (`src/code_80197360.c`'s `normal[30]`, `conditional[10]`,
  `attack[30]`).
* **`Unk5AC`**: `unk1C` (s16; `la` + `sh 0($s0)` at 0x8011CD60, and the
  address of `unk574` derived from it as + 0x558), `unk030` / `unk114` (the
  two actors, handed to func_801627AC), `unk546` (s16). **`Unk164.unk161`**
  (u8, 0x8029F5C9).
* **func_8011CD50's lists.** Sentinels it walks and what it shows of each
  node (private types in the `.c`, named there with the owning file's type):
  0x802994B0 (linked at +4; two inner lists headed at +0x08 and +0x20 of
  each node, whose nodes own an allocation at +0x0C and +0x24), 0x802993A0
  (linked at +4, one inner list at +8), 0x80299210 (linked at +0x34),
  0x802903C0 (an `SfxSlot` at +8), 0x801F9628 (a count at +0xC and that many
  allocations from +0x10; `src/code_8011AB30.c` declares `Cut *D_801F9628`),
  and eight walked by the link at +0 only (0x8029F170, 0x802AA9E0,
  0x802AA918, 0x8029948C, 0x80299290, 0x80299250 with its count at +0x3C,
  0x802991A8, 0x802892D8).

* **`D_801E76B0`** points to 0x24-byte records opening with two `Vec3f`
  (`Joint` here); func_8011CD50 frees it, func_80128F74 reads records 0..8.
* **What func_801B66D4 returns** is one of the 0x120-byte records at
  0x802A2000 (`Rec120` here: an `Actor`, then `f32` at +0xF8, `s16` at
  +0x100/+0x102, bytes at +0x105..+0x108 and +0x112/+0x113, `u16` at
  +0x114/+0x116; func_80128F74 writes all of them through the result).
* **`NodeM`** gains `Vec3f unk60` and the bytes at +0x109..+0x10B;
  **`ObjA.unk10`** is an `f32`.

* **0x802991A0 and 0x802991A8 are one object** (`Lights` here: the two
  ambient colours, then the head of the list of scrolling textures at +8).
  func_80129AFC loads the list's first node as `lw $a0,0x8($v1)` with
  `$v1 = &D_802991A0` (0x8012A1A0); with 0x802991A8 as a symbol of its own
  the function is 745/783. func_8011CD50 is byte-identical either way.
  `src/code_80188F90.c`, `src/code_8010E0D0.c`, `src/code_80180A80.c` and
  `src/code_801B4010.c` declare the two separately.
* **`NodeM`** also has `s16` at +0x118, +0x11A, +0x150, +0x152 and bytes at
  +0x162, +0x163 (func_80129AFC). **`ObjC.unk48`** is an `Asset *` (its
  `unk0E` is decremented at 0x80129DB8).

* **`Unk801E7530.unk55`** (`u8`, structs.h, commit `f1c9bee`):
  func_80125794's step counter.
* **func_801B39DC's third parameter is `f32`**: the callee opens with
  `mtc1 $a2,$f14` (0x801B3A28) and func_80125794 passes 1.0f
  (`lui $a2,0x3F80` at 0x80125810). `src/code_801AE510.c` declares
  `(s8, s8, s32)` and passes 0.
* **More members named in this file's private copies:** `Plat.unk1C` (f32),
  `Orbit98.unk3C` (f32), `ActCol.unk00` (s32), `.unk74` (f32), `.unk188`
  (u8), `Unk5AC.unk23` (u8), `Unk164.unk16` (s16).

* **func_80133998's fifth parameter is `f32`** (func_80121FF4 passes 0.8f,
  `swc1 $f0,0x10($sp)` at 0x80122394); this file had it `s32` with every
  call passing 0. Three other files already declare it `f32`.
* **`World.unk08`** is the world's bitmap name (`char[0x10]`, handed to
  func_80139CA0 at 0x80122238).
* **On main @ f976670's headers** (second header round): the shared
  `Pad190`, `Camera` and vector macros replace this file's copies;
  `Actor.unk78` is a `Vec3f` (`unk78[1]` in the comments written before the
  merge is `.y`).

## func_80121FF4's unused local (landed under the brief's ruling on locals
## the frame requires)

The frame is 0xB8; 0x30..0x6F (0x40 bytes) are never touched. cc1 itself
accounts for 0x38: seven pseudos get no register and a slot each that
reload never uses. They can be read off the dumps (`.greg`: the seven
"regs to allocate" with no disposition; `.lreg`: each "ST_REGS or none"
and referenced only by a `(use (reg N))`). combine leaves such a `use` at a
label when a combination drops a register whose death note it cannot place
(combine.c, distribute_notes, the REG_DEAD case). The seven here: the
three loop entry tests that become `blez` (`(lt i n)` with `i` known zero),
the `D_801EAC38 + lang * 4` address whose `la` stays behind its folded
first use (0x80122864 / 0x80122874), and the three bounce counters' sign
extensions. Each is visible in the ROM's code, and the ROM has no eighth
site of any of the three kinds. `u8 sp30[8]` supplies the last 8 bytes.
What was built without it, all still 0xB0: the name's width in a local of
its own (s16, s32, f32) and in `k`; the unsigned result as s16, u16, s32;
the bank as a conditional expression; `i = 0` in three places.

* **0x801EAE70 and 0x801EAE94 are one array** of message pointers, three
  languages each (`D_801EAE70[lang]`, `[lang + 9]`); as two symbols
  func_8011EAB8 is two words short. **0x801EAEAC is an array of its own**
  (`char *[][3]`, the world names): as `D_801EAE70[5 + w][lang]` its address
  is cse-related to the others and hoisted out of the loop (954/975).
* **After the merge of main @ ce81da2**: `ActorList.head` is `.sentinel`.
  `make objcheck` there reports four objects differing from the saved
  baseline (this one, and `code_8012C5E0`, `code_80165340`, `code_8019A990`,
  which landed functions on `main` after the baseline was saved); verify is
  byte-for-byte from a clean split.

## Members proved but NOT added to the local copies (for the header round)

Per the driver's instruction of the third header round: none yet beyond what
the reduced private copies of `Unk5AC` and `Unk164` already name
(`Unk5AC.unk1C` s16 `sh 0($s0)` 0x8011CD8C; `.unk23` u8 `sb` 0x80125C84;
`.unk546` s16 `lh` 0x8011CEC4; `.unk030` / `.unk114` actors, `addiu` +0xE4
at 0x8011D6FC; `Unk164.unk16` s16 `sh` 0x80125C8C; `.unk161` u8 `sb`
0x8011CE80; `.unk160` s8 `sb` 0x80124A00; `.unk124` SfxSlot[2]
0x8011CDC0).

* **`World.unk02[5]`** (s8): the world's level indices. `lo` / `hi` were
  `[0]` / `[2]`; func_80123514 reads `[unk11 - 16]` and `[4]`. The data at
  0x801E73A8 agrees (0C 03, then 0A 0B 0C 0D 0E).
* **`D_80290198` is `D_80290188[4]`**: func_80123514 increments it through
  one register (`la $v1` + `lw`/`sw 0($v1)` at 0x80123934). The three
  matched uses are byte-identical respelled.
* **`Unk801E7530.unk11` is read with `lb`** (0x80123588, 0x801237F4,
  0x80123B48, 0x801244C8) and switched on sign-extended: `s8`, where
  structs.h has `u8` (named by this file from two stores). NOT changed on
  this branch (a retype is not the padding rule); it is one of the two
  things func_80123514 waits for.

## What is `__inline` here

Non-static, so both copies exist. In all three the open-coded copy is
byte-identical when written out instead, so the ROM shows the out-of-line
body and the copies but does not decide between a call and a copy; the calls
are what the source has now.

* func_8011C870, open-coded in func_8011FF40 (0x801201BC).
* func_8011FD64, open-coded in func_8011FF40 (0x8012022C).
* func_8011FD80 (the 22-call init run), open-coded in func_8011FF40
  (0x80120090) and func_801282BC; func_8011CD50 and func_8011DF60, above its
  definition, call it with a `jal`.
One line each, for the reader who asks whether the ROM forces it (it does
not, in any of the three):

| function | open-coded in | forced by the ROM? |
|---|---|---|
| func_8011C870 | func_8011FF40 | no: written out there, byte-identical. CHOICE |
| func_8011FD64 | func_8011FF40 | no: written out there, byte-identical. CHOICE |
| func_8011FD80 | func_8011FF40, func_801282BC | no: written out in both, byte-identical. CHOICE |

* `drainSceneList` (static; no out-of-line copy) was there before: it is
  what func_8011CAF8, func_801282BC and now func_8011CD50 need for the
  D_8028F350 loop's four-word head and its own stack slot.

## Codegen facts measured here

* **A pointer local to an array element inside a loop is itself reduced**
  (func_8011CD50): `ai = &D[i].ai; ... &ai->arr[j]` makes `ai` the giv and
  saves a register against `&D[i].ai.arr[j]` written out, where the outer
  giv is copied into an inner-loop register (`addu $s5,$s7,$zero`). With ten
  values live across calls that one register decides whether the parameter is
  spilled.
* **Address-taken scalars get their slots in the order their `&` is first
  written**, not first use: func_8011CD50's outer list node is assigned
  before its two inner ones and sits above both.
* **A scalar global store floats past a varying load; a member's does not**
  (func_8011FB8C, when four camera and `Unk5AC` members stopped being
  scalars): the statement order that matched under the scalar spelling was
  an artefact of it.
* **`D = (a || b || c);` is not `if (a || b || c) D = 1; else D = 0;`**
  (func_8011FF40): the first zeroes a register ahead of the tests and stores
  once; the second stores in both arms and is three words longer.
* **The vector macros are required in func_80125794** and neutral in
  func_80128F74 and func_80129AFC. The site that needs them is the ball's
  velocity, `VSUB(&D_8029F978.unk58, &sp28, &D_8029F978.unk34)` followed by
  `VEC_LEN` and `VSCALE` on the same address: x through `0($s2)`, y and z
  absolute, the position's x at `-0x24($s2)`. Members written directly: 797
  words for 810.
* **`r = MIN(MAX(r, 0), 255)` on an s16** (func_80125794): the branchless
  `x & (~x >> 31)`, then a compare and a copy through a scratch register,
  which takes the argument register the value is later passed in. Two `if`
  statements write the variable in place instead (770/810 LCS).
* **Where fold puts a constant in a three-term sum** (func_80129AFC):
  `(A * 3 - K + f()) / 2` keeps `f() - K` and `A * 3` apart as the ROM has
  them; with the call first or the constant last the constant moves onto
  `A * 3`.
* **A value in an argument register with no call to explain it was held in
  a variable that lives there elsewhere** (func_80121FF4): the name's width
  is in `$a0` because it was assigned to the copy loop's counter, which is
  in `$a0` in that loop.
* **Where cc1's untouched frame bytes come from**: unallocated pseudos that
  combine leaves in a `(use)` at a label (see the section on func_80121FF4's
  local). They can be counted from the `-da` dumps, which is what separates
  them from a declared local.
* **The anchor names the first statement** (func_80123514's switch arms):
  within one extended block cse1 expresses every member address of an
  object as an offset from the FIRST such address it meets; cse2 folds the
  others back to constants; the anchor itself stays a register if it has two
  uses. So when a run of member stores and loads is all symbolic, the first
  statement touched a member used once in the block, and when one member is
  reached as `0($reg)` twice, that member was touched first. Seven arms were
  ordered from this alone (1073 -> 1126).
* **`m = c ? K : x` against if/else on a member**: the conditional
  expression forms the member's address ahead of the test and stores in both
  arms; if/else stores are merged behind the join by cross-jumping, with the
  constant in the branch's delay slot.
* **A tool gap: `sym-N($reg)`.** `tools/fixup_asm.py`'s SYMBASE rule only
  recognises a positive offset, so `lbu $3,D_801E7390-14($2)` is left to GNU
  as, which uses the destination as scratch where the ROM (0x80123B68) has
  `$at`. One-character patch in the near-miss file; it changes no `.fixed.s`
  in the tree as it stands.
* **A loop's length decides whether an array's address is hoisted, and
  that decides whether a pointer into it is strength-reduced**
  (func_80120D18). `s = &arr[i]` is `(i << 5) + reg` with `reg` loaded from
  the symbol inside the loop; it is a giv only if loop.c moves that load
  out, and for a life-1 movable in a call-free loop the test is
  `2 * (1 + n_non_fixed_regs) >= insn_count`. At 124 insns it failed and
  the pointer was recomputed every pass; at 121 it passed and the ROM's
  walking pointer fell out. If a pointer the ROM walks is recomputed in
  your build, look at the `.loop` dump's first line for the loop and get
  the rest of the body right first.
* **A pointer whose value cse knows gives absolute accesses that never
  share a register** (func_80120D18): `s = &D_801F90D0[6];` then
  `s->unk18` three times is three `%lo` accesses, where
  `D_801F90D0[6].unk18` twice in one block is `la` + `0($reg)`. It carries
  across the labels of straight-line conditionals (-fcse-skip-blocks).
* **`x--; if (x == 0)` against `if (--x == 0)` decides jump threading**:
  thread_jumps runs before cse and pairs two branches only if the insns in
  front of each are the same. The two-statement form re-reads the member
  as a later `if (x == 0)` does, so the later test is threaded away; the
  pre-decrement form tests the register and the later test stays.
* **`A = B = d = cond-expr`**: the chain evaluates both lvalues' pointers
  first, then the conditional into the variable, then stores once each.
  Without the variable in the chain the conditional is stored into B in
  every arm and read back for A.
* **Four u8 that are not a struct** (func_8012643C): D_801E7664..7 are read
  and written in the same block several times (`x -= 0x2A`, `if (x == 1) x
  = 2`) and every access has its own `%hi/%lo`. A member of a struct or an
  element of an array read and written in one block is reached through a
  register holding its address. splat names only the first, so the other
  three are in `linker_scripts/hardcoded_syms.txt`. Same for D_801F21A1
  against `D_801F2198[9]`.
* **Which member's address is the register tells the statement order**
  (func_8012643C's panels): of the members of one object touched in a block,
  the one whose address stays in a register is the first the source touches
  with `+=`. Moving `unk18 += ..` ahead of `unk0C += ..` moved the register.
* **`a = b = c = d = 0.0f` forms a's address first and stores d first**: the
  chain's outermost address is the first one expanded, so it is the one a
  following `&object` is expressed off (`addiu $a0,$v1,-0xC`), while the
  stores run innermost first with the zero in an FP register. Four
  statements store `$zero` four times.
* **Frame bytes nothing touches** (func_8012643C): cc1 kept 16 bytes of
  locals that no instruction of the function references; they disappear
  when either of two unrelated blocks is removed, so they are allocation
  left over from pseudos that ended up without a slot use. The text buffer
  is therefore 24 bytes or fewer, not the 40 the frame suggests.
* **A named temporary moves a read**: `t = a * K / 160; x += (t - x) * 0.1;`
  reads x behind the multiply; `x += (a * K / 160 - x) * 0.1` reads it
  first. Two such statements with their two temporaries ahead of both gave
  the ROM's interleaving.

## Finished: the object is C (48 functions, all thirteen targets)

* Pragmas left in `src/code_8011C7F0.c`: one, `D_80100DC0.s`, the 0x24-byte
  `$Revision:` pair at the head of rodata run 9, which nothing references.
* Entries that died with the last functions and were removed: the
  `D_801010C0` and `D_801010F0` aliases in `hardcoded_syms.txt` (strings
  shared between a C function and a still-assembly one), and the thirteen
  `function_owner` lines of run 9 in `symbol_addrs.txt` (`D_801010C0`,
  `D_801010E8`, `D_801010F0`, `D_8010127C`, `D_801012B0`, `D_801012C0`,
  `D_8010107C`, `D_801010DC`, `D_801011B4`, `D_801013BC`, `D_80101658`,
  `D_80101660`, `D_80101728`): clean split and verify without them.
* Label check: no `.s` outside `asm/nonmatchings/code_8011C7F0/` names a
  label inside 0x8011C7F0..0x8012ACB8 other than the object's 48 functions
  (475 files scanned).

### For the header agent: names for addresses splat did not label

`D_801E7665`, `D_801E7666`, `D_801E7667` (`linker_scripts/hardcoded_syms.txt`)
are three `u8` of their own behind `D_801E7664`: the pause menu's cursor
line, its stick-held flag and its yes/no prompt. The ROM's relocations
spell them `D_801E7664 + 1..3`, which is why the split has no label, but it
never reaches two of the four through one base register, so they are not a
struct or an array (1744/1784 LCS as a struct). Only func_8012643C uses
them. `D_801F21A1` is likewise its own `u8`, not `D_801F2198[9]`
(func_8012643C 1737/1784 as the element; func_801BB710, still assembly,
writes it the same way).

Declared privately in the `.c` by the last three functions and belonging in
the shared headers when someone else needs them: `Slot` (what func_8014E9F4
returns; unk0C, unk10, unk8D here, the whole record in code_8014A5C0.c),
`struct PlatRest` (unk02, unk04, unk14 here; code_80179810.c has it whole),
`Slide`, `char *D_801EACE4[5][3]`, `char *D_801EAB48[]`,
`u8 func_801BB710(void)` (the caller masks its result, 0x80126AEC),
`void func_8014ED9C(Slot *)`, `s32 func_801A2944(f32, Actor *)`,
`void func_8010D5FC(s32)`, `void func_80179524(void)`.
