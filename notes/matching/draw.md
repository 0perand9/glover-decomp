# src/game/draw.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10). Each section is a
comment that stood in the code, verbatim, headed by the line it stood above.

## above `s32 gActColCount = 0;`

THIS OBJECT'S .data, vram 0x801EC810..0x801EC8F4 (ROM 0xED810..0xED8F4),
in the ROM's order (notes/code_801425D0_DATA.md): 16-aligned behind
"aits..llocator" debris, "00V?$ostream" debris above it. The ones other
files use are declared in include/draw.h. Pieces nothing references
are marked UNKNOWN; each is the smallest declaration that keeps the next
address.

## above `Gfx D_801EC880[6] = {`

UNKNOWN: two display lists nothing references by name, the first for a
fogged and the second for a plain shaded opaque surface. Written as the
words they are, each annotated with the command it encodes, as
src/game/worldobj.c writes its list (include/PR/gbi.h is deliberately
minimal: no gs* macros).

## above `(blank)`

Model/actor asset-loading and render-pass cluster, vram 0x801425D0-
0x80145674, built -O2 -G0 and assembled at -O1.

This object owns the .rodata block 0x80105F50-0x801060E3, declared in
glover.yaml. The ROM shows an assembler-built pool at its tail: 20.0f,
8.0f, 300.0f, 2^31, 20.0f, a double, 25.0f, then 1.0f, 1.0f and the
double 0.1 -- the first-use order of meshWaveUv followed by
func_80145298, with two undeduplicated repeats and 0.1 landing at the
4-byte-aligned 0x801060DC. Both are MATCHING_GUIDE's tells for a pool the
period assembler built rather than one cc1 emitted; fixup_asm.py's
li.s/li.d pooling rule reproduces it once those functions are C with
plain literals. The boundary converges: the cluster references an
unbroken run of labels from D_80105F74 to D_801060E0, and nothing outside
the cluster references anything inside that range.

The block matters to the remaining GLOBAL_ASM functions. The 2^31 at
0x801060C0 is emitted by cc1 itself to lower a float->unsigned
conversion, so no extern spelling can reproduce it (meshWaveUv stalls
at 209/211 without it). And a li.s is a const_double rather than a MEM,
so it escapes the unconditional call anti-dependence gcc 2.7's scheduler
places on every memory read -- an `extern const f32` load can never be
hoisted above a preceding call however it is spelled, which costs
loadCommonModels a 4-word shift at 329/415.

Every decompiled function writes its literals as plain literals; the
functions matched before ownership landed referenced theirs as externs
with the bytes in standalone pragmas, and were respelled byte-neutrally.
The first literal is at 4 mod 8 behind the 0x24-byte "$Revision:" pair, so
no unit may emit an .align 3 into the block -- symbol_addrs.txt types the
two 8-byte constants as f32 pairs to keep spimdisasm from doing so.

## above `#ident "$Revision: 1.17 $"`

The head of this object's .rodata run (rcsid run 20, ROM 0x6F50): the
unreferenced "$Revision:" pair every source file in this ROM emits, written
as the two `#ident` lines it came from. cc1 puts them at the head of .rdata,
unlabelled and unaligned: 0x24 bytes, the ROM's (src/game/input.c has the
measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
everything in this file that emits rodata.

## above `typedef struct RelocNode {`

The relocatable object the loader walks in func_801425D0: an s32 byte size
followed by the node itself, so the next object starts `size` bytes on.
RelocNode is MdlNode (include/draw.h) as the loader sees it before its pointers
are fixed up: every pointer an offset, a u32.

## above `typedef struct Vec3fG {`

Three globals that have to be one struct, not three scalars. As separate
scalars gcc 2.7 proves the loads cannot alias the neighbouring struct
stores and hoists them; as struct members MEM_IN_STRUCT_P pins them where
the ROM has them. The same rule applies to the fog block below.

## above `s32 func_801425D0(RelocNode **pp, s16 arg) {`

