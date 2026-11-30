#!/usr/bin/env python
"""cmp0.py obj.o func_XXXXXXXX [-v] [-n HUNKS]
Compare one function of an unlinked object against the ROM, relocation-aware:
 * HI16/LO16/26 against D_/func_ names and the linker scripts are resolved to final words;
 * references to the object's own pool (.rdata/.rodata) compare the pooled VALUE with the
   value the ROM loads from its pool at the same instruction;
 * local `j` targets are compared function-relative.
Prints: length, positional prefix (first differing address), and an aligned (difflib) score
with the differing hunks. Run inside the project's nix-shell."""
import sys,os,struct,subprocess,re,difflib
import rabbitizer
args=[a for a in sys.argv[1:] if not a.startswith('-')]
obj,sym=args[0],args[1]
VERB='-v' in sys.argv
NH=40
if '-n' in sys.argv: NH=int(sys.argv[sys.argv.index('-n')+1])
W=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))   # the checkout this file is in
rom=open(W+'/baserom.z64','rb').read()
P='mips-unknown-linux-gnu-'
def sec(name):
    t=obj+'.'+name.strip('.')+'.bin'
    subprocess.call([P+'objcopy','-O','binary','--only-section='+name,obj,t],stderr=subprocess.DEVNULL)
    try: return open(t,'rb').read()
    except OSError: return b''
text=sec('.text'); rdata=sec('.rdata') or sec('.rodata')
syms=[]
for l in subprocess.check_output([P+'nm','-n',obj]).decode().splitlines():
    p=l.split()
    if len(p)==3 and p[1] in 'Tt': syms.append((int(p[0],16),p[2]))
st=None
for a,n in syms:
    if n==sym: st=a
if st is None: sys.exit('no symbol '+sym)
later=[a for a,n in syms if a>st and re.match(r'func_|[A-Za-z_]\w*$',n) and not n.startswith(('$','.','gcc2'))]
en=min(later) if later else len(text)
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
vram=int(sym.split('_')[-1],16); roff=vram-0x80100000+0x1000
tn=0
while True:
    wv=W32(rom,roff+tn*4); tn+=1
    if wv==0x03E00008: tn+=1; break
n=(en-st)//4
# ---- built tokens: (exact, loose)
B=[None]*n
bw=[W32(text,st+i*4) for i in range(n)]
rel={o:(t,nm) for o,t,nm in relocs}
unres=set()
pend=[]   # pending HI16s
for i in range(n):
    o=st+i*4; w=bw[i]
    if o in rel:
        typ,name=rel[o]
        if typ=='R_MIPS_26':
            if name in ('.text',):
                tgt=((w&0x3FFFFFF)<<2)-st
                B[i]=(('J',w>>26,tgt),('J',w>>26))
            else:
                a=addr(name)
                if a is None: unres.add(name); B[i]=(('JU',w>>26,name),('J',w>>26))
                else: B[i]=(('JA',w>>26,a),('JA',w>>26,a))
        elif typ=='R_MIPS_HI16':
            pend.append(i); B[i]=None
        elif typ=='R_MIPS_LO16':
            lo=w&0xFFFF; slo=lo-0x10000 if lo&0x8000 else lo
            # pair with pending HIs of same symbol
            his=[j for j in pend if rel[st+j*4][1]==name]
            if his: lasthi=bw[his[-1]]&0xFFFF
            pend=[j for j in pend if j not in his]
            full=(lasthi<<16)+slo
            if name in ('.rdata','.rodata'):
                val=W32(rdata,full) if full+4<=len(rdata) else None
                for j in his: B[j]=(('PH',bw[j]>>16),('PH',bw[j]>>16))
                B[i]=(('PL',w>>16,val),('PL',w>>16,val))
            else:
                a=addr(name)
                if a is None:
                    unres.add(name)
                    for j in his: B[j]=(('UH',bw[j]>>16,name),)*2
                    B[i]=(('UL',w>>16,name,full),)*2
                else:
                    v=a+full
                    for j in his:
                        t=('W',(bw[j]&0xFFFF0000)|(((v+0x8000)>>16)&0xFFFF)); B[j]=(t,t)
                    t=('W',(w&0xFFFF0000)|(v&0xFFFF)); B[i]=(t,t)
        else:
            B[i]=(('?',w),('?',w))
    else:
        op=w>>26
        if op in (1,4,5,6,7,20,21,22,23) or (op==17 and ((w>>21)&31)==8):
            B[i]=(('W',w),('BR',w&0xFFFF0000))
        else: B[i]=(('W',w),('W',w))
