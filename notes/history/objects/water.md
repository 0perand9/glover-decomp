# code_801B4010 -- state and findings

Run 47's object, vram `[0x801B4010, 0x801B6370)`, 12 functions: the registry
of water surfaces at `D_80299250` (boxes with a level inside), what an actor
does to one (splash, ripple, wake) and the "Footprint" particles those are
made of.

## State

| function | insns | state |
|---|---|---|
| func_801B4010 | 8 | C (before this round) |
| func_801B4030 | 18 | C (before this round) |
| func_801B4078 | 535 | **assembly**; byte-exact body waiting for a ruling (below) |
| func_801B48D4 | 2 | C: an empty function nothing calls, found behind func_801B4078 |
| func_801B48DC | 184 | C, 184/184 |
| func_801B4BBC | 117 | C, 117/117 |
| func_801B4D90 | 331 | C, 331/331 |
| func_801B52BC | 103 | C, 103/103 |
| func_801B5458 | 14 | C (before this round) |
| func_801B5490 | 697 | C, 697/697 |
| func_801B5F74 | 118 | C, 118/118 |
| func_801B614C | 134 | C, 134/134 |

Every landed function was committed after a linked `make verify`
byte-for-byte; every change to `symbol_addrs.txt` and every function that
changed what the object's `.rodata` is made of was verified from a clean
split. `make objcheck`: only `code_801B4010.c.o` differs from the baseline
(also after the one `include/structs.h` change, `Actor.unk23`).

### func_801B4078: needs a ruling

`notes/history/nearmiss/func_801B4078_535of535_NEEDS_RULING.c` has two bodies.

* BODY B, plain, is 531/535 and the right length. The four words are one
  place: at 0x801B47D0..0x801B47EC the ROM tests `a == &D_8029F978` twice with
  the address in one register and keeps the second test; cc1 threads the
  first branch past the second test before cse1 and then folds the second
  test away.
* BODY A is byte-exact, through a linked `make verify` as well (swapped in,
  verified, taken out). It differs by one statement: something between the
  block's label and the second test that expands to an insn and later folds
  to nothing. Nine such spellings were scored; every one in which the two
  tests are written the same way (literal twice, variable twice, an inline
  predicate twice) loses the second test, and every one in which they differ
  matches. The mechanism is in the file, read from the `.jump` and `.cse`
  dumps: thread_jumps() pairs the two branches by walking back insn by insn
  from each, and gives up at the first pair that differs.

That is a single-use local holding an address, or an inline at one of two
sites: the ROM requires the asymmetry and does not say what made it.

## An empty function

0x801B48D4 is `jr $ra` / `nop` and nothing more, between func_801B4078 and
func_801B48DC. No `jal` in the ROM targets it and no data word holds its
address. spimdisasm had folded it into func_801B4078's `.s` (which is why that
file was 537 words for a 535-word function, and why the first linked try of
the function was two words short and moved the image). It is declared in
`symbol_addrs.txt` and is `void func_801B48D4(void) {}` in the source. The
object has twelve functions, not eleven.

**For anyone scoring with `rcmp.py` or `try_match.sh`:** both stop at the
first `jr $ra`. A function whose `.s` is longer than what they report has
something behind it.

## Rodata

The object owned its run (ROM `0xCAC0..0xCCC0`) before this round, with every
function's pool riding in its migrated `.s`. The pool is assembler-built,
first use first, no alignment. Three cuts were needed in
`linker_scripts/symbol_addrs.txt` before any function could come out by
itself:

* `0x8010BBAC`: func_801B48DC's last float (5.0f at `0x8010BBA8`) and the high
  word of func_801B4BBC's 2.5 were one spimdisasm "double".
* `0x8010BC94`: func_801B5490's last float (2147483648.0f at `0x8010BC90`)
  and the high word of func_801B614C's 0.5, the same way.
* `0x8010BCB8` / `0x8010BCBC`: the run's last literal (func_801B614C's 0.6f)
  and four bytes of linker fill (`5A003F3F`) were one standalone "double".
  The float now migrates into its function and the fill is a unit of its own,
  the last pragma of the `.c`, so it did not vanish when func_801B614C became
  C.

