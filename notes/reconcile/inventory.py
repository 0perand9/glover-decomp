#!/usr/bin/env python3
"""
Cross-file declaration inventory for the game's own C (tools/refactor/files.tsv).

Every game file used to declare for itself the structs, globals and prototypes
it needs. This script parses all of them and reports where they disagree:

  inventory_functions.md  every function defined in C: its definition's
                          prototype and every other declaration of it
  inventory_globals.md    every global address declared from more than one
                          place, and every address that one declaration makes a
                          free-standing symbol while another makes it a member
  inventory_structs.md    every struct name defined more than once, compared
                          field by field; differently named structs with the
                          same layout
  INVENTORY.md            headline numbers

Run it from the repository root, inside a shell that has pycparser and cpp:

    nix-shell -p 'python3.withPackages(p: [p.pycparser])' gcc --run \
        'python notes/reconcile/inventory.py'

It needs no build and no split: it strips the GLOBAL_ASM pragmas the way
tools/asm_processor.py does, preprocesses with the Makefile's CPPFLAGS and
parses the result. A declaration that reaches several files through a header
is counted once, at the header line it comes from.

Sizes and offsets are computed for MIPS o32 as cc1 lays them out (char 1,
short 2, int/long/pointer/float 4, long long/double 8, each aligned to its
size). `--check-cc1` compiles a sizeof/offsetof table for every struct with the
project compiler and compares; run it after touching layout().

A member is "used" in a file when an expression in that file reaches it
through a `.` or `->` whose left side has that struct type; a struct's size is
"used" when the file indexes an array of it, does pointer arithmetic on it,
copies it whole, takes its sizeof or declares an object of it. Everything else
in a struct definition is a claim the file's own code does not test.
"""
import argparse
import collections
import glob
import json
import os
import re
import subprocess
import sys

