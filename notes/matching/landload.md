# landload.c: matching notes

Moved out of src/game/landload.c by the comment pass (2026-12-10): the
measurements behind the spellings, the case for gPlayer.unk508 as a member
(MEM_IN_STRUCT_P), and how landOpScenery, landOpGarib, landOpPlatRow and
landOpPlatAttach were closed. Older text uses the address names of the
handlers (func_80186420 is landOpPlatAttach, ...) and their sp* locals
(now shorts, pos, ...); notes/names/world.tsv maps the symbols.

## A comment for a record since moved to a header

The model an actor draws (Actor.unkC8, `struct ActSkel` in
include/actor.h) and the mesh node at +0xC of it, as far as this file
reads them. They were here under seven names, one or two per function
(PathNode, Geom, MdlNode for the node; ActSkel, ActSkel, ActSkel,
ActSkel for the model); the members are the union, at the offsets those
had.

## A comment for a record since moved to a header

The motion-blur trail landOpPlatSpin hangs off a platform. Only the two
fields it touches are named; the rest is the 0x580 bytes the allocation
asks for.

## A comment for a record since moved to a header

Tele points back at a Plat, so it is defined after Plat; Plat only needs
the incomplete tag for its 0x4C pointer.

## A comment for a record since moved to a header

"Plat_Tele" (0x18 bytes), landOpPlatAttach op 0x89.

## Buzzer

"Buzzer" (0x80 bytes) held in gLandBuzzer, landOpPlatAttach ops 0xB5/0xB6.
Same shape family as Vent (gLandVent) but a different, larger record, so
it gets its own type rather than reusing Vent's offsets.

## gLandRestCount is a scalar

gLandRestCount: the level-parse platform counter, a plain s16 scalar.
WHY scalar (it was u8[] with a "*(s16 *)" cast): landOpPlatAttach op 0x63
pre-increments it, and the ROM (0x80186F0C..) does
    lhu v0,%lo(D)(v0) ; addiu v0,1 ; lui at ; sh v0,%lo(D)(at)
-- two independent %hi/%lo address formations. "++*(s16 *)gLandRestCount"
makes cc1 save the cast pointer once (addiu v0,v0,%lo(D)) and go through
it, which is a different instruction sequence (measured: mismatch from
0x80186F0C). Only an lvalue that IS the variable gives the ROM shape.
The other two users keep their exact codegen:
 - landLoad's "*(s16 *)gLandRestCount = 0" becomes "gLandRestCount = 0":
   a constant-address s16 store either way (one sh).
 - landOpPlatProps's byte address "&gLandRestCount[8]" becomes
   "(u8 *)&gLandRestCount + 8": the same symbol+8 address constant (it is the
   model-name buffer the TU also knows as gLandModelName).
Whole object re-measured: every byte outside landOpPlatAttach identical.

