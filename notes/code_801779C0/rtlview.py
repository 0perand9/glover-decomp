#!/usr/bin/env python3
"""Compact one-line-per-insn view of a cc1 -da dump for one function.
usage: rtlview.py <dump> <func> [from_uid to_uid]"""
import sys,re
txt=open(sys.argv[1]).read()
fn=sys.argv[2]
i=txt.index(';; Function '+fn)
j=txt.find(';; Function ',i+10)
body=txt[i:j if j>0 else len(txt)]
# split into top-level s-expressions
out=[];depth=0;cur=[]
for ch in body:
    if ch=='(':
        depth+=1
    if depth>0: cur.append(ch)
    if ch==')':
        depth-=1
        if depth==0:
            out.append(''.join(cur));cur=[]
lo=int(sys.argv[3]) if len(sys.argv)>3 else None
hi=int(sys.argv[4]) if len(sys.argv)>4 else None
on = lo is None
for e in out:
    m=re.match(r'\((insn|jump_insn|call_insn|code_label|note|barrier)(/\w)* (\d+)',e)
    if not m: continue
    uid=int(m.group(3))
    if lo is not None and uid==lo: on=True
    if on:
        s=re.sub(r'\s+',' ',e)
        # drop prev/next uid
        s=re.sub(r'^\((\w+(?:/\w)*) (\d+) \d+ \d+ ',r'(\1 \2 ',s)
        s=re.sub(r' \(nil\)','',s)
        s=s.replace('(const_int ','(c ').replace('symbol_ref:SI','sym')
        print(s[:230])
    if hi is not None and uid==hi: on=False
