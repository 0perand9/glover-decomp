# Matching notes: src/game/nme.c
The measurements and history that used to stand in the source's comments, moved here verbatim by the 2026-12-10 refactor (feat/clean-enemies). Each section is headed by the definition the comment stood above; the source keeps a one-line pointer where the construct needs one.

## The file header (before the refactor)

```
/*
 * nme.c -- vram 0x80191120-0x80197360, 35 functions, 25152 bytes.
 *
 * Object 5 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 41, ROM 0xAA50..0xB480
 * (vram 0x80109A50..0x8010A480), and glover.yaml declares it as this file's
 * `.rodata` subsegment, cut pair to pair.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.  The run opens with the pair and
 * the model file names of this file's table gNmeModelNames (0x80109A74..
 * 0x80109D04, referenced by no code), then holds each function's literals in
 * function order: strings are cc1's (one copy per file, in the chunk of the
 * first function that names it), floats and doubles were pooled by the period
 * assembler in first-use order with no alignment and no merging, which is why
 * most of the doubles sit at 4 mod 8.  So the C writes plain literals.
 *
 * LOWER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114.
 *
 * UPPER SEAM 0x80197360.  PAD -- two zero words at 0x80197358 and 0x8019735C. This is NOT
  check_boundaries' SLOT case: nmeSpinParticles's "jr $ra" is at
  0x80197354 and its delay slot is the nop at 0x80197358, so the word at
  0x8019735C is a second zero word that no delay slot can account for.
  check_boundaries.py: PAD, proof.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 */
```

## /* A surface an actor is touching: its normal firs

```
/* The sub-objects Nme's pointer block reaches, same partial recovery as
 * src/game/nmetype.c's.  They are the actor record's (include/nme.h
 * declares the tags and says which hangs where), so each is defined under
 * its tag and the two actors gPlayerActor and gBall reach the same types.
 * ActBeh is 0x50 bytes: nmeChangeType below sets
 * unkD0 = &gActBeh[i] and the ROM's index math is i*5*16. */
```

## /* nmeFreeMdlNode's tree node -- a different objec

```
/* The record an enemy's unkDC points to; only its
 * +0x08 word is ever written (nmeReleaseBall's 0x29 block, via the sw pair at
 * 0xDC/0xE0), and the 8-byte lead-in before it is forced by that store's
 * address, exactly as ActSkel/ActBeh/ActStats/ActCol are typed by their own accessors. */
```

## /* Both sizes come from nmeCopyMdlNode's own alloc

```
/* nmeFreeMdlNode's tree node -- a different object from Nme: it is walked
 * recursively through two child pointers and has an inline array of element
 * pointers between them. */
```

## /* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, 

```
/* Both sizes come from nmeCopyMdlNode's own allocate-and-copy: it asks
 * jalloc for 0x40 bytes and copies 0x40, and 0x18 for each element
 * (MdlSpr, include/draw.h, which is word-aligned: as a bare u8[0x18] cc1 copies
 * it with lwl/lwr/swl/swr pairs, twelve instructions too many). */
```

## gNmeTypeCounts

```
/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802996A8,
 * 0x8029F0E8), in the order include/nme.h declares them (address
 * order; COMM_IN_ORDER keeps it). The byte per model (nmeClearTypeCounts clears
 * [0..58]), the 4-byte pointer behind it on the ladder, and the enemies:
 * thirty records of 0x300 by extent, 0x802996E8 + 30 * 0x300 = 0x8029F0E8,
 * eight bytes short of the next referenced word, and the loop over each
 * enemy's routines in src/game/game.c runs to gNmeCount. Every member
 * other files reach at fixed addresses (levelcode.c, nmetype.c, ...)
 * falls inside one of the thirty (notes/DATA_HIGH_EXTENTS.md). */
```

## nmeAddEffectTime

```
/* The 25 words behind gPlayer (src/game/game.c zeroes exactly
 * that). */
```

## atan2Table

```
/* s32 and not s16: nmePickWanderPoint passes a trunc.w.s result straight into $a0
 * with no sign-extending sll/sra pair, which an s16 parameter would have
 * forced.  src/game/screen.c and src/game/nmetype.c declare it s16 and
 * match only because their call sites pass constants. */
```

## gNmeGaribGroup

```
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFDD0,
 * 0x801F01A4), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of the definitions from here to sNmeSpinPeriod is the
 * layout; the model-name table gNmeModelNames sits in the middle of it.
 *
 * The group the next garib an enemy drops is put in (nmeKill);
 * src/game/landload.c clears it when a level is loaded. */
```

## gNmeTypes

```
/* Twelve bytes per enemy type, from 0x801EFDE4: the flags its unk198 starts
 * with (nmeLoadType reads the word at 0x801EFDE4 off type*12: the
 * `lui $at` / `lw $v0,%lo(gNmeTypes)($at)` pairs at 0x80191B3C and
 * 0x80191B5C), its scale (nmePlace and nmeUpdateFrogged read
 * the float at 0x801EFDE8 the same way) and a word nmeKill hands to
 * scoreAdd when one dies (0x801EFDEC).  Three addresses one stride
 * apart, so one table of three-member records.
 * Fifty-nine, one per model name of gNmeModelNames below (the names are in the
 * comments): 59 * 12 bytes from 0x801EFDE4 end exactly at 0x801F00A8.
 * Other files name members as globals of their own: D_801EFDE8 ([i].scale
 * as a Vec3f array, puzzle.c/ball.c/cheat.c), D_801EFE48
 * ([8].scale, bullet.c), D_801F00A0 ([58].scale, player.c and
 * this file's nmeUpdateFrogged); they are offsets in
 * linker_scripts/hardcoded_syms.txt. */
```

## gNmeModelNames

```
/* The enemy model names, indexed by actor kind (nmeCreate and
 * nmeUpdateFrogged below read it; kinds 0..6 have no model of their own and
 * share the placeholder "X"). It is this file's initialised data, the 59
 * words at 0x801F00A8 (this object's .data subsegment in glover.yaml), and
 * the ROM says so twice: the 53 distinct strings sit directly behind this
 * file's rcsid pair, ahead of the first function's literals, which is where
 * cc1 writes the strings of a file-scope initialiser; and they sit in REVERSE
 * table order with the seven "X" sharing one copy ("nmefrog.ndo" first at
 * 0x80109A74, "X" last at 0x80109D00), which is the order cc1 gives the
 * strings of one initialiser. Until this was done the pair and the names were
 * one GLOBAL_ASM pragma, D_80109A50, and the table was bytes in the
 * main_data_r18 blob. levplat.c and game.c name elements 28
 * and 31 as globals of their own (D_801F0118, D_801F0124); those two names
 * are offsets from this definition in linker_scripts/hardcoded_syms.txt. */
```