## The .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80297C00,
0x80297C24), defined here in address order (their first declarations;
COMM_IN_ORDER keeps it; the header declares none of them): the puzzle,
action and condition being built and the garib group, two counters, the
model-name buffer the level script reads eight bytes into (on 8: the
word at 0x80297C14 is the ladder's pad), two more counters. Every word is
this object's alone (notes/DATA_HIGH_EXTENTS.md).

## The forward declarations

Forward declarations for functions defined in this file,
generated from the definitions so they cannot drift.

## Chain, the rope records

The rope records (Chain, include/platform.h; platform.c defines the
table): landLoad clears ten of them; landOpPlatRow fills one per rope
and counts them in gLandChainCount.

## strlen

Declared here rather than from <string.h>, and deliberately without
const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
calls libc/string.c's out-of-line copy at 0x801D211C instead. A
prototype that conflicts with the builtin is what keeps the call.

## landOpPlatAttach's declarations

Globals and callees only landOpPlatAttach (so far) uses from this file.

## gPlayer.unk508 must be MEM_IN_STRUCT_P (the D_802900E0 case)

The current Plat_Rest platform, 0x802900E0, is gPlayer.unk508 (Player,
include/player.h); this file declared it as a one-field struct `CurPlat` of its
own. What follows is the measurement that it MUST be MEM_IN_STRUCT_P: a member of an
aggregate (or, equivalently for codegen, an array element -- Plat *D_802900E0[]
with [0] also scores 1033/1033, file v_array.c).

WHY THIS IS THE CORRECT SHAPE, not an aliasing trick -- three ROM sites in three
TUs, each discriminating, each reproduced with cc1-sn0001 -O2 -G0 on a minimal
probe of the ROM block (probes: ws/probe_8012643C.c, ws/probe_8017E49C.c):

                                         plain   volatile  struct  array
  landOpPlatAttach (this; landload.c)      X        X        OK      OK
    ROM: sw s1,D ; lw v0,0x54(s1) ; sw zero,4(v0) ; lb ...
    plain/volatile: the store has no dependents (true_dependence clause 2
    exempts plain-fixed store vs mem/s-varying load) so it sinks below the lw/lb.
  pauseMenuUpdate @0x80127818 (game.c)  X        OK       OK      OK
    ROM: lw a2,gPauseCheckpointPlat ; sw a2,D ; lw v0,D ; lw v1,0x54(v0) ; li 0x41 ; sh 2(v1)
    i.e. "D = E; D->unk54->unk02 = 0x41;" with D RE-LOADED right after the store.
    plain: cse forwards the stored register (no reload) and the store sinks
    to the bottom of the block. Only volatile or /s gives store+reload.
  platRestSequence @0x8017E730 (platform.c)  X        X        OK      OK
    ROM: lw D ; D_8029030C = D->unkB4 (3 lw/3 sw) ; sh zero,2(s3) ;
         lw D ; lw 0x54 ; lwc1 0x1C   -- the 2nd load of D stays AFTER the stores.
    plain AND volatile: the 2nd "lw D" is independent of the struct stores
    (same clause-1 exemption) and is hoisted to the top of the block
    ("lw D; lw R; lw D; ..."). Only /s keeps it after the stores.

So the ONLY declaration consistent with all three ROM sites is a MEM_IN_STRUCT_P
one; plain scalar fails all three and volatile fails two.  The README's
counter-arguments do not survive:
  - "nothing reaches 0x802900xx through a base register": at -G0 gcc NEVER uses a
    base register for a fixed-offset member of a global struct; it emits
    %hi/%lo(sym+off), which splat labels as D_802900E4 etc.  Absence of base-reg
    access is therefore what an aggregate predicts, not evidence against it.
  - "D_802900E4 is a float with its address taken / E8 is an int with its address
    taken": heterogeneous members whose addresses are taken individually are normal
    for a struct (&g.field). It only rules out a Plat* ARRAY spanning E0..EC.
  - "D_802900F0 is a matched plain scalar": a one-field struct (or a struct ending
    before 0xF0) does not touch F0.
The object's extent was not determined from this file (the only matched neighbour
access, "D_802900E8 = 0;" in gloverAddEffectTime, sits alone in its block after a call and
cannot discriminate); it is Player's, derived in src/game/player.c, and 0x802900E8
and 0x802900F0 are its unk510 and unk518.

## The .rodata run and its $Revision pair

This object owns ROM 0x9BA0..0xA4F0 of .rodata (rcsid run 35), so every byte
of that run has to be emitted from this file in ascending rodata address
order. The run opens with the unreferenced "$Revision:" rcsid pair every
source file in this ROM emits, written as the two `#ident` lines it came
from: cc1 puts them at the head of .rdata, unlabelled and unaligned
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
They have to stay ahead of everything in this file that emits rodata.

## The .data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFCC0,
0x801EFD44), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
the rules). The order of the definitions from here to the end of
gPowerUpModels is the layout. Every one is zero but gSavedBallLevel.

The level script's player start (op 1, landRead reads twelve bytes
into it), the ball's position as placed, and the player's checkpoint
position (include/landload.h declares the last two).

## gPowerUpModels

The power-up model names, indexed by the pickup's kind (collect.c's
powerUpLoadModel and collectNew read it). It is this file's initialised
data, the fifteen words at 0x801EFD08 (this object's .data subsegment in
glover.yaml), and the ROM says so twice: the fourteen distinct strings sit
directly behind this file's rcsid pair, ahead of the first function's
literals, which is where cc1 writes the strings of a file-scope
initialiser; and they sit in REVERSE table order with the two empty names
sharing one copy ("vanish.ndo" first at 0x80108BC4, "rblades.ndo" last at
0x80108C60), which is the order cc1 gives the strings of one initialiser
(measured: a five-entry table gave $LC3, $LC2, $LC1, $LC0). Until this was
done the pair and the names were one GLOBAL_ASM pragma, D_80108BA0, and the
table was bytes in the main_data_r18 blob.

## landRead