Relocation pass over one freshly DMA'd object and its two children.
D_80269F68 is the bump pointer into the staging buffer: it doubles as the
address the object was loaded at, so it is also the base every stored
offset is fixed up by, and it advances past this object before the
recursion so the children see their own base.

Two spellings are load-bearing. The header accesses go through the local
`c`, which cc1 folds to chunk-relative offsets, while everything after the
`*pp` store goes through `(*pp)`, because that store aliases the global and
forces the reload the ROM shows. And the fixups are written `f = base + f`,
not `f += base`: only that order gives `addu $v0,$v1,$v0`, and with it the
ROM's register allocation. Spelled the other way the function scores 49/76.

## above `void actorAllocParts(Actor *actor, s32 flags) {`

Attach an actor's optional sub-objects, one per flag bit. Each allocation
names itself: the "%d" ones format a running counter into a stack buffer
first, so gActBehCount and gActColCount are post-incremented in the call.

Which stores are chained decides the register allocation. unkBC/unkC0/unkC4
and unk0C/unk0D are chained so each keeps one base register; the rest are
separate statements, and the ROM reloads the base for each one.

## above `(blank)`

loadCommonModels -- 415/415 (seg 415, LCS 415), .rodata 0x80105FC0-0x80106087
byte-identical (200 bytes) from the same object.

Score:  nix-shell shell.nix --run "AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh \
            <this file> loadCommonModels '-O2 -G0'"
NOTE: SDK must be 0 (the default) for this TU.  SDK=1 selects the SDK
assembler (-march=mips2, s.d -> real sdc1), but the ROM prologue saves the
FP callee-saves as swc1 pairs (0x80142A30-3C: swc1 $f23/$f22/$f21/$f20), and
the Makefile builds draw.c.o with -march=vr4300 -O1.  Under SDK=1
even the old 412 candidate scores 402 with a -4 insn length error.

WHY IT CLOSES -- the three residual words were never a scheduling law.
The old near-miss (412/415) and its README spelled every float constant as
an `extern [const] f32 D_801060xx`.  Those are MEMs.  gcc 2.7's sched.c
gives every MEM read an unconditional anti-dependence on the last call
(visible in x.i.sched as `insn_list:REG_DEP_ANTI 333` on every such load),
so a load can never cross a call, and the README's whole analysis (birthing
promotion, tail-group generation order, "order and position not
simultaneously reachable") was correct *for MEM loads* and irrelevant to
what the ROM was built from.

The rodata block 0x80106060-0x80106084 is an ASSEMBLER-BUILT li.s pool:
1.0, 0.5, 1.0, 0.05, 1.0, 1.0, 1/45, 0.05, 1.0, 0.05 -- undeduplicated
repeats, one entry per lwc1, in instruction order (lwc1 at 0x80142AAC,
B14, BBC, C24, CA0, D1C, D24, D2C, F44, F4C hit 6060..6084 in address
order).  That is fixup_asm.py rule 6's signature exactly, and this object
owns the block (src/game/draw.c header).  So the source wrote plain
float literals.