## nmeCopyMdlNode

```
/* The deep-copy counterpart of nmeFreeMdlNode below, and it uses the same
 * "pp = &dst->unk2C; pp += i;" two-assignment idiom for the same reason -- see
 * that function's note.  The 0x40-byte "*dst = *src" comes out as a four-word
 * copy loop rather than straight-line code, which is cc1's movstrsi above its
 * unrolling threshold.
 *
 * `__inline` without `static`: nmeUniqueModel below has this body open-coded,
 * as nmeUpdateFrogged has nmeFreeModel's.
 *
 * The parameter is reused for the copy: `src = node; node = alloc;`.  Out of
 * line that is byte-identical to a separate `dst` local, and it is what
 * nmeUniqueModel requires.  There the ROM carries the node through three
 * registers after the allocation (`move $v1,$s2` / `move $s3,$v1` /
 * `move $a2,$s3`, then `addiu $t0,$a2,0x40`), and every spelling with a
 * separate `dst` builds 132 words for its 134: cse folds the inlined argument
 * copies into one register and forms the copy loop's end pointer from it.
 * Reassigning the parameter takes it out of cse's equivalence class at the
 * allocation, so the chain survives.  releaseMeshNode below has the same
 * habit, a second pointer assigned from the parameter.  notes/history/nearmiss/
 * func_80191284_124of134_LCS.c has the five rounds of spellings that did not. */
```

## nmeClearTypeCounts

```
/* The do/while with the decrement inside the subscript is required: it is what
 * makes cc1 strength-reduce the subscript into the descending pointer the ROM
 * keeps in $v0, stepped in the branch's delay slot. A for loop, a while loop,
 * a separate walking pointer and "do ...; while (--i >= 0)" all give the
 * indexed "lui $at / addu $at,$at,$v0 / sb $zero,0($at)" instead, 2/9. */
```

## /* The body is a separate inline function, and tha

```
/* Three things here are forced by the ROM rather than chosen.
 *
 * (1) The addressable local `p`.  jfree takes the ADDRESS of a
 * pointer, and the ROM stores the incoming argument to vars+0 once while
 * reading n->count, n->unk34 and n->unk38 straight out of $s2.  Taking
 * `&n` instead makes the parameter addressable, and then every dereference
 * goes through the stack slot -- measured, and it also drops $s2 and the
 * 0x30 frame.  So the original had a second pointer variable, assigned the
 * argument and only ever address-taken.
 *
 * (2) `pp = &n->unk2C; pp += i;` and not `pp = &(&n->unk2C)[i]`.  The subscript
 * form expands to n + (i*4 + 44), and loop.c reduces that giv: the .loop dump
 * says "giv at 36 reduced to (reg:SI 90)", which costs a fourth callee-saved
 * register and an `addiu $s3,$s3,4`.  Assigning pp twice per iteration leaves
 * the register set twice in the loop, so it is neither invariant nor a giv,
 * and the ROM's `addiu $s0,$s2,0x2C` / `sll $v0,$s1,2` / `addu $s0,$s0,$v0`
 * comes out.  Four spellings were measured (when unk2C was declared
 * `Prim *[1]`): the subscript form 22/43, a pointer temp to the element
 * 22/43, the base plus i 22/43, this one 43/43.
 *
 * (3) The redundant `!= 0` guard ahead of the loop is the ROM's `beqz`
 * above the `for`'s own `blez`.
 *
 * The duplicated `addiu $s0,$s2,0x2C` either side of the loop label is one
 * instruction in the pre-reorg code: reorg stole the loop top into the
 * branch's annulled slot, which is what makes the branch `bnel`. */
```

## releaseMeshNode

```
/* The body is a separate inline function, and that is forced by the ROM
 * rather than a tidying choice.  nmeFreeModel below emits this whole body a
 * second time, so it was shared source; and in nmeFreeModel the ROM loads
 * the node into $s0 and then copies it to $s2, with every body reference
 * going through $s2 and $s0 dying immediately.  That copy is an inlined
 * function's PARAMETER pseudo: writing the body out again with a local
 * `n` coalesces the two and loses it, 57/62.  Called through the helper it is
 * 62/62, and nmeFreeMdlNode itself stays 43/43 either way.
 *
 * It cannot be `static __inline void nmeFreeMdlNode()` used directly, because
 * nmeUpdateFrogged calls nmeFreeMdlNode out of line four times and gcc 2.7 makes
 * the inline decision per function, not per call site.  So the original had a
 * global recursive entry point wrapping an inline body.  Both names here and
 * the struct names are ours; the ROM carries none. */
```

## nmeFreeModel

```
/* `__inline` without `static`: nmeUpdateFrogged has this body open-coded twice.
 *
 * No intermediate `MdlNode *n` local: naming one makes its pseudo coalesce
 * with the inlined parameter and the ROM's "addu $s2,$s0,$zero" disappears
 * (57/62).  Reading o->unkC8->unk0C straight into the call keeps three
 * pseudos -- the cse'd o->unkC8 in a caller-saved $v0, the loaded node in
 * $s0, and the inline's parameter in $s2 -- which is what the ROM has. */
```

## nmeCreate

```
/* arg0 and arg4 are s32, and the ROM says so twice: with either declared s16
 * cc1 inserts a sign-extending "sll 16 / sra 16" pair -- for arg0 ahead of the
 * gNmeModelNames index, for arg4 ahead of the store into nmePlace's fifth
 * argument slot -- and neither pair is in the ROM.  src/game/landload.c
 * declares this function "nmeCreate(s16 arg0, ..., s16 arg4, ...)" and is
 * byte-exact at its own call sites, which pass values already in range; the
 * definition is what discriminates.  Fixing the two types also settled the
 * $s1/$s2 assignment, which had been swapped.
 *
 * "o->unkD4->unk02 = gNmeCount++" and not two statements: stores never
 * reorder in sched1, so the ROM's order -- gNmeCount stored BEFORE
 * unkD4->unk02 -- is source order, and the separate-statement spelling stores
 * the field first. */
```