`inline` (non-static, so this out-of-line copy is still emitted at this
position for the callers ABOVE, which cannot inline a not-yet-defined
function): landOpGarib below calls it for every stream read, and only the
inlined expansion reproduces that function's ROM shape -- inlining passes
the destination as an EXPAND_SUM sum straight into $a0 instead of through a
cse-shareable pseudo (see the comment at landOpGarib).  landOpScenery
below is the same: sixty-one reads, every one a call of this.

## The typed readers (landReadS16, landReadF32, landReadVec3f, ...)

Respellings for the PC port (notes/PORT.md section 4, (a) item 8), not
recovered facts: the ROM cannot tell `landReadF32(&x, pp)` from
`landRead(&x, pp, 4)` or from `memcpy(&x, *pp, 4); *pp += 4;`. Measured
(2026-12-11): every handler below respelled at once, the object came out
byte-identical, the raw .o too, landOpGarib's case LAND_OP_PICKUP included
(the extra inline level still hands `&pos` to memcpy as the substituted
sum). Constraints, each measured:
 - They are `static inline` and stand AFTER landRead. Defined in
   landload.h instead (ahead of landRead's body), each one's saved body
   holds a real call of landRead, and nine functions change.
 - landLoad is above landRead and calls it out of line, so its reads stay
   landRead: a reader there would have to be defined above landRead, which
   breaks every handler as above.
 - nmeai.c has its own copies over the extern landRead, for the same reason.

## landActorSetup

`inline` for the same reason as landRead above, and the ROM shows it
without help: nothing in the game calls this (there is no `jal` to
0x80183240), and its body stands three times in landOpScenery below, the
only function that uses it.

## landOpCameo

The case bodies come out in source order while the jump table is indexed by
case number, so the ROM's layout -- 0, 1, 5, 2, 3, 4, 6 -- is the order the
original wrote them in.

## A comment for a record since moved to a header

What landOpScenery builds or fills in, each as far as it does.

## A comment for a record since moved to a header

src/game/game.c's Joint, what D_801E76B0 points to and a mesh node's
unk3C: a camera collision sphere.

## A comment for a record since moved to a header

A save slot (src/game/savegame.c's), six of them at 0x801EAA44.

## landOpScenery

WHAT CLOSED IT. For three sessions this stood at 1131/1160 with four sites
recorded as out of reach of C (notes/history/nearmiss had the candidate): the ROM
forms `&vec`, `&gPlayerStart` and `&gFog` afresh at each use where a
hand-written `memcpy(dst, *pp, n); *pp += n;` shares one pseudo across
the call. Every stream read here is a call of landRead, the file's
own read-and-advance function defined above, and the three model set-ups
are calls of landActorSetup, also defined above; both are expanded in
line. Expansion hands the destination to memcpy as a constant sum and not
through a pseudo, so there is nothing for cse to share -- the mechanism
landOpGarib's note describes. landActorSetup has no caller left in the
ROM (no `jal` to it anywhere), its body stands three times in this
function with a 1.0f pool entry each (D_80108E50, D_80108E5C,
D_80108E64), and its float arguments are loaded ahead of objFind
(0x80184004, 0x8018410C, 0x801844DC), which only an expanded parameter
can be. With the calls written as calls the candidate went from 1131 to
1153, and the locals it carried to steer the allocator (a held 0xFF, two
copies of a halfword, a pointer to shorts, a `Fog *`) all come out again:
the function is exact without any of them. By hand, case 0xBE's two reads
alone cost four words (1156, 1161 built).

The last seven words were case 0xBB's end. The sprite set-up is under
the test, with one `return 1` behind it; written as an early `return 1`
the block is a second return-1 tail, jump2's cross-jumping folds it into
the tail behind sprLink, and that tail and not case 0x98's becomes
the one the two far branches reach (0x801836F0 and 0x801847A8 go to
0x80183A54 in the ROM) -- and the test's own branch comes out `beql`
with an empty slot ahead of it (1147, 1162 words built).

Read off the ROM, not chosen:
 - case 0xBB tests the kind it has just stored (`lhu` into $a0, `sh`,
   then `sll`/`sra` of $a0 at 0x80183824), so the test reads tip->unk18;
   testing shorts[0] again loads it twice (1150, 1159 words built).
 - case 0xBF's counter is indexed and incremented in one expression
   (`lhu`, `sll`/`sra`, `addiu $a1,$a1,1` at 0x80183E90); indexing and
   then `gCamColSphCount++` is 1116.
 - case 0x99's level test is a range (`lbu`, `sltiu` at 0x80184718, where
   every other read of the level here is `lb`); `< 8` alone is 1149.
 - case 0x99 counts in word, the word the model key is read into in the
   actor cases (0x58($sp) at 0x801847AC..0x801847C8); a counter of its
   own is 1121.
 - `else if (op == LAND_OP_LAND_ACTOR)` tests again (0x80183F24); a plain else is
   1107.
The function builds the same 1160 words at -O3 with the two `inline`
keywords deleted.

## landOpGarib

---------------------------------------------------------------------------
landOpGarib -- script opcodes 0x85 (GaribGp group), 0x86 (one Garib),
0x87 (spawner call).  203/203, byte-exact.

THE CLOSING MECHANISM (why this was 199/203 for so long): every stream read
here is landRead(dst, pp, n) -- the TU's own memcpy-then-advance helper,
defined above and now marked `inline` -- not a hand-written
`memcpy(dst, *pp, n); *pp += n;` pair.  The two spellings differ in exactly
one place, 0x80185280/0x801852CC in case 0x87, where the ROM computes &sp18
TWICE (`addiu $a0,$sp,0x18` for the copy, `addiu $a1,$sp,0x18` in the
delay slot of jal collectNew) instead of once into a callee-saved $s0:
 - Written out by hand, `&sp18` is an ADDR_EXPR expanded with modifier 0:
   expand_expr (expr.c ADDR_EXPR) ends in force_operand(), which for a
   non-zero frame offset `(plus (reg 69) 8)` allocates a pseudo.  The
   second `&sp18` makes another pseudo, cse finds the first one still
   holding sp+24 (no CODE_LABEL between the two uses) and shares it, so the
   value lives across the memcpy call in $s0: addiu $s0 / move $a0 / move $a1
   -- one extra word plus two shifted branch offsets = the old 4-word deficit.
 - Through the inlined helper, expand_inline_function evaluates each actual
   argument with EXPAND_SUM (integrate.c:1279) and, the formal `dst` never
   being stored to, substitutes the raw `(plus (reg 69) 8)` sum into the
   callee body via const_equiv_map.  The copy's destination is then set
   straight into the hard reg $a0 -- no pseudo -- and $a0 is invalidated by
   the call, so cse has nothing to share when collectNew's `&sp18` is
   built; that pseudo is single-use and combine folds it into $a1.  Two
   addiu, exactly the ROM.  (Every other read in the function addresses a
   single-use location, which is why the helper/hand-written spellings are
   otherwise identical and nothing else moved.)
 - The frame proof that a "Vec3f at frame offset 0" escape is impossible
   (record at 0x10, Vec3f 0x18, sprintf buffer 0x28, s16[3] 0x38, saves
   0x40..0x48) is in notes/history/nearmiss/func_80184FC0_199of203.c; it still
   holds -- the inline route sidesteps it rather than contradicting it.

Other recovered facts (all ROM-pinned, see the nearmiss note):
 - g->unk18.unk08->unk0E (the picture's height) is read with lhu => u16; g->unk0D is stored from a u8
   (lbu GaribGp+0xD1) and re-read with lb for `!= 0` => s8.
 - gGaribSprites[3] is the 0x2000-flag sprite (stride 0x10 = WidgetDesc).
 - The guard `sp38[0] != 7 && sp38[0] != 9` is ONE if: fold turns the
   TRUTH_ANDIF into TRUTH_AND, giving the ROM's xori/sltu/xori/sltu/and +
   single beqz; nested ifs or an early return do not.
 - Strings "GaribGp%d"/"Garib" and the -1.0f/1.0f literals are this
   function's own .rodata/.late_rodata (0x80109024..0x8010903C, carried
   by the retired landOpGarib.s), emitted here by the C in that order.
-------------------------------------------------------------------------

## landOpGarib's declarations

Globals and callees only landOpGarib (so far) uses from this file.

## MIN

The smaller of two ints, in the one spelling the ROM has: both uses in
landOpPlatRow test `a > b` and take b on that side (0x80185BC8,
0x801862C4), and `b < a ? b : a`, `a <= b ? a : b` and `b >= a ? a : b`
each lay the two arms out the other way round.

## landOpPlatRow

This function was carried as "closed at 762/787: the C cannot reach both
the hoisted load and the unfilled delay slot". Neither was a limit of the
compiler; three ordinary spellings were wrong:

 - THE SAG, `params[3] + MIN(i, last - i - first) * params[6]`, IS ONE
   EXPRESSION. With the distance computed into a variable in a statement
   of its own, the lvalue plat->unk2C->unk28 and the multiplier params[6]
   are loaded behind that arithmetic; the ROM loads them ahead of it
   (0x80185B98, 0x80185B9C) because they are evaluated first and the
   index arithmetic is the right-hand operand. That was the "hoisted
   load". fold distributes the multiply over MIN's ?: (the cvt.s.w/mul.s
   pair in both arms, 0x80185BD4 and 0x80185BE8) and the operand order is
   the ROM's `mul.s $f0,$f0,$f4`.
 - THE RING'S SLOT, `j = MIN(i, n - i - 1) + counts[2]`, likewise: fold
   distributes the `+` and moves the literal onto the other operand, which
   is the `addiu $v0,$v1,-1` at 0x801862CC that no if/else or written-out
   sum produces (tools/MATCHING_GUIDE.md had it as "the - 1 was a separate
   statement"; it was the macro).
 - THE LAST OPCODE IS AN `if` BLOCK LIKE THE OTHER TWO, with `return 0`
   behind it. Written `if (op != LAND_OP_ORBIT_RING) return 0;` ahead of the block,
   every instruction is the same and the two loop branches at 0x80185FC4
   and 0x801863EC come out `bnel` where the ROM has `bnez`: only the
   annul bit, i.e. only reorg's view of whether `li $a0,0x180` may run on
   the fall-through, which it takes from the blocks around the function's
   return paths. That was the "unfilled delay slot" (the slot is filled
   either way). An else-if chain with one `return 1` is 789 instructions
   and a switch 792.

The frame fixes the two arrays only to their rounded sizes (0x28 and
0x10); f32[10] and s16[8] are the sibling functions' and the codegen does
not discriminate.

## landOpPlatAttach: the score

landOpPlatAttach -- 1033/1033 (full word match, non-SDK vr4300 assembler, -O1 gas,
which is what the Makefile sets for build/src/game/landload.c.o).

The code is that of notes/history/nearmiss/func_80186420_1033of1033_INADMISSIBLE.c.
What is new is the ARGUMENT: the "inadmissible" ruling rested on the claim that a
MEM_IN_STRUCT_P (aggregate) declaration of D_802900E0 has "no independent support"
in the ROM.  That claim is refuted below by two OTHER ROM functions, in two OTHER
TUs, whose schedules can only be produced when D_802900E0 is MEM_IN_STRUCT_P.
See the comment on the D_802900E0 declaration.

Score:  nix-shell shell.nix --run "AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <this> landOpPlatAttach '-O2 -G0'"
  -> 1033/1033 FULL MATCH.  (NOTE: with SDK=1 the build is 1050 insns because SDK mode
     assembles the 0.5 double as real ldc1 etc.; SDK=1 is the wrong assembler for this TU --
     Makefile line for landload.c uses -march=vr4300, i.e. non-SDK.  Both the old 1027
     file and this one go to 1050 under SDK=1, so that score is meaningless here.)

## landOpPlatAttach

Spelling notes for landing in this TU (codegen-neutral, re-scored 1033/1033):
 - memcpy/sprintf are this file's names for 0x801D211C/0x801D2150
   (linker_scripts/symbol_addrs.txt); same prototypes as before.
 - PlatSpin's 0x04 member is the Axes4 union, so the "[0] = 1" store
   is spelled .b[0].
 - gLandRestCount is used as the plain s16 scalar it is (see its declaration:
   the ROM's ++ needs the variable itself as the lvalue, not a cast deref).
 - The level and the byte at 0x801E7534 are read as members of the
   game-state record, gGameState[0].level / .unk04. The lb of the level
   has to stay BELOW "sw $zero,4($v0)" (plat->unk54->unk04.x = 0): sched.c's
   true_dependence exempts a plain fixed-address load from a varying
   struct store, so a bare `s8` scalar is hoisted over it; a member is
   MEM_IN_STRUCT_P and is not. This file used to get that from a byte
   array laid over the record (`s8 gGameState[]`, [1] and [4]); the real
   members give the same bytes. The "< 8" test is an UNSIGNED compare in
   the ROM (0x80186F34: lbu + sltiu 8), hence the (u8) cast; "== 0x29"
   needs the sign-extended lb (0x80187060), hence none.
 - The 0x802900E0 store is "gPlayer.unk508 = plat", a member (the
   measurement is above, after buzzerAdd's prototype).
