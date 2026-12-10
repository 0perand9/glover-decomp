# levelcode.c: how it was matched

The measurements and history that used to stand in src/game/levelcode.c's
comments, moved here in refactor step 2 (2026-12-10). Names in the moved
text are today's; where it says D_801FA6A8 / D_801FA6B4 / ... read the
names notes/names/flow.tsv gives (sFearBoltFrom, sFearBoltTo, ...), and the
local spXX are now buf, dir, push, at, point, handsTex, floorObj, toBoss.

## The object (was the file header)

vram 0x8012C5E0-0x801326F0 (0x6110 bytes, 13 functions), -O2.

The per-level frame code: levelCodeUpdate is called once a frame, runs the
current level's own function (its switch covers levels 0xD..0x2D; six of
them are in this file: the three boss fights carnivalBossUpdate, fearBossUpdate
and prehistBossUpdate, the flying level spaceBoss2Update, the fly-through
flythru2Update with its start setFlythr2, and the small ones) and then
the level clock. All thirteen functions are C; the only pragma left is
the "$Revision:" pair. notes/code_8012C5E0_NOTES.md has what the object
taught.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.

rodata run 12: 0x801019D0-0x80101F63, owned (glover.yaml,
`[0x29D0, .rodata, levelcode.c]`). The "$Revision:" pair at its head is
the D_801019D0 pragma below; behind it each function's literals follow in
function order: cc1's strings and levelCodeUpdate's jump table, then the
floats and doubles the period assembler pooled, first use first, with no
alignment. Nothing outside 0x8012C5E0-0x801326F0 references into the run,
and no function in this object references outside it. The thirteen bytes
from 0x80101F63 to the next object's pair are debris, not this object's:
a bin subsegment of their own in glover.yaml.

LOWER boundary 0x8012C5E0 -- FILL, the 0x00000177 word described as lzss.c's upper seam.
Corroborated by optimisation level: -O0 below, -O2 here.

UPPER boundary 0x801326F0 -- FILL. jr $ra at 0x801326DC, delay slot 0x801326E0, then three words at
0x801326E4 -- 0x00000000 0x00000000 0x00000600. The last is not an
instruction, so this is FILL and not a two-word PAD.

## The .bss

THIS OBJECT'S .bss, vram 0x801FA6A0..0x801FA93C (notes/code_8012C5E0_DATA.md).
It stands ABOVE include/levelcode.h on purpose: the block is one list in the order
the file FIRST DECLARES its variables, and three of them are `static`,
which a header cannot declare ahead of the definition (include/levelcode.h's
second way out of its .bss rule). The header still declares every one of
the twenty globals.

The three statics are what the ROM shows by alignment (the Makefile's
COMM_IN_ORDER has the rule and notes/BSS_ALIGNMENT.md the measurements):
a global of eight bytes or more lands on 8, a static on the largest power
of two dividing its size, and sFearBoltTo, sSpaceEyeOffset and sSpaceLookAt are
12-byte Vec3fs at 4 mod 8 directly behind other 12-byte objects. All
three are used by this file alone. The others are global by default; the
ROM does not say which of them, if any, were static too, except that
gSpaceShield, gClock and gBossWeapon are used by other files.

Refactor step 2 made every variable of the block that no other object uses
static, and checked each address (symcheck, 0 moved): the statics' rule
(the largest power of two dividing the size, at most 4) lands each where
the ladder did, because each sits directly behind the end of the one before
it on a multiple of its own size. gFearHands (Spr *[2], 8 bytes) is the
exception: as a global it is on 8 at 0x801FA928, behind gBossWeapon's end at
0x801FA924; as a static it would sit at 0x801FA924. It stays global.

## The .data

THIS OBJECT'S DATA, defined here in the ROM's order; every value is the
ROM's. notes/code_8012C5E0_DATA.md has the extents and the evidence.

.data, vram 0x801E76D0..0x801E774C (ROM 0xE86D0..0xE874C), between two
runs of linker debris ("p@locale" below, "ng@G" above). gClockDelay and
gTimeUpTimer are declared in include/levelcode.h (game.c reads
them).

## The $Revision pair

The head of this object's .rodata run (rcsid run 12, ROM 0x29D0..0x2F70): the unreferenced "$Revision:"
pair every source file in this ROM emits, written as the two `#ident`
lines it came from. cc1 puts them at the head of .rdata, unlabelled and
unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
pragma for D_801019D0.

