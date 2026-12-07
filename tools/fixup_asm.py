#!/usr/bin/env python3
"""
Rewrite cc1 output so modern binutils produces the bytes the period assembler did.

Two rewrites:

1. move -> addu
   GCC 2.7 emits "move $d,$s". The period assembler expanded that to addu; GNU as
   expands it to or (0x00001821 vs 0x00001825).

2. hazard nop after an FP compare
   The period assembler targeted MIPS II, where the condition flag written by
   c.cond.fmt is not readable by the very next instruction, so it inserted a nop
   before bc1t/bc1f. GNU as targeting vr4300 (MIPS III) does not. Measured over
   the ROM's .text: 2025 FP compares are followed by a nop and none are
   back-to-back, so this is unconditional.

--sdk: the N64 SDK library objects (everything above vram ~0x801BB700) went
   through a DIFFERENT assembler from the game's own code, and two of the
   rewrites below are wrong for them. Passing --sdk leaves "s.d"/"l.d" and
   "li.s"/"li.d" alone so GNU as (invoked as -march=mips2 -G 0 for those TUs)
   expands them the way that assembler did: s.d becomes a real sdc1, and li.s
   becomes lui(/ori)/mtc1 rather than a .rodata pool entry. That assembler also
   inserts a hazard nop after a coprocessor move whose destination the next
   instruction reads -- 170 of 174 such pairs above 0x801BF918 carry one and
   0 of 1118 below 0x801BB6A0 do -- which -march=mips2 also reproduces.

3. sdc1/ldc1 -> swc1/lwc1 pairs
   cc1 emits sdc1/ldc1 for doubles regardless of ISA, expecting the assembler to
   macro-expand them for MIPS I. Assembling for vr4300 (MIPS III) keeps them as
   real instructions, but the ROM has the expanded word pairs. Assembling the
   whole file as -march=mips1 would fix this one case and break far more, so the
   expansion is done here instead.

   Big-endian, so the high word (odd register) goes at the lower address:
       sdc1 $f12, 0x8($fp)  ->  swc1 $f13, 0x8($fp)
                                swc1 $f12, 0xC($fp)
"""
import re
import struct
import sys

# c.cond.fmt -- an FP compare writing the condition flag
FPCMP = re.compile(r'^\s*c\.[a-z]+\.[sd]\s')
# bc1t / bc1f -- a branch reading it
FPBR  = re.compile(r'^\s*bc1[tf]l?\s')
# An FP multiply followed immediately by another FP multiply always carries a
# nop between them in this ROM: 114 such pairs, every one separated, zero
# back-to-back. No other FP pairing ever is -- mul.s->add.s is 415 adjacent
# and 0 separated, sub.s->mul.s 162/0, mul.s->div.s 89/0. Same evidence shape
# as the compare/branch rule above, so the period assembler treated
# multiply->multiply as a hazard and GNU as does not.
FPMUL = re.compile(r'^\s*mul\.[sd]\s')
# Directives and comments carry no bytes, so they may sit between the
# compare and the branch without affecting the hazard.
SKIPPABLE = re.compile(r'^\s*(#|\.set\s|$)')
# A branch with a label target, e.g. "bgez $v1, .L801CA9DC".
BR_LBL = re.compile(r'^\s*b[a-z0-9]*\s+.*?,\s*([$.\w]+)\s*$')
FPDIV = re.compile(r'^\s*div\.[sd]\s')
FPANY = re.compile(r'^\s*(add|sub|mul|div|neg|abs|mov|cvt|trunc|c)\.[sdw]')
LABEL = re.compile(r'^([$.\w]+):')
BR_ANY = re.compile(r'^\s*(b[a-z0-9]*|j|jal|jr)\s')
NOREORDER = re.compile(r'^\s*\.set\s+noreorder\s*$')
# A coprocessor move in EITHER direction, and the branches whose delay slot may
# then read it. See pass 1c. mtc1/dmtc1/ctc1 are here because the hazard is the
# move's, not the destination file's: the SDK assembler flushed an mtc1 ahead
# of a branch it could not schedule for exactly as it flushed an mfc1.
COPMOVE = re.compile(r'^\s*(mfc1|dmfc1|cfc1|mfc0|cfc0|mtc1|dmtc1|ctc1|mtc0|ctc0)\s+(\$\w+)\s*,')
BRANCH = re.compile(r'^\s*(j|jal|b|beq|bne|beqz|bnez|blez|bgtz|bltz|bgez|bgezal|bltzal|bc1[tf])l?\s')
# Instructions whose FIRST operand is read rather than written. For everything
# else a leading "$r," is a destination, and writing a register is not a hazard.
FIRST_IS_SOURCE = re.compile(r'^\s*(s[bhwdc]|sw[lr]|swc1|sdc1|beq|bne|blez|bgtz|bltz|bgez|j|jr|jalr|mult|multu|div|divu|teq|tne|mtc1|ctc1|mtc0)\w*\s')


def reads_reg(line, reg):
    """Does this instruction read REG? Conservative in the safe direction: a
    register that only appears as a destination does not count."""
    text = line.split('#')[0].rstrip()
    if not text.strip():
        return False
    parts = text.split(None, 1)
    if len(parts) < 2:
        return False
    ops = [o.strip() for o in parts[1].split(',')]
    if not FIRST_IS_SOURCE.match(text) and ops:
        ops = ops[1:]
    return any(re.search(r'(?<![\w$])' + re.escape(reg) + r'(?![\w])', o)
               for o in ops)


# Symbol-plus-base memory access, e.g. "lw $5,sym($3)". GNU as expands this
# using the destination register as scratch whenever dest != base; the period
# assembler always used $at. When dest == base, GNU as is forced to $at too and
# already agrees, so only the dest != base case is rewritten here.
#
# The SDK library objects are the exception, and only for GPR LOADS: under
# --sdk a symbol-plus-base GPR load is left for gas to expand, while stores and
# coprocessor loads keep the rewrite.
#
# JUSTIFIED EMPIRICALLY, NOT REGIONALLY, and the difference matters. The rule
# arrived with a table claiming the SDK region splits totally -- 5 of 5 GPR
# loads on their own destination, 0 on $at. That does not reproduce. Counting
# lui/addu/op triples where the load's base is the lui target, over the REAL
# library region (0x801C4030 and up, not 0x801BF918: the band below that is the
# audio front end, which is game code -- a trap that has now caught two
# separate agents):
#
#   0x801C4030+   GPR loads: 4 on dest, 14 on $at
#   game code     GPR loads: 836 on $at, 0 on dest
#
# So there is no clean "SDK loads use dest" rule in the ROM's bytes. What IS
# true, and is the whole basis for this rule, is narrower: for the SDK TUs we
# actually compile, cc1's `sym($base)` GPR loads match gas's unaided expansion.
# The 14 $at sites are not counter-examples to that -- they sit in hand-written
# .s objects fixup never processes (exceptasm, setintmask) or in objects where
# cc1 emitted the already-expanded form, so SYMBASE never matches them at all.
# Whether the ROM's bytes use $at or dest is a separate question from whether
# cc1 emitted the macro form that this rule rewrites.
#
# Verified SAFE by full rebuild with no source change: byte-for-byte identical,
# so nothing currently matching is disturbed. Verified USEFUL by three
# functions going exact: __osEPiRawStartDma 115/115, __osEPiRawReadIo 100/100,
# __osEPiRawWriteIo 81/81, each exactly three words short without it.
#
# It passes the test in MATCHING_GUIDE's "What belongs in fixup_asm": cc1 wrote
# `lw $5,sym($3)` and left the scratch register to the assembler, so the
# assembler had latitude here. The rule makes fixup do LESS, deferring to gas.
#
# The offset is SIGNED. The group took `sym+off` only until func_80123514
# (code_8011C7F0): for
#     D_801E7390[D_801E7530[0].unk03].unk02[D_801E7530[0].unk11 - 16]
# cc1 folds the constant part of the index into the symbol and writes
#     lbu  $3,D_801E7390-14($2)
# which the `+`-only group did not match, so the line went to GNU as as it
# was and came back with the DESTINATION as scratch:
#     lui $v1,%hi(D_801E7390-14) / addu $v1,$v1,$v0 / lbu $v1,%lo(D_801E7390-14)($v1)
# The ROM has $at there (0x80123B68..70), as at every `+` site:
#     lui $at,0x801E / addu $at,$at,$v0 / lbu $v1,0x7382($at)
# This is the rule above with an omission mended, not a second rule. The
# captured text is not parsed: `sym-14` is re-emitted whole inside %hi() and
# %lo(), which gas takes as it takes `sym+14`. One other line of the shape is
# in the tree's 168 .raw.s, `lw $2,D_801F6128-4($2)` in func_8010F520
# (code_8010E0D0); its destination is its base, so the rule leaves it alone
# with either group. Measured with this change ALONE (func_80123514 still
# assembly), from an empty build/: 0 of 168 .raw.s, 0 of 168 .fixed.s and
# 0 of 382 objects differ; make verify OK byte-for-byte.
SYMBASE_SDK_SKIP = ("lw", "lh", "lhu", "lb", "lbu")
SYMBASE = re.compile(
    r'^(\s*)(lw|sw|lh|lhu|lb|lbu|sh|sb|lwc1|swc1)\s+'
    r'(\$[a-z0-9]+),\s*([A-Za-z_]\w*(?:\s*[+-]\s*[0-9A-Fa-fx]+)?)\((\$[a-z0-9]+)\)\s*$')

# Three-operand div/divu macro. GNU as puts the div itself in the delay slot of
# the divide-by-zero check; the period assembler emitted the div first and
# padded the branch with a nop. Verified over the ROM's .text: 81 divides are
# followed by the check branch and none precede it.
# rem/remu are the same assembler macro as div/divu -- same hardware op, same
# divide-by-zero (and signed overflow) checks -- differing only in taking the
# result from HI instead of LO.
DIV = re.compile(r'^(\s*)(div|divu|rem|remu)\s+(\$[a-z0-9]+),\s*(\$[a-z0-9]+),\s*(\$[a-z0-9]+)\s*$')

# Bare-symbol GPR load/store, e.g. "lh $3,sym". GNU as expands this to a
# lui/op pair but counts the macro as ONE instruction when checking the
# mflo/mult hazard, so it pads with a nop the period assembler did not need.
# Measured over the ROM's .text: all 14 mflo->mult pairs have exactly two
# instructions between them and none have fewer.
# A load may use its destination register as the address scratch; a store may
# not, because that register holds the value being stored, so it uses $at.
BARESYM_LOAD  = re.compile(
    r'^(\s*)(lw|lh|lhu|lb|lbu)\s+(\$[a-z0-9]+),\s*'
    r'([A-Za-z_]\w*(?:\s*\+\s*[0-9A-Fa-fx]+)?)\s*$')
