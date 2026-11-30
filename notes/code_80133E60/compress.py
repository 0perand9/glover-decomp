"""compress2.py listing.txt out.txt -- fold an -O0 listing from dis.sh:
 * %hi/%lo pairs into one line with the symbol in brackets;
 * the x*0x190 expansion (addu/sll 1/addu/sll 3/addu/sll 4) into `R *= 0x190`,
   x*6 (sll 1/addu/sll 1) into `R *= 6`, x*0x1C into `R *= 0x1C`, x*4/x*2 (addu/sll) into `R <<= n`;
 * lui at / addu at,at,R / op lo(sym)(at) into `op [sym+R]`;  nops away."""
import re,sys
L=[l.rstrip('\n') for l in open(sys.argv[1])]
def ins(l):
    m=re.match(r'([0-9A-F]{4})  (\S+)(?: (.*))?$',l)
    return (m.group(1),m.group(2),m.group(3) or '') if m else None
# pass 0: drop nops
L=[l for l in L if not (ins(l) and ins(l)[1]=='nop')]
out=[]; i=0
def seq(i,n):
    r=[]
    for k in range(n):
        if i+k>=len(L): return None
        t=ins(L[i+k])
        if not t: return None
        r.append(t)
    return r
while i<len(L):
    t=ins(L[i])
    if not t: out.append(L[i]); i+=1; continue
    a,mn,ops=t
    # x*0x190
    q=seq(i,6)
    if q:
        m=re.match(r'(\$\w+), (\$\w+), \$zero$',q[0][2])
        if q[0][1]=='addu' and m:
            A,R=m.groups()
            m2=re.match(r'(\$\w+), '+re.escape(A)+', 1$',q[1][2])
            if q[1][1]=='sll' and m2:
                B=m2.group(1)
                if (q[2][1],q[2][2])==('addu',f'{B}, {B}, {R}') and (q[3][1],q[3][2])==('sll',f'{A}, {B}, 3') and (q[4][1],q[4][2])==('addu',f'{A}, {A}, {R}') and (q[5][1],q[5][2])==('sll',f'{R}, {A}, 4'):
                    out.append(f'{a}  {R} *= 0x190'); i+=6; continue
                if (q[2][1],q[2][2])==('addu',f'{B}, {B}, {R}') and (q[3][1],q[3][2])==('sll',f'{R}, {B}, 1'):
                    out.append(f'{a}  {R} *= 6'); i+=4; continue
            m2=re.match(r'(\$\w+), '+re.escape(A)+', 3$',q[1][2])
            if q[1][1]=='sll' and m2:
                B=m2.group(1)
                if (q[2][1],q[2][2])==('subu',f'{B}, {B}, {R}') and (q[3][1],q[3][2])==('sll',f'{R}, {B}, 2'):
                    out.append(f'{a}  {R} *= 0x1C'); i+=4; continue
            m2=re.match(r'(\$\w+), '+re.escape(A)+r', (\d)$',q[1][2])
            if q[1][1]=='sll' and m2 and m2.group(1)==R:
                out.append(f'{a}  {R} <<= {m2.group(2)}'); i+=2; continue
    if mn=='lui':
        m=re.match(r'(\$\w+), %hi\((.*)\)$',ops)
        if m and i+1<len(L):
            r,sym=m.groups(); t2=ins(L[i+1])
            if t2:
                a2,mn2,ops2=t2
                lo=f'%lo({sym})({r})'
                if lo in ops2:
                    out.append(f'{a}  {mn2} {ops2.replace(lo,"["+sym+"]")}'); i+=2; continue
                if mn2=='addiu' and ops2==f'{r}, {r}, %lo({sym})':
                    out.append(f'{a}  la {r}, {sym}'); i+=2; continue
                m3=re.match(r'\$at, \$at, (\$\w+)$',ops2)
                if mn2=='addu' and m3 and r=='$at' and i+2<len(L):
                    t3=ins(L[i+2])
                    if t3 and f'%lo({sym})($at)' in t3[2]:
                        out.append(f'{a}  {t3[1]} {t3[2].replace("%lo("+sym+")($at)","["+sym+"+"+m3.group(1)+"]")}'); i+=3; continue
    out.append(f'{a}  {mn} {ops}'); i+=1
open(sys.argv[2],'w').write('\n'.join(out)+'\n')
