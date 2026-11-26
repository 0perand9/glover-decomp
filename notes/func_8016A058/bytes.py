import os, re, sys
import rabbitizer
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
n=min(len(rom),len(mine))
eq=sum(1 for i in range(n) if rom[i][1]==mine[i])
print(f"BYTE-EXACT {eq}/{len(rom)} words ({eq/len(rom)*100:.1f}%)  built {len(mine)}")
first=None
for i in range(n):
    if rom[i][1]!=mine[i]: first=i; break
if first is not None:
    print(f"\nfirst divergence at word {first}, vram {rom[first][0]:08X}:")
    for i in range(max(0,first-3), min(n, first+6)):
        f='*' if rom[i][1]!=mine[i] else ' '
        print(f" {f} {rom[i][0]:08X}  ROM {rom[i][1]:08X} {str(rabbitizer.Instruction(rom[i][1],vram=rom[i][0])):32s} MINE {mine[i]:08X} {rabbitizer.Instruction(mine[i],vram=rom[i][0])}")
