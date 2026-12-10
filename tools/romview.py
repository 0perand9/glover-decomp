#!/usr/bin/env python3
"""
romview.py -- browse every function in the Glover ROM.

    python3 tools/romview.py [port]       (run from the glover repo root)

notes/func_8016A058/viewer.py builds a side-by-side ROM-vs-built page for one
function.  This is the same idea widened to the whole binary: one program that
indexes every function the linker knows about and serves, for each of them, the
ROM disassembly with resolved branch targets, its callers and callees, and the
C source when it has been decompiled.

Sources of truth, all read-only:
    baserom.z64        the bytes being matched
    build/glover.z64   what we currently build (compared per function)
    build/glover.map   function addresses, sizes and owning object

Run `make` first.  A stale map places functions at the wrong addresses and then
every page is quietly wrong, so the map is sanity-checked at startup against the
addresses encoded in the func_XXXXXXXX names themselves.
"""
import os, re, sys, html, bisect, collections, glob
import http.server, socketserver, urllib.parse
import json, shutil, subprocess, tempfile, threading
import rabbitizer

HERE  = os.path.dirname(os.path.abspath(__file__))
ROOT  = os.path.dirname(HERE)
MAP   = os.path.join(ROOT, 'build', 'glover.map')
BASE  = os.path.join(ROOT, 'baserom.z64')
BUILT = os.path.join(ROOT, 'build', 'glover.z64')
# candidate C written from the browser.  Deliberately NOT notes/func_8016A058 --
# that workspace is hand-maintained and stays untouched.
CAND  = os.path.join(ROOT, 'notes', 'romview')
import glob as _glob
MAKE_ENV = dict(os.environ, PATH=':'.join(sorted(
                 _glob.glob('/nix/store/*-gnumake-4.4.1/bin')
               + _glob.glob('/nix/store/*-mips-unknown-linux-gnu-binutils-2.46/bin')))
               + ':' + os.environ.get('PATH', ''))

# ---------------------------------------------------------------- linker map

def parse_map(path):
    """(segments, text sections, symbols) out of a GNU ld map."""
    txt = open(path, errors='replace').read()

    # output sections carry the vram -> rom translation for their whole range
    segs = []
    for m in re.finditer(r'^(\.\w[\w.]*)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)'
                         r'\s+load address 0x([0-9a-f]+)', txt, re.M):
        v, n, r = int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16)
        if n:
            segs.append((v, v + n, r))
    segs.sort()

    # every input section, by object.  .text gives C-vs-asm provenance and the
    # function ranges; the rest is what a candidate has to be linked against so
    # its own rodata pool lands where the ROM keeps it.
    secs = []
    objsec = collections.defaultdict(dict)
    for m in re.finditer(r'^ (\.[\w.$]+)\s+0x([0-9a-f]{8,16})\s+0x([0-9a-f]+)'
                         r'\s+(\S+)\s*$', txt, re.M):
        sec, a, n, obj = m.group(1), int(m.group(2), 16), int(m.group(3), 16), m.group(4)
        if not n or a < 0x80100000:
            continue
        kind = '.' + sec.lstrip('.').split('.')[0]
        objsec[obj].setdefault(kind, a)
        if kind == '.text':
            secs.append((a, a + n, obj))
    secs.sort()

    # symbol definitions.  splat emits a `<name>.NON_MATCHING` alias beside many
    # symbols; it is the same address and only clutters the index.
    syms = collections.defaultdict(set)
    for m in re.finditer(r'^\s+0x([0-9a-f]{8,16})\s+([A-Za-z_][\w.$]*)\s*$', txt, re.M):
        name = m.group(2)
        if not name.endswith('.NON_MATCHING'):
            syms[int(m.group(1), 16)].add(name)
    return segs, secs, syms, objsec


def strip_comments(s):
    """blank out comments, leaving offsets intact

    src/libultra/io/vimgr.c quotes a #pragma GLOBAL_ASM inside a comment while
    explaining that the function is no longer assembly.  Scanning raw text would
    read that as live and report a decompiled function as not decompiled.
    """
    out, i, n = [], 0, len(s)
    while i < n:
        c = s[i]
        if c == '"' or c == "'":                       # string / char literal
            j = i + 1
            while j < n and s[j] != c:
                j += 2 if s[j] == '\\' else 1
            out.append(s[i:j + 1]); i = j + 1
        elif s.startswith('/*', i):
            j = s.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', s[i:j])); i = j
        elif s.startswith('//', i):
            j = s.find('\n', i)
            j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        else:
            out.append(c); i += 1
    return ''.join(out)


# Symbols cc1 gives internal linkage never reach the linker map, so a map-only
# index runs a static function into its predecessor's extent.  vimgr.c is the
# clear case: osCreateViManager looks 816 bytes long because `static viMgrMain`
# that follows it has no map symbol.  The objects themselves do carry those
# locals, so harvest them and use them as extra boundaries.
SKIP_SYMS = {'gcc2_compiled.', '__gnu_compiled_c'}


def object_symbols(objs):
    """{object: [(offset, name)]} for the text symbols of each object"""
    objs = [o for o in objs if os.path.exists(os.path.join(ROOT, o))]
    out = collections.defaultdict(list)
    if not objs:
        return out
    r = subprocess.run(['mips-unknown-linux-gnu-nm', '-n'] + objs, cwd=ROOT,
                       env=MAKE_ENV, capture_output=True, text=True)
    cur = None
    for ln in r.stdout.splitlines():
        ln = ln.rstrip()
        if not ln:
            continue
        if ln.endswith(':') and not ln.startswith(' '):
            cur = ln[:-1]
            continue
        p = ln.split()
        if len(p) == 3 and p[1] in 'tT' and cur:
            n = p[2]
            if n in SKIP_SYMS or n.endswith('.NON_MATCHING') or n[0] in '$.':
                continue
            out[cur].append((int(p[0], 16), n))
    return out


