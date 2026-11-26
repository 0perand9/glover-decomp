import re,sys
lo,hi=int(sys.argv[1],16),int(sys.argv[2],16)
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
pend=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    l=l.rstrip('\n'); m=pat.search(l)
    if m:
        a=int(m.group(1),16)
        if lo<=a<hi:
            for p in pend: print(p)
            pend=[]
            print(re.sub(r'^ *\/\* [0-9A-F]+ ','',l).replace(' */',' |'))
        else:
            pend=[]
    elif l.strip() and not l.startswith('nonmatching'):
        pend=[l]