## levelCodeUpdate

What the ROM decided:
 - `case 0xD: break;` exists: the table's first entry is level 0xD
   (addiu -0xD, sltiu 0x21) and it leads to the default. Without it the
   table starts at 0xE. Where it stood among the cases is not shown.
 - sClockFrames is set by if/else, not ?:. The ROM reloads the level and
   gClock behind it (0x8012C7F0, 0x8012C840): two stores in two arms
   end cse's block where a conditional expression does not (the ?: also
   comes out with the arms the other way round).
 - `sTimeUpFrames + 1 - gTimeUpTimer`: fold makes `a - (b - 1)` of it, which is
   what the ROM computes (addiu -1 on DC, then subu), and makes
   `(a + 1) - b` of `a - (b - 1)` written out.
 - the second "%d:%02d" passes s16 values (sll/sra 16 on quotient and
   remainder, 0x8012CF74, 0x8012CF8C); the first passes ints.
 - levelExitRequest is called in both arms: with ?: in the argument the
   zero for $a1 is scheduled ahead of the test and fills the slot at
   0x8012D1D8, which the ROM leaves empty.
 - sp30 is eight bytes or fewer: the frame has 16 bytes of locals, and 8
   of them are a slot the compiler makes for itself. char[4], [6], [7]
   and [8] are byte-identical; [9] grows the frame by 8. CHOICE of 8.
 - the scalars at 0x801E76D0..DC, 0x801FA6A0 and 0x801FA754 are reached
   by absolute address at every reference, also where one is read and
   written back in a block (0x8012CEF4, 0x8012D1B4, 0x8012CB28).

textPrint's alpha takes a float: the conversion is the unsigned kind
(the compare against 2^31 at 0x8012CC28, 0x8012CD84, 0x8012CE60).

## piratesBossUpdate

The positions go through the vector macros (notes/code_80162BE0/README.md):
the ROM forms &actor.unk34 once in $s0, reads x at 0($s0) and z by absolute
address. With direct members cse relates the two and z is 8($s0): 104
instructions for 106.

## carnivalBossSetSpeed

`__inline`, not static: the ROM has it here out of line and open-coded
three times in carnivalBossUpdate (0x8012D520, 0x8012E4B0, 0x8012EC98), each
copy with the same six constants pooled again.

`speed` and `rate` are read unassigned when `kind` is not 1, 2 or 3, and
that is the ROM's: 0x8012D3F0 (kind < 1) and 0x8012D3FC (kind > 3) jump
straight to the stores at 0x8012D43C, which write $f0 and $f4 with nothing
on those paths having set either (the loads at 0x8012D408..0x8012D438 are
all skipped). Built with an assignment: initialisers at the declarations
43 instructions for 41, a `default:` arm 45.

## carnivalBossUpdate

carnivalBossSetSpeed IS AN `__inline`: it is open-coded here three times (frame
0, 0x8012D4EC; after the second hit, 0x8012E488; after the bomb,
0x8012EC74) and all three copies come out of the call, each with the six
constants pooled again and each with the ROM's registers: the copy at
0x8012E488 keeps `speed`/`rate` in $f26/$f24 and the one at 0x8012EC74 in
$f30/$f28, and both read them unassigned on the default path exactly as
the out-of-line body does.