def global_asm_syms():
    """symbol -> (.c that contains the pragma, .s it pulls in)

    A function inside a decompiled .c is still assembly if it got there through
    #pragma GLOBAL_ASM.  Progress counts those as not-decompiled and so do we.
    """
    out = {}
    pat = re.compile(r'#pragma\s+GLOBAL_ASM\s*\(\s*"([^"]+)"\s*\)')
    for c in (glob.glob(os.path.join(ROOT, 'src', '**', '*.c'), recursive=True) +
              glob.glob(os.path.join(ROOT, 'lib', '**', '*.c'), recursive=True)):
        rel = os.path.relpath(c, ROOT)
        try:
            text = strip_comments(open(c, errors='replace').read())
        except OSError:
            continue
        for m in pat.finditer(text):
            p = m.group(1)
            out[os.path.splitext(os.path.basename(p))[0]] = (rel, p)
    return out

# ------------------------------------------------------------------- C source

def _match_paren(s, i):
    """index of the ')' closing the '(' at s[i], or -1"""
    depth = 0
    while i < len(s):
        if s[i] == '(':
            depth += 1
        elif s[i] == ')':
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def _skip_ws(s, i):
    while i < len(s):
        if s[i].isspace():
            i += 1
        elif s.startswith('/*', i):
            j = s.find('*/', i)
            i = len(s) if j < 0 else j + 2
        elif s.startswith('//', i):
            j = s.find('\n', i)
            i = len(s) if j < 0 else j + 1
        else:
            break
    return i


def find_c_def(text, name):
    """(start, end) of `name`'s definition in `text`, or None.

    Recognises `... name(args) {`.  A call or a prototype has something other
    than '{' after the closing paren, which is what separates them.
    """
    for m in re.finditer(r'\b' + re.escape(name) + r'\s*\(', text):
        op = text.index('(', m.start() + len(name) - 1)
        cl = _match_paren(text, op)
        if cl < 0:
            continue
        b = _skip_ws(text, cl + 1)
        if b >= len(text) or text[b] != '{':
            continue                                  # prototype or call site
        # walk back over the return type / storage class to the previous
        # statement boundary, so the signature is shown whole
        s = m.start()
        while s > 0 and text[s - 1] not in ';}':
            s -= 1
            if text[s] == '\n' and s and text[s - 1] == '\n':
                break
        # then forward over the blank line we may have landed on
        while s < m.start() and text[s] in ' \t\n':
            s += 1
        depth, i = 0, b
        while i < len(text):
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    return s, i + 1
            i += 1
        return s, len(text)
    return None

# --------------------------------------------------------------- disassembly

BRANCH_OPS = {1, 4, 5, 6, 7}

