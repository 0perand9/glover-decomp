"""gaps.py [minlen] -- every insert/delete cluster, address-ordered worklist."""
import os,re,difflib,sys
import rabbitizer
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import schema
MIN=int(sys.argv[1]) if len(sys.argv)>1 else 2
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[schema.key(w) for _,w in rom]; B=[schema.key(w) for w in mine]
out=[]
for tag,i1,i2,j1,j2 in difflib.SequenceMatcher(None,A,B,autojunk=False).get_opcodes():
    if tag=='equal': continue
    a=rom[i1][0] if i1<len(rom) else rom[-1][0]
    d=(i2-i1)-(j2-j1)
    if tag=='replace' and d==0: continue          # pure reorder/regs, not a gap
    if abs(d)<MIN: continue
    out.append((a,('DEL' if d>0 else 'INS'),abs(d),i2-i1,j2-j1))
for a,t,n,nr,nm in out:
    print(f"{a:08X}  {t} {n:>3}   (ROM {nr} rows, ours {nm})")
print(f"\n{len(out)} clusters of >= {MIN}; "
      f"{sum(n for _,t,n,_,_ in out if t=='DEL')} missing, "
      f"{sum(n for _,t,n,_,_ in out if t=='INS')} extra")