"Footprint" (`0x8010BBC4`) was a standalone unit between func_801B4D90's pool
and func_801B52BC's. Two functions name it (func_801B52BC, func_801B614C);
cc1 emits one copy, with the first, so it is func_801B52BC's string and the
standalone pragma is gone. While func_801B614C was still assembly it needed
an alias in `hardcoded_syms.txt`; that line was removed when it landed.

func_801B5490's five-way jump table (`0x8010BC28`) sits in the middle of its
pool, behind the literals used ahead of the switch and in front of those used
after it; cc1 and `fixup_asm` reproduce that from the C with no entry of any
kind. With func_801B5490 in C the only bytes of the run that still come from
assembly are the "$Revision:" pair, func_801B4078's pool (25 literals,
`0x8010BAE4..0x8010BB7C`; six of its doubles sit at 4 mod 8, inside the
function's own pool, so no cut is needed for it to come out) and the four
fill bytes at the end.

## The 0x801B4010 boundary

Nothing found for or against it. What was looked for:

* a literal shared with the object below: none. With eleven functions in C
  and the twelfth decoded, every literal, the string and the jump table this
  object uses lie in `0x8010BAE4..0x8010BCBC`, and `0x8010BAE4`, the first
  literal of func_801B4078, is exactly the run's pair + 0x24. No function
  here references anything below it.
* the last entry of `hardcoded_syms.txt` before this round, `D_8010BAAC`, is
  func_801B3EF4's double in run 46 (`0x8010BAA8`), i.e. the object below
  keeps to its own run as well.
* func_801B4010 and func_801B4030 reference no rodata, so the pool cannot
  place them; that was already the header's point.
* the member-versus-scalar test on `D_80299250`: func_801B5458 and the two
  list functions are byte-exact with the `ListJ` spelling, and
  src/code_801A8E30.c (func_801AC2F4) and src/code_80179810.c
  (func_8017D0FC) walk the same sentinel from other objects, so a `.bss`
  object crossing the seam still proves nothing.

* what the object is about, now that it can be read: five of the ten
  functions above func_801B4030 walk the registry at `D_80299250` or are
  handed one of its nodes (func_801B4078, func_801B4D90, func_801B5458,
  func_801B5490, func_801B5F74), three make the splashes and particles those
  call for (func_801B48DC, func_801B52BC, func_801B614C), func_801B4BBC is a
  per-frame mesh pass and func_801B48D4 is empty; func_801B4010 and
  func_801B4030 are that registry's init and insert. That agrees with the
  header's argument from structure and adds no new kind of evidence.

## What the functions decided (reusable)

* **A stack-passed parameter that is assigned outranks one that is not.**
  local-alloc's `update_equiv_regs` doubles `reg_live_length` of a register
  set once with a `REG_EQUIV` memory note, and every parameter that arrives
  on the stack has that note. The doubling halves its global-alloc priority.
  In func_801B614C `speed` (stack) and `y` (`$a3`) came out in each other's
  callee-saved registers (125/134) until the clamp was assigned back to the
  parameter: `speed = MIN(MAX(speed, 1.5), 2.0);`. Read from the dumps:
  `.flow` and `.sched` give the life (49, then 41) and `.lreg` prints 82.
  **If two callee-saved registers are swapped and one of the variables is a
  stack parameter, look for an assignment to it.**
* **A `char` local is a QImode pseudo here and is extended at each use; which
  extension tells the type.** `s8`: a plain copy (`addu $v0,$s2,$zero`) ahead
  of the test. `u8`: `andi 0xFF`. `u16`: `andi 0xFFFF`. `s32`: no instruction,
  the test reads the variable's own register. func_801B614C's flag is `s8`.
* **A float argument where the ROM never loads `$a0`.** func_801B5F74 calls
  func_801B48DC with `$f12` loaded and the next argument in `$a1`: the first
  parameter is `f32`, and the node pointer it looked like is not passed.
