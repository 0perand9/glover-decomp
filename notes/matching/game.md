
# game.c: how it was matched

The measurements and history that used to stand in src/game/game.c's
comments, moved here in refactor step 2 (2026-12-10). Names in the moved
text are today's where rename.py reached them; file-scope variables are
s-prefixed now (gTitleText is sTitleText, ...; notes/names/flow.tsv).

## The object (was the file header)

vram 0x8011C7F0-0x8012ACC0 (0xE4D0 bytes, 48 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.

rodata run 9: 0x80100DC0-0x80101890. First literal 0x80100DE4 (= pair +
0x24), last one referenced from this text range 0x8010188C. Nothing
outside 0x8011C7F0-0x8012ACC0 references into the run, and no function in
this object references outside it. CLAIMED in glover.yaml as a `.rodata`
subsegment at ROM 0x1DC0..0x2890, which is what unblocks any function here
that needs a literal -- and the run also holds this object's three switch
jump tables (jtbl_80100FC0, jtbl_801011D0, jtbl_80101528), so the functions
containing those switches were unreachable until it was claimed.

Only one unit in this file carries rodata bytes of its own: the
unreferenced 0x24-byte $Revision: pair at the head of the run, which
nothing points at, so splat cannot place it by migration and it has to lead
the file by hand. Everything else in the run reaches its address through
`function_owner:` in linker_scripts/symbol_addrs.txt -- thirteen literals
splat's migration leaves behind, either because more than one function
references them or because they are strings and untyped words, which it
does not migrate. Carrying those as standalone GLOBAL_ASM units instead was
tried and is wrong: a standalone unit lands AHEAD of the whole chunk of the
function that follows it, so D_801011B4, whose address falls between
stNewLevel's own D_80101148 and D_801011C8, inserted a four-byte pad at
0x80101148 and shifted 109 bytes of strings. See that file for the
derivation of each owner.

LOWER boundary 0x8011C7F0 -- PAD. The RSP boot blob ends at 0x8011C7EC with one zero word of padding.
That word is NOT a delay slot -- 0x8011C7E4 is a `j` and 0x8011C7E8 is
its slot -- so check_boundaries.py's SLOT caveat does not apply.
Independently, the blob's end address is spelled out by matching C: see
levplat.c's upper-seam note.

UPPER boundary 0x8012ACC0 -- FILL. jr $ra at 0x8012ACB0, delay slot 0x8012ACB4, then two words at
0x8012ACB8 reading "INK 4.20" -- the LINK 4.20 version banner of the
Windows-hosted linker that laid this fill.

The largest object in the blob: 0xE4D0 bytes, 48 functions. Run 9 is
correspondingly the largest run at 0xAD0 bytes and 416 distinct
literals, of which 374 are referenced from this text range.

Three findings here generalise beyond this file:

  - A NON-STATIC `__inline` function emits both copies and they are NOT
    identical. expand_inline_function skips expand_expr's force_reg of a
    COMPONENT_REF's constant address, so the inlined copy keeps the
    symbolic form and costs an extra word, and its locals get stack slots
    of their own rather than reusing the caller's. freeScn went
    76/126 to 126/126 on that alone. If a stretch of a function looks like
    a verbatim copy of a sibling AND the frame is bigger than the locals
    explain, suspect an inlined call -- the two symptoms have one cause.
  - A chain of `if (x == k) return c;` statements followed by a value
    return puts the cross-jumped tail blocks in the wrong ORDER; cc1's own
    assembly shows the merged block placed after the value block. One
    `if/else if/.../else` chain assigning a single result variable fixes
    it (gameModeHasWorld, 11/18 to 18/18). And the single result variable is
    often required outright, where the ROM zeroes an accumulator in a
    branch's delay slot and returns it (levelIsBonus, 18/26 to 26/26).
    But do NOT collapse equality tests into one ||/&& chain when their
    constants are ADJACENT: fold's build_range_check merges them into one
    range test, so separate `beq`s mean separate tests in the source.
  - A standalone `D_*` GLOBAL_ASM unit lands AHEAD of the whole chunk of
    the function after it, so it is only correct for a literal below that
    function's own range. Use `function_owner:` for anything inside it.

## The .bss

THIS OBJECT'S .bss, vram 0x801F7D90..0x801F95BC, defined here at the top of
the file (notes/code_8011C7F0_DATA.md). The block is one list in the order
the file FIRST DECLARES its variables, and eight of them are `static`,
which a header cannot declare ahead of the definition; so it stands above
every other declaration of them, include/game.h included. Since the
follow-up round (2026-12-10) include/game.h declares all twelve globals of
the block, in definition order (var.py bss), below it.
The Slide type gEolSlides needs here is in include/screen.h (driver's
ruling, 2026-12-10: a header game.c includes above the block).

WHICH ARE static, and why: notes/BSS_ALIGNMENT.md. A global of eight bytes
or more lands on 8; a static on the largest power of two dividing its size,
at most 4. The eight below each sit at 4 mod 8 directly behind the end of
the object before it, which only a static's alignment allows, and each is
used by this file alone. Nothing says which of the others were static.

Refactor step 2 made 37 more of the block static, each checked: a static
lands on the largest power of two dividing its size (at most 4), a global
on gas's 8/4/2 ladder, and each of the 37 sits where the static rule puts it
(symcheck: 0 moved). gEolSlides, D_801F9280, D_801F9370 and D_801F9548 would
move and stay global; the unreferenced fillers stay global too (an unused
static might not be emitted).

## The vector macros

The vector macros (include/maths.h) are required in caveUpdate: the ball's
velocity (&gBall.vel) is set, measured and scaled through one
address, x at 0($s2) with y and z absolute and the position's x at
-0x24($s2) (0x80126064..0x80126124); with the same statements on the
members directly that function is 797 words for 810 (784/810 LCS).
Neutral in outroUpdate and introUpdate.

## SaveSlot's members

The 0x1C-byte save slot src/game/savegame.c recovered, six of them at
gSaveSlots. Every offset that file names is unchanged (unk00/01/02 at 0-2,
unk0C, unk10) and the size is still 0x1C; this object reaches three more
members inside what that file left as padding, so pad03[9] is split into
one filler byte plus the words at +4 and +8, and pad11[11] into unk11 plus
ten. Widths from the opcodes: `lw` and a signed `srav` on +4 and +8, `lbu`
on +0x11. The member offsets themselves are NOT proved by the codegen --
the ROM reaches them as %lo(gSaveSlots + k), which assembles identically
whether the source said a member or a separate scalar.

## World

0x18-byte per-world records: the object bank and the texture bank the
world's levels load (loadLevel hands unk00 to objBankLoad and unk01
to texBankLoad), then the first and last level index. The base is
0x801E7390: loadLevel reads `lb` at 0x801E7390 + w * 0x18 (0x8011DD1C)
and at 0x801E7391 + w * 0x18 (0x8011DCF4). This file used to base a `Band`
at the low bound, 0x801E7392.

## Level (gLevels)

0x38-byte per-level records. The base is now PROVED at 0x801E6910, not at
the word this object first reached: levelSelect passes
gLevels + i*0x38 to sprintf("%s", ...) (0x8011E74C..E758), so a
NUL-terminated name starts each record. The word used as a bit position,
formerly spelled as a separate array D_801E693C at +0, is therefore unk2C
(0x801E693C - 0x801E6910 = 0x2C), and levelSelect also reads the byte at
+0x35 (lbu of D_801E6945 at 0x8011E928). Re-basing is byte-neutral for the
D_801E693C users (levelEndSave, levelDoneAnySlot): %lo(D_801E693C) and
%lo(gLevels + 0x2C) assemble to the same word, and both spellings are
one symbol per access, so alias analysis sees nothing new -- the full build
re-verifies with the rename. The name's length is a ceiling (the next
thing proved is the word at +0x2C), not a measured string length.

## The fade actors' model pointers

The per-actor graphics chain. 0x8028D8B0 is NOT a global of its own -- it
is gFadePlane.model, and 0x8028D9A0 is gFadeStar.model. The codegen proves
it rather than merely allowing it: as a bare `extern ActSkel *` a cached
pointer load is exempted by true_dependence's !MEM_IN_STRUCT_P clause, so
it survives the `sh ...,0x32($v1)` store and cse folds the second load
away, and fadeCreate builds 156 instructions against the ROM's 162
(76/162). As a struct member the two loads per block come back and it is
162/162. fadeSetRgb, the only other user, is byte-neutral under the
rewrite.

## gFadeTex

One record, and the array spelling is required: gFadeTex[0].pixels makes
expand_expr rewrite the ARRAY_REF as *(&array + off), which force_regs the
constant address -- the ROM's `la $s2,D_80297934` / `sw $v0,0($s2)`, from
which cse then derives &gFadeTex[0] as `addiu $s2,$s2,-0x1C` for the two
display-list stores. A plain `Texture gFadeTex;` emits the %lo macro store
and loses the shared address register.

## Plat