BARESYM_STORE = re.compile(
    r'^(\s*)(sw|sh|sb)\s+(\$[a-z0-9]+),\s*'
    r'([A-Za-z_]\w*(?:\s*\+\s*[0-9A-Fa-fx]+)?)\s*$')

MOVE = re.compile(r'\bmove\s+(\$[a-z0-9]+),\s*(\$[a-z0-9]+)')
# cc1 emits the assembler macros "s.d"/"l.d", not sdc1/ldc1. Two operand forms:
#   s.d $f12,8($fp)        -> base register
#   s.d $f0,D_801ED3A8     -> bare symbol, needs $at to form the address
DFP_BASE = re.compile(r'^(\s*)(s\.d|l\.d)\s+\$f(\d+),\s*(.+?)\((\$[a-z0-9]+)\)\s*$')
DFP_SYM = re.compile(r'^(\s*)(s\.d|l\.d)\s+\$f(\d+),\s*([A-Za-z_][A-Za-z0-9_]*)\s*$')

# 6. li.s / li.d into an FP register -> a read-only constant pool
#
# cc1 never materialises a floating constant itself; it emits the assembler
# macro "li.s $f0,2.55e2" and leaves the choice to the assembler. GNU as builds
# the value in $at and moves it across (lui/mtc1) whenever the low half is zero.
# The period assembler always appended the value to the object's .rdata and
# loaded it, which is why these constants exist in the ROM at all.
#
# The ROM shows how its pool was built, and the rule is mechanical:
#   * entries in first-use order, one per li, with no deduplication -- 1.0f and
#     255.0f each appear three times in func_80181DC8's pool;
#   * no alignment for a double, which is why two of that pool's doubles sit at
#     4-aligned addresses where cc1's own pool would have 8-aligned them.
# Both are the tells MATCHING_GUIDE.md lists for assembler-pooled data.
#
# The pool goes just ahead of the function's .ent, after whatever .rdata cc1
# already emitted there for its string literals: in func_801877C0 the strings
# come first and the four constants close the block.
#
# A file whose object owns no .rodata must not reach here -- the pool would be
# bytes the ROM has no room for. fixup_asm has no way to know that, so the
# caller does: only a .c whose translation unit owns a rodata block may use a
# floating literal.
LI_FP = re.compile(r'^(\s*)(li\.s|li\.d)\s+\$f(\d+),\s*(\S+)\s*$')
ENT = re.compile(r'^\s*\.ent\s+(\S+)')
END = re.compile(r'^\s*\.end\s+(\S+)')

# 7. hazard nop between a floating multiply and any following floating multiply
#
# The period assembler padded every multiply that is followed immediately by
# another multiply. Every other FP-arithmetic pairing issues back-to-back,
# which is why this is a rule about mul->mul and not about FP latency in
# general. Counted over the whole of the ROM's .text, classifying every
# adjacent pair of add/sub/mul/div by opcode and by whether the second reads
# the first's result:
#
#                    back-to-back   with a nop
#     mul.s -> mul.s  dependent          0           21
#     mul.s -> mul.s  independent        0           82
#     mul.d -> mul.d  dependent          0            5
#     mul.d -> mul.d  independent        0            4
#     mul.d -> mul.s  independent        0            2
#     everything else               ~1300             0
#
# So the nop does NOT depend on the pair being dependent, and does not depend
# on the two multiplies sharing a format. This rule was originally written
# with both of those conditions and it under-padded 88 of the ROM's 114
# mul->mul sites -- every one of them a function that could never have matched
# and would have looked like an unexplained one-word deficit. It cannot
# regress an already-matched function: a matched function's instruction stream
# *is* the ROM's, and the ROM has no back-to-back mul->mul anywhere.
#
# (one lone add.d -> mul.d at 0x801CA9D8 carries a nop against 10 that do not;
# that pair is not a multiply pair and is left alone.)
#
# 7a. ...and between a floating multiply and an integer `mult` directly behind it
#
# The same pad, for one more instruction: an FP multiply followed immediately
# by the integer multiply `mult`. ONE site in the game's .text, so this is not
# a rule the ROM states a hundred times over like the one above. It is here
# because it EXTENDS that measured rule to the instruction the same hazard
# plausibly covers (the period assembler treating "a multiply behind a
# multiply" alike, whichever unit does it), and because the ROM shows the
# asymmetry a hazard rule predicts and a coincidence would not: the pair is
# padded in the order FP-then-integer and left back-to-back in the order
# integer-then-FP, at every site there is.
#
# Every mul.s/mul.d in the game's .text (0x8010C920..0x801BB6A0, 2550 of
# them) by what directly follows it (notes/code_8012C5E0/scan_fmul_imul.py):
#
#     followed by      back-to-back   with a nop
#     mul.s / mul.d          0            67
#     mult                   0             1    0x8012F6B8, func_8012EFD0
#     multu                  0             0
#     div / divu             0             0
#     dmult .. ddivu         0             0
#     anything else       2482
#
# and the reverse, every mult/multu (182) by whether an FP multiply follows:
#
#     mult  -> mul.s/d       4             0    0x80113728, 0x80113908,
#                                               0x80113AEC, 0x80113CD0
#                                               (func_80112F80)
#     multu -> mul.s/d       0             0
#     neither              178
#
# So: `mult` ONLY. `multu`, `div`, `divu` and the 64-bit forms have no site
# behind an FP multiply, what the assembler did there is not shown, and the
# rule does not reach them. The reverse order is not padded.
#
# What stands between the two: nothing. In cc1's output for func_8012EFD0 the
# lines are `mul.d $f0,$f0,$f2` and `mult $4,$3`, adjacent, with no label and
# no `.set` between them, so the one site is a straight fall-through pair. The
# lookahead is the mul->mul rule's own (it skips comments and directives and
# stops at a label), so a `mult` that is a branch target behind an FP multiply
# is NOT padded: the ROM has no such site either way.
#
# Measured when it went in, with func_8012EFD0 still assembly: from an empty
# build/, 0 of 168 .raw.s, 0 of 168 .fixed.s and 0 of 168 C objects differ
# from the saved verified build (the SDK objects included; they go through
# this pass under their own flags).
IMULT = re.compile(r'^\s*mult\s')
FMUL = re.compile(r'^\s*mul\.([sd])\s+\$f(\d+),\s*\$f(\d+),\s*\$f(\d+)\s*$')


def _slot_filled(lines, j):
    """True when the branch at lines[j] has a real instruction in its delay slot.

    cc1 brackets a branch and its slot in ".set noreorder"/".set nomacro", so
    the slot is simply the next byte-carrying line after the branch.
    """
    k = j + 1
    while k < len(lines) and SKIPPABLE.match(lines[k]):
        k += 1
    if k >= len(lines):
        return False
    return lines[k].split("#")[0].strip() != "nop"


# Pass 0c (game assembler only): the second nop behind an emptied bc1fl slot.
#
# Pass 0b moves a multiply out of the annulled slot of a likely branch and
# leaves a nop there.  When the next instruction cc1 wrote behind that slot is
# itself an FP multiply, the ROM has a SECOND nop behind the first:
#
#     cc1                                 ROM (0x801B1C0C, func_801B1B4C)
#         c.lt.d  $f4,$f0                 c.lt.d  $f4,$f0
#         bc1fl   $L                      nop                  pass 0a
#          mul.d  $f0,$f2,$f0   A         mul.d   $f0,$f2,$f0  A, hoisted
#         mul.d   $f0,$f2,$f4   B         bc1fl   +3
#     $L:                                 nop                  the emptied slot
#                                         nop                  <- this rule
#                                         mul.d   $f0,$f2,$f4  B
#
# It is the mul->mul pad of pass 1b, decided on the stream as cc1 wrote it,
# while A still stood directly ahead of B, and kept when A was moved in front
# of its branch.  The same when B is not behind the slot itself but in the
# slot of an unconditional `j` that is: pass 0 moves B in front of that jump,
# which is directly behind A's slot --
#
#     cc1                                 ROM (0x80117A44, func_801170DC)
#         c.lt.s  $f0,$f4                 c.lt.s / nop
#         bc1fl   $L199                   mul.s   $f0,$f0,$f6  A, hoisted
#          mul.s  $f0,$f0,$f6   A         bc1fl
#         j       $L199                   nop                  the emptied slot
#          mul.s  $f0,$f6,$f4   B         nop                  <- this rule
#                                         mul.s   $f0,$f6,$f4  B, hoisted
#                                         j / nop
#
# THE ROM (the game's .text, 0x8010C920..0x801BB6A0;
# notes/code_80165340/scan_mul_likely_slot.py,
# notes/code_80112830/scan_mul_jump_slot.py, notes/staged/scan_pad_targets.py).
# Of the 500 FP likely branches, 11 have a nop in the slot, and all 11 have a
# multiply directly in front (pass 0b's count).  By what stands behind the
# slot:
#
#     mul / bc1xl / nop / nop / mul        9     this rule
#     mul / bc1xl / nop / mul              0
#     mul / bc1xl / nop / anything else    2     func_801A77D8, pass 0b as it was
#
# The nine, by the address of the branch:
#     B directly behind the slot (1)   0x801B1C18                  func_801B1B4C
#     B hoisted out of a `j` (8)       0x801137E0  0x801139C0
#                                      0x80113BA4  0x80113D88      func_80112F80
#                                      0x80117A50  0x80117C10
#                                      0x80117DD4  0x801180C4      func_801170DC
#
# WHAT THE NINE DO NOT SHOW, and the rule therefore does not reach:
#   - all nine are bc1fl.  No bc1tl has a multiply behind its emptied slot
#     (0 padded, 0 bare); the rule takes both spellings, as pass 0b does, on
#     the nine alone.
#   - an INTEGER likely branch with a multiply behind its emptied slot: no
#     site, padded or bare.  Pass 0b goes on refusing to hoist there.
#   - a label between the slot and B: at none of the nine is the pad or B a
#     branch target, so where the pad would stand relative to a label is not
#     shown.  With a label there the tool does what it did before this rule.
#   - an unconditional `b` in the jump's place: cc1 writes `j`, and the ROM
#     has no `b` with a multiply hoisted in front of it at all.
#
# The pad is written directly behind the slot's nop, inside cc1's own
# `.set noreorder` bracket, so gas keeps it.  Pass 1b does not see the pair
# afterwards (the branch and two nops stand between), so nothing is doubled.
#
# MEASURED when it went in (2026-12-07, rule alone, no new C): from an empty
# build/, 0 of 170 .raw.s, 0 of 170 .fixed.s and 0 of 403 objects differ from
# the verified build before it; make verify OK byte-for-byte.  The functions
# it lands: func_801170DC 1321/1321 with it and 1317 instructions without,
# func_801B1B4C 191/191 with it and 190 without, and four of func_80112F80's
# eight missing nops (the other four are pass 0d's).
UNCOND_J = re.compile(r'^\s*j\s')


