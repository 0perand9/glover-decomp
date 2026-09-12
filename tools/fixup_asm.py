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
# A coprocessor move, and a branch.  --sdk only: the SDK's assembler counted the
# branch DELAY SLOT as the consumer of a coprocessor move's destination, so
# "mfc1 $3,$f0 / j L / move $2,$3" carries a nop between the move and the
# branch. Counted over the ROM: above 0x801C4030 all 4 such sequences have the
# nop, and below 0x801BB6A0 none of 98 do -- the same evidence shape as the
# next-instruction form of the same hazard that -march=mips2 already supplies.
COPMOVE = re.compile(r'^\s*(?:d?mfc1|d?mtc1|cfc1|ctc1|mfc0|mtc0)\s+(\$\w+)\s*,')
BRANCH = re.compile(r'^\s*(?:b|beq|bne|bgez|bltz|bgtz|blez|beqz|bnez|bc1[tf]|'
                    r'j|jal|jr|jalr)l?\s')
# Directives and comments carry no bytes, so they may sit between the
# compare and the branch without affecting the hazard.
SKIPPABLE = re.compile(r'^\s*(#|\.set\s|$)')

# Symbol-plus-base memory access, e.g. "lw $5,sym($3)". GNU as expands this
# using the destination register as scratch whenever dest != base; the period
# assembler always used $at. When dest == base, GNU as is forced to $at too and
# already agrees, so only the dest != base case is rewritten here.
SYMBASE = re.compile(
    r'^(\s*)(lw|sw|lh|lhu|lb|lbu|sh|sb|lwc1|swc1)\s+'
    r'(\$[a-z0-9]+),\s*([A-Za-z_]\w*(?:\s*\+\s*[0-9A-Fa-fx]+)?)\((\$[a-z0-9]+)\)\s*$')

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


def fixup(src, dst, sdk=False):
    out = []
    n_move = n_dfp = n_fp = n_sym = n_div = n_bare = n_lit = 0
    lines = open(src).readlines()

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
            if j < len(lines) and FPMUL.match(lines[j]):
                want_nop[j] = want_nop.get(j, 0) + 1
        if not FPCMP.match(line):
            continue
        # Walk forward to the branch that reads the condition flag, counting
        # the byte-carrying instructions already in between.
        j = i + 1
        gap = 0
        while j < len(lines):
            if SKIPPABLE.match(lines[j]):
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
        while j < len(lines) and SKIPPABLE.match(lines[j]):
            j += 1
        if j >= len(lines):
            continue
        # Unconditional: neither a data dependence nor a matching format is
        # required. See the note on rule 7 above for the ROM-wide counts.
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

    # Pass 1c (--sdk only): the coprocessor-move hazard reaches into the branch
    # delay slot. GNU as stops at the next instruction, so "mfc1 $3,$f0 / j L /
    # move $2,$3" assembles back-to-back; the SDK's assembler put a nop between
    # the move and the branch. See the note on COPMOVE above for the counts.
    if sdk:
        want_nop = set()
        for i, line in enumerate(lines):
            m = COPMOVE.match(line.rstrip("\n"))
            if not m:
                continue
            dest = m.group(1)
            j = i + 1
            while j < len(lines) and SKIPPABLE.match(lines[j]):
                j += 1
            if j >= len(lines) or not BRANCH.match(lines[j].rstrip("\n")):
                continue
            k = j + 1
            while k < len(lines) and SKIPPABLE.match(lines[k]):
                k += 1
            if k >= len(lines):
                continue
            slot = lines[k].split("#")[0]
            if re.search(re.escape(dest) + r'\b', slot):
                want_nop.add(j)
        if want_nop:
            hazard = []
            for i, line in enumerate(lines):
                if i in want_nop:
                    hazard.append("\tnop\n")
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
        if mm and sdk:
            # li.d in an SDK object IS pooled, unlike li.s -- but GNU as does
            # that itself once it is told not to build a double inline, so the
            # rewrite belongs in the assembler flags and not here. Pass
            # "--no-construct-floats"; without it as materialises any double
            # whose low word is zero (0.5, 2.0, 131072.0 ...) from two mtc1s,
            # where the ROM has a pooled ldc1. Established by the libaudio
            # carve and confirmed here against gu/cosf.c, gu/sinf.c and
            # gu/perspective.c, all three of which come out byte-identical in
            # .text AND in .rodata with the flag and wrong without it.
            out2.append(line)
            continue
        if mm:
            indent, op, reg, _ = mm.groups()
            reg = int(reg)
            label = "$FP%d" % counter
            counter += 1
            out2.append("\t.rdata\n")
            out2.append("\t.align\t2\n")
            out2.append("%s:\n" % label)
            packed = struct.pack(">f" if op == "li.s" else ">d",
                                 float(mm.group(4)))
            for k in range(0, len(packed), 4):
                out2.append("\t.word\t0x%08X\n" %
                            struct.unpack(">I", packed[k:k + 4])[0])
            out2.append("\t.text\n")
            out2.append("%slui\t$at,%%hi(%s)\n" % (indent, label))
            if op == "li.s":
                out2.append("%slwc1\t$f%d,%%lo(%s)($at)\n" % (indent, reg, label))
            else:
                # Big-endian: the word at the lower address goes to the odd
                # register, the same order l.d expands to just above.
                out2.append("%slwc1\t$f%d,%%lo(%s)($at)\n" % (indent, reg + 1, label))
                out2.append("%slwc1\t$f%d,%%lo(%s + 0x4)($at)\n" % (indent, reg, label))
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
            if treg != breg:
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
    open(dst, "w").writelines(out)
    return n_move, n_dfp, n_fp, n_sym, n_div, n_bare, n_lit


if __name__ == "__main__":
    argv = sys.argv[1:]
    sdk = "--sdk" in argv
    argv = [a for a in argv if a != "--sdk"]
    if len(argv) != 2:
        raise SystemExit("usage: fixup_asm.py [--sdk] <in.s> <out.s>")
    fixup(argv[0], argv[1], sdk)
