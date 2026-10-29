"""Per-section body length: machine words with frame traffic and the return
excluded on both sides, so a probe's own prologue/epilogue does not count.
A real case body ends `j func_80171480; nop`; a probe returns instead, so the
probe is 2 words short PER EXIT POINT. Only one is added back below, so a
section with N early returns reads about 2*(N-1) short and that is expected --
check it with secdiff before treating it as a defect. sec07 reads -10 with
three exits and is structurally correct (schema 42/50)."""
import re,os,subprocess,sys
TD=os.environ['TD']
SEC=eval(open(os.path.join(os.path.dirname(__file__),'targets.txt')).read())
out=subprocess.run(['mips-unknown-linux-gnu-nm','-S',f'{TD}/y.o'],
                   capture_output=True,text=True).stdout
sym={}
for l in out.splitlines():
    p=l.split()
    if len(p)==4 and p[2] in 'tT': sym[p[3]]=(int(p[0],16),int(p[1],16))
blob=open(f'{TD}/y.bin','rb').read()
def is_frame(w):
    op,rs,rt=w>>26,(w>>21)&31,(w>>16)&31
    if op in (8,9) and rs==29 and rt==29: return True
    if op in (32,33,35,36,37,40,41,43,49,53,55,57,61,63) and rs==29 and not (8<=rt<=15): return True
    return False
print(f"{'section':9s}{'target':>7s}{'body':>6s}{'delta':>7s}")
tot=(0,0); ok=0
for k in sorted(SEC):
    if k not in sym: print(f"{k:9s}{SEC[k]:7d}{'--':>6s}"); continue
    a,n=sym[k]
    ws=[int.from_bytes(blob[a+4*i:a+4*i+4],'big') for i in range(n//4)]
    body=[w for w in ws if not is_frame(w) and w!=0x03E00008]
    while body and body[-1]==0: body.pop()
    L=len(body)+2
    d=L-SEC[k]; ok+= abs(d)<=2
    print(f"{k:9s}{SEC[k]:7d}{L:6d}{d:+7d}"+("  <=" if abs(d)<=2 else ""))
    tot=(tot[0]+SEC[k],tot[1]+L)
print(f"\n{ok}/{len(SEC)} within +/-2    total target {tot[0]}, built {tot[1]}")
