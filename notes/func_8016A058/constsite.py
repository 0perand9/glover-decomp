"""Every f64/f32 constant load in a case range, with its ROM address and the
next few instructions, so a draft literal can be tied to a specific site."""
import re,sys,glob,struct
LO,HI=int(sys.argv[1],16),int(sys.argv[2],16)
rod={}
for f in glob.glob('asm/data/*.rodata.s')+glob.glob('asm/nonmatchings/code_80165340/*.s'):
    for line in open(f):
        m=re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8,16}) \*/',line)
        if m:
            a=int(m.group(1),16); h=m.group(2)
            for i in range(0,len(h),8): rod[a+i//2]=int(h[i:i+8],16)
ADDR=re.compile(r'%lo\((D_[0-9A-F]{8})(?: \+ (0x[0-9A-F]+))?\)')
LW=re.compile(r'lwc1\s+\$f(\d+), ')
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) [0-9A-F]{8} \*/\s+(.*)')
lines=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: lines.append((int(m.group(1),16), m.group(2).rstrip()))
prev=None
for i,(at,txt) in enumerate(lines):
    if not (LO<=at<HI): prev=None; continue
    ml,ma=LW.search(txt),ADDR.search(txt)
    if not (ml and ma): prev=None; continue
    reg=int(ml.group(1)); ad=int(ma.group(1)[2:],16)+(int(ma.group(2),16) if ma.group(2) else 0)
    if prev and abs(prev[1]-ad)==4 and abs(prev[0]-reg)==1:
        lo=min(prev[1],ad); hi=rod.get(lo); lw=rod.get(lo+4)
        if hi is not None and lw is not None:
            v=struct.unpack('>d',struct.pack('>II',hi,lw))[0]
            print(f"  f64 {v!r:<16s} @ {at:08X}")
            for j in range(i+1,min(i+5,len(lines))): print(f"        {lines[j][0]:08X} {lines[j][1]}")
        prev=None; continue
    w=rod.get(ad)
    if w is not None:
        v=struct.unpack('>f',struct.pack('>I',w))[0]
        print(f"  f32 {v!r:<16s} @ {at:08X}  ({ma.group(1)})")
    prev=(reg,ad)
