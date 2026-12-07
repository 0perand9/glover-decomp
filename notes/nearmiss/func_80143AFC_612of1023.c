/* HISTORICAL, AND ITS HEADLINE CONCLUSION IS OVERTURNED. func_80143AFC
 * landed 1023/1023 (src/code_801425D0.c). The cse.c analysis below is
 * correct -- only a CODE_LABEL ends a cse block in both passes -- but "the
 * ROM's instruction stream has no branch that could create one" does not
 * follow: the label was the join of the preceding if/else, whose two arms
 * both ended in the matrix-load command, and jump2's cross-jumping deleted
 * it when it merged the two tails. See notes/nearmiss/README.md.
 */

/* func_80143AFC -- 612/1023, built 1015 insn vs target 1023 (8 SHORT).
 * Supersedes notes/nearmiss/func_80143AFC_decode.c (125/1023).  Everything in
 * that file's header still holds; this header records only what changed and
 * what is left.  Score with:
 *   nix-shell shell.nix --run \
 *     "bash tools/try_match.sh notes/nearmiss/func_80143AFC_612of1023.c \
 *      func_80143AFC '-O2 -G0'"
 *
 * ============================ CLOSED THIS SESSION ============================
 *
 * 1. Region 1 (0x801445F8-0x80144658), the address expression.  The ROM emits
 *    `sll; addiu 0x80; addu base` and a SEPARATE `lui 0x8000; subu`; the old
 *    spelling `D_8025D0C0 + D_801EC86C * 0x40 + 0x80` emits `sll; addu base;
 *    addu 0x80000080` because fold associates the `+0x80` with the
 *    `-0x80000000` through the (u32) cast.  Parenthesising the scaled index,
 *    `D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)`, buries the 0x80 inside a
 *    non-constant operand so fold cannot reach it, and both the `jal` argument
 *    and the `gfx->w1` site then match the ROM's shape exactly.
 *    `&((DlCtx *)D_8025D0C0)->mtx[D_801EC86C]` with `Mtx mtx[]` at offset 0x80
 *    produces byte-identical code and is the more plausible dress if someone
 *    wants to recover the struct; verified equivalent in a microtest.
 *
 * 2. Region 4 + the geometry-mode block's whole length.  The ROM does NOT
 *    hoist `gfx = D_80202240++` above the `flags & 8` test: it fetches and
 *    increments the display-list pointer INSIDE each of the four arms, and
 *    jump.c's cross-jumping then merges the `w0`/`w1` store pair per outer arm
 *    (merge points 0x801446E8 and 0x80144740, with `lui 0xB600`/`lui 0xB700`
 *    left in each arm).  That is exactly what the gbi
 *    gSPSetGeometryMode/gSPClearGeometryMode macro pair expands to.  Worth
 *    +6 instructions, and it made `m->flags.h.h32` share one `lhu` for the
 *    `andi 1` and `andi 8` (region 4) as a side effect -- the two tests share
 *    the load because they are now in one basic block with nothing between.
 *
 * 3. The three track lookups' `abs`.  `(f32)abs(dt)` is wrong: cc1 expands
 *    ABS_EXPR as `t = x; if (t >= 0) goto L; t = -t; L:` and `expand_abs`
 *    deliberately allocates a fresh pseudo when the target is mentioned in the
 *    operand, so it always costs a copy (`addu $v0,$a0,$zero`).  The ROM
 *    negates IN PLACE -- `bltzl $v0,+1; negu $v0,$v0` -- which is an explicit
 *    `if (dt < 0) { dt = -dt; }`.  Worth 3 instructions and it took the first
 *    segment (everything up to `jal func_80147704`) from 459 to the ROM's
 *    exact 456.  Do not "improve" this into `(f32)(dt < 0 ? -dt : dt)`: that
 *    scores 119/1023 at 1027 insn.
 *
 * 4. `sx = sy = sz = 1.0f;` is wrong; the original writes three separate
 *    assignments, `sx = 1.0f; sy = 1.0f; sz = 1.0f;`.  Same instruction count,
 *    but the chain gives sz an extra reference (it is the chain head, and sy
 *    then references it) which lifts sz to the top of global-alloc's priority
 *    order and shifts all four of sx/sy/sz/pz one callee-saved FPR.  With
 *    separate assignments `.lreg` reads
 *      reg 82 (sy): 9 refs / 512 insns    -> 3*9/512  = 0.0527
 *      reg 81 (sx): 7 / 511               -> 2*7/511  = 0.0274
 *      reg 80 (pz): 4 / 303               -> 2*4/303  = 0.0264
 *      reg 83 (sz): 6 / 508               -> 2*6/508  = 0.0236
 *    and `.greg` allocates in exactly that order, giving $f22/$f24/$f26/$f28.
 *    The ROM's order is sy, pz, sx, sz -- i.e. pz just ahead of sx, whose
 *    priorities differ by 4% -- so ONE more reference on pz (or one fewer on
 *    sx) finishes it.  Worth 8 of the 14 FPR words; the remaining 6 are the
 *    sx/pz pair at 0x80143B78 and 0x80143DB0/DB8/DD0.
 *
 * ====================== SESSION 3: THE DEFICIT IS CLOSED ======================
 *
 * The 8-instruction deficit is now a DEFINITIVE NEGATIVE RESULT.  Both of the
 * avenues left by session 2 were run to the ground; the conclusion is that the
 * ROM's eight `D_80202240` loads are not reachable from admissible C in this
 * source shape.  Do not spend another session on it.  What follows is the
 * whole mechanism, so nobody has to re-derive it.
 *
 * AVENUE 2 (a table flush / path-length limit in cse.c) IS REFUTED BY SOURCE.
 * Read gcc-2.7.2.3 cse.c.  A cse "basic block" is computed by
 * `cse_end_of_basic_block`, whose scan loop is
 *     while (p && GET_CODE (p) != CODE_LABEL) { ... p = NEXT_INSN (p); }
 * and the ONLY three things that end it are:
 *   - any CODE_LABEL (regardless of LABEL_NUSES),
 *   - a NOTE_INSN_LOOP_END, but only when `after_loop == 0`,
 *   - a NOTE_INSN_SETJMP.
 * There is no mid-block hash-table flush anywhere: `max_qty` is
 * `max (val.nsets * 2, 500) + max_reg` and overrunning it calls `abort ()`,
 * not a flush (cse_basic_block line ~8566).  The `val.nsets * 2 + next_qty >
 * max_qty` test at ~8550 governs only whether cse *extends* past a label that
 * has just become unreferenced.  `PATHLENGTH` (10) caps how many branches a
 * path may FOLLOW; hitting it does not end the block, it just falls through.
 *
 * And the fall-through arm is always in the block.  A conditional jump is
 * followed only when
 *     (follow_jumps||skip_blocks) && path_size < PATHLENGTH-1
 *     && LABEL_NUSES (JUMP_LABEL (p)) == 1
 *     && the insn before the target label is a BARRIER
 * but when it IS followed, `cse_main` does not advance `insn`; it re-enters
 * `cse_end_of_basic_block`, which flips the last TAKEN entry to NOT_TAKEN and
 * re-walks.  That DFS enumerates every path, so the fall-through arm is CSE'd
 * with the block-entry table on some pass no matter what.  Confirmed on this
 * function: the `.cse` dump's own trace prints
 *     ;; Processing block from 1829 to 2032 / to 2010 / to 1969 / to 1947 /
 *     ;; to 1899
 * i.e. one block head (insn 1829 = the matrix-block `D_80202240` load, which
 * is the join label 0x801445F8) and five path variants covering all five
 * deleted loads.
 *
 * PROVED, and worth knowing generally: a NOTE_INSN_LOOP_END does end cse1's
 * block and does restore all eight loads -- wrapping the matrix-block
 * display-list write in `do { ... } while (0)` takes `.cse` from 3 surviving
 * loads to 8.  It changes NOTHING, because cse2 (`-frerun-cse-after-loop`, on
 * at -O2) runs with `after_loop == 1`, which disables exactly that break, and
 * cse2 deletes the same five again (`.cse2` is back to 3).  So any
 * NOTE-based block break is useless here; only a CODE_LABEL works in both
 * passes, and the ROM's instruction stream has no branch that could create
 * one between the matrix push and the `m->unk18` test.  A bare `goto L; L:`
 * is deleted by jump.c before cse1 and scores exactly 612 again.
 *
 * AVENUE 1 (find an invalidating store) IS CLOSED BY AN EXHAUSTIVE GATE.
 * The cached entry is `(mem:SI (symbol_ref "D_80202240"))`: `in_memory = 1`,
 * `in_struct = 0`, non-varying address.  `invalidate_memory` drops an entry
 * only when
 *     p->in_memory && (all || (nonscalar && p->in_struct)
 *                          || cse_rtx_addr_varies_p (p->exp))
 * so for this entry ONLY `writes->all` can do it, and `note_mem_written` sets
 * `all` in exactly four cases:
 *   1. a BLKmode store (struct/array assignment) -- any address;
 *   2. `(mem (scratch))`, i.e. a clobber-everything;
 *   3. a varying-address store that is neither MEM_IN_STRUCT_P nor
 *      PLUS-addressed -- i.e. `*p = v` through a scalar pointer at offset 0;
 *   4. ANY varying-address QImode store, even `p->bytefield = v` and even at a
 *      PLUS address -- the guard is
 *        ! ((MEM_IN_STRUCT_P (x) || GET_CODE (XEXP (x,0)) == PLUS)
 *           && GET_MODE (x) != QImode)
 *      because ANSI lets char pointers alias anything.  (This one was not in
 *      the guide and is broadly useful: a single `u8` store through a pointer
 *      wipes cse's whole memory table.)
 * A CALL_INSN also invalidates everything, via `invalidate_memory (&everything)`.
 * The ROM's region 0x801445F8-0x8014465C is 26 instructions and contains
 * exactly five stores -- `D_80202240`, `gfx->w0`, `D_801EC86C`, `gfx->w1`,
 * `D_801EC870` -- no call, no `sb`, no block move.  Three are fixed-address
 * scalars (only `var`, then `invalidate` + `refers_to_mem_p` proves the
 * symbols disjoint) and two are varying MEM_IN_STRUCT_P SImode struct stores
 * (`nonscalar` only).  None sets `all`.  And there is no spare instruction to
 * host a fifth operation: a store that sets `all` costs at least one word, and
 * the ROM is only 8 words longer than this file, all 8 accounted for below.
 *
 * THE SIBLING'S EVIDENCE, RE-CHECKED FROM THE ROM AND STRONGER THAN STATED.
 * `func_801431AC` (byte-exact on main) at 0x801432F0:
 *     lui   $a2, %hi(D_80202240)
 *     lw    $a2, %lo(D_80202240)($a2)   <- ONE load for BOTH sites
 *     sw    $v0, 0x0($a2)               <- g->w0  = 0xF8000000
 *     ...
 *     sw    $a1, 0x8($a2)               <- g2->w0, folded to $a2 + 8
 *     sw    $v0, 0x4($a2)               <- g->w1
 * So cse folds `D_80202240` THROUGH the first `++` and across two `Gfx *`
 * struct stores, exactly as this file's geometry arms do (`addiu $v0,$a1,0x10`).
 * That kills, independently and from matching code, every spelling that would
 * make the load reload: `volatile`, `u32 *`, struct member, array element.
 *
 * THE LENGTH IS NOW FULLY ACCOUNTED FOR.  Measured, not guessed:
 *   this file (one shared `gfx` local)                     1015
 *   ..._611of1023_blockscoped.c (per-site `Gfx *` local)   1010
 *   blockscoped + one invalidating store (`*(u8 *)m = 3`,  1026
 *       which costs 2 words)                            => 1024
 *   minus the seg-16 alpha-clamp +1 (item B below)       => 1023  EXACT
 * So the ROM's shape is per-site block-scoped `Gfx *` locals -- which is also
 * literally what the gbi `gDma1p`/`gSPSetGeometryMode` macros expand to
 * (`{ Gfx *_g = (Gfx *)(pkt); _g->words.w0 = ..; _g->words.w1 = ..; }`) --
 * plus exactly one operation in the matrix-push region that sets `writes->all`.
 * The blockscoped file is therefore the more faithful base even though it
 * scores one word lower (611 vs 612); prefer it for future work.
 *
 * WHAT THE PRIZE IS ACTUALLY WORTH.  Segment-aligned scoring (split the
 * streams at every `jal` so the deficit's misalignment does not propagate past
 * one segment) gives 620/1023, not ~930.  Per segment, target/matched:
 *   seg  0 @80143AFC 457  365     seg 10 @80144390  86  37
 *   seg  6 @801442A4  33   17     seg 14 @80144598  89  16  (deficit)
 *   seg 11 @801444E8  23   10     seg 15 @801446FC  22   1  (deficit)
 *   seg 16 @80144754  93   37     seg 19 @80144980  30  12
 * So the deficit is worth ~94 words (segs 14+15), and the register allocation
 * is worth ~290 -- the opposite of the previous ranking.  seg 0 alone is 92
 * words and needs no length fix.  Attack seg 0, seg 10 and seg 16 first.
 *
 * ALSO TRIED AND REJECTED THIS SESSION (numerator hoisting, item C1):
 *   `frac = t - (f32)m->pos[i1].t; dt = ...; if (dt<0) dt=-dt;
 *    frac = frac/(f32)dt;`                                        594/1023
 *   same but with `dt` computed first, then the numerator          612/1023
 *       (identical output to this file -- confirms session 2's note)
 * Both put the numerator chain in the block, but sched1 orders it
 * `subu; mtc1; cvt` where the ROM has `mtc1; cvt; sub.s; subu`, and reorg then
 * fills the branch's delay slot with `sub.s` and uses `bgez` instead of the
 * ROM's `bltzl` + `negu`.  The ROM's `bltzl` is the tell: a branch-likely with
 * the TARGET-thread insn in the slot means reorg found nothing before the
 * branch it could move, i.e. the insn immediately preceding it must be the
 * `subu` that feeds it.  So the correct source puts the whole numerator chain
 * before the `subu` AND leaves the `subu` last; neither statement order tried
 * achieves that.  Read `.sched` for the base and for variant A side by side
 * before trying more spellings.
 *
 * ============================ WHAT IS LEFT ============================
 *
 * Segment counts (streams split at `jal` boundaries, target vs this file):
 *   seg 0  @80143AFC  456 / 456    (was 459 -- fixed by item 3)
 *   seg 14 @80144594   89 /  84    -5
 *   seg 15 @801446F8   22 /  18    -4
 *   seg 16 @80144750   93 /  94    +1
 * all other 20 segments are exact.
 *
 * A. THE 8-INSTRUCTION DEFICIT IS ONE PHENOMENON, fully localised.
 *    The ROM loads `D_80202240` at all EIGHT of its display-list sites.  This
 *    file's cc1 run has all 8 loads in `.rtl`/`.jump` and cse1 deletes 5 of
 *    them (`.cse` onward has 3): the one in the `m->unk18` arm and one in each
 *    of the four geometry arms.  Each deleted load costs 1-2 words, total 8.
 *    Confirm with `cc1 -da` and grep the dumps for
 *    `mem:SI (symbol_ref ("D_80202240"))` -- rtl 8 loads, cse 3.
 *
 *    What cse is doing: region 1 stores `gfx + 1` to `D_80202240`, cse records
 *    the store's value, and -fcse-follow-jumps carries the table into both the
 *    fall-through arm and the branch target (cse_end_of_basic_block re-walks
 *    each followed branch with the status flipped, so BOTH sides get it).
 *    Every later `D_80202240` read in the region becomes a register copy.
 *
 *    Why this is not simply "wrong types": the sibling `func_801431AC`, which
 *    matches byte-exactly on main, PROVES the ordinary spelling is right.  It
 *    does `g = D_80202240++; g->w0=..; g->w1=..; g2 = D_80202240++;` and the
 *    ROM reuses `$a2` there (`addiu $v1,$a2,0x8` then `addiu $v1,$a2,0x10`),
 *    i.e. the second load IS cse'd across two `Gfx*` struct stores.  So
 *    `D_80202240` is a plain `extern Gfx *` -- not volatile, not a struct
 *    member or array element (any of those would make the sibling reload) --
 *    and struct stores through a `Gfx *` do not invalidate it.
 *
 *    Mechanism proven for what WOULD invalidate it (microtest, one function per
 *    case, cc1 -O2 -G0, counting `lw $N,%lo(D_80202240)`):
 *
 *      store placed between the two sites               loads
 *      -----------------------------------------        -----
 *      global s32 / u8 / s16 / f32 (distinct symbol)      1   no invalidation
 *      global array elem, constant or variable index      1   no invalidation
 *      *ptr = v   (store through a `s32 *`)               2   INVALIDATES
 *      store to any address-taken LOCAL                   2   INVALIDATES
 *
 *    This is gcc 2.7 `true_dependence` + `fixed_scalar_and_varying_struct_p`:
 *    a cached load of a fixed scalar at a SYMBOL_REF address is exempt from a
 *    *varying struct* store, and `memrefs_conflict_p` proves two distinct
 *    SYMBOL_REFs disjoint -- but it cannot prove a REG-based or frame-based
 *    address disjoint from a symbol, so a varying NON-struct store kills it.
 *    (2.7 has no `base_alias_check`, hence the frame case.)
 *
 *    Proof that this accounts for the whole deficit: the `d1` experiment --
 *    the pre-abs-fix candidate with region 1's two words written through a
 *    `u32 *` instead of `gfx->w0/w1` -- restores all five loads and lands
 *    1031 insn, i.e. +13 on 1018; +9 is the five loads and +4 is an
 *    `addu $aN,$vN,$zero` copy in each geometry arm that appears only because
 *    `gfx` is one shared local.  So invalidation + per-arm locals lands the
 *    length.  I could NOT find a plausible source spelling that invalidates:
 *    region 1 contains only four stores (`gfx->w0`, `gfx->w1`, `D_801EC86C`,
 *    `D_801EC870`), the first two are proven non-invalidating by the sibling
 *    and the last two by the microtest, there is no label between 0x801445F8
 *    and 0x8014468C (checked against every glabel/alabel/.L in the .s, so it
 *    is not a basic-block boundary), and there is no call.  Writing the display
 *    list through a `u32 *` in this one function while the sibling uses `Gfx *`
 *    is not plausible recovered source, so it was not adopted.
 *    NEXT STEP: either find a fifth store in region 1, or read gcc 2.7 cse.c
 *    `cse_basic_block` for a hash-table flush / path-length limit that would
 *    end the block at 0x80144658.  Those are the only two ways left.
 *
 * B. seg 16, +1 instruction: the Sub[] alpha clamp at 0x80144808-0x8014483C.
 *    The ROM hoists `lw $a1,0x4($v0)` (the `m->sub[k].unk04` pointer) above
 *    the divide-result extraction and puts `sb $v1,0x20($a1)` in the delay slot
 *    of the `alpha < 0xFF` branch; this file computes the clamp first and then
 *    reloads the pointer.  Same instructions bar one.  This is the sched1
 *    "a load that feeds a store later in the block is scheduled ahead" rule.
 *
 * C. Register allocation: 100 mismatching words before 0x801445F8 (everything
 *    at or after that address is alignment fallout from A).  Five classes, all
 *    read off the `.lreg`/`.greg` dumps:
 *
 *    C1  3 sites x 16 words = 48.  The interpolation block (0x80143C94,
 *        0x80143ED8, 0x80144164).  The ROM has `(s16)i1` in $a0 and `m->pos`
 *        in $a1; this file has them swapped, and the ROM interleaves
 *        `addu; lw; addu; lw` where this file emits `addu; addu; lw; lw`.
 *        `(s16)i1` is live across the `i1 != -1` branch so it is a GLOBAL
 *        quantity; `m->pos` is local to the block after it, so local-alloc
 *        places `m->pos` first and takes $a0, leaving global-alloc $a1.  The
 *        ROM is the other way round.  Also the ROM computes the float
 *        numerator BEFORE the `subu` that forms dt: with the abs as a
 *        statement the branch splits the block and sched1 cannot hoist it.
 *        `(f32)abs(dt)` DOES give the ROM's order (the abs then sits inside
 *        the division expression, so the numerator precedes it and sched1
 *        hoists the longer chain) but costs the copy -- so the original
 *        probably has the numerator in its own statement ahead of the abs:
 *          num = t - (f32)m->pos[i1].t;
 *          dt  = m->pos[i0].t - m->pos[i1].t;
 *          if (dt < 0) { dt = -dt; }
 *          frac = num / (f32)dt;
 *        TRIED AND REJECTED: hoisting the numerator into its own statement
 *        does NOT help.  With a new `f32 num` local it scores 587/1023 and
 *        restructures the index math badly (the index lands in $v1); reusing
 *        `frac` as the temp (`frac = t - (f32)m->pos[i1].t; ... frac = frac /
 *        (f32)dt;`) compiles to output identical to this file, 605 before
 *        item 4.  So the ordering is not reachable by moving the numerator.
 *        The remaining lever is whatever makes `(s16)i1` a quantity
 *        local-alloc places before `m->pos` -- note the ROM reuses $a0 for
 *        `(s16)i1` and then for `m->pos[i1].t`, and $v0 for `m->pos[i0].t`
 *        and then for `dt`, i.e. its allocation is maximally in-place.
 *
 *    C2  6 words (was 14 before item 4).  sx and pz are still swapped:
 *        ROM sx=$f26 / pz=$f24, this file sx=$f24 / pz=$f26.  See item 4 for
 *        the exact priority arithmetic and how close it is.
 *
 *    C3  8 words.  `m->unk3C` is in $a0 in the ROM (0x8014422C, 0x8014426C),
 *        $v0 here.  Same shape otherwise.
 *
 *    C4  9 words, 3 sites (0x80143C50, 0x80143E94, 0x80144120).  A pure
 *        3-instruction rotation: ROM `addu $a0,$v1,$zero / lw $v1,0x20($s2) /
 *        sll $v0,$s0,2`, this file `sll / addu / lw`.  sched1 order in the
 *        scan-loop preheader.
 *
 *    C5  5+4 words: the 0x801444F0 alpha Gfx block ($a0 vs $a1) and the
 *        0x80144454 alpha divide ($f8/$f0/$f2 permutation).
 *
 * Note on one decode error: the ROM passes `D_80269F38` itself as
 * func_801488C0's second argument, not `(u8 *)D_80269F38 + 0x9C` -- there is
 * no `addiu $a1,$a1,0x9C` at 0x8014424C-0x80144254.  It does not change the
 * codegen measured here, so the call below is left as the decode wrote it, but
 * the +0x9C in the decode's comment is wrong.
 */