## nmePlace

```
/* Puts an enemy (back) at a position as type arg6: stops a type 9's two
 * sounds, resets what nmeUpdateFrogged undoes if flag 0x10 was up, takes the
 * type's behaviour record and scale, records the position as its home
 * (unk1D8) and its first target (unk17C), and starts its program.  arg5 is a
 * heading, or -1.0f for "none": with a heading, or for an enemy that has
 * been set up before (unk022), nmeLoadType loads the type.
 *
 * Two pointers again, as in nmeTurnToward, and for the same measured reason:
 * the ROM has `addu $s1,$s0,$zero` and reaches unkD0, the scale, the
 * position, unk078.y / unk084.y and the unk022 store through $s1, everything else
 * through $s0.  With one pointer the function is 150 words for 152.
 *
 * Statement order the ROM decided: the scale chain is written AHEAD of the
 * unkD0 store although the ROM stores unkD0 first (the other order pins the
 * gNmeTypes load behind the store, 145/152 LCS), and each position store is
 * a chain with the home copy innermost.  The countdown loop is byte-identical
 * as `do { ...[i--] = 0; } while (i >= 0)`. */
```

## #define VEC_ZERO(v) ((v)->x = (v)->y = (v)->z = 0.

```
/* Zeroing a vector through its address.  The game's vector operations are
 * macros that take addresses (src/game/input.c and src/game/actor.c
 * have others), and nmeCheckBlocked shows this one: written on the address,
 * `&o->unk058` is a pseudo of its own ahead of the three stores.  cse folds
 * the stores back to 0x58/0x5C/0x60 off `o` and hands the pseudo to the next
 * `&o->unk058` it meets, vecXZAddTo's argument in the other arm of an
 * `if`; with a label between its set and that use loop.c hoists it instead
 * of substituting it, which is the `addiu $a0,$s1,0x58` in that function's
 * loop pre-header.  On plain members there is no such pseudo and the address
 * is formed at the call (156 of 166 on an LCS).
 * The other four zeroings in this file are byte-identical either way
 * (measured one at a time and together) and use it so the file has one
 * spelling. */
```

## nmeLoadType

```
/* Sets an enemy up as a type: the defaults every type gets, then the type's
 * own collision records, the model nodes those records follow, its sounds
 * and its turning and hovering numbers, and last the records flagged 0x10
 * are put at the enemy's position.  The cases stand in the ROM's order of
 * address, which is the order cc1 met them in; 8, 13, 14, 29, 42, 43, 45,
 * 46, 47, 50 and 52 go straight to the common exit and 6, 23, 56 and 57 are
 * not named at all (the table sends them to the message).
 *
 * What the ROM decides here:
 *  - `o` and `p` are two variables for one pointer: $s1 is the argument and
 *    $s2 its copy (0x80191A04, 0x80191A0C), and each statement below reads
 *    through the one the ROM uses.  In case 39 $s1 is free behind
 *    `o->unkD4` and takes the constant 0x17 (0x80192C04).  All through `o`
 *    the function is 1375 words for 1380.
 *  - `n` is a variable that more than one case uses.  The last statement of
 *    case 38 copies mdlFindNode's result out of $v0 (0x80192EA0); written
 *    on the call's value, or with a variable no other block mentions, the
 *    load takes $v1 and the copy is gone (1379 words).  Three spellings are
 *    byte-identical: `n` in case 30 and there, `n` in every `->unk3C` line
 *    and there, and `n` in all of them, which is the one kept.  NOT decided
 *    beyond "somewhere else too".
 *  - Hit.flags is a signed short (see the struct).
 *  - `x.unk18 = x.unk1C = v;` is one statement where the ROM stores twice off
 *    one load of unkD8 and two where it loads again (case 11, 0x801921B0),
 *    and the order of the two stores gives which member is on the left.
 *    Case 26's `[2].unk1C = [1].unk18 = 1.0f` is the ROM's (0x80192074 stores
 *    +0x94, 0x80192078 +0xBC) and looks like a slip for record 2's own pair.
 *  - Cases 51 and 53 are two bodies with the same text (0x80192554 and
 *    0x80192564); under one pair of labels the function is 1376 words.
 *  - The head's two tests are if/else statements with the arms this way
 *    round: `p->unkD4->unk08 = !(...)` is 1374 words, a conditional
 *    expression for unk198 1372, the arms of the unk08 test exchanged
 *    1380 words with three out of place, and the clamp of unk070 as an
 *    if/else 1379.
 *  - Case 10 adds the double 0.1 (cvt.d.s / add.d at 0x80192254); 0.1f is
 *    1375 words.  Case 44's 1/15 is the float 0x3D888889, which no decimal
 *    shorter than 0.06666667 gives.
 *  - `name` is 9 to 16 bytes: the frame is 0x50 with any of those, 0x48
 *    with 8 and 0x58 with 20. */
```

## nmeCheckBlocked

```
/* An enemy on the move looks 20 units ahead along its horizontal velocity.
 * If the ground there (findFloor) is outside the band unk1C4..unk1C8 it
 * stops; if one of the four surfaces it is touching is steeper than 0.8 it
 * stops and is pushed off along that surface's normal (type 0x1C: twice the
 * normal; the others: the normal added to the velocity by vecXZAddTo).
 * When either happened it turns round (its heading + pi when it was heading
 * within pi/2 of where it faces) and arms a 0x1E-frame hold-off in unk194.
 * Returns whether it did.
 *
 * The loop's VEC_ZERO is what the ROM decides here (see the macro): it has
 * vecXZAddTo's first argument formed once ahead of the loop
 * (`addiu $a0,$s1,0x58` at 0x801930AC) and none at the call (0x80193158).
 * What was built for that argument, LCS / in place of 166 unless a length
 * is given:
 *   the zeroing in the loop on plain members                156 / 118
 *   VEC_ZERO in the loop                                    166 / 166
 *   VEC_ZERO at the first zeroing only                      156 / 118
 *   `*(&o->unk058) = v;` or `v = *(&o->unk058);`            156 / 118
 *   `Vec3f *vel = &o->unk058;` for the call, set
 *     ahead of the `for`                                    163 / 159
 *     in its declaration (and used for everything)    155 (145), 169 words
 *     ahead of the unk188 test, or of the first copy  153, 168; 156, 167
 *   `for (i = 0, vel = &o->unk058; i < 4; i++)`             165 / 162
 * The unk194 test is the enclosing `if` (an early return is 153), and
 * `hit = 1; break;` is written once behind both arms (131..150 otherwise).
 * The pooled doubles are pi/2 and pi to ten figures. */
```