What the ROM decided:
 - `hit` is an s16: the test at 0x8012E05C goes through a copy
   (`addu $v0,$s4,$zero` in four places) and the variable is allocated
   ahead of the block-local addresses ($s4). As an s32 it is tested in
   place and lands in $s5 (1717/1750 LCS).
 - in the two blocks that set it, the path's countdown is stored BEFORE
   `hit = 1` (its 1 is a constant of its own, 0x8012DE74) and the two
   stores behind it take their 1 from `hit`'s register.
 - three pointers to the enemy: `o` ($s3, the record: its ActStats, its
   instruction, its sound slot, the calls that take the record), `a`
   ($s2, the actor: unkD0, unkD8, unkDC, position, unk22) and `ai` ($s6,
   `&o->ai`, read only in the last test but one). One variable for the
   three does not give the ROM's `addu $s2,$s3,$zero` / `addiu
   $s6,$s3,0xE4`.
 - the camera block's order: the target's y is raised before
   gCamera.follow is pointed at it, and unk14C is set behind unk15C
   (the other way round, 1708/1750).
 - `sp28.y = 0.0f` and `sp18.y = 0.0f` stand IN FRONT of the calls that
   then fill those vectors (the stores are in the calls' delay slots,
   0x8012D7B4, 0x8012DBB0, 0x8012DFCC). They are live: vecXZCopy and
   vecXZSub (src/game/maths.c) write x and z only. Without the
   first the function is a word short.
 - `unk058[1].unk1C = unk058[1].unk18 = 20.0f` is a chain (one load of
   the pointer, 0x94 stored first); as two statements the pointer is
   loaded twice (1748/1750).
 - `unk78.y = unk84.y = atan2Table(...)`, `unkBC.x = .y = .z` and the
   velocity's `x = y = z = 0.0f` are chains (stores right to left).
 - `gBossWeapon.pos.y += (gModeFrames & 1) * 5` stands ahead of the two
   unk90 stores: it is then the first address of the object in its block
   and stays in a register (`la $a0` / 0($a0), 0x8012EAB0).
 - `MIN(unk54 * 2.0f, 1.0f) * 1000.0f`: fold multiplies both arms, so the
   constant arm is the integer 1000 (0x8012EDD4).
 - 0x8012DB24 is animAtFrame's test written out
   (`unk4C >= 51.0f && unk4C < unk0C + 51.0f`); the same function is
   called at 0x8012E3E0 and 0x8012EF30.
 - VEC_LEN_XZ / VEC_SCALE_XZ on the ball's position at 0x8012D7E0 are
   REQUIRED (direct members: 1748 instructions for 1750). The other
   macro sites (VSCALE on sBossCamFollow and on the two locals, VSUB, VADD,
   VEC_LEN_XZ on the ball's velocity) are byte-identical with direct
   members: CHOICE.

randInt is called once, with an integer constant.

## fearBossUpdate

What the ROM decided:
 - the enemy is reached two ways, and they are two variables: `a`, the
   actor ($s5, live across the whole function, what animAtFrame and
   nmeAnimPassed take), and `o`, the same address as an Nme, used for
   the calls that take one and for the sound slot. With one variable the
   slot's address comes out as a constant (0x802999B0) where the ROM
   forms the record's base in $t1 and adds 0x2C8 (0x8012FA04, 0x8012FB44,
   0x801303B0), and the function is 6 instructions short.
   Every other access to the enemy's own state is gNmes[0].member
   by absolute address, as the ROM has it.
 - `p->id > 0` belongs to the outer condition and the two arms test
   `< 5` and `< 9`: written as two range tests each arm is one
   addiu/sltiu.
 - the two arms are written out in full (the ROM has both, merged by
   cross-jumping from the platFindNext call on, 0x8012F36C).
 - `if (unk178 >= 10) unk0C = 0x7D; else unk0C = 0xCD;` and not ?: (the
   ROM stores in the join and reloads through a second register).
 - `d` is one float for the two nearest-object searches, the 35.0f and
   the 111.0f / 70.0f limit: all are in $f20 with `best` in $f22.
 - the first random number (randInt(60)) is kept in `i` ($s0);
   in a variable of its own it takes $s2.
 - `k` is a u8 (andi 0xFF on the counter at 0x8012F564 and on the random
   number at 0x801300D4); the three bolts test it with three separate
   `if`s, not else-if (each falls into the next test).
 - VEC_SCALE_XZ(&sp28, 0.1) is a CHOICE: byte-identical with direct
   members.
 - the nop at 0x8012F6BC, between `unk0C * 0.5` (mul.d) and
   `gModeFrames % 5` (mult), is the assembler's: tools/fixup_asm.py
   rule 7a.

randInt is called 21 times, always with an integer constant.

## platGoToStop

`stop` is an s32 compared as (s16): the ROM leaves the incoming $a1 alone
(it is what `stop - 1` / `stop + 1` add to) and sign-extends it into a
register of its own, $a3 through $v0. Declared s16, the parameter is
extended in place and the raw value copied to $a2 first: 24 instructions
for the ROM's 23.

## wayroomUpdate

The exchange is written out in both arms: cross-jumping merges them from
the second platFind call on (0x80130818), with only the two id
computations left apart.

## prehistBossUpdate

`i` IS READ UNASSIGNED at 0x801311B8 (`sll $v0,$s3,2`, the chunk's x
offset `i * 10`), and that is the ROM's: $s3 is written only at
0x80130F24 (the two-spark loop of the else arm), 0x80131020/0x80131030
(the loop behind it) and 0x80131304 (the last loop, later). With
unk00 == 0 and unkDC->unk04 == 0 none of the first three runs: 0x80130A78
to 0x80130E7C, 0x80130F10 `beqz` to 0x80130FFC, 0x80131008/0x80131028 to
0x80131120, and on to the read. Built with an assignment:
  `s32 i = 0;` at the declaration        737 instructions for 736
  `i = 0;` ahead of bulletNew(4)     733 (the product folds away)
  `i = 0;` at the head of that block     736, 663/736
  `i = 0;` at the head of the else arm   736, 735/736
  no `+ i * 10` there at all             728

What else the ROM decided:
 - the sparks' record is `(&unk058[1])[i]`: `unk058[i + 1]` starts the
   reduced pointer at 0x24 with offset 0x58 where the ROM has 0 and 0x7C
   (725/736). CHOICE against `(unk058 + i + 1)->`, byte-identical.
 - the s16 pairs are chained `unk18 = unk1A = ...` (0x106 stored first),
   the ball's velocity `x = y = z = 0.0f` (z first).
 - VSUB and VEC_LEN_XZ are a CHOICE here: both sites are byte-identical
   with direct members.

randInt is called 24 times, always with an integer constant.

## spaceBoss2Update

What the ROM decided:
 - the body is the THEN arm: `if (unk12 == 0 && gModeFrames > 10) { ... }
   else { gPlayerStats[21] = 3; }` puts the store last, at 0x801320A4.
 - frame 0: sSpaceEyeOffset.y and .z are stored directly ahead of the three
   angles and behind the two counters and the flag (four orders of the
   six statements with that property are byte-identical; with the vector
   first, 787/817). The angles' 0.0f is read back from sSpaceEyeOffset.x
   (lwc1 at 0x8013149C): cse's doing, the source has the literal.
 - the angles are an f32[3] (eulerToQuat's second parameter): [0]
   through a register, [1] through one where it is read and written in a
   block (0x80131984).
 - the two angle clamps and the fade are MIN(MAX(lo, x), hi) in double
   with the result narrowed in each arm; the fade's operands are
   converted to float one by one ((f32)a - (f32)b: two cvt.s.w and a
   sub.s) and its sum goes to the u8 through the unsigned conversion,
   once per arm (three copies of 2^31 in the pool).
 - the vertex colours are signed bytes: each float is stored through a
   bare trunc.w.s. Through a `u8 *` every one of the eleven takes the
   unsigned conversion (984 instructions for 817).
 - VADD is a CHOICE here: both sites are byte-identical with direct
   members.

## flythru2Update

What the ROM decided:
 - `t` is a variable: the remainder is computed once (0x80132198) and its
   register read again behind the join at 0x80132240. Written out twice it
   is computed twice (358 instructions for 344).
 - `mask` is a variable, as in outroSummary's copy of this loop in
   src/game/game.c. Written into the test, `x & (1 << n)` is turned by
   fold into `(x >> n) & 1` (the srav/andi wayroomUpdate has, 342/344);
   the ROM has `sllv` / `and`. The member stays s32 as every file has it:
   no reference in the ROM shifts it unsigned. (A (u32) cast on either
   operand also stops fold and is byte-identical; the variable is the
   sibling's spelling and needs no claim about signedness.)
 - the slide is `x + MIN(MAX(-50.0f, -x / 4.0f), 50.0f)`: the tests come
   out in the ROM's order (below -50, below 50, below -50 again) only with
   the constant first in the MAX.
 - sCheatShowIndex/44/48/4C are scalars: each is reached by absolute address
   at every reference, with two or more in a block. The alpha is the low
   byte of the s32 sCheatShowAlpha (lbu D_801FA747).

## setFlythr2

D_801EE8E4 is a Vec3f (or any struct with floats at +0 and +8): the ROM
forms its address once and reads and writes x through the register, while
z is two absolute accesses -- the anchor-and-refold shape of two members of
one object in a block. As two scalars both are absolute.

IF THIS FUNCTION IS EVER RETURNED TO A PRAGMA, the bin subsegment at 0x2F63
in glover.yaml must go: its string is the last literal of the object's
.rodata and the bin carries the debris behind it; see the comment there.
