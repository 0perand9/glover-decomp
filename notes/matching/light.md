# src/game/light.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10). Each section is the
comment that stood at that place in the code, verbatim, unless marked.

## .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80297C30,
0x80299208), in the order include/light.h declares them (address
order; COMM_IN_ORDER keeps it). Every gap is the global ladder's: the
four bytes at 0x80297C34 put the light slots (8-aligned SDK Lights) on 8
(notes/DATA_HIGH_EXTENTS.md).

## Rodata run 36

The head of this object's .rodata run (rcsid run 36, ROM 0xA4F0..0xA590):
the unreferenced "$Revision:" pair every source file in this ROM emits,
written as the two `#ident` lines it came from. cc1 puts them at the head
of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
They have to stay ahead of everything in this file that emits rodata. Until
this was done the pair was a GLOBAL_ASM pragma for D_801094F0.

## lightsEmit

Emits this frame's lights. Each live registry entry becomes one 12-byte
Light in the gLightBuf buffer plus a gSPLight referring to it, and the
ambient at &gLights closes the list. gLightBufCount is the global light
counter, capped at 100 slots. The arg0->unk28 & 0x10000 arm skips entries
flagged unk09 == 2 and so emits count - unk5A lights, which is the count
lightsUpdate maintains in unk5A.

Three spellings the ROM's codegen pins down:

- gLightBufCount and gFrameIndex are read into locals *before* the six float
  conversions. The ROM's two loads sit in the loop body's first basic block
  while the shift-and-add forming the light address sits in the join block
  after the last conversion, and a single &gLightBuf[gLightBufCount][...]
  cannot straddle a basic-block boundary (fixuns_truncsfsi2 is a
  define_expand with real labels, so each conversion ends a block).

- the light address adds the array base *last*, (idx*32 + sub*16) + base.
  &gLightBuf[idx][sub] folds the other way, to idx*32 + (sub*16 + base),
  and costs 42 words. The gSPLight argument below is written with the array
  form precisely because the ROM emits that second association there.

- every local is function-scope, which is what stops sched1 from promoting
  the "l =" insn. With a block-scope Light *l the pseudo has a single set,
  adjust_priority plants it immediately before its first use, and the
  0x03000010 constant is pushed to the head of the block ahead of the
  address -- which then takes $a3 away from idx and rotates four more
  registers.

## lightTurn

Per-frame turn of one light: add the two spin rates to the angle pair
(uv), step each angle towards its target (duv) by at most unk54 either way,
wrap it, and rebuild the light's direction as (0, 0, 127) rotated by the
two angles.

The clamp is `angle += cond ? a : b`, one statement per sign of the
difference, and the ROM says so: fold distributes the `+` over the ?: with
the left operand in a SAVE_EXPR, which is the one construct that loads
n->uv[i] ONCE ahead of the inner branch (0x80189984, 0x801899A4, each
between the compare and its bc1) and then adds in both arms (0x80189994 /
0x801899B8, and the `+ -unk54` arm folded to the sub.s at 0x801899B4). The
same statement accounts for the pointer: the lvalue's address is taken
before the right-hand side is expanded, once per outer arm, and after
loop.c reduces it that is the `addu $v0,$s1,$zero` in the two branch delay
slots (0x8018998C, 0x801899AC) feeding the single cross-jumped store at
0x801899BC. Written as four `n->uv[i] = t + ...` assignments under nested
ifs it is 82 instructions against the ROM's 84, with three loads; with an
explicit `f32 *u` it gets a second induction variable
(notes/history/nearmiss/README_code_80188F90.md has both).

## ribbonQueue

ribbonQueue -- queue a ribbon request (pos -> dir) in the first free slot
of gRibbons[50], unless the segment midpoint is too far from the camera.
118/118, byte-exact. Only caller: src/game/bullet.c.

ROM map (vram):
  80189E78..80189EF4  prologue (arg4/arg5 lbu, arg6/arg7 lhu -- hence u8
                      and a 16-bit type in the definition; arg7's lhu does
                      NOT make it unsigned: it is only ever stored to the
                      16-bit unk1E, and with `s16 arg7` cc1 emits the same
                      lhu. Its sign is decided by the caller
                      buzzerUpdate in src/game/worldobj.c, which loads
                      the argument with lh, so s16. arg6 is stored to
                      unk1C the same way and nothing decides its sign;
                      u16 is kept), vec3Combine(&mid, pos, 0.5f,
                      dir, 0.5f); the two 0.5f are one pool entry
                      (D_80109540) -- identical f32 literals in one function
                      share a constant-pool slot.
  80189EF8..80189F04  vec3DistSq(&mid, &D_8028F914)
  80189F08..80189F2C  (f32)(gViewFar * gViewFar), c.lt.s, early return
  80189F30..80189F58  free-slot scan, unk1C (+0x1C) == 0, stride 0x28
  80189F5C            i == 50 -> return
  80189F64..80189F68  lui/addiu gRibbons into $a0 -- the standalone base
                      load that only `tbl = gRibbons` produces (see 2.)
  80189F6C..80189F8C  i*40 expansion, row = $v0 + $a0, .pos 3-word copy
  80189F90..80189FAC  addiu $a0,$a0,0xC (gRibbons+12 rewritten against the
                      live base), .dir 3-word copy
  80189FB0..8018A00C  unk18..unk1B sb, unk1E sh, unk20/unk24 swc1, unk1C sh
                      (symbol+%lo form: each store is its own gRibbons[i]
                      reference, not through tbl)

