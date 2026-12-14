#!/usr/bin/env bash
# Compile a candidate C file with the period compiler and compare it word-by-word
# against the original function in the base ROM.
#   tools/try_match.sh <file.c> <func_ADDR> [cc1flags...]
set -u
CFILE=$1; SYM=$2; shift 2
FLAGS=${*:--O2}
# Default to the compiler the build actually uses. Defaulting to stock gcc272
# here silently tested against the wrong compiler and produced spurious
# near-misses (e.g. float literals losing 3 mantissa bits), which in turn
# invited bogus "fixes" like passing a float as a u32 bit pattern.
CC1=${CC1:-tools/sn272/cc1-sn0001}
# Python and MIPS binutils as the Makefile finds them.
PY=${PYTHON:-$(for p in .venv/bin/python ../.venv/bin/python python3; do command -v "$p" && break; done)}
CROSS=${CROSS:-$(for p in mips-unknown-linux-gnu- mips-linux-gnu- mips-suse-linux- mips64-linux-gnu-; do command -v "${p}as" >/dev/null && { echo "$p"; break; }; done)}
# Assembler optimisation level. Most TUs assemble at -O1, but not all -- the
# Makefile sets it per TU and src/sprite.c needs -O2. It matters here because
# gas -O2 splits a macro (e.g. the lui+sw of a store to a global) so the second
# half can fill a branch's delay slot, which -O1 leaves unfilled. Getting it
# wrong does not merely change a word: the score becomes a LOWER BOUND, and a
# function that links byte-exact can report short. func_801CC0F4 reported 7/9
# at -O1 and is a full match at -O2.
# Check what the Makefile sets for your TU (grep ASFLAGS_C) and pass it:
#     AS_OPT=-O2 bash tools/try_match.sh cand.c func_801CC0F4 '-O2 -G0'
AS_OPT=${AS_OPT:--O1}
# SDK=1 selects the assembler behaviour of the N64 SDK library objects (vram
# above ~0x801BB700), which did NOT go through the same assembler as the game's
# own code: it inserts a hazard nop after a coprocessor move whose destination
# the next instruction reads, assembles s.d/l.d as real sdc1/ldc1, and expands
# li.s inline as lui(/ori)/mtc1 instead of pooling the value. -march=mips2 -G 0
# reproduces all three, provided fixup_asm leaves s.d and li.s alone (--sdk).
# The Makefile sets the same pair per TU; src/sprite.c is built this way.
# Headers as the build gives them (notes/LIBRARIES.md): libultra's public
# include/ for an SDK object, the game's include/ and the libraries' public
# ones otherwise; and the file's own directory for its private headers.
if [ "${SDK:-0}" = 1 ]; then
    FIXUP_FLAGS=--sdk
    AS_ARCH="-march=mips2 -G 0"
    INCS="-Ilib/libultra/include"
else
    FIXUP_FLAGS=
    AS_ARCH=-march=vr4300
    INCS="-Iinclude -Ilib/libultra/include -Ilib/libsn/include -Ilib/audiodrv/include"
fi
T=$(mktemp -d)
cpp -nostdinc $INCS -I"$(dirname "$CFILE")" "$CFILE" -o "$T/x.i" || exit 1
$CC1 "$T/x.i" -o "$T/x.s" $FLAGS -quiet || exit 1
"$PY" tools/fixup_asm.py $FIXUP_FLAGS "$T/x.s" "$T/y.s"
"${CROSS}as" -EB $AS_ARCH -mabi=32 -no-pad-sections "$AS_OPT" -o "$T/y.o" "$T/y.s" || exit 1
"${CROSS}objcopy" -O binary --only-section=.text "$T/y.o" "$T/y.bin" || exit 1
# Record which .text offsets carry a relocation. Those words still hold a
# placeholder (0 address) until link time, so only their opcode and registers
# are meaningful for comparison.
"${CROSS}objdump" -r "$T/y.o" 2>/dev/null \
  | awk '/^RELOCATION RECORDS FOR \[.text\]/{f=1;next} /^RELOCATION/{f=0} f&&/^[0-9a-f]+/{print $1}' \
  > "$T/relocs.txt" || true
MIPS_BIN="$T/y.bin" SYMNAME="$SYM" "$PY" - <<'PY'
import os,struct
import rabbitizer
rom=open('baserom.z64','rb').read()
relocs=set()
try:
    for ln in open(os.path.join(os.path.dirname(os.environ['MIPS_BIN']),'relocs.txt')):
        ln=ln.strip()
        if ln: relocs.add(int(ln,16))
