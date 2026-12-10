#!/usr/bin/env python3
"""
Inventory of the integer literals the game's C still spells as bare numbers
where the value is a kind, state, mode, id, flag or index.

It reuses notes/reconcile/inventory.py's preprocessing, parsing and expression
typing, and records every integer literal used as

  case      a `case` label (slot: the switch expression)
  cmp       an operand of == != < > <= >= against an lvalue or a call
  assign    the right side of `=` to an lvalue (also an initialiser of a local)
  arith     the right side of += -= *= /= ... (recorded, ranked as tuning)
  mask      an operand of & | ^ (or ~lit) against an lvalue, or of &= |= ^=
  index     a literal subscript into a named table (slot: the table)
  arg       an argument of a call (slot: callee#position)

Each lvalue is normalised to a "slot": a global (`gBallKind`), a struct
member (`BallState.kind`), an element of a table (`gPlayerStats[]`), a
function parameter (`playerSetState#0`), a call's result (`randInt()`), or a
local whose every assignment comes from one slot (best effort; else the local
stays `fn:name` and is not ranked).

A literal that came out of a macro (its digits are not on the source line)
is not a magic number: when an UPPER_CASE #define on that line has the value,
that is a *named* use, and so is an enum constant in the AST. Named uses link
a slot to the constant set (enum, or block of #defines in one header) it
draws from; MANUAL_LINKS adds the links the code does not yet show.

Run from the repository root:

    nix-shell shell.nix --run "nix-shell -p 'python3.withPackages(p: [p.pycparser])' \\
        --run 'python3 tools/magic.py'"

Writes notes/magic/slots.md (every ranked slot with its values, sites and
constant set), notes/magic/sections.md (the mechanical tables of
notes/MAGIC.md: A, C, D) and, with --json, the raw sites.
"""
import argparse
import collections
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
import inventory as INV  # noqa: E402
from pycparser import c_ast  # noqa: E402

OUT = os.path.join(ROOT, "notes", "magic")

GROUPS = {
    "A": "main sched prof jalloc lzss crc maths input savegame debug memmap libsn sound audioinit sfxdata "
         "audiomgr sequencer synth audiomgr draw texbank objbank anim camera light shadow water particle "
         "acostab atantab",
    "B": "player actor collide ball nme nmeai nmetype bullet landload platform collect puzzle wind spike "
         "worldobj levplat",
    "C": "game levelcode cameo cheat menu slotsel title records options namescr screen text messages",
}
GROUP_OF = {s: g for g, ss in GROUPS.items() for s in ss.split()}

# Links the code does not show by a named use of its own: slot -> constant set.
# A constant set is spelled by its prefix (see families()).
MANUAL_LINKS = {
    "playerSetState#0": "PLAYER_STATE_",
    "playerCanEnterState#0": "PLAYER_STATE_",
    "ActStats.state": "PLAYER_STATE_",
    "ActStats.prevState": "PLAYER_STATE_",
    "levelExitRequest#0": "EXIT_",
    "BallState.state": "BALL_STATE_",
    "gPlayerStats[22]": "POWERUP_",     # PSTAT_POTION
    "gPlayerStats[23]": "POWERUP_",     # PSTAT_CAST
    "gPlayerStats[24]": "POWERUP_",     # copied from PSTAT_POTION with [23]
    "actorSteerAngle#1": "STEER_",
    "ActBeh.steer[]": "STEER_",
    "ActBeh.steer[1]": "STEER_",
    "Plane.surf": "SURF_",
    "Poly.surf": "SURF_",
    "D_80000300": "OS_TV_",             # osTvType
    # constant subscripts: the table's index set
    "gPlayerStats[idx]": "PSTAT_",
    "Pad.pressed[idx]": "PAD_",
    "Pad.down[idx]": "PAD_",
    "Pad.sincePressed[idx]": "PAD_",
    "Pad.ignore[idx]": "PAD_",
    "Pad.downPrev[idx]": "PAD_",
    "Pad.stateFrames[idx]": "PAD_",
    "Pad.prevStateFrames[idx]": "PAD_",
}

# Free-standing names of a member (linker_scripts/hardcoded_syms.txt): one slot.
ALIASES = {
    "gBallKind": "BallState.kind",   # gBallKind = gBallState + 0x1F
}

# Parameters and members that carry a quantity (a size, a position, a colour,
# a volume, a range, a time): their literals are tuning or geometry, section E
# of notes/MAGIC.md, not names. A slot whose type is float is E by its type.
QUANTITY = set("""
randInt#0 randInt#1 memcpy#2 bzero#1 memset#2 jalloc#0 jallocStatic#0 sineWave#1 sineWave#2
textPrint#0 textPrint#1 textPrint#2 textPrint#3 textPrint#4 textPrint#5
sfxPlay#1 sfxPlay#2 sfxPlay#3 sfxPlayAt#2 sfxPlayAt#3 sndStartSound#1 sndStartSound#2
""".split())

