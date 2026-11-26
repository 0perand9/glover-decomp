"""Emit a self-contained HTML side-by-side of ROM vs built disassembly.

Aligned with the same LCS secdiff uses, so a missing instruction shows up as a
gap instead of desynchronising everything below it. Row classes:
  ok    identical word
  regs  same instruction, different registers/immediate  (the allocation work)
  miss  in the ROM, nothing aligned to it                (missing code)
  extra we emit it, the ROM does not
"""
import os, re, difflib, html, collections
import rabbitizer, time
STAMP=time.strftime("%H:%M:%S")

SP,GP,AT=29,28,1
MEM={32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63}; IMMOP={8,9,10,11,12,13,14}
def key(w):
    op,rs,rt,imm=w>>26,(w>>21)&31,(w>>16)&31,w&0xFFFF
    if op==0: return (0,w&0x3F)
    if op==1: return (1,rt)
    if op in (2,3): return (op,)
    if op==15: return (15,)
    if op in (4,5,6,7): return (op,)
    if op==17: return (17,rs,0 if rs==8 else w&0x3F)
    if op in MEM: return (op,) if rs in (SP,GP,AT) else (op,imm)
    if op in IMMOP: return (op,) if rs in (SP,GP,AT) else (op,imm)
    return (op,imm)

BR={2,3,4,5,6,7}
POOLOP={49,53,57,61,15,9,32,33,35,36,37}
def isbr(w):
    op=w>>26
    return op in BR or op==1 or (op==17 and ((w>>21)&31)==8)
def ispool(a,b):
    """same instruction, same registers, different immediate.  HISTORY: this
    used to mean "the harness placed the pool elsewhere, not a bug".  Since
    2026-10-30 bytes.sh links .rodata AT the ROM pool (0x80107B90) and the C
    emits the whole pool, so these rows are REAL: wrong struct offsets, swapped
    constants, stack-slot order or scheduling.  Audit with ./w pool / ./w spoff."""
    return (a>>16)==(b>>16) and (a&0xFFFF)!=(b&0xFFFF) and (a>>26) in POOLOP
def klass(rw,mw):
    if rw==mw: return 'ok'
    if isbr(rw) and (rw>>26)==(mw>>26): return 'bran'
    if ispool(rw,mw): return 'pool'
    return 'regs'

pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]

RANGES=[]
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ranges.txt')):
    p=line.split()
    if len(p)==4 and p[0]!='case(s)':
        try: RANGES.append((p[0],int(p[1],16),int(p[2],16)))
        except ValueError: pass
RANGES.append(('head',0x8016A058,0x8016A874)); RANGES.append(('tail',0x80171480,0x80171924))
RANGES.sort(key=lambda r:r[1])
def owner(a):
    for n,lo,hi in RANGES:
        if lo<=a<hi: return n
    return '?'

A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
rows=[]   # (cls, vram, romword, mineword)
for tag,i1,i2,j1,j2 in sm.get_opcodes():
    if tag=='equal':
        for k in range(i2-i1):
            a,w=rom[i1+k]; mw=mine[j1+k]
            rows.append((klass(w,mw), a, w, mw))
    elif tag=='delete':
        for k in range(i1,i2): rows.append(('miss', rom[k][0], rom[k][1], None))
    elif tag=='insert':
        a=rom[i1][0] if i1<len(rom) else rom[-1][0]
        for k in range(j1,j2): rows.append(('extra', a, None, mine[k]))
    else:
        n=max(i2-i1,j2-j1)
        for k in range(n):
            rw=rom[i1+k] if i1+k<i2 else None
            mw=mine[j1+k] if j1+k<j2 else None
            if rw and mw is not None:
                rows.append((klass(rw[1],mw), rw[0], rw[1], mw))
            elif rw: rows.append(('miss', rw[0], rw[1], None))
            else:
                a=rom[min(i2,len(rom)-1)][0]
                rows.append(('extra', a, None, mw))

stat=collections.Counter(r[0] for r in rows)
per=collections.defaultdict(collections.Counter)
for cls,a,_,_ in rows: per[owner(a)][cls]+=1

