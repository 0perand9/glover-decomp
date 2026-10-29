"""Replace a whole secNN body in sections.c. Safer than string-patching:
anchors on the function header, which always exists, instead of on interior
text that earlier edits may already have rewritten."""
import os, sys,re
d=os.path.dirname(os.path.abspath(__file__))+'/'  # was a session scratchpad; repo copy is canonical now
name=sys.argv[1]; new=sys.stdin.read()
c=open(d+'sections.c').read()
m=re.search(rf'^(/\*(?:[^*]|\*(?!/))*\*/\n)?void {name}\(void\) \{{', c, re.M)
if not m:
    c+=new; print(f"{name}: appended")
else:
    j=c.index('\n}\n', m.start())+3
    c=c[:m.start()]+new+c[j:]; print(f"{name}: replaced")
open(d+'sections.c','w').write(c)