## nmeMoveTo

```
/* One frame of flying towards `pos`: nmeMoveToXZ's counterpart for the
 * enemies that move in three dimensions (unkD4->unk08 == 1), with the same
 * flags and the same return.  It brakes inside 1.3 times `dist` in
 * proportion to the distance left, slows to 0.8 when it has more than a
 * sixth of a turn still to make, and a type 0x12 only moves during frames
 * 103..134 of animation 0xF, or during animation 9.
 *
 * Spellings the ROM decided:
 *  - `p` and `o` as in nmeMoveToXZ; here `o` also carries the second type
 *    test (0x8019346C reads 0x20 off $s3).
 *  - The braking factor is written out as `d / lim` at each of its three
 *    uses.  cse makes one division of it either way, but held in a variable
 *    the distance has to leave $f0 for it (`mov.s $f12,$f0`, 270 words; the
 *    same with `d` or `t` reused for it).  A scaling macro given the
 *    expression would look like this.
 *  - pi/3 is `3.141592654 / 3.0`: the pool has 0x3FF0C1523836D8E0, which is
 *    that quotient and no shorter decimal.
 *  - The last assignment is one conditional expression: the ROM stores in
 *    both arms (bc1fl with the zero's store in the slot). */
```

## nmeMoveToXZ

```
/* One frame of walking towards `pos`; returns 1 when the enemy is within
 * `dist` of it (and halves its speed) or when nmeCheckBlocked has turned it
 * back, 0 while it is still on its way.  Flag 1 heads it at the target at
 * its type's speed (unkD0->unk04; flag 0x1000 keeps its facing), flag 2
 * adds the pull as an acceleration instead, until the speed reaches
 * unkD0->unk0C, and flag 0x2000 banks it into the turn (unk084.z) by the
 * difference between where it faces and where it is heading.
 *
 * `p` again (see nmeTurnToward): the ROM copies the argument to $s0 and uses
 * that for everything but the one read of unk1A8, which goes through $s4.
 * Written through one pointer, either one, it is 171 words for 175. */
```

## nmeAnimDust

```
/* The start of an instruction whose first operand is a flag word: on its
 * first frame (unk178 == 0) it starts animation 0xE if bit 1 is set and then,
 * unless the instruction's own flags have 0x4000, animation 5 with the byte
 * of operand +0x1C; bit 2 clears unkDC->unk08 first and passes 1 instead of
 * 0.  Bit 0 throws up dust (pclRingScaled) for the first five frames, with a
 * sound on the third.  Type 0x2B halves its velocity every frame.
 *
 * animPlay's third and fourth parameters are u8: the callee masks both
 * with `andi 0xFF` (0x801339CC, 0x80133A2C), and it is what turns the s32
 * operand passed here into the ROM's `lbu 0x103`.  The three identical tails
 * are cross-jumping again; each call is written where it happens. */
```

## nmeTurnToward

```
/* Two pointer variables, and the ROM requires both.  The object arrives in
 * $a0 and is carried in TWO callee-saved registers for the whole function:
 *
 *     addu $s1, $a0, $zero     ; `o`, the parameter
 *     addu $s0, $s1, $zero     ; `p`, a copy of it
 *
 * Exactly the two if-TESTS of the middle block (0x100, and the second 0x25C)
 * address through $s1; every other reference -- 0x10C, the first 0x25C, the
 * animPlay argument, 0x34/0x38/0x3C, both 0x88 stores, the return's
 * 0x88/0x7C -- goes through $s0.  Measured, not assumed (scratch sweep, 2026-10-30):
 *   - one pointer throughout (either name): 66 insn, the copy is coalesced
 *     away and $s2 disappears with it (53/70 LCS);
 *   - `p` everywhere and `o` on any SINGLE use: 59-60/70, or 1-3/70 for
 *     the block-1 / 0x7C uses -- both middle tests must be `o`, nothing else;
 *   - the four natural inline-helper splits (block 1, then-body, else-body,
 *     return expression), all 16 subsets, `static __inline` with `o` passed
 *     straight in: every one coalesces to 66 insn -- an inline parameter only
 *     survives as its own pseudo when the argument is a computed expression
 *     (nmeFreeModel's case), not a plain parameter;
 *   - block-scoped `Nme *p = o;` per statement group: coalesced, 66 insn.
 * So no tidier spelling reproduces the register split; this one is 70/70.
 * Why it is correct and not merely allocator-fitting: two live user pseudos
 * across every call is the ONLY way gcc 2.7 keeps a reg-reg copy of a
 * parameter (there is no copy-coalescing in global-alloc when both are live),
 * and the per-use sweep shows the ROM's register for each reference is fixed
 * by which name the source used there.
 *
 * `d` is written and never read: gcc 2.7 keeps stack-MEM stores to a local
 * aggregate, which is why the three swc1 survive while the same values stay
 * in $f12/$f14 for atan2Table.  0x7C and 0x88 are unk078.y and unk084.y.
 * The compare is in double against 0.1, hence cvt.d.s + c.lt.d.
 *
 * `__inline` without `static`, because the ROM has this function twice: here
 * and open-coded at the end of nmeFacePlayer.  The open-coded copy is also
 * what decides the two return statements: with `return f() < 0.1;` this copy
 * is the same 70 words and nmeFacePlayer's ends "bc1t / li 1 / move 0" where
 * the ROM has "bc1f / move 0 / li 1" (110/113). */
```

## nmePickWanderPoint

```
/* `r` has to be a named local rather than "(f32)o->unkE4.instr.unk1C.i" written inside the
 * loop condition: as an expression cc1 keeps the converted value in a
 * caller-saved register and recomputes it, and the function comes out four
 * instructions short -- exactly the $f20/$f21 save/restore pair and the 8
 * bytes of frame they need.  A variable makes the quantity live across the
 * three calls, which is what puts it in a callee-saved $f20.  It is a value
 * that is read, not a construct added for the allocator.
 *
 * `p` is declared before `s` because the ROM puts it at frame-vars offset 0:
 * a 12-byte Vec3f rounded to 16 at 0x10, then the 24-byte Box at 0x20, over
 * a 16-byte argument area.
 *
 * `__inline` without `static`: nothing calls this copy, and the ROM has the
 * whole body open-coded in nmeWander at 0x80193E78..0x80193F74 (there
 * the two locals sit at 0x18 and 0x28, over that function's 24-byte argument
 * area).  This copy is 77/77 with or without the keyword. */
```