#include "common.h"

typedef struct Vec4f { f32 x, y, z, w; } Vec4f;
typedef struct Gfx { u32 w0; u32 w1; } Gfx;
typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;
typedef struct Tri { s16 v[3]; } Tri;
typedef struct Wave { u16 a; u16 b; } Wave;

typedef struct Mesh {
    /* 0x00 */ s16    count;
    /* 0x02 */ u8     pad02[0x2];
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
    /* 0x0C */ u8     pad0C[0x4];
    /* 0x10 */ Wave  *wave;
    /* 0x14 */ Wave  *base;
} Mesh;

typedef struct Key { f32 v[4]; s32 t; } Key;

typedef struct Vec3fG { f32 unk00; f32 unk04; f32 unk08; } Vec3fG;

typedef struct Part {
    /* 0x00 */ Vec3f cur;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ s16  unk18;
    /* 0x1A */ s16  unk1A;
    /* 0x1C */ u8   pad1C[0x4];
    /* 0x20 */ u8   unk20;
    /* 0x21 */ u8   unk21;
    /* 0x22 */ u8   pad22[0x92];
    /* 0xB4 */ Vec3f unkB4;
} Part;

typedef struct Sub {
    /* 0x00 */ u8    pad00[0x4];
    /* 0x04 */ Part *unk04;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ u8    pad12[0x6];
} Sub;

