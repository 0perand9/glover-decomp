# debug.c: matching notes

Moved out of `src/game/debug.c` in refactor step 2 (2026-12-10).

## .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802978E8,
0x80297BF4), in the order include/debug.h declares them (address
order; COMM_IN_ORDER keeps it). OWNER BY POSITION ONLY (owner ruling:
acceptable between seam records): the block lies between
src/game/prof.c's profiler tables (ending 0x802978E0) and
src/game/landload.c's block (0x80297C00), and this is the only object
with text between them; it reads the camera and the cheat switches, and
game.c binds most of the pictures. Every gap is the global
ladder's (the word at 0x80297914 pads the picture record to 8). The eight
bytes at 0x802978E0 in front, which the ladder would have filled with the
camera, are not claimed. notes/DATA_HIGH_EXTENTS.md has the extent.

## debugControls's guard (an orphaned note)

Two adjacent debug-key flags. The guard below reads both as one word; the
arms read them individually. A single u32 declaration does NOT reproduce
the arms: cc1 emits lui 0xFF / and / beql for (x & 0x00FF0000), never the
ROM's lbu at +1. So these are two u8 objects and the guard is a deliberate
word read of the pair.

## .data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFCB0,
0x801EFCC0), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence).

UNKNOWN. A word nothing in the ROM references, holding 1. Defined as
bytes because the variables behind it depend on them; the type is not
known. It is this object's by position: the block begins on the 16-byte
boundary after fill, and the next three words are this object's alone.

## gDebugWarpPlat, gBlurBias, gScreenShotCount

The platform the debug camera is following (debugControls), the bias
texBlur's blur adds to each averaged byte, and the number of the
next screenshot ("c:\n64%04d.bmp").

## forward declarations

Forward declarations for functions defined in this file,
generated from the definitions so they cannot drift.

## the #ident pair

The head of this object's .rodata run (rcsid run 34, ROM 0x99D0..0x9BA0): the unreferenced "$Revision:"
pair every source file in this ROM emits, written as the two `#ident`
lines it came from. cc1 puts them at the head of .rdata, unlabelled and
unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
pragma for D_801089D0.

## func_80180A80

Per-frame entry point for this object: run the script update, then service
the two subsystems, then re-derive the listener position at D_8028FA00 --
100 units straight out along z, pitched by -D_8028F958 and yawed by
D_8028F95C, offset from the camera at D_8028F914. Skipped entirely while
D_8028FB6C or gWorldFrozen is set. The 100.0f is this function's own pooled
literal (D_801089F4 in run 34).

## debugControls

Debug/free-camera update, called once per frame from func_80180A80. Three
things are stacked in it: a "cycle to the next/previous object" selector
over the D_802904D4 circular list, two identical camera-follow blocks over
the two camera objects (then the eye/target re-base), and a long run of
one-line debug-key handlers. Every spelling below that looks odd was
measured against the alternative; see the comment at each one. Its
literals (the string at 0x801089F8 and the late_rodata run 0x80108A20..
0x80108A9C: 1.0f x2, 10.0 x11, 10.0f, 0.2f, -0.2f, 20.0f, 3.0f x2, 2.0f x2)
are emitted by cc1 from the literals in the body, in that order.

## debugControls: the counting branch

Written as a branch; cc1 if-converts it to andi/sltu/addu.
"count += (p->unk14 & 0x80) == 0" cannot reach that: see
do_store_flag in gcc-2.7.2.3 expr.c, which rewrites any
(x & pow2) == 0 used as a value into ((x >> n) ^ 1) & 1.

## debugControls: the chained store

Chained: the first store goes through a pointer, which
wipes cse's memory table, so two statements reload
cam->unkD8.

## debugControls: the eye/target copies

Save the previous eye/target, then apply the delta the level moved
by. The "previous" copy of each vector lives in the 12 bytes right
after it (0x8028F920 / 0x8028FA0C), and the copy MUST be spelled
as element [1] of the same object, not as a store to a separately
named D_8028F920 / D_8028FA0C:

