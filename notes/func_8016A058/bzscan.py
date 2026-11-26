"""bzscan.py -- every call of func_8013FBC0 (zero n bytes) in the ROM's .text,
with the address and the byte count where both are formed in sight of the
call.  A whole object cleared in one call gives its base and its size:

    80175BC8  bzero(8028FBD8, 0x5ac)  -> end 80290184

Linear scan, same caveats as addrscan.py; `?` means the argument was not a
constant formed nearby (a parameter, a loop pointer)."""
import os, struct
rom=open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baserom.z64'),'rb').read()
BASE=0x800FF000; TLO,THI=0x8010C920,0x801D4200
n=(THI-TLO)//4
ws=struct.unpack('>%dI'%n, rom[TLO-BASE:THI-BASE])
def s16(x): return x-0x10000 if x&0x8000 else x
st={}; lit={}
out=[]
i=0
def step(w,pc):
    op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31; rd=(w>>11)&31; imm=w&0xFFFF; fn=w&0x3F
    if op==15: st[rt]=('hi',(imm<<16)&0xFFFFFFFF); lit.pop(rt,None)
    elif op==9:
        if rs==0: lit[rt]=s16(imm); st.pop(rt,None)
        elif rs in st: st[rt]=('la',(st[rs][1]+s16(imm))&0xFFFFFFFF); lit.pop(rt,None)
        else: st.pop(rt,None); lit.pop(rt,None)
    elif op==13:
        if rs==0: lit[rt]=imm; st.pop(rt,None)
        elif rs in st and st[rs][0]=='hi': st[rt]=('la',st[rs][1]|imm)
        else: st.pop(rt,None); lit.pop(rt,None)
    elif op==0 and fn in (0x21,0x25) and rt==0 and rd:
        if rs in st: st[rd]=st[rs]
        else: st.pop(rd,None)
        if rs in lit: lit[rd]=lit[rs]
        else: lit.pop(rd,None)
    elif op==0 and rd and fn not in (8,9): st.pop(rd,None); lit.pop(rd,None)
    elif op in (32,33,35,36,37,8,10,11,12,14): st.pop(rt,None); lit.pop(rt,None)
for i,w in enumerate(ws):
    pc=TLO+4*i
    if w==0x0C04FEF0:   # jal 0x8013fbc0
        # apply delay slot first
        save=(dict(st),dict(lit))
        step(ws[i+1],pc+4)
        a0=st.get(4); a1=lit.get(5)
        out.append((pc,a0,a1))
        st.clear(); lit.clear()
        continue
    if (w>>26)==3 or ((w>>26)==0 and (w&0x3F) in (8,9)):
        step(ws[i+1],pc+4) if False else None
        # clear caller-saved after delay slot: approximate by clearing now except s-regs
        keep={r:v for r,v in st.items() if 16<=r<=23}; keepl={r:v for r,v in lit.items() if 16<=r<=23}
        st.clear(); st.update(keep); lit.clear(); lit.update(keepl)
        continue
    step(w,pc)
for pc,a0,a1 in out:
    print('%08X  bzero(%s, %s)%s'%(pc, ('%08X'%a0[1] if a0 and a0[0]=='la' else '?'), ('%#x'%a1 if a1 is not None else '?'), ('  -> end %08X'%(a0[1]+a1) if a0 and a0[0]=='la' and a1 is not None else '')))
