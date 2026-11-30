import bisect,re
def load(xref,ranges):
    R=[l.split('\t') for l in open(ranges)]
    lo=[int(r[0],16) for r in R]; hi=[int(r[1],16) for r in R]
    rows=[]
    for l in open(xref):
        f=l.rstrip('\n').split('\t')
        site=int(f[0],16)
        if f[1].startswith('asm/'): k='blob'
        else:
            i=bisect.bisect_right(lo,site)-1
            k='asm' if i>=0 and site<hi[i] and f[2]=='.text' else 'C'
        f.append(k); rows.append(f)
    return rows