except OSError:
    pass
sym=os.environ['SYMNAME']; vram=int(sym.split('_')[-1],16)
off=vram-0x80100000+0x1000
got=open(os.environ['MIPS_BIN'],'rb').read()
# True function length: walk to jr $ra and include its delay slot. Using the
# built length instead would silently compare against the wrong window whenever
# the candidate comes out a different size.
tn=0
while True:
    wv=struct.unpack('>I',rom[off+tn*4:off+tn*4+4])[0]
    tn+=1
    if wv==0x03E00008:
        tn+=1
        break
n=len(got)//4
want=rom[off:off+max(n,tn)*4]
ok=0
print(f"{sym}: built {n} insn, target {tn} insn" + ("" if n==tn else "   <-- LENGTH MISMATCH"))
for i in range(n):
    w=struct.unpack('>I',want[i*4:i*4+4])[0]
    g=struct.unpack('>I',got[i*4:i*4+4])[0]
    # A relocated word still holds a placeholder before linking. Compare only
    # the parts the compiler chose -- opcode and register fields -- and ignore
    # the address payload the linker will fill in.
    if i*4 in relocs:
        if (w>>26) in (2, 3):          # j / jal: opcode only, rest is target
            reloc = (g>>26) == (w>>26)
        else:                          # lui/addiu/lw/sw: opcode+regs, not imm16
            reloc = (w >> 16) == (g >> 16)
    else:
        reloc = False
    same = (w==g) or reloc
    ok+=same
    va=vram+i*4
    def dis(v):
        ins=rabbitizer.Instruction(v,va)
        return ins.disassemble(None,0) if ins.isValid() else f".word 0x{v:08X}"
    tag='  ' if w==g else ('~r' if reloc else '!!')
    print(f"  {tag} {va:08X}  {w:08X}  {g:08X}   {dis(w):32s} | {dis(g)}")
print(f"\n{ok}/{tn} words match" + ("   *** FULL MATCH (modulo relocs) ***" if ok==tn and n==tn else ""))

# Segment-aligned scoring. A whole-function score is dominated by alignment:
# one missing instruction shifts every later word and the tail reads as garbage,
# so the number stops measuring how close the source is and starts measuring
# where the first length error happens. That has mis-ranked work twice -- one
# function read 5/148 when an alignment-aware count put it at 133, and another
# looked ~310 words better than it was, which sent an agent at the wrong region
# first.
#
# Splitting both streams at every jal bounds the damage: a length error inside
# one call-to-call segment cannot propagate past it. Per-segment numbers tell
# you WHERE the work is. Enabled with SEGSCORE=1; off by default so the normal
# output is unchanged.
if os.environ.get('SEGSCORE'):
    def segs(buf, count):
        out, start = [], 0
        for k in range(count):
            w = struct.unpack('>I', buf[k*4:k*4+4])[0]
            if (w >> 26) == 3:            # jal ends a segment (after its delay slot)
                out.append((start, min(k+2, count)))
                start = min(k+2, count)
        if start < count:
            out.append((start, count))
        return out
    ws, gs = segs(want, tn), segs(got, n)
    print(f"\n  segment-aligned ({len(ws)} target segments, {len(gs)} built)")
    print("  seg  vram      target  matched  deficit")
    tot = 0
    for si, (a, b) in enumerate(ws):
        tlen = b - a
        if si < len(gs):
            ga, gb = gs[si]
            glen = gb - ga
            m = 0
            for k in range(min(tlen, glen)):
                wv = struct.unpack('>I', want[(a+k)*4:(a+k)*4+4])[0]
                gv = struct.unpack('>I', got[(ga+k)*4:(ga+k)*4+4])[0]
                if wv == gv:
                    m += 1
                elif (ga+k)*4 in relocs:
                    m += 1 if ((wv >> 26) in (2, 3) and (gv >> 26) == (wv >> 26)) \
                           or ((wv >> 16) == (gv >> 16)) else 0
        else:
            glen, m = 0, 0
        tot += m
        flag = '' if glen == tlen else f'  <-- {glen-tlen:+d} insn'
        bar = '' if m == tlen else '   *'
        print(f"  {si:3d}  {vram+a*4:08X}  {tlen:6d}  {m:7d}  {flag}{bar}")
    print(f"\n  {tot}/{tn} segment-aligned")

    # Segmenting at jal does nothing for a function with no internal calls --
    # it degenerates to one segment and a single missing instruction still
    # wrecks the number (func_801C984C: 1/53, one insn short). So also do a
    # proper LCS alignment, which is independent of calls and localises the
    # edits. This is what a hand count approximates when someone reports
    # "52/53" for a candidate the harness scores at 1.
    def eq(wi, gi):
        wv = struct.unpack('>I', want[wi*4:wi*4+4])[0]
        gv = struct.unpack('>I', got[gi*4:gi*4+4])[0]
        if wv == gv:
            return True
        if gi*4 in relocs:
            if (wv >> 26) in (2, 3):
                return (gv >> 26) == (wv >> 26)
            return (wv >> 16) == (gv >> 16)
        return False
    prev = [0]*(n+1)
    for i in range(1, tn+1):
        cur = [0]*(n+1)
        for j in range(1, n+1):
            cur[j] = prev[j-1]+1 if eq(i-1, j-1) else max(prev[j], cur[j-1])
        prev = cur
    print(f"  {prev[n]}/{tn} LCS-aligned   (call-independent; survives a length error)")
    if prev[n] > ok:
        print(f"  The whole-function score above ({ok}) is depressed by "
              f"{prev[n]-ok} words of pure misalignment.")
        print("  Fix the length first -- until then the flat score measures "
              "where the first")
        print("  length error is, not how close the source is.")
    print("  The per-segment column is the actionable part: it says WHERE the")
    print("  work is. Treat the total as method-dependent -- how you bound a")
    print("  segment and align inside it changes it by a lot -- and do not")
    print("  quote it as a score. Segments flagged with an insn delta hold a")
    print("  length error; segments marked * differ without one.")