def _mul_behind_likely_slot(lines, k):
    """Pass 0c's test: lines[k] is the multiply in a likely branch's slot.  Is
    the next instruction cc1 wrote an FP multiply, either directly behind the
    slot or in the slot of an unconditional `j` directly behind it?  Only
    directives and comments may stand between; a label ends the search."""
    m = k + 1
    noreorder = True                 # the slot is inside cc1's bracket
    while m < len(lines) and SKIPPABLE.match(lines[m]):
        if re.match(r'^\s*\.set\s+reorder\s*$', lines[m]):
            noreorder = False
        elif NOREORDER.match(lines[m]):
            noreorder = True
        m += 1
    if m >= len(lines):
        return False
    if FPMUL.match(lines[m]):
        return True
    if noreorder and UNCOND_J.match(lines[m]):
        m += 1
        while m < len(lines) and SKIPPABLE.match(lines[m]):
            m += 1
        return m < len(lines) and bool(FPMUL.match(lines[m]))
    return False


def bump(offset):
    """Return the operand text for offset+4, numeric or %lo(sym) form."""
    off = offset.strip()
    m = re.fullmatch(r'%lo\((.+)\)', off)
    if m:
        inner = m.group(1).strip()
        return "%%lo(%s + 0x4)" % inner
    if re.fullmatch(r'-?(0x[0-9A-Fa-f]+|\d+)', off):
        return hex(int(off, 0) + 4)
    # anything else: fall back to explicit addition so it is at least visible
    return "%s + 0x4" % off


# Pass 0d (game assembler only): the nop behind a multiply hoisted out of the
# delay slot of an unconditional `j`.
#
# Pass 0 moves an FP multiply A out of the slot of a `j` and leaves a nop
# there.  When the next instruction cc1 wrote behind that slot is itself an FP
# multiply B, the ROM has a second nop, directly in front of B and BEHIND B's
# label:
#
#     cc1 (func_80112F80)                 ROM
#         j       $L179                   801137EC  mul.s  $f0,$f2,$f14   A, hoisted
#          mul.s  $f0,$f2,$f14   A        801137F0  j      0x801137A4
#     $L78:                               801137F4   nop           the emptied slot
#         mul.s   $f0,$f2,$f24   B        801137F8  nop            <- this rule; $L78
#         mul.s   $f0,$f0,$f6             801137FC  mul.s  $f0,$f2,$f24   B
#                                         80113800  nop            pass 1b
#                                         80113804  mul.s  $f0,$f0,$f6
#
# and the same when B is itself in the slot of a `j`, which pass 0 moves in
# front of that jump:
#
#     cc1 (func_80157708)                 ROM
#         j       $L267                   80157CF0  mul.s  $f20,$f0,$f8   A, hoisted
#          mul.s  $f20,$f0,$f8   A        80157CF4  j      0x80157D14
#     $L280:                              80157CF8   nop           the emptied slot
#         j       $L267                   80157CFC  nop            <- this rule; $L280
#          mul.s  $f20,$f0,$f8   B        80157D00  mul.s  $f20,$f0,$f8   B, hoisted
#                                         80157D04  j      0x80157D14
#                                         80157D08   nop
#
# It is the mul->mul pad of pass 1b again, decided on the stream as cc1 wrote
# it: the label carries no bytes and a jump about to have its slot's multiply
# moved in front of it does not stand between that multiply and the one
# before.  Pass 1b cannot see the pair afterwards (the jump and its nop stand
# between).
#
# THE ROM (the game's .text, 0x8010C920..0x801BB6A0;
# notes/code_80112830/scan_mul_jump_slot.py,
# notes/code_80155B90/scan_mul_behind_hoist.py,
# notes/staged/scan_pad_targets.py).  Every branch or jump with an FP multiply
# directly in front of it and a nop in its slot, by what stands behind the
# slot:
#
#                     nop + multiply   multiply, no nop   anything else
#     j                     10                0                23
#     jal                    0                0                 6
#     non-likely branch      0                0                 9
#     likely branch          9                0                 5    (pass 0b/0c)
#     b                      0                0                 0
#
# The ten, by the address of the `j`:
#     B an ordinary instruction (9)   0x801137F0  0x801139D0
#                                     0x80113BB4  0x80113D98      func_80112F80
#                                     0x80161B0C  0x80161B64      func_80160EFC
#                                     0x801B0928  0x801B0974
#                                     0x801B09C0                  func_801AEE04
#     B hoisted out of a `j` (1)      0x80157CF4                  func_80157708
# At all ten a branch lands on the PAD and none lands on B: the pad stands
# behind the label, which is where this writes it.
#
# SCOPE.  `j` only, 10 of 10.  Behind a jal or a non-likely conditional branch
# no site has a multiply (0 either way), and no `b` has a multiply hoisted in
# front of it at all; what the assembler did there is not shown and the rule
# does not reach them.  For the same reason B, when it is in a slot, must be
# in the slot of a `j`: that is the one site.
#
# The pad in front of an ordinary B is written the way pass 1b writes its own
# (a bare nop in reorder mode is the assembler's to drop); the one in front of
# a hoisted B is already inside cc1's `.set noreorder` bracket.
#
# Two parked patches described this rule from different functions and each
# had one half: notes/fixup_asm-jump-slot-mul-pad.patch only the ordinary B
# (func_80112F80), notes/fixup_asm-mul-behind-hoisted-j.patch both, with the
# ordinary B unexercised on its own branch.  With both functions in one tree
# each half is exercised, so both are here.
#
# MEASURED when it went in (2026-12-07, on top of pass 0c, no new C): from an
# empty build/, 0 of 170 .raw.s, 0 of 170 .fixed.s and 0 of 403 objects differ
# from the verified build before it; make verify OK byte-for-byte.  The
# functions it lands: func_80157708 1423/1423 with it and 1422 without;
# func_80112F80 1417/1417 with it and pass 0c, 1413 with pass 0c alone.
# func_80160EFC and func_801AEE04 (five sites) are still assembly.
HOISTED_J = re.compile(r'^\s*j\s')


def _pads_behind_hoisted_j(lines):
    """Pass 0d.  {index of the line the pad goes in front of: True when the
    pad needs its own .set noreorder bracket}."""
    pads = {}
    set_reorder = re.compile(r'^\s*\.set\s+reorder\s*$')
    noreorder = False
    for i, line in enumerate(lines):
        if NOREORDER.match(line):
            noreorder = True
        elif set_reorder.match(line):
            noreorder = False
        if not (noreorder and HOISTED_J.match(line)):
            continue
        k = i + 1
        while k < len(lines) and SKIPPABLE.match(lines[k]):
            k += 1
        if not (k < len(lines) and FPMUL.match(lines[k])):
            continue
        # The first instruction cc1 wrote behind the slot.  Directives,
        # comments and labels carry no bytes.
        m = k + 1
        nr = True
        while m < len(lines) and (SKIPPABLE.match(lines[m])
                                  or LABEL.match(lines[m])):
            if NOREORDER.match(lines[m]):
                nr = True
            elif set_reorder.match(lines[m]):
                nr = False
            m += 1
        if m >= len(lines):
            continue
        if FPMUL.match(lines[m]):
            pads[m] = not nr
        elif nr and HOISTED_J.match(lines[m]):
            k2 = m + 1
            while k2 < len(lines) and SKIPPABLE.match(lines[k2]):
                k2 += 1
            if k2 < len(lines) and FPMUL.match(lines[k2]):
                # in front of the `j`, where pass 0 puts its multiply
                pads[m] = False
    return pads


_BRANCH = re.compile(r'^\s*(jal|jalr|j|jr|b|bal|beq|bne|beqz|bnez|blez|bgtz|bltz|bgez|bltzal|bgezal|bc1t|bc1f)\s')
_UNCOND = re.compile(r'^\s*(jal|jalr|j|jr|b|bal)\s')
def _real(l):
    s = l.split('#')[0].strip()
    return bool(s) and not s.startswith('.') and not s.endswith(':')
def _single(l):
    s = l.split('#')[0].strip()
    parts = s.split(None, 1)
    ops = parts[1] if len(parts) > 1 else ''
    if re.search(r'(^|[,(\s])[A-Za-z_.][A-Za-z_0-9.]*', ops.replace('$', '#')):
        return False  # symbolic operand: may be a multi-insn macro
    if parts[0] == 'li':
        v = int(ops.split(',')[1].strip(), 0) & 0xffffffff
        if not (v < 0x10000 or v >= 0xffff8000 or (v & 0xffff) == 0):
            return False
    return True
def _old_gas_no_swap_after_noreorder(lines):
    """The SDK's assembler (pre-2.9-era gas) never swaps the FIRST instruction
    after a .set noreorder block into the delay slot of the branch that
    follows it (tc-mips.c prev_prev_insn_unreordered).  Modern gas agrees
    except when the noreorder block ended with an UNCONDITIONAL jump/call:
    it then clears its insn history and swaps anyway.  Pin that instruction
    by giving it its own noreorder bracket so gas leaves the slot empty."""
    out = list(lines)
    i = 0
    while i < len(out):
        if re.match(r'^\s*\.set\s+reorder\s*$', out[i]):
            p = i - 1
            while p >= 0 and not re.match(r'^\s*\.set\s+noreorder', out[p]):
                p -= 1
            blk = [l for l in out[p:i] if _real(l)]
            j = i + 1
            while j < len(out) and not out[j].split('#')[0].strip():
                j += 1
            k = j + 1
            while k < len(out) and not out[k].split('#')[0].strip():
                k += 1
            if (blk and _UNCOND.match(blk[0]) and j < len(out) and _real(out[j])
                    and not _BRANCH.match(out[j]) and _single(out[j])
                    and k < len(out) and _BRANCH.match(out[k])):
                out[j:j + 1] = ["\t.set\tnoreorder\n", out[j], "\t.set\treorder\n"]
                i = j + 2
        i += 1
    return out