# A member or parameter so named carries a quantity.
QUANTITY_NAME = re.compile(
    r"^(r|g|b|a|red|green|blue|alpha\w*|x|y|z|w|h|dx|dy|dz|width|height|scale\w*|size|len|length|n|"
    r"vol|volume|pan|pitch|speed|dist\w*|radius|angle|amp\w*|phase|rate|step)$|"
    r"(Timer|Time|Frames|Tick|Count|Delay|Alpha|Scale|Size|Speed|Dist|Countdown|Wait)$|"
    r"^(timer|time|frames|tick|countdown|wait|delay|cooldown|pause|health)", re.I)

# The sound id's parameter of each function that takes one.
SOUND_ARGS = ("sfxPlay#0", "sfxPlayAt#0", "sndStartSound#0", "sndStartSoundBank#1", "sfxSlotStart#1",
              "garibCollected#2")

NUM_TOK = re.compile(r'(?<![\w.])(0[xX][0-9a-fA-F]+|\d+)[uUlL]*(?![\w.])')
IDENT = re.compile(r'\b[A-Z][A-Z0-9_]*[A-Z0-9]\b')


def parse_int(s):
    s = s.rstrip("uUlL")
    if s.lower().startswith("0x"):
        return int(s, 16)
    if len(s) > 1 and s.startswith("0"):
        try:
            return int(s, 8)
        except ValueError:      # "09" in a comment or a name
            return None
    return int(s)


# --------------------------------------------------------------------------
# the constant sets: enums (from the parser) and blocks of #defines

class Const:
    def __init__(self, name, value, family, origin):
        self.name, self.value, self.family, self.origin = name, value, family, origin


def common_prefix(names):
    if not names:
        return ""
    p = os.path.commonprefix(names)
    if len(names) == 1:
        p = names[0]
        return p[:p.rfind("_") + 1] if "_" in p else p
    return p[:p.rfind("_") + 1] if "_" in p else p


def safe_eval(expr, known):
    expr = re.sub(r'/\*.*?\*/', '', expr).strip()
    expr = re.sub(r'(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b', r'\1', expr)
    expr = re.sub(r'\(\s*(?:s32|u32|s16|u16|u8|s8|int|unsigned int|unsigned)\s*\)', '', expr)
    if not expr or not re.fullmatch(r'[\w\s()+\-*|&<>~^]+', expr):
        return None

    def sub(m):
        w = m.group(0)
        if re.fullmatch(r'0[xX][0-9a-fA-F]+|\d+', w):
            return str(parse_int(w))
        if w in known:
            return str(known[w])
        raise KeyError(w)
    try:
        e = re.sub(r'\b\w+\b', sub, expr)
        return int(eval(e, {"__builtins__": {}}))
    except Exception:
        return None


def scan_defines(paths, consts, enum_names):
    """#define NAME value, grouped into blocks of consecutive lines; a block's
    family is its names' common prefix."""
    known = {}
    for path in paths:
        rel = os.path.relpath(path, ROOT)
        block = []
        blocks = []
        for i, ln in enumerate(open(path, errors="replace")):
            m = re.match(r'\s*#\s*define\s+([A-Z][A-Z0-9_]*)\s+(.+?)\s*(?:/[*/].*)?$', ln)
            if m and not ln.rstrip().endswith("\\"):
                v = safe_eval(m.group(2), known)
                if v is not None:
                    known[m.group(1)] = v
                    block.append((m.group(1), v, "%s:%d" % (rel, i + 1)))
                    continue
            if block:
                blocks.append(block)
                block = []
        if block:
            blocks.append(block)
        for b in blocks:
            # split a block whose names do not share a prefix
            groups = collections.OrderedDict()
            for name, v, org in b:
                key = name.split("_")[0]
                groups.setdefault(key, []).append((name, v, org))
            for g in groups.values():
                fam = common_prefix([n for n, _, _ in g]) or g[0][0]
                for name, v, org in g:
                    if name not in enum_names:
                        consts.setdefault(name, Const(name, v, fam, org))
    return known


# --------------------------------------------------------------------------
# the walk

class Site:
    __slots__ = ("slot", "kind", "value", "op", "file", "line", "fn", "named", "text", "flt", "ty")

    def __init__(self, **kw):
        for k in self.__slots__:
            setattr(self, k, kw.get(k))