cc1 emits each copy as one movstrsi_internal insn of priority 1,
and sched1 places it wherever the ready list empties. What pins it
is a memory dependence, and sched.c's memrefs_conflict_p only sees
one when both MEMs canonicalise to the SAME symbol (a BLKmode MEM
has size 0, so any same-base access conflicts). Written as
(&D_8028F914)[1], the copy's store is D_8028F914+12, so it
true-depends on every later load of D_8028F914.x/.y/.z and anti-
depends on every store: the first copy is forced to the head of
the block and the second lands just before the first D_8028FA00
load -- exactly the ROM. With a separate destination symbol the
copies float into the first FP stall (measured: 852/946).

The same spelling also keeps the ROM's symbolic %hi/%lo operands:
the copy's destination is the first D_8028F914-based address cse
sees, so it rewrites every later access (the copy's source and all
six member accesses) as (that pseudo + k) via its related-value
table, and combine then folds each of those back to a constant
address (read off cc1 -da: x.i.combine). With the source spelled
first instead -- a separate D_8028F920 destination -- the source's
pseudo is exactly &D_8028F914, .x shares it as a plain register,
and the ROM's symbolic .x load becomes 0($reg).

## debugControls: one pointer for the ball

Every access here goes through one pointer to the
free camera, including the two 12-byte copies. Same
mechanism as the eye/target block above: with all
addresses (cam + k) the copies conflict with the
scalar loads/stores of unk34.y and unk58 in sched1, so
the first copy stays at the head of the block and the
second after the unk34.y store, as in the ROM; and
cse/combine fold each (cam + k) to a constant (the
constant pointer propagates), so every access
keeps its own symbolic %hi/%lo and each copy gets its
own la. Spelled through the named globals
(D_8029F9AC, D_8029F9B0, D_8029F9D0.., D_8029F9B8) the
symbols differ, sched sees no dependence and the
second copy is hoisted above the D_8029F9B0 store
(87/124); spelling only some of them through the
struct makes cse share one address register between
the two copies.

## debugControls: the demo cursor

This store is what makes the cursor `s16 *`: the ROM loads
the constant with `li $v0,-1`, and through a u16 pointer
cc1 gives `li $v0,0xFFFF` (measured, one word).

## debugControls: one local for the count

Same local as the loop counter above. With a second local
the ROM's registers are unreachable: the counter and
loop.c's giv swap $s0/$s1 and the count lands in $a2.
Measured -- see probe_func80180B78_loop.py.

## debugControls: `+=`

Must be "+=". Written "i = i + 0x10 - i % 0x10" fold
cancels the i against the one inside the expansion of
%, giving (i/16)*16 + 16 and no subu pair.

## takeScreenShot

Screen-shot dump: writes the 320x240 framebuffer at D_80092030 to
c:\n64NNNN.bmp on the development host as a 24-bit BMP, bottom row first.
The function owns its rodata (0x80108AA0..0x80108B44 of run 34): cc1 emits
the header's initialiser image first, 0x36 bytes padded to 0x38 by the next
string's alignment, then the seven strings in order of use. `fb` is
initialised ahead of `hdr` because the ROM loads the framebuffer address
between the header copy's alignment test and the copy itself (0x80181B68);
with `hdr` first the load lands after the whole copy.

## func_80181DC8

func_80181DC8 -- per-channel colour curve on three u8s passed by pointer
(ROM 0x80181DC8..0x80181FC0, 127 words, leaf, no frame). Channels 1 and 3
darken (t / (k*(1 - t/255) + 1)), channel 2 brightens
(t + k*(1 - t/255)*t); each result is clamped to 255.0f and written back.

