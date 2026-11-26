"""Per-case constant audit: every f64 and f32 literal the ROM materialises in a
case's address range, against the numeric literals the draft writes there.

The drafts were written with placeholder values (0.75 appears 40 times; the
f64 0.75 occurs ONCE in the whole rodata run), so this is how you find them.
"""
import os, re, sys, glob, struct, collections
ASM='asm/nonmatchings/code_80165340/func_8016A058.s'
M='/tmp/claude-1000/-home-red-test-aidecomp/8b19d9b4-7629-4f28-baf8-8d09eb1f64e8/scratchpad/mon/'
rodata={}
for f in glob.glob('asm/data/*.rodata.s')+glob.glob('asm/nonmatchings/code_80165340/*.s'):
    for line in open(f):
        m=re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8,16}) \*/', line)
        if m:
            a=int(m.group(1),16); h=m.group(2)
            for i in range(0,len(h),8): rodata[a+i//2]=int(h[i:i+8],16)
RANGES={}
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ranges.txt')):
    p=line.split()
    if len(p)==4 and p[0]!='case(s)':
        try: RANGES[p[0]]=(int(p[1],16),int(p[2],16))
        except ValueError: pass
ADDR=re.compile(r'%lo\((D_[0-9A-F]{8})(?: \+ (0x[0-9A-F]+))?\)')
LW  =re.compile(r'lwc1\s+\$f(\d+), ')
pat =re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) [0-9A-F]{8} \*/\s+(.*)')
per=collections.defaultdict(list)
prev=None
for line in open(ASM):
    mw=pat.search(line)
    if not mw: prev=None; continue
    at=int(mw.group(1),16); txt=mw.group(2)
    ml,ma=LW.search(txt),ADDR.search(txt)
    if not (ml and ma): prev=None; continue
    reg=int(ml.group(1)); addr=int(ma.group(1)[2:],16)+(int(ma.group(2),16) if ma.group(2) else 0)
    if prev and abs(prev[1]-addr)==4 and abs(prev[0]-reg)==1:
        lo=min(prev[1],addr); hi=rodata.get(lo); lw2=rodata.get(lo+4)
        if hi is not None and lw2 is not None:
            v=struct.unpack('>d',struct.pack('>II',hi,lw2))[0]
            for k,(a0,a1) in RANGES.items():
                if a0<=at<a1: per[k].append(('f64',v))
        prev=None; continue
    w=rodata.get(addr)
    if w is not None:
        v=struct.unpack('>f',struct.pack('>I',w))[0]
        for k,(a0,a1) in RANGES.items():
            if a0<=at<a1: per[k].append(('f32',v))
    prev=(reg,addr)
src=open(M+'sections.c').read()
want=[k for k in RANGES if not sys.argv[1:] or k in sys.argv[1:]]
for k in want:
    sec="sec%02d" % int(k.split(",")[0])
    m=re.search(rf'void {sec}\(void\) \{{\n(.*?)\n\}}\n', src, re.S)
    lits=sorted(set(re.findall(r'(?<![\w.])(\d+\.\d+)(?![\w.])', m.group(1)))) if m else []
    f64s=collections.Counter(v for t,v in per[k] if t=='f64')
    print(f"--- case {k} ---")
    print(f"  ROM f64: {', '.join(f'{v!r}x{c}' for v,c in sorted(f64s.items())) or '(none)'}")
    print(f"  draft literals: {', '.join(lits) or '(none)'}")