class MagicTU(INV.TU):
    enum_family = {}      # constant -> (family prefix, origin), shared across TUs

    def __init__(self, path):
        super().__init__(path)
        self.types = {}
        self.sites = []
        self.switch = []
        self.params = []
        self.local_src = collections.defaultdict(set)
        self.fn_sites = []

    # enum membership
    def ctype(self, n):
        t = super().ctype(n)
        if isinstance(n, c_ast.Enum) and n.values:
            names = [e.name for e in n.values.enumerators]
            fam = common_prefix(names) if len(names) > 1 else names[0]
            org = self.origin(n)
            for e in names:
                MagicTU.enum_family.setdefault(e, (fam, org, n.name))
        return t

    def do_funcdef(self, n):
        t = self.ctype(n.decl.type)
        self.params = list(t.pnames) if isinstance(t, INV.Fn) else []
        self.local_src = collections.defaultdict(set)
        self.fn_sites = []
        super().do_funcdef(n)
        fn = n.decl.name
        # a local whose assignments all come from one slot takes that slot
        for s in self.fn_sites:
            if isinstance(s.slot, tuple):
                srcs = self.local_src.get(s.slot[1], set())
                if len(srcs) == 1 and None not in srcs:
                    s.slot = next(iter(srcs)) + "~"
                else:
                    s.slot = "%s:%s" % (fn, s.slot[1])
        self.sites += self.fn_sites
        self.params = []

    def do_decl(self, n, scope, local_scope=None, scopes=None):
        r = super().do_decl(n, scope, local_scope, scopes)
        if scope is not None and n.name and n.init is not None and not isinstance(n.init, c_ast.InitList):
            sl = self.slot(n.init, scopes or [local_scope])
            self.local_src[n.name].add(sl if isinstance(sl, str) else None)
            lit = self.literal(n.init)
            if lit is not None:
                self.add(("local", n.name), "assign", lit, n.init, "=")
        return r

    # slots
    def where(self, name, scopes):
        for i in range(len(scopes) - 1, -1, -1):
            if name in scopes[i]:
                return "param" if i == 0 and self.cur else "local"
        d = self.file_syms.get(name)
        if d is not None:
            return "fn" if d.kind in ("fn", "fndef") else "global"
        return None

    def slot(self, n, scopes):
        if isinstance(n, c_ast.Cast):
            return self.slot(n.expr, scopes)
        if isinstance(n, c_ast.ID):
            if n.name in ALIASES and self.where(n.name, scopes) == "global":
                return ALIASES[n.name]
            w = self.where(n.name, scopes)
            if w == "param":
                if n.name in self.params:
                    return "%s#%d" % (self.cur, self.params.index(n.name))
                return ("local", n.name)
            if w == "local":
                return ("local", n.name)
            if w == "global":
                return n.name
            return None
        if isinstance(n, c_ast.StructRef):
            bt = self.types.get(id(n.name))
            rec = self.rec_of(bt, n.type == "->")
            if rec is None:
                return "?." + n.field.name
            return "%s.%s" % (rec.name.replace("struct ", ""), n.field.name)
        if isinstance(n, c_ast.ArrayRef):
            b = self.slot(n.name, scopes)
            if isinstance(b, str):
                # a constant subscript is part of the slot: gPlayerStats[3]
                # (PSTAT_HEALTH) is not gPlayerStats[22] (PSTAT_POTION)
                k = self.const(n.subscript)
                if k is not None and isinstance(n.name, (c_ast.ID, c_ast.StructRef)):
                    return "%s[%d]" % (b, k)
                return b + "[]"
            return None
        if isinstance(n, c_ast.UnaryOp) and n.op == "*":
            b = self.slot(n.expr, scopes)
            return b + "*" if isinstance(b, str) else None
        if isinstance(n, c_ast.UnaryOp) and n.op in ("p++", "p--", "++", "--"):
            return self.slot(n.expr, scopes)
        if isinstance(n, c_ast.FuncCall) and isinstance(n.name, c_ast.ID):
            return n.name.name + "()"
        if isinstance(n, c_ast.Assignment):
            return self.slot(n.lvalue, scopes)
        return None

    # literals
    def literal(self, n, flt=False):
        """-> (value, [token values], is_float) for an int literal expression
        (constants and operators only), else None."""
        if isinstance(n, c_ast.Constant):
            if n.type in ("float", "double", "long double"):
                if not flt:
                    return None
                try:
                    return (float(n.value.rstrip("fFlL")), [], True)
                except ValueError:
                    return None
            if n.type in ("char", "string"):
                return None
            v = self.const(n)
            return None if v is None else (v, [v], False)
        if isinstance(n, c_ast.Cast):
            return self.literal(n.expr, flt)
        if isinstance(n, c_ast.UnaryOp) and n.op in ("-", "~", "+"):
            r = self.literal(n.expr, flt)
            if r is None:
                return None
            v, toks, f = r
            if f:
                return (-v if n.op == "-" else v, toks, f)
            return ({"-": -v, "~": ~v, "+": v}[n.op], toks, f)
        if isinstance(n, c_ast.BinaryOp) and n.op in ("<<", "|", "+", "-", "*", ">>", "&"):
            a, b = self.literal(n.left), self.literal(n.right)
            if a is None or b is None:
                return None
            v = self.const(n)
            return None if v is None else (v, a[1] + b[1], False)
        return None

    def named(self, n):
        """An enum constant (or a cast of one) -> its name."""
        while isinstance(n, c_ast.Cast):
            n = n.expr
        if isinstance(n, c_ast.UnaryOp) and n.op in ("-", "~"):
            return self.named(n.expr)
        if isinstance(n, c_ast.ID) and n.name in self.enums:
            return n.name
        return None

    def tyclass(self, t):
        while isinstance(t, INV.Arr):
            t = t.of
        if isinstance(t, INV.Prim):
            return "f" if t.kind in ("f32", "f64") else "i"
        if isinstance(t, (INV.Ptr, INV.Fn)):
            return "p"
        return None

    def add(self, sl, kind, lit, node, op, scopes=None, ty=None):
        if sl is None:
            return
        v, toks, flt = lit
        c = node.coord
        f, ln = (c.file, c.line) if c else ("?", 0)
        text = SRC.line(f, ln)
        named = None
        if not flt:
            have = [parse_int(t) for t in NUM_TOK.findall(text)]
            if not all(t in have for t in toks):
                # the digits are not on the line: a macro's
                for idn in IDENT.findall(text):
                    cn = CONSTS.get(idn)
                    if cn is not None and (cn.value == v or cn.value == -v or cn.value == ~v):
                        named = idn
                        break
                if named is None:
                    named = "<macro>"
        s = Site(slot=sl, kind=kind, value=v, op=op, file=f, line=ln, fn=self.cur, named=named,
                 text=text.strip(), flt=flt, ty=ty)
        (self.fn_sites if self.cur else self.sites).append(s)

    def add_named(self, sl, kind, name, node, op):
        if sl is None:
            return
        c = node.coord
        s = Site(slot=sl, kind=kind, value=self.enums.get(name), op=op, file=c.file if c else "?",
                 line=c.line if c else 0, fn=self.cur, named=name, text="", flt=False)
        (self.fn_sites if self.cur else self.sites).append(s)

    def pair(self, lv, other, kind, op, scopes, node):
        sl = self.slot(lv, scopes)
        if sl is None:
            return
        nm = self.named(other)
        if nm:
            self.add_named(sl, kind, nm, other, op)
            return
        lit = self.literal(other, flt=kind in ("cmp", "assign", "arith"))
        if lit is not None:
            if kind == "mask" and isinstance(other, c_ast.UnaryOp) and other.op == "~":
                lit = (~lit[0], lit[1], lit[2])
                op = op + "~"
            self.add(sl, kind, lit, other, op, scopes, self.tyclass(self.types.get(id(lv))))

    # statements: switch / case
    def stmt(self, n, scopes):
        if isinstance(n, c_ast.Switch):
            self.expr(n.cond, scopes)
            self.switch.append(self.slot(n.cond, scopes))
            self.stmt(n.stmt, scopes)
            self.switch.pop()
            return
        if isinstance(n, c_ast.Case):
            sl = self.switch[-1] if self.switch else None
            nm = self.named(n.expr)
            if nm:
                self.add_named(sl, "case", nm, n.expr, "case")
            else:
                lit = self.literal(n.expr)
                if lit is not None:
                    self.add(sl, "case", lit, n.expr, "case")
        return super().stmt(n, scopes)

    def _expr(self, n, scopes):
        t = super()._expr(n, scopes)
        if n is None:
            return t
        self.types[id(n)] = t
        if isinstance(n, c_ast.BinaryOp):
            if n.op in ("==", "!=", "<", ">", "<=", ">="):
                for a, b in ((n.left, n.right), (n.right, n.left)):
                    if self.literal(b, True) is not None or self.named(b):
                        if self.literal(a, True) is None:
                            self.pair(a, b, "cmp", n.op, scopes, n)
                        break
            elif n.op in ("&", "|", "^"):
                for a, b in ((n.left, n.right), (n.right, n.left)):
                    if self.literal(b) is not None or self.named(b):
                        if self.literal(a) is None:
                            self.pair(a, b, "mask", n.op, scopes, n)
                        break
        elif isinstance(n, c_ast.Assignment):
            if n.op == "=":
                sl = self.slot(n.lvalue, scopes)
                if isinstance(sl, tuple):
                    rs = self.slot(n.rvalue, scopes)
                    self.local_src[sl[1]].add(rs if isinstance(rs, str) else None)
                    if self.literal(n.rvalue, True) is None and not self.named(n.rvalue):
                        return t
                self.pair(n.lvalue, n.rvalue, "assign", "=", scopes, n)
            elif n.op in ("&=", "|=", "^="):
                self.pair(n.lvalue, n.rvalue, "mask", n.op, scopes, n)
            else:
                self.pair(n.lvalue, n.rvalue, "arith", n.op, scopes, n)
        elif isinstance(n, c_ast.ArrayRef):
            base = n.name
            if isinstance(base, (c_ast.ID, c_ast.StructRef)):
                sl = self.slot(base, scopes)
                if isinstance(sl, str):
                    nm = self.named(n.subscript)
                    if nm:
                        self.add_named(sl, "index", nm, n.subscript, "[]")
                    else:
                        lit = self.literal(n.subscript)
                        if lit is not None:
                            self.add(sl, "index", lit, n.subscript, "[]")
        elif isinstance(n, c_ast.FuncCall) and isinstance(n.name, c_ast.ID) and n.args:
            for i, a in enumerate(n.args.exprs):
                sl = "%s#%d" % (n.name.name, i)
                nm = self.named(a)
                if nm:
                    self.add_named(sl, "arg", nm, a, "arg")
                    continue
                lit = self.literal(a, True)
                if lit is not None:
                    ft = self.lookup(n.name.name, scopes)
                    ty = None
                    if isinstance(ft, INV.Fn) and ft.params and i < len(ft.params):
                        ty = self.tyclass(ft.params[i])
                    self.add(sl, "arg", lit, a, "arg", ty=ty)
        return t


