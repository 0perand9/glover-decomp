"""varreg.py -- which source VARIABLE is in which register, ours against the ROM.

gcc 2.7 gives every pseudo one hard register for the whole function, and a
named local is one pseudo.  So two facts can be read off the ROM without
scoring anything:

  (a) a variable of ours whose uses line up with MORE THAN ONE ROM register
      was more than one variable in the original           -> split it
  (b) a value the ROM keeps in a call-saved register although it crosses no
      call there shares its variable with a use that does  -> merge it
  (c) a REG row on a compiler temporary is decided by the temporary's
      register PREFERENCE, which comes from a copy to/from a variable or a
      hard register                                         -> look at the copy

Run through bytes.sh (`w varreg [options]`), which has already built the
candidate into $TMPD.  Options:

  (none)        summary: build check, (a), (b), (c), REG rows per section
  -s NAME       restrict (a)/(c)/per-section to rows in section NAME (repeatable)
  -v NAME|N     everything known about one variable or pseudo: allocator
                inputs, conflicts, preferences, every site with the ROM register
  --names       table of every named local: pseudo, our register, ROM registers
  --keep DIR    where the tool's own dumps go (default: <ws>/../varreg)
  --asm FILE    ROM disassembly (default: the func_8016A058.s the other tools use)
  --func NAME   which function of the translation unit (default: the one with
                the most instructions).  The harness links ONE function at its
                ROM address, so the unit should contain just that one.

HOW OUR SIDE IS READ (nothing is inferred from register numbers alone):
  * x.i is compiled a second time with `-g -dp -da`.  -g makes cc1 write one
    SDB record per local (`.def NAME; .val HARDREG; .scl 4`) and `.loc` lines;
    -dp appends `# UID pattern` to every instruction; -da gives the pass dumps
    with pseudo numbers.  The instruction text is checked to be identical to
    the plain build's, otherwise the tool stops.
  * name -> pseudo: function-level scalars get consecutive pseudos in
    declaration order (expand_decl); the declarations are read from x.i and
    every (name, pseudo) pair is CHECKED against the SDB register and the
    .greg disposition.  Block-scoped locals are matched by register and line
    and are marked `~` (not checked the same way).
  * machine word -> insn UID: a comment marker is put in front of every
    instruction line, the file goes through fixup_asm and gas with a listing,
    and the resulting .text is checked to be the plain build's.
  * word -> pseudo: the pseudos the .lreg dump shows in that insn whose
    disposition is the register in the word's field.
ROM side: the same schema-key alignment rank_reg.py uses; a register field of
ours and the field of the ROM word aligned with it are a pair.
"""
import os, re, sys, difflib, collections, subprocess, shutil

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import schema

GPN = ['zero','at','v0','v1','a0','a1','a2','a3','t0','t1','t2','t3','t4','t5','t6','t7',
       's0','s1','s2','s3','s4','s5','s6','s7','t8','t9','k0','k1','gp','sp','fp','ra']
def rn(h):
    if h is None: return '-'
    if h < 32: return '$' + GPN[h]
    if h < 64: return '$f%d' % (h - 32)
    return 'r%d' % h
CALLSAVED = set(range(16, 24)) | {30} | set(range(52, 64))

# ---------------------------------------------------------------- arguments
args = sys.argv[1:]
SECS = []; ONE = None; NAMES = False; FUNC = None
KEEP = os.path.join(os.path.dirname(HERE), 'varreg')
ASM = 'asm/nonmatchings/code_80165340/func_8016A058.s'
i = 0
while i < len(args):
    a = args[i]
    if a == '-s': SECS.append(args[i + 1]); i += 1
    elif a == '-v': ONE = args[i + 1]; i += 1
    elif a == '--names': NAMES = True
    elif a == '--keep': KEEP = args[i + 1]; i += 1
    elif a == '--asm': ASM = args[i + 1]; i += 1
    elif a == '--func': FUNC = args[i + 1]; i += 1
    else: sys.exit('varreg: unknown argument %r (see the docstring)' % a)
    i += 1

TD = os.environ['TMPD']
CC1 = 'tools/sn272/cc1-sn0001'
def run(cmd, **kw):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **kw)

# ------------------------------------------------- 1. second compile + checks
os.makedirs(KEEP, exist_ok=True)
for f in os.listdir(KEEP):
    if f.startswith('v.'): os.remove(os.path.join(KEEP, f))
shutil.copy(os.path.join(TD, 'x.i'), os.path.join(KEEP, 'v.i'))
run([os.path.abspath(CC1), 'v.i', '-o', 'v.s', '-O2', '-G0', '-quiet', '-g', '-dp', '-da'], cwd=KEEP)
INSN = re.compile(r'^\t[a-z]')
def insn_lines(path):
    return [l for l in open(path) if INSN.match(l)]
plain = [l.split('#')[0].strip() for l in insn_lines(os.path.join(TD, 'x.s'))]
dbg_raw = open(os.path.join(KEEP, 'v.s')).read().split('\n')
checks = []

# walk the -g -dp output: instruction k -> uid, line; SDB records
UIDC = re.compile(r'#\s+(\d+)\s+(\S+)\s*$')
DEF = re.compile(r'\.def\s+(\w+);\s*\.val\s+(-?\d+);\s*\.scl\s+(\d+);(.*)')
k_uid = []; k_line = []; k_text = []
sdb_fn = []; sdb_blk = []; typedefs = {}
cur_line = 0; last_uid = None; seen_insn = False; in_fn = False; fn_name = None
fn_sizes = collections.Counter(); cur_fn = None
for l in dbg_raw:
    m = re.match(r'\s*\.ent\s+(\w+)', l)
    if m: cur_fn = m.group(1)
    elif INSN.match(l): fn_sizes[cur_fn] += 1
