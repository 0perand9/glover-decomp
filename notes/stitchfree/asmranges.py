"""asmranges.py -> writes ranges.tsv: lo hi path, for every pragma'd .s of every src .c (text only)."""
import re,glob,sys
out=[]
for c in glob.glob('src/**/*.c',recursive=True):
    for m in re.finditer(r'^#pragma GLOBAL_ASM\("([^"]+)"\)',open(c,errors='replace').read(),re.M):
        p=m.group(1)
        try: t=open(p).read()
        except OSError: continue
        if '.section .text' not in t and 'glabel' not in t: continue
        addrs=[int(x,16) for x in re.findall(r'/\* [0-9A-F]+ (80[0-9A-F]{6}) [0-9A-F]{8} \*/',t.split('.section .text')[-1] if '.section .text' in t else t)]
        if addrs: out.append((min(addrs),max(addrs)+4,p))
out.sort()
open(sys.argv[1],'w').write(''.join('%08X\t%08X\t%s\n'%r for r in out))
print(len(out),'assembly ranges,',sum(b-a for a,b,_ in out),'bytes')