A literal is (set (reg:SF) (const_double:SF ...)) -- no MEM, so no call
anti-dependence.  The first loop's 1.0f / 1/45 stores are loop-invariant;
loop.c hoists them into the loop pre-header (insns 988/990 in x.i.sched,
created AFTER everything else in the block, hence the highest LUIDs) right
at the end of the long call-free-for-sched basic block that starts at
.L80142D04 (calls do not end a basic block for gcc 2.7's scheduler).  With
no dependencies at all, sched1 lifts them over the eight sprintf/
crcString/objFind calls to the top of the block, and their high
LUIDs order them AFTER the a0/a1 setup of the first sprintf (insns 349/351)
and BEFORE the 0.05f for the gBall stores (insn 336).  sched1 output is
therefore  a0, a1, 1.0, 1/45, 0.05, i=0, &D_80297940, swc1 x3, jal  and
sched2's LUID tie-break preserves it -- the ROM's 0x80142D0C-0x80142D54
exactly:
    addiu a0,sp,0x10 / la a1,"crystalball.ndo" / lwc1 $f22,1.0 (6074)
    lwc1 $f20,1/45 (6078) / lwc1 $f0,0.05 (607C) / la s0,D_80297940
    swc1 $f0 -> F978+C4,C0,BC / jal sprintf / [addu s3,zero,zero]
The second loop works the same way and was already right: its 1.0f/0.05f
are hoisted to the pre-header after i=0 (0x80142F3C addu s3 ; 0x80142F44
lwc1 $f22,6080 ; 0x80142F4C lwc1 $f20,6084), which is why the old
candidate's "read D_80106080/84 directly inside the loop" matched and its
"s1 = D_80106074 before the calls" had to be a hand-placed hoist.

Minimal necessary change: only the FIRST loop's two constants need to be
literals for .text (variant lit_loop1 = 415/415).  All ten are written as
literals here because only then does the li.s pool reproduce the ROM's
.rodata: with literals everywhere the object's .rodata is the 12 strings
(cc1 string constants, first-use order, "gball.ndo" deduplicated) followed by
the 10-entry pool, and it compares equal to baserom 0x6FC0-0x7087.

INTEGRATION (how this landed in the TU):
 - sprintf's prototype became `extern s32 sprintf(void *buf, void *fmt,
   ...);` (the old 3-arg form cannot take this function's 2-arg calls); the
   rest of the TU's cc1 output is byte-identical under it.
 - the pragma for this function carried its migrated .rodata
   (D_80105FC0..D_80106084); with it gone cc1 emits the strings and
   fixup_asm.py emits the pool ahead of this function's .ent, at the same
   place in the block. No other code references those labels.
 - the candidate's stand-in structs were dropped in favour of the TU's
   types: Actor gained unk00/unk28 and the 0xE4 tail pad (no offsets
   moved), the loader's `Model` is the TU's ActSkel, and BulletKind was added next
   to Actor.

## above `p->scale.x = p->scale.y = p->scale.z = 1.0f;`

0x80142EEC-F4 swc1 $f22 (1.0, pool 6074).  Written as a literal
INSIDE the loop on purpose: loop.c hoists it to the pre-header
as a dependency-free const_double set, which is what lets sched1
lift it above the eight calls to 0x80142D1C.  An
`extern const f32` (MEM) or a local assigned before the calls
cannot reproduce that position+order (old 412/403 candidates).

## above `void buildStatMtx(void) {`

Gives every actor of kind 0x3C in the gActors list a baked matrix:
unk1C is (re)allocated as a 0x40-byte "statMtx" and filled with
translate * rotate * scale, built on the matrix stack and converted to
fixed point. Every other actor's unk1C is cleared. actorDraw builds
no transform for an actor that has one (while D_801EC87C is 0).

The else arm leaves with `continue` and the matrix work stands behind the
if/else, not inside its first arm. The ROM shows which it was, four ways
(the whole body in the first arm is 73 instructions, 61 of them the
ROM's):
 - 0x801430D0 is `beql`. The slot holds the `li $a0,0x40` of the
   allocator call, and reorg annuls it unless it finds $a0 dead on the
   fall-through. Scanning forward from there (reorg.c
   mark_target_live_regs) it counts $a0 live once it reaches the matrix
   work: the `a0 = m2` it has already moved into guTranslateF's delay
   slot leaves a marker that says so. Only an unconditional jump on the
   way overrules that, by what is live at the jump's target. With the
   work inside the arm there is such a jump, the one round the else arm
   to the loop's bottom, where $a0 is dead: `beqz`. Here the only jump is
   the arm's own, onto the work.
 - 0x801430C4 is `bnel` with the clearing store in its slot: the else
   arm is still a block of its own that only this branch reaches, so the
   store is lifted out of it. Written `if (!= 0x3C) { clear; continue; }`
   ahead of everything, the store is the fall-through and the ROM's two
   words become four (`beq`, `nop`, `j`, store: 75 instructions).
 - 0x8014317C forms &gActors again at the bottom of every pass, while
   0x3C and the two matrix addresses sit in $s3/$s2/$s1. loop.c moves an
   invariant out when threshold * uses * lifetime >= the loop's insn
   count, and takes 3 off the threshold for each one moved: 61, 58, 55,
   then 52 for the address, the fourth. This body's loop is 53 insns,
   one jump more than with the work in the arm, where it is 52 and the
   address goes to a fourth callee-saved register.
 - 0x801430F4: the result is stored before guTranslateF's arguments are
   loaded, which is the order written. With the work in the arm the
   store shares a basic block with those loads, sched1 puts it behind
   them (the loads have to lead the call by their latency) and reorg
   takes it for the call's delay slot; here the join label is between.

`l` is this file's list walk (drawScene has the note): the head is
read through the local, the end is compared with the constant address.

## above `void drawScene(void) {`

The frame's render-pass driver: opaque list, the 120-slot object array and
the wrapped list, then the same three again for the translucent pass, then
the reflection pass, then the sorted list. Emits the fog colour and
fog-position commands around the first pass and closes with a pipe sync and
a cycle-type SETOTHERMODE_H.

Each display-list site needs its own Gfx * local. Reusing one across the
three blocks makes cc1 insert a `move` at two of them.

The two list walks load through a local head pointer but compare against
the constant address of the list head. Spelling the initialiser as the
global directly gives a symbolic lw plus a second address materialisation
(one word too many); routing the comparison through the pointer too
coalesces them (one word too few). The ROM has the mix.

## above `void actorDraw(Actor *a) {`

Draw one actor: build its transform, push the animation blend matrices,
then hand the model to mdlDrawNode and pop back.

Three spellings decided this one. The `t` temp is needed because
`gDrawStatMtx = a->unk1C` followed by `if (a->unk1C != 0)` emits two loads
where the ROM has one. gDrawScale and gMdlScale must be struct members
rather than scalars so their accesses conflict with the actor's under
MEM_IN_STRUCT_P, which is what pins the ROM's load/store interleave; as
scalars the scheduler hoists all three loads to the top of the block. And
the gMdlScale stores are chained so they come out EC8, EC4, EC0 off a
single load, as the ROM has them.

The frame is 0xF8: 0x10 of outgoing args, then m0/m1/m2 at sp+0x10, +0x50
and +0x90 and the quaternion at +0xD0. cc1 lays BLKmode locals out in
declaration order at -O2, so that order is what reproduces the layout.

## above `if (D_801EC866 == 0 && actorInRange(a) == 0) return;`

Written as one short-circuit test, not nested ifs, because
tools/asm_processor.py locates a compiled function's definition by the
first line matching "name(" that does not end in a semicolon -- a call
in an `if` condition looks exactly like a definition to it, and the
function then gets emitted here instead of at its real position. See
the note in the commit message.

## above `void mdlDrawNode(MdlNode *m, f32 t, s16 c, s16 d) {`

Draws one node of an actor's model and recurses into its child (unk34) and
its sibling (unk38). The three key tracks are sampled at `t` -- position,
scale, rotation, each a binary search for the key followed by the linear
scan func_80145298 has on its own -- and composed into
translate * rotate * scale on the matrix stack. Then the render state the
node's flags ask for is brought up to date (or, in the reflection pass
D_801EC7E4, just the node's alpha set as the primitive colour), the matrix
is converted and loaded, and the node's display list or its deform mesh is
drawn. After that the points riding the node (Sub, unk3C) are given their
size, alpha and world position, and the matrix is popped again. With
gDrawUseStatMtx set (an actor that carries a ready-made matrix, gDrawStatMtx) no
matrix is built: that one is copied into the frame's matrix buffer instead.

The spellings the ROM requires:

- The matrix load and the two counters behind it are written out in BOTH
  arms of the if/else that fills the matrix, not once after it. The ROM has
  one copy (0x801445F8) because jump2's cross-jumping merged two identical
  block tails, and what gives it away is that every display-list command
  after it loads gDisplayListHead afresh (0x80144668, 0x801446B4, 0x801446D0,
  0x8014470C, 0x80144728). Written once, the load-and-bump of gDisplayListHead
  shares a cse block with those five sites, cse replaces all five loads
  with the register (as it does for consecutive commands everywhere else,
  drawScene above included), and the function is 14 instructions short.
  cse.c ends a block only at a CODE_LABEL, and the label that does it here
  is the join of the two arms, which exists through both cse passes and is
  deleted when the tails are merged. The tails have to match to the end for
  that: with `gMtxLoadDepth++` after the join instead, or gFrameMtxCount bumped in
  a statement of its own, the block comes out in another order (993/1023).
- `abs()` and then a second statement for the division, as func_80145298
  has it: abs is one insn (mips.md's abssi2), an `if` would end the block.
- sx, sy and sz get three assignments, not a chain; with the declaration
  order below that is what puts the six values in the ROM's $f22..$f30 and
  $s1.
- `frac` is the alpha's accumulator too, in two statements: the ROM divides
  and multiplies in one register.
- `pos` is a Vec3f whose members are handed to guMtxXFMF one by one and
  which is then assigned whole (three lw/sw pairs at 0x801448C8).
- The Sub entries' alpha is a variable of its own (`sa`, in $a0 where the
  display list's is in $a2), clamped in a conditional expression so that
  the pointer is fetched ahead of the test, and tested `>= 0xFF` with the
  clearing arm first.
- The guMtxXFMF call in the Sub loop reads `m->sub->unk08`, the first
  entry's, for every entry: the ROM does not add the loop's offset
  (0x80144870). That is how it is.
- gDrawStatMtx is the s32 actorDraw stores from the actor; here it is the
  address of a matrix.

## above `void meshScrollUv(Actor *a, f32 sx, f32 sz) {`

Clamps the deform mesh's wave table back after meshWaveUv has pushed it.
For each triangle it measures the widest spread of the three vertices' wave
pairs, converts that against the triangle's largest extent in x and in z
(scaled by the actor's unkBC/unkC4 when those are set), adds the resulting
per-vertex step to all three pairs, and walks the three back down again by
the measured spread if any of them crossed 0x7FFF.

`wv` and `w` walk the same table one triangle apart in time: `wv` is the
read cursor for the triangle being measured and advances in one step, `w`
is the write cursor the update loop leaves pointing past the triangle, so
the fix-up loops address it as w[-1..-3]. Keeping them separate is what
gives the ROM's two loop registers for the reads plus the running one.

## above `void meshWaveUv(MdlNode *m) {`

Animates a deform mesh: for each triangle and each of its three vertices,
feeds the vertex through the wave table and accumulates the result into
that vertex's u16 pair. D_801EC8F0 selects between the additive "ripple"
pass and the absolute "flow" pass, which rebases each pair off the stored
base pair instead of adding to it.

## above `s32 actorInRange(Actor *a) {`

Distance test against a per-object threshold. The 0x40-byte frame holds a
local array the body never reads -- cc1 still assigns BLKmode locals their
slot at -O2, so the declaration has to stay for the frame to come out the
ROM's size.

## above `void func_80145298(Anim *o, f32 t, s16 lo, s16 hi, f32 dt) {`

Samples an animation's position and rotation tracks at `t + dt`, wrapping
back to `lo` once the clock passes `lo`..`hi`. Each track is searched for
the first key past the clock; the pair around it is interpolated (linearly
for position, through quatSlerp for the quaternion) and the result is
composed into the matrix mtxToQuat publishes. A track with fewer than
two keys just uses its first key.

## Refactor step 2

`static` (each used only here; objcheck sections and functions unchanged,
symcheck 0 moved): func_801425D0, mdlDrawNode, actorInRange, and the .data
variables gActColCount, gActBehCount, D_801EC81C, D_801EC864, D_801EC866,
gMdlDepth, gMtxLoadDepth, D_801EC874, gDrawActorAlpha, D_801EC87C,
D_801EC880, D_801EC8B0, D_801EC8E0, gDrawStateDirty, D_801EC8E8, D_801EC8EC,
D_801EC8F0.
