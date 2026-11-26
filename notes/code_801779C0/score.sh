#!/usr/bin/env bash
# Whole-TU scorer: compile a candidate copy of the TU (pragmas stripped) and
# compare every function it defines against the ROM at that function's own
# address, so a candidate may hold the __inline functions its target
# open-codes. A function named on the command line that does not match is
# printed as an LCS diff (opcode and registers; branch offsets ignored).
# NOT a link and NOT a pool check: a wrong double literal scores FULL here.
#   score.sh <file.c> [func ...]      (run from the worktree root, in nix-shell)
# Env: V=1 prints the full side-by-side for the named functions; KEEP=dir keeps
# the intermediate files there; DA=1 adds -da dumps.
set -u
CFILE=$1; shift
FUNCS="$*"
CC1=tools/sn272/cc1-sn0001
T=${KEEP:-$(mktemp -d)}
mkdir -p "$T"
grep -v 'GLOBAL_ASM' "$CFILE" > "$T/x.c"
cpp -nostdinc -Iinclude -I. "$T/x.c" -o "$T/x.i" || exit 1
( cd "$T" && $OLDPWD/$CC1 x.i -o x.s -O2 -G0 -quiet ${DA:+-da} ) || exit 1
${PYTHON:-python3} tools/fixup_asm.py "$T/x.s" "$T/y.s"
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o "$T/y.o" "$T/y.s" || exit 1
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text "$T/y.o" "$T/y.bin" || exit 1
mips-unknown-linux-gnu-objcopy -O binary --only-section=.rodata "$T/y.o" "$T/y.rodata" 2>/dev/null
mips-unknown-linux-gnu-objdump -r "$T/y.o" 2>/dev/null \
  | awk '/^RELOCATION RECORDS FOR \[.text\]/{f=1;next} /^RELOCATION/{f=0} f&&/^[0-9a-f]+/{print $1}' \
  > "$T/relocs.txt" || true
mips-unknown-linux-gnu-nm -n "$T/y.o" | awk '$2=="T"{print $1, $3}' > "$T/syms.txt"
mips-unknown-linux-gnu-objdump -h "$T/y.o" | awk '$2==".rodata"||$2==".rdata"||$2==".data"{print "  section", $2, "size", $3}'
T="$T" FUNCS="$FUNCS" V="${V:-}" ${PYTHON:-python3} - <<'PY'
import os,struct
import rabbitizer
T=os.environ['T']
rom=open('baserom.z64','rb').read()
got=open(T+'/y.bin','rb').read()
relocs=set(int(l,16) for l in open(T+'/relocs.txt') if l.strip())
syms=[(int(a,16),n) for a,n in (l.split() for l in open(T+'/syms.txt'))]
want_f=os.environ['FUNCS'].split()
verbose=os.environ.get('V')
for idx,(a,name) in enumerate(syms):
    end=syms[idx+1][0] if idx+1<len(syms) else len(got)
    if not name.startswith('func_'): continue
    if want_f and name not in want_f: continue
    vram=int(name.split('_')[-1],16)
    off=vram-0x80100000+0x1000
    tn=0
    while True:
        wv=struct.unpack('>I',rom[off+tn*4:off+tn*4+4])[0]
        tn+=1
        if wv==0x03E00008:
            tn+=1; break
    n=(end-a)//4
    ok=0; lines=[]
    for i in range(max(n,tn)):
        w=struct.unpack('>I',rom[off+i*4:off+i*4+4])[0] if i<tn else None
        g=struct.unpack('>I',got[a+i*4:a+i*4+4])[0] if i<n else None
        same=False; reloc=False
        if w is not None and g is not None:
            if (a+i*4) in relocs:
                if (w>>26) in (2,3): reloc=(g>>26)==(w>>26)
                else: reloc=(w>>16)==(g>>16)
            same=(w==g) or reloc
            # internal j targets: compare relative
            if not same and (w>>26)==2 and (g>>26)==2:
                wt=((w&0x3FFFFFF)<<2)|0x80000000; gt=(g&0x3FFFFFF)<<2
                same = (wt-vram)==(gt-a)
        ok+=same
        va=vram+i*4
        def dis(v):
            if v is None: return ''
            ins=rabbitizer.Instruction(v,va)
            return ins.disassemble(None,0) if ins.isValid() else f".word 0x{v:08X}"
        tag='  ' if same else '!!'
        lines.append(f"  {tag} {va:08X}  {dis(w):40s} | {dis(g)}")
    full = ok==tn and n==tn
    print(f"{name}: {ok}/{tn}  (built {n})" + ("  FULL" if full else ""))
    if verbose:
        print("\n".join(lines))
    elif want_f and not full:
        import re
        def W(i): return struct.unpack('>I',rom[off+i*4:off+i*4+4])[0]
        def G(j): return struct.unpack('>I',got[a+j*4:a+j*4+4])[0]
        def eq(i,j):
            w=W(i); g=G(j)
            if w==g: return True
            if (a+j*4) in relocs:
                if (w>>26) in (2,3): return (g>>26)==(w>>26)
                return (w>>16)==(g>>16)
            if (w>>26)==2 and (g>>26)==2: return True
            # branches: compare opcode+regs only
            if (w>>26)==(g>>26) and (w>>26) in (1,4,5,6,7,20,21,22,23,17) and (w>>16)==(g>>16) and ((w>>26)!=17 or ((w>>21)&31)==8): return True
            return False
        L=[[0]*(n+2) for _ in range(tn+2)]
        for i in range(tn-1,-1,-1):
            Li=L[i]; Li1=L[i+1]
            for j in range(n-1,-1,-1):
                Li[j]=Li1[j+1]+1 if eq(i,j) else max(Li1[j],Li[j+1])
        def dis(v,va):
            ins=rabbitizer.Instruction(v,va)
            return re.sub(r'\s+',' ',ins.disassemble(None,0) if ins.isValid() else f".word 0x{v:08X}")
        i=j=0; hunks=[]; cur=None
        while i<tn or j<n:
            if i<tn and j<n and eq(i,j):
                cur=None; i+=1; j+=1; continue
            if cur is None:
                cur=[[],[]]; hunks.append(cur)
            if j<n and (i==tn or L[i][j+1]>=L[i+1][j]):
                cur[1].append(j); j+=1
            else:
                cur[0].append(i); i+=1
        print(f"  LCS {L[0][0]}/{tn}, {len(hunks)} hunks")
        for h in hunks:
            for k in h[0]: print(f"    - {vram+k*4:08X} {dis(W(k),vram+k*4)}")
            for k in h[1]: print(f"    +          {dis(G(k),vram+k*4)}")
            print("    --")
PY
# Resolved-relocation check, when notes/code_8010E0D0/rcmp.py is in the tree
# (it is on main): a store to the wrong symbol or addend is a mismatch there,
# where the comparison above masks every relocated word.
if [ -f notes/code_8010E0D0/rcmp.py ]; then
  for f in ${FUNCS:-$(awk '{print $2}' "$T/syms.txt" | grep '^func_')}; do
    ${PYTHON:-python3} notes/code_8010E0D0/rcmp.py "$T/y.o" $f 2>&1 \
      | grep -E '!R|words match' | sed "s/^/  [rcmp $f] /" | tail -6
  done
fi