class Src:
    def __init__(self):
        self.cache = {}

    def line(self, f, ln):
        if f not in self.cache:
            p = os.path.join(ROOT, f)
            self.cache[f] = open(p, errors="replace").read().split("\n") if os.path.exists(p) else []
        lines = self.cache[f]
        return lines[ln - 1] if 0 < ln <= len(lines) else ""


SRC = Src()
CONSTS = {}


def load(path):
    txt, pragmas = INV.preprocess(path)
    txt = INV.fix_text(txt)
    ast = INV.CParser().parse(txt, path)
    tu = MagicTU(path)
    tu.cur = None
    tu.run(ast)
    return tu


# --------------------------------------------------------------------------
# owners

# Where headers live (notes/LIBRARIES.md): the game's include/, the public
# include/ of libultra, libsn and the audio driver, and the audio driver's
# private headers beside its sources. libultra's private headers are not
# owners, as before the libraries moved.
HEADER_DIRS = ("include/", "lib/libultra/include/", "lib/libsn/include/",
               "lib/audiodrv/include/", "lib/audiodrv/src/")


def is_header(path):
    return path.startswith(HEADER_DIRS) and path.endswith(".h")


def header_owner(tus):
    """slot base -> owning header (or file) path."""
    glob_hdr, fn_file, rec_org = {}, {}, {}
    for tu in tus:
        for d in tu.decls:
            org = d.origin.split(":")[0]
            if d.kind == "obj" and d.scope is None:
                if is_header(org):
                    glob_hdr[d.name] = org
                elif d.storage == "static":
                    glob_hdr.setdefault(d.name, org + " (static)")
                elif d.storage != "extern":
                    glob_hdr.setdefault(d.name, org)
            elif d.kind == "fndef":
                fn_file.setdefault(d.name, org)
        for r in tu.recs:
            for nm in r.names + ([r.tag] if r.tag else []):
                o = r.origin.split(":")[0]
                if nm not in rec_org or is_header(o):
                    rec_org[nm] = o
    return glob_hdr, fn_file, rec_org


