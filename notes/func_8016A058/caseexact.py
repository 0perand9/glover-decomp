"""Word-by-word ROM vs built for ONE case, using secdiff's alignment so the
comparison survives an inserted or missing instruction. Marks each aligned pair
exact / differs, so register and immediate errors are readable directly."""
import os, re, sys, difflib
import rabbitizer
LO, HI = int(sys.argv[1],16), int(sys.argv[2],16)
SP,GP,AT=29,28,1
MEM={32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63}; IMMOP={8,9,10,11,12,13,14}
def is_frame(w):
    op,rs,rt=w>>26,(w>>21)&31,(w>>16)&31
    if op in (8,9) and rs==SP and rt==SP: return True
    if op in MEM and rs==SP and not (8<=rt<=15): return True
    return False
def key(w):
    op,rs,rt,imm=w>>26,(w>>21)&31,(w>>16)&31,w&0xFFFF
    if op==0: return (0,w&0x3F)
    if op==1: return (1,rt)
    if op in (2,3): return (op,)
    if op==15: return (15,)
    if op in (4,5,6,7): return (op,)
    if op==17: return (17,rs,0 if rs==8 else w&0x3F)
    if op in MEM: return (op,) if rs in (SP,GP,AT) else (op,imm)
    if op in IMMOP: return (op,) if rs in (SP,GP,AT) else (op,imm)
    return (op,imm)
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
romf=[(a,w) for a,w in rom if not is_frame(w) and w!=0x03E00008]
minef=[w for w in mine if not is_frame(w) and w!=0x03E00008]
A=[key(w) for _,w in romf]; B=[key(w) for w in minef]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
pair={}
for i,j,n in sm.get_matching_blocks():
    for k in range(n): pair[i+k]=j+k
ok=bad=0
for i,(a,w) in enumerate(romf):
    if not (LO<=a<HI): continue
    j=pair.get(i)
    if j is None:
        print(f"  --  {a:08X} ROM {w:08X} {rabbitizer.Instruction(w,vram=a)}   <MISSING>")
        bad+=1; continue
    if w==minef[j]: ok+=1; continue
    bad+=1
    print(f"  !=  {a:08X} ROM {w:08X} {str(rabbitizer.Instruction(w,vram=a)):34s} MINE {minef[j]:08X} {rabbitizer.Instruction(minef[j],vram=a)}")
print(f"\n{ok} exact, {bad} differ")
