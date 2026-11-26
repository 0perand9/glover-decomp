"""Longest runs of exactly-matching words, and where they sit. A function that
is 'nearly there' shows long exact runs broken by a few bad words; one whose
allocator disagrees shows only short accidental runs."""
import os, re
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
n=min(len(rom),len(mine))
runs=[]; s=None
for i in range(n):
    if rom[i][1]==mine[i]:
        if s is None: s=i
    else:
        if s is not None: runs.append((i-s, rom[s][0])); s=None
if s is not None: runs.append((n-s, rom[s][0]))
runs.sort(reverse=True)
print("longest exact runs (words @ vram):")
for ln,a in runs[:10]: print(f"   {ln:4d} @ {a:08X}")
print(f"\n{len(runs)} runs total; median length {sorted(r[0] for r in runs)[len(runs)//2]}")