BRANCH_OPS = {1,4,5,6,7}
def target(w, va):
    """absolute target of a branch/jump, or None"""
    op = w >> 26
    if op in (2,3):                                   # j / jal
        return ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
    if op in BRANCH_OPS or (op == 17 and ((w >> 21) & 31) == 8):
        i = w & 0xFFFF
        if i >= 0x8000: i -= 0x10000
        return va + 4 + i * 4
    return None

LO_V, HI_V = 0x8016A058, 0x80171924
def dis_linked(w, va, other=None):
    """disassembly with `. + 4 + (0xN << 2)` replaced by a linked address.
    If `other` is given, also append the delta in instructions."""
    if w is None: return ''
    txt = html.escape(str(rabbitizer.Instruction(w, vram=va)))
    t = target(w, va)
    if t is None: return txt
    txt = re.sub(r'\. \+ 4 \+ \(0x[0-9A-F]+ &lt;&lt; 2\)', '', txt).rstrip()
    txt = re.sub(r'\. \+ 4 \+ \(0x[0-9A-F]+ << 2\)', '', txt).rstrip()
    link = (f'<a href="#a{t:08X}">{t:08X}</a>' if LO_V <= t < HI_V
            else f'{t:08X}')
    out = f'{txt} {link}'
    if other is not None:
        ot = target(other, va)
        if ot is not None and ot != t:
            d = (t - ot) // 4
            out += (f' <span class=delta title="our block is '
                    f'{abs(d)} instruction(s) too '
                    f'{"long" if d>0 else "short"}">{d:+d}</span>')
    return out

def dis(w,a):
    return html.escape(str(rabbitizer.Instruction(w,vram=a))) if w is not None else ''

out=[]
out.append("""<!doctype html><meta charset=utf-8><title>func_8016A058 — ROM vs built</title>
<style>
:root{--bg:#0d1117;--fg:#c9d1d9;--dim:#6e7681;--line:#21262d;
 --ok:#161b22;--okf:#7d8590;
 --regs:#3d2e00;--regsf:#e3b341;
 --miss:#3d1417;--missf:#ff7b72;
 --extra:#0c2d3a;--extraf:#79c0ff;
 --pool:#12161c;--poolf:#565f6b;
 --bran:#1b1330;--branf:#a98bdb;}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);
 font:12px/1.55 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
header{position:sticky;top:0;z-index:5;background:#010409;border-bottom:1px solid var(--line);
 padding:10px 14px;display:flex;gap:14px;align-items:center;flex-wrap:wrap}
h1{font-size:13px;margin:0;font-weight:600;letter-spacing:.02em}
.pill{padding:2px 8px;border-radius:10px;font-size:11px;border:1px solid var(--line)}
.pill b{font-weight:600}
.k-ok{color:var(--okf)}.k-regs{color:var(--regsf)}.k-miss{color:var(--missf)}
.k-extra{color:var(--extraf)}.k-pool{color:var(--poolf)}.k-bran{color:var(--branf)}
button,select{background:#21262d;color:var(--fg);border:1px solid #30363d;border-radius:6px;
 padding:4px 9px;font:inherit;cursor:pointer}
button.on{background:#1f6feb;border-color:#1f6feb;color:#fff}
table{border-collapse:collapse;width:100%}
td{padding:1px 8px;white-space:pre;vertical-align:top}
td.a{color:var(--dim);width:80px;text-align:right;user-select:none}
td.h{color:var(--dim);width:76px}
td.d{width:calc(50% - 118px)}
tr.ok{background:var(--ok)}
tr.regs{background:var(--regs)}
tr.miss{background:var(--miss)}
tr.extra{background:var(--extra)}
tr.pool{background:var(--pool)}
tr.bran{background:var(--bran)}
tr.ok td.d{color:var(--okf)}
tr.regs td.d{color:var(--regsf)}
tr.miss td.d{color:var(--missf)}
tr.extra td.d{color:var(--extraf)}
tr.pool td.d{color:var(--poolf)}
tr.bran td.d{color:var(--branf)}
tr.hdr td{position:sticky;top:41px;z-index:4;background:#010409;color:#8b949e;
 font-weight:600;padding:6px 8px;border-bottom:1px solid var(--line);
 text-transform:uppercase;letter-spacing:.06em;font-size:10px}
tr.hdr td.d:nth-of-type(3){color:#7ee787}
tr.hdr td.d:last-child{color:#79c0ff}
tr.sec td{background:#010409;color:#58a6ff;font-weight:600;padding:9px 8px;
 border-top:1px solid var(--line);position:sticky;top:66px}
.mark{display:inline-block;width:10px;color:var(--dim)}
td.d a{color:#58a6ff;text-decoration:none;border-bottom:1px dotted #2f5d8f}
td.d a:hover{color:#79c0ff;border-bottom-style:solid}
a.anch{color:var(--dim);text-decoration:none}
a.anch:hover{color:#58a6ff}
.delta{color:#f0883e;font-weight:600;margin-left:4px}
tr:target{outline:2px solid #1f6feb;outline-offset:-2px}
tr:target td{background:#0d2d5e !important}
</style>
<header>
<h1>func_8016A058 &middot; ROM vs built</h1>""")
tot=len(rows)
for k,lbl in (('ok','exact'),('regs','regs/imm'),('miss','missing'),('extra','extra'),
              ('bran','branch len'),('pool','rodata pool')):
    out.append(f'<span class="pill k-{k}"><b>{stat[k]}</b> {lbl}</span>')