WHAT CLOSED IT (103/127 -> 127/127). The 24-word residual of the old
candidate (notes/history/nearmiss/func_80181DC8_103of127.c) was FP register numbers
only: the ROM keeps the `1/255 -> product -> 1.0f-product` chain in $f6 in
all three channels, and channel 2's input float in $f2 where 1 and 3 use
$f4. Two source facts produce exactly that, and both are VALUES-LIVING-
ACROSS-BLOCKS (allocation-class) effects, not arithmetic spellings:

 1. ONE f32 `x` SHARED BY ALL THREE CHANNELS, built up in three statements
    `x = 1.0f/255.0f; x = fN * x; x = 1.0f - x;`. Because `x` is a user
    variable set in three different basic blocks it is a GLOBAL pseudo
    (local-alloc reg_qty == -1). Consequences, in order:
      - the 1/255 literal is loaded straight into `x` (lwc1 $f6 at
        0x80181DD0/E74/F10) instead of into its own constant pseudo;
      - at the sub.s (0x80181DE8/E90/F2C) local-alloc's combine_regs cannot
        tie the dying `1.0f` pseudo to the output, because the output is not
        a fresh local (reg_qty != -2) -- so `1.0f` stays its own short-lived
        local quantity and takes $f0 (lwc1 $f0 at 0x80181DE4/E8C/F28), which
        is what the ROM has;
      - global-alloc then gives `x` the first FP register free across ALL
        its three live ranges; those overlap locals in $f0 (the 1.0f), the
        input float ($f4 / $f2) and the pooled double ($f2:$f3 / $f4:$f5),
        so the first free one is $f6.
    MEASURED ALTERNATES: `x = fN * (1.0f/255.0f); x = 1.0f - x;` (shared x,
    two statements) 121/127 -- the literal becomes its own local pseudo and
    lands in $f0 (mul.s $f6,$f4,$f0); per-channel x0/x1/x2 112/127 -- each x
    is a block local again, the sub.s ties and the chain falls back to
    $f0/$f2; no `x` at all (the old single expression) 103/127.
    `x *= fN;` and `x = x * fN;` are byte-identical to `x = fN * x;` (127).

 2. A DISTINCT f32 INPUT PER CHANNEL (f0, f1, f2), separate from the shared
    result `t`. gcc 2.7 does no live-range splitting, so a single input
    pseudo would get a single hard register; the ROM's input sits in $f4
    (mtc1 at 0x80181DD4, 0x80181F18) but in $f2 in channel 2 (mtc1 $v0,$f2 at
    0x80181E7C) -- only a block-local quantity per channel, allocated against
    that block's own neighbours, can do that. `t` on the other hand spans
    each clamp branch, is global, and is $f4 in all three channels (the
    cvt.s.d $f4 at 0x80181E20/EBC/F64), so it stays ONE shared variable.
    MEASURED: one shared input `f` for all channels 68/127; per-channel inputs
    without the `x` change of point 1, 115/127.

The rest of the shape is unchanged from the old candidate and was already
exact: all three u8s are read before any is written (lbu at 0x80181DC8,
and 0x80181E28/E2C scheduled into channel 1's clamp -- the writes may alias
the reads, so this read-all/compute/write-all order is forced); the u8
locals are QImode pseudos (channels 2/3 re-extend them, `andi ..,0xFF` at
0x80181E78/F14, while channel 1 folds the zero-extend into its lbu); the
literals are plain decimals because the ROM pool is assembler-pooled from
li.s/li.d (4-mod-8 doubles, undeduplicated repeats: see
notes/history/nearmiss/README_func_80181DC8.md); the `+ 1.0` and the 0.086/0.04/
0.06 are doubles, so each channel computes in double and converts back
(cvt.s.d at 0x80181E20/EBC/F64); the three 2147483648.0f pool entries are
gcc's own float->unsigned guard for the `r = t` style u8 stores
(0x80181E38..E6C etc.), not source constants. The clamps are `if`
statements (bc1tl/bc1f at 0x80181E30/EC8/F70); a ternary scored 19/127.

## func_80181DC8: t

result, global: $f4 in every channel (see point 2 above)

## func_80181DC8: f0, f1, f2

per-channel input floats, block locals: $f4 / $f2 / $f4

## func_80181DC8: x

shared 1-t/255 chain, global: $f6 (see point 1 above)

## func_80181DC8: the reads

0x80181DC8 lbu; the other two lbu's (0x80181E28/E2C) are hoisted by
sched into channel 1's compare/branch window.

## func_80181FC4

`inline`: func_80182018 below holds one expansion of this (the flag set
and the two tests, 0x80182040 on, with the recursion still by `jal`).
It was written out by hand there; as the call it is, the object is also
the same bytes at -O3 with the keyword deleted, which the hand-written
copy was not (-O3 expanded each of its two calls once more).

## Statics (refactor step 2)