if FUNC is None: FUNC = fn_sizes.most_common(1)[0][0]
if FUNC not in fn_sizes: sys.exit('varreg: no function %r in the unit (has: %s)' % (FUNC, ' '.join(map(str, fn_sizes))))
if len(fn_sizes) > 1:
    checks.append('unit has %d functions; reading %s (%d instruction lines)' % (len(fn_sizes), FUNC, fn_sizes[FUNC]))
for l in dbg_raw:
    s = l.strip()
    m = re.match(r'\.ent\s+(\w+)', s)
    if m: fn_name = m.group(1); in_fn = fn_name == FUNC; seen_insn = False; last_uid = None; continue
    m = re.match(r'\.loc\s+\d+\s+(\d+)', s)
    if m: cur_line = int(m.group(1)); continue
    m = re.match(r'\.def\s+(\w+);\s*\.scl\s+13;(.*)', s)
    if m:
        t = re.search(r'\.type\s+(0x[0-9a-f]+)', m.group(2))
        typedefs[m.group(1)] = int(t.group(1), 16) if t else 0
        continue
    m = DEF.match(s)
    if m:
        name, val, scl, rest = m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)
        t = re.search(r'\.type\s+(0x[0-9a-f]+)', rest)
        ty = int(t.group(1), 16) if t else 0
        if in_fn and scl in (1, 4, 17):
            (sdb_blk if seen_insn else sdb_fn).append((name, val, scl, cur_line))
        continue
    if INSN.match(l):
        seen_insn = True
        m = UIDC.search(l)
        if m: last_uid = int(m.group(1))
        k_uid.append(last_uid if in_fn else None); k_line.append(cur_line); k_text.append(l.split('#')[0].strip())
if k_text != plain:
    sys.exit('varreg: STOP -- `-g -dp` changed the instruction text (%d vs %d lines); '
             'nothing below would describe the scored build' % (len(k_text), len(plain)))
checks.append('-g -dp -da compile: %d instruction lines, text identical to the scored build' % len(plain))

# markers through fixup_asm + gas listing
mk = []; k = 0
for l in open(os.path.join(TD, 'x.s')):
    if INSN.match(l): mk.append('# VR%d\n' % k); k += 1
    mk.append(l)
open(os.path.join(KEEP, 'v.mark.s'), 'w').writelines(mk)
run([sys.executable, 'tools/fixup_asm.py', os.path.join(KEEP, 'v.mark.s'), os.path.join(KEEP, 'v.fix.s')])
fixed = [l for l in open(os.path.join(KEEP, 'v.fix.s')) if not l.startswith('# VR')]
if fixed != open(os.path.join(TD, 'y.s')).readlines():
    sys.exit('varreg: STOP -- the instruction markers changed what fixup_asm does')
AS = ['mips-unknown-linux-gnu-as', '-EB', '-march=vr4300', '-mabi=32', '-no-pad-sections', '-O1']
run(AS + ['-aln=' + os.path.join(KEEP, 'v.lst'), '-o', os.path.join(KEEP, 'v.o'), os.path.join(KEEP, 'v.fix.s')])
def text_of(o):
    b = o + '.text.bin'
    run(['mips-unknown-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text', o, b])
    d = open(b, 'rb').read(); os.remove(b); return d
if text_of(os.path.join(KEEP, 'v.o')) != text_of(os.path.join(TD, 'y.o')):
    sys.exit('varreg: STOP -- the marked file assembles to different bytes')