for i in range(n):
    if B[i] is None: B[i]=(('W',bw[i]),('W',bw[i]))
# ---- ROM tokens
PLO,PHI=0x80105940,0x80105BA0
R=[None]*tn
rw=[W32(rom,roff+i*4) for i in range(tn)]
lastlui={}
for i in range(tn):
    w=rw[i]; op=w>>26
    if op in (2,3):
        tgt=((w&0x3FFFFFF)<<2)|0x80000000
        if vram<=tgt<vram+tn*4: R[i]=(('J',op,tgt-vram),('J',op))
        else: R[i]=(('JA',op,tgt),('JA',op,tgt))
        continue
    if op==15:
        rt=(w>>16)&31; lastlui[rt]=(i,w&0xFFFF)
        R[i]=(('W',w),('W',w)); continue
    if op in (1,4,5,6,7,20,21,22,23) or (op==17 and ((w>>21)&31)==8):
        R[i]=(('W',w),('BR',w&0xFFFF0000)); continue
    # memory op or addiu using a lui'd base into the pool
    rs=(w>>21)&31
    if op>=32 or op==9:
        if rs in lastlui:
            j,hi=lastlui[rs]
            lo=w&0xFFFF; slo=lo-0x10000 if lo&0x8000 else lo
            a=(hi<<16)+slo
            if PLO<=a<PHI and i-j<=2:
                val=W32(rom,a-0x80100000+0x1000)
                R[j]=(('PH',rw[j]>>16),('PH',rw[j]>>16))
                R[i]=(('PL',w>>16,val),('PL',w>>16,val))
                continue
    R[i]=(('W',w),('W',w))
    # a write to a register kills its lui (approx: rt of I-type, rd of R-type)
    if op==0:
        rd=(w>>11)&31; lastlui.pop(rd,None)
    elif op<32 and op not in (4,5,6,7,1):
        lastlui.pop((w>>16)&31,None)
    elif 32<=op<40:
        lastlui.pop((w>>16)&31,None)
def dis(v,va):
    ins=rabbitizer.Instruction(v,va)
    return ins.disassemble(None,0) if ins.isValid() else f".word 0x{v:08X}"
def bword(i):
    t=B[i][0]
    return t[1] if t[0]=='W' else bw[i]
def note(t):
    if t[0]=='PL': return ' {pool %s}'%('%08X'%t[2] if t[2] is not None else '?')
    if t[0] in('UL','UH','JU'): return ' {%s}'%t[2]
    if t[0]=='J': return ' {j +0x%X}'%t[2]
    return ''
print(f"{sym}: built {n} insn, target {tn} insn"+("" if n==tn else "   <-- LENGTH MISMATCH"))
pre=0
while pre<min(n,tn) and B[pre][0]==R[pre][0]: pre+=1
exact=sum(1 for i in range(min(n,tn)) if B[i][0]==R[i][0])
print(f"positional: {exact}/{tn} exact; prefix {pre} insns"+(f", first diff at {vram+pre*4:08X} (+0x{pre*4:X})" if pre<tn else "  *** FULL (resolved) ***"))
if unres: print("unresolved symbols:",' '.join(sorted(unres)))
if not (n==tn and exact==tn):
    sm=difflib.SequenceMatcher(None,[r[1] for r in R],[b[1] for b in B],autojunk=False)
    ops=sm.get_opcodes()
    al=sum(i2-i1 for tag,i1,i2,j1,j2 in ops if tag=='equal')
    print(f"aligned: {al}/{tn}")
    h=0
    for tag,i1,i2,j1,j2 in ops:
        if tag=='equal': continue
        h+=1
        if h>NH: print('  ... more hunks'); break
        print(f"  @@ rom {vram+i1*4:08X}..{vram+i2*4:08X} ({i2-i1})  built +{j1*4:X} ({j2-j1})")
        for i in range(i1,min(i2,i1+(400 if VERB else 14))):
            print(f"    - {vram+i*4:08X} {dis(rw[i],vram+i*4)}{note(R[i][0])}")
        for j in range(j1,min(j2,j1+(400 if VERB else 14))):
            print(f"    + {'':8s} {dis(bword(j),vram+j*4)}{note(B[j][0])}")
