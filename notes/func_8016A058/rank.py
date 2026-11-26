"""rank.py -- ONE build, every section categorised and ranked by fixable rows."""
import os,re,difflib,sys,collections
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import schema
# probe.py executes on import, so lift its RANGE table out of the source text
_src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'probe.py')).read()
RANGE={m[0]:(m[1],m[2]) for m in
       re.findall(r"'(sec\d+)':\s*\('([0-9A-F]+)','([0-9A-F]+)'\)", _src)}
assert RANGE, 'could not parse RANGE from probe.py'

BR={2,3,4,5,6,7}; POOLOP={49,53,57,61,15,9,32,33,35,36,37}
def isbr(w):
    op=w>>26
    return op in BR or op==1 or (op==17 and ((w>>21)&31)==8)
def ispool(a,b):
    return (a>>16)==(b>>16) and (a&0xFFFF)!=(b&0xFFFF) and (a>>26) in POOLOP
def regs(w):
    op=w>>26
    if op==0: return (w>>21)&31,(w>>16)&31,(w>>11)&31
    if op==17: return (w>>16)&31,(w>>11)&31,(w>>6)&31
    return (w>>21)&31,(w>>16)&31,None

R=[(n,int(lo,16),int(hi,16)) for n,(lo,hi) in RANGE.items()]
R.append(('head',0x8016A058,0x8016A874)); R.append(('tail',0x80171480,0x80171924))
R.sort(key=lambda x:x[1])
def owner(a):
    for n,lo,hi in R:
        if lo<=a<hi: return n
    return '?'

pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[schema.key(w) for _,w in rom]; B=[schema.key(w) for w in mine]

per=collections.defaultdict(collections.Counter)
for tag,i1,i2,j1,j2 in difflib.SequenceMatcher(None,A,B,autojunk=False).get_opcodes():
    n=max(i2-i1,j2-j1)
    for k in range(n):
        r=rom[i1+k] if i1+k<i2 else None
        m=mine[j1+k] if j1+k<j2 else None
        a=r[0] if r else (rom[min(i1,len(rom)-1)][0])
        if r is None:   c='ADD'
        elif m is None: c='REM'
        elif r[1]==m:   c='EXACT'
        elif isbr(r[1]) and (r[1]>>26)==(m>>26): c='BRANCH'
        elif ispool(r[1],m): c='POOL'
        elif schema.key(r[1])==schema.key(m) and regs(r[1])!=regs(m): c='REG'
        else: c='REAL'
        per[owner(a)][c]+=1

out=[]
for n,lo,hi in R:
    c=per[n]; act=c['REAL']+c['ADD']+c['REM']; tot=sum(c.values()) or 1
    out.append((act,n,c,tot))
out.sort(reverse=True)
print(f"{'section':8s} {'rom':>5s} {'exact':>6s}  {'REAL':>4s} {'ADD':>4s} {'REM':>4s}   fixable")
print('-'*58)
for act,n,c,tot in out:
    bar='#'*min(30,act//3)
    print(f"{n:8s} {tot:5d} {c['EXACT']:6d}  {c['REAL']:4d} {c['ADD']:4d} {c['REM']:4d}   {act:4d} {bar}")
z=[n for act,n,_,_ in out if act==0]
print(f"\n{len(z)} sections with nothing fixable left: {' '.join(sorted(z))}")
print(f"total fixable: {sum(a for a,_,_,_ in out)}")