The moving object of the list at 0x802904D4: src/game/platform.c's `Obj`
(and src/game/landload.c's `Plat`), with the members this object reaches.
It carries an actor at +0x80, so what this file used to name unkA6 and
unkB4[3] are act.unk26 and act.unk34; the SfxSlot at 0x164 starts on the
byte the actor ends and is the struct's tail. unk18 is the kind
levelExitObjUpdate switches on (`lw 0x18($s2)`), unk38 a record whose s16 at
+0x50 that function sets (0x80124A58).

## Camera, Player, BallState

Reduced copies of three objects other files establish whole, with the
members this object reaches, under those files' names.

The camera object at 0x8028F9C8 (src/game/camera.c's `Camera`): its own
actor at +4, the position it follows at +0x100, and the fixed-shot members
levelExitObjUpdate sets. This file used to declare unk004, unk100, unk12C and
unk15C as symbols of their own (D_8028F9CC, D_8028FAC8, D_8028FAF4,
D_8028FB24); every function matched that way is byte-identical with the
members.

The 0x5AC-byte object at 0x8028FBD8 and the 0x164-byte one at 0x8029F468
(src/game/player.c's `Player` and `BallState`): unk20 was this file's
D_8028FBF8, unk574 its D_8029014C, unk124 its D_8029F58C.

## The lists

BuzzerNode/BuzzerList and VentNode/VentList are src/game/worldobj.c's layouts with the
padding past what that file needed spelled out: its
`BuzzerList { BuzzerNode sentinel; u8 unk2C[0x54]; s32 count; }` is the same 0x84
bytes as a 0x80 BuzzerNode followed by the count, and likewise VentList. These two
and the list of bullets (BulletList, include/bullet.h) are walked through
sentinel.prev, which is src/game/worldobj.c's own idiom.

## textPrint

Eleven arguments: four in registers and seven on the stack at
0x10..0x28($sp), with the two floats at 0x18 and 0x1C. The RGBA quadruple
is args 2-5, which the two call sites show directly -- one passes
FF/FF/9B/FF and the other FF/FF/FF/FF.

## Difficulty

4-byte difficulty records at 0x801E7500. From the DATA: main_data.data.s
holds {0x0A,0x28,0x1388}, {0x05,0x32,0x2710}, {0x03,0x3C,0x3A98}, {0,0,0}.
Only unk00 is reached from here, by an `lbu` at index * 4. A plain
`u8 gDifficulties[][4]` is byte-identical, so the struct is the data's shape
rather than something the codegen proves.

## sMenuOrbitEyeBase

The vector at 0x801E7630 is (0.0, 600.0, 900.0) in main_data and is a
SEPARATE object from the bare f32 at 0x801E762C: menuCameraUpdate reaches
0x801E762C with the fully symbolic lui/%lo form at all six of its
references, which a struct member sharing an address pseudo could not do.
splat emits no label at 0x801E7630 because nothing relocates against the
base -- the ROM materialises %lo(D_801E7634) and derives the base as
$s0 - 4 -- so it is declared in linker_scripts/symbol_addrs.txt.
%lo(sMenuOrbitEyeBase + 4) and %lo(D_801E7634) assemble identically.

## gPads

The controller table, 0x190 bytes per port: Pad (include/input.h), as
src/game/input.c fills it in. This file used to base the array two bytes
in, at 0x801FAA92, with the stick's y as its first member; selLang
reads the stick's x (lh of gPads + 400x at 0x8012892C), so the record
starts where that file says it does. Byte-identical for every function
that was matched under the old spelling.

## sGameOverY and D_801F8414 (aggregates)

Both of these have to be AGGREGATE references, and the reason is cse, not
style. expand_expr forces an aggregate's base into a register at offset 0 --
the ROM's `la $a0,sGameOverY` with four `0($a0)` accesses -- and
MEM_IN_STRUCT_P sets cse's `in_struct`, so `note_mem_written` marks the
`D_801F8414[i]->y` stores `nonscalar` and `invalidate_memory` drops the
cached values. That is what produces the ROM's reloads. Spelled as four
bare scalars, cse keeps the stored values and folds `sGameOverY + v` into
the already-computed sum: six instructions short for sGameOverY, and four
short plus a whole segment of wrong allocation for D_801F8414. By contrast
sGameOverSpeed stays a bare f32 -- symbolic at all four references and never
invalidated, which an aggregate at offset 0 would have changed.

## levelSelect's state

levelSelect (the level-select screen). The cursor, the cursor value the
list was last built for (999 forces a rebuild) and the stick repeat delay:
all `lw`/`sw` words. sLevelSelectCount is the number of levels (42) and
sLevelSelectText the 14 sprite handles of this screen, both reached as plain
words and only from here, so they are declared as what this object sees
(they sit right after titleScn's own sTitleText handles, at [14] and
[15], but nothing in the code proves one aggregate). D_802846F8 is the
text buffer src/game/debug.c also sprintf()s into, declared the same
way.

## screenFadeSet's fifth parameter

Required by outroSummary. screenFadeSet's fifth parameter is SIGNED:
-30 reaches it as `addiu $v0,$zero,-0x1E`, which a u16 declaration cannot
emit. src/game/screen.c carried it as u16 -- the callee's own bytes do
not discriminate (an `sb` either way) -- and is corrected to s16 with
this landing; 0x801312D8 in prehistBossUpdate is the second contradicting
call site. hiScoreInsert is defined further down this same object.

## gHiScores

The six-entry high-score table. The layout comes from the DATA, not from
codegen: asm/data/main_data.data.s at 0x801EA9E4 holds six 8-byte records,
a descending score followed by three initials and a NUL at +4, and the
backup copy at gHiScoresDefault is memcpy'd as 0x30 bytes in the already-matching
src/game/main.c -- 6 * 8 = 0x30 exactly. src/game/savegame.c defines
it so; src/game/main.c declares `extern u8 gHiScores[]`, which is not
a contradiction: it only hands it to memcpy as a byte blob.

## LevelBest

Per-level best time: a 6-byte record, the time at +0 and three entered
initials plus a NUL at +2. From the DATA, not codegen -- main_data.data.s
at 0x801E6790 holds thirty-two such records over the 0xC0 bytes
src/game/savegame.c checksums and EEPROM-writes as `extern u8
gBestTimes[]`. Not a contradiction: that file only hands the symbol over as
a length-counted blob, where both spellings are identical.

## exitFlags

An array, not a scalar. levelExitRequest materialises the address once and
reaches it three times through the register; the scalar spelling builds 70
instructions against the ROM's 69 (6/69), because three references at
offset 0 cost lui+lbu, lui+sb, lui+sb where the ROM has lui+addiu and three
0($a1). splat has separately referenced labels at 0x801E7585 and
0x801E7586, so a byte array is a supported reading of the object rather
than a wrapper invented around one byte. The single-reference uses
elsewhere in this file and in src/game/main.c are byte-identical either
way.

## D_80299394

Two adjacent word pairs, gPlayerStats[0..1] (include/player.h) and these.
The AGGREGATE reference is proved and the shape is not: as bare
`extern s32` the same true_dependence clause lets sched1 hoist the second
word's load above the store into gSaveSlots[i].unk04 and levelEndSave
reads 167/168; with both as aggregates it is 168/168. %lo(sym+4) and
%lo(sym_plus_4) assemble identically, so array versus members cannot be
told apart -- the array reading is supported, not proved, by gameInitNew
in this same object passing &gPlayerStats with a byte count.

## The $Revision pair

The head of this object's .rodata run: the unreferenced 0x24-byte
"$Revision:" pair every source file in this ROM emits, written as the two
`#ident` lines it came from. cc1 puts them at the head of .rdata,
unlabelled and unaligned (src/game/input.c has the measurement,
notes/STITCH_FREE.md the recipe). It is the lowest rodata address this
object owns, so the lines stay ahead of every function. Until this was done
the pair was a GLOBAL_ASM pragma for D_80100DC0.

Unlike most runs, there is no 12-byte build stamp in front of this pair:
ROM 0x1DB0-0x1DBF is the previous object's own float pool (pi, 17.0, 4.0,
0.3), so the cut is at the pair itself, which is 16-aligned at both ends of
the run.

## freeBackdrops

Drains gBackdrops and re-heads it. Two copies of this loop exist in the
ROM and they are NOT the same code, which is what forces the shape here:
this one is reached by `jal` and shares one address register for the head
load and the sentinel (three words), while the copy at the tail of
freeScn is open-coded, keeps the symbolic form for the load and
materialises the sentinel separately (four words), and owns an extra stack
slot. That asymmetry is expand_inline_function: it does not go through
expand_expr's force_reg of a COMPONENT_REF's constant address, and an
inlined body's locals get slots of their own. Writing the loop out inside
freeScn scores 76/126; inlining it scores 126/126.

So the open-coded copy comes from the `static __inline` helper below, NOT
from declaring this function `__inline`. That was tried and is excluded:
with `__inline` on freeBackdrops, cc1 also inlines the two calls in
titleScn's switch arms, where the ROM has real `jal`s, and
titleScn comes out 0x624 against the ROM's 0x5BC -- 104 bytes and 26
instructions long. A static helper is invisible to those call sites because
nothing else calls it.

`next` has to be read before the node is freed, and `n` is this function's
only address-taken local: it lands at frame-vars offset 0 (0x10($sp), just
above the four-word outgoing argument area), which is why its address is
rematerialised as `addiu $a0,$sp,0x10` rather than kept in a callee-saved
register -- for an object at vars+0 expand_expr's ADDR_EXPR case returns
the bare virtual-stack-vars REG and no pseudo is ever allocated.

## drainSceneList

The inlined twin of freeBackdrops above. It has no address of its own in
the ROM -- it is only ever open-coded, into freeScn -- so the name is
descriptive rather than recovered.

## func_8011C870

The 12-byte `lw/lw/sw/sw/lw/sw` with both addresses held in pseudos is
move_by_pieces, i.e. a whole-struct assignment -- three scalar assignments
would address each word symbolically. cc1 pools the three 50.0f uses into
one entry, which is why the run has only two literals here.

`__inline`, not static: the body exists here, reached by `jal` from other
objects, and open-coded in stNewLevel further down this file
(0x801201BC..0x80120224, with a -700.0f and a 50.0f of its own in that
function's pool). Written out there the bytes are the same, so the ROM
does not decide between the call and the copy.

## levelSetup

Per-level setup. The first function in this object to need the .rodata run:
it owns four strings and the -5000.0f in the pool, and could not have been
written while the run sat in main_rdata.

`p->act.unk34.y` is 0xB8, the y of the position of the actor at +0x80
recovered at 0xB4 -- no new member is needed for it. The shared
`addiu $a1,$zero,0x2A` in the `beq`'s delay slot is reorg hoisting the
argument both calls to animPlay need; it is not a source-level
hoist.

## freeScn

Level teardown: stop the scene's sounds, free every bank's allocations and
the two object lists, then hand the whole upper region back to the heap.

The 0x54 bound on the first loop is the giv's, not the source's: $s1 tracks
&gObjBanks[i].count and is compared against 0x8028F82C+0x54
(&gObjBanks[5].count), which is five 0x10-byte records. `gObjBanks[i].count` is reloaded after the call inside
the inner loop because the call invalidates the cached global.

The heap hand-back is spelled exactly as src/game/main.c already spells
the same call byte-exactly.

## levelQuit

The chained assignment is the ROM's own store order, not a choice: cc1
evaluates `a = b = c = 0` right to left, so the three `sb $zero` come out at
+2, +1, +0, which is what the ROM has. Three separate statements in source
order would emit r, g, b.

## loadLevel's externs

What loadLevel resets and loads. D_801EC7A4, gMusicVolumeNow, gCamZoom,
gShowPadSprites, gPadSprites, D_802AA720/798/828 and gViewFarSq are declared as
the files that own or share them do (main.c, menu.c,
camera.c, screen.c, worldobj.c, water.c). The
five bitmap handles are handed to texFind by address and typed like
this file's gTexRestart; water.c has gTexAiRipple and gTexAiWake as
s32. D_801EF494 and D_801EF894 are two of sound.c's cue tables,
passed by address only.

## freeLevel2

Frees a level: stops the sounds, releases the HUD sprites, every bank's
allocations, the enemies, the 120 props, and empties each of the game's
lists in turn; then the subsystem init run (with backdropListInit when arg0 is
non-zero, which is also when the scene list and D_8028F7DC are freed) and
the heap hand-back, as freeScn ends.

What the ROM decided:
 - every list whose nodes are handed to jfree by address has a
   variable of its own: the frame has one slot per list, 0x10..0x64, in the
   order the `&` first appear in the source (the two inner lists of
   0x802994B0 before the outer one, 0x802993A0's inner before its outer).
   0x58 is the inlined drainSceneList()'s own `n`, on an 8-byte boundary as
   in func_801282BC. The lists walked without `&` (0x8026A148, 0x8029F210,
   0x802904D4) keep their node in a register.
 - the enemy loop indexes gNmes[i].ai.unk4C[j] directly. With a local
   `NmeAi *ai = &gNmes[i].ai` loop.c reduces the local itself and the
   function needs one register fewer: arg0 then gets $fp where the ROM
   keeps it in a stack slot (0x6C, reloaded at 0x8011D0E8, 0x8011D61C and
   0x8011D808), 222/719.
 - the three instruction arrays are all freed for j < 30 although the
   second has ten entries; the third overlaps it from its eleventh on. That
   is the ROM (the three givs at 0x8011D164..0x8011D16C run together).
 - where `next` is read: ahead of the sound test for 0x802903C0
   (0x8011D344), behind it for 0x802AA7A0 and 0x802AAF60 (0x8011D3FC,
   0x8011D698).
 - gBallState.hits is cleared inside the four-actor loop (sb at
   0x8011CE80, once per pass).

## loadLevel

What the ROM decided:
 - `if (level != 0x2C) ... else ...` that way round: the ROM lays the
   one-call arm first (beq / nop / j with `li $a0,1` in the slot at
   0x8011DDCC). With the test as `== 0x2C` it is a `bnel` and three words
   short (434/437 LCS).
 - the draw distance is a 46-way `switch (level)`, jtbl_80100FC0, with the
   squared gViewFar under the case labels and 40000.0f as the default
   (anything from 46 up takes the 40000.0f arm).
 - D_801F0124 is a `char *`: the byte at [10] is set to '1' plus
   nmeHubChickIndex()'s result, a digit in a file name.
 - 0x801FAB78 is gPads[port].sincePressed[2], "frames since the button last
   went down", set to 99999.
&gGameState[0].level in $s3 from 0x8011D8D0 to 0x8011DD4C and again in $s0
from 0x8011DDF0 is cse sharing the member's address along each path; every
access is written gGameState[0].level.

## titleScn

The title screen's menu. The three-way `switch` is the reason this object
needed its .rodata run: its jump table lives there. Each arm writes out the
whole shared prologue -- cc1's cross-jumping merges the identical tails
itself and produces the ROM's shared labels, which writing the sequence
once after the switch does not.

`line * spacing` with both as locals is the ROM's own `li 25` / `mult`,
not a folded 25 constant. The two alpha ternaries are spelled in opposite
senses (`== 0 ? 0xFF : 100` and `!= 1 ? 150 : 0xFF`) because ternary arm
placement decides which value lands on the fall-through, and the ROM puts a
different one there each time.

## levelSelect

The level-select screen (ROM 0x8011E51C..0x8011EAB4, 359 words; the debug
sibling of titleScn's title menu above, and built the same way: one
text sprite per visible line via textPrint, handles kept in an s32
table, rebuilt only when the selection changes).

What it does, per frame: force save slot 6 (clear it, mark unk11); on the
first frame load "levelselect", clear the 14 sprite handles and put up the
"SELECT LEVEL" banner; delete the old list when the cursor moved; draw the
seven entries cursor-3..cursor+3 -- the selected one pulsing at 1.4x, the
others at 1.0x, odd rows in blue-less yellow (b = 0); then handle stick
up/down with a repeat delay, preview the level's music on button unk36,
clamp the cursor, and on confirm tear the screen down and start the level.

Scored with
  AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <extract> levelSelect '-O2 -G0'
(game code; notes/SDK_REGION_MAP.md puts 0x8011C7F0 in the game's own
-O1, non-SDK assembler region, so no SDK=1). 359/359.

NOTE ON THE OLD NEAR-MISS. notes/nearmiss/func_8011E51C_331of359.c does not
hold this function: its body is a copy of titleScn (it re-scores 4/359
today, 238 words). Its "331/359, +6 words, one missing live value" numbers
are nonetheless exactly what the first faithful draft of THIS body scores,
so the diagnosis survived the bad preservation -- and it was right: the ROM
saves $fp (0x8011E530) and the draft did not. The missing live value is the
else-branch alpha, see point 4 below.

The four places where the spelling is pinned, each by measurement:

1. `(line << 1) * spacing` for the banner's y (0x8011E5E8 sll $a1,$s2,1;
   0x8011E5F8 mult $a1,$s7). `line * 2 * spacing` and `2 * line * spacing`
   let fold re-associate the constant onto `spacing` (sll $a1,$s7,1;
   mult $s2,$a1); `line * spacing * 2`, `spacing * line * 2`,
   `spacing * 2 * line` and `spacing * (line * 2)` all put a different
   operand pair on the mult. `(line + line) * spacing` is byte-identical to
   the shift. `line`/`spacing` are locals with initialisers for the same
   reason as in titleScn: the ROM materialises 1 and 17 into $s2/$s7
   (0x8011E5A0/E5A8) rather than folding a constant y.

2. The cursor clamp is ONE statement,
   `sLevelSelectCursor = sLevelSelectCount - 1 > MAX0 ? MAX0 : sLevelSelectCount - 1`
   with MAX0 = `(sLevelSelectCursor > 0 ? sLevelSelectCursor : 0)` written out twice. The
   ROM (0x8011E93C..0x8011E988) computes MAX0 with cc1's own branch-free
   nor/sra/and, tests `slt MAX0, count-1` with beqz, and on the taken arm
   RELOADS sLevelSelectCursor and recomputes MAX0 (0x8011E968..E978) -- the
   double evaluation of a macro-style MIN(MAX()). Measured spellings of the
   same value: `C < M ? C : M` (the textbook MIN) 354 words (the select
   turns into branches); `M > C ? C : M` and `M >= C ? C : M` 75/359 (the
   slt operands swap); MAX0 as `cur < 0 ? 0 : cur` inside the MIN 365
   words (branches again instead of nor/sra/and).

3. The list loop runs `i` over cursor-3..cursor+3 re-reading sLevelSelectCursor in
   the bound (0x8011E800, every iteration: the calls clobber it), with
   `line` restarted at 0 and pre-incremented at the top of the body. That
   is the shape loop.c strength-reduces into the ROM's three givs: $s3 =
   &sLevelSelectText[line-1] stepped by 4 (0x8011E718), $s2 = line*spacing+0x37
   stepped by spacing (0x8011E720), and $s4 = i*0x38 for the level record
   (0x8011E818). `line = 0` sits before menuCameraUpdate() and lands in that
   call's delay slot (0x8011E660). The `0 <= i && i < sLevelSelectCount` guard,
   the odd-row b of `(i & 1) ? 0 : 0xFF` in a u8 (sltiu/negu at
   0x8011E738, re-extended with andi 0xFF at each use), the (s16) on y
   (sll/sra 16 at 0x8011E76C, 0x8011E7C4; dropping it loses those two pairs,
   357 words) and the (u8) on the pulse alpha (andi at 0x8011E7AC; dropping
   it, 358 words) are all read straight off the ROM. Spelling the handle
   store `(&sLevelSelectCount)[line]` or the colour `(i & 1) == 0 ? 0xFF : 0` is
   byte-identical.

4. THE NINTH CALLEE-SAVED REGISTER: `alpha = 0xFF;` as the first statement
   of the else-if arm, passed as the call's alpha. The ROM holds that 0xFF in
   $fp across the whole loop (0x8011E6F0 addiu $fp,$zero,0xFF in the
   preheader, used at 0x8011E7DC sw $fp,0x14($sp)), which is the extra
   save/restore pair (0x8011E530/0x8011EA78) and the shift of $ra to
   0x5C($sp). Why a statement and not the literal: loop.c hoists an
   invariant `reg = const` only if threshold * uses * lifetime >=
   insn_count, and the `.loop` dump of the literal spelling shows it as
   `regno 163 (life 1), move-insn savings 1 not desirable` against an
   86-insn loop -- the stack-arg store forces the constant into a pseudo
   immediately before the `sw`, so its life is one insn. Set by a statement
   at the head of the arm, the pseudo lives across the other argument
   setups (life > 1) and passes; cse cannot fold it back into the store
   because `sw` has no immediate form. The POSITION is pinned too: hoisted
   movables are emitted in loop order, and the ROM's preheader has $fp
   between the 1 in $s5 (0x8011E6EC) and the 1.0f in $f20 (0x8011E6F4),
   i.e. exactly where the else arm's insns sit. Measured: alpha assigned
   just before the `for` 130/359 and at the top of the loop body 129/359
   (both get $fp but hoist it first, ahead of $s6, reordering the
   preheader); a u8 alpha 74/359; giving the selected arm its own
   `alpha = gScreenTick * 40` 74/359 (u8) / 360 words (s32 with the cast);
   the plain literal 0xFF 365 words (no $fp: the 331/359 near-miss).

Everything else is ordinary: the slot reset passes &gSaveSlots[6] with the
index already constant (la of gSaveSlots+0xA8 at 0x8011E520) but indexes
unk11 through a reloaded gSaveSlotIndex (lh at 0x8011E578, after the call);
the stick tests are two independent `if`s inside the repeat-delay `else`
(0x8011E854..0x8011E8CC: the first decrements from the cursor value
already in $a0, the second reloads); gPads[..].pressed[2] is Pad's
third "went down" byte (lbu of gPads+0x38 = 0x801FAAC8 at 0x8011E900); the
level record's +0x35 byte is Level.song (0x8011E928); the teardown tail
repeats titleScn's sequence including the right-to-left
`r = g = b = 0` chain (sb +2,+1,+0 at 0x8011EA04..EA14).

## timeTrial's state

The time-trial screen's state (timeTrial): whether a time was reset
and whether the "reset?" prompt is up; its text handles, three to a line;
the levels that have a best time to show (48 at most), how many, and the
first; the cursor, the cursor the list was last built for, and the stick's
repeat delay (whose sign also carries the choice out of the screen: 200
to play, -200 to leave). D_801EAE70 holds the screen's messages, three
languages each, indexed flat; the world names behind them are an array of
their own -- see the function.

## timeTrial

What the ROM decided:
 - the first line shown is `(cursor - 3 > count - 7) ? count - 7 :
   cursor - 3`, that way round: count - 7 is computed, copied to the
   variable, and replaced when the test fails (0x8011EE48..0x8011EE60).
   MIN(count - 7, cursor - 3), the test as `>=` with the arms swapped,
   MAX, and an assignment followed by an `if` or a conditional were built:
   969..972/975 LCS.
 - `buf` is 32 bytes (25..32; it rounds to 8): the frame is 0xA0 with it
   and 0xB0 with 48. The 0x18 bytes behind it are cc1's own, and one word
   of them is used: all nine call-saved registers are taken, so the
   second y giv lives at 0x64($sp), and 18, 0xFF, 1 and two addresses are
   materialised into $t1 at each use.
 - D_801EADF8[13][lang] is one array with [10][lang]: with 0x801EAE94 as a
   symbol of its own the function is 973 words. 0x801EAEAC, the world
   names, is NOT part of it: as D_801EADF8[15 + world][lang] its address
   is related to the others and hoisted (954/975); the ROM forms it by
   itself inside the loop (0x8011EED8).
 - the times are `(s16)(t / 60)` and `(s16)(t % 60)` on the s16 member
   (the sll/sra pairs at 0x8011EFA8 and 0x8011EFC0).
 - the "no times" message is a three-way `switch` on the language with the
   call in every arm (1.0f for language 0, 0.8f for the others); its alpha
   is a u8 local assigned from the float (the unsigned conversion, then
   `andi 0xFF` at the merged call; 906/975 LCS as an s32).
 - the reset is a struct assignment between two LevelBest arrays (lwl/lwr
   and an lh: six bytes at alignment 2); gBestTimesDefault is `u8[]` in
   include/game.h and is cast.
 - unlike levelSelect, a literal 0xFF for the unselected lines' alpha is
   byte-identical to a local here (there is no register left to hoist it
   into), so there is none. `spacing` is a local all the same: with a
   literal 18 the products are shifts and adds (934/975 LCS), where the
   ROM multiplies by a register.
"%d:%02d" is also eolScn's; cc1 pools it here, with the first
function that uses it.

## gameInitNew

Starts a fresh run. Three spellings here are pinned by exclusion:

The `unk04 = unk12 = 0` chain is required (89/102 as two statements). A
QImode store to a varying address sets cse's `writes_ptr->all` and kills
EVERY cached memory reference, scalars included, because ANSI lets char *
alias anything; an SImode store into a struct array only sets `nonscalar`.
So the `sb` at +0x12 kills the cached `lh gSaveSlotIndex` and the `sw` at +0x04
does not. The ROM shares one index across +0x12 and +0x04 and reloads only
for +0x13, which happens only if the +0x04 address was computed before the
inner store was expanded -- that is the chain.

The clearing loop walks a pointer and `i` is initialised FIRST. Indexing
(`gGameState[0].worldDone[i] = 0`) keeps the symbolic `sb $0,SYM($a2)` form and
loses the ROM's pointer giv (67/102); declaring the pointer before the
`for` gives the right instructions but swaps $a2/$a3 (89/102), because
local-alloc breaks a tie on birth order and the pointer is then born first.

unk05's base is proved at 0x801E7535 rather than 0x801E7534: gameInitFromSlot
below reduces the same array to a giv starting at 0x801E7536 with the
counter at 1 and the bound `slti 0x7`, so base + 1 = 0x7536. A base at
0x7534 would need `slti 0x8`.

The Vec3f zeroing is again a right-to-left chain: the stores come out
0xE0, 0xDC, 0xD8.

## gameInitFromSlot

Reloads a run from the save slot. Two levers, both with the alternative
excluded:

The loop body is `if`/`else` with a store in each arm, not a ternary:
`x = cond ? 1 : 0` folds to the bare `(y >> s) & 1`, one `sb` and no
branch, and the address then has a single use so loop.c will not reduce it
to a pointer giv. Two stores give the ROM's `beql` with `sb $zero` in the
annulled slot AND the pointer giv, plus the hoisted 1 in $a3.

`gGameState[0].level = ...unk13;` sits where the LOAD is in the ROM, not
where the store is (102/118 if moved to the store's position). This
CORRECTS the store-order oracle as tools/MATCHING_GUIDE.md states it:
stores to DISTINCT FIXED globals have output_dependence 0, because two
different symbol_refs never conflict in memrefs_conflict_p, so sched1 does
reorder them freely. The oracle only holds for stores sched1 cannot prove
disjoint -- through a pointer, or into the same object. Same reason the
`?:` for gPlayerStats[2] has to precede the `[3]` store: written the other
way round the store is emitted ahead of the branch and in symbolic form,
55/118.

The camera's two members (0x8028FAC8, 0x8028FB24) are written after
`gPlayerStats[0] = ...unk0C`, as gameInitNew has them behind its own
gPlayerStats stores. While this file declared them as two scalars the
function matched with the camera pointer written ahead of that statement
(a scalar store floats past the varying load; a member's does not): with
the members, all 120 orders of the five statements from `[3] = 3` were
built and only this one and the one with the last two swapped are the
ROM's (107/118 for the old order).

## func_8011FD64

Resets two per-level counters. `__inline`, not static, on the same
evidence as func_8011C870: out of line here and open-coded in
stNewLevel (0x8012022C..0x80120238); written out there the bytes are the
same.

## initLevelSystems

The same 21-call init run as initLevelSystemsKeepBackdrops below, with one extra call at
the end. The two are a genuine source duplicate pair rather than one
calling the other: both open-code the whole run, and the only difference in
the ROM is the trailing `jal backdropListInit`.

`__inline`, not static: freeLevel2 and titleScn, above this
definition, reach it by `jal`; stNewLevel and func_801282BC, below it,
carry the 22 calls open-coded. (Written out in those two the bytes are the
same; this file used to write them out in func_801282BC.)

## screenSprFree

0x5C is the sprite's own tile pointer -- ScreenSpr's Sprite sits at 0x28 and its
bitmap at 0x34 -- so this drops the sprite's tiles and then the node's.

## stNewLevel's externs

What stNewLevel sets up. Meter is src/game/screen.c's 0x18-byte
record (nine of them end exactly at 0x80284E98); the demo cursor pair is
src/game/input.c's (`u16 *`: the second is the first plus four bytes at
0x80120190). D_801F1BE4 is stored by address only.

## stNewLevel

What the ROM decided:
 - gSfxReverb is assigned the value of the `||` chain itself. As an
   if/else storing 1 and 0 the function is three words long (718/724 LCS);
   the ROM zeroes $a1 in the first test's slot and stores it once
   (0x801203A0, 0x801203D8).
 - the hit bar's colours: the chained assignments are read off the store
   order (right to left): bars 4,3,2 share one in case 0xD (stored 2,3,4),
   bars 0,1,2 in cases 0x17 and 0x1C (stored 2,1,0); cases 0x12 and 0x28
   are nine plain statements.
 - the switch is on the level byte itself: `lbu`, -0xD, sign-extended from
   eight bits, 28 entries (jtbl_801011D0).
 - the second text entry is meter 3's (0x80284E1C) and reads meter 3's
   alpha; the harness scored the function FULL with meter 2 there, only
   the resolved comparison showed the wrong addend.
 - the empty string is a literal: one copy, pooled behind this function's
   other strings (0x801011B4).
initLevelSystems, func_8011C870 and func_8011FD64 are open-coded here; see
their comments.

## fadeCreate

Builds the two fade actors. The store-order oracle does NOT apply to the
runs of stores here: they are (mem (const (plus (symbol_ref gFadePlane)
N))) at distinct N, so memrefs_conflict_p proves them disjoint and sched1
reorders them freely. Writing the statements in the natural order -- scale,
then the three rotation components -- gives the ROM's emitted order AND its
literal pool order at once; assuming the oracle and reordering to match the
stores got the stores right and the pool wrong, 159/162.

unk78 has to be an aggregate member rather than three separate scalars:
the force_reg that the gFadeTex note above describes is what makes
unk78.x come out as `swc1 $f2,0x78($s0)` while the members around it stay
symbolic. (It was `f32 unk78[3]` when this was written; as the Vec3f the
shared Actor has now, the function is byte-identical.)

## The end-of-level screen's records

The end-of-level screen's sliding lines (eolScn): seven records,
each a position that eases to a target x from one side (unk1C: 0 from the
left, 1 from the right) after a delay, overshoots and settles; unk14 is the
sprite it carries, if any, and the lines without one turn a pair of the
title-box actors instead. sEolSlideX holds the six target x. The three
sprites and the trophy's (D_801F9548) are separate ScreenSpr globals 0x78 apart
(an ScreenSpr is 0x74); D_801F1CE4 is 0x10-byte records stored by address
(+0, +0x10, +0x20). sEolHoldTimer is the screen's hold-off timer (-1 until
the score has counted down), sEolAllGaribs what levelEndSave returned, and
sEolPrevBest the level's best time before this run.

## eolScn

What the ROM decided:
 - the slide loop walks one pointer ($v1, 0x00..0x1C off it) which is a
   REDUCED giv of `s = &gEolSlides[i]`, not a pointer of its own: with
   `i++, s++` loop.c splits the accesses over two address givs
   (1145/1197). Whether loop.c hoists the array's address, and with it
   reduces `s` at all, turned on the loop's LENGTH (the .loop dump): at
   124 insns the move is "not desirable" and `s` is recomputed with
   sll/addu each pass; at 121 it is moved, first in the list. The three
   insns were the next point.
 - the boxes' angle is `a->y = b->y = d = MIN(MAX(-1.64, d), 1.5)` in one
   chain: both actor pointers are loaded ahead of the tests (0x80121634)
   and the result is stored once to each behind the join. With the
   conditional as the chain's value it is stored in every arm and read
   back (1188); computed into a variable first, the pointers load behind
   the join (1154).
 - `s = &gEolSlides[6];` behind the loops: the trophy's record is reached
   through the pointer with its value known, so every access is absolute
   and none shares a register (lw D_801F91A4 three times, lh/sh
   D_801F91A8). Written gEolSlides[6].unk18 the two accesses share an
   address register (1193).
 - `s->unk18--; if (s->unk18 == 0)` as two statements: the test re-reads
   the member, which is what lets jump threading skip the `if (s->unk18
   == 0)` behind it; with `--s->unk18 == 0` that test is compiled (three
   words long).
 - of the sixty-odd record stores of the set-up the ROM's order is the
   source's record by record, field by field, except that record 6's
   delay is written ahead of its sprite (0x801213AC).
 - `t` is a float local holding `(s32)(... * 20.0f)`, as in
   eowScn (1188 inline).
 - 2.0f for the last pair of boxes is a stack argument built in a GPR
   (lui $s4,0x4000): cc1's doing, the source is 2.0f.
Byte-identical: `b` as s32; `r = g = ...` as two statements.

randInt: two calls, integer constants.

## selLang's externs

The foreground actors and the backdrop node, as src/game/menu.c
declares them (fgObjCreate there appends to gFgObjs and counts in
D_801EC860). D_801F9370 is three 0x74-byte sprites: the ROM hands
base + i * 0x74 to screenSprUnlink (0x80128C88..0x80128CA4).

## eowScn's state

What eowScn (the end-of-world screen) keeps: its tick counter and
hold-off timer; two (position, speed, bounce count) triples for the
headings and the trophy and a hundred of the same for the letters, each as
the ROM addresses them (fully symbolic, or three walking pointers); the
world's name one character to a two-byte string; the three sine
parameters of the letters' wave; and the text tables by language.

## eowScn

What the ROM decided:
 - the width of the name goes into `k`, the copy loop's counter:
   `sra $a0,$v0,16` / `mtc1 $a0` at 0x801226A4, and `k` is in $a0 in that
   loop (0x80122144). In an expression, or in a local of its own (s16,
   s32, f32 were built), it is in $v0 (823/861).
 - `t` is a float local assigned `(s32)(... * 40.0f)`: the ROM converts
   back to float ahead of the two randInt calls and adds the 160.0f
   behind them, in place ($f20, 0x801224D8 and 0x801224FC). Written inside
   the argument the whole sum is evaluated first (862 words, 853/861 LCS).
 - the texture bank is an if/else with the call in each arm: as
   `texBankLoad(c ? 1 : 0xE)` the two reads of unk04 on either side
   share an address register (821/861 LCS).
 - the name is copied with a read index and a write index stepping by two
   (`i` in $s1, zeroed in strlen's slot); `[i++]` twice becomes a walking
   pointer (860 words).
 - each bounce is `if (n < 2) { n++; v *= -0.5; } else { v *= 0.0f; }`
   with the gravity a double (1.3; 1.1 for the trophy).
 - `x` is unsigned: the conversion from double is the 2147483648.0 kind.

THE FRAME. It is 0xB8. The code touches 0x10..0x2B($sp) (outgoing
arguments) and the saved registers from 0x70($sp) up; 0x30..0x6F, 0x40
bytes, are never read or written. They are all cc1's: pseudos that end up
without a register get a slot each that reload then never uses (the -da
dumps show them, each left behind by combine as a `(use)` at a label --
the three loop entry tests that become `blez`, the address of the
messages table whose `la` stays behind its folded first use, the three
bounce counters' sign extensions, and one more address of that table).
While "WELL", "COMPLETE" and "DONE!" were three symbols (D_801EAC2C,
D_801EAC38, D_801EAC50) cc1 made seven such slots, the frame came out
0xB0 (859/861), and the function carried an unused `u8 sp30[8]` to reach
0xB8. As rows of the one table the ROM's string order shows they are
(src/game/messages.c), cc1 makes the eighth slot itself and the local is
gone, byte-identical.

randInt: two calls, integer constants.

## wayroomStart

Byte-for-byte the same body as nextLevelStart above; two distinct entry
points onto the same one-line call exist in the ROM.

## screenFadeUpdate

Two fades approaching their targets: the first geometrically, the second by
a fixed step per direction. Four spellings are forced, each with the
alternative measured:

`(f32)(target - cur)` needs the explicit cast. Without it the frame is
vars=16 instead of 24 and the two `addiu $sp` words are wrong (65/67). The
cast is invisible in the instruction stream -- cvt.s.w happens either way
-- but RTL expansion allocates one more discarded 8-byte stack temp.

`(cur >= 0) ? cur : 0` likewise costs one more temp than
`(cur < 0) ? 0 : cur`, same nor/sra/and.

`(x - k < 0) ? 0 : (x - k)` keeps a generic COND_EXPR -- two subus, the
move copy, bltz/j/move 0 -- while `(x - k >= 0) ? (x - k) : 0` folds to
MAX_EXPR and comes out branchless. Symmetrically the second arm needs
`(x + k >= t) ? t : (x + k)`; the inverted spelling folds to MIN_EXPR and
emits the short bnel/move form.

The snap test is `< 10`, not `>= 10`: the ROM's `bnel` runs its annulled
`sh $zero` when taken, i.e. when `slti 0xA` is true. And `if (v > 255)` is
a statement (slti 0x100 + beql), not a ternary.

## outroSummary

The end-of-run summary screen. Its tick counter runs to 2 and that is when
the level-end handlers run; from 21 the fade-in begins (the d/4 ramp,
clamped to [-50,50] and to a floor of 1.0f), the banner row is drawn once,
and at 26 the slot boxes are laid out 32px apart from randInt's
origin. The "%s %d" row is assembled into a stack buffer with sprintf and
drawn twice, left and right, both scaled 0.9f except in mode 0.

## levelTransition

What the ROM decided:
 - exitReason is an s8 (include/game.h): `lb` at 0x80123588, 0x801237F4,
   0x80123B48 and 0x801244C8, and the switch sign-extends it from eight
   bits (0x80123A80). As a u8, 1116/1126 LCS.
 - which member's address is formed in a register tells the first
   statement of each case: cse1 anchors every gGameState member address
   of an extended block on the first one it meets, cse2 turns the others
   back into constants and leaves the anchor a register if it is used
   twice. So cases 6..11, 12 and 13's tail open with `unk00 = ...` (all
   symbolic in the ROM; opened with `unk02 = unk01` it is 1073/1126,
   &unk02 in $a2 seven times), and cases 2, 3 and 14 open with a test of
   unk01 (&unk01 in $a1 / $s0 / $a1).
 - the next level's unk01 in cases 3 and 13 is an if/else with a store in
   each arm (one `sb` behind the join, `li $v0,7` in the branch's slot);
   as `unk01 = c ? 7 : slot.unk13` the address is formed ahead of the test
   and stored in both arms.
 - in cases 6..12 the position is copied BEFORE `gSavedBallLevel = unk02`; the
   other way round cross-jumping merges all six cases (1010 words).
 - cases 6..11 are six written-out copies differing in one constant.
 - the switch's arms are in the order 22, 21, 16..19 (falling into) 20,
   24, 15, 14, 1, 2, 3, 4, 5, 12, 13, 6..11: the order of the blocks.
 - the level table's index in cases 16..20 is `exitReason - 16`, which cc1
   folds into the symbol (`lbu $3,sWorlds-14($2)`, 0x80123B68); the
   period assembler's $at there is tools/fixup_asm.py's SYMBASE rule.
 - gPlayerStats[4] is incremented through its address (`la` + lw/sw
   0($v1), 0x80123934).

randInt: one call, an integer constant.

## levelExitObjUpdate

What the ROM decided:
 - gSavedBallLevel's value is an if/else with a store in each arm (bne with
   `addiu $v0,$a0,0x24` in the slot, then `li $v0,8`, 0x80124EE4). As a
   conditional expression, either way round, the two constants swap and
   the value is in $v1 (540/544).
 - the order of the terms in each `||` chain is the order fold pairs them
   in: (0xC, 0x15) (6, 8) (7, 9) (10, 11) at 0x801248A4, and (0xC, 6)
   (7, 8) (9, 10) 11 at 0x80124AC8 and 0x80124E08.
 - the two slot bytes are compared `unk12 != unk13` at 0x80124854 and
   `unk13 == unk12` at 0x80124C3C (the order of the two lbu).
 - the branches into the tail at 0x80124DF4, past its first test, are jump
   threading: `... || gBall.owner == &gPlayerActor` failing is the
   tail's own first condition already decided.
 - 0x801E7530 + kind (the lb at 0x80124894, formed off &unk03) is
   unk05[kind - 5].
Not decided: the kind-0xD term of the warp test is byte-identical as
`k == 0xD ? (a || b) : (c || d)`.

## levelGetWorld

Maps a level index onto its world. The parameter is s8, which is what
produces the ROM's two different extensions of $a0: fold's
build_range_check rewrites each two-sided `level >= lo && level <= hi` into
`(unsigned char)(level - lo) <= hi - lo`, giving `addiu -lo / andi 0xFF /
sltiu n+1`, while the equality tests need the QImode subreg widened, which
is the one-off `sll 24 / sra 24` cse'd into $a1 for the whole body.

The ranges have to be written two-sided. A one-sided `level < 10` makes
build_range_check emit a signed `slti` against 9; the ROM's
`andi 0xFF / sltiu 0xA` is only reachable with the `>= 0` bound present, so
the low bound was in the original.

`level == 0x2D` is a separate `if` rather than a third arm of the first
chain: folded in, cc1 emits `beq $a1,$v0` straight to the epilogue with the
zero in the delay slot, one word shorter than the ROM's
`bne $a1,$v0` + `j`, which is the jump-if-false shape of a standalone `if`.

The tail is a ternary, not two returns: `xori 1 / negu / andi 7 / ori 6` is
cc1's branchless COND_EXPR expansion for two constants differing in one low
bit, and the `if` form emits a branch instead.

## gameModeHasWorld

The else-if chain and the single result variable are both forced. Six
separate `if (x == k) return 0;` statements followed by `return x != 13;`
produce every one of these instructions in the right order but lay the two
tail blocks out the other way round -- cc1's own output puts `$L6: move
$2,$0` AFTER the value block, so the five branch displacements come out two
words long and the last two words are swapped, 11/18. Writing it as one
chain assigning a result puts the shared zero block where the ROM has it.

The tests cannot be one `||` or `&&` chain either: fold's
build_range_check merges the adjacent constants 1, 2 and 3 into
`(unsigned)(x - 1) <= 2`, and the ROM has three separate `beq`.

## menuCameraUpdate

Drives the title-screen camera along two sine paths. `2.4` and `0.005` are
bare doubles, not floats: the ROM has cvt.d.s / mul.d / cvt.s.d and
cvt.d.s / add.d / cvt.s.d around them, where the f suffix would give mul.s
and add.s and 4-byte constants.

`sMenuCamLook.x = sMenuCamLook.z = 0.0f;` is one chain, not two statements: the
ROM stores .z at 0x801F83F8 BEFORE .x, which is the right-to-left order a
chained assignment gives.

## menuCameraOrbitUpdate

Both constants are bare doubles: the ROM has cvt.d.s / mul.d / cvt.s.d and
cvt.d.s / add.d / cvt.s.d around them, where the f suffix would give mul.s
and add.s. `lw $a2,%lo(sMenuOrbitAngle)` for the third argument is plain o32 --
only the first two FP arguments travel in $f12/$f14.

## gameOverUpdate

The end-of-level flyby. Two spellings are forced and both are about cse
invalidation rather than arithmetic -- see the D_801F8414 note above.

The `>= 104.0f` test is a NESTED `if`, not `&&`: with `&&` fold turns
TRUTH_ANDIF into TRUTH_AND (both operands cheap, no side effects) and
do_jump evaluates both as values, giving bc1t/addiu/addu twice plus an
`and` and a `beqz` -- nothing like the ROM's two `bc1f`s.

`gGameState[0].exitFlags |= 1` has to be the member and cannot be a bare
`extern u8 D_801E7584` (which this file once carried beside it): the
COMPONENT_REF at a constant address is force_reg'd, giving the ROM's
`la $v1` + `lbu 0($v1)` + `ori` + `sb 0($v1)`, where a scalar emits two
symbolic macros instead.

`1.5` and `0.7` are bare doubles (cvt.d.s / add.d / mul.d / cvt.s.d). Note
spimdisasm mis-groups this pool: 0x801015E0 is a .float and the .double 1.5
sits at 0x801015E4, 4 mod 8, because this cc1 does not 8-align its pooled
doubles.

## caveUpdate's externs

What caveUpdate reaches. D_8029F458 points at a record whose words at
+0x1C and +0x20 are copied through D_8029F45C and D_8029FA5C every frame;
sCavePlatsUp is how many hub platforms are up, D_801F842C the sound of the
ball being carried to the next one (its unk04 fades by 5 a frame),
sCaveBallSpeed the speed the ball is carried at. ballBlendPalette's third
parameter is a float: the callee opens with `mtc1 $a2,$f14` (0x801B3A28);
src/game/ball.c declares it (s8, s8, s32) and passes 0.

## caveUpdate

What the ROM decided:
 - the colour clamp is `r = MIN(MAX(r, 0), 255)` on s16 locals, after all
   three random draws: the result is built in a scratch register (the
   call's own $a2/$a3 for r and g) and copied to the variable at the join
   (0x80125D78..0x80125DFC). As `if (r < 0) r = 0; if (r > 255) r = 255;`
   the function is 770/810 LCS.
 - the vector macros on &gBall.vel (see their definition).
 - the rise counter is `(D - k < 0) ? 0 : D - k` (two subu and a bgez,
   0x8012591C), into an s16.
 - `sCavePlatsUp = ...unk13` is written ahead of the two clears beside it
   (the lbu at 0x80125AF8 precedes both stores), and the pulse loop has no
   local for platFind's result (its copy to $s1 at 0x80125B54 follows
   the next call's argument loads); with the other order and a local, 4
   words differ.
 - `unk78.y = unk84.y = pi` is a chain (0x80290360 stored first).
The frame's 0x14 untouched bytes at 0x44($sp) are there without any
declaration.

randInt: nine calls, all with integer constants.

## The pause menu's state

The pause menu (pauseMenuUpdate).

sPauseTick is its clock: 0 builds it, 1..5 the two panels (D_802AA720 and
D_802AA828, ScreenSpr sprites) grow in, 6..11 the text fades up, then it holds
at 100; 1000 is "closing" (the text fades for seven ticks, the panels
shrink for five) and 1012 puts everything away. sPauseLines lists the lines
the menu has this time (0 the one that is always first, 3 the one that is
always last, 1 and 2 as sPauseLineOn[0] and [1] allow), sPauseLineCount counts
them and sPauseTitleY is the y the title is drawn at for that count.
sPauseAlpha..7 are four u8 of their own -- the text's alpha, the line the
cursor is on, "the stick has not been let go" and the yes/no prompt (0
closed, 1 and 2 its two answers): the ROM never reaches two of them
through one address register, which members of a struct or elements of an
array get when one of them is read and written in a block (1744 LCS with
a struct; `la $a0,sPausePrompt` at 0x80127F40 where the ROM has two %lo).
gCheatCodeLen likewise is not gCheatCode[9] (1737). sPausePromptL and
sPausePromptR are the prompt's two sprites (what debrisSpawn returns: its
ScreenDebris, of which this file reaches three members). sPauseCheckpointCount counts the
platforms line 1 can pick among, sPauseCheckpoint is the one picked, sPauseCheckpointPlat
its node and sPauseRepeat the stick's repeat delay. D_801EACE4 is five rows
of three languages (it ends where D_801EAD20 begins), read as [k][lang]
with k a variable at 0x801271B4.

## pauseMenuUpdate

What the ROM decided:
 - `t1`/`t2`, the two targets, ahead of the two `+=`: the first read of
   gSfxVolumeNow is then the one in the subtraction, behind both multiplies
   (0x801265AC). Inline the `+=` reads it first (1754); `x = (..) * 0.1 +
   x` has the read in place and the add.d's operands swapped (1755).
 - the four zero floats of the set-up are one chain,
   `828.unk0C = 828.unk10 = 720.unk0C = 720.unk10 = 0.0f`: the value is in
   $f0 (four `sw $zero` as four statements, 1778 LCS) and the first address formed
   is 828's unk0C, off which `&D_802AA828` is taken (`addiu $a0,$v1,-0xC`,
   0x80126964).
 - the panels are moved a sprite at a time, x, y, w, h (unk0C, unk10,
   unk18, unk1C): the ROM's address registers are the two unk0C. With the
   two unk18 first the registers are theirs.
 - the prompt is `if (sPausePrompt != 0) { if (== 1) yes; else no; } else
   open;` three times over: `beqz` to the opening, which is laid out
   behind the answer (0x8012776C). As `if (== 0) .. else if (== 1) ..` the
   opening comes first. The three openings share a tail and the three
   "no" are one copy, both cross-jumping's doing.
 - `gPlayerStats[2] = ...; gPlayerStats[3] = 3;` in that order at 0x80127784:
   the other way round the `[3]` store is in front of the loads.
 - `if (sPauseCheckpointCount >= 2 && k == 1)`: the two tests are and-ed as values in
   that order (0x80127158..68); swapped, 1757.
 - `y` is an s16 (sll/sra at each use behind the first, 0x80127038); as an
   s32 1766 LCS. cheatEnterUpdate returns a u8 (`andi $v0,$v0,0xff` at
   0x80126AEC).
 - `buf` is 24 bytes or fewer: cc1 keeps 16 bytes more of frame than the
   function ever touches (they go if either the platform walk or the A
   button's switch is taken out), and the ROM's locals are 40 in all with
   buf lowest, at 0x30. Sizes 17 to 24 are one frame; 24 is a CHOICE.
Byte-identical: `(u8)gGameState[0].level >= 8` for the level test (the ROM
reads it lbu/sltiu there, 0x80126894; `> 7` alone is lb/slti, 1782);
`alpha` as an s32.

## func_801282BC

The language/mode select screen. Three things are pinned:

The 22 init calls are initLevelSystems, `__inline` above (written out, as
this function used to have them, the bytes are the same).

The gBackdrops drain is the inlined helper, not a written-out loop -- the
four words `lui`/`lw %lo` plus a separate `la` are the open-coded
signature, and the inline's own `n` is why cc1 reports vars=0x18 with `n`
at 0x10($sp) and `mode` at 0x18($sp).

`if (D_801E766A == 0) { ... } else { D_801E766A--; }` is that way round.
The natural `if (!= 0) decrement; else ...` lays the decrement arm inline
where the ROM has it last: 184/212 against 212/212, the whole difference
being `bnez` for `beqz` at 0x80128574 and 28 words of downstream layout.

`mode = 6` genuinely appears twice. Both stores are in the ROM -- one in
the first branch's delay slot at 0x801282DC and one at 0x801284E0 -- and
the first is dead on every path but cannot be deleted because `mode`'s
address escapes to menuRunState.

gPads[gPadPort] is written out at each use rather than cached in a
local: that is what re-loads gPadPort and re-computes the 400x index
after the `mode = 4` store, which is what the ROM does.

## selLang

Matched at the first build, so little here was decided by exclusion:
 - the stick is Pad's x, at +0 of the record based at 0x801FAA90 (lh at
   0x8012892C). That is what re-based this file's Pad from 0x801FAA92.
 - the easing is `x = x -/+ MIN(f() / 2.0f, 0.1)` with the macro's double
   evaluation: the ROM calls angleDist in the test and again in the
   taken arm (0x80128B38, 0x80128B98), loads x once ahead of the compare
   and has the add/sub in both arms. Cross-jumping merges the four
   statements into the two tails at 0x80128B14 and 0x80128B94.
 - `a` is a local: with gFgObjs[i]->rot.z written out at each use the
   function is 466 words for 458 (the pointer is reloaded behind each call).
 - the quaternion loop has a counter of its own (`j`, $s0 at 0x80128BD0);
   reusing `i` puts it in $s2 (451/458).
 - the frame's 0x18 untouched bytes at 0x30($sp) are cc1's own temporaries;
   they are there without any declaration.

## bonusLevelOpen

A gate on the currently selected save slot. The single result variable is
the ROM's own shape, not a convenience: $a2 is zeroed once in the delay
slot of the first branch, every failure path reaches one `jr $ra` /
`addu $v0,$a2,$zero`, and the two success points only set $a2 to 1. The
0x1C stride appears as the ((i << 3) - i) << 2 that src/game/savegame.c
already proved for this array.

## levelExitRequest

(reason, freeze, counts): asks levelTransition for exit `reason` once the
fade is done; `counts` sets exitFlags bit 1 (the exit counts for the best
time and the level's completion). The reasons are listed in
notes/subsystems/flow.md.

`(f32)D_80290198` is an explicit cast: the ROM does cvt.s.w
then cvt.d.s, where `int / double` would be a single cvt.d.w. The two
divisors really are typed differently -- div.d against the 60Hz frame time
and div.s against 20.0f -- so one is a double literal and the other an
f32. The single `swc1` at the merge is jump.c cross-jumping the two arms'
identical two-word tails, so the if/else with a store per arm is right and
a ternary is not needed. `|= 2` and `|= 3` are indistinguishable here,
since combine folds (x|1)|2 to ori x,3.

## levelIsBonus

The single result variable is required, not cosmetic: the ROM initialises
$a1 with `addu $a1,$zero,$zero` in the first branch's delay slot and
returns it with `addu $v0,$a1,$zero`. Spelled with `return 1` / `return 0`
the same logic scores 18/26 -- it puts the constant in $v0 at each exit and
emits `bnez` with a bare nop where the ROM has `bnel`. The six constants
are far enough apart that fold's build_range_check finds nothing to merge,
which is why one `||` chain survives here as six separate compares.

## outroUpdate

Matched at the first build. What the ROM shows that the source follows:
 - `t` is a local: $f22 across every call from 0x80129204.
 - the three range tests on constants are `a && b` (two flags and an
   `and`, 0x80129208..0x80129238); the one against the s16 sOutroThrowFrame is
   two branches by itself (0x80129418, 0x80129430).
 - the alpha is `MIN(n * 30, 0xFF)` (beql with the 0xFF in the slot).
 - `(f32)p->unk114 * 0.6` with the cast: cvt.s.w then cvt.d.s; the u16
   targets take the unsigned conversion (the 2147483648.0 at 0x80101800
   and 0x80101810), the s16 ones a bare trunc.w.d.
 - the scene list's drain is drainSceneList(): the four-word head at
   0x801290E4 and the slot at 0x38($sp).
 - sp28 is a Quat: its w (0x34($sp)) is the angle vec3RotateAxisAngle turns
   sp18 by.
The read of gActors.sentinel.unk00->unkDC at 0x801291F8 is reached with a
null head when the list is empty; the test above it guards only the
white-out (the ROM: `beqz $v0` at 0x80129194 lands on the `lw 0xDC($v0)`).

randInt: seven calls, all with integer constants (30, 9, 19).

## introUpdate

What the ROM decided:
 - the two smoke sizes are `(gModeFrames * 3 - K + randInt(0x38)) / 2`
   in that order of terms. Five orders were built: with the call first, or
   the constant last, fold moves the constant onto the other operand
   (767..777/783).
 - 0x802991A8, the list of scrolling textures, is a member of the object
   at 0x802991A0: `lw $a0,0x8($v1)` at 0x8012A1A0 with $v1 = &gLights.
   As a symbol of its own it is 745/783.
 - the colour statements are chains ending in the gAmbientR.. scalar
   (stored first), and the list's are `unk20 = unk2C = v` (0x2C stored
   first).
 - `if (--sIntroCaptionTimer == 0)`: the decremented value is tested in the
   register it was stored from (0x80129BA0..0x80129BAC).
 - the three-fireball block re-reads sIntroFireballs[sIntroFireballCount] at every use;
   the ROM reloads the pointer behind each float store (0x8012A4C4,
   0x8012A4D8, 0x8012A4EC, ...).
 - `a` is read once, at the top, and kept ($s5 from 0x80129B0C).
Byte-identical either way: the last test as two nested `if`s; the vector
macros against direct members.

The frame has 0x18 untouched bytes at 0x40($sp); they are there without any
declaration (slots cc1 allocates itself).

randInt: twenty calls, all with integer constants.

## fadeSetRgb

Paints one RGB triple into all four bytes-of-4 slots of a quad. The two
induction variables in the ROM -- one at the base and one at base+2, which
serves p[2] at 0 and p[1] at -1 -- are loop.c combining the p+1 giv into
the p+2 one, not two source pointers.

## hiScoreInsert

Inserts a run into the high-score table. Three things are read off the ROM
rather than chosen:

The struct assignment in the shift loop is `lw 0 / lw 4 / sw 0 / sw 4` with
both pointers stepping -8, which a byte-blob spelling cannot produce.

`rank`'s sentinel is 7 and the guard is `<`, not `!=`: the ROM has
`slti $v0,$t1,0x7`, where a `!=` test would load 7 into a register and
`bne`. The shift loop starts at 5, not 6 -- $t0 is base+0x28 and $a3 is
base+0x20 -- so the sixth record is the one discarded, and the `rank < 5`
test is cc1's rotation of the loop's own first `i > rank`, not a source
condition.

`i` is reused for both loops: the ROM puts the search counter and the shift
counter in the same $a2. A separate second counter changes the allocation.

## RESCALE_SFX

Re-scales every live sound's volume by the master level. The block appears
ten times in the ROM, verbatim, and it CANNOT be a helper taking a
SfxSlot *: `static __inline void f(SfxSlot *s)` comes out the right length
and matches all four pointer-based sites, but on the two array-based loops
the inlined address temp survives -- two givs plus the symbol hoisted into
a callee-saved register, and a 0x38 frame where the ROM has 0x30 -- for
10/235. The ROM has one giv holding the byte offset and two independent
symbolic accesses, which is what direct field access gives. So the original
either wrote the ten blocks out or used a macro; the two are byte-identical
here, so this choice carries no claim.

`mult` / `mflo` / `bltzl +1` / `addiu 0x7FFF` / `sra 15` is `/ 0x8000`, not
`>> 15`: a shift is a bare `sra`, while the bltzl-guarded bias is
expand_divmod's signed-divide-by-2^k.

## sfxApplyVolume

The last loop reuses `i` rather than declaring a third counter. That is the
ROM's own allocation: with a separate `k` it lands in the previous loop's
register, reorg then steals the sentinel `addu` from the fall-through and
emits a plain `beq` where the ROM has `beql` with the counter init in the
annulled slot -- 165/235. Reusing `i` puts it back and closes the
function.

## levelIsStage

Records 1 through 6 only -- the giv starts at 0x18, one record in.

## levelDoneAnySlot

Both the `level == 10` test and the gLevels[level].unk2C load are loop-invariant and
both stay inside the loop in the ROM. The load is not hoisted because a
conditional exit precedes it, so loop.c cannot prove it executes on every
iteration; only the invariant 0x38 index arithmetic (spelled
((level << 3) - level) << 3) is moved above the loop.

## The UNKNOWN pieces

Each UNKNOWN definition (D_801F83DC, D_801F8461..3, D_801F8490 in the .bss;
D_801E7438 and D_801E750C..D_801E752C in the .data) is the smallest
declaration that keeps the next referenced variable at its address, not a
recovered type. D_801F83DC: without it the f32 behind would sit at
0x801F83DC instead of 0x801F83E0. D_801F8461..3: three u8 (a u8[3] global
would be 2-aligned). D_801F8490: exactly sixteen ScreenSprs' worth of bytes
in front of gPadSprites. D_801E750C..: three zero words, the halfwords 8, 8,
4, 4, then 0x80, 2, the ADDRESS of sFadeTexels (0x80 is its size) and a
zero; the pointer is written as the address it is, which the ROM held as a
raw word.

## GameState (was include/game.h's comment)

0x60 bytes of global game state, declared as an array because five files
write it `gGameState[0].member`; nothing matched indexes past element 0, so
the element count and whether it was an array at all are NOT established.
The name is the address: nothing in the ROM names it.

Five files had this struct (as `Sub`, and `Sub7530` in player.c);
eight more reach its bytes as globals of their own (gGameState as a scalar,
D_801E7531, D_801E753C/3E, D_801E7541/42, D_801E7584/86/8C).

THAT THESE ARE MEMBERS OF ONE OBJECT is shown three times over:
 - levelEndSave (game.c) reloads the level byte and redoes the
   index arithmetic after every store into gBestTimes[]; a bare `s8`
   survives those stores and is cse'd (167/168 and the wrong addressing),
   a member is not (sched.c's true_dependence exempts only loads that are
   !MEM_IN_STRUCT_P).
 - playerStateUpdate (player.c): the ROM holds &gGameState[0].unk01 in
   $t1 and reads +2, +6, +7, +8 and +9 off it.
 - tipsUpdate (worldobj.c) reads unk01 and unk56 off one hoisted
   register.

THE ALIGNMENT IS 4, and that is load-bearing: hudDraw
(screen.c) tests `unk00 == 4 && unk01 == 0x2C`, fold_truthop merges
the two into one adjacent-field compare and get_best_mode widens the access
to the struct's alignment. At alignment 2 that is an `lhu` against 0x42C;
at 4 it is the ROM's `lw` + `and 0xFFFF0000` against 0x042C0000. The s32
padding is what gives it; no member the code reaches is 4 bytes wide.

worldDone (unk05) starts at 0x801E7535, not 0x801E7534: gameInitFromSlot reduces it to a
giv starting at 0x801E7536 with the counter at 1 and the bound `slti 0x7`.
It is s8 because playerStateUpdate reads elements 2..5 with `lb`;
game.c, which only stores to it, had it u8.
fade/fadeTarget (unk0C/unk0E) and starFade/starFadeTarget (unk5C/unk5E) are two (current, target) pairs that step
toward each other (screenFadeIsIn tests the first pair for zero by reading
both halfwords as one word, the same alignment-4 widening as above); two
files declared each pair as a struct of its own
(`Fade D_801E753C`, `Fade D_801E758C`). Whether the original had a
two-member type inside this record is not something the ROM shows; they
are plain members here, which is the smaller claim. That each pair is two
members of something, and not a lone s16, IS shown: screenFadeUpdate
(game.c) materialises 0x801E753C once and reaches +0 three times
and +2 twice through the register, which a bare scalar cannot produce
(18/67). That function is byte-identical with the pair as fade/fadeTarget of
this record.

## gBestTimesDefault (was include/game.h's comment)

The default best times, gBestTimes's backup: six-byte records at alignment
2, the layout four files call LevelBest (game.c's comment has it).
A complete type and not `u8[]`, because code decides it: recordsUpdate
(records.c, -O2) copies five records at a time with inline
lwl/lwr words and an `lh`/`sh` tail (0x80116B08..0x80116B7C), which cc1
emits for memcpy only when BOTH declarations are known to be 2-aligned; a
cast does not carry alignment into memcpy and an incomplete tag fixes the
declaration's at 1 (both measured: lb/sb tails). LevelBest is in
include/records.h now; game.c defines the table. The two -O0
objects that pass it to memcpy as bytes (savegame.c,
main.c) emit calls either way.