out.append(f'<span class="pill">{stat["ok"]/len(rom)*100:.1f}% of {len(rom)}</span>')
out.append('<span class="pill" title="branch targets are resolved and clickable; '
           'the orange number is how many instructions our block is too long (+) '
           'or too short (-)">targets linked &middot; <span class=delta>&plusmn;N</span> = block size error</span>')
out.append(f'<span class="pill" id=stamp>built {STAMP}</span>')
out.append("""
<span style="flex:1"></span>
<button id=b-all class=on onclick="flt('all',this)">all</button>
<button id=b-diff onclick="flt('diff',this)">differences</button>
<button id=b-miss onclick="flt('miss',this)">missing only</button>
<button id=b-real onclick="flt('real',this)" title="hide exact rows, and hide the
two classes that are not bugs: rodata-pool offsets (harness artifact) and branch
displacements (fix themselves once block lengths match)">real problems</button>

<select onchange="if(this.value)location.hash=this.value">""")
out.append('<option value="">jump to case…</option>')
for n,lo,hi in RANGES:
    c=per[n]; tt=sum(c.values()) or 1
    out.append(f'<option value="s{n.replace(",","_")}">{n} — {c["ok"]/tt*100:.0f}% exact</option>')
out.append('</select></header><table>')
out.append('<thead><tr class=hdr>'
           '<td class=a>vram</td>'
           '<td class=h>ROM</td><td class=d>ROM &mdash; the target</td>'
           '<td class=h>ours</td><td class=d>ours &mdash; compiled output</td>'
           '</tr></thead><tbody>')

MARK={'ok':'&nbsp;','regs':'~','miss':'-','extra':'+','pool':'.','bran':'>'}
cur=None
for cls,a,rw,mw in rows:
    o=owner(a)
    if o!=cur:
        cur=o; c=per[o]; tt=sum(c.values()) or 1
        out.append(f'<tr class=sec id="s{o.replace(",","_")}"><td colspan=5>'
                   f'case {html.escape(o)} &nbsp;·&nbsp; {c["ok"]} exact / {c["regs"]} regs / '
                   f'{c["miss"]} missing / {c["extra"]} extra &nbsp;·&nbsp; '
                   f'<b>{c["regs"]+c["miss"]+c["extra"]} to fix</b> &nbsp;·&nbsp; '
                   f'{c["ok"]/tt*100:.0f}% exact</td></tr>')
    out.append(
      f'<tr class="{cls}" id="a{a:08X}">'
      f'<td class=a><span class=mark>{MARK[cls]}</span>'
      f'<a class=anch href="#a{a:08X}">{a:08X}</a></td>'
      f'<td class=h>{"" if rw is None else f"{rw:08X}"}</td>'
      f'<td class=d>{dis_linked(rw,a)}</td>'
      f'<td class=h>{"" if mw is None else f"{mw:08X}"}</td>'
      f'<td class=d>{dis_linked(mw,a,rw)}</td></tr>')