def module_header(path):
    stem = os.path.splitext(os.path.basename(path))[0]
    if is_header(path):
        return path
    for d in HEADER_DIRS:
        h = "%s%s.h" % (d, stem)
        if os.path.exists(os.path.join(ROOT, h)):
            return h
    return path


def owner_of(slot, owners):
    glob_hdr, fn_file, rec_org = owners
    base = re.sub(r"\[-?\d*\]", "", slot.rstrip("~*"))
    if "#" in base or base.endswith("()"):
        fn = base.split("#")[0].rstrip("()")
        f = fn_file.get(fn)
        if f is None:
            return "sdk/asm"
        return module_header(f)
    if "." in base:
        rec = base.split(".")[0]
        o = rec_org.get(rec)
        return o or "?"
    o = glob_hdr.get(base)
    if o and o.endswith(" (static)"):
        return o[:-len(" (static)")]
    return module_header(o) if o else "?"


def group_of(path):
    stem = os.path.splitext(os.path.basename(path))[0]
    return GROUP_OF.get(stem, "-")


# --------------------------------------------------------------------------
# report

class Families(dict):
    """prefix -> [Const]; a prefix that is no block's family (a MANUAL_LINKS
    spelling) collects every constant it begins."""

    def get(self, f, default=None):
        if f in self:
            return self[f]
        cs = [c for c in CONSTS.values() if c.name.startswith(f)]
        self[f] = cs
        return cs


def families():
    fam = Families()
    for c in CONSTS.values():
        fam.setdefault(c.family, []).append(c)
    return fam


def linkable(name):
    """A constant that names a value: not a count, bound or size, not an
    address-placeholder (NME_X3)."""
    return not re.search(r"(_COUNT|_MAX|_LEN|_SLOTS|_STEPS|_ITEMS|_BUTTONS|_X\d+)$", name)


def decompose(v, consts):
    """A mask value as an OR of single-bit constants of the set, else None."""
    if not isinstance(v, int) or v <= 0:
        return None
    v &= 0xFFFFFFFF
    bits = {c.value: c.name for c in consts if isinstance(c.value, int) and c.value > 0
            and c.value & (c.value - 1) == 0 and linkable(c.name)}
    if len(bits) < 2:
        return None
    out = []
    for b in range(32):
        if v & (1 << b):
            if (1 << b) not in bits:
                return None
            out.append(bits[1 << b])
    return " | ".join(out)


def slot_leaf(slot, pnames):
    """The member or parameter name a slot ends in, for QUANTITY_NAME."""
    b = re.sub(r"\[-?\d*\]", "", slot.rstrip("~*"))
    if "#" in b:
        fn, i = b.split("#")
        ps = pnames.get(fn, [])
        i = int(i)
        return (ps[i] or "") if i < len(ps) else ""
    if b.endswith("()"):
        return ""
    return b.split(".")[-1]


def slot_key(s):
    return s.slot.rstrip("~")


def is_local(slot):
    return ":" in slot and "#" not in slot


def fmt(v):
    if isinstance(v, float):
        return repr(v)
    return ("0x%X" % v if v > 9 else str(v)) if v >= 0 else ("-0x%X" % -v if v < -9 else str(v))


