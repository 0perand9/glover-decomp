"""compress.py listing.txt out.txt -- fold an -O0 listing from dis.sh: %hi/%lo pairs into one line
with the symbol in brackets, the D_801FAA90[D_80202218] index expansion into PADIDX, nops away."""
import re,sys
L=[l.rstrip('\n') for l in open(sys.argv[1])]
out=[]
i=0
def ins(l):
    m=re.match(r'([0-9A-F]{4})  (\S+)(?: (.*))?$',l)
    return m.groups() if m else None
PAD=['lbu $v0, %lo(D_80202218)($v0)','addu $a0, $v0, $zero','sll $v1, $a0, 1','addu $v1, $v1, $v0','sll $a0, $v1, 3','addu $a0, $a0, $v0','sll $v0, $a0, 4']
while i<len(L):
    l=L[i]; t=ins(l)
    if not t: out.append(l); i+=1; continue
    a,mn,ops=t; ops=ops or ''
    # pad index
    if mn=='lui' and ops=='$v0, %hi(D_80202218)' and i+7<len(L):
        seq=[ (ins(L[i+k]) or ('','',''))[1:] for k in range(1,8)]
        if [' '.join(y or '' for y in x) for x in seq]==PAD:
            out.append(f'{a}  PADIDX -> $v0'); i+=8; continue
    if mn=='lui':
        m=re.match(r'(\$\w+), %hi\((.*)\)$',ops)
        if m and i+1<len(L):
            r,sym=m.groups(); t2=ins(L[i+1])
            if t2:
                a2,mn2,ops2=t2
                lo=f'%lo({sym})({r})'
                if ops2 and lo in ops2:
                    out.append(f'{a}  {mn2} {ops2.replace(lo,"["+sym+"]")}'); i+=2; continue
                if mn2=='addiu' and ops2==f'{r}, {r}, %lo({sym})':
                    out.append(f'{a}  la {r}, {sym}'); i+=2; continue
                if mn2=='addu' and ops2==f'{r}, {r}, $v0' and r=='$at' and i+2<len(L):
                    t3=ins(L[i+2])
                    if t3 and f'%lo({sym})($at)' in t3[2]:
                        out.append(f'{a}  {t3[1]} {t3[2].replace("%lo("+sym+")($at)","["+sym+"+$v0]")}'); i+=3; continue
                # double load: lwc1 fN, lo(sym)(at) ; lwc1 fM, lo(sym2)(at)
    if mn=='nop': i+=1; continue
    out.append(f'{a}  {mn} {ops}'); i+=1
open(sys.argv[2],'w').write('\n'.join(out)+'\n')
