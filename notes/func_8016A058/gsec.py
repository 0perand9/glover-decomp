import re,sys
lines=open('notes/func_8016A058/ghidra.c').read().splitlines()
marks=[(int(m.group(1),0),i) for i,l in enumerate(lines)
       for m in [re.match(r'\s*case (0x[0-9a-f]+|\d+):\s*$',l)] if m]
want=int(sys.argv[1])
for k,(c,i) in enumerate(marks):
    if c!=want: continue
    j=marks[k+1][1] if k+1<len(marks) else len(lines)
    print('\n'.join(lines[i:j])); break
