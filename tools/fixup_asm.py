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

# 7. hazard nop between a floating multiply and a dependent floating multiply
#
# The VR4300 cannot forward a multiply result straight into the next multiply,
# so the period assembler padded the pair. Every other dependent FP-arithmetic
# pair issues back-to-back, which is why this is a rule about mul->mul and not
# about FP latency in general. Counted over the ROM's .text, classifying every
# dependent pair of add/sub/mul/div by opcode:
#
#     mul.s -> mul.s   21 with a nop, 0 back-to-back
#     mul.d -> mul.d    5 with a nop, 0 back-to-back
#     everything else   0 with a nop, 793 back-to-back
#
# (one lone add.d -> mul.d at 0x801CA9D8 carries a nop against 10 that do not;
# that pair is left alone.)
FMUL = re.compile(r'^\s*mul\.([sd])\s+\$f(\d+),\s*\$f(\d+),\s*\$f(\d+)\s*$')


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


def fixup(src, dst):
    out = []
    n_move = n_dfp = n_fp = n_sym = n_div = n_bare = n_lit = 0
    lines = open(src).readlines()

    # Pass 1: insert the MIPS II hazard nop between an FP compare and the
    # branch that reads its result.
    # The nop goes immediately BEFORE the branch, not after the compare. At -O2
    # cc1 puts ".set noreorder" between the two, and a nop placed ahead of that
    # directive is still in reorder mode, where "as -O1" deletes it as
    # unneeded -- silently costing one word per FP compare.
    want_nop = set()
    for i, line in enumerate(lines):
        head = FPCMP.match(line) or FPMUL.match(line)
        if not head:
            continue
        j = i + 1
        while j < len(lines) and SKIPPABLE.match(lines[j]):
            j += 1
        if j >= len(lines):
            continue
        if FPCMP.match(line) and FPBR.match(lines[j]):
            want_nop.add(j)
        elif FPMUL.match(line) and FPMUL.match(lines[j]):
            want_nop.add(j)
    hazard = []
    for i, line in enumerate(lines):
        if i in want_nop:
            hazard.append("\tnop\n")
            n_fp += 1
        hazard.append(line)
    lines = hazard

    # Pass 1b: insert the VR4300 hazard nop between a floating multiply and a
    # dependent floating multiply. As above the nop is emitted inside an
    # explicit .set noreorder, because "as -O1" deletes a nop it believes the
    # hardware interlocks.
    want_nop = set()
    for i, line in enumerate(lines):
        m = FMUL.match(line.rstrip("\n"))
        if not m:
            continue
        fmt, fd = m.group(1), m.group(2)
        j = i + 1
        while j < len(lines) and SKIPPABLE.match(lines[j]):
            j += 1
        if j >= len(lines):
            continue
        m2 = FMUL.match(lines[j].rstrip("\n"))
        if m2 and m2.group(1) == fmt and fd in (m2.group(3), m2.group(4)):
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

    # Pass 2: give every li.s/li.d a .rdata pool entry, and emit each
    # function's pool immediately ahead of its .ent.
    pool_at = {}    # index of a .ent line -> the pool block to print before it
    li_label = {}   # index of a li line   -> its pool label
    counter = 0
    i = 0
    while i < len(lines):
        m = ENT.match(lines[i])
        if not m:
            i += 1
            continue
        name = m.group(1)
        entries = []
        j = i + 1
        while j < len(lines) and not END.match(lines[j]):
            mm = LI_FP.match(lines[j].rstrip("\n"))
            if mm:
                label = "$FP%d" % counter
                counter += 1
                li_label[j] = label
                entries.append((label, mm.group(2), float(mm.group(4))))
            j += 1
        if entries:
            block = ["\t.rdata\n", "\t.align\t2\n"]
            for label, op, val in entries:
                block.append("%s:\n" % label)
                packed = struct.pack(">f" if op == "li.s" else ">d", val)
                for k in range(0, len(packed), 4):
                    block.append("\t.word\t0x%08X\n" %
                                 struct.unpack(">I", packed[k:k + 4])[0])
            block.append("\t.text\n")
            pool_at[i] = "".join(block)
        i = j + 1

    out2 = []
    for i, line in enumerate(lines):
        if i in pool_at:
            out2.append(pool_at[i])
        if i in li_label:
            mm = LI_FP.match(line.rstrip("\n"))
            indent, op, reg, _ = mm.groups()
            reg = int(reg)
            label = li_label[i]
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

        m = DFP_BASE.match(raw)
        if m:
            indent, op, reg, off, base = m.groups()
            reg = int(reg)
            word = "swc1" if op == "s.d" else "lwc1"
            out.append("%s%s\t$f%d,%s(%s)\n" % (indent, word, reg + 1, off, base))
            out.append("%s%s\t$f%d,%s(%s)\n" % (indent, word, reg, bump(off), base))
            n_dfp += 1
            continue
        m = DFP_SYM.match(raw)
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
    if len(sys.argv) != 3:
        raise SystemExit("usage: fixup_asm.py <in.s> <out.s>")
    fixup(sys.argv[1], sys.argv[2])
