#!/bin/sh
# todo.sh [n] -- the first n missing/extra rows straight out of the viewer's
# own output, in address order. Same classification the page shows.
N=$(cd "$(dirname "$0")" && pwd)
python3 - "$N/asmdiff.html" "${1:-12}" <<'PY'
import re,sys
h=open(sys.argv[1]).read(); n=int(sys.argv[2])
sec=None; out=[]
for m in re.finditer(r'<tr class=(sec|"(miss|extra)")[^>]*>(.*?)</tr>', h, re.S):
    if m.group(1)=='sec':
        sec=re.sub('<[^>]*>','',m.group(3)).split('·')[0].strip(); continue
    cells=[re.sub('<[^>]*>','',c).strip() for c in re.findall(r'<td[^>]*>(.*?)</td>', m.group(3), re.S)]
    kind=m.group(2)
    out.append((cells[0].lstrip('-+~ '), kind, cells[2] or cells[4], sec))
    if len(out)>=n: break
for a,k,d,s in out:
    print(f"  {'MISSING' if k=='miss' else 'EXTRA  '}  {a}  {s:12s} {d}")
PY