blob = open(os.path.join(TD, 'y.bin'), 'rb').read()
mine = [int.from_bytes(blob[4 * i:4 * i + 4], 'big') for i in range(len(blob) // 4)]
# listing: marker k -> first .text offset after it
k_off = {}; sect = None; pend = []
LST = re.compile(r'^\s*\d+\s+([0-9a-f]{4,8})\s+([0-9A-F]{8})\b')
for l in open(os.path.join(KEEP, 'v.lst')):
    body = l[16:].strip() if len(l) > 16 else ''
    m = re.search(r'# VR(\d+)\s*$', l)
    if m: pend.append(int(m.group(1))); continue
    if re.match(r'\.(text|rdata|data|sdata|bss|section)\b', body):
        sect = body.split()[0] if not body.startswith('.section') else body.split()[1]
        continue
    m = LST.match(l)
    if m and sect == '.text' and pend:
        for q in pend: k_off[q] = int(m.group(1), 16)
        pend = []
w_k = [None] * len(mine)                    # word index -> instruction-line index
order = sorted(k_off.items(), key=lambda kv: (kv[1], kv[0]))
for n, (q, off) in enumerate(order):
    end = order[n + 1][1] if n + 1 < len(order) else len(mine) * 4
    for wi in range(off // 4, end // 4):
        if wi < len(mine): w_k[wi] = q
checks.append('markers -> fixup_asm -> gas listing: %d of %d words carry an insn UID, .text identical'
              % (sum(1 for x in w_k if x is not None and k_uid[x] is not None), len(mine)))

# ------------------------------------------------------- 2. the pass dumps
def fn_part(path):
    """the chosen function's part of a pass dump"""
    t = open(path).read()
    parts = re.split(r'(?m)^;; Function (\S+)\n', t)
    for n in range(1, len(parts) - 1, 2):
        if parts[n] == FUNC: return parts[n + 1]
    return t
lreg = fn_part(os.path.join(KEEP, 'v.i.lreg'))
greg = fn_part(os.path.join(KEEP, 'v.i.greg'))
P = collections.defaultdict(dict)           # pseudo -> facts
for m in re.finditer(r'^Register (\d+) used (\d+) times across (\d+) insns([^\n]*)', lreg, re.M):
    p = int(m.group(1)); rest = m.group(4)
    d = P[p]; d['refs'] = int(m.group(2)); d['life'] = int(m.group(3))
    b = re.search(r'in block (\d+)', rest); d['block'] = int(b.group(1)) if b else None
    c = re.search(r'crosses (\d+) calls?', rest); d['calls'] = int(c.group(1)) if c else 0
    d['cls'] = rest.split(';')[-1].strip().rstrip('.')
disp = {}
for m in re.finditer(r'^;; Register (\d+) in (\d+)\.', lreg, re.M):
    disp[int(m.group(1))] = int(m.group(2)); P[int(m.group(1))]['alloc'] = 'local'
gd = re.search(r';; Register dispositions:\n(.*?)\n\n', greg, re.S)
for a, b in re.findall(r'(\d+) in (\d+)', gd.group(1)):
    disp[int(a)] = int(b); P[int(a)].setdefault('alloc', 'global')
gconf = {}; gpref = {}
for m in re.finditer(r'^;; (\d+) conflicts:([ \d]*)$', greg, re.M):
    gconf[int(m.group(1))] = set(int(x) for x in m.group(2).split())
for m in re.finditer(r'^;; (\d+) preferences:([ \d]*)$', greg, re.M):
    gpref[int(m.group(1))] = [int(x) for x in m.group(2).split()]
ga = re.search(r';; \d+ regs to allocate:([^\n]*)', greg)
gorder = [int(x) for x in re.sub(r'\(\d+\)', '', ga.group(1)).split()] if ga else []

REG = re.compile(r'\(reg(/\w)*:(\w+) (\d+)(?: [$\w]+)?\)')
bb_first = {}; bb_last = {}; bb_live = {}
for m in re.finditer(r'^Basic block (\d+): first insn (\d+), last (\d+)\.\n\nRegisters live at start:([ \d]*)', lreg, re.M):
    b = int(m.group(1)); bb_first[int(m.group(2))] = b; bb_last[int(m.group(3))] = b
    bb_live[b] = set(int(x) for x in m.group(4).split())
body = lreg[lreg.rindex('\n(note 1 '):] if '\n(note 1 ' in lreg else lreg
I = {}                                      # uid -> insn facts
seq = []                                    # real insns in dump order
live_at = {}                                # pseudo -> set of insn positions it is live after
copies = collections.defaultdict(list)      # pseudo -> [(kind, other, uid, dir)]
uservar = set(); mode = {}
live = set()
SETR = re.compile(r'\(set \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)')
CPY = re.compile(r'^\(set \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)\s+\(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)\)$')
TIE = re.compile(r'^\(set \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)\s+\((\w+):\w+ \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)')
for chunk in body.split('\n\n'):
    chunk = chunk.strip()
    m = re.match(r'\((insn|jump_insn|call_insn|note|code_label|barrier) (\d+) ', chunk)
    if not m: continue
    kind, uid = m.group(1), int(m.group(2))
    if uid in bb_first: live = set(bb_live[bb_first[uid]])
    m = re.match(r'\((insn|jump_insn|call_insn) (\d+) \d+ \d+ ', chunk)
    if not m: continue
    cut = None
    for mm in re.finditer(r'\) (-1|\d+ \{[^}]*\}) \(', chunk): cut = mm
    pat = chunk[m.end():cut.start() + 1] if cut else chunk[m.end():]
    notes = chunk[cut.end():] if cut else ''
    regs = set()
    for mm in REG.finditer(pat):
        r = int(mm.group(3)); regs.add(r); mode[r] = mm.group(2)
        if mm.group(1) == '/v': uservar.add(r)
    sets = set(int(x) for x in SETR.findall(pat))
    sets |= set(int(x) for x in re.findall(r'\(clobber \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)', pat))
    dead = set(int(x) for x in re.findall(r'REG_DEAD \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)', notes))
    unused = set(int(x) for x in re.findall(r'REG_UNUSED \(reg(?:/\w)*:\w+ (\d+)(?: [$\w]+)?\)', notes))
    uses = set(int(mm.group(3)) for mm in REG.finditer(SETR.sub('(set (dst)', pat)))
    I[uid] = dict(kind=kind, regs=regs, sets=sets, uses=uses, pos=len(seq))
    flat = ' '.join(pat.split())
    mm = CPY.match(flat)
    if mm:
        a, b = int(mm.group(1)), int(mm.group(2))
        copies[a].append(('copy', b, uid, 'from')); copies[b].append(('copy', a, uid, 'into'))
    else:
        mm = TIE.match(flat)
        if mm:
            a, b = int(mm.group(1)), int(mm.group(3))
            if a != b and not (64 <= a < 72 or 64 <= b < 72):      # not the FP status / virtual registers
                copies[a].append((mm.group(2), b, uid, 'from')); copies[b].append((mm.group(2), a, uid, 'into'))
    live = (live - dead) | (sets - unused)
    I[uid]['crossed'] = set(live) - sets if kind == 'call_insn' else None
    for r in (live | regs):
        if r >= 64: live_at.setdefault(r, set()).add(len(seq))
    seq.append(uid)

# ------------------------------------------------------ 3. name -> pseudo
xi = open(os.path.join(TD, 'x.i')).read().split('\n')
decls = []                                  # (name, scalar?)
start = None
for n, l in enumerate(xi):
    if re.match(r'^\w[\w\s\*]*\b%s\s*\([^;]*\)\s*\{' % re.escape(FUNC), l): start = n
if start is not None:
    for l in xi[start + 1:]:
        s = l.strip()
        if not s or s.startswith('#'): continue
        s = re.sub(r'/\*.*?\*/', '', s).strip()
        ok = True
        for st in [x.strip() for x in s.split(';') if x.strip()]:
            m = re.match(r'^(?:register\s+|const\s+|volatile\s+)*((?:struct\s+|union\s+|unsigned\s+|signed\s+)?[A-Za-z_]\w*)\s+(.+)$', st)
            if not m or '(' in st.split('=')[0] or m.group(1) in ('return', 'goto', 'if', 'else', 'case', 'static', 'extern'):
                ok = False; break
            base = m.group(1)
            for dcl in re.split(r',(?![^(]*\))', m.group(2)):
                dcl = dcl.split('=')[0].strip()
                mm = re.match(r'^(\**)\s*(\w+)\s*(\[.*\])?$', dcl)
                if not mm: ok = False; break
                ptr, name, arr = mm.group(1), mm.group(2), mm.group(3)
                ty = typedefs.get(base)
                basic = base in ('int', 'char', 'short', 'long', 'float', 'double') or base.startswith(('unsigned', 'signed'))
                scalar = (not arr) and (bool(ptr) or basic or (ty is not None and ty not in (8, 9) and ty < 0x30))
                decls.append((name, scalar))
            if not ok: break
        if not ok: break
sdbreg = {n: v for n, v, scl, ln in sdb_fn if scl in (4, 17)}
scal = [n for n, sc in decls if sc]
name_of = {}; var = {}                      # pseudo -> label ; name -> pseudo
best = None
lo = min(P) if P else 64
for base in range(max(64, lo - len(scal)), lo + 8):
    good = bad = 0
    for kk, n in enumerate(scal):
        p = base + kk
        if n in sdbreg:
            if disp.get(p) == sdbreg[n]: good += 1
            else: bad += 1
        elif p in disp: bad += 1
    if best is None or (bad, -good) < (best[0], -best[1]): best = (bad, good, base)
if best and best[0] == 0 and best[1] > 0:
    for kk, n in enumerate(scal):
        p = best[2] + kk
        if n in sdbreg or p in P: name_of[p] = n; var[n] = p
    checks.append('names: %d function-level scalars declared, %d have a register; every one agrees '
                  'with its SDB record and .greg disposition (first pseudo %d)' % (len(scal), best[1], best[2]))
    nostack = [n for n in scal if n not in sdbreg]
    if nostack: checks.append('  no register (unused, or on the stack): ' + ' '.join(nostack))
else:
    checks.append('names: DECLARATION-ORDER MAPPING FAILED (%s); falling back to the user-variable '
                  'flag + SDB register, in order -- treat names as unreliable' % (best,))
    pool = sorted(p for p in uservar if p in disp)
    j = 0
    for n, v, scl, ln in sdb_fn:
        if scl not in (4, 17): continue
        while j < len(pool) and disp[pool[j]] != v: j += 1
        if j < len(pool): name_of[pool[j]] = n; var[n] = pool[j]; j += 1

# source line of every pseudo's emitted references (for block locals)
p_lines = collections.defaultdict(set)
for q, uid in enumerate(k_uid):
    if uid in I:
        for r in I[uid]['regs']:
            if r >= 64: p_lines[r].add(k_line[q])
nblk = 0
for n, v, scl, ln in sdb_blk:
    if scl != 4: continue
    near = lambda p: min(abs(x - ln) for x in p_lines[p])
    cand = [p for p in uservar if p not in name_of and disp.get(p) == v and p_lines[p] and near(p) <= 30]
    if cand:
        p = min(cand, key=near)
        name_of[p] = '~%s@%d' % (n, ln); nblk += 1
if sdb_blk:
    checks.append('names: %d of %d block-scoped register locals matched by register + nearest referencing line (marked ~NAME@line)'
                  % (nblk, sum(1 for x in sdb_blk if x[2] == 4)))
def lab(p):
    if p is None: return '?'
    if p < 64: return rn(p)
    return name_of.get(p) or ('t%d' % p)
def wide(p): return mode.get(p) in ('DF', 'DI')

# ------------------------------------------------------- 4. ROM + alignment
pat = re.compile(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8}) \*/')
rom = []
for l in open(ASM):
    m = pat.search(l)
    if m: rom.append((int(m.group(1), 16), int(m.group(2), 16)))
# section names: probe.py's RANGE table where it has the range (the names the
# other tools print), ranges.txt for the rest; head and anything after the
# last range are derived from the ROM listing itself.
RNG = []
try:
    probe_names = {int(lo_, 16): n for n, lo_, hi_ in re.findall(
        r"'(\w+)':\s*\('([0-9A-Fa-f]+)','([0-9A-Fa-f]+)'\)", open(os.path.join(HERE, 'probe.py')).read())}
except OSError:
    probe_names = {}
for line in open(os.path.join(HERE, 'ranges.txt')):
    p = line.split()
    if len(p) >= 4 and re.fullmatch(r'[0-9A-Fa-f]{8}', p[1] or ''):
        lo_ = int(p[1], 16)
        nm = probe_names.get(lo_) or ('tail' if 'tail' in line else 'sec%02d' % int(p[0].split(',')[0]))
        RNG.append((nm, lo_, int(p[2], 16)))
RNG.sort(key=lambda x: x[1])
if RNG and rom and rom[0][0] < RNG[0][1]: RNG.insert(0, ('head', rom[0][0], RNG[0][1]))
if RNG and rom and RNG[-1][2] <= rom[-1][0]: RNG.append(('end', RNG[-1][2], rom[-1][0] + 4))
def owner(a):
    for n, lo_, hi_ in RNG:
        if lo_ <= a < hi_: return n
    return '?'

def fields(w):
    """register fields of a word: (class, number, role) -- role d = written, s = read"""
    op, rs, rt, rd, sa, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
    if op == 0:
        if fn in (0, 2, 3): return [('G', rt, 's'), ('G', rd, 'd')]
        if fn == 8: return [('G', rs, 's')]
        if fn == 9: return [('G', rs, 's'), ('G', rd, 'd')]
        if fn in (16, 18): return [('G', rd, 'd')]
        if fn in (17, 19): return [('G', rs, 's')]
        if 24 <= fn <= 27: return [('G', rs, 's'), ('G', rt, 's')]
        return [('G', rs, 's'), ('G', rt, 's'), ('G', rd, 'd')]
    if op in (2, 3): return []
    if op == 1: return [('G', rs, 's')]
    if op == 17:
        if rs in (0, 1): return [('G', rt, 'd'), ('F', rd, 's')]
        if rs in (4, 5): return [('G', rt, 's'), ('F', rd, 'd')]
        if rs == 2: return [('G', rt, 'd')]
        if rs == 6: return [('G', rt, 's')]
        if rs == 8: return []
        if fn <= 3: return [('F', rt, 's'), ('F', rd, 's'), ('F', sa, 'd')]
        if fn >= 48: return [('F', rt, 's'), ('F', rd, 's')]
        return [('F', rd, 's'), ('F', sa, 'd')]
    if op in (49, 53): return [('G', rs, 's'), ('F', rt, 'd')]
    if op in (57, 61): return [('G', rs, 's'), ('F', rt, 's')]
    if op == 15: return [('G', rt, 'd')]
    if op in (4, 5, 20, 21): return [('G', rs, 's'), ('G', rt, 's')]
    if op in (6, 7, 22, 23): return [('G', rs, 's')]
    if 40 <= op <= 46: return [('G', rs, 's'), ('G', rt, 's')]
    return [('G', rs, 's'), ('G', rt, 'd')]
def hard(c, n): return n if c == 'G' else 32 + n

BR = {2, 3, 4, 5, 6, 7}
def isbr(w):
    op = w >> 26
    return op in BR or op == 1 or (op == 17 and ((w >> 21) & 31) == 8)
POOLOP = {49, 53, 57, 61, 15, 9, 32, 33, 35, 36, 37}
def ispool(a, b):
    return (a >> 16) == (b >> 16) and (a & 0xFFFF) != (b & 0xFFFF) and (a >> 26) in POOLOP
A = [schema.key(w) for _, w in rom]; B = [schema.key(w) for w in mine]
pair = {}                                   # our word index -> rom index
cat = collections.Counter(); unaligned = collections.Counter()
for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, A, B, autojunk=False).get_opcodes():
    if tag == 'equal':
        for kk in range(i2 - i1): pair[j1 + kk] = i1 + kk
    else:
        for kk in range(max(i2 - i1, j2 - j1)):
            # rank_reg.py pairs a replaced run position by position; do the same
            if i1 + kk < i2 and j1 + kk < j2 and A[i1 + kk] == B[j1 + kk]:
                pair[j1 + kk] = i1 + kk; continue
            a = rom[i1 + kk][0] if i1 + kk < i2 else rom[min(i1, len(rom) - 1)][0]
            unaligned[owner(a)] += 1

def pseudos_at(wi, h, role):
    """(candidates, how) for hard register h, read or written, in our word wi"""
    q = w_k[wi]
    uid = k_uid[q] if q is not None else None
    if uid in I:
        c = [p for p in I[uid]['regs'] if p >= 64 and (disp.get(p) == h or (wide(p) and disp.get(p) == h - 1))]
        if len(c) > 1:                       # two pseudos of the insn share the register: tell them apart by role
            c2 = [p for p in c if p in (I[uid]['sets'] if role == 'd' else I[uid]['uses'])]
            if c2: c = c2
        if c: return c, 'insn'
        if h in I[uid]['regs']: return [], 'hard'
        return [], 'reload'
    ln = k_line[q] if q is not None else None
    c = [p for p in p_lines_all.get(ln, ()) if disp.get(p) == h or (wide(p) and disp.get(p) == h - 1)]
    return c, ('line' if c else 'late')
p_lines_all = collections.defaultdict(set)
for p, ls in p_lines.items():
    for ln in ls: p_lines_all[ln].add(p)

# sites[p] = [(rom addr, our word index, our hard, rom hard, row class, how)]
sites = collections.defaultdict(list)
regrows = []                                # (rom addr, wi, [(field, ours, rom, cands, how)])
for wi, w in enumerate(mine):
    if wi not in pair: continue
    ra, rw = rom[pair[wi]]
    if rw == w: c = 'EXACT'
    elif isbr(rw) and (rw >> 26) == (w >> 26): c = 'BRANCH'
    elif ispool(rw, w): c = 'POOL'
    else: c = 'REG'
    cat[c] += 1
    fo, fr = fields(w), fields(rw)
    if len(fo) != len(fr): continue
    row = []
    seen = set()
    for (cl, n, role), (cl2, n2, role2) in zip(fo, fr):
        h, h2 = hard(cl, n), hard(cl2, n2)
        if h in (0, 29) and h == h2: continue
        cands, how = pseudos_at(wi, h, role)
        if h != h2: row.append((h, h2, cands, how))
        for p in cands:
            d = disp.get(p)
            if (p, h2 - (h - d)) in seen: continue
            seen.add((p, h2 - (h - d)))
            sites[p].append((ra, wi, h, h2 - (h - d), c, how if len(cands) == 1 else how + '?'))
    if c == 'REG': regrows.append((ra, wi, row))

# A REG row whose registers are the ROM's, permuted, on pseudos that agree with
# the ROM everywhere else, is an OPERAND-ORDER row, not an allocation row.
swaprows = []
for ra, wi, row in list(regrows):
    ours = sorted(hard(c_, n_) for c_, n_, _ in fields(mine[wi]))
    theirs = sorted(hard(c_, n_) for c_, n_, _ in fields(rom[pair[wi]][1]))
    ps = set(p for h, h2, cands, how in row for p in cands)
    if ours != theirs or not ps: continue
    if all(set(x[3] for x in sites[p] if x[1] != wi) == {disp.get(p)} for p in ps):
        swaprows.append((ra, wi, row)); regrows.remove((ra, wi, row))
        for p in ps: sites[p] = [x for x in sites[p] if x[1] != wi]

# per-insn section, for liveness restricted to a section
pos_sec = [None] * len(seq)
for wi in range(len(mine)):
    q = w_k[wi]; uid = k_uid[q] if q is not None else None
    if uid in I and wi in pair: pos_sec[I[uid]['pos']] = owner(rom[pair[wi]][0])
last = None
for n in range(len(pos_sec)):
    if pos_sec[n] is None: pos_sec[n] = last
    else: last = pos_sec[n]
calls_at = [n for n, u in enumerate(seq) if I[u]['kind'] == 'call_insn']

class Unit:
    """the part of one pseudo that the ROM has in one register"""
    def __init__(s, p, r, ss):
        s.p, s.r, s.sites = p, r, ss
        s.secs = sorted(set(owner(x[0]) for x in ss))
        whole = len(set(x[3] for x in sites[p])) == 1
        s.whole = whole
        lv = live_at.get(p, set())
        s.live = lv if whole else set(n for n in lv if pos_sec[n] in s.secs)
        s.calls = sum(1 for n in calls_at if n in s.live and p in (I[seq[n]]['crossed'] or ()))
        if whole and 'calls' in P.get(p, {}): s.calls = P[p]['calls']      # the allocator's own count
    def name(s):
        return lab(s.p) + ('' if s.whole else '[%s]' % ','.join(s.secs))
units = []; by_p = collections.defaultdict(list)
for p, ss in sites.items():
    g = collections.defaultdict(list)
    for x in ss: g[x[3]].append(x)
    for r, xs in g.items():
        u = Unit(p, r, xs); units.append(u); by_p[p].append(u)
def conflict(u, v):
    if u.p == v.p: return True
    if u.whole and v.whole and u.p in gconf and v.p in gconf and v.p in gconf[u.p]: return True
    return bool(u.live & v.live)
def cls_of(p): return 'F' if mode.get(p) in ('SF', 'DF') else 'G'

def addrs(xs, n=6):
    a = sorted(set(x[0] for x in xs))
    s = ' '.join('%08X' % x for x in a[:n])
    return s + (' ...(%d)' % len(a) if len(a) > n else '')
def facts(p):
    d = P.get(p, {})
    if 'refs' not in d: return 'no allocator record'
    pr = 0
    if d['life']:
        import math
        pr = int(math.floor(math.log2(d['refs'])) * d['refs'] * (2 if wide(p) else 1) * 10000 / d['life']) if d['refs'] else 0
    return 'refs %d, life %d, calls %d, %s%s, prio*1e4 %d' % (
        d['refs'], d['life'], d['calls'],
        ('local-alloc block %d' % d['block']) if d.get('alloc') == 'local' else d.get('alloc', 'no hard reg'),
        '' if d.get('alloc') else ' (NOT ALLOCATED)', pr)
def insec(a): return not SECS or owner(a) in SECS

out = []
W = out.append
W('== varreg: build ==')
for c in checks: W('  ' + c)
W('  alignment: %d of %d of our words pair with a ROM word; rows EXACT %d, REG %d, BRANCH %d, POOL %d'
  % (len(pair), len(mine), cat['EXACT'], cat['REG'], cat['BRANCH'], cat['POOL']))
un = sum(unaligned.values())
if un: W('  NOT ALIGNED (REAL/ADD/REM, no register pairing possible): %d rows -- %s'
         % (un, ' '.join('%s %d' % kv for kv in sorted(unaligned.items()))))

# ----------------------------------------------------------- one variable
if ONE is not None:
    p = var.get(ONE)
    if p is None and ONE.lstrip('t').isdigit(): p = int(ONE.lstrip('t'))
    if p is None:
        hits = [q for q, n in name_of.items() if n.startswith('~' + ONE + '@')]
        if len(hits) == 1: p = hits[0]
        elif hits: sys.exit('varreg: %s is block-scoped in several places: %s' % (ONE, ' '.join(name_of[h] for h in hits)))
    if p is None: sys.exit('varreg: no variable or pseudo %r' % ONE)
    W(''); W('== %s = pseudo %d, %s, ours %s ==' % (lab(p), p, mode.get(p, '?'), rn(disp.get(p))))
    W('  ' + facts(p))
    if p in gorder: W('  global-alloc order: %d of %d' % (gorder.index(p) + 1, len(gorder)))
    if p in gpref: W('  preferences after pruning: ' + ' '.join(rn(x) for x in gpref[p]))
    if p in gconf:
        hc = sorted(x for x in gconf[p] if x < 64); pc = sorted(x for x in gconf[p] if x >= 64 and x != p)
        W('  conflicts, hard: ' + ' '.join(rn(x) for x in hc))
        W('  conflicts, pseudos: ' + ' '.join('%s(%s)' % (lab(x), rn(disp.get(x))) for x in pc))
    for kind, o, uid, dr in copies.get(p, []):
        W('  %-5s %s %s (%s, ours %s)  insn %d' % (kind, dr, lab(o), mode.get(o, 'hard'), rn(disp.get(o, o if o < 64 else None)), uid))
    for u in sorted(by_p[p], key=lambda u: -len(u.sites)):
        W('  ROM %-5s %4d sites, calls crossed there %d, sections %s' % (rn(u.r), len(u.sites), u.calls, ' '.join(u.secs)))
        for x in sorted(u.sites):
            q = w_k[x[1]]
            W('      %08X %-6s %-6s line %-5s %s' % (x[0], x[4], x[5], k_line[q] if q is not None else '?', k_text[q] if q is not None else ''))
    print('\n'.join(out)); sys.exit(0)

if NAMES:
    W(''); W('== named locals ==')
    W('  %-14s %-6s %-4s %-6s %-40s %s' % ('name', 'pseudo', 'mode', 'ours', 'allocator', 'ROM registers (sites)'))
    for p in sorted(name_of):
        rr = collections.Counter(x[3] for x in sites.get(p, []))
        W('  %-14s %-6d %-4s %-6s %-40s %s' % (lab(p), p, mode.get(p, '?'), rn(disp.get(p)), facts(p).split(', prio')[0],
                                             ' '.join('%s(%d)' % (rn(r), n) for r, n in rr.most_common()) or 'no aligned site'))

# ------------------------------------------------------------ (a) splits
W(''); W('== (a) one variable of ours, MORE THAN ONE ROM register: required splits ==')
W('   (each line is one ROM register; a pseudo cannot be in two, so these were distinct variables,')
W('    or one of them was no variable at all there)')
na = 0
for named in (True, False):
    for p in sorted(by_p, key=lambda p: (-len(sites[p]))):
        us = by_p[p]
        if len(us) < 2 or (p in name_of) != named: continue
        if not any(insec(x[0]) for u in us for x in u.sites if x[4] == 'REG') and SECS: continue
        if not named and not any(x[4] == 'REG' for u in us for x in u.sites): continue
        na += 1
        W('  %s (pseudo %d, %s, ours %s; %s)' % (lab(p), p, mode.get(p, '?'), rn(disp.get(p)), facts(p)))
        for u in sorted(us, key=lambda u: -len(u.sites)):
            W('      ROM %-5s %3d sites  calls crossed there %-2d %-22s %s' % (
                rn(u.r), len(u.sites), u.calls, ','.join(u.secs), addrs(u.sites)))
if not na: W('  none')

# ------------------------------------------------------------ (b) merges
W(''); W('== (b) call-saved in the ROM: who has a local reason, and who must be sharing ==')
W('   "no call" = the value crosses no call where the ROM has it in that register, so the register')
W('   belongs to a variable that does cross one elsewhere.  Partners listed are never live together')
W('   with it in OUR build and the ROM has them in the same register.')
nb = 0
for r in sorted(CALLSAVED):
    us = [u for u in units if u.r == r]
    if not us: continue
    orphans = [u for u in us if u.calls == 0]
    keep = [u for u in us if u.calls > 0]
    lines = []; same = []
    for u in sorted(orphans, key=lambda u: min(x[0] for x in u.sites)):
        if SECS and not any(insec(x[0]) for x in u.sites): continue
        if disp.get(u.p) == r:               # our build reproduces it: say why once, in the count below
            same.append(u); continue
        part = [v for v in keep if cls_of(v.p) == cls_of(u.p) and mode.get(v.p) == mode.get(u.p) and not conflict(u, v)]
        named = [v for v in part if v.p in name_of]
        tag = 'ours %s%s' % (rn(disp.get(u.p)), '' if disp.get(u.p) == r else '  <-- REG rows')
        lines.append('    no call: %-22s %s, %d sites in %s (%s)' % (u.name(), tag, len(u.sites), ','.join(u.secs), addrs(u.sites, 3)))
        if named: lines.append('             could be: ' + ' '.join('%s{%s}' % (v.name(), ','.join(v.secs)) if v.whole else v.name() for v in named))
        elif part: lines.append('             no NAMED partner; unnamed, crossing calls: ' + ' '.join(v.name() for v in part[:8]))
        else: lines.append('             no partner in %s at all -- pressure, or the owner is not a pseudo of ours' % rn(r))
    nm = [u for u in keep if u.p in name_of]
    grp = []
    for n1, u in enumerate(nm):
        for v in nm[n1 + 1:]:
            if mode.get(u.p) == mode.get(v.p) and not conflict(u, v): grp.append('%s+%s' % (u.name(), v.name()))
    if lines or (grp and not SECS):
        nb += 1
        W('  %s: %d of our pseudos cross calls there (%s)' % (rn(r), len(keep), ' '.join(u.name() for u in nm) or 'none named'))
        if same:
            how = collections.Counter('preference' if r in gpref.get(u.p, ()) else 'pressure/other' for u in same)
            W('    %d more cross no call and are there in OUR build too (%s): not listed' % (len(same), ', '.join('%s %d' % kv for kv in how.items())))
        for l in lines: W(l)
        if grp and not SECS:
            W('    named, both crossing calls, never live together (same bytes either way unless a preference moves): ' + ' '.join(grp[:14])
              + (' ...(%d)' % len(grp) if len(grp) > 14 else ''))
if not nb: W('  none')

# ----------------------------------------------------- (c) temporaries
W(''); W('== (c) REG rows on compiler temporaries, and the copies their preference comes from ==')
tmpR = collections.defaultdict(list); lost = []
for ra, wi, row in regrows:
    if not insec(ra): continue
    for h, h2, cands, how in row:
        if not cands: lost.append((ra, wi, h, h2, how))
        for p in cands:
            if p not in name_of: tmpR[p].append((ra, h, h2, how))
if not tmpR: W('  none')
for p in sorted(tmpR, key=lambda p: tmpR[p][0][0]):
    rr = collections.Counter((h, h2) for ra, h, h2, how in tmpR[p])
    W('  t%d %s  %s  sections %s' % (p, mode.get(p, '?'), ' '.join('%s->ROM %s x%d' % (rn(a), rn(b), n) for (a, b), n in rr.items()),
                                  ','.join(sorted(set(owner(x[0]) for x in tmpR[p])))))
    W('      %s' % facts(p))
    W('      rows: ' + ' '.join('%08X' % x[0] for x in sorted(set(tmpR[p]))[:10]))
    if p in gpref: W('      preferences after pruning: ' + ' '.join(rn(x) for x in gpref[p]))
    cs = copies.get(p, [])
    for kind, o, uid, dr in cs:
        ro = collections.Counter(x[3] for x in sites.get(o, []))
        W('      %-5s %s %s (ours %s, ROM %s)' % (kind, dr, lab(o), rn(disp.get(o, o if o < 64 else None)),
                                             '/'.join(rn(x) for x in ro) or ('itself' if o < 64 else 'no aligned site')))
    if not cs: W('      no register-to-register copy and no tied first operand: preference only by conflict/priority order')
    # Who could hand this temporary the ROM's register?  A pseudo copied to or
    # from that hard register has a copy preference for it, and passes it on
    # to whatever dies into it or is computed from it (expand_preferences).
    for want in sorted(set(h2 for ra, h, h2, how in tmpR[p])):
        base_ = want - 1 if wide(p) and want % 2 else want
        donors = sorted(set(q for q, cl in copies.items() if q >= 64 and q != p
                            for kind, o, uid, dr in cl if kind == 'copy' and o == base_))
        if not donors: continue
        tied = set(o for kind, o, uid, dr in cs if o >= 64)
        tied_roms = set(x[3] for o in tied for x in sites.get(o, []))
        txt = []
        for q in donors:
            qr = set(x[3] for x in sites.get(q, []))
            star = '*' if (qr & tied_roms) and q not in tied else ''
            txt.append('%s%s(ROM %s)' % (star, lab(q), '/'.join(rn(x) for x in sorted(qr)) or '?'))
        txt.sort(key=lambda t: not t.startswith('*'))
        plain = [t for t in txt if not t.startswith('*')]
        shown = [t for t in txt if t.startswith('*')] + plain[:6]
        W('      copied to/from %s somewhere, so preferring it: %s' % (
            rn(base_), ' '.join(shown) + (' ...(%d more)' % (len(plain) - 6) if len(plain) > 6 else '')))
        if any(t.startswith('*') for t in txt):
            W('      * = same ROM register as the variable this temporary is tied to: the tie may belong to THAT variable')
if lost:
    W('  REG fields that are no pseudo of ours:')
    why = {'reload': 'reload register or spilled pseudo', 'hard': 'hard register written in the RTL (argument/return)',
           'late': 'insn created after local-alloc (reload/dbr copy); no pseudo found on its line', 'line': ''}
    for ra, wi, h, h2, how in lost:
        q = w_k[wi]
        W('      %08X %s->ROM %s  %s   [%s]' % (ra, rn(h), rn(h2), k_text[q] if q is not None else '', why.get(how, how)))

if swaprows:
    W(''); W('== operand order: the ROM has the same registers, permuted ==')
    W('   (the pseudos agree with the ROM at every other site, so this is not allocation.  For a')
    W('    commutative op it is operand order; for a compare/sub/div CHECK THE SOURCE: the operands differ)')
    for ra, wi, row in swaprows:
        if not insec(ra): continue
        q = w_k[wi]
        W('  %08X %-6s line %-5s %-28s %s' % (ra, owner(ra), k_line[q] if q is not None else '?', k_text[q] if q is not None else '',
                                          ' '.join('%s:%s->ROM %s' % ('/'.join(lab(p) for p in cands) or '?', rn(h), rn(h2)) for h, h2, cands, how in row)))

# ------------------------------------------------------ per section
W(''); W('== REG rows per section, by variable (ours -> ROM) ==')
per = collections.defaultdict(lambda: collections.defaultdict(collections.Counter)); tot = collections.Counter()
for ra, wi, row in regrows + swaprows:
    s = owner(ra); tot[s] += 1
    for h, h2, cands, how in row:
        key = '/'.join(sorted(lab(p) for p in cands)) if cands else '(%s)' % how
        per[s][key][(h, h2)] += 1
for s in [n for n, _, _ in RNG]:
    if s not in per or (SECS and s not in SECS): continue
    W('  %-6s %3d rows' % (s, tot[s]))
    for key, c in sorted(per[s].items(), key=lambda kv: -sum(kv[1].values())):
        W('      %-22s %s' % (key, ' '.join('%s->%s x%d' % (rn(a), rn(b), n) for (a, b), n in c.items())))
W('  total REG rows: %d' % cat['REG'])

W(''); W('== what this cannot see ==')
W('  * rows that do not align (REAL/ADD/REM): no pairing, so a variable used only there has no ROM register.')
W('  * a value of the ROM that is an EXPRESSION in our source has no pseudo to name; it shows up under (c)')
W('    as a temporary, or under "no pseudo of ours" when reload made it.')
W('  * a field is attributed to the pseudos OF THAT INSN with that hard register; when two share it the')
W('    site is marked `?` in -v output and counted for both.')
W('  * "never live together" is OUR liveness (flow\'s REG_DEAD notes and block live-in sets from .lreg,')
W('    plus .greg conflict lists); the original\'s may differ where the source does.')
W('  * (b) proves a call-saved register needs an owner, not WHICH one when several fit; two candidates')
W('    that give the same bytes stay undecided.')
W('  * two ROM variables we spell as one are only caught if the ROM has them in different registers.')
W('  * ~NAME@line block-scoped locals are matched by register and nearest line, not by declaration order.')
print('\n'.join(out))
