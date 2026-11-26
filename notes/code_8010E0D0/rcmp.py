#!/usr/bin/env python
"""rcmp.py obj.o func_XXXXXXXX  -- compare one function of an unlinked object against the ROM,
resolving HI16/LO16/26 relocations against D_/func_/jtbl_ names and the linker scripts, so a
store to the wrong address is a mismatch instead of a masked relocation. Run inside the
project's nix-shell (needs the mips binutils and rabbitizer). ALL=1 prints every row, LCS=1
adds an opcode+register LCS when the function does not match. See README.md here."""
import sys,os,struct,subprocess,re
import rabbitizer
obj,sym=sys.argv[1],sys.argv[2]
W=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))   # the checkout this file is in
rom=open(W+'/baserom.z64','rb').read()
P='mips-unknown-linux-gnu-'
subprocess.check_call([P+'objcopy','-O','binary','--only-section=.text',obj,obj+'.bin'])
text=open(obj+'.bin','rb').read()
syms=[]
for l in subprocess.check_output([P+'nm','-n',obj]).decode().splitlines():
    p=l.split()
    if len(p)==3 and p[1] in 'Tt': syms.append((int(p[0],16),p[2]))
st=None
for a,n in syms:
    if n==sym: st=a
later=[a for a,n in syms if a>st and not n.startswith(('$','.','gcc2'))]
en=min(later) if later else len(text)
# known addresses
known={}
for fn in ('linker_scripts/symbol_addrs.txt','linker_scripts/hardcoded_syms.txt','linker_scripts/undefined_syms_auto.txt','linker_scripts/undefined_funcs_auto.txt'):
    try:
        for l in open(os.path.join(W,fn)):
            m=re.match(r'\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;',l)
            if m: known[m.group(1)]=int(m.group(2),16)
    except OSError: pass
def addr(name):
    m=re.match(r'(D|func|jtbl)_([0-9A-F]{8})$',name)
    if m: return int(m.group(2),16)
    return known.get(name)
relocs=[]
insec=False
for l in subprocess.check_output([P+'objdump','-r',obj]).decode().splitlines():
    if l.startswith('RELOCATION RECORDS FOR'): insec='[.text]' in l; continue
    p=l.split()
    if insec and len(p)==3 and re.match(r'[0-9a-f]{8}$',p[0]): relocs.append((int(p[0],16),p[1],p[2]))
def W32(b,o): return struct.unpack('>I',b[o:o+4])[0]
expect={}   # offset -> expected word or None(mask)
pend=[]
for off,typ,name in relocs:
    w=W32(text,off)
    if typ=='R_MIPS_26':
        a=addr(name)
        expect[off]=None if a is None else (w&0xFC000000)|((a>>2)&0x3FFFFFF)
    elif typ=='R_MIPS_HI16':
        pend.append((off,name))
    elif typ=='R_MIPS_LO16':
        lo=w&0xFFFF; slo=lo-0x10000 if lo&0x8000 else lo
        a=addr(name)
        newp=[]
        for ho,hn in pend:
            if hn!=name: newp.append((ho,hn)); continue
            hw=W32(text,ho)
            if a is None: expect[ho]=None
            else:
                v=a+((hw&0xFFFF)<<16)+slo
                expect[ho]=(hw&0xFFFF0000)|(((v+0x8000)>>16)&0xFFFF)
        # LO16 with no pending HI: uses last HI addend
        if a is None: expect[off]=None
        else:
            # find hi addend: the most recent HI16 for this name
            hi=0
            for ho,hn in pend:
                if hn==name: hi=W32(text,ho)&0xFFFF
            if not any(hn==name for ho,hn in pend) and lasthi.get(name) is not None: hi=lasthi[name]
            v=a+(hi<<16)+slo
            expect[off]=(w&0xFFFF0000)|(v&0xFFFF)
        for ho,hn in pend:
            if hn==name:
                globals().setdefault('lasthi',{})[name]=W32(text,ho)&0xFFFF
        pend=newp
    else:
        expect[off]=None
    globals().setdefault('lasthi',{})
vram=int(sym.split('_')[-1],16); roff=vram-0x80100000+0x1000
tn=0
while True:
    wv=W32(rom,roff+tn*4); tn+=1
    if wv==0x03E00008: tn+=1; break
n=(en-st)//4
print(f"{sym}: built {n} insn, target {tn} insn"+("" if n==tn else "   <-- LENGTH MISMATCH"))
ok=0; masked=0
def dis(v,va):
    ins=rabbitizer.Instruction(v,va)
    return ins.disassemble(None,0) if ins.isValid() else f".word 0x{v:08X}"
for i in range(max(n,tn)):
    va=vram+i*4
    w=W32(rom,roff+i*4)
    if i>=n:
        print(f"  !! {va:08X}  {w:08X}  --------   {dis(w,va):34s} |"); continue
    g=W32(text,st+i*4); o=st+i*4
    if o in expect:
        e=expect[o]
        if e is None:
            if (w>>26) in (2,3): same=(g>>26)==(w>>26)
            else: same=(w>>16)==(g>>16)
            tag='~m' if same else '!!'; masked+=same
        else:
            same=(e==w); tag='  ' if same else '!R'; g=e
    else:
        # branch targets are pc-relative and already final
        same=(w==g); tag='  ' if same else '!!'
    ok+=same
    if not same or os.environ.get('ALL'):
        print(f"  {tag} {va:08X}  {w:08X}  {g:08X}   {dis(w,va):34s} | {dis(g,va)}")
print(f"{ok}/{tn} words match ({masked} unresolved relocs masked)"+("   *** FULL (resolved) ***" if ok==tn and n==tn else ""))
if os.environ.get('LCS') and not (ok==tn and n==tn):
    def key(v): 
        op=v>>26
        if op in (2,3): return op<<26
        if op==0: return v
        return v&0xFFFF0000 if op not in (1,4,5,6,7,20,21,22,23,17) else v&0xFFFF0000
    A=[key(W32(rom,roff+i*4)) for i in range(tn)]; B=[key(W32(text,st+i*4)) for i in range(n)]
    prev=[0]*(n+1)
    for i in range(1,tn+1):
        cur=[0]*(n+1)
        for j in range(1,n+1):
            cur[j]=prev[j-1]+1 if A[i-1]==B[j-1] else max(prev[j],cur[j-1])
        prev=cur
    print(f"  LCS (opcode+regs) {prev[n]}/{tn}")
