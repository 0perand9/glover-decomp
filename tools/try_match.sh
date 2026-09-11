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
T=$(mktemp -d)
cpp -nostdinc -Iinclude -I. "$CFILE" -o "$T/x.i" || exit 1
$CC1 "$T/x.i" -o "$T/x.s" $FLAGS -quiet || exit 1
${PYTHON:-python3} tools/fixup_asm.py "$T/x.s" "$T/y.s"
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections "$AS_OPT" -o "$T/y.o" "$T/y.s" || exit 1
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text "$T/y.o" "$T/y.bin" || exit 1
# Record which .text offsets carry a relocation. Those words still hold a
# placeholder (0 address) until link time, so only their opcode and registers
# are meaningful for comparison.
mips-unknown-linux-gnu-objdump -r "$T/y.o" 2>/dev/null \
  | awk '/^RELOCATION RECORDS FOR \[.text\]/{f=1;next} /^RELOCATION/{f=0} f&&/^[0-9a-f]+/{print $1}' \
  > "$T/relocs.txt" || true
MIPS_BIN="$T/y.bin" SYMNAME="$SYM" ${PYTHON:-python3} - <<'PY'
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
UNDEF=$(mips-unknown-linux-gnu-nm -u "$T/y.o" 2>/dev/null | awk '{print $NF}' | sort -u)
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
