"""secdiag.py <lo> <hi> [-v] -- align a section and CATEGORISE every row.

Tells you what is actually wrong in a section instead of dumping it:
  EXACT   byte-identical
  REG     right instruction, wrong register(s)      -> allocation
  POOL    right instruction, differs only in the rodata %lo -> harness artifact
  BRANCH  right branch, different displacement      -> self-fixes once lengths do
  REAL    different opcode or immediate             -> a genuine bug
  ADDED   we emit it, ROM does not
  REMOVED ROM has it, we do not
"""
import os,re,difflib,sys
import rabbitizer
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import schema

LO,HI=int(sys.argv[1],16),int(sys.argv[2],16)
VERB='-v' in sys.argv
BR={2,3,4,5,6,7}                      # j/jal/beq/bne/blez/bgtz
def isbr(w):
    op=w>>26
    return op in BR or op==1 or (op==17 and ((w>>21)&31)==8)
def regs(w):
    op=w>>26
    if op==0: return (w>>21)&31,(w>>16)&31,(w>>11)&31
    if op==17:                       # COP1: ft[20:16] fs[15:11] fd[10:6]
        return (w>>16)&31,(w>>11)&31,(w>>6)&31
    if op in (49,53,57,61):          # lwc1/ldc1/swc1/sdc1: base[25:21] ft[20:16]
        return (w>>21)&31,(w>>16)&31,None
    return (w>>21)&31,(w>>16)&31,None
def ispool(a,b):
    # same op, same rs/rt, immediate points into rodata in both
    if (a>>26)!=(b>>26): return False
    if (a>>16)!=(b>>16): return False
    return (a&0xFFFF)!=(b&0xFFFF)

pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[schema.key(w) for _,w in rom]; B=[schema.key(w) for w in mine]

cat={k:0 for k in ('EXACT','REG','POOL','BRANCH','REAL','ADDED','REMOVED')}
rows=[]
for tag,i1,i2,j1,j2 in difflib.SequenceMatcher(None,A,B,autojunk=False).get_opcodes():
    anchor = rom[i1][0] if i1<len(rom) else rom[-1][0]
    inwin = (LO<=anchor<HI) if tag=='insert' else \
            any(LO<=rom[i][0]<HI for i in range(i1,min(i2,len(rom))))
    if not inwin: continue
    for k in range(max(i2-i1,j2-j1)):
        r=rom[i1+k] if i1+k<i2 else None
        m=mine[j1+k] if j1+k<j2 else None
        if r and not (LO<=r[0]<HI): continue
        a=r[0] if r else 0
        if r is None:   c='ADDED'
        elif m is None: c='REMOVED'
        elif r[1]==m:   c='EXACT'
        elif isbr(r[1]) and (r[1]>>26)==(m>>26): c='BRANCH'
        elif ispool(r[1],m) and (r[1]>>26) in (49,53,57,61,15,9,32,33,35,36,37): c='POOL'
        elif schema.key(r[1])==schema.key(m) and regs(r[1])!=regs(m): c='REG'
        else: c='REAL'
        cat[c]+=1
        rows.append((a,c,r[1] if r else None,m))

tot=sum(cat.values())
print(f"{LO:08X}..{HI:08X}   ROM {sum(1 for _,c,r,_ in rows if r is not None)} rows, "
      f"ours {sum(1 for _,c,_,m in rows if m is not None)}\n")
for k in ('EXACT','REG','POOL','BRANCH','REAL','ADDED','REMOVED'):
    bar='#'*int(40*cat[k]/max(tot,1))
    print(f"  {k:<8} {cat[k]:>4}  {100*cat[k]/max(tot,1):5.1f}%  {bar}")
print(f"\n  actionable = REAL {cat['REAL']} + ADDED {cat['ADDED']} + REMOVED {cat['REMOVED']}"
      f" = {cat['REAL']+cat['ADDED']+cat['REMOVED']}")
if VERB:
    print()
    for a,c,r,m in rows:
        if c in ('EXACT','POOL','BRANCH'): continue
        L=f"{r:08X} {rabbitizer.Instruction(r,vram=a)}" if r is not None else " "*44
        R=f"{m:08X} {rabbitizer.Instruction(m,vram=a)}" if m is not None else ""
        print(f"  {c:<8} {a:08X}  {L:<46s} {R}")