# 9. (--hilo-pad, opt-in per TU) the SDK library assembler's HI/LO hazard
#    padding at labels and ahead of compiler noreorder blocks.
#
#    Exists for drawbitmap (src/sp/sprite.c, 0x801CC118), whose C -- the
#    libreultra source verbatim -- otherwise assembles to 1173 words against
#    the ROM's 1194; the 21 missing words are exactly these nops (every other
#    differing word is a relocation or a branch offset shifted by them).
#
#    WHY THE PERIOD ASSEMBLER PADS HERE AND GNU as -march=mips2 DOES NOT
#    -------------------------------------------------------------------
#    MIPS I/II forbid an instruction that writes HI/LO (mult/multu/div/divu) within
#    two instructions of an mfhi/mflo.  The SDK assembler enforced that window
#    conservatively at the two places it could not see the neighbouring
#    instruction:
#
#     (A) A mult/div sitting DIRECTLY at a compiler label ($Lnn:).  Some branch may
#         arrive from a block ending in mflo, so the assembler pads -- and it pads
#         ONE nop, with the nop AT the label (the ROM's branch targets are the nop,
#         e.g. `blez $a0, .L801CC4CC` lands on the nop at 0x801CC4CC, not on the
#         mult at 0x801CC4D0).
#
#           ROM, drawbitmap: 7 of 7 mults that sit directly at a label carry it
#             (0x801CC4CC, 0x801CC760, 0x801CC9A0, 0x801CCCB0, 0x801CCE68,
#              0x801CCF98, 0x801CD104).
#           ROM, drawbitmap: 0 of 9 mults NOT directly at a label carry one --
#             including $L61 (0x801CCAC4) and $L60 (0x801CCAA0), where the label is
#             two/four instructions ahead of the mult, i.e. a label merely NEAR the
#             mult does not trigger it.
#           Every other C TU built with --sdk: zero $Lnn:->mult/div sites in their
#             .raw.s (scan_hilo.py over all 114 build/src/{libultra,libgcc,
#             libaudio,sp} raw.s), so the rule changes no landed object.  The only
#             hit is ldiv's `div` at its FUNCTION entry label, which this pass
#             excludes by matching $L labels only (the ROM has no nop there,
#             0x801D2E60).
#           CAVEAT: libgcc's __udivmoddi4 (still asm, 0x801D3C64) has a divu
#             directly at a branch target with NO nop.  libgcc was assembled
#             separately from the SDK libraries (see the Makefile note on
#             udivdi3: as -O1, epilogue slot left empty), so it is not counter-
#             evidence for the SDK assembler -- but it is why this belongs behind
#             a per-TU opt-in flag rather than under plain --sdk.
#
#     (B) An mflo/mfhi followed, before two further instructions, by a block the
#         COMPILER scheduled itself (.set noreorder).  The assembler cannot look
#         inside a noreorder block to prove its first instructions are not
#         mult/div, so it fills the remaining window with nops before entering it.
#         In drawbitmap this is every CALC_DXT divide: fixup_asm's expansion of
#         cc1's `div $2,$5,$4` macro ends in `mflo $2`, and cc1's very next thing
#         is `.set noreorder / j $Lnn / andi $2,$2,0xfff` -- the ROM has
#         `mflo $v0 / nop / nop / j / andi` at all 7 sites (0x801CC52C,
#         0x801CC7C0, 0x801CC9F8, 0x801CCB94, 0x801CCD08, 0x801CCEC0,
#         0x801CD15C).
#           Contrast in the SAME function: 0x801CCAC8 `mflo $v0 / bgez / nop` --
#             the branch's slot is EMPTY, so cc1 left it in reorder mode, the
#             assembler sees the bgez, knows it is no HI/LO writer, and pads
#             nothing.  0x801CC9A8 `mflo / addiu / slti / beql`: the noreorder
#             beql starts three instructions after the mflo, outside the window.
#           aisetfreq.c (landed, --sdk): `mflo $2 / .set reorder / $L7: / j $31`
#             -- a label and no noreorder block, ROM 0x801CE41C has no nops; the
#             scan below stops at labels, so it is untouched.
#           Every other C TU built with --sdk: zero mflo/mfhi/div-macro sites
#             followed by a noreorder block inside the window (same scan).
#
#    The nops are emitted inside `.set noreorder` so that gas -O2 does not delete
#    them as unneeded (the same reason fixup_asm's own hazard passes do it).
#
#    Pipeline position: run AFTER every other pass (including Pass 2's div
#    macro expansion and the --sdk no-swap bracketing), so the expanded
#    div's trailing mflo and every compiler .set noreorder block are visible
#    exactly as gas will see them; the --pad-rodata16/--pad-data16 tails are
#    appended after it and contain no instructions, so order versus them is
#    immaterial.
HILO_SKIPPABLE = re.compile(r'^\s*(#.*)?$|^\s*\.(set|loc|frame|mask|fmask|align|'
                            r'ent|end|globl|type|size|file)\b')
HILO_CC1_LABEL = re.compile(r'^\s*\$L\d+:')
HILO_ANY_LABEL = re.compile(r'^\s*[\w$.]+:')
HILO_WRITE = re.compile(r'^\s*(mult|multu|div|divu)\s')
HILO_READ = re.compile(r'^\s*(mflo|mfhi)\s')
HILO_NOREORDER = re.compile(r'^\s*\.set\s+noreorder\b')


# Pass 2a's look-back (see the comment at the rule): is one of the last two
# instruction lines written so far an mfhi/mflo, or a div macro that will end
# in one?  Blank lines, comments ("#nop"), directives and labels are not
# instructions.
POOL_HILO_PENDING = re.compile(
    r'^\s*(mfhi|mflo)\s'
    r'|^\s*(div|divu|rem|remu)\s+\$[a-z0-9]+,\s*\$[a-z0-9]+,\s*\$[a-z0-9]+\s*$')


def _hilo_read_within_two(emitted):
    seen = 0
    for prev in reversed(emitted):
        t = prev.strip()
        if not t or t[0] in '#.' or t.endswith(':'):
            continue
        if POOL_HILO_PENDING.match(prev):
            return True
        seen += 1
        if seen == 2:
            break
    return False


def hilo_pass(lines):
    # ---- (A) one nop between a $Lnn label and a mult/div directly at it ----
    # Walk back over directives/blank lines (but not past any label) from each
    # HI/LO writer; only a cc1 $Lnn label triggers (function-entry labels such
    # as ldiv's do not -- ROM 0x801D2E60 has no nop there).
    want_a = set()
    for i, line in enumerate(lines):
        if not HILO_WRITE.match(line):
            continue
        j = i - 1
        while j >= 0 and HILO_SKIPPABLE.match(lines[j]) and not HILO_ANY_LABEL.match(lines[j]):
            j -= 1
        if j >= 0 and HILO_CC1_LABEL.match(lines[j]):
            want_a.add(i)
    out = []
    for i, line in enumerate(lines):
        if i in want_a:
            # the nop goes AFTER the label, so branches to $Lnn land on it
            out += ["\t.set\tnoreorder\n", "\tnop\n", "\t.set\treorder\n"]
        out.append(line)
    lines = out

    # ---- (B) fill the 2-insn window after mflo/mfhi before a noreorder block
    want_b = {}
    for i, line in enumerate(lines):
        if not HILO_READ.match(line):
            continue
        k, gap = i + 1, 0
        while k < len(lines) and gap < 2:
            s = lines[k]
            if HILO_NOREORDER.match(s):
                want_b[k] = 2 - gap
                break
            if HILO_ANY_LABEL.match(s):
                break        # a label: the assembler re-syncs, see aisetfreq
            if not HILO_SKIPPABLE.match(s):
                gap += 1
            k += 1
    out = []
    for i, line in enumerate(lines):
        out.append(line)
        if i in want_b:   # nops go INSIDE the block, ahead of its first insn
            out += ["\tnop\n"] * want_b[i]
    return out



# 10. (game assembler only, NOT --sdk) a HI/LO hazard nop at a label stands
#     BEHIND the label.
#
#     mult/multu/div/divu within two instructions of an mfhi/mflo is padded
#     with nops by the game's assembler and by GNU as -march=vr4300 alike.
#     They differ in where a label at that spot ends up.  GNU as emits the
#     nops and then moves every label defined there past them (tc-mips.c:
#     mips_emit_delays / append_insn -> mips_move_text_labels), so a branch
#     to the label lands on the writer.  The period assembler padded when it
#     reached the writer, with the label already bound: the branch lands on
#     the nop.
#
#         cc1 (func_8014B8F8)          ROM                     GNU as, unaided
#         mflo  $2                     mflo  $v0               mflo  $v0
#         addu  $4,$4,-1               addiu $a0,$a0,-1        addiu $a0,$a0,-1
#       $L36:                        L: nop        <- j L      nop
#         div   $2,$2,$4               div   $zero,$v0,$a0  L: div ...  <- j L
#
#     Every instruction is the same; only the 26-bit target of the jumps
#     into the block differs, which no unlinked comparison can see.
#
#     THE ROM (notes/code_8014A5C0/scan_hilo_label.py, the game's .text
#     0x8010C920..0x801BB6A0), AND HOW LITTLE OF IT THERE IS.  14 HI/LO
#     writers stand behind a hazard nop with the mfhi/mflo inside the window
#     on the fall-through path (div 7, divu 2, mult 5; eleven with one nop,
#     three with two).  That the assembler pads is those fourteen, and GNU as
#     pads them the same without help.  Where a LABEL stands is shown by the
#     ones a branch reaches, and there are two:
#
#         padded writers reached by a branch or jump       2 of 14
#           ...the branch lands on the nop                 2
#           ...the branch lands on the writer              0
#         unpadded writers that are a branch target
#           with a reader in the window                    0
#
#     The two are 0x8014B99C and 0x8014BA2C, the two inlined copies of one
#     divide in ONE function, func_8014B8F8, which is also the function the
#     rule lands: both `div`, both with one nop.  So this is two sites and no
#     counter-example, not a count like the compare or multiply rules'; the
#     rule was written from the function it is tested on.  Nothing else in
#     the game's .text can exercise it either way (the last row is 0), and
#     for mult, multu, divu and the two-nop window the label's place is not
#     shown at all: the rule treats them like the div on the mechanism alone.
#     The SDK assembler has the same convention at its own seven sites
#     (section 9, "the ROM's branch targets are the nop").
#
#     The rule: a HI/LO writer directly at a cc1 label ($Lnn:), with an
#     mfhi/mflo among the two instructions in front of the label and no
#     branch, jump or other label in between, gets its nops written out
#     behind the label, in reorder mode.  GNU as then sees the window closed
#     and adds none of its own (an explicit nop writes neither HI nor LO, so
#     it draws no padding itself and the label stays in front of it).
#
#     MEASURED when it went in (2026-12-07, on top of passes 0c and 0d, no
#     new C): from an empty build/, 0 of 170 .raw.s, 0 of 170 .fixed.s and
#     0 of 403 objects differ from the verified build before it; make verify
#     OK byte-for-byte.  The function it lands: func_8014B8F8 links
#     byte-for-byte with it; without it the same C gives 2 differing bytes
#     (0x04C96F and 0x04C9FF, the low byte of the two jumps' targets).
HILO_LABEL_FLOW = re.compile(r'^\s*(j|jal|jr|jalr|b[a-z0-9]*)\s')