* **Two tests that reload everything are an if / else-if with the call in
  each arm**, not one `(A && B) || (C && D)`: cse follows the fall-through of
  the first half into the second and shares the loads (84/118 on
  func_801B5F74). Cross-jumping merges the two calls afterwards.
* **`a = b && c` on two cheap tests is a bitwise `and` of two flags; nested
  `if`s are two branches.** func_801B48DC has one of each
  (`unk20 != 4 && w >= 40.0f` against `if (flag) { if (v >= 3.0f)`).
* **fold distributes a multiply over a conditional expression**, so
  `x * MIN(k, y)` multiplies in both arms. Where the ROM selects first and
  multiplies once, the MIN was a statement of its own with its own variable.
* **`optimize_reg_copy_1` (local-alloc) is why a pointer's last stores go
  through `$a0`.** sched1 moves the argument copy `a0 = p` to the head of the
  call's block and local-alloc rewrites every later use of `p` in that block.
  So which stores use `$a0` and which the callee-saved register tells which
  basic block each store was in at sched1: in func_801B614C the store of the
  conditional value uses `$s0`, so it was written in both arms
  (`p->unk2F = slow ? 0x32 : 0x5A`), not once after the join.
* **An unused aggregate local sizes the frame**: func_801B52BC and
  func_801B614C both have 0x68 untouched bytes (`u8 buf[0x68]`, recoverable
  as 0x61..0x68); its position between or behind the vectors is the
  declaration order.
* `vel.x = vel.z = 0.0f` (chain) hoists the zero into `$f22` out of the loop;
  three statements give two `sw $zero`.
* Early `return 0` against `return ret`: the slot zeroes `$v0` instead of
  copying the variable.

* **thread_jumps() runs before cse1 and after cse2, and it pairs two
  branches by walking back from each, insn for insn.** `if (A || B) { if (A
  && C)` with A written identically threads the first branch past the second
  A before cse ever runs, and cse1 then deletes the second A outright. If the
  ROM keeps a test that an earlier branch has already decided, with the
  operand in one register across both, the two tests did not expand to the
  same insns (or a statement stood between the label and the second). That
  is func_801B4078's residue; it is not reachable by rearranging the
  conditions (522..531/535 over six arrangements).
* **Inside `if (p == &GLOBAL)` the ROM addresses GLOBAL's members
  absolutely although the source says `p->`.** record_jump_equiv gives cse
  the pointer's value on that path and find_best_addr folds every
  `(plus p k)` address. It stops at the next label with two predecessors.
  func_801B4078 has both forms of the same member a few instructions apart
  (0x8029F9D0 and `0x58($s0)`). Do not read the absolute form as a second
  spelling.
* **A block-local value that lives across a call takes the first
  callee-saved register before global-alloc runs.** In func_801B4D90 the
  random plane index is in `$s0` and the actor in `$s1`; assigned to a
  function-scope variable that another loop also uses, the index is a global
  allocno and the actor takes `$s0` (274/331). Same rule as the guide's
  "int->f32->f64 chain", seen from the other side: a value in `$s0` that
  outranks a busier variable was block-local.
* **`arr[j]` on an array of structs folds the member offset into the index;
  a flat array plus a cast keeps it on the load.** func_801B4D90 reads a
  corner as `*(Vec3f *)&poly[i].unk10[j * 3]` on the `f32 unk10[21]`
  src/code_80155B90.c already has (`sll`/`addu` then `0x10($v1)`); as
  `Vec3f unk10[3]` indexed `[j]` it is 323/331.
* **An s16 local is loaded `lhu` and extended where it is used; an s32 one
  is loaded with the extending load.** func_801B5490's `dist` (sll/sra at
  the subtraction). u8 locals that only take part in a subtraction are the
  same bytes as s32 ones there, so the test in func_801B614C (a u8 is
  masked at the use) is about a compare against zero, not about u8 locals
  in general.
* **`x = c ? K1 : K2` stored to a global and `if (c) x = K1; else x = K2;`
  differ in which register holds the value and which way the branch goes.**
  func_801B5490's music level is the if/else; func_801B614C's particle alpha
  (a member through a pointer) is the conditional expression.