def target(w, va):
    """absolute target of a branch/jump, or None"""
    op = w >> 26
    if op in (2, 3):                                   # j / jal
        return ((va + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
    if op in BRANCH_OPS or (op == 17 and ((w >> 21) & 31) == 8):
        i = w & 0xFFFF
        if i >= 0x8000:
            i -= 0x10000
        return va + 4 + i * 4
    return None


# rabbitizer spells a branch target `. + 4 + (0xN << 2)` and a j/jal target
# `func_XXXXXXXX`; both get replaced by a resolved, clickable address.
TRAIL = re.compile(r'(?:\. \+ 4 \+ \(0x[0-9A-Fa-f]+ (?:&lt;&lt;|<<) 2\)'
                   r'|func_[0-9A-Fa-f]{8})\s*$')

# ------------------------------------------------- diffing a candidate build
# Row classification and the LCS alignment are lifted from
# notes/func_8016A058/viewer.py so a candidate scores the same here as it does
# in that workspace.  `key` is deliberately lossy: it ignores the operands that
# register allocation is free to move, so a misallocated-but-otherwise-right
# instruction aligns with its ROM counterpart instead of desynchronising
# everything below it.
SP, GP, AT = 29, 28, 1
MEM = {32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 46, 49, 53, 55, 57, 61, 63}
IMMOP = {8, 9, 10, 11, 12, 13, 14}
POOLOP = {49, 53, 57, 61, 15, 9, 32, 33, 35, 36, 37}
BR = {2, 3, 4, 5, 6, 7}


def key(w):
    op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
    if op == 0: return (0, w & 0x3F)
    if op == 1: return (1, rt)
    if op in (2, 3): return (op,)
    if op == 15: return (15,)
    if op in (4, 5, 6, 7): return (op,)
    if op == 17: return (17, rs, 0 if rs == 8 else w & 0x3F)
    if op in MEM: return (op,) if rs in (SP, GP, AT) else (op, imm)
    if op in IMMOP: return (op,) if rs in (SP, GP, AT) else (op, imm)
    return (op, imm)


def isbr(w):
    op = w >> 26
    return op in BR or op == 1 or (op == 17 and ((w >> 21) & 31) == 8)


def ispool(a, b):
    """same instruction and registers, different immediate -- for a load off $at
    that is a rodata reference this is the harness parking the pool elsewhere,
    not a defect in the C."""
    return (a >> 16) == (b >> 16) and (a & 0xFFFF) != (b & 0xFFFF) and (a >> 26) in POOLOP


def klass(rw, mw):
    if rw == mw: return 'ok'
    if isbr(rw) and (rw >> 26) == (mw >> 26): return 'bran'
    if ispool(rw, mw): return 'pool'
    return 'regs'


def align(rom, ours):
    """[(cls, vram, romword, ourword)] -- ours is a bare word list"""
    import difflib
    A = [key(w) for _, w in rom]
    B = [key(w) for w in ours]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    rows = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1):
                a, w = rom[i1 + k]
                rows.append((klass(w, ours[j1 + k]), a, w, ours[j1 + k]))
        elif tag == 'delete':
            for k in range(i1, i2):
                rows.append(('miss', rom[k][0], rom[k][1], None))
        elif tag == 'insert':
            a = rom[i1][0] if i1 < len(rom) else rom[-1][0]
            for k in range(j1, j2):
                rows.append(('extra', a, None, ours[k]))
        else:
            for k in range(max(i2 - i1, j2 - j1)):
                rw = rom[i1 + k] if i1 + k < i2 else None
                mw = ours[j1 + k] if j1 + k < j2 else None
                if rw and mw is not None:
                    rows.append((klass(rw[1], mw), rw[0], rw[1], mw))
                elif rw:
                    rows.append(('miss', rw[0], rw[1], None))
                else:
                    rows.append(('extra', rom[min(i2, len(rom) - 1)][0], None, mw))
    return rows


# ------------------------------------------------------------------ the index

class Rom:
    def __init__(self):
        self.base = open(BASE, 'rb').read()
        try:
            self.built = open(BUILT, 'rb').read()
        except OSError:
            self.built = None
        self.segs, self.secs, self.syms, self.objsec = parse_map(MAP)
        self.symaddr = {n: a for a, ns in self.syms.items() for n in ns}
        self.pragma = global_asm_syms()
        self._seg_starts = [s[0] for s in self.segs]
        self._sec_starts = [s[0] for s in self.secs]
        self._build_funcs()
        self._add_static_funcs()
        self._build_xrefs()

    def _add_static_funcs(self):
        """second pass: pull `static` functions out of the objects

        Only inside a stretch already attributed to compiled C.  splat marks
        internal jump targets in its .s with `alabel`, which the assembler makes
        global and nm cannot tell from a real entry point -- func_8016536C alone
        carries two.  Those all sit inside GLOBAL_ASM or whole-asm functions, so
        restricting the harvest to kind 'c' keeps the statics and drops them.
        """
        base_of = {o: a for a, _, o in self.secs}
        extra = collections.defaultdict(set)
        for obj, lst in object_symbols(sorted(base_of)).items():
            base = base_of.get(obj)
            if base is None:
                continue
            for off, n in lst:
                a = base + off
                if a in self.syms:
                    continue
                g = self.at(a)
                if g and g['kind'] == 'c' and a > g['addr']:
                    extra[a].add(n)
        if not extra:
            return
        for a, ns in extra.items():
            self.syms[a] |= ns
            self.symaddr.update({n: a for n in ns})
        self._build_funcs()

    # vram -> file offset
    def off(self, va):
        i = bisect.bisect_right(self._seg_starts, va) - 1
        if i < 0:
            return None
        v0, v1, r0 = self.segs[i]
        return r0 + (va - v0) if v0 <= va < v1 else None

    def section(self, va):
        i = bisect.bisect_right(self._sec_starts, va) - 1
        if i >= 0 and self.secs[i][0] <= va < self.secs[i][1]:
            return self.secs[i]
        return None

    def _build_funcs(self):
        # every symbol that lands inside a .text input section is a function
        raw = []
        for a in sorted(self.syms):
            sec = self.section(a)
            if sec:
                raw.append((a, sorted(self.syms[a]), sec))
        self.funcs = []
        for i, (a, names, sec) in enumerate(raw):
            nxt = raw[i + 1][0] if i + 1 < len(raw) and raw[i + 1][2] is sec else sec[1]
            name = names[0]
            obj = sec[2]
            if obj.startswith('build/src/'):
                cfile = obj[len('build/'):-len('.o')]
                if name in self.pragma:
                    kind, detail = 'pragma', self.pragma[name][1]
                else:
                    kind, detail = 'c', cfile
            else:
                kind, detail = 'asm', obj[len('build/'):-len('.o')]
            self.funcs.append(dict(
                name=name, alias=names[1:], addr=a, size=min(nxt, sec[1]) - a,
                obj=obj, tu=obj[len('build/'):-len('.o')], kind=kind, detail=detail))
        self.funcs.sort(key=lambda f: f['addr'])
        self.starts = [f['addr'] for f in self.funcs]
        self.by_name = {f['name']: f for f in self.funcs}
        for f in self.funcs:
            for a in f['alias']:
                self.by_name.setdefault(a, f)

    def at(self, va):
        i = bisect.bisect_right(self.starts, va) - 1
        if i >= 0 and self.funcs[i]['addr'] <= va < self.funcs[i]['addr'] + self.funcs[i]['size']:
            return self.funcs[i]
        return None

    def words(self, f):
        o = self.off(f['addr'])
        if o is None:
            return []
        b = self.base[o:o + f['size']]
        c = self.built[o:o + f['size']] if self.built else b
        return [(f['addr'] + 4 * i,
                 int.from_bytes(b[4 * i:4 * i + 4], 'big'),
                 int.from_bytes(c[4 * i:4 * i + 4], 'big'))
                for i in range(len(b) // 4)]

    def _build_xrefs(self):
        """who calls whom, over the whole binary"""
        self.callees = collections.defaultdict(list)
        self.callers = collections.defaultdict(list)
        for f in self.funcs:
            o = self.off(f['addr'])
            if o is None:
                continue
            b = self.base[o:o + f['size']]
            seen = set()
            for i in range(len(b) // 4):
                w = int.from_bytes(b[4 * i:4 * i + 4], 'big')
                if w >> 26 != 3:                        # jal only
                    continue
                t = ((f['addr'] + 4 * i + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
                g = self.at(t)
                if g and g['name'] != f['name'] and g['name'] not in seen:
                    seen.add(g['name'])
                    self.callees[f['name']].append(g['name'])
                    self.callers[g['name']].append(f['name'])

    def sanity(self):
        """a stale map is the one failure mode that silently corrupts everything"""
        bad = [f for f in self.funcs
               if re.fullmatch(r'func_[0-9A-F]{8}', f['name'])
               and int(f['name'][5:], 16) != f['addr']]
        return bad

    def c_source(self, f):
        if f['kind'] != 'c':
            return None
        path = os.path.join(ROOT, f['detail'])
        try:
            text = open(path, errors='replace').read()
        except OSError:
            return None
        span = find_c_def(text, f['name'])
        if not span:
            return None
        line = text.count('\n', 0, span[0]) + 1
        return f['detail'], line, text[span[0]:span[1]]

# ---------------------------------------------------------- building a candidate

class BuildError(Exception):
    pass


class Builder:
    """Compile one candidate function with the repo's own toolchain.

    The per-file compiler, optimisation level, fixup_asm flags and assembler
    flags all matter for matching and all live in the Makefile, spread over
    ~110 target-specific overrides and several $(foreach) groups.  Rather than
    reimplement that, we ask make what it would run (`make -n -B <obj>`) and
    replay those exact commands against a copy of the source with the candidate
    substituted in.  New overrides are picked up for free.
    """

    def __init__(self, rom):
        self.rom = rom
        self._cmds = {}
        self.lock = threading.Lock()

    def commands(self, tu):
        """the shell commands make would run to build `tu`'s object"""
        if tu not in self._cmds:
            obj = 'build/' + tu + '.o'
            r = subprocess.run(['make', '-n', '-B', obj], cwd=ROOT, env=MAKE_ENV,
                               capture_output=True, text=True, timeout=120)
            if r.returncode:
                raise BuildError('make -n failed for %s:\n%s' % (obj, r.stderr[-2000:]))
            cmds = [ln.strip() for ln in r.stdout.splitlines()
                    if ln.strip() and not ln.strip().startswith(('#', '@', 'mkdir'))]
            if not cmds:
                raise BuildError('make had no recipe for ' + obj)
            self._cmds[tu] = cmds
        return self._cmds[tu]

    def candidate_tu(self, f, code):
        """the owning .c with `code` standing in for the target function"""
        text = open(os.path.join(ROOT, f['tu']), errors='replace').read()
        if f['kind'] == 'c':
            span = find_c_def(strip_comments(text), f['name'])
            if not span:
                raise BuildError('cannot find %s in %s' % (f['name'], f['tu']))
            return text[:span[0]] + code + text[span[1]:]
        # still assembly: drop the pragma that pulls in its .s, put the C there
        pat = re.compile(r'[ \t]*#pragma\s+GLOBAL_ASM\s*\(\s*"[^"]*/'
                         + re.escape(f['name']) + r'\.s"\s*\)[ \t]*')
        if not pat.search(text):
            raise BuildError('no GLOBAL_ASM pragma for %s in %s' % (f['name'], f['tu']))
        return pat.sub(lambda m: code, text, count=1)

    def linker_syms(self, obj, td):
        """resolve every symbol the candidate leaves undefined

        Real addresses from the linker map where we know them, otherwise the
        address the D_/func_/jtbl_ name itself encodes.  Anything still unknown
        is parked far away so the link completes and the reference is visibly
        wrong rather than silently absent.
        """
        r = subprocess.run(['mips-unknown-linux-gnu-nm', '-u', obj], cwd=td,
                           env=MAKE_ENV, capture_output=True, text=True)
        out = []
        for ln in r.stdout.splitlines():
            n = ln.split()[-1]
            a = self.rom.symaddr.get(n)
            if a is None:
                m = re.fullmatch(r'(?:D_|func_|jtbl_)([0-9A-Fa-f]{8})f?', n)
                a = int(m.group(1), 16) if m else 0x80400000
            out.append('%s = 0x%08X;' % (n, a))
        return '\n'.join(out)

    def build(self, f, code):
        """(our words, log) for the candidate, or raise BuildError"""
        cmds = self.commands(f['tu'])
        stem = os.path.basename(f['tu'])[:-2]              # player.c
        src_rel = f['tu']                                   # src/game/player.c
        build_pfx = 'build/' + f['tu'][:-2] + '.'           # build/src/code_80165340.
        td = tempfile.mkdtemp(prefix='romview-')
        log = []
        try:
            open(os.path.join(td, 'cand.c'), 'w').write(self.candidate_tu(f, code))
            for c in cmds:
                # longest path first: build/src/X.c.o contains src/X.c as a substring
                c = c.replace(build_pfx, td + '/cand.').replace(src_rel, td + '/cand.c')
                r = subprocess.run(c, shell=True, cwd=ROOT, env=MAKE_ENV,
                                   capture_output=True, text=True, timeout=180)
                log.append('$ ' + c)
                if r.stdout.strip(): log.append(r.stdout.strip())
                if r.stderr.strip(): log.append(r.stderr.strip())
                if r.returncode:
                    raise BuildError('\n'.join(log[-40:]))
            obj = os.path.join(td, 'cand.c.o')
            if not os.path.exists(obj):
                raise BuildError('\n'.join(log[-40:]) or 'no object produced')

            # link at the owning section's address so %hi/%lo and jal land right
            base = self.rom.section(f['addr'])[0]
            # Pin each section where the real link puts it.  Without this the
            # candidate's own rodata pool lands just past .text and every
            # constant load reads as a difference -- 20 of cosf's 84 words.
            where = self.rom.objsec.get('build/' + f['tu'] + '.o', {})
            parts = []
            for kind, body in (('.text', '*(.text)'), ('.rodata', '*(.rodata*)'),
                               ('.data', '*(.data*)'), ('.bss', '*(.bss*) *(COMMON)')):
                a = base if kind == '.text' else where.get(kind)
                parts.append(('  . = 0x%08X;\n' % a if a else '') +
                             '  %s : { %s }' % (kind, body))
            ld = os.path.join(td, 'link.ld')
            open(ld, 'w').write('SECTIONS {\n%s\n}\n%s\n'
                                % ('\n'.join(parts), self.linker_syms(obj, td)))
            for c in (['mips-unknown-linux-gnu-ld', '-T', 'link.ld', '--no-check-sections',
                       '-o', 'cand.elf', 'cand.c.o'],
                      ['mips-unknown-linux-gnu-objcopy', '-O', 'binary',
                       '--only-section=.text', 'cand.elf', 'cand.bin']):
                r = subprocess.run(c, cwd=td, env=MAKE_ENV, capture_output=True,
                                   text=True, timeout=120)
                log.append('$ ' + ' '.join(c))
                if r.returncode:
                    raise BuildError('\n'.join(log[-40:]) + '\n' + r.stderr[-2000:])

            # where did our function land, and where does the next symbol start?
            r = subprocess.run(['mips-unknown-linux-gnu-nm', '-n', 'cand.elf'], cwd=td,
                               env=MAKE_ENV, capture_output=True, text=True)
            syms = []
            for ln in r.stdout.splitlines():
                p2 = ln.split()
                if len(p2) == 3 and p2[1].lower() == 't':
                    syms.append((int(p2[0], 16), p2[2]))
            syms.sort()
            mine = next((a for a, n in syms if n == f['name']), None)
            if mine is None:
                raise BuildError('%s is not in the compiled object -- did the '
                                 'candidate define it under a different name?\n\n%s'
                                 % (f['name'], '\n'.join(log[-20:])))
            # cc1 emits gcc2_compiled./__gnu_compiled_c at the function's own
            # address, so the end is the next STRICTLY greater address, not the
            # next entry -- otherwise the slice comes out empty.
            nxt = next((a for a, n in syms if a > mine), None)
            blob = open(os.path.join(td, 'cand.bin'), 'rb').read()
            start = mine - base
            end = min(nxt - base if nxt is not None else len(blob), len(blob))
            chunk = blob[start:end]
            words = [int.from_bytes(chunk[4 * i:4 * i + 4], 'big')
                     for i in range(len(chunk) // 4)]
            # a jr $ra + delay slot tail of padding nops is the assembler's, not ours
            while len(words) > 2 and words[-1] == 0 and words[-2] == 0:
                words.pop()
            return words, '\n'.join(log)
        finally:
            shutil.rmtree(td, ignore_errors=True)


def stub_for(f):
    """a starting point for a function that has no C yet"""
    return ('/* %s  --  0x%X bytes, %d instructions, at %08X\n'
            ' * Replaces: %s\n'
            ' *\n'
            ' * Edit, then compile (ctrl-enter) to score this against the ROM.\n'
            ' */\n'
            'void %s(void) {\n}\n'
            % (f['name'], f['size'], f['size'] // 4, f['addr'],
               f['detail'], f['name']))


def cand_path(name):
    return os.path.join(CAND, name + '.c')


# ----------------------------------------------------------------------- HTML

CSS = """
:root{--bg:#0d1117;--fg:#c9d1d9;--dim:#6e7681;--line:#21262d;
 --row:#161b22;--rowf:#adbac7;
 --c:#7ee787;--asm:#e3b341;--pragma:#f0883e;--diff:#ff7b72;
 --accent:#58a6ff}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);
 font:12px/1.55 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
a{color:var(--accent);text-decoration:none}
a:hover{text-decoration:underline}
header{position:sticky;top:0;z-index:6;background:#010409;border-bottom:1px solid var(--line);
 padding:9px 14px;display:flex;gap:12px;align-items:center;flex-wrap:wrap}
h1{font-size:13px;margin:0;font-weight:600;letter-spacing:.02em}
h1 a{color:var(--fg)}
.pill{padding:2px 8px;border-radius:10px;font-size:11px;border:1px solid var(--line);
 white-space:nowrap}
.pill b{font-weight:600}
.k-c{color:var(--c)}.k-asm{color:var(--asm)}.k-pragma{color:var(--pragma)}
.k-diff{color:var(--diff)}
input,button,select{background:#21262d;color:var(--fg);border:1px solid #30363d;
 border-radius:6px;padding:4px 9px;font:inherit}
input{min-width:220px}
button{cursor:pointer}
button.on{background:#1f6feb;border-color:#1f6feb;color:#fff}
table{border-collapse:collapse;width:100%}
td,th{padding:1px 8px;white-space:pre;vertical-align:top;text-align:left}
tr.hdr td{position:sticky;top:40px;z-index:4;background:#010409;color:#8b949e;
 font-weight:600;padding:6px 8px;border-bottom:1px solid var(--line);
 text-transform:uppercase;letter-spacing:.06em;font-size:10px}
td.a{color:var(--dim);width:88px;text-align:right;user-select:none}
td.h{color:var(--dim);width:76px}
td.n{width:190px}
td.sz{color:var(--dim);width:72px;text-align:right}
td.tu{color:var(--dim)}
tbody tr{background:var(--row)}
tbody tr:nth-child(even){background:#12171e}
tbody tr:hover{background:#1b2230}
tr.diff,tr.diff:nth-child(even){background:#3d1417}
tr.diff td{color:var(--diff)}
tr:target{outline:2px solid #1f6feb;outline-offset:-2px}
tr:target td{background:#0d2d5e !important}
.mark{display:inline-block;width:10px;color:var(--dim)}
/* candidate-vs-ROM row classes, same palette as notes/func_8016A058 */
tbody tr.r-ok{background:#161b22}
tbody tr.r-regs{background:#3d2e00}
tbody tr.r-miss{background:#3d1417}
tbody tr.r-extra{background:#0c2d3a}
tbody tr.r-pool{background:#12161c}
tbody tr.r-bran{background:#1b1330}
tbody tr.r-ok td{color:#7d8590}
tbody tr.r-regs td.d{color:#e3b341}
tbody tr.r-miss td.d{color:#ff7b72}
tbody tr.r-extra td.d{color:#79c0ff}
tbody tr.r-pool td.d{color:#565f6b}
tbody tr.r-bran td.d{color:#a98bdb}
.k-regs{color:#e3b341}.k-miss{color:#ff7b72}.k-extra{color:#79c0ff}
.k-pool{color:#565f6b}.k-bran{color:#a98bdb}.k-ok{color:#7d8590}
textarea#ed{display:block;width:100%;min-height:36vh;resize:vertical;tab-size:4;
 background:#0d1117;color:var(--fg);border:1px solid var(--line);border-radius:6px;
 padding:9px;font:inherit;line-height:1.5;white-space:pre;overflow:auto}
textarea#ed:focus{outline:none;border-color:#1f6feb}
pre.err{background:#3d1417;color:#ffb3ae;border:1px solid #6e2228;border-radius:6px;
 padding:9px;margin:8px 0 0;white-space:pre-wrap;max-height:32vh;overflow:auto}
.row{display:flex;gap:8px;align-items:center;margin-top:8px;flex-wrap:wrap}
.score{display:flex;gap:5px;flex-wrap:wrap;margin-top:8px}
.cap{padding:6px 10px;background:#010409;border-bottom:1px solid var(--line);
 color:#8b949e;font-size:11px}
.bar{display:inline-block;width:90px;height:7px;background:#21262d;border-radius:4px;
 overflow:hidden;vertical-align:middle}
.bar i{display:block;height:100%;background:var(--c)}
/* The function page is a fixed-height two-pane layout: disassembly left,
   source and xrefs right, each scrolling on its own.  `.left` has to be its own
   scroll container for wide rows, which also makes it the containing block for
   the sticky column header -- hence `top:0` there rather than the 40px the
   index uses to clear the page header. */
body.fn{height:100vh;overflow:hidden;display:flex;flex-direction:column}
body.fn header{position:static}
body.fn .split{flex:1 1 auto;min-height:0}
.split{display:flex;align-items:stretch}
.left{flex:1 1 auto;min-width:0;overflow:auto}
.left tr.hdr td{top:0}
.right{flex:0 0 46%;max-width:46%;overflow:auto;
 border-left:1px solid var(--line);padding:10px 14px;background:#0b0f15}
.right h2{font-size:11px;margin:14px 0 6px;color:#8b949e;text-transform:uppercase;
 letter-spacing:.06em;font-weight:600}
.right h2:first-child{margin-top:0}
pre.c{margin:0;white-space:pre;overflow-x:auto;color:#adbac7;
 background:#0d1117;border:1px solid var(--line);border-radius:6px;padding:9px}
ul.x{list-style:none;margin:0;padding:0;columns:2;column-gap:14px}
ul.x li{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.note{color:var(--dim)}
.warn{background:#3d1417;color:#ff7b72;padding:8px 14px;border-bottom:1px solid #6e2228}
"""

FILTER_JS = """
function flt(){
 const q=document.getElementById('q').value.trim().toLowerCase();
 const k=document.querySelector('header button.on').dataset.k;
 let n=0;
 document.querySelectorAll('tbody tr').forEach(r=>{
   const okk = (k==='all') || r.dataset.k===k || (k==='todo'&&r.dataset.k!=='c');
   const okq = !q || r.dataset.s.indexOf(q)>=0;
   const show = okk&&okq; r.style.display=show?'':'none'; if(show)n++;
 });
 document.getElementById('n').textContent=n;
}
function kind(b){
 document.querySelectorAll('header button').forEach(x=>x.classList.remove('on'));
 b.classList.add('on'); flt();
}
addEventListener('keydown',e=>{
 if(e.key==='/'&&document.activeElement.id!=='q'){e.preventDefault();document.getElementById('q').focus();}
});
"""

KIND_LABEL = {'c': 'C', 'asm': 'asm', 'pragma': 'GLOBAL_ASM'}


def page(title, body, extra_js='', cls=''):
    return ('<!doctype html><meta charset=utf-8><title>' + html.escape(title) +
            '</title><style>' + CSS + '</style>'
            '<body' + (' class="%s"' % cls if cls else '') + '>' + body +
            ('<script>' + extra_js + '</script>' if extra_js else ''))


def esc_dis(w, va, rom, self_lo, self_hi):
    """disassembly with the branch/jump target turned into a link"""
    txt = html.escape(str(rabbitizer.Instruction(w, vram=va)))
    t = target(w, va)
    if t is None:
        return txt
    # keep rabbitizer's mnemonic padding so the operand column stays aligned
    txt, n = TRAIL.subn('', txt)
    if not n:
        txt += ' '
    g = rom.at(t)
    if g is None:
        link = '%08X' % t
    elif self_lo <= t < self_hi:
        link = '<a href="#a%08X">%08X</a>' % (t, t)
    elif t == g['addr']:
        link = '<a href="/f/%s">%s</a>' % (g['name'], html.escape(g['name']))
    else:
        link = '<a href="/f/%s#a%08X">%08X</a>' % (g['name'], t, t)
    return txt + link


def initial_code(rom, f):
    """(text, where it came from) for the editor

    A candidate saved from a previous compile wins over the repository source,
    so a half-finished attempt survives a reload.
    """
    try:
        return open(cand_path(f['name']), errors='replace').read(), \
               'your saved candidate (notes/romview/%s.c)' % f['name']
    except OSError:
        pass
    src = rom.c_source(f)
    if src:
        return src[2], '%s:%d' % (src[0], src[1])
    if f['kind'] == 'pragma':
        return stub_for(f), 'a stub -- still GLOBAL_ASM in %s' % rom.pragma[f['name']][0]
    return stub_for(f), 'a stub -- the whole unit is still assembly'


FUNC_JS = """
function $(i){return document.getElementById(i)}
function esc(s){return s.replace(/[&<>]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;'}[c]))}
async function post(u,b){
  const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},
                        body:JSON.stringify(b)});
  return r.json();
}
async function compile(){
  const b=$('cc'), st=$('st');
  b.disabled=true; b.textContent='compiling\u2026';
  st.innerHTML='<span class=note>running the toolchain\u2026</span>';
  try{
    const j=await post('/compile',{name:NAME,code:$('ed').value});
    if(j.ok){ $('pane').innerHTML=j.table;
              st.innerHTML='<div class=score>'+j.score+'</div>'; }
    else    { st.innerHTML='<pre class=err>'+esc(j.error)+'</pre>'; }
  }catch(e){ st.innerHTML='<pre class=err>'+esc(String(e))+'</pre>'; }
  b.disabled=false; b.textContent='compile';
}
async function revert(){
  if(!confirm('Discard your edits and reload the repository source?'))return;
  const j=await post('/revert',{name:NAME});
  if(j.ok){ $('ed').value=j.code;
            $('st').innerHTML='<span class=note>reloaded from '+esc(j.from)+'</span>'; }
}
addEventListener('keydown',e=>{
  if((e.ctrlKey||e.metaKey)&&e.key==='Enter'){e.preventDefault();compile();}
});
$('ed').addEventListener('keydown',e=>{
  if(e.key!=='Tab')return;
  e.preventDefault();
  const t=e.target,a=t.selectionStart,z=t.selectionEnd;
  t.value=t.value.slice(0,a)+'    '+t.value.slice(z);
  t.selectionStart=t.selectionEnd=a+4;
});
"""


MARK = {'ok': '&nbsp;', 'regs': '~', 'miss': '-', 'extra': '+', 'pool': '.', 'bran': '>'}
SCORE_LBL = (('ok', 'exact'), ('regs', 'regs/imm'), ('miss', 'missing'),
             ('extra', 'extra'), ('bran', 'branch len'), ('pool', 'rodata pool'))


def render_score(rows, nrom):
    st = collections.Counter(r[0] for r in rows)
    out = ['<span class="pill k-%s"><b>%d</b> %s</span>' % (k, st[k], lbl)
           for k, lbl in SCORE_LBL if st[k]]
    out.append('<span class=pill><b>%.1f%%</b> of %d exact</span>'
               % (100 * st['ok'] / (nrom or 1), nrom))
    return ''.join(out)


def render_diff(rom, f, rows):
    """the candidate beside the ROM, one row per aligned instruction"""
    lo, hi = f['addr'], f['addr'] + f['size']
    o = ['<div class=cap>ROM vs the candidate you just compiled &mdash; '
         '<b>~</b> regs/imm &nbsp; <b>-</b> missing &nbsp; <b>+</b> extra &nbsp; '
         '<b>&gt;</b> branch length &nbsp; <b>.</b> rodata pool</div>',
         '<table><thead><tr class=hdr><td class=a>vram</td>'
         '<td class=h>ROM</td><td class=d>ROM &mdash; the target</td>'
         '<td class=h>ours</td><td class=d>ours &mdash; compiled</td>'
         '</tr></thead><tbody>']
    for cls, a, rw, mw in rows:
        o.append(
            '<tr class="r-%s" id="a%08X"><td class=a>'
            '<span class=mark>%s</span><a href="#a%08X">%08X</a></td>'
            '<td class=h>%s</td><td class=d>%s</td>'
            '<td class=h>%s</td><td class=d>%s</td></tr>'
            % (cls, a, MARK[cls], a, a,
               '' if rw is None else '%08X' % rw,
               '' if rw is None else esc_dis(rw, a, rom, lo, hi),
               '' if mw is None else '%08X' % mw,
               '' if mw is None else esc_dis(mw, a, rom, lo, hi)))
    o.append('</tbody></table>')
    return ''.join(o)


def render_index(rom):
    tot = collections.Counter()
    per_tu = collections.defaultdict(collections.Counter)
    for f in rom.funcs:
        k = 'c' if f['kind'] == 'c' else 'asm'
        tot[k] += f['size']
        tot['n'] += 1
        per_tu[f['tu']][k] += f['size']
        per_tu[f['tu']]['n'] += 1
    code = tot['c'] + tot['asm'] or 1

    o = ['<header><h1>Glover &middot; every function</h1>',
         '<span class="pill k-c"><b>%s</b> C</span>' % f"{tot['c']:,}",
         '<span class="pill k-asm"><b>%s</b> asm</span>' % f"{tot['asm']:,}",
         '<span class="pill" title="share of .text built from C. `make progress` '
         'quotes a lower figure because its denominator also counts .data and '
         '.rodata."><b>%.2f%%</b> of .text is C</span>' % (100 * tot['c'] / code),
         '<span class="pill"><b id=n>%d</b> of %d shown</span>' % (tot['n'], tot['n']),
         '<span style="flex:1"></span>',
         '<input id=q placeholder="filter  (press /)" oninput="flt()">',
         '<button data-k=all class=on onclick="kind(this)">all</button>',
         '<button data-k=todo onclick="kind(this)">not decompiled</button>',
         '<button data-k=c onclick="kind(this)">C</button>',
         '<button data-k=pragma onclick="kind(this)">GLOBAL_ASM</button>',
         '</header>']

    if rom.built is None:
        o.append('<div class=warn>build/glover.z64 is missing &mdash; '
                 'run <b>make</b> to compare what we build against the ROM.</div>')

    o.append('<table><thead><tr class=hdr><td class=a>vram</td><td class=n>function</td>'
             '<td class=sz>size</td><td class=h>kind</td><td class=tu>translation unit</td>'
             '<td>progress of that unit</td></tr></thead><tbody>')
    for f in rom.funcs:
        c = per_tu[f['tu']]
        frac = c['c'] / (c['c'] + c['asm'] or 1)
        o.append(
            '<tr data-k=%s data-s="%s">'
            '<td class=a>%08X</td>'
            '<td class=n><a href="/f/%s">%s</a></td>'
            '<td class=sz>%d</td>'
            '<td class="h k-%s">%s</td>'
            '<td class=tu>%s</td>'
            '<td><span class=bar><i style="width:%.0f%%"></i></span> '
            '<span class=note>%.0f%% &middot; %d fn</span></td></tr>'
            % (f['kind'], html.escape((f['name'] + ' ' + f['tu']).lower()),
               f['addr'], f['name'], html.escape(f['name']), f['size'],
               f['kind'], KIND_LABEL[f['kind']], html.escape(f['tu']),
               100 * frac, 100 * frac, c['n']))
    o.append('</tbody></table>')
    return page('Glover — every function', ''.join(o), FILTER_JS)


def render_func(rom, f):
    lo, hi = f['addr'], f['addr'] + f['size']
    ws = rom.words(f)
    ndiff = sum(1 for _, a, b in ws if a != b)

    o = ['<header><h1><a href="/">Glover</a> &middot; %s</h1>' % html.escape(f['name']),
         '<span class=pill>%08X&ndash;%08X</span>' % (lo, hi),
         '<span class=pill>%d bytes &middot; %d insn</span>' % (f['size'], len(ws)),
         '<span class="pill k-%s">%s</span>' % (f['kind'], KIND_LABEL[f['kind']])]
    if rom.built is None:
        o.append('<span class="pill note">no build to compare</span>')
    elif ndiff:
        o.append('<span class="pill k-diff"><b>%d</b> words differ from the ROM</span>' % ndiff)
    else:
        o.append('<span class="pill k-c">built bytes match the ROM</span>')
    o.append('<span style="flex:1"></span>')
    i = bisect.bisect_left(rom.starts, f['addr'])
    if i > 0:
        o.append('<a class=pill href="/f/%s">&larr; %s</a>'
                 % (rom.funcs[i - 1]['name'], html.escape(rom.funcs[i - 1]['name'])))
    if i + 1 < len(rom.funcs):
        o.append('<a class=pill href="/f/%s">%s &rarr;</a>'
                 % (rom.funcs[i + 1]['name'], html.escape(rom.funcs[i + 1]['name'])))
    o.append('</header><div class=split><div class=left id=pane><table>')
    o.append('<thead><tr class=hdr><td class=a>vram</td><td class=h>word</td>'
             '<td>ROM &mdash; the target</td>'
             + ('<td class=h>built</td><td>ours</td>' if ndiff else '')
             + '</tr></thead><tbody>')
    for va, rw, bw in ws:
        d = rw != bw
        o.append('<tr id="a%08X"%s><td class=a>'
                 '<span class=mark>%s</span><a href="#a%08X">%08X</a></td>'
                 '<td class=h>%08X</td><td>%s</td>'
                 % (va, ' class=diff' if d else '', '!' if d else '&nbsp;',
                    va, va, rw, esc_dis(rw, va, rom, lo, hi)))
        if ndiff:
            o.append('<td class=h>%s</td><td>%s</td>'
                     % ('' if not d else '%08X' % bw,
                        '' if not d else esc_dis(bw, va, rom, lo, hi)))
        o.append('</tr>')
    o.append('</tbody></table></div><div class=right>')

    code, origin = initial_code(rom, f)
    o.append('<h2>C &mdash; %s</h2>' % html.escape(origin))
    o.append('<textarea id=ed spellcheck=false>%s</textarea>' % html.escape(code))
    o.append('<div class=row><button id=cc onclick="compile()">compile</button>'
             '<button onclick="revert()">revert</button>'
             '<span class=note>ctrl-enter compiles &middot; edits are kept in '
             'notes/romview/</span></div>')
    o.append('<div id=st></div>')

    for h, names in (('calls', rom.callees.get(f['name'], [])),
                     ('called by', rom.callers.get(f['name'], []))):
        o.append('<h2>%s (%d)</h2>' % (h, len(names)))
        if not names:
            o.append('<p class=note>none</p>')
        else:
            o.append('<ul class=x>' + ''.join(
                '<li><a href="/f/%s" class="k-%s">%s</a></li>'
                % (n, rom.by_name[n]['kind'], html.escape(n)) for n in sorted(names)) + '</ul>')

    o.append('<h2>unit</h2><p class=note>%s</p>' % html.escape(f['tu']))
    o.append('</div></div>')
    return page(f['name'] + ' — Glover', ''.join(o),
                'var NAME=%s;\n' % json.dumps(f['name']) + FUNC_JS, cls='fn')

# ---------------------------------------------------------------------- serve

class Handler(http.server.BaseHTTPRequestHandler):
    rom = None
    builder = None

    def log_message(self, *a):
        pass

    def send_json(self, obj, code=200):
        b = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_POST(self):
        path = urllib.parse.urlparse(self.path).path
        try:
            n = int(self.headers.get('Content-Length') or 0)
            req = json.loads(self.rfile.read(n) or b'{}')
        except (ValueError, TypeError):
            return self.send_json({'ok': False, 'error': 'malformed request'}, 400)
        f = self.rom.by_name.get(req.get('name', ''))
        if not f:
            return self.send_json({'ok': False, 'error': 'unknown function'}, 404)

        if path == '/revert':
            try:
                os.remove(cand_path(f['name']))
            except OSError:
                pass
            code, origin = initial_code(self.rom, f)
            return self.send_json({'ok': True, 'code': code, 'from': origin})

        if path == '/compile':
            code = req.get('code', '')
            try:
                os.makedirs(CAND, exist_ok=True)
                open(cand_path(f['name']), 'w').write(code)
            except OSError as e:
                return self.send_json({'ok': False, 'error': 'cannot save: %s' % e})
            # one build at a time: they share the repo's build/ intermediates
            with self.builder.lock:
                try:
                    words, _log = self.builder.build(f, code)
                except BuildError as e:
                    return self.send_json({'ok': False, 'error': str(e)})
                except subprocess.TimeoutExpired:
                    return self.send_json({'ok': False, 'error': 'the toolchain timed out'})
                except Exception as e:                       # noqa: BLE001
                    return self.send_json({'ok': False, 'error': repr(e)})
            rw = [(va, w) for va, w, _ in self.rom.words(f)]
            rows = align(rw, words)
            return self.send_json({'ok': True,
                                   'table': render_diff(self.rom, f, rows),
                                   'score': render_score(rows, len(rw))})

        self.send_json({'ok': False, 'error': 'no such endpoint'}, 404)

    def send(self, body, code=200):
        b = body.encode()
        self.send_response(code)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Content-Length', str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def do_GET(self):
        p = urllib.parse.urlparse(self.path).path
        rom = self.rom
        if p == '/':
            return self.send(render_index(rom))
        if p.startswith('/f/'):
            name = urllib.parse.unquote(p[3:])
            f = rom.by_name.get(name)
            if f:
                return self.send(render_func(rom, f))
        if p.startswith('/a/'):                        # jump to whatever holds an address
            try:
                va = int(p[3:], 16)
            except ValueError:
                va = None
            f = rom.at(va) if va is not None else None
            if f:
                self.send_response(302)
                self.send_header('Location', '/f/%s#a%08X' % (f['name'], va))
                self.end_headers()
                return
        self.send(page('not found',
                       '<header><h1><a href="/">Glover</a> &middot; not found</h1></header>'
                       '<p class=note style="padding:14px">No such function. '
                       '<a href="/">Back to the index.</a></p>'), 404)


class Server(socketserver.ThreadingTCPServer):
    daemon_threads = True
    allow_reuse_address = True


def main():
    os.chdir(ROOT)
    for p in (BASE, MAP):
        if not os.path.exists(p):
            sys.exit('missing %s -- run `make` from the repo root first' % p)
    rom = Rom()
    bad = rom.sanity()
    if bad:
        print('WARNING: %d of %d func_XXXXXXXX symbols are not at the address their\n'
              '         name encodes (e.g. %s is linked at %08X).  build/glover.map is\n'
              '         stale or from a broken build -- run `make` and restart.\n'
              % (len(bad), len(rom.funcs), bad[0]['name'], bad[0]['addr']))
    n_c = sum(1 for f in rom.funcs if f['kind'] == 'c')
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8766
    Handler.rom = rom
    Handler.builder = Builder(rom)
    print('  %d functions   %d decompiled   %d still assembly'
          % (len(rom.funcs), n_c, len(rom.funcs) - n_c))
    print('  edit + compile is live; candidates are kept in notes/romview/')
    print('\n  http://localhost:%d\n' % port, flush=True)
    Server(('127.0.0.1', port), Handler).serve_forever()


if __name__ == '__main__':
    main()