## nmeWander

```
/* The wandering instruction.  While its timer runs (unk178 > 0) the enemy
 * flies or walks to the point it picked, 20 above its unk074; on the frame
 * the timer starts it takes up its walking animation instead.  When it
 * starts, or when it has arrived, it picks a new point in the instruction's
 * area (nmePickWanderPoint, open-coded here), and a type 0x18 that has arrived
 * restarts its program.
 *
 * `p` once more: the ROM copies the argument to $s2 and uses the copy for
 * exactly one read, the type test at 0x80193F80; through `o` the function is
 * 151 words for 154.
 *
 * `r` is read unassigned on one path, and that is the ROM's (kept under the
 * owner's standing decision; see the note above nmeFacePlayer).  `r` is
 * $s1.  The path: 0x80193D94 `blez $v0,0x80193DE0` (the timer is not
 * running), 0x80193DE8 `bnez $v0,0x80193E60` (flag 0x4000 set), then
 * 0x80193E64 `sltu $v1,$zero,$s1`.  The stores it skips are the two
 * `addu $s1,$v0,$zero` at 0x80193DC4 and 0x80193DDC and the
 * `addu $s1,$zero,$zero` at 0x80193DF8, which sits in the delay slot of the
 * branch AFTER the one that leaves.  In C the read only happens when the
 * timer is negative (`unk178 == 0 ||` short-circuits at zero); the machine
 * code reads the register whenever the path is taken.  Assignments built,
 * against 154:
 *   `s32 r = 0;` and none in the arm                154 built, 105 in place
 *   `else { r = 0; if (!(flags & 0x4000)) {...} }`  154 built, 138 in place */
```

## nmeFacePlayer

```
/* THE FOUR INSTRUCTIONS THAT TAKE A PLAYER, AND THE BUG THEY SHARE.
 *
 * nmeFacePlayer, nmeFollowPlayer, nmeFleePlayer and nmeCharge each choose
 * a target from the instruction's flags: the player (0x40), the ball (0x80)
 * or the nearer of the two (0x100).  With none of the three set each prints
 * "NME_xxx:error no player specified" -- and then carries on into the code
 * that uses `target`, which nothing has assigned.  That is the game's bug,
 * written four times, and the message is its own witness.  It is kept as
 * the ROM has it under the owner's standing decision that an unassigned
 * read the ROM itself performs is recovered source (as `pick` in
 * playerStateUpdate and `sp50` in camSwing).
 *
 * What makes it the ROM's and not a spelling: on the error path the register
 * that holds `target` is read and no instruction on that path writes it.
 * Each function's comment gives the path, the read, the stores the path
 * skips, and what an assignment costs at each place one could stand
 * (rcmp.py, relocations resolved; "built" is the word count against the
 * ROM's).
 *
 * NME_FACEPLAYER: nmeTurnToward with the target's position.
 *
 * `target` is $s1.  The path: 0x80193FEC and 0x80193FF8 (neither 0x40 nor
 * 0x80), 0x80194010 `beqz $v0,0x80194064` (not 0x100), 0x80194064..80 (the
 * message; the one register written is `addu $s0,$s2,$zero`), then
 * 0x80194084 on, where 0x801940C0 reads `lwc1 $f12,0x0($s1)`.  The stores
 * that path skips are the three `lui/addiu $s1` at 0x80194000, 0x8019402C
 * and 0x80194054.  Assignments built, against 113:
 *   `Vec3f *target = NULL;`                         114 built, 111 LCS
 *   `target = NULL;` after the message              114 built, 112 LCS
 *   `target = &gPlayerActor.pos;` after the message 114 built, 108 LCS
 *   `return 0;` after the message                   114 built, 103 LCS */
```

## nmeFollowPlayer

```
/* NME_FOLLOWPLAYER: walk (nmeMoveToXZ) or, for an enemy whose unkD4->unk08
 * is 1, fly (nmeMoveTo) to the target's position plus the instruction's
 * offset.  The target is the player (flag 0x40), the ball (0x80) or the
 * nearer of the two (0x100); it gives up, returning 0, while the player or
 * the ball is in a state that cannot be followed, and when the enemy has a
 * home box (unk1AC, a size above zero) that the target is outside.
 *
 * Two things here are the ROM's and one is not:
 *  - `in` is a variable.  The ROM keeps o+0xE4 in $s2 from the top and reads
 *    the operands off it; with o->unkE4.instr written out at each use the
 *    function is 111 words for 114 (97/114 LCS).
 *  - The two "cannot be followed" tests are written in both places they
 *    apply; cross-jumping merges them, as it does the stores to `target`.
 *  - NOT decided: `r`.  "if (..) return f(); else return g();" in the form
 *    "if (!=) return g(); return f();" is byte-identical; the plain
 *    "if (==) return f(); return g();" puts the calls the other way round
 *    (111/114).  The result variable keeps the if/else its two siblings
 *    have.
 *
 * The unassigned read (see the note above nmeFacePlayer): `target` is $s0.
 * The path: 0x801941D0 `beqz $v0,0x80194274` (none of the three flags),
 * 0x80194274..90 (the message; nothing written but $a0, $a1 and $v0), then
 * 0x80194294 on, where 0x801942AC hands `addu $a1,$s0,$zero` to
 * boxContains and 0x801942BC reads `lwc1 $f0,0x0($s0)`.  The stores it
 * skips are the `lui/addiu $s0` at 0x80194240 and 0x80194264.  Assignments
 * built, against 114:
 *   `Vec3f *target = NULL;`                         115 built
 *   `target = NULL;` after the message              113 built, 111 LCS
 *   `target = &gPlayerActor.pos;` after the message 127 built, 107 LCS
 *   `return 0;` after the message                   115 built, 112 LCS */
```

## nmeFleePlayer