* **A zero the ROM adds or subtracts is source.** `v + 0.0f` in
  func_801B48DC and `D_8028F8E0.unk34.y - 0.0f` in func_801B5490 (the zero
  even hoisted out of a loop into `$f20`). cc1 does not fold either for a
  float; without them the functions are two words short.
* **A switch with the call in every arm** gives one `jal` behind a ladder of
  `j` / `addiu $a0` pairs (func_801B5490, five sounds); an id set in the
  switch and one call after it is three words longer.
* Frames with untouched bytes: func_801B52BC and func_801B614C 0x68,
  func_801B5490 0x10 (`Vec3f v`). In all three an unused aggregate local,
  whose position among the others is the declaration order.
* `func_80147000` (the random-number function) is called four times in this
  object, always with an integer: `func_80147000(mesh->count)` (an `lh`) and
  `func_80147000(3)` in func_801B4D90, `func_80147000(100)` in func_801B5490,
  `func_80147000(10)` in func_801B4078. No call site here converts a float,
  so this object says nothing about signed against unsigned.

## Declarations added here that belong in the shared headers

Types (private names, no collision with `structs.h`): `Box`
(src/code_80147000.c and src/code_80179810.c each have an untagged one),
`NodeJ` / `ListJ` (also in src/code_801A8E30.c, as a shorter view), `Ptcl`
(the 0x90-byte particle; src/code_801A6820.c's `ObjL` / `NodeI` are the same
record), `Mesh`, `Mdl`, `Skel` (`struct ActSkel`), `Shad` (`struct ActShad`),
`Beh` (`struct ActBeh`), `Stats` (`struct ActStats`), `Col` (`struct ActCol`),
`Poly`, `ActList`, `NodeS` / `ListS`, `Obj120` (the 0x120-byte records at
0x802A2000), `Pcl` (func_801B66D4's result), `Fog`, `Ambient`, `NodeU`,
`ObjC` / `ListC`, `Song`.

`include/structs.h`: `Actor.pad23` is now `u8 unk23` (commit `a3cd39d`,
`lbu $v1,0x23($s1)` at 0x801B4E18).

Globals: `D_80299250` (ListJ), `D_8026A148` (ActList), `D_80269F40`
(`Actor *[]`), `D_802904D0` (ListS), `D_802A2000` (`Obj120[120]`),
`D_802902D8`, `D_8029F978` (Actor), `D_802900F0` (`Actor *`), `D_801ED3E0`
(Quat), `D_801ED3C4`, `D_801EC7B0`, `D_801EC7BC` (Vec3f), `D_801ED400`,
`D_8028D7E0` (Fog), `D_802991A0` (Ambient), `D_802991A8` (NodeU),
`D_8028F350` (ListC), `D_80290420` (Song), `D_80297BF0`, `D_8029790C`,
`D_801F1B04`, `D_801F1B14`, `D_80297BEC`, `D_8029FA70` (s32), `D_801F1B10`
(u16), `D_801EC7A0`, `D_801F1B00`, `D_801F1B08` (f32), `D_801ED427`,
`D_802988B8`, `D_802988B9`, `D_802988BA` (u8).

Prototypes:

    s32 func_80148F10(Box *b, Vec3f *p);
    s32 func_80148FA8(Box *b, Vec3f *p, f32 extra);
    void func_80144AF8(Actor *a, f32 sx, f32 sz);
    void func_80144F0C(Mdl *m);
    void func_80167604(s32 arg0);
    void func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s16 arg7);
    void func_801A69F8(Ptcl *p);
    void func_801B33A0(Actor *a, Vec3f **best, s32 *bestIdx);
    void func_801B4078(NodeJ *n, Actor *a, s32 arg2);
    void func_801B48DC(f32 y, Actor *a, Vec3f *dir, s16 flag);
    void func_801B52BC(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, s32 arg6, s16 arg7);
    void func_801B5490(void);
    Pcl *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
    void func_801B6A78(Obj120 *e);
    void func_801B7494(Vec3f *pos, s32 arg1, f32 arg2);
    void func_801B614C(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q);
    s32 func_801B5F74(Actor *a, NodeJ *n, s32 arg2);
    void func_801BB1DC(void);
    void func_801C0C70(s32 arg0, s32 arg1);
    void func_801C0E3C(s32 arg0, s32 arg1);

