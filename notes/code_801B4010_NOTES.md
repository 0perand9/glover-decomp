# code_801B4010 -- state and findings

Run 47's object, vram `[0x801B4010, 0x801B6370)`, 11 functions: the registry
of water surfaces at `D_80299250` (boxes with a level inside), what an actor
does to one (splash, ripple, wake) and the "Footprint" particles those are
made of.

## State

| function | insns | state |
|---|---|---|
| func_801B4010 | 8 | C (before this round) |
| func_801B4030 | 18 | C (before this round) |
| func_801B4078 | 537 | assembly |
| func_801B48DC | 184 | C, 184/184 |
| func_801B4BBC | 117 | C, 117/117 |
| func_801B4D90 | 331 | assembly |
| func_801B52BC | 103 | C, 103/103 |
| func_801B5458 | 14 | C (before this round) |
| func_801B5490 | 697 | assembly |
| func_801B5F74 | 118 | C, 118/118 |
| func_801B614C | 134 | C, 134/134 |

Every landed function was committed after a linked `make verify`
byte-for-byte; the rodata cut and the two functions that own a string were
verified from a clean split. `make objcheck`: only `code_801B4010.c.o`
differs from the baseline.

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

Still to come out of assembly with rodata: func_801B4078 (25 literals, six of
them doubles at 4 mod 8 in its own pool, which is internal to the function
and needs no cut), func_801B4D90 (four floats) and func_801B5490 (a five-way
jump table at `0x8010BC28` in the middle of its pool, at the position of its
first use, as in the rest of main1f).

## The 0x801B4010 boundary

Nothing found for or against it. What was looked for:

* a literal shared with the object below: none. The five functions landed
  here reference only `0x8010BBAC..0x8010BCB8` and the "Footprint" string,
  all inside run 47; no function of this object references anything below
  `0x8010BAE4`.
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

## What the five functions decided (reusable)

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

## Declarations added here that belong in the shared headers

Types (private names, no collision): `Box` (src/code_80147000.c and
src/code_80179810.c each have an untagged one), `NodeJ` / `ListJ` (also in
src/code_801A8E30.c, as a shorter view), `Ptcl` (the 0x90-byte particle;
src/code_801A6820.c's `ObjL` / `NodeI` are the same record), `Mdl`, `Skel`
(`struct ActSkel`), `Shad` (`struct ActShad`), `Beh` (`struct ActBeh`), `Stats`
(`struct ActStats`), `Col` (`struct ActCol`), `Poly`, `ActList`, `NodeS` /
`ListS`.

Globals: `D_80299250` (ListJ), `D_8026A148` (ActList), `D_80269F40`
(`Actor *[]`), `D_802904D0` (ListS), `D_802902D8` (Actor), `D_801ED3E0`
(Quat), `D_80297BF0`, `D_8029790C` (s32), `D_801EC7A0` (f32).

Prototypes:

    s32 func_80148FA8(Box *b, Vec3f *p, f32 extra);
    void func_80144AF8(Actor *a, f32 sx, f32 sz);
    void func_80144F0C(Mdl *m);
    void func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s16 arg7);
    void func_801A69F8(Ptcl *p);
    void func_801B4078(NodeJ *n, Actor *a, s32 arg2);
    void func_801B48DC(f32 y, Actor *a, Vec3f *dir, s16 flag);
    void func_801B52BC(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, s32 arg6, s16 arg7);
    void func_801B7494(Vec3f *pos, s32 arg1, f32 arg2);
    void func_801B614C(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q);
    s32 func_801B5F74(Actor *a, NodeJ *n, s32 arg2);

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
* `func_801A6844`: notes/nearmiss/func_801A02A0_101of105_LCS.c has it
  returning `s32` and taking an object pointer second and an int third. The
  two call sites here pass two `Vec3f *`; nothing here uses a return value.