def hilo_label_pass(lines):
    want = {}
    for i, line in enumerate(lines):
        if not HILO_WRITE.match(line):
            continue
        j = i - 1
        while j >= 0 and HILO_SKIPPABLE.match(lines[j]) and not HILO_ANY_LABEL.match(lines[j]):
            j -= 1
        if j < 0 or not HILO_CC1_LABEL.match(lines[j]):
            continue
        label = j
        k, gap = label - 1, 0
        while k >= 0 and gap < 2:
            s = lines[k]
            if HILO_ANY_LABEL.match(s) or HILO_LABEL_FLOW.match(s):
                break
            if HILO_SKIPPABLE.match(s):
                k -= 1
                continue
            if HILO_READ.match(s):
                want[label] = 2 - gap
                break
            gap += 1
            k -= 1
    if not want:
        return lines
    out = []
    for i, line in enumerate(lines):
        out.append(line)
        if i in want:
            out += ["\tnop\n"] * want[i]
    return out


def fixup(src, dst, sdk=False, pad_rodata16=False, pad_data16=False,
          pool_doubles=True, hilo_pad=False):
    out = []
    n_move = n_dfp = n_fp = n_sym = n_div = n_bare = n_lit = 0
    lines = open(src).readlines()

    # Pass 0 (game assembler only, NOT --sdk): an FP multiply never sits in a
    # branch/jump/call delay slot.  When cc1's reorg puts mul.s/mul.d into a
    # slot, the period game assembler hoists it back in front of the branch
    # and leaves the slot a nop.
    #
    # WHY THIS IS A TOOLCHAIN FACT AND NOT A SOURCE SHAPE -- counted over the
    # ROM's game .text (0x80000400..0x801BB700, i.e. below the SDK objects):
    #     FP op in ANY delay slot:   add 117/2469   sub 167/1674   div 62/962
    #                                neg 119/359    mov 365/718    mul   0/2889
    #     FP op immediately before a branch whose slot is a nop:
    #                                add 1/66   sub 2/33   div 1/14   mul 56/74
    # Zero multiplies in slots against ~5-10% for every other FP arithmetic op,
    # and the multiplies pile up directly in front of nop-slotted branches
    # instead.  All 8 mul-in-slot sites in the ROM are SDK code (>=0x801C4B78),
    # so the SDK assembler did not do this and --sdk must skip it.  cc1-sn0001
    # itself happily fills slots with multiplies under every -mcpu/-mips
    # setting it accepts, so it is the assembler, the same VR4300 multiply
    # erratum workaround as the mul->mul hazard nop of pass 1b.
    #
    # WHY IT IS SAFE: a delay-slot instruction executes before the branch
    # target either way, and no branch reads an FPR (bc1t/bc1f read only the
    # condition flag, which mul does not write), so hoisting is semantics-
    # preserving for every non-likely branch and for jal (an argument register
    # written by the multiply is still written before the call).  A LIKELY
    # branch's slot is annulled on the not-taken path, so hoisting out of one
    # is NOT semantics-preserving in general.
    # [The ROM has no game multiply in a likely slot either, and that is
    # because the assembler hoisted those as well: 14 sites.  The three behind
    # an INTEGER likely branch and the two behind a bc1tl with an ordinary
    # instruction behind the slot are handled by pass 0b below; the nine
    # bc1fl sites with a second multiply behind the slot by pass 0c, see
    # "the eleven likely branches" under pass 0a.]
    #
    # It runs FIRST so passes 1/1b see the hoisted order: a hoisted multiply
    # that now sits right after another multiply gets its mul->mul nop.
    # It cannot regress matched code: a byte-exact function's stream IS the
    # ROM's, which has no game multiply in a slot, so no matched cc1 output
    # can contain the pattern this pass rewrites.
    #
    # Pass 0a (inside the hoist): the FP compare->branch hazard nop is decided
    # BEFORE the multiply is hoisted.  When the branch being emptied is a
    # bc1t/bc1f that directly follows its compare, cc1 hands us
    #
    #         c.lt.s  $f4,$f6
    #         #nop
    #         .set    noreorder
    #         .set    nomacro
    #         bc1t    $L102
    #         mul.s   $f2,$f2,$f0             <- in the delay slot
    #         .set    macro
    #         .set    reorder
    #
    # and the ROM has  c.lt.s / nop / mul.s / bc1t / nop  (func_801B9974,
    # 0x801B9A7C).  The period assembler padded the compare while the branch
    # still sat right behind it, and only then moved the multiply in front of
    # the branch.  Pass 1 below runs AFTER the hoist, finds the multiply
    # between the two, calls the distance 1 and pads nothing, so without this
    # the object is one word short (func_801B9974: 179 words against 180).
    # So the nop is emitted here, ahead of the hoisted multiply; pass 1 then
    # sees a gap of two and adds nothing.
    #
    # THE MEASUREMENT.  Every FP compare in the game's .text
    # (0x8010C920..0x801BB6A0) whose next FP branch has a multiply immediately
    # in front of it:
    #
    #     c.cond / nop / mul / bc1x / nop        14   (13 mul.s, 1 mul.d)
    #     c.cond /       mul / bc1x / nop         0
    #     c.cond /       mul / bc1x / <filled>    1   0x8015AEDC
    #
    # The fourteen, by the address of the compare:
    #     non-likely (3)   0x80165AE8  0x801B10FC  0x801B9A7C
    #     likely    (11)   0x801137D4  0x801139B4  0x80113B98  0x80113D7C
    #                      0x80117A44  0x80117C04  0x80117DC8  0x801180B8
    #                      0x801A7850  0x801A7884  0x801B1C0C
    # The one site without a nop does not count against it: its slot is FILLED
    # (a mov.s), so that multiply was never in a slot.  cc1 scheduled it
    # between the compare and the branch itself, and there it does count
    # towards the distance, exactly as pass 1 assumes.  Nor is this "a nop
    # after every compare whose branch has an empty slot": other instructions
    # in the multiply's position in front of a nop-slotted FP branch (lw x4,
    # mtc1 x2, la x9, ...) carry no nop.  It is specific to the hoisted
    # multiply.
    #
    # WHAT THIS RULE REACHES: the three non-likely sites, and the two
    # bc1tl sites pass 0b hoists (below).  (The note this rule was proposed
    # with said two of the fourteen were likely branches.  That was a
    # miscount from reading two dumps; it is eleven.)
    #
    # THE ELEVEN LIKELY BRANCHES.  The ROM is unambiguous about what
    # happened: the assembler hoisted the multiply out of the ANNULLED slot
    # too.
    #   - two (func_801A77D8, both sqrtf() NaN checks) read
    #         c.eq.s / nop / mul / bc1tl / nop / jal sqrtf / mov.s / mul
    #     with the branch targeting the instruction after the second multiply.
    #     Pass 0b hoists these and this pad then fires for them, since FPBR
    #     matches the likely forms; measured, see pass 0b.
    #   - nine (func_80112F80 x4, func_801170DC x4, func_801B1B4C) read
    #         c.cond / nop / mul A / bc1xl / nop / nop / mul B
    #     two nops after the branch: the emptied slot, and the mul->mul pad of
    #     pass 1b between A and B, decided while A still sat in the slot
    #     directly ahead of B.  That is pass 0c (_mul_behind_likely_slot,
    #     above fixup()), which has the count and the measurement.
    # tools/MATCHING_GUIDE.md, "Assembler-expansion rules", has the sites in
    # full.
    #
    # SAFE: the output for every .raw.s of the build this was added to (168
    # files) is byte-identical with and without it -- no matched function
    # contains the pattern.  CORRECT at the one site available:
    # func_801B9974 links byte-exact with it and is one word short without.
    #
    # Pass 0b (inside the hoist): an INTEGER likely branch's slot is emptied
    # the same way.  cc1 hands us (func_80175EC0, src/code_80165340.c)
    #
    #         li.s    $f0,2.1e1
    #         .set    noreorder
    #         .set    nomacro
    #         beql    $2,$0,$L953
    #         mul.s   $f0,$f20,$f0            <- in the ANNULLED slot
    #         .set    macro
    #         .set    reorder
    #         li.s    $f0,4.0e0
    #
    # and the ROM has, at 0x801762DC,
    #
    #         lui/lwc1 $f0 (21.0) / mul.s $f0,$f20,$f0 / beql / nop / lui/lwc1 $f0 (4.0)
    #
    # so the function is one word short and two out of place without this
    # (377 for 378, LCS 376) and byte-exact with it.
    #
    # THE MEASUREMENT (notes/code_80165340/scan_mul_likely_slot.py, over the
    # game's .text 0x8010C920..0x801BB6A0).  Of 1033 likely branches, 533
    # integer and 500 FP:
    #     an FP multiply IN the delay slot                       0
    #     a NOP in the delay slot                               14
    #         of those, an FP multiply directly in front        14
    # cc1 writes a likely branch only when reorg has filled its slot from the
    # branch target, so an empty likely slot is itself the trace of something
    # taken out afterwards, and in all fourteen that something is a multiply.
    # The fourteen:
    #     integer (3)   0x801762E8 beql  func_80175EC0
    #                   0x801B2BC0 beql  func_801B2B58
    #                   0x801B72E8 bnel  func_801B70F8
    #     FP     (11)   the bc1tl/bc1fl sites listed under pass 0a above
    # None of the fourteen was in a matching C function when this went in, so
    # no landed code was a test of it either way; func_80175EC0 is the first.
    #
    # WHAT THIS RULE REACHES: the three integer sites, and the two bc1tl
    # sites of func_801A77D8 (0x801A7850, 0x801A7884).  At all five the word
    # behind the emptied slot is an ordinary instruction.  It does NOT fire
    #   - when the instruction behind the slot is itself an FP multiply.  The
    #     ROM has no integer site of that kind, so whether a mul->mul pad would
    #     stand there is not known; the nine FP sites of that kind need a
    #     mul->mul pad behind the slot that was decided before the hoist, and
    #     hoisting alone would give them a third shape that is neither cc1's
    #     nor the ROM's.  Pass 0c hoists those nine with their pad.
    #   - for bltzall/bgezall, which cc1 does not write.
    #
    # bc1tl/bc1fl (owner-approved 2026-12-01).  The same hoist, with pass 0a's
    # compare pad, at the two sites of the eleven whose slot has an ordinary
    # instruction behind it: c.eq.s / nop / mul / bc1tl / nop.  Of the 500 FP
    # likely branches in the game's .text none has a multiply in its slot and
    # eleven have a nop there with a multiply directly in front (the count
    # above); these are the two of the eleven this shape covers.  CORRECT at
    # both: func_801A77D8 (src/code_801A6820.c) links byte-exact with it and
    # is two words short without (185 for 187, cc1's bc1tl with mul.s in the
    # slot).  SAFE: with it in, `rm -rf build && make verify` gives 168 of 168
    # .raw.s, .fixed.s and C objects identical to the verified build before it.
    #
    # NOT SEMANTICS-PRESERVING IN GENERAL.  The slot of a likely branch is
    # annulled when the branch is not taken; in front of the branch the
    # multiply runs on the fall-through path too.  At the three integer sites
    # its result is dead there: at 0x801762E4 $f0 is overwritten by the next
    # instruction (the load of 4.0); at 0x801B2BBC $f2 is recomputed at
    # 0x801B303C or lost across the call at 0x801B2BD8 and reloaded at
    # 0x801B2BE4; at 0x801B72E4 the fall-through is the function's epilogue
    # (it returns nothing).  The earlier note on the eleven FP sites found the
    # same.  Whether the original assembler TESTED for that, or hoisted blind
    # and these fourteen happen to be harmless, the ROM cannot say: this rule
    # models what the ROM shows and is not known to be right for a site whose
    # result is live on the fall-through path.
    #
    # SAFE: with this in, `rm -rf build && make verify` gives 168 of 168
    # .raw.s, .fixed.s and C objects identical to the verified build before it
    # (each under the flags it is really built with).
    INT_LIKELY = re.compile(
        r'^\s*(beql|bnel|beqzl|bnezl|blezl|bgtzl|bltzl|bgezl)\s')
    FP_LIKELY = re.compile(r'^\s*(bc1tl|bc1fl)\s')
    LINK_LIKELY = re.compile(r'^\s*(bltzall|bgezall)\s')
    if not sdk:
        hoisted = []
        i = 0
        # Only a branch inside cc1's ".set noreorder" bracket HAS a filled
        # slot.  In reorder mode the line after a branch is just the next
        # instruction (gas pads the slot itself), e.g. code_80155B90's
        # "bc1f $L42 / mul.s" -- a multiply there is not in a slot and must
        # not be touched.
        noreorder = False
        pad_at = _pads_behind_hoisted_j(lines)          # pass 0d
        while i < len(lines):
            line = lines[i]
            if i in pad_at:
                if pad_at[i]:
                    hoisted.append("\t.set\tnoreorder\n")
                    hoisted.append("\tnop\n")
                    hoisted.append("\t.set\treorder\n")
                else:
                    hoisted.append("\tnop\n")
                n_fp += 1
            hoisted.append(line)
            if re.match(r'^\s*\.set\s+noreorder\s*$', line):
                noreorder = True
            elif re.match(r'^\s*\.set\s+reorder\s*$', line):
                noreorder = False
            # Likely branches are named explicitly: a generic "ends in l"
            # test would also catch jal.  The linking ones, which cc1 does
            # not write, are left alone; an integer or FP likely branch is
            # handled by pass 0b.
            if (noreorder and BRANCH.match(line)
                    and not LINK_LIKELY.match(line)):
                # cc1 brackets a filled slot in .set noreorder; the slot is the
                # very next byte-carrying line (directives/comments skipped).
                k = i + 1
                while k < len(lines) and SKIPPABLE.match(lines[k]):
                    k += 1
                ok = k < len(lines) and FPMUL.match(lines[k])
                pad_behind = False
                if ok and (INT_LIKELY.match(line) or FP_LIKELY.match(line)):
                    # Pass 0b: not when another multiply stands directly
                    # behind the slot (no integer site in the ROM, and no FP
                    # one with a label in between; see above and pass 0c).
                    m = k + 1
                    while m < len(lines) and (SKIPPABLE.match(lines[m])
                                              or LABEL.match(lines[m])):
                        m += 1
                    if m < len(lines) and FPMUL.match(lines[m]):
                        ok = False
                    # Pass 0c: an FP likely branch with the next multiply
                    # directly behind its slot, or in the slot of a `j`
                    # directly behind it, is hoisted and keeps the pad.
                    if (FP_LIKELY.match(line)
                            and _mul_behind_likely_slot(lines, k)):
                        ok = pad_behind = True
                if ok:
                    # emit: mul, <directives between>, branch, nop
                    hoisted.pop()
                    # Pass 0a: an FP branch that directly followed its compare
                    # (only directives, comments or a label in between) had
                    # its hazard nop before the multiply was moved in.
                    if FPBR.match(line):
                        b = len(hoisted) - 1
                        while b >= 0 and (SKIPPABLE.match(hoisted[b])
                                          or LABEL.match(hoisted[b])):
                            b -= 1
                        if b >= 0 and FPCMP.match(hoisted[b]):
                            hoisted.append("\tnop\n")
                            n_fp += 1
                    hoisted.append(lines[k])
                    hoisted.append(line)
                    hoisted.extend(lines[i + 1:k])
                    hoisted.append("\tnop\n")
                    if pad_behind:
                        hoisted.append("\tnop\n")      # pass 0c
                        n_fp += 1
                    i = k + 1
                    continue
            i += 1
        lines = hoisted

    # Pass 1: insert the MIPS II hazard nop between an FP compare and the
    # branch that reads its result.
    # The nop goes immediately BEFORE the branch, not after the compare. At -O2
    # cc1 puts ".set noreorder" between the two, and a nop placed ahead of that
    # directive is still in reorder mode, where "as -O1" deletes it as
    # unneeded -- silently costing one word per FP compare.
    # It is a MINIMUM DISTANCE and not a fixed count of nops: instructions the
    # compiler already put between the compare and the branch count towards it,
    # and the assembler pads only the shortfall. Under --sdk the minimum is 2
    # when the branch's delay slot is filled and 1 when it is empty (see the
    # COPMOVE note above for the counts); everywhere else it is 1, which is
    # what the pre-existing behaviour amounts to, since with a minimum of 1 an
    # already-nonzero gap needs no padding.
    want_nop = {}
    for i, line in enumerate(lines):
        if FPMUL.match(line):
            j = i + 1
            while j < len(lines) and SKIPPABLE.match(lines[j]):
                j += 1
            # rule 7, and 7a: `mult` directly behind an FP multiply
            if j < len(lines) and (FPMUL.match(lines[j]) or IMULT.match(lines[j])):
                want_nop[j] = want_nop.get(j, 0) + 1
        if not FPCMP.match(line):
            continue
        # Walk forward to the branch that reads the condition flag, counting
        # the byte-carrying instructions already in between.
        # A LABEL is skipped along with the directives and comments. It carries
        # no bytes, and the period assembler scanned its input linearly, so a
        # branch target sitting between the compare and the branch cannot have
        # changed its decision. Counting the label as an instruction left the
        # gap at 1 and suppressed the nop, which is one word short: measured on
        # func_8011AB30, where cc1 emits `c.lt.d / $L94: / .set noreorder /
        # bc1fl` and the ROM has a nop at 0x8011AF50 with the branch from
        # 0x8011AF28 targeting it. Pass 1b below already skipped labels; this
        # is the same omission fixed in the pass that motivated the rule.
        # CAVEAT, because "make verify" cannot validate this one: the fix fires
        # at ZERO sites in the current build (counted over all 158 generated
        # .raw.s files), so the byte-exact build proves it SAFE and not
        # CORRECT. The evidence that it is correct is the ROM itself at
        # 0x8011AF50, plus pass 1's own ROM-wide count -- 2025 FP compares
        # followed by a nop, none back-to-back. It starts being exercised the
        # moment notes/nearmiss/func_8011AB30_730of1027.c lands.
        j = i + 1
        gap = 0
        while j < len(lines):
            if SKIPPABLE.match(lines[j]) or LABEL.match(lines[j]):
                j += 1
                continue
            if FPBR.match(lines[j]) or FPCMP.match(lines[j]):
                break
            gap += 1
            j += 1
        if j >= len(lines) or not FPBR.match(lines[j]):
            continue
        need = 2 if (sdk and _slot_filled(lines, j)) else 1
        if gap < need:
            want_nop[j] = want_nop.get(j, 0) + (need - gap)
    hazard = []
    for i, line in enumerate(lines):
        for _ in range(want_nop.get(i, 0)):
            hazard.append("\tnop\n")
            n_fp += 1
        hazard.append(line)
    lines = hazard

    # Pass 1b: insert the VR4300 hazard nop between a floating multiply and any
    # floating multiply that follows it. As above the nop is emitted inside an
    # explicit .set noreorder, because "as -O1" deletes a nop it believes the
    # hardware interlocks.
    want_nop = set()
    for i, line in enumerate(lines):
        m = FMUL.match(line.rstrip("\n"))
        if not m:
            continue
        j = i + 1
        while j < len(lines) and (SKIPPABLE.match(lines[j])
                                  or LABEL.match(lines[j])):
            j += 1
        if j >= len(lines):
            continue
        # Unconditional: neither a data dependence nor a matching format is
        # required, and a label between the two multiplies does not stop it --
        # the ROM has no back-to-back multiply pair anywhere, including the
        # four whose second multiply is a branch target.  See rule 7 above.
        if FMUL.match(lines[j].rstrip("\n")):
            want_nop.add(j)
    if want_nop:
        hazard = []
        for i, line in enumerate(lines):
            if i in want_nop:
                hazard.append("\t.set\tnoreorder\n")
                hazard.append("\tnop\n")
                hazard.append("\t.set\treorder\n")
                n_fp += 1
            hazard.append(line)
        lines = hazard

    # Pass 1b2 (--sdk only): the multiply hazard also fires across a filled
    # branch delay slot. An FP multiply whose immediately preceding instruction
    # is a branch's delay slot carries a nop: 3 of 3 such sites above
    # 0x801C4030 have one and 0 of 83 below 0x801BB6A0 do. Two of the three are
    # a multiply in the slot and so are already covered by pass 1b -- the pass
    # runs after it, so a nop it already inserted breaks the adjacency and
    # nothing is doubled -- and the third is sinf's
    # "bnez / cvt.d.s $f6,$f12 / nop / mul.d $f4,$f6,$f6" at 0x801C6020.
    if sdk:
        want_nop = set()
        for i, line in enumerate(lines):
            if not FMUL.match(line.rstrip("\n")):
                continue
            j = i - 1
            while j >= 0 and SKIPPABLE.match(lines[j]):
                j -= 1
            if j < 0 or lines[j].split("#")[0].strip() == "nop":
                continue
            k = j - 1
            while k >= 0 and SKIPPABLE.match(lines[k]):
                k -= 1
            if k >= 0 and BRANCH.match(lines[k].rstrip("\n")):
                want_nop.add(i)
        if want_nop:
            hazard = []
            for i, line in enumerate(lines):
                if i in want_nop:
                    hazard.append("\t.set\tnoreorder\n")
                    hazard.append("\tnop\n")
                    hazard.append("\t.set\treorder\n")
                    n_fp += 1
                hazard.append(line)
            lines = hazard

    # Pass 1c: insert the SDK assembler's coprocessor-move hazard nop for the
    # case GNU as cannot see -- a move immediately followed by a branch whose
    # DELAY SLOT cc1 filled.
    #
    # The plain form of this rule (the move's destination read by the very next
    # instruction) is already reproduced by -march=mips2, because as places the
    # nop itself. It cannot place this one: cc1 fills a delay slot only inside
    # its own ".set noreorder", and as inserts nothing there.
    #
    # The discriminator is the delay slot being filled, and NOT -- as this pass
    # first assumed -- whether anything reads the register. Taking every
    # coprocessor move directly followed by a branch that does not itself read
    # the move's destination, and splitting on whether the slot is filled:
    #
    #                                 empty slot      filled slot
    #     game code    0x80100000-0x801BB6A0   88 x no nop   258 no nop, 1 nop
    #     SDK library  0x801C4030-0x801D4200   13 x no nop    10 x NOP
    #
    # 23 SDK sites splitting perfectly with no exception, against 346 of 347
    # game sites carrying nothing. The first version of this pass required the
    # delay slot to READ the destination; that is true of 4 of the 10 and it
    # matched io/aisetfreq.c, but it left io/viswapcontext.c one word short at
    # 0x801CF1B8, where the slot is "sll $v0, $s2, 2" and the register is not
    # read for another three instructions.
    #
    # Read with the plain form of the rule (170 of 174 padded above 0x801BF918,
    # 0 of 1118 below 0x801BB6A0), and with the FP-compare rule in pass 1 which
    # splits on exactly the same test, the SDK's assembler is demanding one
    # more instruction of separation than GNU as whenever it is the compiler
    # and not the assembler that placed the delay slot.
    if sdk:
        want_nop = {}
        for i, line in enumerate(lines):
            m = COPMOVE.match(line.rstrip("\n"))
            if not m:
                continue
            dstreg = m.group(2)
            j = i + 1
            while j < len(lines) and SKIPPABLE.match(lines[j]):
                j += 1
            if j + 1 >= len(lines):
                continue
            if not BRANCH.match(lines[j].rstrip("\n")):
                continue
            # The test is the delay slot being FILLED, which is the same as
            # the branch sitting inside a cc1 ".set noreorder" -- NOT whether
            # anything reads the register. See the counts above.
            if any(NOREORDER.match(lines[k]) for k in range(i + 1, j)):
                want_nop[j] = 1
        if want_nop:
            hazard = []
            for i, line in enumerate(lines):
                if i in want_nop:
                    hazard.append("\tnop\n")
                    n_move += 1
                hazard.append(line)
            lines = hazard

    # Pass 1d: a nop before a "mul.d" that reads a register the immediately
    # preceding instruction wrote, when that instruction is on the far side of
    # a basic-block boundary -- either the mul.d sits at a label, or the
    # producer is a branch delay slot.
    #
    # Measured over the SDK library region 0x801BB700-0x801D3B60: of the mul.d
    # instructions that read a register written by the instruction immediately
    # ahead of them, 40 are adjacent and every one of those has its producer in
    # the same straight-line run; 6 carry exactly one nop and every one of
    # those has the producer across a boundary (5 at a label, 1 in a delay
    # slot). Zero exceptions either way. It is mul.d only -- 0x801C1C90 and
    # 0x801C1F90 are both mul.s at a branch target reading a register the
    # preceding add.s wrote, with no nop.
    if sdk:
        def _fp_dest(t):
            m = re.match(r'\s*(li\.d|ldc1|l\.d|mov\.d|add\.d|sub\.d|mul\.d|div\.d|'
                         r'neg\.d|abs\.d|sqrt\.d|cvt\.d\.[swl])\s+\$f(\d+)', t)
            if not m:
                return set()
            n = int(m.group(2))
            return {'$f%d' % n, '$f%d' % (n + 1)}

        def _prev_real(k):
            k -= 1
            crossed = False
            while k >= 0:
                if SKIPPABLE.match(lines[k]):
                    k -= 1
                    continue
                if LABEL.match(lines[k]):
                    crossed = True
                    k -= 1
                    continue
                return k, crossed
            return None, crossed

        want_nop = set()
        for i, line in enumerate(lines):
            m = re.match(r'\s*mul\.d\s+\$f\d+,\s*(\$f\d+),\s*(\$f\d+)', line)
            if not m:
                continue
            srcs = set()
            for r in m.groups():
                n = int(r[2:])
                srcs |= {'$f%d' % n, '$f%d' % (n + 1)}
            p, crossed = _prev_real(i)
            if p is None:
                continue
            if re.match(r'\s*mul\.[sd]\s', lines[p]):
                continue          # pass 1b already covers multiply->multiply
            if not (_fp_dest(lines[p]) & srcs):
                continue
            q, _ = _prev_real(p)
            in_slot = q is not None and BR_ANY.match(lines[q])
            if crossed or in_slot:
                want_nop.add(i)
        if want_nop:
            hazard = []
            for i, line in enumerate(lines):
                if i in want_nop:
                    hazard.append("\t.set\tnoreorder\n")
                    hazard.append("\tnop\n")
                    hazard.append("\t.set\treorder\n")
                    n_fp += 1
                hazard.append(line)
            lines = hazard

    # Pass 2: give every li.s/li.d a .rdata pool entry, emitted at the point of
    # the li itself.
    #
    # The period assembler appended the value to .rdata as it reached the macro,
    # so the pool is interleaved with whatever else the compiler puts in .rdata
    # while walking the same function. That only shows up once a function has a
    # switch: cc1 drops the jump table into .rdata in the middle of the text
    # stream, and the ROM has the constants used before the switch ahead of the
    # table and the ones used after it behind. func_80182090's block is
    # -5000.0f, the table, then eight more floats, in exactly instruction order.
    # Emitting the pool as one block ahead of .ent reproduces the same bytes for
    # a function with no switch (func_801877C0, func_80181DC8) and the wrong
    # order for one with a switch.
    counter = 0
    out2 = []
    for line in lines:
        mm = LI_FP.match(line.rstrip("\n"))
        if mm and sdk and mm.group(2) == "li.s":
            # The SDK objects' assembler built the value in $at and moved it
            # across instead of pooling it. Written out here rather than left
            # for GNU as because as does not apply its coprocessor-move hazard
            # rule to an instruction it emitted inside its own macro, and the
            # ROM has the nop.
            indent, op, reg, _ = mm.groups()
            reg = int(reg)
            bits = struct.unpack(">I", struct.pack(">f", float(mm.group(4))))[0]
            out2.append("%slui\t$at,0x%x\n" % (indent, bits >> 16))
            if bits & 0xFFFF:
                out2.append("%sori\t$at,$at,0x%x\n" % (indent, bits & 0xFFFF))
            out2.append("%smtc1\t$at,$f%d\n" % (indent, reg))
            n_lit += 1
            continue
        if mm and sdk and not pool_doubles:
            # Leave the li.d alone: "as --no-construct-floats" pools it.
            # It must NOT fall through to the non-SDK rewrite below, which
            # splits a double into two lwc1 halves -- that is a different
            # assembler's behaviour and costs an instruction per load.
            out2.append(line)
            n_lit += 1
            continue
        if mm and sdk:
            # li.d is the other half of the same rule, and the SDK assembler
            # made the OPPOSITE choice for it: a single-precision value is
            # built in $at and moved across, a double-precision one is appended
            # to the object's .rdata and loaded with a real ldc1. The ROM
            # spells both halves out in io/aisetfreq.c, whose only rodata is
            # the 8-byte 0x41F0000000000000 (2^32) that cc1's unsigned-int-to-
            # float conversion asks for as "li.d", loaded at 0x801CE324 by
            #     lui $at, %hi(D_8010C670); ldc1 $f0, %lo(D_8010C670)($at)
            # while the 0.5f and 2^31 singles in the same function are the
            # inline lui/mtc1 form four instructions later.
            #
            # --no-pool-doubles turns this off for a TU that needs the
            # ASSEMBLER to do the pooling instead. Both routes emit the same
            # two instructions, so .text is unaffected, but they lay .rdata
            # out differently: this one appends a fresh entry at each point
            # of use, whereas "as --no-construct-floats" collects them its
            # own way. io/aisetfreq.c and the libaudio objects match the
            # route taken here; the gu objects match the assembler's, which
            # is why they pass the flag. The two are mutually exclusive per
            # TU -- running both is what makes cosf.c four bytes long.
            indent, op, reg, _ = mm.groups()
            reg = int(reg)
            label = "$FP%d" % counter
            counter += 1
            packed = struct.pack(">d", float(mm.group(4)))
            out2.append("\t.rdata\n")
            out2.append("\t.align\t3\n")
            out2.append("%s:\n" % label)
            for k in range(0, len(packed), 4):
                out2.append("\t.word\t0x%08X\n" %
                            struct.unpack(">I", packed[k:k + 4])[0])
            out2.append("\t.text\n")
            out2.append("%slui\t$at,%%hi(%s)\n" % (indent, label))
            out2.append("%sldc1\t$f%d,%%lo(%s)($at)\n" % (indent, reg, label))
            n_lit += 1
            continue
        if mm:
            indent, op, reg, _ = mm.groups()
            reg = int(reg)
            label = "$FP%d" % counter
            counter += 1
            entry = []
            entry.append("\t.rdata\n")
            entry.append("\t.align\t2\n")
            entry.append("%s:\n" % label)
            packed = struct.pack(">f" if op == "li.s" else ">d",
                                 float(mm.group(4)))
            for k in range(0, len(packed), 4):
                entry.append("\t.word\t0x%08X\n" %
                             struct.unpack(">I", packed[k:k + 4])[0])
            entry.append("\t.text\n")
            load = []
            load.append("%slui\t$at,%%hi(%s)\n" % (indent, label))
            if op == "li.s":
                load.append("%slwc1\t$f%d,%%lo(%s)($at)\n" % (indent, reg, label))
            else:
                # Big-endian: the word at the lower address goes to the odd
                # register, the same order l.d expands to just above.
                load.append("%slwc1\t$f%d,%%lo(%s)($at)\n" % (indent, reg + 1, label))
                load.append("%slwc1\t$f%d,%%lo(%s + 0x4)($at)\n" % (indent, reg, label))
            # Pass 2a: a pool entry directly behind an mfhi/mflo is written
            # BEHIND its own load instead of in front of it.
            #
            # The entry is a section switch, and GNU as cannot see past one:
            # s_change_sec() calls mips_emit_delays(), which in reorder mode
            # pads for the worst instruction that could follow and then
            # forgets its history.  The only worst case this assembler
            # invocation has is a HI/LO write within two instructions of a
            # HI/LO read, so behind an mfhi or mflo the switch costs two nops
            # (one, with a single instruction between).  What does follow is
            # the lui/lwc1 of the load, which needs none.  A period assembler
            # expanding li.s/li.d itself never came to that: gas's own macro
            # (match_float_constant) changes subsegment, writes the bytes and
            # changes back without calling mips_emit_delays, and measured in
            # that position it adds nothing.  The two nops are made by this
            # pass's way of spelling a pool entry and by nothing else.
            #
            # (gas/config/tc-mips.c as read: binutils 2.46, the version the
            # project's shell provides.)
            #
            # THE MEASUREMENT (notes/code_80197360/probe_pool_switch.py), words
            # added by the switch, under this object's assembler invocation
            # (as -march=vr4300 -mabi=32 -no-pad-sections -O1), with 0, 1 and
            # 2 plain instructions between the instruction named and the
            # switch:
            #
            #     behind              entry in front    in .set      entry behind
            #                         of its load       noreorder    its load
            #     mfhi, mflo             2  1  0         0  0  0       0  0  0
            #     mult, div              0  0  0         0  0  0       0  0  0
            #     c.cond, mtc1, mfc1,
            #       cfc1, ctc1           0  0  0         0  0  0       0  0  0
            #     lwc1, swc1, lw         0  0  0         0  0  0       0  0  0
            #     mul.s, cvt.s.w, addu   0  0  0         0  0  0       0  0  0
            #
            # and gas's own li.d (as -G0) behind each of them: 0.  So the scope
            # is mfhi and mflo and nothing else.  (Measured by .text size:
            # objdump -d hides a run of zero words unless given -z.)
            #
            # THE ROM (notes/code_80197360/scan_pool_after_hilo.py).  Of the
            # 3760 pooled FP-literal loads in the game's .text
            # (0x8010C920..0x801BB6A0), those within two instructions of an
            # mfhi/mflo:
            #
            #     mfhi/mflo, load                  4    no padding at any
            #     mfhi/mflo, nop, nop, load        0
            #     mfhi/mflo, insn, load            0
            #     mfhi/mflo, insn, nop, load       0
            #
            #     0x80115F30  mfhi, li.s   func_80115CE4   assembly
            #     0x80118C04  mflo, li.s   func_80118B70   assembly
            #     0x801730B8  mflo, li.d   func_80171924   assembly
            #     0x80198880  mfhi, li.d   func_80198310   landed with this
            #
            # None of the four was in a function built from C when the rule
            # went in, so no object changed (168 of 168 identical, and no
            # .fixed.s differed).  The one-instruction-between case does not
            # occur in the ROM; the rule covers it because the assembler pads
            # there too (the "1" in the table), on the mechanism alone.
            #
            # WHY BEHIND THE LOAD.  The entry moves across the two or three
            # lines of its own load and across nothing else, so no other pool
            # entry, string or jump table can come between: order, contents
            # and alignment of .rdata are what they were.  The load refers to
            # $FPn before the label is defined, which gas resolves like any
            # forward reference.  At its new place the switch has the
            # lui/lwc1 behind it and the mfhi/mflo at least two back, and pads
            # nothing.  Writing EVERY entry of an object behind its load gives
            # the same object as doing it only here (measured on
            # code_80197360: 64 entries, objects identical); it is done only
            # where needed so that no other .fixed.s changes.
            #
            # The look-back is over cc1's lines, before the div macros are
            # expanded further down, so a three-operand div/divu/rem/remu
            # counts as the mflo/mfhi it will end in.  Each line is at least
            # one instruction, so two lines back covers the assembler's
            # two-instruction window; a line that turns out to be two
            # instructions only makes the rule fire where it changes nothing.
            #
            # The --sdk branches above are a different assembler invocation
            # with a longer list (FP compares and coprocessor moves pad there
            # too, which is what xldtob.c's --no-pool-doubles is about) and
            # are not touched.
            if _hilo_read_within_two(out2):
                out2.extend(load)
                out2.extend(entry)
            else:
                out2.extend(entry)
                out2.extend(load)
            n_lit += 1
            continue
        out2.append(line)
    lines = out2

    for line in lines:
        raw = line.rstrip("\n")
        m = BARESYM_LOAD.match(raw)
        if m:
            indent, op, rt, sym = m.groups()
            out.append("%slui\t%s,%%hi(%s)\n" % (indent, rt, sym))
            out.append("%s%s\t%s,%%lo(%s)(%s)\n" % (indent, op, rt, sym, rt))
            n_bare += 1
            continue

        m = BARESYM_STORE.match(raw)
        if m:
            indent, op, rt, sym = m.groups()
            out.append("%s.set\tnoat\n" % indent)
            out.append("%slui\t$at,%%hi(%s)\n" % (indent, sym))
            out.append("%s%s\t%s,%%lo(%s)($at)\n" % (indent, op, rt, sym))
            out.append("%s.set\tat\n" % indent)
            n_bare += 1
            continue

        m = DIV.match(raw)
        if m:
            indent, op, rd, rs, rt = m.groups()
            hw = "divu" if op in ("divu", "remu") else "div"
            L = [".set\tnoreorder", ".set\tnoat",
                 "%s\t$zero,%s,%s" % (hw, rs, rt),
                 "bne\t%s,$zero,1f" % rt, "nop", "break\t7", "1:"]
            if hw == "div":
                # signed division also gets the INT_MIN / -1 overflow check
                L += ["addiu\t$at,$zero,-1",
                      "bne\t%s,$at,2f" % rt,
                      "lui\t$at,0x8000",
                      "bne\t%s,$at,2f" % rs,
                      "nop", "break\t6", "2:"]
            L += ["%s\t%s" % ("mfhi" if op.startswith("rem") else "mflo", rd),
                  ".set\tat", ".set\treorder"]
            out.extend("%s%s\n" % (indent, x) for x in L)
            n_div += 1
            continue

        m = SYMBASE.match(raw)
        if m:
            indent, op, treg, sym, breg = m.groups()
            if treg != breg and not (sdk and op in SYMBASE_SDK_SKIP):
                out.append("%s.set\tnoat\n" % indent)
                out.append("%slui\t$at,%%hi(%s)\n" % (indent, sym))
                out.append("%saddu\t$at,$at,%s\n" % (indent, breg))
                out.append("%s%s\t%s,%%lo(%s)($at)\n" % (indent, op, treg, sym))
                out.append("%s.set\tat\n" % indent)
                n_sym += 1
                continue

        m = None if sdk else DFP_BASE.match(raw)
        if m:
            indent, op, reg, off, base = m.groups()
            reg = int(reg)
            word = "swc1" if op == "s.d" else "lwc1"
            out.append("%s%s\t$f%d,%s(%s)\n" % (indent, word, reg + 1, off, base))
            out.append("%s%s\t$f%d,%s(%s)\n" % (indent, word, reg, bump(off), base))
            n_dfp += 1
            continue
        m = None if sdk else DFP_SYM.match(raw)
        if m:
            indent, op, reg, sym = m.groups()
            reg = int(reg)
            word = "swc1" if op == "s.d" else "lwc1"
            out.append("%slui\t$at,%%hi(%s)\n" % (indent, sym))
            out.append("%s%s\t$f%d,%%lo(%s)($at)\n" % (indent, word, reg + 1, sym))
            out.append("%s%s\t$f%d,%%lo(%s + 0x4)($at)\n" % (indent, word, reg, sym))
            n_dfp += 1
            continue
        new, k = MOVE.subn(lambda mm: "addu\t%s,%s,$0" % (mm.group(1), mm.group(2)), line)
        n_move += k
        out.append(new)
    # Materialise the ORIGINAL link's per-object section alignment.
    #
    # Every C object in the SDK library region starts its .rodata (and, where it
    # has one, its .data) on a 16-byte boundary, so wherever the object's own
    # content stops short of the next multiple of 16 the original linker wrote
    # the difference out as padding. Our objects still DECLARE that alignment --
    # gas records .rodata as 2**4 -- but splat's generated script puts
    # SUBALIGN(1) on the output section, which overrides every input section's
    # alignment and drops the padding on the floor. The result is that an object
    # whose pool is not a multiple of 16 cannot be carved at all: everything
    # above it shifts down by the missing bytes.
    #
    # A trailing ".align 4" fixes it, because an alignment directive is
    # CONTENT, not an attribute -- gas lays the fill bytes into the section and
    # they survive SUBALIGN(1) untouched. Measured: a .data of one byte plus
    # ".align 4" assembles to a 16-byte section, and a .rodata of fifteen bytes
    # plus ".align 4" to a 16-byte section, both under -no-pad-sections.
    #
    # It is opt-in per TU rather than implied by --sdk because whether the
    # padding belongs to THIS object depends on what follows it: io/vi.c's data
    # ends at 0x801F4768 with the next object starting right there, so padding
    # it to 16 would overwrite a neighbour. Turn it on only where the ROM shows
    # the gap.
    if sdk:
        out = _old_gas_no_swap_after_noreorder(out)
    else:
        out = hilo_label_pass(out)
    if hilo_pad:
        # after every other pass, so the div expansion's mflo is visible
        # (see section 9 above hilo_pass for the evidence and the window rule)
        out = hilo_pass(out)
    if pad_rodata16:
        out.append("\t.rdata\n")
        out.append("\t.align\t4\n")
        out.append("\t.text\n")
    if pad_data16:
        out.append("\t.data\n")
        out.append("\t.align\t4\n")
        out.append("\t.text\n")

    open(dst, "w").writelines(out)
    return n_move, n_dfp, n_fp, n_sym, n_div, n_bare, n_lit


if __name__ == "__main__":
    argv = sys.argv[1:]
    sdk = "--sdk" in argv
    pad_rodata16 = "--pad-rodata16" in argv
    pad_data16 = "--pad-data16" in argv
    pool_doubles = "--no-pool-doubles" not in argv
    hilo_pad = "--hilo-pad" in argv   # opt-in per TU, see section 9
    known = ("--sdk", "--pad-rodata16", "--pad-data16", "--no-pool-doubles",
             "--hilo-pad")
    argv = [a for a in argv if a not in known]
    if len(argv) != 2:
        raise SystemExit("usage: fixup_asm.py [--sdk] [--pad-rodata16] "
                         "[--pad-data16] [--no-pool-doubles] [--hilo-pad] "
                         "<in.s> <out.s>")
    fixup(argv[0], argv[1], sdk, pad_rodata16, pad_data16, pool_doubles,
          hilo_pad)