D_801EFCB0, gDebugWarpPlat, gBlurBias, gScreenShotCount (.data),
debugControls, takeScreenShot, func_80182018 (uncalled) and func_80181FC4 are
used by this file alone and are `static`. Measured: every section and function
unchanged, only the binding differs. -O2 still emits the unreferenced static
D_801EFCB0. func_80181FC4 is `static inline`: the recursion keeps its
out-of-line copy, and it stays in place (it was already the forward
declaration's static that made it local in the first measurement).

## func_80181DC8, annotated with the ROM's instructions

```c
void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 r;
    u8 g;
    u8 b;
    f32 t;  /* result, global: $f4 in every channel (see point 2 above) */
    f32 f0; /* per-channel input floats, block locals: $f4 / $f2 / $f4 */
    f32 f1;
    f32 f2;
    f32 x;  /* shared 1-t/255 chain, global: $f6 (see point 1 above) */

    /* 0x80181DC8 lbu; the other two lbu's (0x80181E28/E2C) are hoisted by
     * sched into channel 1's compare/branch window. */
    r = *arg0;
    g = *arg1;
    b = *arg2;

    /* Channel 1: darken by 0.086. */
    f0 = r;                        /* 0x80181DD4 mtc1 $v0,$f4; DD8 cvt.s.w */
    x = 1.0f / 255.0f;             /* 0x80181DCC/DD0 lwc1 $f6 (pool B44) */
    x = f0 * x;                    /* 0x80181DDC mul.s $f6,$f4,$f6 */
    x = 1.0f - x;                  /* 0x80181DE4 lwc1 $f0 1.0f; DE8 sub.s $f6,$f0,$f6 */
    t = f0 / (x * 0.086 + 1.0);    /* DF8 cvt.d.s; DFC mul.d; E0C add.d; E10 cvt.d.s $f4; E14 div.d; E20 cvt.s.d */
    if (t > 255.0f) {              /* 0x80181E24 c.lt.s; E30 bc1tl */
        t = 255.0f;                /* 0x80181E34 mov.s (likely-slot) */
    }
    r = t;                         /* 0x80181E38..E6C float->unsigned, result in $v1, kept in $t1 (ECC) */

    /* Channel 2: brighten by 0.04. */
    f1 = g;                        /* 0x80181E78 andi; E7C mtc1 $v0,$f2; E80 cvt.s.w */
    x = 1.0f / 255.0f;             /* 0x80181E74 lwc1 $f6 (pool B64) */
    x = f1 * x;                    /* 0x80181E84 mul.s $f6,$f2,$f6 */
    x = 1.0f - x;                  /* 0x80181E8C lwc1 $f0; E90 sub.s $f6,$f0,$f6 */
    t = x * 0.04 * f1 + f1;        /* EA0 cvt.d.s; EA4 mul.d; EA8 cvt.d.s $f2,$f2; EAC mul.d; EB0 add.d; EBC cvt.s.d */
    if (t > 255.0f) {              /* 0x80181EC0 c.lt.s; EC8 bc1f */
        t = 255.0f;                /* 0x80181ED0 mov.s */
    }
    g = t;                         /* 0x80181ED4..F08, kept in $a3 (F74) */

    /* Channel 3: darken by 0.06. */
    f2 = b;                        /* 0x80181F14 andi; F18 mtc1 $v0,$f4; F1C cvt.s.w */
    x = 1.0f / 255.0f;             /* 0x80181F10 lwc1 $f6 (pool B7C) */
    x = f2 * x;                    /* 0x80181F20 mul.s $f6,$f4,$f6 */
    x = 1.0f - x;                  /* 0x80181F28 lwc1 $f0; F2C sub.s $f6,$f0,$f6 */
    t = f2 / (x * 0.06 + 1.0);     /* F3C cvt.d.s; F40 mul.d; F50 add.d; F54 cvt.d.s $f4; F58 div.d; F64 cvt.s.d */
    if (t > 255.0f) {              /* 0x80181F68 c.lt.s; F70 bc1f */
        t = 255.0f;                /* 0x80181F78 mov.s */
    }
    b = t;                         /* 0x80181F7C..FB0, result in $v1 */

    *arg0 = r;                     /* 0x80181FA0 / FB4 sb $t1 (duplicated into both conversion paths) */
    *arg1 = g;                     /* 0x80181FB8 sb $a3 */
    *arg2 = b;                     /* 0x80181FC0 sb $v1 in jr's delay slot */
}
```