```
/* NME_FLEEPLAYER: head for a point 256 times as far from the target as the
 * enemy is now, on the far side, until the horizontal distance exceeds the
 * instruction's first operand (an int here); returns 1 once it does.
 * `in` is required as in nmeFollowPlayer (122 words for 125 without).
 *
 * The unassigned read (see the note above nmeFacePlayer): `target` is $s1.
 * The path: 0x801943A8 `beqz $v0,0x801943FC` (none of the three flags),
 * 0x801943FC..0x80194418 (the message; sprintf's delay slot is a nop), then
 * 0x8019441C on, where 0x80194420 reads `lwc1 $f0,0x0($s1)`.  The stores it
 * skips are the `lui/addiu $s1` at 0x80194398, 0x801943C4 and 0x801943EC.
 * Assignments built, against 125:
 *   `Vec3f *target = NULL;`                         126 built
 *   `target = NULL;` after the message              125 built, 124 in place:
 *                                the store fills the delay slot the ROM has empty
 *   `target = &gPlayerActor.pos;` after the message 125 built, 109 in place
 *   `return 0;` after the message                   125 built, 97 in place */
```

## nmeCharge

```
/* NME_CHARGE: on the instruction's first frame, and again whenever
 * actorFacesPoint says the way to the target is not clear, aim at a point far
 * beyond the target (unk17C) and keep heading for it; once the way is clear
 * on a later frame the aim is frozen (unk188).
 *
 * Two pointers to one address, and the ROM has both: `addiu $s5,$s2,0xE4`
 * and `addu $s3,$s5,$zero`, with the instruction's flags read off $s5 and
 * unk178 / unk17C / unk188 off $s3.  One pointer for both is 128 words for
 * 131 whichever it is, and neither is 125.  That $s3 reaches +0x178 from
 * o+0xE4 is what shows the enemy's state to be one object based there.
 *
 * The unassigned read (see the note above nmeFacePlayer): `target` is $s1.
 * The path: 0x801945A4 `beqz $v0,0x801945F8` (none of the three flags),
 * 0x801945F8..0x80194614 (the message; sprintf's delay slot is a nop), then
 * 0x80194618 on, where 0x80194634 hands `addu $a1,$s1,$zero` to
 * actorFacesPoint and 0x80194654 reads `lwc1 $f0,0x0($s1)`.  The stores it
 * skips are the `lui/addiu $s1` at 0x80194594, 0x801945C0 and 0x801945E8.
 * Assignments built, against 131:
 *   `Vec3f *target = NULL;`                         132 built
 *   `target = NULL;` after the message              131 built, 130 in place:
 *                                the store fills the delay slot the ROM has empty
 *   `target = &gPlayerActor.pos;` after the message 131 built, 115 in place
 *   `return;` after the message                     131 built, 103 in place */
```

## nmeJump

```
/* The three-store block at the bottom is in source order 058, 060, 05C even
 * though the ROM EMITS 05C, 058, 060.  sched1 reordered the stores: gcc 2.7's
 * memrefs_conflict_p proves three struct MEMs at distinct constant offsets off
 * one base cannot overlap, so they carry no dependency on each other and the
 * scheduler is free to move them.  All six orders were measured -- 93/93 for
 * this one, 89/93 for three of the others, 86/93 for the last two.  This is a
 * counter-example to the "stores never reorder among themselves in sched1"
 * rule in tools/MATCHING_GUIDE.md: that holds only where the addresses cannot
 * be distinguished.
 *
 * `d` is read unassigned when flag 0x800000 comes with neither 0x40 nor
 * 0x80, and that is the ROM's (kept under the owner's standing decision; see
 * the note above nmeFacePlayer).  `d` is $f20.  The path: 0x80194824
 * `beqz $v0,0x80194840` (0x80 clear, 0x40 found clear just before), then
 * 0x80194848 `c.lt.s $f20,$f0`.  The one store of $f20 in the function is
 * `mov.s $f20,$f0` at 0x8019483C, behind the call both flagged arms share,
 * and the path skips it.  The original evidently relied on one of the two
 * flags always accompanying 0x800000.  Assignments built, against 93:
 *   `f32 d = 0.0f;`                          93 built, 82 in place
 *   `else { d = 0.0f; }` as a third arm      91 built
 *   `else { return; }` as a third arm        89 built
 *
 * 50.0f reaches actorAccelForward as a bare `lui $a2,0x4248`, not a pooled load:
 * an f32 argument past the first two goes in a GPR as a word under o32. */
```

## nmeOrbit

```
/* The circling instruction: the enemy's target (unk17C) is a point at the
 * instruction's radius (operand +0x1C) from its centre (+4..+0xC), carried
 * round by the angle unk18C about the axis flags 8 / 0x10 / 0x20 choose, and
 * it flies or walks after it.  While it keeps within 20 units of the point
 * the angle advances by speed * k / radius a frame (backwards with flag
 * 0x400), and unk084 / unk078 are set so that it faces along the circle;
 * when it has fallen behind, it stops banking and makes straight for the
 * point (flags 0x200 and 0x1000 are dropped for that frame).
 *
 * `ai` and `in` are both o+0xE4, as in nmeCharge: $s1 for the state
 * (unk178 after the first test, unk17C, the two angles, unk196 and, once,
 * the instruction's flags), its copy $s2 for the operands.  The first-frame
 * block is written through `o`; that is where the ROM has 0x25C($s0),
 * 0x10C($s0) and 0x270/0x274($s0).  The three 1.0f are three literals: the
 * pool has three (0x8010A2B0..B8). */
```

## nmeTypeAction

```
/* NOT a switch, and that is proved rather than guessed.  The ROM dispatches
 * "beq x,25" / "slti x,26 + bnez" / "bne x,26", i.e. an equality test against
 * 25 followed by a LOW-BOUND test against 26.  gcc 2.7.2.3's emit_case_nodes
 * (stmt.c:5600) emits a case node's own equality test BEFORE any bound test it
 * needs, and every bound test compares against that same node's own low/high
 * -- so "beq K" followed by a bound test against K+1 is unreachable from any
 * case tree.  Measured: the two-case switch spelling is 24/26, exactly the
 * "slti + bnez" pair short.  The three explicit comparisons are 26/26.
 *
 * The branch polarity fixes which arm was the "then": gcc's do_jump lays the
 * then-body inline and jumps forward on a false condition, and the ROM has the
 * unk178 path inline with "beq 25" jumping forward to the bulletFire call.
 * So the first test is "!= 25" with the else holding the 25 case; spelling it
 * "== 25" with an else puts the wrong body inline (measured).
 *
 * "o->unk020 >= 26" assembles identically to "> 25"; the bytes do not
 * discriminate and no claim is made about which the original used. */
```