PY

# --- link check -------------------------------------------------------------
# The comparison above is relocation-aware: a word carrying a relocation is
# compared on opcode and registers only, because the address is not filled in
# until link time. That is correct for matching, but it means an UNDEFINED
# symbol is indistinguishable from a correct reference, and the function
# reports a full match while being unlinkable.
#
# This matters because cc1 emits some calls itself, under names the ROM's own
# disassembly never uses: sqrtf() becomes an inline sqrt.s plus a NaN-path
# "jal sqrtf", and a 64-bit divide becomes "__udivdi3". Both needed an alias
# in linker_scripts/hardcoded_syms.txt before the real build would link.
UNDEF=$("${CROSS}nm" -u "$T/y.o" 2>/dev/null | awk '{print $NF}' | sort -u)
if [ -n "$UNDEF" ]; then
    KNOWN="$T/known.txt"
    {
        # absolute symbols assigned in the hand-written and generated scripts
        grep -hoE '^[A-Za-z_][A-Za-z0-9_]*[[:space:]]*=' linker_scripts/*.txt 2>/dev/null \
            | tr -d ' ='
        # everything splat labelled in the disassembly -- including
        # asm/nonmatchings/, or every not-yet-decompiled sibling in the same
        # translation unit is reported as undefined. False positives here are
        # worse than useless: they train you to ignore the warning.
        grep -rhoE '^[a-z]*label[[:space:]]+[A-Za-z_][A-Za-z0-9_]*' \
             asm/*.s asm/data/*.s asm/nonmatchings/*/*.s 2>/dev/null \
            | awk '{print $2}'
        # and everything already decompiled to C
        grep -rhoE '^[A-Za-z_][A-Za-z0-9_ \*]*\bfunc_[0-9A-F]+[[:space:]]*\(' src/*.c 2>/dev/null \
            | grep -oE 'func_[0-9A-F]+'
    } | sort -u > "$KNOWN"
    MISSING=""
    for sym in $UNDEF; do
        grep -qxF "$sym" "$KNOWN" || MISSING="$MISSING $sym"
    done
    if [ -n "$MISSING" ]; then
        printf '\n\033[31mWILL NOT LINK\033[0m  undefined:%s\n' "$MISSING"
        echo "  Nothing defines these. If a name looks like a compiler builtin"
        echo "  (sqrtf, __udivdi3, fmodf) cc1 emitted the call itself and the"
        echo "  name needs an alias in linker_scripts/hardcoded_syms.txt."
        echo "  Otherwise it is a typo or a symbol splat never labelled."
    fi
fi

rm -rf "$T"