def run(args):
    files = sorted(INV.GF.game_files())
    files = [f for f in files if f.startswith(("src/game/", "lib/audiodrv/", "lib/libsn/"))]
    tus = []
    for f in files:
        tus.append(load(f))
    # the constant sets
    for name, (fam, org, tag) in MagicTU.enum_family.items():
        v = None
        for tu in tus:
            if name in tu.enums:
                v = tu.enums[name]
                break
        CONSTS[name] = Const(name, v, fam, org)
    hdrs = sorted(glob.glob(os.path.join(ROOT, "include", "*.h")) + glob.glob(os.path.join(ROOT, "lib", "libultra", "include", "PR", "*.h")) +
                  glob.glob(os.path.join(ROOT, "lib", "audiodrv", "include", "*.h")) + glob.glob(os.path.join(ROOT, "lib", "libsn", "include", "*.h")))
    scan_defines(hdrs + [os.path.join(ROOT, f) for f in files], CONSTS, set(MagicTU.enum_family))
    # second pass: the macro check needs CONSTS
    tus = [load(f) for f in files]
    owners = header_owner(tus)
    pnames = {}
    for tu in tus:
        for d in tu.decls:
            if d.kind in ("fndef", "fn") and isinstance(d.t, INV.Fn) and any(d.t.pnames):
                pnames.setdefault(d.name, d.t.pnames)
    fam = families()

    sites = [s for tu in tus for s in tu.sites]
    by_slot = collections.defaultdict(list)
    for s in sites:
        if isinstance(s.slot, str):
            by_slot[slot_key(s)].append(s)

    # links slot -> families, from the named uses
    # (a named use links only as a value: not an ordering, not a count or
    # bound, not a placeholder name)
    links = collections.defaultdict(collections.Counter)
    link_vals = collections.defaultdict(lambda: collections.defaultdict(set))
    for sl, ss in by_slot.items():
        for s in ss:
            if not (s.named and s.named in CONSTS) or not linkable(s.named):
                continue
            if s.kind == "arith" or s.op in ("<", ">", "<=", ">="):
                continue
            key = sl + "[idx]" if s.kind == "index" else sl
            f = CONSTS[s.named].family
            links[key][f] += 1
            link_vals[key][f].add(CONSTS[s.named].value)
    for sl, f in MANUAL_LINKS.items():
        links[sl][f] += 1000

    rows, idx_rows, quant_rows = [], [], []
    for sl, ss in by_slot.items():
        bare_all = [s for s in ss if s.named is None and not s.flt]
        isq = sl in QUANTITY or bool(QUANTITY_NAME.search(slot_leaf(sl, pnames)))
        quant = [s for s in bare_all if s.kind != "index" and (s.ty == "f" or isq)]
        idx = [s for s in bare_all if s.kind == "index"]
        bare = [s for s in bare_all if s.kind != "index" and s not in quant]
        if quant:
            quant_rows.append(dict(slot=sl, sites=quant, vals=collections.Counter(s.value for s in quant),
                                   owner=owner_of(sl, owners)))
        fl = links.get(sl, {})
        fset = [f for f, _ in sorted(fl.items(), key=lambda kv: -kv[1])]
        if idx:
            il = links.get(sl + "[idx]", {})
            ifs = [f for f, _ in sorted(il.items(), key=lambda kv: -kv[1])]
            icov = {}
            for x in idx:
                for f in ifs:
                    c = next((c for c in fam.get(f, []) if c.value == x.value and linkable(c.name)), None)
                    if c is not None:
                        icov.setdefault(x.value, c.name)
                        break
            idx_rows.append(dict(slot=sl, sites=idx, vals=collections.Counter(s.value for s in idx),
                                 owner=owner_of(sl, owners), fams=ifs, covered=icov,
                                 kinds=collections.Counter(["index"] * len(idx))))
        if not bare:
            continue
        vals = collections.Counter(s.value for s in bare)
        kinds = collections.Counter(s.kind for s in bare)
        covered = {}
        for s in bare:
            if s.value in covered:
                continue
            if s.value == 0 and re.search(r"[Ff]lags$", sl):
                continue        # a cleared flag word is not a constant of the set
            # a family already named with this value at this slot first, then
            # the families by their number of named uses
            order = sorted(fset, key=lambda f: s.value not in link_vals[sl][f])
            for f in order:
                c = next((c for c in fam.get(f, []) if c.value == s.value and linkable(c.name)), None)
                if c is not None:
                    covered[s.value] = c.name
                    break
                if s.kind in ("mask", "assign"):
                    v = s.value
                    if isinstance(v, int) and bin(v & 0xFFFFFFFF).count("1") > 16:
                        v = ~v & 0xFFFFFFFF
                    d = decompose(v, fam.get(f, []))
                    if d:
                        covered[s.value] = ("~(%s)" % d) if v != s.value else d
                        break
        rows.append(dict(slot=sl, sites=bare, vals=vals, kinds=kinds, fams=fset, covered=covered,
                         owner=owner_of(sl, owners), local=is_local(sl)))

    def ordered(r):
        return sum(1 for x in r["sites"] if x.kind == "arith" or x.op in ("<", ">", "<=", ">="))

    def interesting(r):
        if re.match(r"(Gfx|Gwords|Vtx\w*|Mtx)\.", r["slot"]):
            return False        # display-list words the gbi macros build: see GBI below
        return kindlike(r)

    def kindlike(r):
        """kind-like: a case label, a mask, a linked set, or only equality
        uses (==, !=, =, an argument) with few distinct values beyond 0/1/-1."""
        if r["local"]:
            return False
        vs = set(r["vals"])
        if r["fams"] or r["kinds"].get("case") or r["kinds"].get("mask"):
            return True
        if ordered(r) * 4 > len(r["sites"]):
            return False
        return bool(vs - {0, 1, -1}) and len(vs) <= 24

    ranked = sorted([r for r in rows if interesting(r)], key=lambda r: -len(r["sites"]))
    counted = [r for r in rows if not r["local"] and not interesting(r) and set(r["vals"]) - {0, 1, -1}]
    os.makedirs(OUT, exist_ok=True)
    banner = "<!-- generated by tools/magic.py; do not edit by hand -->\n"

    # slots.md: every ranked slot
    out = [banner, "# Literal slots\n",
           "Every slot with a bare integer literal that is a case label, a mask, a value outside"
           " {-1, 0, 1}, or linked to a constant set. `kinds`: case/cmp/assign/arith/mask/index/arg."
           " `set`: the constant set(s) the slot's named uses draw from (MANUAL_LINKS in"
           " tools/magic.py adds a few). `covered`: values that set already names. A slot ending"
           " in `~` reached the site through a local.\n",
           "| # | slot | sites | values (count) | kinds | set | covered | owner | files |",
           "|---|---|---|---|---|---|---|---|---|"]
    for i, r in enumerate(ranked):
        vals = ", ".join("%s(%d)" % (fmt(v), c) for v, c in sorted(r["vals"].items(), key=lambda kv: (kv[0] if isinstance(kv[0], int) else 0)))
        if len(vals) > 300:
            vals = vals[:300] + " ..."
        files_ = collections.Counter(os.path.basename(s.file) for s in r["sites"])
        cov = ", ".join("%s=%s" % (fmt(v), n) for v, n in sorted(r["covered"].items()))
        out.append("| %d | `%s` | %d | %s | %s | %s | %s | %s | %s |" % (
            i + 1, r["slot"], len(r["sites"]), vals,
            " ".join("%s:%d" % kv for kv in r["kinds"].most_common()),
            " ".join("`%s*`" % f for f in r["fams"][:3]), cov, r["owner"],
            ", ".join("%s:%d" % kv for kv in files_.most_common())))
    out.append("\n## Constant subscripts into named tables\n")
    out.append("| slot | sites | subscripts (count) | set | owner | files |")
    out.append("|---|---|---|---|---|---|")
    for r in sorted(idx_rows, key=lambda r: -len(r["sites"])):
        if is_local(r["slot"]) or set(r["vals"]) <= {0}:
            continue
        files_ = collections.Counter(os.path.basename(s.file) for s in r["sites"])
        out.append("| `%s` | %d | %s | %s | %s | %s |" % (
            r["slot"], len(r["sites"]), ", ".join("%s(%d)" % (fmt(v), c) for v, c in sorted(r["vals"].items())),
            " ".join("`%s*`" % f for f in r["fams"][:2]), r["owner"],
            ", ".join("%s:%d" % kv for kv in files_.most_common(6))))
    out.append("\n## Counted or ordered (timers, counts, colours): section E unless read otherwise\n")
    out.append("Slots used mostly with < > <= >= or += -=, or with more than 24 distinct values.\n")
    out.append("| slot | sites | distinct values | most common | owner |")
    out.append("|---|---|---|---|---|")
    for r in sorted(counted, key=lambda r: -len(r["sites"]))[:150]:
        out.append("| `%s` | %d | %d | %s | %s |" % (
            r["slot"], len(r["sites"]), len(r["vals"]),
            ", ".join("%s(%d)" % (fmt(v), c) for v, c in r["vals"].most_common(6)), r["owner"]))
    out.append("\n## Quantities (float-typed slots, QUANTITY parameters): section E\n")
    out.append("| slot | sites | distinct values | most common | owner |")
    out.append("|---|---|---|---|---|")
    for r in sorted(quant_rows, key=lambda r: -len(r["sites"]))[:150]:
        if is_local(r["slot"]):
            continue
        out.append("| `%s` | %d | %d | %s | %s |" % (
            r["slot"], len(r["sites"]), len(r["vals"]),
            ", ".join("%s(%d)" % (fmt(v), c) for v, c in r["vals"].most_common(6)), r["owner"]))
    with open(os.path.join(OUT, "slots.md"), "w") as f:
        f.write("\n".join(out) + "\n")

    # sections.md: A (covered literals), C (masks), D (sounds)
    sec = [banner, "# Mechanical tables for notes/MAGIC.md\n"]
    sec.append("## A. Existing constants not used\n")
    sec.append("Per slot: each bare literal an existing constant of the slot's set already names,"
               " as `value=NAME`, then the sites per file (line numbers). Values the set does not"
               " name are listed after `not in set`.\n")
    a_slots = a_sites = 0
    a_sorted = sorted([r for r in ranked if r["covered"]] + [dict(r, slot=r["slot"] + "[N]") for r in idx_rows if r["covered"]],
                      key=lambda r: -sum(1 for s in r["sites"] if s.value in r["covered"]))
    sec.append("| # | slot | set | sites | per file (group A/B/C of the file) |")
    sec.append("|---|---|---|---|---|")
    for i, r in enumerate(a_sorted):
        cs = [s for s in r["sites"] if s.value in r["covered"]]
        per = collections.Counter(os.path.basename(s.file) for s in cs)
        sec.append("| %d | `%s` | `%s*` | %d | %s |" % (
            i + 1, r["slot"], r["fams"][0], len(cs),
            ", ".join("%s %d (%s)" % (f, n, group_of(f)) for f, n in per.most_common())))
    sec.append("")
    a_rows = [r for r in ranked if r["covered"]] + [dict(r, slot=r["slot"] + "[N]") for r in idx_rows if r["covered"]]
    for r in sorted(a_rows, key=lambda r: -sum(1 for s in r["sites"] if s.value in r["covered"])):
        cs = [s for s in r["sites"] if s.value in r["covered"]]
        if r["kinds"].get("mask") and not r["kinds"].get("case") and set(r["vals"]) <= {0, 1}:
            pass
        a_slots += 1
        a_sites += len(cs)
        per = collections.defaultdict(list)
        for s in cs:
            per[os.path.basename(s.file)].append("%d" % s.line)
        miss = sorted({s.value for s in r["sites"] if s.value not in r["covered"]}, key=lambda v: (isinstance(v, float), v))
        sec.append("- **`%s`** (%s, group %s) -- `%s*`: %d sites: %s. %s%s" % (
            r["slot"], r["owner"], group_of(r["owner"]), r["fams"][0], len(cs),
            ", ".join("%s=%s" % (fmt(v), n) for v, n in sorted(r["covered"].items())),
            "; ".join("%s %s" % (f, ",".join(ls)) for f, ls in sorted(per.items())),
            (" Not in set: " + ", ".join(fmt(v) for v in miss[:20]) + ".") if miss else ""))
    sec.append("\nTotal: %d slots, %d sites.\n" % (a_slots, a_sites))

    sec.append("## C. Flag masks\n")
    sec.append("Slots tested or set with & | ^ against a literal: the bits seen (a bit the slot's set"
               " already names is marked `=NAME`), and the sites.\n")
    c_rows = []
    for r in ranked:
        ms = [s for s in r["sites"] if s.kind == "mask"]
        if not ms:
            continue
        bits = collections.Counter()
        for s in ms:
            v = s.value & 0xFFFFFFFF
            if bin(v).count("1") > 16:
                v = ~v & 0xFFFFFFFF
            bits[v] += 1
        names = {}
        for f in r["fams"]:
            for c in fam.get(f, []):
                if linkable(c.name):
                    names.setdefault(c.value, c.name)
            for b in bits:
                if b not in names:
                    d = decompose(b, fam.get(f, []))
                    if d:
                        names[b] = d
        c_rows.append((r, ms, bits, names))
    c_sites = 0
    for r, ms, bits, names in sorted(c_rows, key=lambda x: -len(x[1])):
        c_sites += len(ms)
        files_ = collections.Counter(os.path.basename(s.file) for s in ms)
        sec.append("- **`%s`** (%s, group %s) %d: %s -- %s" % (
            r["slot"], r["owner"], group_of(r["owner"]), len(ms),
            ", ".join("%s%s(%d)" % (fmt(b), ("=" + names[b]) if b in names else "", c) for b, c in sorted(bits.items())),
            ", ".join("%s:%d" % kv for kv in files_.most_common())))
    sec.append("\nTotal: %d slots, %d sites.\n" % (len(c_rows), c_sites))

    sec.append("## D. Sound effect ids\n")
    snd = collections.defaultdict(list)
    for s in sites:
        if isinstance(s.slot, str) and s.kind == "arg" and s.slot in SOUND_ARGS and s.named is None and not s.flt:
            snd[s.value].append(s)
    sec.append("| id | sites | call sites (function, file:line) |")
    sec.append("|---|---|---|")
    for v in sorted(snd):
        ss = snd[v]
        sec.append("| %s | %d | %s |" % (fmt(v), len(ss), "; ".join(
            "%s `%s` %s:%d" % (s.slot.split("#")[0], s.fn, os.path.basename(s.file), s.line) for s in ss)))
    sec.append("\nTotal: %d ids, %d sites.\n" % (len(snd), sum(len(x) for x in snd.values())))
    with open(os.path.join(OUT, "sections.md"), "w") as f:
        f.write("\n".join(sec) + "\n")

    if args.json:
        with open(args.json, "w") as f:
            json.dump([dict(slot=s.slot if isinstance(s.slot, str) else repr(s.slot), kind=s.kind,
                            value=s.value, op=s.op, file=s.file, line=s.line, fn=s.fn, named=s.named,
                            text=s.text, flt=s.flt) for s in sites], f, indent=0)
    print("sites %d, slots %d, ranked %d; A %d slots %d sites; C %d slots %d sites; D %d ids" % (
        len(sites), len(by_slot), len(ranked), a_slots, a_sites, len(c_rows), c_sites, len(snd)))
    if args.top:
        for r in ranked[:args.top]:
            print("%4d %-40s %s %s" % (len(r["sites"]), r["slot"], r["owner"], " ".join(r["fams"][:2])))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", help="also write every site to this file")
    ap.add_argument("--top", type=int, default=0, help="print the N highest-use slots")
    run(ap.parse_args())