## nmeGrab

```
/* An enemy takes hold of the ball (flag 0x80) or of the player (0x40) at
 * `pos`; arg2 is recorded with it when flag 0x20000 is set, -1 otherwise.
 * First whatever is held already is let go: the player drops the ball if he
 * has it (with a 0.1 nudge along x, and out of state 0x21 through
 * playerSetState(9)), and an enemy holding either drops it (nmeReleaseBall /
 * nmeReleaseGlover).  Nothing happens while gControlMode is 2.
 *
 * Every global here is a member of the object that owns it (the two actor
 * records, the 0x5AC-byte object at 0x8028FBD8, the one at 0x8029F468, the
 * one at 0x8028F9C8); the ROM's `la` + `0(reg)` pairs are the members
 * touched twice in a block, and `&gPlayerActor.vel` comes off
 * `&gPlayerActor.pos` as +0x24.
 *
 * In the drop, the flag clear is written ahead of the nudge: the ROM emits
 * the nudge's loads and the flag's in one run either way, but with the
 * nudge first the `unk2C = NULL` store sinks below them (162/174).
 * gPlayer.unk23 is cleared twice on the ball path; that is the ROM's
 * (0x80194E64 and 0x80194EE0). */
```

## nmeUpdateAll

```
/* Once a frame, over every enemy: keeps its two sounds going, then either
 * runs it (nmeUpdate) or, when it is asleep, only carries its position
 * to the sprites of its model's root node.  An enemy runs when its type has
 * flag 0x200000, when the frame counter is at zero, when it is the one the
 * player is holding, when it is within sqrt(gViewFar^2 + 40000) of the
 * camera's actor gCamEye, or when it is a type 9 with its first sound
 * playing.  Two flags are cleared for the next frame either way.
 *
 * Everything is written off gNmes[i]; there is no pointer to the
 * record.  The ROM keeps i*0x300 in $s0 and adds it to the symbol at each
 * read (`lui $at / addu $at,$at,$s0 / lh %lo(D_80299708)($at)`), which is
 * the array reference; the four walking pointers are loop.c's.  The
 * `count > 0` ahead of the inner loop is the ROM's second `blez`.
 *
 * The inner loop reads the node's first sprite pointer as an ARRAY of
 * 0x18-byte sprites (`unk2C[j]`, the giv steps 0x18), where
 * nmeCopyMdlNode and nmeFreeMdlNode step through `count` pointers stored from
 * +0x2C (`pp = &n->unk2C; pp += i`).  The two agree only for a count of
 * 1; that is the ROM's, at 0x80195148..0x801951A4. */
```

## nmeUpdate

```
/* Runs enemy `idx` for a frame.  A live one (unk022, and not held off by
 * flag 0x100): a type 8 that has come upright restarts its program; the
 * three countdowns in unk1D0 tick and report to nmeEffectEnd when they
 * reach zero; actorUpdate moves it; it is told when the ball hits it
 * (nmeHit); then whichever of the countdowns is running decides what
 * it does -- nmeShrinkRibbons, the 0x3A change (nmeUpdateFrogged), a pair of
 * sparkles over its head, or, with none running, its program
 * (nmeRunAi).  A type 0x1D close under the player picks him up.  A
 * dead one only counts unkD4->unk30 down.
 *
 * Written off gNmes[idx] throughout, like nmeUpdateAll: the ROM
 * recomputes idx * 0x300 after every call and adds it to the member's own
 * address.  Where it wants the record's address it forms it from whichever
 * member address it already has in the block (&...unkE4 - 0xE4 at
 * 0x801952E4, &...effectTime - 0x2B4 at 0x80195324, &...unk034 - 0x34 at
 * 0x801956EC), which is cse relating addresses inside one symbol.
 *
 * The three float tests at the end are three nested `if`s: joined with &&
 * the first two are folded into one flag computation (345/348).  The
 * integer tests ahead of them compile the same joined or nested. */
```

## nmeUpdateFrogged

```
/* Turns an enemy into a type 0x3A and back (flag 0x10 of unk198 says which
 * it is now; unk1D0[2] at 0x32 or more asks for a change).  Either way the
 * model halves in size each frame until it is under 0.001, is swapped --
 * its own model released and gNmeFrogModel's shared one put in its place, or
 * its type's model loaded again -- and then grows back towards the size it
 * should have, half the remaining difference a frame.
 *
 * nmeFreeModel is `__inline`: both swaps have its body open-coded
 * (0x80195844.. with the count at the constant 0x802996E2, i.e.
 * gNmeTypeCounts[0x3A], and 0x80195AE4.. with the type in $s4), each with its
 * own copy of releaseMeshNode's address-taken pointer at 0x18($sp).
 *
 * What the ROM decided:
 *  - The scale is re-read after it is stored (`swc1 $f0,0xBC` /
 *    `lwc1 $f0,0xBC`) wherever another member store lies between in the
 *    source: a store through a pointer forgets every cached struct member in
 *    cse (note_mem_written sets `nonscalar`).  So the three halvings are
 *    three statements followed by a test of unkBC, and growing is
 *    `unkBC = ...; unkC0 = unkBC; unkC4 = unkBC;` -- the first copy still
 *    has the register, the second reloads.
 *  - The four angle zeroes at the end are one chain: the ROM stores them
 *    from one $f0 in the order 0x8C, 0x80, 0x84, 0x78, and the same register
 *    then serves unkD4->unk18 and animPlay's float argument.  As four
 *    statements they are `sw $zero` each (329/336).  Whether unk18 was part
 *    of the chain the ROM does not say; both are byte-identical.
 *  - The two identical "grow" tails are cross-jumped; they are written out
 *    in both arms. */
```

## nmeKill