## Where other files disagree with this object's code

* `func_801B5F74`: src/code_801A8E30.c declares it
  `s32 func_801B5F74(Body *arg0, NodeJ *arg1, s32 arg2)` and passes
  `&o->body`. Here the first parameter is an `Actor`: it is compared with
  `&D_802902D8` (0x801B5FBC) and its `+0xD4` / `+0xD8` are the stats and
  collision sub-objects. Offsets agree with `Body`; the caller's object does
  not change either way.
* `func_801B4078`: src/code_80179810.c declares it
  `void func_801B4078(ColNode *n, Vec3f *v, s32 c)` and passes `&a0->unk80`.
  func_801B5F74 passes the actor itself, so the second parameter is the
  actor and that file's `Obj` carries an actor at +0x80 (as `NodeS` does
  here, from func_801B4BBC).
* `func_801B4BBC` / `func_801B4D90`: src/code_80139D70.c declares both
  `void (void)`; func_801B4BBC agrees.
* `D_8026A148`: an `Obj *` in src/code_80139D70.c, a one-pointer `List2` in
  src/code_801425D0.c, a `Node` in src/code_8015C350.c and
  src/code_80155B90.c, an `Actor_80182F0C` in src/code_80182090.c. Here it is
  a sentinel `Actor` (func_801B4BBC walks `unk00` and reads `unk26`, `unkC8`
  and `unkE0` of each node), with src/code_8015C350.c's count behind it.
* `func_801A6844`: notes/history/nearmiss/func_801A02A0_101of105_LCS.c has it
  returning `s32` and taking an object pointer second and an int third. The
  two call sites here pass two `Vec3f *`; nothing here uses a return value.
* `D_802900F0`: `extern s32 D_802900F0;` in src/code_80182090.c, which
  stores 0 to it. func_801B4D90 dereferences it as an actor
  (`lw $v0,0xD4($v0)` / `sb $zero,0x9($v0)` at 0x801B4F70): `Actor *` here.
* `func_801B33A0`: defined in src/code_801AE510.c as
  `void func_801B33A0(ObjB *o, Cand **best, s32 *bestIdx)`, where `ObjB` is
  0xD8 bytes of padding and a `Cand **` and `Cand` is four bytes and a
  float. func_801B4078 passes it an actor and hands `*best` to
  func_80148D0C as a `Vec3f *`: `ObjB` is `Actor`, its `unk0D8` is
  `ActCol`'s four plane pointers, and a `Cand` opens with the plane's normal
  (its `unk04` is the normal's y).
* `D_8028D7E0`: nothing else declares it. Its bytes are read here as a
  second `Fog` (r, g, b at +0..2, the near distance at +4); the object behind
  it at 0x8028D7E8 is the actor src/code_8011C7F0.c declares.
* `D_802991A0` is a `union Ambient` in src/code_80188F90.c and
  src/code_8010E0D0.c and a `Group` in src/code_80180A80.c; a plain struct of
  the same eight bytes here. `D_802991A8` is that file's `List` (head / tail
  pointers); here its first two words are a node's links, as every other
  list in this object is spelled. Layouts agree.
* `D_801ED404`: `extern s16 D_801ED404[];` in src/code_8014A5C0.c, the
  `Fog`'s `min` and `max` everywhere else, this file included.
* `D_80290424`: `extern void *D_80290424;` in src/code_8017F25C.c;
  `D_80290420.handle` here and in src/code_801779C0.c. func_801B5490 forms
  the address once and reads it twice (`la $s0` / `0($s0)`), which is the
  member's form.
* `func_801B4D90` is `void (void)` in src/code_80139D70.c too: agrees.