Two spellings are forced by the ROM and are not free choices:

 1. The guard is written call-first:
        if (vec3DistSq(...) > (f32)(gViewFar * gViewFar))
    With the int->float conversion spelled first its cvt.s.w result is live
    across the call, takes callee-saved $f20, pushes arg8/arg9 up to
    $f22/$f24, adds a second swc1/lwc1 save pair and grows the frame by 8.
    Measured: that alternate is not length-exact.

 2. `tbl` holds the table base and the .pos copy goes through it. This is
    the POSITIVE reconstruction of a pointer local, proven by the
    scalar-pointer-holding-address law (one load / one base register for
    consecutive writes exactly when the write goes through a scalar pointer
    variable that holds the address), the same law that closed spDraw at
    813/813:
      - The ROM materialises the table base (lui/addiu gRibbons) into a
        register as a STANDALONE instruction before the i*40 expansion. An
        array reference can never do that: expand_expr's both_summands puts
        the MULT first in the address rtx ("put a multiplication first"),
        and force_operand expands operand 0 before forcing operand 1, so a
        plain gRibbons[i] always emits the symbol's lui/addiu immediately
        before the addu. A base register born early IS the trace of a
        pointer variable assigned the array.
      - Measured alternates (this pass, SEGSCORE, -O2 -G0):
        all ten stores on gRibbons[i] (no tbl) .......... 104/118
        `tbl = gRibbons;` assigned but unused ............ 104/118
          (flow deletes the dead local -- it must be USED)
        .pos AND .dir through tbl[i] ...................... 116 insns
          (cse shares one row address and reaches .dir at +0xC off
           it; the ROM's separate addiu $a0,$a0,0xC + addu is gone)
        every store through tbl[i] ........................ 100 insns
          (the eight scalar stores lose their symbol+%lo form)
        this spelling ..................................... 118/118
      Only the .dir copy on the symbol gives gRibbons+12 as a distinct
      constant, which cse then rewrites against the live base register
      as the ROM's `addiu $a0,$a0,0xC` (80189F90). The eight scalar
      stores keep the lui/addu $at/%lo form (80189FB0..) that only a
      symbol reference produces.
    cc1 -da `.sched` confirms sched1 reproduces generation order here
    (rank_for_schedule tie -> INSN_LUID), so the residual was a
    generation-order fact that only the pointer local supplies.

unk1C is written LAST (8018A00C): ribbonsDraw treats a non-zero unk1C
as "slot live", so this sh is the publish store; moving it changes the
store order the ROM pins (all ten stores conflict through one symbol).

## ribbonDraw

ribbonDraw -- draw one deferred request as a two-vertex-wide jagged
ribbon. 606/606, byte-exact. Only caller: ribbonsDraw (once per live slot).

Emits gDPSetPrimColor(r,g,b,0xFF), builds a chain of n+1 points from *pos to
*dir in gRibbonPoints[14], jitters the interior points by a random amount
scaled by the segment length, converts each point plus a sideways offset
(rotated by the angle D_8028F95C) into a pair of Vtx in *gVtxHead,
then emits gSPVertex(2n+2) and n pairs of G_TRI2 (0xB1) words.

ROM map (vram; call-bounded segments as SEGSCORE splits them):
  8018A050..8018A1A8  prologue, PrimColor (0xFA000000), step = 1.0f / n
                      (D_80109544), chain ends, delta * step
  8018A1AC..8018A1FC  loop 1: dst/q element pointers (point chain)
  8018A200..8018A238  sqrtf (inline sqrt.s, NaN path calls func_801C4030)
  8018A23C..8018A270  step = |delta| * 1.4 * scale (double D_80109548)
  8018A274..8018A598  loop 2: jitter, flags & 4 / & 8 / else, nine
                      randInt calls (2147483648.0f = the (u32) cast's
                      fix-up constant), i == 1 || i == n-1 halving by 0.5
  8018A59C..8018A85C  loop 3: the Vtx pairs; first vertex 8018A5E8..8018A690,
                      width table 8018A694..8018A754, vec3RotateY at
                      8018A778, second vertex 8018A780..8018A850
  8018A860..8018A8B4  gSPVertex (0x04000000 | ...), gVtxHead += i * 2
  8018A8B8..end       loop 4: two G_TRI2 words per segment

The closing fact (this pass): the six coordinate stores are written
`= (s32)<float>`. Without the cast the function is 593/606 at exact length,
and the 13 words are one phenomenon at two sites (8018A5E8, 8018A7C0): the
Vtx element address `addu $a0,$s0,$v0` lands after the trunc.w.s/mfc1
instead of before it, which also renames the converted value $v0 -> $v1.
Read off cc1 -dS (x.i.sched), basic block of the first vertex:
  - Assigning a float straight to an s16 field expands fix_truncsfsi2 with
    destination (subreg:SI (reg:HI n) 0). sched.c's birthing_insn_p only
    recognises (set (reg ...)) -- a SUBREG destination is never a birth, so
    that insn keeps its plain priority.
  - The address insn (set (reg:SI A) (plus s0 base)) IS a birth (single
    set, live below), so adjust_priority raises it to max_priority =
    LAUNCH_PRIORITY when it becomes ready; scheduling bottom-up, it is taken
    first and planted directly above the sh -- our wrong order.
  - With `(s32)` the conversion is (set (reg:SI t) (fix:SI ...)) and the sh
    stores (subreg:HI t). Now the fix is a birth too, both ready insns tie
    at LAUNCH_PRIORITY, and rank_for_schedule's tie-breaks take the
    conversion first: the ROM's lw / lwc1 / addu / trunc / mfc1 / sh.
The cast is applied uniformly to all six coordinates (x/y/z of both
vertices) -- one consistent spelling, not a per-site patch. Measured: the
cast on x alone (both vertices) is also 606/606, because y/z already come
out in ROM order (their address is the cse-shared $a0, no new birth);
neither form changes any other word. The uniform form is the one landed
since it is the natural source (an (s32) of a float into a short field,
e.g. through an int-typed macro) and has no unexplained asymmetry.

Everything else, each by measurement (carried from the 593/606 near-miss):
 - all three point-chain loops use element pointers, not array subscripts;
   the first loop needs its own pair (`dst`, `q`) because a pointer live
   after the loop is not loop.c-`replaceable` and costs an inserted
   move-insn (+2 words, and 449 -> 582 LCS across the three loops).
 - `step` and the jitter amplitude are ONE f32 local. Two separate locals
   put the reciprocal in caller-saved $f8; the ROM has both in $f20, which
   only happens if they are the same pseudo. Worth 38 words.
 - the index is cast: `(f32)i * (5.0 / n)`, giving cvt.s.w + cvt.d.s where
   a plain `i` gives one cvt.d.w. Three sites; the whole old length error.
 - the G_TRI2 word ORs the 0xB1000000 in LAST. Writing it first, as gbi.h's
   gSP2Triangles does, leaves the constant in the innermost `or`; fold's
   associate wants var-then-con and the ROM agrees. 10 words.
 - `1.4`, `0.5`, `3.0`, `5.0`, `10.0` are doubles (cvt.d.s / mul.d /
   cvt.s.d) and `1.0f`, `2.0f`, `8.0f` floats; the two undeduplicated
   `10.0` pool entries (D_80109570, D_80109578) are two source literals.
   Pool order D_80109544..D_80109580 = first-use order in this body.
 - the colour stores are four separate gVtxHead[...] array references:
   the ROM reloads gVtxHead before each sb (8018A654..8018A690) -- a QImode
   store may alias the pointer variable itself, so cse forgets it. A Vtx *
   local for the vertex (assigned per vertex) instead grows the function to
   611 and spills (measured 531/606 LCS), so the coordinate stores are
   array references too.
 - colour bytes are the constant 0xFF held in $s3 for the whole loop.

## Other comments that stood in the code

- gLightBuf is 0xC80 bytes, exactly 100 slots of two lights (one per
  viewport, indexed by gFrameIndex); the next symbol, gAmbientR, starts right
  after it.
- Fog: same layout the byte-exact draw.c and screen.c recovered. The
  `enable` flag at +3 is what splat calls D_801ED403; spelling it as the
  member is what the ROM's schedule requires -- a struct reference conflicts
  with the display-list stores made through a Gfx *, so the load cannot float
  above them the way a bare scalar's would.
- gRibbonPoints: ribbonDraw's point-chain scratch (n <= 13, 14 slots).
- lightFree: declared inline, and genuinely inlined into lightsUpdate: that
  call site has this whole body open-coded, down to spilling the parameter to
  its own stack slot for jfree. A non-static "__inline" still emits the
  out-of-line copy the rest of the game calls. (So it is not made `static`:
  a static inline whose every call is inlined would lose that copy.)

## Refactor step 2

`static` (each used only here; objcheck sections and functions unchanged,
symcheck 0 moved): lightBAdd (was func_80189098), lightFill, lightTurn,
lightFadeStep, lightSetDir, ribbonDraw.

Not made static, though used only here: the .bss variables D_80297C30,
gLightBuf, gLightsB, gRibbonPoints, gRibbons. Their block needs light.h's
records (Lights, Ribbon), so the header comes first, and its `extern`s for
the other globals would then be the first declarations and reorder the block
around a static (include/README.md, the .bss rule).
