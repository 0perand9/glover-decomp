"""webs.py -- greedy variable-web splitter for sections.c (measured, not guessed).

usage: python webs.py '[["v","vb","    f32    v;",[[1733,1743]]], ...]'
  each trial = [old name, new name, the decl line to clone (first match),
                [[lo,hi],...] 1-based INCLUSIVE line ranges to rename in]
For each trial in order: rename `old` -> `new` (word boundary) inside the
ranges, add a clone of the decl line right after the anchor, ./w score; KEEP
if exact rises, else restore.  Ranges are given against the file as it is
when you start: after every KEEP one decl line was inserted ABOVE all
ranges (the anchor must be above them), so later ranges are shifted +1
automatically.  A compile failure scores -1 and is reverted.

WHY: one local name = one pseudo for the whole function (wire.py dedupes
locals by name, gcc-2.7 has no live-range splitting); a scratch value whose
range crosses a call anywhere lands in a callee-saved reg everywhere.  See
the ONE NAME = ONE PSEUDO note atop sections.c (+156 exact on 2026-10-30).
CAUTION: only split real webs -- a value assigned in both arms of an if and
read after the merge must keep ONE name; check each range by eye first.
"""
import re,subprocess,sys,json
D='notes/func_8016A058/sections.c'
def score():
    out=subprocess.run('./w score',shell=True,capture_output=True,text=True).stdout
    m=re.search(r'(\d+) exact',out)
    return int(m.group(1)) if m else -1
trials=json.loads(sys.argv[1])
base=score(); print('base',base,flush=True); off=0
for name,new,declanchor,ranges in trials:
    src=open(D).read(); L=src.split('\n')
    for lo,hi in ranges:
        for k in range(lo-1+off,hi+off):
            L[k]=re.sub(r'\b%s\b'%name,new,L[k])
    s2='\n'.join(L)
    assert declanchor in s2, declanchor
    s2=s2.replace(declanchor, declanchor+'\n'+declanchor.replace(name,new),1)
    open(D,'w').write(s2)
    sc=score()
    if sc>base: print('KEEP',new,base,'->',sc,flush=True); base=sc; off+=1
    else: print('drop',new,sc,flush=True); open(D,'w').write(src)
print('final',base)