typedef struct Mdl {
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ s16   nScale;
    /* 0x10 */ s16   nPos;
    /* 0x12 */ s16   nRot;
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ Gfx  *unk18;
    /* 0x1C */ Key  *scale;
    /* 0x20 */ Key  *pos;
    /* 0x24 */ Key  *rot;
    /* 0x28 */ s32   nSub;
    /* 0x2C */ Sub  *sub;
    /* 0x30 */ union { u32 w; struct { u16 h30; u16 h32; } h; } flags;
    /* 0x34 */ struct Mdl *unk34;
    /* 0x38 */ struct Mdl *unk38;
    /* 0x3C */ Part *unk3C;
} Mdl;

typedef struct Mtx { u32 m[16]; } Mtx;

typedef struct Actor {
    /* 0x00 */ u8   pad00[0x26];
    /* 0x26 */ s16  unk26;
    /* 0x28 */ u8   pad28[0x74];
    /* 0x9C */ u8   unk9C[0x80];
} Actor;

extern u8      D_801EC87C;
extern u8      D_8026A144;
extern u8      D_801EC7E2;
extern u8      D_801EC7E3;
extern u8      D_801EC7E4;
extern u8      D_801EC8E4;
extern s16     D_801EC878;
extern s16     D_801EC87A;
extern s32     D_802004E0;
extern s32     D_801EC868;
extern s32     D_801EC86C;
extern s32     D_801EC870;
extern Vec3fG  D_80263AB0;
extern Vec3fG  D_80269EC0[];
extern Mtx    *D_80263ABC;
extern Gfx    *D_80202240;
extern u8     *D_8025D0C0;
extern u8      D_80284D74[];
extern Actor  *D_80269F38;