from pycparser import CParser, c_ast

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (the game's files: tools/refactor/files.tsv)
OUT = os.path.join(ROOT, "notes", "reconcile")

SDK_DIRS = ("src/libultra/", "src/libaudio/", "src/sp/", "src/libgcc/")
PRAGMA = re.compile(r'^\s*#pragma\s+GLOBAL_ASM\s*\(\s*"([^"]+)"\s*\)\s*$')


# --------------------------------------------------------------------------
# types

class T:
    alias = None
    quals = ()


class Prim(T):
    SIZES = {"void": 1, "char": 1, "s8": 1, "u8": 1, "s16": 2, "u16": 2,
             "s32": 4, "u32": 4, "s64": 8, "u64": 8, "f32": 4, "f64": 8}

    def __init__(self, kind):
        self.kind = kind


class Ptr(T):
    def __init__(self, to):
        self.to = to


class Arr(T):
    def __init__(self, of, n):
        self.of = of
        self.n = n


class Fn(T):
    def __init__(self, ret, params, variadic):
        self.ret = ret
        self.params = params      # None for "()", [] for "(void)"
        self.variadic = variadic
        self.pnames = []


class Rec(T):
    """A struct or union. One object per definition; forward references share it."""

    def __init__(self, kind, tag, origin):
        self.kind = kind
        self.tag = tag
        self.origin = origin
        self.names = []            # typedef names bound directly to it
        self.fields = None         # [(name, type)] once defined
        self.used = set()          # member names reached by code
        self.size_used = False
        self.tus = set()
        self._lay = None

    @property
    def name(self):
        if self.names:
            return self.names[0]
        if self.tag:
            return "%s %s" % (self.kind, self.tag)
        return "<anon %s %s>" % (self.kind, self.origin)


# {type name: {old member: new member}}: set by tools/rename.py while it applies
# member rows, so that an access still spelling a renamed member is typed.
MEMBER_ALIASES = {}


def field_type(rec, name):
    """The type of member `name` of rec, looking through anonymous struct/union
    members (whose own members are reached as rec's), or None."""
    for fname, ft in rec.fields or []:
        if fname == name:
            return ft
    for fname, ft in rec.fields or []:
        if fname is None and isinstance(ft, Rec):
            t = field_type(ft, name)
            if t is not None:
                return t
    return None


def _sig(n):
    """A regex for how expression n is written, for IDs, member accesses and
    subscripts; None for anything else."""
    if isinstance(n, c_ast.ID):
        return re.escape(n.name)
    if isinstance(n, c_ast.StructRef):
        b = _sig(n.name)
        if b is None:
            return None
        return b + r"\s*" + (r"->" if n.type == "->" else r"\.") + r"\s*" + re.escape(n.field.name)
    if isinstance(n, c_ast.ArrayRef):
        b = _sig(n.name)
        if b is None:
            return None
        return b + r"\s*\[[^\[\]]*(?:\[[^\[\]]*\][^\[\]]*)*\]"
    return None


def access_sig(n):
    """For a member access: a regex matching it as written in the source, its
    whole base chain included (`arg2->unk34->unk34`, `gX[i].unk00->unk00`),
    with the member in group 1. The same text means the same base, so it
    tells two accesses of one name on one line apart, and finds an access a
    macro argument carries (ABS(p->x)) though the macro copies it."""
    b = _sig(n.name)
    if b is None:
        return None
    return (r"(?<![A-Za-z0-9_.>])" + b + r"\s*" + (r"->" if n.type == "->" else r"\.") +
            r"\s*(" + re.escape(n.field.name) + r")(?![A-Za-z0-9_])")


def with_alias(t, alias):
    if isinstance(t, Rec):      # one object per definition: uses are recorded on it
        return t
    c = object.__new__(type(t))
    c.__dict__.update(t.__dict__)
    c.alias = alias
    return c


def strip(t):
    return t


INT_NAMES = {
    ("char",): "char", ("char", "signed"): "s8", ("char", "unsigned"): "u8",
    ("short",): "s16", ("int", "short"): "s16", ("short", "signed"): "s16",
    ("int", "short", "signed"): "s16",
    ("short", "unsigned"): "u16", ("int", "short", "unsigned"): "u16",
    ("int",): "s32", ("signed",): "s32", ("int", "signed"): "s32",
    ("unsigned",): "u32", ("int", "unsigned"): "u32",
    ("long",): "s32", ("int", "long"): "s32", ("long", "signed"): "s32",
    ("int", "long", "signed"): "s32",
    ("long", "unsigned"): "u32", ("int", "long", "unsigned"): "u32",
    ("long", "long"): "s64", ("int", "long", "long"): "s64",
    ("long", "long", "signed"): "s64", ("int", "long", "long", "signed"): "s64",
    ("long", "long", "unsigned"): "u64", ("int", "long", "long", "unsigned"): "u64",
    ("float",): "f32", ("double",): "f64", ("double", "long"): "f64",
    ("void",): "void",
}


def layout(rec):
    """-> (size, align, [(offset, size, name, type)]) or None if incomplete."""
    if rec.fields is None:
        return None
    if rec._lay is not None:
        return rec._lay
    off = 0
    align = 1
    out = []
    size = 0
    for name, t in rec.fields:
        sa = size_align(t)
        if sa is None:
            return None
        s, a = sa
        align = max(align, a)
        if rec.kind == "union":
            out.append((0, s, name, t))
            size = max(size, s)
        else:
            off = (off + a - 1) // a * a
            out.append((off, s, name, t))
            off += s
            size = off
    size = (size + align - 1) // align * align
    rec._lay = (size, align, out)
    return rec._lay


def size_align(t):
    if isinstance(t, Prim):
        s = Prim.SIZES[t.kind]
        return s, s
    if isinstance(t, Ptr):
        return 4, 4
    if isinstance(t, Fn):
        return 4, 4
    if isinstance(t, Arr):
        sa = size_align(t.of)
        if sa is None or t.n is None:
            return None
        return sa[0] * t.n, sa[1]
    if isinstance(t, Rec):
        lay = layout(t)
        if lay is None:
            return None
        return lay[0], lay[1]
    return None


def spell(t, inner=""):
    """C spelling of a type, typedef names kept as written."""
    if t is None:
        return ("? " + inner).strip()
    if isinstance(t, Ptr):
        s = "*" + inner
        if isinstance(t.to, (Arr, Fn)) and not t.to.alias:
            s = "(" + s + ")"
        return spell(t.to, s)
    if t.alias:
        return (t.alias + " " + inner).strip() if inner else t.alias
    if isinstance(t, Prim):
        return (t.kind + " " + inner).strip() if inner else t.kind
    if isinstance(t, Rec):
        return (t.name + " " + inner).strip() if inner else t.name
    if isinstance(t, Arr):
        return spell(t.of, "%s[%s]" % (inner, "" if t.n is None else ("0x%X" % t.n if t.n > 9 else str(t.n))))
    if isinstance(t, Fn):
        if t.params is None:
            ps = ""
        elif not t.params and not t.variadic:
            ps = "void"
        else:
            ps = ", ".join(spell(p) for p in t.params)
            if t.variadic:
                ps += ", ..."
        return spell(t.ret, "%s(%s)" % (inner, ps))
    return "?"


def shape(t, depth=0):
    """Layout-only identity: struct names, member names and pointees dropped."""
    if isinstance(t, Prim):
        return t.kind
    if isinstance(t, (Ptr, Fn)):
        return "ptr"
    if isinstance(t, Arr):
        return ("arr", t.n, shape(t.of, depth))
    if isinstance(t, Rec):
        lay = layout(t)
        if lay is None:
            return ("rec?", t.name)
        return ("rec", t.kind, lay[0], tuple((o, shape(ft, depth + 1)) for o, s, n, ft in lay[2]))
    return "?"


def deep(t, seen=None):
    """Identity including the names of pointed-to types (for 'same spelling')."""
    if isinstance(t, Prim):
        return t.kind
    if isinstance(t, Ptr):
        if isinstance(t.to, Rec):
            return ("ptr", t.to.name)
        return ("ptr", deep(t.to))
    if isinstance(t, Arr):
        return ("arr", t.n, deep(t.of))
    if isinstance(t, Fn):
        return ("fn", deep(t.ret), None if t.params is None else tuple(deep(p) for p in t.params), t.variadic)
    if isinstance(t, Rec):
        return ("rec", t.name)
    return "?"


def abi(t):
    """What a caller's code depends on: the class and width of a value."""
    if isinstance(t, Prim):
        return t.kind
    if isinstance(t, (Ptr, Arr, Fn)):
        return "ptr"
    if isinstance(t, Rec):
        sa = size_align(t)
        return ("rec",) + (sa if sa else (None,))
    return "?"


def fn_abi(f):
    return (abi(f.ret), None if f.params is None else tuple(abi(p) for p in f.params), f.variadic)


# --------------------------------------------------------------------------
# one translation unit

class Decl:
    def __init__(self, name, t, origin, tu, storage, scope, kind):
        self.name = name
        self.t = t
        self.origin = origin      # "file:line"
        self.tu = tu
        self.storage = storage    # extern / static / "" (a definition or tentative)
        self.scope = scope        # None at file scope, else the enclosing function
        self.kind = kind          # obj / fn / fndef
        self.uses = 0


class TU:
    def __init__(self, path):
        self.path = path
        self.typedefs = {}
        self.tags = {}
        self.enums = {}
        self.recs = []
        self.decls = []           # every object / function declaration
        self.file_syms = {}       # name -> Decl, file scope, latest
        self.calls = []           # (name, nargs, origin, function)
        self.implicit = collections.Counter()
        self.untyped = 0
        self.typed = 0
        self.pragmas = []
        self.refs = []            # (Rec, member, file, line, column) of every member access
        self.unresolved = []      # (member, file, line, column): accesses whose struct is not known
        self.sigs = {}            # (file, line, column) -> regex of the access as written (access_sig)

    # ---- constant expressions
    def const(self, n):
        if n is None:
            return None
        if isinstance(n, c_ast.Constant):
            v = n.value
            if n.type in ("int", "long int", "unsigned int", "long long int",
                          "unsigned long int", "unsigned long long int") or n.type.endswith("int"):
                v = v.rstrip("uUlL")
                try:
                    if v.lower().startswith("0x"):
                        return int(v, 16)
                    if v.startswith("0") and len(v) > 1:
                        return int(v, 8)
                    return int(v)
                except ValueError:
                    return None
            if n.type == "char":
                body = v[1:-1]
                if body.startswith("\\"):
                    return {"n": 10, "0": 0, "t": 9, "r": 13, "\\": 92, "'": 39}.get(body[1:], 0)
                return ord(body[0])
            return None
        if isinstance(n, c_ast.ID):
            return self.enums.get(n.name)
        if isinstance(n, c_ast.UnaryOp):
            if n.op == "sizeof":
                t = self.type_of_node(n.expr) if not isinstance(n.expr, c_ast.Typename) else self.ctype(n.expr.type)
                sa = size_align(t) if t else None
                return sa[0] if sa else None
            v = self.const(n.expr)
            if v is None:
                return None
            return {"-": -v, "+": v, "~": ~v, "!": int(not v)}.get(n.op)
        if isinstance(n, c_ast.BinaryOp):
            a, b = self.const(n.left), self.const(n.right)
            if a is None or b is None:
                return None
            try:
                return {"+": a + b, "-": a - b, "*": a * b, "/": a // b if b else None,
                        "%": a % b if b else None, "<<": a << b, ">>": a >> b,
                        "&": a & b, "|": a | b, "^": a ^ b}.get(n.op)
            except Exception:
                return None
        if isinstance(n, c_ast.Cast):
            return self.const(n.expr)
        return None

    def type_of_node(self, n):
        return None

    # ---- declarations -> types
    def origin(self, n):
        c = n.coord
        return "%s:%d" % (c.file, c.line) if c else "?"

    def ctype(self, n):
        if isinstance(n, c_ast.TypeDecl):
            t = self.ctype(n.type)
            return t
        if isinstance(n, c_ast.Typename):
            return self.ctype(n.type)
        if isinstance(n, c_ast.IdentifierType):
            names = tuple(sorted(n.names))
            if names in INT_NAMES:
                return Prim(INT_NAMES[names])
            if len(n.names) == 1 and n.names[0] in self.typedefs:
                return with_alias(self.typedefs[n.names[0]], n.names[0])
            return Prim("s32")
        if isinstance(n, c_ast.PtrDecl):
            return Ptr(self.ctype(n.type))
        if isinstance(n, c_ast.ArrayDecl):
            return Arr(self.ctype(n.type), self.const(n.dim))
        if isinstance(n, c_ast.FuncDecl):
            params, variadic, pnames = [], False, []
            if n.args is None:
                params = None
            else:
                for p in n.args.params:
                    if isinstance(p, c_ast.EllipsisParam):
                        variadic = True
                        continue
                    if isinstance(p, c_ast.ID):      # K&R name list
                        params.append(Prim("s32"))
                        pnames.append(p.name)
                        continue
                    pt = self.ctype(p.type)
                    if isinstance(pt, Prim) and pt.kind == "void" and not pt.alias and len(n.args.params) == 1:
                        break
                    if isinstance(pt, Arr):
                        pt = Ptr(pt.of)
                    params.append(pt)
                    pnames.append(getattr(p, "name", None))
            f = Fn(self.ctype(n.type), params, variadic)
            f.pnames = pnames
            return f
        if isinstance(n, (c_ast.Struct, c_ast.Union)):
            kind = "struct" if isinstance(n, c_ast.Struct) else "union"
            rec = None
            if n.name:
                rec = self.tags.get((kind, n.name))
            if n.decls is not None:
                if rec is None or rec.fields is not None:
                    rec = Rec(kind, n.name, self.origin(n))
                    if n.name:
                        self.tags[(kind, n.name)] = rec
                else:
                    rec.origin = self.origin(n)
                rec.tus.add(self.path)
                if rec not in self.recs:
                    self.recs.append(rec)
                fields = []
                for d in n.decls:
                    if isinstance(d, c_ast.Decl):
                        fields.append((d.name, self.ctype(d.type)))
                rec.fields = fields
            elif rec is None:
                rec = Rec(kind, n.name, self.origin(n))
                self.tags[(kind, n.name)] = rec
            return rec
        if isinstance(n, c_ast.Enum):
            if n.values:
                v = -1
                for e in n.values.enumerators:
                    if e.value is not None:
                        cv = self.const(e.value)
                        v = cv if cv is not None else v + 1
                    else:
                        v += 1
                    self.enums[e.name] = v
            return Prim("s32")
        return None

    # ---- top level
    def run(self, ast):
        for ext in ast.ext:
            if isinstance(ext, c_ast.Typedef):
                self.do_typedef(ext)
            elif isinstance(ext, c_ast.Decl):
                self.do_decl(ext, None)
            elif isinstance(ext, c_ast.FuncDef):
                self.do_funcdef(ext)

    def do_typedef(self, n):
        t = self.ctype(n.type)
        if t is None:
            return
        if isinstance(t, Rec) and not t.alias and n.name not in t.names and isinstance(n.type, c_ast.TypeDecl):
            t.names.append(n.name)
        self.typedefs[n.name] = t

    def do_decl(self, n, scope, local_scope=None, scopes=None):
        t = self.ctype(n.type)
        if n.name is None or t is None:
            return None
        storage = "extern" if "extern" in n.storage else ("static" if "static" in n.storage else "")
        if isinstance(t, Fn) and not t.alias:
            d = Decl(n.name, t, self.origin(n), self.path, storage, scope, "fn")
        elif scope is not None and storage != "extern":
            if isinstance(t, Rec):
                t.size_used = True
            if isinstance(t, Arr) and t.n is None and n.init is not None:
                t = Arr(t.of, len(n.init.exprs) if isinstance(n.init, c_ast.InitList) else None)
            local_scope[n.name] = t
            if n.init is not None:
                # the initialiser sees every enclosing scope (the parameters too);
                # `scopes`, when given, already ends with local_scope
                self.expr(n.init, scopes if scopes else [local_scope])
            return None
        else:
            if isinstance(t, Arr) and t.n is None and isinstance(n.init, c_ast.InitList):
                t = Arr(t.of, len(n.init.exprs))
            d = Decl(n.name, t, self.origin(n), self.path, storage, scope, "obj")
            if n.init is not None and scope is None:
                self.expr(n.init, [])
            base = t
            while isinstance(base, Arr):
                base = base.of
            if isinstance(base, Rec):
                base.size_used = True
        self.decls.append(d)
        if scope is None:
            self.file_syms[n.name] = d
        elif local_scope is not None:
            local_scope[n.name] = d
        return d

    def do_funcdef(self, n):
        t = self.ctype(n.decl.type)
        storage = "static" if "static" in n.decl.storage else ""
        d = Decl(n.decl.name, t, self.origin(n.decl), self.path, storage, None, "fndef")
        d.inline = "inline" in (n.decl.funcspec or [])
        self.decls.append(d)
        self.file_syms[n.decl.name] = d
        scope = {}
        if isinstance(t, Fn) and t.params is not None:
            for name, pt in zip(t.pnames, t.params):
                if name:
                    scope[name] = pt
        self.cur = n.decl.name
        self.stmt(n.body, [scope])
        self.cur = None

    # ---- statements
    def stmt(self, n, scopes):
        if n is None:
            return
        if isinstance(n, c_ast.Compound):
            sc = {}
            scopes = scopes + [sc]
            for it in n.block_items or []:
                if isinstance(it, c_ast.Decl):
                    self.do_decl(it, self.cur, sc, scopes)
                elif isinstance(it, c_ast.Typedef):
                    self.do_typedef(it)
                else:
                    self.stmt(it, scopes)
            return
        if isinstance(n, c_ast.DeclList):
            for d in n.decls:
                self.do_decl(d, self.cur, scopes[-1], scopes)
            return
        if isinstance(n, (c_ast.If,)):
            self.expr(n.cond, scopes)
            self.stmt(n.iftrue, scopes)
            self.stmt(n.iffalse, scopes)
        elif isinstance(n, c_ast.While) or isinstance(n, c_ast.DoWhile):
            self.expr(n.cond, scopes)
            self.stmt(n.stmt, scopes)
        elif isinstance(n, c_ast.For):
            sc = {}
            scopes = scopes + [sc]
            if isinstance(n.init, c_ast.DeclList):
                self.stmt(n.init, scopes)
            else:
                self.expr(n.init, scopes)
            self.expr(n.cond, scopes)
            self.expr(n.next, scopes)
            self.stmt(n.stmt, scopes)
        elif isinstance(n, c_ast.Switch):
            self.expr(n.cond, scopes)
            self.stmt(n.stmt, scopes)
        elif isinstance(n, c_ast.Case):
            self.expr(n.expr, scopes)
            for s in n.stmts or []:
                self.stmt_or_decl(s, scopes)
        elif isinstance(n, c_ast.Default):
            for s in n.stmts or []:
                self.stmt_or_decl(s, scopes)
        elif isinstance(n, c_ast.Label):
            self.stmt_or_decl(n.stmt, scopes)
        elif isinstance(n, c_ast.Return):
            self.expr(n.expr, scopes)
        elif isinstance(n, (c_ast.Break, c_ast.Continue, c_ast.Goto, c_ast.EmptyStatement, c_ast.Pragma)):
            pass
        else:
            self.expr(n, scopes)

    def stmt_or_decl(self, s, scopes):
        if isinstance(s, c_ast.Decl):
            self.do_decl(s, self.cur, scopes[-1], scopes)
        else:
            self.stmt(s, scopes)

    # ---- expressions
    def lookup(self, name, scopes):
        for sc in reversed(scopes):
            if name in sc:
                v = sc[name]
                if isinstance(v, Decl):
                    v.uses += 1
                    return v.t
                return v
        d = self.file_syms.get(name)
        if d is not None:
            d.uses += 1
            return d.t
        if name in self.enums:
            return Prim("s32")
        return None

    def rec_of(self, t, arrow):
        if t is None:
            return None
        if arrow:
            if isinstance(t, (Ptr,)):
                t = t.to
            elif isinstance(t, Arr):
                t = t.of
            else:
                return None
        return t if isinstance(t, Rec) else None

    @staticmethod
    def promote(t):
        if isinstance(t, Prim) and t.kind in ("char", "s8", "u8", "s16", "u16"):
            return Prim("s32")
        return t

    def arith(self, a, b):
        a, b = self.promote(a), self.promote(b)
        if not isinstance(a, Prim) or not isinstance(b, Prim):
            return a if isinstance(a, Prim) else b
        for k in ("f64", "f32", "u64", "s64", "u32"):
            if a.kind == k or b.kind == k:
                return Prim(k)
        return Prim("s32")

    def mark_stride(self, t):
        if isinstance(t, (Ptr,)):
            t = t.to
        elif isinstance(t, Arr):
            t = t.of
        if isinstance(t, Rec):
            t.size_used = True

    def expr(self, n, scopes):
        t = self._expr(n, scopes)
        return t

    def _expr(self, n, scopes):
        if n is None:
            return None
        E = lambda x: self._expr(x, scopes)
        if isinstance(n, c_ast.ID):
            t = self.lookup(n.name, scopes)
            if t is None:
                self.untyped += 1
            else:
                self.typed += 1
            return t
        if isinstance(n, c_ast.Constant):
            if n.type == "string":
                return Ptr(Prim("char"))
            if n.type in ("float", "double", "long double"):
                return Prim("f32" if n.value[-1] in "fF" else "f64")
            if "unsigned" in n.type:
                return Prim("u32")
            return Prim("s32")
        if isinstance(n, c_ast.StructRef):
            bt = E(n.name)
            rec = self.rec_of(bt, n.type == "->")
            c = n.field.coord
            if rec is None or rec.fields is None:
                self.untyped += 1
                if c is not None:
                    self.unresolved.append((n.field.name, c.file, c.line, c.column))
                return None
            fname = n.field.name
            ft = field_type(rec, fname)
            if ft is None:
                # A member a rename table has renamed in the definition but this
                # access still spells the old way (a merge): resolve it through
                # the table, and record it under the old name so it is renamed.
                for nm in rec.names + ([rec.tag] if rec.tag else []):
                    new = MEMBER_ALIASES.get(nm, {}).get(fname)
                    if new is not None:
                        ft = field_type(rec, new)
                        if ft is not None:
                            break
            if ft is not None:
                rec.used.add(fname)
                self.typed += 1
                if c is not None:
                    self.refs.append((rec, fname, c.file, c.line, c.column))
                    s = access_sig(n)
                    if s is not None:
                        self.sigs[(c.file, c.line, c.column)] = s
                return ft
            self.untyped += 1
            if c is not None:
                self.unresolved.append((fname, c.file, c.line, c.column))
            return None
        if isinstance(n, c_ast.ArrayRef):
            bt = E(n.name)
            it = E(n.subscript)
            if isinstance(it, (Ptr, Arr)) and not isinstance(bt, (Ptr, Arr)):
                bt = it
            if isinstance(bt, (Ptr, Arr)):
                self.mark_stride(bt)
                return bt.to if isinstance(bt, Ptr) else bt.of
            return None
        if isinstance(n, c_ast.UnaryOp):
            if n.op == "sizeof":
                if isinstance(n.expr, c_ast.Typename):
                    t = self.ctype(n.expr.type)
                else:
                    t = E(n.expr)
                while isinstance(t, Arr):
                    t = t.of
                if isinstance(t, Rec):
                    t.size_used = True
                return Prim("u32")
            t = E(n.expr)
            if n.op == "*":
                if isinstance(t, Ptr):
                    return t.to
                if isinstance(t, Arr):
                    return t.of
                return None
            if n.op == "&":
                return Ptr(t) if t is not None else None
            if n.op in ("p++", "p--", "++", "--"):
                if isinstance(t, Ptr):
                    self.mark_stride(t)
                return t
            if n.op == "!":
                return Prim("s32")
            return self.promote(t)
        if isinstance(n, c_ast.BinaryOp):
            a, b = E(n.left), E(n.right)
            if n.op in ("==", "!=", "<", ">", "<=", ">=", "&&", "||"):
                return Prim("s32")
            if n.op in ("+", "-"):
                pa, pb = isinstance(a, (Ptr, Arr)), isinstance(b, (Ptr, Arr))
                if pa and pb:
                    self.mark_stride(a)
                    return Prim("s32")
                if pa or pb:
                    p = a if pa else b
                    self.mark_stride(p)
                    return Ptr(p.of) if isinstance(p, Arr) else p
            if n.op in ("<<", ">>"):
                return self.promote(a)
            if a is None or b is None:
                return None
            return self.arith(a, b)
        if isinstance(n, c_ast.Assignment):
            a, b = E(n.lvalue), E(n.rvalue)
            if isinstance(a, Rec):
                a.size_used = True
            if n.op in ("+=", "-=") and isinstance(a, Ptr):
                self.mark_stride(a)
            return a
        if isinstance(n, c_ast.Cast):
            E(n.expr)
            return self.ctype(n.to_type.type)
        if isinstance(n, c_ast.FuncCall):
            nargs = len(n.args.exprs) if n.args else 0
            if n.args:
                for a in n.args.exprs:
                    at = E(a)
                    if isinstance(at, Rec):
                        at.size_used = True
            if isinstance(n.name, c_ast.ID):
                name = n.name.name
                t = self.lookup(name, scopes)
                if t is None:
                    self.implicit[name] += 1
                    self.calls.append((name, nargs, self.origin(n), self.cur))
                    return Prim("s32")
                self.calls.append((name, nargs, self.origin(n), self.cur))
            else:
                t = E(n.name)
            if isinstance(t, Ptr):
                t = t.to
            if isinstance(t, Fn):
                return t.ret
            return None
        if isinstance(n, c_ast.TernaryOp):
            E(n.cond)
            a, b = E(n.iftrue), E(n.iffalse)
            if isinstance(a, (Ptr, Arr, Rec)):
                return a
            if isinstance(b, (Ptr, Arr, Rec)):
                return b
            if a is None or b is None:
                return a or b
            return self.arith(a, b)
        if isinstance(n, c_ast.ExprList):
            t = None
            for e in n.exprs:
                t = E(e)
            return t
        if isinstance(n, c_ast.InitList):
            for e in n.exprs:
                E(e)
            return None
        if isinstance(n, c_ast.NamedInitializer):
            E(n.expr)
            return None
        if isinstance(n, c_ast.CompoundLiteral):
            E(n.init)
            return self.ctype(n.type.type)
        if isinstance(n, c_ast.Compound):       # statement expression
            self.stmt(n, scopes)
            return None
        return None


def fix_text(txt):
    """Things cc1 accepts and pycparser does not."""
    out = []
    i, n = 0, len(txt)
    instr = False
    quote = ""
    held = 0            # raw newlines folded into the current literal
    while i < n:
        c = txt[i]
        if instr:
            if c == "\\" and i + 1 < n:
                out.append(txt[i:i + 2])
                i += 2
                continue
            if c == quote:
                instr = False
                out.append(c)
                i += 1
                # give the folded newlines back after the literal, so that the
                # lines below keep their numbers (the parser's coordinates)
                out.append("\n" * held)
                held = 0
                continue
            if c == "\n":
                out.append("\\n")       # a string literal continued over a raw newline
                held += 1
                i += 1
                continue
        elif c in "\"'":
            instr = True
            quote = c
        out.append(c)
        i += 1
    txt = "".join(out)
    txt = re.sub(r'^asm\s*\(.*?\)\s*;', ";", txt, flags=re.M)      # file-scope asm("...")
    txt = re.sub(r'^[ \t]*#[ \t]*ident\b[^\n]*$', "", txt, flags=re.M)  # #ident "..." (the rcsid pair)
    txt = re.sub(r'\b__inline__\b|\b__inline\b', "inline", txt)
    txt = re.sub(r'\b__extension__\b', "", txt)
    return txt


def preprocess(path):
    lines = []
    pragmas = []
    with open(os.path.join(ROOT, path)) as f:
        for ln in f:
            m = PRAGMA.match(ln)
            if m:
                pragmas.append(m.group(1))
                lines.append("\n")
            else:
                lines.append(ln)
    src = '# 1 "%s"\n' % path + "".join(lines)
    # the IDO objects (src/audio/) include "libaudio/synthInternals.h": the
    # Makefile's IDO_CFLAGS add -Isrc
    extra = ["-Isrc"] if path.startswith("src/audio/") else []
    p = subprocess.run(["cpp", "-nostdinc", "-Iinclude", "-I.", "-I" + os.path.dirname(path)] + extra + ["-"],
                       input=src, capture_output=True, text=True, cwd=ROOT)
    if p.returncode != 0:
        raise RuntimeError("cpp failed on %s:\n%s" % (path, p.stderr))
    return p.stdout, pragmas


def pp_lines(txt):
    """{(file, line): text} of the preprocessed text, by its line markers: what
    the parser's coordinates (line, column) refer to."""
    out = {}
    f, ln = None, 0
    for s in txt.split("\n"):
        m = re.match(r'^#\s*(\d+)\s+"([^"]*)"', s)
        if m:
            ln, f = int(m.group(1)), m.group(2)
            continue
        out[(f, ln)] = s
        ln += 1
    return out


def load(path):
    txt, pragmas = preprocess(path)
    txt = fix_text(txt)
    ast = CParser().parse(txt, path)
    tu = TU(path)
    tu.pragmas = pragmas
    tu.pp = pp_lines(txt)
    tu.cur = None
    tu.run(ast)
    return tu


# --------------------------------------------------------------------------
# addresses

def symbol_table():
    syms = {}
    for f in glob.glob(os.path.join(ROOT, "linker_scripts", "*.txt")):
        for ln in open(f):
            m = re.match(r'\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*0x([0-9A-Fa-f]+)\s*;', ln)
            if m:
                syms.setdefault(m.group(1), int(m.group(2), 16))
    return syms


def addr_of(name, syms):
    m = re.match(r'^(?:D|func|jtbl|B)_([0-9A-Fa-f]{8})', name)
    if m:
        return int(m.group(1), 16)
    return syms.get(name)


# --------------------------------------------------------------------------
# struct comparison

def byte_map(rec, known_only):
    """offset -> (leaf kind, leaf start) for every byte a definition describes.

    With known_only, bytes of members the defining file's code never reaches
    are left out: they are claims, not evidence."""
    out = {}

    def walk(t, base, live):
        if isinstance(t, Rec):
            lay = layout(t)
            if lay is None:
                return
            for o, s, name, ft in lay[2]:
                walk(ft, base + o, live and (not known_only or name in t.used))
        elif isinstance(t, Arr):
            sa = size_align(t.of)
            if sa is None or t.n is None or sa[0] * t.n > 0x40000:
                return
            for i in range(t.n):
                walk(t.of, base + i * sa[0], live)
        else:
            sa = size_align(t)
            if sa is None or not live:
                return
            k = abi(t)
            for i in range(sa[0]):
                out[base + i] = (k, base)

    walk(rec, 0, True)
    return out


def compare_recs(a, b):
    """-> (verdict, [conflict strings]); verdict IDENTICAL / COMPATIBLE / SOFT / HARD."""
    if shape(a) == shape(b):
        return "IDENTICAL", []
    la, lb = layout(a), layout(b)
    full_a, full_b = byte_map(a, False), byte_map(b, False)
    used_a, used_b = byte_map(a, True), byte_map(b, True)
    hard, soft = [], []
    seen = set()
    for off in sorted(set(full_a) & set(full_b)):
        if full_a[off] != full_b[off]:
            key = (full_a[off], full_b[off])
            if key in seen:
                continue
            seen.add(key)
            msg = "+0x%X: %s@0x%X vs %s@0x%X" % (off, full_a[off][0], full_a[off][1], full_b[off][0], full_b[off][1])
            if off in used_a and off in used_b:
                hard.append(msg)
            else:
                soft.append(msg + ("" if off in used_a or off in used_b else " (neither used)")
                            + (" (only first used)" if off in used_a and off not in used_b else "")
                            + (" (only second used)" if off in used_b and off not in used_a else ""))
    size_note = []
    if la and lb and la[0] != lb[0]:
        size_note.append("size 0x%X vs 0x%X%s" % (la[0], lb[0],
                         "" if not (a.size_used and b.size_used) else " (both files use the size)"))
    if hard:
        return "HARD", hard + soft + size_note
    if soft or (size_note and a.size_used and b.size_used):
        return "SOFT", soft + size_note
    return "COMPATIBLE", size_note


def is_padlike(name, t):
    return bool(re.match(r'^(pad|_pad|filler|unused)', name or ""))


# --------------------------------------------------------------------------
# report

def short(path):
    return path.replace("src/", "").replace("include/", "include/")


def run(args):
    files = sorted(GF.game_files())
    sdk_files = []
    for d in SDK_DIRS:
        sdk_files += sorted(os.path.relpath(f, ROOT) for f in glob.glob(os.path.join(ROOT, d, "**", "*.c"), recursive=True))
    tus, sdk_tus, failed = [], [], []
    for f in files:
        tus.append(load(f))
    for f in sdk_files:
        try:
            sdk_tus.append(load(f))
        except Exception as e:      # the SDK sources are only a reference here
            failed.append((f, str(e).splitlines()[0][:100]))
    syms = symbol_table()
    if args.check_cc1:
        return check_cc1(tus)

    head = []
    fn_report, fn_stats = report_functions(tus, sdk_tus)
    gl_report, gl_stats = report_globals(tus, syms)
    st_report, st_stats = report_structs(tus)

    def write(name, text):
        with open(os.path.join(OUT, name), "w") as f:
            f.write(text)

    banner = "<!-- generated by notes/reconcile/inventory.py; do not edit by hand -->\n"
    write("inventory_functions.md", banner + fn_report)
    write("inventory_globals.md", banner + gl_report)
    write("inventory_structs.md", banner + st_report)

    typed = sum(t.typed for t in tus)
    untyped = sum(t.untyped for t in tus)
    head.append(banner)
    head.append("# Declaration inventory\n")
    head.append("Generated by `notes/reconcile/inventory.py` (see its docstring for how to run it).\n")
    head.append("Scope: %d game files (tools/refactor/files.tsv); %d SDK files parsed for their"
                " definitions only%s.\n" % (len(tus), len(sdk_tus),
                                            "" if not failed else ", %d not parseable" % len(failed)))
    head.append("Expression typing resolved %d of %d identifier and member references (%.1f%%); the"
                " rest are macros' leftovers or members of incomplete types, and are not counted as"
                " uses.\n" % (typed, typed + untyped, 100.0 * typed / max(1, typed + untyped)))
    head.append("## Headline numbers\n")
    head.append("| | |\n|---|---|")
    for k, v in fn_stats + gl_stats + st_stats:
        head.append("| %s | %s |" % (k, v))
    head.append("")
    head.append("Details: `inventory_functions.md`, `inventory_globals.md`, `inventory_structs.md`.\n")
    if failed:
        head.append("## SDK files that did not parse (reference only)\n")
        for f, e in failed:
            head.append("- `%s`: %s" % (f, e))
        head.append("")
    write("INVENTORY.md", "\n".join(head))
    if args.json:
        dump_json(tus, syms, args.json)
    print("\n".join("%-70s %s" % (k, v) for k, v in fn_stats + gl_stats + st_stats))


def proto(d):
    return spell(d.t, d.name)


def fn_class(defn, other):
    """How another declaration relates to the definition."""
    a, b = defn.t, other.t
    if not isinstance(b, Fn):
        return "NOT-A-FUNCTION", ""
    if deep(a) == deep(b):
        return "SAME", ""
    notes = []
    if b.params is None:
        notes.append("unprototyped ()")
    elif a.params is not None and len(a.params) != len(b.params):
        notes.append("%d parameters, definition has %d" % (len(b.params), len(a.params)))
    else:
        for i, (pa, pb) in enumerate(zip(a.params or [], b.params or [])):
            if abi(pa) != abi(pb):
                notes.append("arg%d %s, definition %s" % (i, spell(pb), spell(pa)))
    if abi(a.ret) != abi(b.ret):
        notes.append("returns %s, definition %s" % (spell(b.ret), spell(a.ret)))
    if a.variadic != b.variadic:
        notes.append("variadic differs")
    if notes:
        return "ABI", "; ".join(notes)
    return "NAMES", "pointee or struct names only"


def report_functions(tus, sdk_tus):
    defs = {}
    for tu in tus + sdk_tus:
        for d in tu.decls:
            if d.kind == "fndef" and d.storage != "static":
                defs.setdefault(d.name, d)
    game_defs = {n: d for n, d in defs.items() if not d.tu.startswith(SDK_DIRS)}
    by_name = collections.defaultdict(list)
    for tu in tus:
        seen = set()
        for d in tu.decls:
            if d.kind == "fn":
                key = (d.name, d.origin)
                if key not in seen:
                    seen.add(key)
                    by_name[d.name].append(d)
    calls = collections.defaultdict(lambda: collections.Counter())
    callargs = collections.defaultdict(list)
    for tu in tus:
        for name, nargs, origin, fn in tu.calls:
            calls[name][tu.path] += 1
            callargs[name].append((tu.path, nargs, origin, fn))

    out = []
    out.append("# Functions\n")
    out.append("`SAME` same spelling apart from parameter names; `NAMES` only the names of pointed-to"
               " types differ (no caller's code can depend on it); `ABI` the class, width, count or"
               " return differs, which under this compiler changes the caller's code whenever the"
               " argument is not already of the declared type.\n")
    n_same = n_names = n_abi = 0
    n_defs_declared = 0
    flagged = []
    clean = []
    seen_origin = set()
    for name in sorted(defs, key=lambda n: (defs[n].tu.startswith(SDK_DIRS), n)):
        d = defs[name]
        others = []
        for o in by_name.get(name, []):
            if (name, o.origin) in seen_origin:
                continue
            seen_origin.add((name, o.origin))
            others.append(o)
        rows = []
        worst = "SAME"
        for o in others:
            cls, note = fn_class(d, o)
            if o.tu == d.tu and cls == "SAME":
                continue
            rows.append((o, cls, note))
            if cls == "ABI" or cls == "NOT-A-FUNCTION":
                worst = "ABI"
                n_abi += 1
            elif cls == "NAMES":
                n_names += 1
                if worst == "SAME":
                    worst = "NAMES"
            else:
                n_same += 1
        argn = []
        want = None if not isinstance(d.t, Fn) or d.t.params is None else len(d.t.params)
        if want is not None and not d.t.variadic:
            for path, nargs, origin, fn in callargs.get(name, []):
                if nargs != want:
                    argn.append("%s in %s passes %d argument%s" % (origin, fn, nargs, "" if nargs == 1 else "s"))
        imp = [tu.path for tu in tus if tu.implicit.get(name)]
        if not rows and not argn and not imp:
            continue
        n_defs_declared += 1
        block = []
        sdk = " (SDK)" if d.tu.startswith(SDK_DIRS) else ""
        block.append("### `%s`%s%s\n" % (name, sdk, "" if worst == "SAME" and not argn and not imp else "  -- **%s**" % (worst if worst != "SAME" else "CALLS")))
        block.append("defined `%s`: `%s`\n" % (d.origin, proto(d)))
        if rows:
            block.append("| declared at | scope | prototype | calls in that file | |")
            block.append("|---|---|---|---|---|")
            for o, cls, note in rows:
                block.append("| `%s` | %s | `%s` | %d | %s%s |" % (
                    o.origin, o.scope or "file", proto(o), calls[name].get(o.tu, 0), cls,
                    (": " + note) if note else ""))
            block.append("")
        for a in argn:
            block.append("- argument count: %s" % a)
        for p in imp:
            block.append("- called with no declaration in scope (implicit `int %s()`) in `%s`" % (name, p))
        block.append("")
        (flagged if (worst != "SAME" or argn or imp) else clean).append("\n".join(block))
    out.append("## Defined in C, declared elsewhere, with a difference\n")
    out += flagged
    out.append("## Defined in C, declared elsewhere, all declarations agree\n")
    out += clean

    # not defined in C
    undef = []
    n_undef_conf = 0
    n_undef_multi = 0
    for name in sorted(by_name):
        if name in defs:
            continue
        ds = by_name[name]
        origins = {}
        for o in ds:
            origins.setdefault(o.origin, o)
        ds = list(origins.values())
        if len(ds) < 2:
            continue
        n_undef_multi += 1
        variants = collections.defaultdict(list)
        for o in ds:
            variants[spell(o.t, "")].append(o)
        if len(variants) < 2:
            continue
        abis = {repr(fn_abi(o.t)) if isinstance(o.t, Fn) else "?" for o in ds}
        cls = "ABI" if len(abis) > 1 else "NAMES"
        n_undef_conf += 1
        block = ["### `%s`  -- **%s**\n" % (name, cls)]
        for sp, os_ in sorted(variants.items(), key=lambda kv: -len(kv[1])):
            block.append("- `%s` -- %s" % (spell(os_[0].t, name), ", ".join("`%s`" % o.origin for o in os_)))
        block.append("")
        undef.append("\n".join(block))
    out.append("## Not defined in C (assembly or library), declared in several places that differ\n")
    out += undef

    imp_all = collections.Counter()
    for tu in tus:
        for name, c in tu.implicit.items():
            imp_all[(name, tu.path)] += c
    out.append("## Calls with no declaration in scope\n")
    for (name, path), c in sorted(imp_all.items()):
        out.append("- `%s` in `%s` (%d call%s)" % (name, path, c, "" if c == 1 else "s"))
    out.append("")

    in_header = len({n for n in by_name for o in by_name[n] if o.origin.startswith("include/") and not o.origin.startswith("include/PR/")})
    local_decls = sum(1 for n in game_defs for o in by_name.get(n, [])
                      if not o.origin.startswith("include/") and o.tu != game_defs[n].tu)
    marks = 0
    for tu in tus:
        marks += open(os.path.join(ROOT, tu.path)).read().count("/* PROTOTYPE EXCEPTION")
    stats = [
        ("prototypes in the module headers (include/)", in_header),
        ("declarations of C-defined functions still written in a caller's .c", local_decls),
        ("callers kept on their own declaration (PROTOTYPE EXCEPTION)", marks),
        ("functions defined in C (game files)", len(game_defs)),
        ("... of those, declared outside their definition somewhere", sum(1 for n in game_defs if any(o.tu != game_defs[n].tu or o.origin.startswith("include/") for o in by_name.get(n, [])))),
        ("declarations of C-defined functions that agree with the definition (SAME)", n_same),
        ("... that differ only in pointee/struct names (NAMES)", n_names),
        ("... that differ in class, width, count or return (ABI)", n_abi),
        ("functions not defined in C, declared in 2+ places", n_undef_multi),
        ("... of those with differing declarations", n_undef_conf),
        ("calls with no declaration in scope (name, file)", len(imp_all)),
    ]
    return "\n".join(out) + "\n", stats


def member_at(t, off):
    """Path and type of the member that starts at, or covers, byte `off` of t."""
    path = ""
    while True:
        if isinstance(t, Rec):
            lay = layout(t)
            if lay is None:
                return path, None, off
            for o, s, name, ft in lay[2]:
                if o <= off < o + max(s, 1):
                    path += "." + (name or "?")
                    t = ft
                    off -= o
                    break
            else:
                return path + "+0x%X (no member)" % off, None, off
            if off == 0 and not isinstance(t, (Rec, Arr)):
                return path, t, 0
            if off == 0:
                return path, t, 0
            continue
        if isinstance(t, Arr):
            sa = size_align(t.of)
            if not sa or sa[0] == 0:
                return path, None, off
            i = off // sa[0]
            path += "[%d]" % i
            off -= i * sa[0]
            t = t.of
            if off == 0:
                return path, t, 0
            continue
        return path + ("+0x%X" % off if off else ""), (t if off == 0 else None), off


def report_globals(tus, syms):
    by_addr = collections.defaultdict(list)
    noaddr = collections.defaultdict(list)
    for tu in tus:
        seen = set()
        for d in tu.decls:
            if d.kind != "obj":
                continue
            a = addr_of(d.name, syms)
            (by_addr[a] if a is not None else noaddr[d.name]).append(d)
    # merge identical-origin declarations (a header seen by many files)
    def uniq(ds):
        m = {}
        for d in ds:
            k = (d.origin, d.name)
            if k in m:
                m[k].uses_by.update({d.tu: d.uses})
            else:
                d.uses_by = {d.tu: d.uses}
                m[k] = d
        return list(m.values())

    out = ["# Globals\n"]
    out.append("An address is listed when it is declared from more than one place (two files, or two"
               " declarations in one file). `uses` counts the references to that declaration in the"
               " declaring file.\n")
    n_multi = n_type = n_names = n_bound = 0
    type_blocks, name_blocks, same_blocks = [], [], []
    all_addrs = dict(by_addr)
    for name, ds in noaddr.items():
        all_addrs[name] = ds
    for a in sorted(all_addrs, key=lambda x: (isinstance(x, str), x)):
        ds = uniq(all_addrs[a])
        if len(ds) < 2:
            continue
        n_multi += 1
        variants = collections.defaultdict(list)
        for d in ds:
            variants[(d.name, spell(d.t, ""))].append(d)
        label = ("0x%08X" % a) if isinstance(a, int) else a
        if len(variants) == 1:
            (nm, sp), dd = list(variants.items())[0]
            same_blocks.append("- `%s` `%s` -- %d declarations: %s" % (
                label, spell(dd[0].t, nm), len(dd), ", ".join("`%s`" % short(d.tu if not d.origin.startswith("include/") else d.origin) for d in dd)))
            continue
        shapes = {repr(shape(d.t)) for d in ds}
        # an unknown array bound against a known one is not a type disagreement
        def unbounded(t):
            return shape(Arr(t.of, None)) if isinstance(t, Arr) else shape(t)
        loose = {repr(unbounded(d.t)) for d in ds}
        if len(shapes) == 1:
            cls = "NAMES"
            n_names += 1
        elif len(loose) == 1:
            cls = "BOUND"
            n_bound += 1
        else:
            cls = "TYPE"
            n_type += 1
        block = ["### `%s`  -- **%s**\n" % (label, cls)]
        for (nm, sp), dd in sorted(variants.items(), key=lambda kv: -len(kv[1])):
            sa = size_align(dd[0].t)
            block.append("- `%s`%s -- %s" % (
                spell(dd[0].t, nm), " (0x%X bytes)" % sa[0] if sa else "",
                ", ".join("`%s`%s (%d use%s)" % (d.origin, (" in " + d.scope) if d.scope else "", d.uses,
                                                  "" if d.uses == 1 else "s") for d in dd)))
        block.append("")
        (type_blocks if cls == "TYPE" else name_blocks).append("\n".join(block))

    # member versus free-standing
    objs = []
    for a, ds in by_addr.items():
        for d in uniq(ds):
            sa = size_align(d.t)
            base = d.t
            while isinstance(base, Arr):
                base = base.of
            ext = sa[0] if sa else None
            objs.append((a, ext, d))
    objs.sort(key=lambda x: x[0])
    containers = [(a, e, d) for a, e, d in objs if e and e > 4]
    mv = collections.defaultdict(lambda: collections.defaultdict(list))   # base addr -> inner addr -> [(inner decl, container decl)]
    cont_decls = collections.defaultdict(list)
    for a, e, d in containers:
        cont_decls[a].append(d)
    import bisect
    addrs = [o[0] for o in objs]
    for ca, ce, cd in containers:
        i = bisect.bisect_right(addrs, ca)
        while i < len(objs) and objs[i][0] < ca + ce:
            ia, ie, idecl = objs[i]
            mv[ca][ia].append((idecl, cd))
            i += 1
    mv_blocks = []
    n_mv_addr = 0
    n_mv_cont = 0
    inner_seen = set()
    for ca in sorted(mv):
        inner = mv[ca]
        n_mv_cont += 1
        block = ["### object at `0x%08X`\n" % ca]
        block.append("declared whole as:")
        seen = set()
        for d in cont_decls[ca]:
            sa = size_align(d.t)
            k = (d.origin)
            if k in seen:
                continue
            seen.add(k)
            block.append("- `%s` (0x%X bytes, to 0x%08X) at `%s`%s" % (spell(d.t, d.name), sa[0], ca + sa[0], d.origin,
                                                                   (" in " + d.scope) if d.scope else ""))
        block.append("")
        block.append("addresses inside it that are also declared as symbols of their own:\n")
        block.append("| address | offset | free-standing declaration | at | uses | member there, per the widest whole declaration |")
        block.append("|---|---|---|---|---|---|")
        widest = max(cont_decls[ca], key=lambda d: size_align(d.t)[0])
        for ia in sorted(inner):
            done = set()
            for idecl, cd in inner[ia]:
                if idecl.origin in done:
                    continue
                done.add(idecl.origin)
                inner_seen.add(ia)
                path, mt, rem = member_at(widest.t, ia - ca)
                if mt is None:
                    mem = "`%s` (no member starts there)" % path
                else:
                    agree = "" if shape(mt) == shape(idecl.t) or (isinstance(idecl.t, Arr) and idecl.t.n is None and isinstance(mt, Arr) and shape(mt.of) == shape(idecl.t.of)) else " **type differs**"
                    mem = "`%s`: `%s`%s" % (path, spell(mt), agree)
                block.append("| `0x%08X` | +0x%X | `%s` | `%s`%s | %d | %s |" % (
                    ia, ia - ca, spell(idecl.t, idecl.name), idecl.origin, (" in " + idecl.scope) if idecl.scope else "",
                    idecl.uses, mem))
        block.append("")
        mv_blocks.append("\n".join(block))
    n_mv_addr = len(inner_seen)

    out.append("## Member in one declaration, free-standing symbol in another\n")
    out.append("An address that lies inside the extent of an object some file declares whole, and that a"
               " file (possibly the same one) also declares as a symbol of its own. Extents are the"
               " declared ones; an object declared too large shows up here as well, so each row is a"
               " question, not a verdict.\n")
    out += mv_blocks
    out.append("## Same address, types differ\n")
    out += type_blocks
    out.append("## Same address, same layout, different spelling (struct or typedef names, or the symbol's name)\n")
    out += name_blocks
    out.append("## Same address, same declaration, repeated\n")
    out += same_blocks
    out.append("")
    in_header = len({d.name for tu in tus for d in tu.decls if d.kind == "obj" and d.origin.startswith("include/") and not d.origin.startswith("include/PR/")})
    stats = [
        ("globals in the module headers (include/)", in_header),
        ("global addresses declared from 2+ places", n_multi),
        ("... whose declared types differ in layout (TYPE)", n_type),
        ("... that differ only in an array bound (BOUND)", n_bound),
        ("... that differ only in type or symbol spelling (NAMES)", n_names),
        ("objects declared whole that contain separately declared addresses", n_mv_cont),
        ("addresses declared free-standing inside such an object", n_mv_addr),
    ]
    return "\n".join(out) + "\n", stats


def rec_table(variants):
    """Field-by-field table of several definitions of one name."""
    offs = set()
    lays = []
    for recs in variants:
        lay = layout(recs[0])
        lays.append(lay)
        if lay:
            offs.update(o for o, s, n, t in lay[2])
    hdr = "| offset | " + " | ".join("variant %d" % (i + 1) for i in range(len(variants))) + " |"
    rows = [hdr, "|---|" + "---|" * len(variants)]
    for off in sorted(offs):
        cells = []
        for recs, lay in zip(variants, lays):
            c = []
            if lay:
                for o, s, n, t in lay[2]:
                    if o == off:
                        used = any(n in r.used for r in recs)
                        c.append("`%s`%s" % (spell(t, n or ""), "" if used else " (unused)"))
            cells.append("<br>".join(c))
        rows.append("| 0x%X | %s |" % (off, " | ".join(cells)))
    cells = []
    for recs, lay in zip(variants, lays):
        cells.append("0x%X%s" % (lay[0], "" if any(r.size_used for r in recs) else " (size unused)") if lay else "incomplete")
    rows.append("| size | %s |" % " | ".join(cells))
    return rows


def report_structs(tus):
    by_name = collections.defaultdict(list)
    allrecs = []
    for tu in tus:
        for r in tu.recs:
            if r.fields is None:
                continue
            r.tu = tu.path
            allrecs.append(r)
    # a struct defined in a header reaches several TUs: fold by origin
    folded = {}
    for r in allrecs:
        k = r.origin
        if k in folded:
            folded[k].used |= r.used
            folded[k].size_used |= r.size_used
            folded[k].tus |= r.tus
        else:
            folded[k] = r
    allrecs = list(folded.values())
    for r in allrecs:
        if r.names or r.tag:
            for nm in (r.names or ["%s %s" % (r.kind, r.tag)]):
                by_name[nm].append(r)

    out = ["# Structs\n"]
    out.append("`(unused)` marks a member no expression in the defining file reaches; `(size unused)` a"
               " definition whose size the file never relies on. Verdicts between two definitions:"
               " `IDENTICAL` same offsets and scalar types; `COMPATIBLE` they never describe the same"
               " byte differently, so the union of the two is a consistent struct; `SOFT` they do, but"
               " only at bytes that at most one of the two files uses; `HARD` both files use a byte"
               " they describe differently.\n")
    n_multi = n_ident = n_compat = n_soft = n_hard = 0
    blocks = {"HARD": [], "SOFT": [], "COMPATIBLE": [], "IDENTICAL": []}
    for name in sorted(by_name):
        recs = by_name[name]
        if len(recs) < 2:
            continue
        n_multi += 1
        groups = collections.defaultdict(list)
        for r in recs:
            groups[repr(shape(r))].append(r)
        variants = sorted(groups.values(), key=lambda g: -len(g))
        worst = "IDENTICAL"
        notes = []
        order = ["IDENTICAL", "COMPATIBLE", "SOFT", "HARD"]
        for i in range(len(variants)):
            for j in range(i + 1, len(variants)):
                v, conf = compare_recs(variants[i][0], variants[j][0])
                # use evidence from every file of the variant, not just the first
                if v in ("SOFT", "HARD"):
                    ua = set().union(*[r.used for r in variants[i]])
                    ub = set().union(*[r.used for r in variants[j]])
                    sa_, sb_ = variants[i][0], variants[j][0]
                    old = (sa_.used, sb_.used, sa_.size_used, sb_.size_used)
                    sa_.used, sb_.used = ua, ub
                    sa_.size_used = any(r.size_used for r in variants[i])
                    sb_.size_used = any(r.size_used for r in variants[j])
                    v, conf = compare_recs(sa_, sb_)
                    sa_.used, sb_.used, sa_.size_used, sb_.size_used = old
                if order.index(v) > order.index(worst):
                    worst = v
                notes.append("- variant %d vs %d: **%s**%s" % (i + 1, j + 1, v, ("; " + "; ".join(conf[:12]) + (" ..." if len(conf) > 12 else "")) if conf else ""))
        block = ["### `%s`  -- %d definitions, %d layout%s -- **%s**\n" % (
            name, len(recs), len(variants), "" if len(variants) == 1 else "s", worst)]
        for i, g in enumerate(variants):
            lay = layout(g[0])
            block.append("- variant %d (%s): %s" % (i + 1, "0x%X bytes" % lay[0] if lay else "incomplete",
                                                    ", ".join("`%s`" % r.origin for r in g)))
        block.append("")
        if len(variants) > 1:
            block += notes
            block.append("")
            block += rec_table(variants)
            block.append("")
        blocks[worst].append("\n".join(block))
        if worst == "IDENTICAL":
            n_ident += 1
        elif worst == "COMPATIBLE":
            n_compat += 1
        elif worst == "SOFT":
            n_soft += 1
        else:
            n_hard += 1
    out.append("## One name, several definitions: both files use a byte they describe differently (HARD)\n")
    out += blocks["HARD"]
    out.append("## One name, several definitions: conflicting, at bytes at most one file uses (SOFT)\n")
    out += blocks["SOFT"]
    out.append("## One name, several definitions: different but consistent (COMPATIBLE)\n")
    out += blocks["COMPATIBLE"]
    out.append("## One name, several definitions, all the same layout (IDENTICAL)\n")
    out += blocks["IDENTICAL"]

    # different names, same layout
    by_shape = collections.defaultdict(list)
    for r in allrecs:
        if not (r.names or r.tag):
            continue
        lay = layout(r)
        if lay is None:
            continue
        by_shape[repr(shape(r))].append(r)
    same = []
    n_pairs = 0
    n_groups = 0
    for sh, recs in sorted(by_shape.items(), key=lambda kv: (-layout(kv[1][0])[0], kv[0])):
        names = collections.defaultdict(list)
        for r in recs:
            names[r.name].append(r)
        if len(names) < 2:
            continue
        n_groups += 1
        k = len(names)
        n_pairs += k * (k - 1) // 2
        lay = layout(recs[0])
        desc = ", ".join("0x%X %s" % (o, spell(t)) for o, s, n, t in lay[2][:8]) + (" ..." if len(lay[2]) > 8 else "")
        block = ["- **0x%X bytes** { %s }" % (lay[0], desc)]
        for nm, rs in sorted(names.items()):
            block.append("  - `%s`: %s" % (nm, ", ".join("`%s`" % r.origin for r in rs)))
        same.append("\n".join(block))
    out.append("## Differently named structs with the same layout\n")
    out.append("Same size, same member offsets, same scalar types (pointers compare equal whatever they"
               " point to). Small layouts coincide by chance; the names and the addresses they are bound"
               " to in `inventory_globals.md` say which of these are one type.\n")
    out += same
    out.append("")
    stats = [
        ("types in the module headers (include/)", sum(1 for r in allrecs if (r.names or r.tag) and r.origin.startswith("include/") and not r.origin.startswith("include/PR/"))),
        ("struct/union definitions (named)", sum(1 for r in allrecs if r.names or r.tag)),
        ("struct names defined 2+ times", n_multi),
        ("... all definitions identical in layout", n_ident),
        ("... different but consistent (COMPATIBLE)", n_compat),
        ("... conflicting where at most one file uses the bytes (SOFT)", n_soft),
        ("... conflicting where both files use the bytes (HARD)", n_hard),
        ("groups of differently named structs with one layout", n_groups),
        ("... pairs of names", n_pairs),
    ]
    return "\n".join(out) + "\n", stats


def dump_json(tus, syms, path):
    data = {}
    for tu in tus:
        data[tu.path] = {
            "decls": [dict(name=d.name, kind=d.kind, type=spell(d.t, ""), decl=spell(d.t, d.name), origin=d.origin,
                           storage=d.storage, scope=d.scope, uses=d.uses,
                           size=(size_align(d.t) or [None])[0], addr=addr_of(d.name, syms)) for d in tu.decls],
            "recs": [dict(name=r.name, names=r.names, tag=r.tag, origin=r.origin, used=sorted(u for u in r.used if u),
                          size_used=r.size_used, size=(layout(r) or [None])[0],
                          fields=[dict(off=o, size=s, name=n, type=spell(t, "")) for o, s, n, t in (layout(r) or (0, 0, []))[2]])
                     for r in tu.recs if r.fields is not None],
            "calls": tu.calls,
            "implicit": dict(tu.implicit),
            "pragmas": tu.pragmas,
        }
    with open(path, "w") as f:
        json.dump(data, f, indent=1)


def check_cc1(tus):
    """Compile sizeof/offsetof for every named struct with the project compiler."""
    bad = 0
    total = 0
    tmp = os.path.join(ROOT, "build", "reconcile_check")
    os.makedirs(tmp, exist_ok=True)
    for tu in tus:
        named = [r for r in tu.recs if r.fields is not None and r.names and layout(r)]
        if not named:
            continue
        txt, _ = preprocess(tu.path)
        want = []
        extra = ["\nconst int reconcile_layout_table[] = {"]
        for r in named:
            lay = layout(r)
            extra.append("  sizeof(%s)," % r.names[0])
            want.append((r.names[0], "sizeof", lay[0]))
            for o, s, n, t in lay[2]:
                if n:
                    extra.append("  (int)&((%s *)0)->%s," % (r.names[0], n))
                    want.append((r.names[0], n, o))
        extra.append("  0 };\n")
        base = os.path.join(tmp, os.path.basename(tu.path))
        with open(base + ".i", "w") as f:
            f.write(txt + "\n".join(extra))
        p = subprocess.run([os.path.join(ROOT, "tools/sn272/cc1-sn0001"), base + ".i", "-o", base + ".s", "-O0", "-G0", "-quiet"],
                           capture_output=True, text=True, cwd=ROOT)
        s = open(base + ".s").read()
        m = re.search(r'reconcile_layout_table:\n((?:\s*\.word\s+\S+\n)+)', s)
        if not m:
            print("no table in", tu.path, p.stderr[-300:])
            bad += 1
            continue
        got = [int(x, 0) for x in re.findall(r'\.word\s+(\S+)', m.group(1))]
        for (rn, fn, w), g in zip(want, got):
            total += 1
            if w != g:
                bad += 1
                print("MISMATCH %s %s.%s: script 0x%X, cc1 0x%X" % (tu.path, rn, fn, w, g))
    print("checked %d sizes and offsets against cc1, %d mismatches" % (total, bad))
    return 1 if bad else 0


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", help="also write the raw tables to this file")
    ap.add_argument("--check-cc1", action="store_true", help="verify the layout rules against the project compiler")
    sys.exit(run(ap.parse_args()) or 0)