out.append("</tbody>")
out.append("""</table><script>
// auto-reload: watch.sh rewrites this file on save; keep scroll + filter across reloads
(function(){
  const S=sessionStorage;
  const y=S.getItem('y'), f=S.getItem('f');
  if(y) addEventListener('load',()=>scrollTo(0,+y));
  if(f) addEventListener('load',()=>{const b=document.getElementById('b-'+f); if(b&&f!=='all')b.click();});
  addEventListener('beforeunload',()=>{S.setItem('y',scrollY);});
  let on = S.getItem('auto')!=='0';
  function paint(){const b=document.getElementById('auto');
    b.textContent = on? 'auto-reload: on':'auto-reload: off'; b.className = on?'on':'';}
  addEventListener('load',paint);
  window.toggleAuto=function(){on=!on;S.setItem('auto',on?'1':'0');paint();if(on)location.reload();};
})();
function flt(m,b){
 sessionStorage.setItem('f', m);
 document.querySelectorAll('header button').forEach(x=>x.classList.remove('on'));
 b.classList.add('on');
 document.querySelectorAll('tr').forEach(r=>{
  if(r.classList.contains('sec'))return;
  const ok=r.classList.contains('ok');
  const ms=r.classList.contains('miss');
  const nb=r.classList.contains('pool')||r.classList.contains('bran');
  let show;
  if(m==='all')       show=true;
  else if(m==='diff') show=!ok;
  else if(m==='miss') show=ms;
  else                show=!ok&&!nb;      // 'real'
  r.style.display = show?'':'none';
 });}
</script>""")
open(os.environ.get('VIEWOUT','/tmp/asmdiff.html'),'w').write('\n'.join(out))

# Length-independent score.  A branch row whose opcode and registers match and
# whose target is the SAME instruction in the alignment differs only because
# the code before it has a different length; it becomes exact by itself once
# every length is right.  Counting those as matching gives a number that a
# correct, length-changing fix cannot depress (the raw exact count drops by
# ~120 whenever the code ahead of the shared tail is a word off).  Same target
# test as brtarget.py; the rows that FAIL it are what ./w brt lists.
_m2r={}; _prs=[]
for _tag,_i1,_i2,_j1,_j2 in sm.get_opcodes():
    for _k in range(_j2-_j1):
        _acc={_i1+_k} if _i1+_k<_i2 else set()
        if _tag!='equal': _acc |= set(range(_i1,_i2+1))
        _m2r[_j1+_k]=_acc
    if _tag in ('equal','replace'):
        for _k in range(min(_i2-_i1,_j2-_j1)): _prs.append((_i1+_k,_j1+_k))
_m2r[len(mine)]={len(rom)}
_B0=rom[0][0]
def _tgt(w,addr):
    if (w>>26) in (2,3): return (addr & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
    d=w&0xFFFF
    if d&0x8000: d-=0x10000
    return addr+4+(d<<2)
same=0
for _i,_j in _prs:
    _ra,_rw=rom[_i]; _mw=mine[_j]
    if _rw==_mw or klass(_rw,_mw)!='bran': continue
    if (_rw>>26) not in (2,3) and (_rw>>16)!=(_mw>>16): continue     # registers differ too
    _ri=(_tgt(_rw,_ra)-_B0)//4; _mj=(_tgt(_mw,_B0+4*_j)-_B0)//4
    if 0<=_ri<=len(rom) and 0<=_mj<=len(mine) and _ri in _m2r.get(_mj,set()): same+=1

print(f"wrote {os.environ.get('VIEWOUT','/tmp/asmdiff.html')}  ({tot} rows, "
      f"{stat['ok']} exact, {stat['regs']} regs, {stat['miss']} missing, "
      f"{stat['extra']} extra, {stat['bran']} branch-len, {stat['pool']} pool, "
      f"{stat['ok']+same} effective = exact + branches reaching the same code)")