extern void  func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void  func_80149834(f32 *m);
extern void  func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void  func_801484F0(Vec4f *q, f32 *m);
extern void  func_801498CC(void);
extern void  func_80149940(void);
extern void  func_80147704(Key *a, Key *b, f32 t, Vec4f *out);
extern void  func_801C5300(u8 *a, void *b);
extern void  func_801C565C(u8 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
extern void  func_801488C0(u8 *a, u8 *b, Vec4f *q);
extern u8   *func_8017DBA0(void);
extern void  func_8013A874(void);
extern void  func_80153588(Mdl *m);
extern void  func_801528E0(Mdl *m);

void func_80143AFC(Mdl *m, f32 t, s16 c, s16 d) {
    Vec4f q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Vec3f pos;
    f32 px, py, pz;
    f32 sx, sy, sz;
    f32 frac;
    s32 dt;
    s32 alpha;
    s32 k;
    s16 i0, i1;
    s16 lo, hi;
    Gfx *gfx;
    Part *part;

    i0 = -1;
    sx = 1.0f;
    sy = 1.0f;
    sz = 1.0f;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        i1 = -1;
        if (m->nPos >= 2) {
            lo = 0;
            hi = m->nPos - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->pos[k].t == t) {
                    break;
                }
                if (t < (f32)m->pos[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nPos; k++) {
                if (t < (f32)m->pos[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->pos[i0].t - m->pos[i1].t;
                if (dt < 0) {
                    dt = -dt;
                }
                frac = (t - (f32)m->pos[i1].t) / (f32)dt;
            } else {
                i0 = m->nPos - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->pos[i1].v[0] + (m->pos[i0].v[0] - m->pos[i1].v[0]) * frac;
            pos.y = m->pos[i1].v[1] + (m->pos[i0].v[1] - m->pos[i1].v[1]) * frac;
            pos.z = m->pos[i1].v[2] + (m->pos[i0].v[2] - m->pos[i1].v[2]) * frac;
            px = pos.x;
            py = pos.y;
            pz = pos.z;
        } else {
            px = m->pos[0].v[0];
            py = m->pos[0].v[1];
            pz = m->pos[0].v[2];
        }

        i0 = -1;
        if (m->nScale >= 2) {
            i1 = -1;
            lo = 0;
            hi = m->nScale - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->scale[k].t == t) {
                    break;
                }
                if (t < (f32)m->scale[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nScale; k++) {
                if (t < (f32)m->scale[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->scale[i0].t - m->scale[i1].t;
                if (dt < 0) {
                    dt = -dt;
                }
                frac = (t - (f32)m->scale[i1].t) / (f32)dt;
            } else {
                i0 = m->nScale - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->scale[i1].v[0] + (m->scale[i0].v[0] - m->scale[i1].v[0]) * frac;
            pos.y = m->scale[i1].v[1] + (m->scale[i0].v[1] - m->scale[i1].v[1]) * frac;
            pos.z = m->scale[i1].v[2] + (m->scale[i0].v[2] - m->scale[i1].v[2]) * frac;
            sx = pos.x;
            sy = pos.y;
            sz = pos.z;
        } else {
            sx = m->scale[0].v[0];
            sy = m->scale[0].v[1];
            sz = m->scale[0].v[2];
        }

        if (m->nRot >= 2) {
            if (m->flags.h.h32 & 0x40) {
                t = (f32)(D_802004E0 % 40 + 1);
            }
            i0 = -1;
            i1 = -1;
            lo = 0;
            hi = m->nRot - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->rot[k].t == t) {
                    break;
                }
                if (t < (f32)m->rot[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nRot; k++) {
                if (t < (f32)m->rot[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->rot[i0].t - m->rot[i1].t;
                if (dt < 0) {
                    dt = -dt;
                }
                frac = (t - (f32)m->rot[i1].t) / (f32)dt;
            } else {
                i0 = m->nRot - 1;
                i1 = i0;
                frac = 1.0f;
            }
            func_80147704(&m->rot[i1], &m->rot[i0], frac, &q);
            func_801484F0(&q, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(func_8017DBA0() + 0x11C, (u8 *)D_80269F38 + 0x9C, &q);
            }
        } else {
            func_801484F0((Vec4f *)m->rot, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(func_8017DBA0() + 0x11C, (u8 *)D_80269F38 + 0x9C, (Vec4f *)m->rot);
            }
        }

        func_801C61A0(m2, px * D_80263AB0.unk00 * D_80269EC0[D_801EC868].unk00,
                          py * D_80263AB0.unk04 * D_80269EC0[D_801EC868].unk04,
                          pz * D_80263AB0.unk08 * D_80269EC0[D_801EC868].unk08);
        m0[12] = m2[12];
        m0[13] = m2[13];
        m0[14] = m2[14];
        m0[15] = m2[15];
        func_80149834(m0);
        func_801C5F20(m1, sx * D_80263AB0.unk00, sy * D_80263AB0.unk04, sz * D_80263AB0.unk08);
        func_80149834(m1);
    }

    D_801EC8E4 = 0;
    if (D_801EC7E4 == 0) {
        if (m->flags.h.h32 & 4) {
            if (D_801EC7E2 == 0) {
                D_801EC7E2 = 1;
                D_801EC8E4 = 1;
            }
        } else {
            if (D_801EC7E2 == 1) {
                D_801EC7E2 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (m->flags.h.h32 & 2) {
            if (D_801EC7E3 == 0) {
                D_801EC7E3 = 1;
                D_801EC8E4 = 1;
            }
            if (m->unk18 == NULL) {
                D_801EC7E3 = 1;
            }
            frac = (f32)D_801EC87A / 100.0f * (f32)m->unk0D;
            if (255.0f < frac) {
                frac = 255.0f;
            }
            alpha = (s32)frac;
            if (alpha != D_801EC878) {
                D_801EC8E4 = 1;
            }
            D_801EC878 = alpha;
        } else {
            if (D_801EC7E3 == 1) {
                D_801EC7E3 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (D_801EC8E4 != 0) {
            func_8013A874();
        }
    } else {
        gfx = D_80202240;
        D_80202240 = gfx + 1;
        gfx->w0 = 0xFA000000;
        gfx->w1 = m->unk0D | 0xFFFFFF00;
    }

    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_80149940();
        func_801C5300(D_80284D74, D_8025D0C0 + (D_801EC86C * 0x40 + 0x80));
        if (D_801EC87C == 1 && D_80263ABC != NULL) {
            func_801C5300(D_80284D74, D_80263ABC);
        }
    } else {
        *(Mtx *)(D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)) = *D_80263ABC;
    }

    gfx = D_80202240;
    D_80202240 = gfx + 1;
    gfx->w0 = 0x01040040;
    gfx->w1 = (u32)(D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)) - 0x80000000;
    D_801EC86C = D_801EC86C + 1;
    D_801EC870 = D_801EC870 + 1;

    if (m->unk18 != NULL) {
        gfx = D_80202240;
        gfx->w0 = 0x06000000;
        D_80202240 = gfx + 1;
        gfx->w1 = (u32)m->unk18;
    } else if (m->unk14->count != 0) {
        if (m->flags.h.h32 & 1) {
            if (m->flags.h.h32 & 8) {
                gfx = D_80202240++;
                gfx->w0 = 0xB6000000;
                gfx->w1 = 0x00020000;
            } else {
                gfx = D_80202240++;
                gfx->w0 = 0xB7000000;
                gfx->w1 = 0x00020000;
            }
            func_80153588(m);
        } else {
            if (m->flags.h.h32 & 8) {
                gfx = D_80202240++;
                gfx->w0 = 0xB6000000;
                gfx->w1 = 0x00020000;
            } else {
                gfx = D_80202240++;
                gfx->w0 = 0xB7000000;
                gfx->w1 = 0x00020000;
            }
            func_801528E0(m);
        }
    }

    if (m->nSub > 0) {
        for (k = 0; k < m->nSub; k++) {
            part = m->sub[k].unk04;
            if (part != NULL) {
                part->unk18 = (s32)((f32)m->sub[k].unk0E * D_80263AB0.unk00 * sx);
                m->sub[k].unk04->unk1A = (s32)((f32)m->sub[k].unk10 * D_80263AB0.unk04 * sy);
                alpha = m->unk0D * D_80269F38->unk26 / 100;
                if (alpha < 0x100) {
                    dt = alpha;
                } else {
                    dt = 0xFF;
                }
                m->sub[k].unk04->unk20 = dt;
                if (alpha < 0xFF) {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 | 1;
                } else {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 & 0xFE;
                }
                func_801C565C(D_80284D74, (f32)m->sub->unk08, (f32)m->sub->unk0A,
                              (f32)m->sub->unk0C, &pos.x, &pos.y, &pos.z);
                part->unk0C = pos;
            }
        }
    }

    if (m->unk3C != NULL) {
        func_801C565C(D_80284D74, 0.0f, 0.0f, 0.0f, &pos.x, &pos.y, &pos.z);
        m->unk3C->unk0C = m->unk3C->cur;
        m->unk3C->cur = pos;
        if (m->unk3C->unk20 != 0) {
            part = (Part *)func_8017DBA0();
            part->unkB4 = pos;
        }
    }

    gfx = D_80202240;
    D_80202240 = gfx + 1;
    gfx->w0 = 0xBD000000;
    gfx->w1 = 0;
    D_801EC870 = D_801EC870 - 1;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_801498CC();
        if (m->unk34 != NULL) {
            D_801EC868 = D_801EC868 + 1;
            D_80269EC0[D_801EC868].unk00 = sx;
            D_80269EC0[D_801EC868].unk04 = sy;
            D_80269EC0[D_801EC868].unk08 = sz;
            func_80143AFC(m->unk34, t, c, d);
            D_801EC868 = D_801EC868 - 1;
        }
        func_801498CC();
        if (m->unk38 != NULL) {
            func_80143AFC(m->unk38, t, c, d);
        }
    }
}