```
/* An enemy dies.  Its sounds stop; if it was marked to leave a collectible
 * (flag 0x40 of unk198 and not yet 0x80) a "Garib" is made where it stood,
 * in a group created on first use; the ball lets go of it; and it goes out
 * with the effects of its type -- nothing more than a puff and a sound for
 * one that dies as a 0x3A.
 *
 * The switch is on the type and its blocks are in the order the ROM has
 * them, which is the source's (0x27, 0x28, 0x23, then 0x1C falling into 0x25
 * into 0x24 into 9, then the five that only make the sound).  The two
 * `!= 0x1C` tests inside the fall-through are the ROM's: 0x80196188 and
 * 0x801961BC each reload the type and skip.  The types that fall through
 * also take one off enemy 0's unkD4->unk00 and set its unk30 to 0x14: the
 * ROM addresses 0x802997BC absolutely there, twice.
 *
 * Order the ROM decided, each by building the alternatives:
 *  - the Garib's height is stored ahead of `unk0F = 0` (the other order
 *    puts the byte store ahead of the argument set-up, 399/407);
 *  - the three 0xFF are three statements (a chain shares the register
 *    differently, 405/407);
 *  - in the type-9 particle block all 720 orders of the six groups were
 *    built: 26 are byte-identical and they have in common that the four
 *    doublings come first, the 9s come after the bytes and after the
 *    velocity, and the flag is cleared before unk70 is set.  The order
 *    below is one of the 26.
 * The early `return` after the 0x3A case is byte-identical to an if/else. */
```

## nmeReleaseBall

```
/* Lets go of the enemy the player is holding (gBallState.holder): restarts
 * its program if it has one, puts a type-0x29 enemy back on its feet, and
 * gives it at least 0x3C frames (unk164) before ballRelease clears the
 * slot.
 *
 * The ROM loads the slot twice, once for the test and again for the chain,
 * four words where a shared load would be two.  That is what a member of an
 * aggregate gives and a pointer variable of its own does not: declared
 * `extern Nme *D_8029F46C` the function is 63 words whichever way the
 * guard is written (wrapping `if`, early return, a static __inline helper).
 * An earlier spelling got the second load by naming the word twice, as a
 * pointer and as a one-member struct under an alias symbol; the object's
 * real declaration needs neither. */
```

## nmeHitTop

```
/* TWO locals, not one, and that is forced by cross-jumping.  The three arms
 * end in the same three-instruction tail (c.lt.s / bc1tl / mov.s), so if all
 * three write one variable jump.c's do_cross_jump merges all three tails into
 * a single compare site -- 40 instructions against the ROM's 45.  The ROM
 * merges only the first two and keeps a third compare whose value sits in $f2
 * instead of $f0, which is a different pseudo, so the else arm's value was a
 * different variable in the original.  Three block-scoped variables merge
 * nothing and give three sites; this pair is the only shape that gives two.
 *
 * There is NO redundant "count > 0" guard here, unlike nmeFreeMdlNode above:
 * the ROM has a single `blez`, which is the for's own guard on a u8 promoted
 * to int.  Adding the guard costs an extra `beqz` (measured). */
```

## nmeHit

```
/* An enemy's reaction to an event four callers raise (fearBossUpdate,
 * actorCollideActors, playerFootprintUpdate and this file's nmeUpdate, all still
 * assembly), by type: types 0x1E and 0x29 only raise bit 3 of unk198, 0x13
 * does so when unkD8->unk188 is set, 0x1B when it is the record the actor
 * gBall points at through unk2C; everything else with unkD8->unk188 set
 * (and type 0x11 always) clears unk1D0 and calls nmeAddEffectTime, or from type
 * 0x2C up is handed to nmeKill.
 *
 * The three shared tails are cc1's cross-jumping, not gotos: the bit-3 store
 * is written in three arms, the nmeAddEffectTime pair in two, and the table's
 * 0x2B slot points at the default arm's nmeKill call.  Which body of
 * each `if` comes first is the ROM's: with the default's test written
 * "< 0x2C" and case 0x1B's "!=", the calls change places (32/50). */
```

## #define BOLT(from, to)                            

```
/* One bolt between two points, in the base colour with each channel moved
 * by a random amount within +-sNmeRibbonSpread and clamped to a byte.  The ROM has
 * this six times over, open-coded, with the three channels in the same three
 * registers every time ($s1, $s0, $t1); whether the original pasted it or
 * had a macro the bytes cannot say.  It is not an inline function's
 * expansion in any case that can be shown: nothing else in the game reads
 * these globals. */
```

## nmeShrinkRibbons

```
/* A frame of unk1D0[1]'s countdown: the enemy shrinks by 0.94 (its shadow
 * with it, and its collision records' unk1C by 0.96) while bolts run round
 * it -- three spokes, each from a point one unit out to a point 1.5 times
 * the enemy's unk030 out, the first turning about y, the second about x and
 * the third about z at different rates, and three more joining the outer
 * ends.
 *
 * The six points are one array: the ROM has them 12 bytes apart from
 * 0x28($sp), which six separate Vec3f (16 bytes each on this compiler's
 * frame) would not be.  1.0f and 1.5 stay in $f22 and $f20 across the calls
 * without being variables; -fcse-skip-blocks carries them over the clamps'
 * one-instruction arms. */
```

## (a comment above the local declaration of pclRingScaled, about animPlay's parameters)

```
/* arg4 is an f32; src/game/nmetype.c's nmeUpdateMalcom proves it by passing a
 * pooled float constant there.  Every call in this file passes zero, and
 * gcc 2.7's movsf stores a CONST_DOUBLE 0.0 to memory as `sw $0`, so the bytes
 * are the same either way here.  arg2 and arg3 are u8: see nmeAnimDust. */
```

## include/nme.h: struct Nme

```
/* One enemy: an actor, the enemy's own state and two sound slots, 0x300
 * bytes (0x2C8 + 2 * 0x1C exactly); the records of the array at 0x802996E8,
 * which the ROM forms as `lui 0x802A / addiu -0x6918` and reaches the Vec3f
 * at +0x34 off (0x8016F7FC, 0x801700C0). A record's address is compared with
 * an actor pointer (0x801700EC), and the array is indexed with an actor's
 * unkD4->unk02. Eight files had a view.
 *
 * THE SOUND SLOTS ARE NOT INSIDE `ai`: nmeUpdateAll (nme.c)
 * anchors its addresses on &gNmes[0].unk2C8 itself (lui/addiu
 * 0x802999B0); as members of the struct at +0xE4 the anchor is +0xE4 and
 * seven words differ. nmeai.c had them inside its NmeCfg.
 *
 * CHOICE of name: Nme in seven of the eight files (Rec in the other);
 * the ROM's word for the thing is "enemy" ("Found duplicate enemy %s", and
 * the NME of its stream keywords). The members' names are the ones most
 * files used. */
```
