#!/usr/bin/env python3
"""
Inventory of what a native (64-bit, little-endian) source port of Glover would
have to change: the site lists behind notes/PORT.md.

It reuses notes/reconcile/inventory.py's preprocessing, parser and expression
typing (as tools/magic.py does) over the game's C (src/game, lib/audiodrv,
lib/libsn), adds a few regex passes over the raw source for what the parser
cannot see (macros, comments, inline assembly), and, when assets_dump/ exists,
histograms the F3DEX commands of every display list in the object banks.

Categories (the numbering of notes/PORT.md):

  1 ptrint    pointer <-> integer: casts, implicit conversions, the integer
              slots (members, globals, parameters, locals) that hold addresses,
              KSEG0/KSEG1 arithmetic, literal addresses, integer tables of
              addresses
  2 reloc     in-place relocation of loaded blobs: self+base stores and calls
              to the relocation helpers; the records (and their pointer
              members) a loader patches
  3 gfx       display-list words built by hand, gbi macros, opcodes, addresses
              packed into words, matrices and vertices; asset display lists
  4 endian    pointer casts that reinterpret bytes, byte assembly by shifts,
              script reads of multi-byte values, unions, bitfields
  5 sdk       every libultra / libaudio / sprite / gu / libc / host-I/O call by
              subsystem, literal hardware addresses
  6 sizes     literal sizes of copies, clears and allocations against the
              record they fill; raw-offset record views; byte strides
  7 timing    frame interval, clocks, retrace and audio-rate sites
  8 behave    double literals, float -> unsigned conversions, inline assembly,
              inline functions, documented oddities

Run from the repository root:

    nix-shell shell.nix --run "nix-shell -p 'python3.withPackages(p: [p.pycparser])' \\
        --run 'python3 tools/portscan.py'"

Writes notes/port/*.md (one table per category plus summary.md) and, with
--json FILE, every site. Re-run after code changes; the counts in
notes/PORT.md come from summary.md.
"""
import argparse
import collections
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
import inventory as INV  # noqa: E402
from pycparser import c_ast, c_generator  # noqa: E402

OUT = os.path.join(ROOT, "notes", "port")
GEN = c_generator.CGenerator()

# --------------------------------------------------------------------------
# tables

# The SDK and runtime entry points by subsystem. A call is classified by exact
# name first, then by prefix.
SUBSYSTEMS = [
    ("boot/OS", ["osInitialize"]),
    ("threads", ["osCreateThread", "osStartThread", "osStopThread", "osSetThreadPri", "osGetThreadPri",
                 "osYieldThread", "osDestroyThread"]),
    ("messages/events", ["osCreateMesgQueue", "osSendMesg", "osRecvMesg", "osJamMesg", "osSetEventMesg",
                         "osSetIntMask"]),
    ("timers/clock", ["osGetCount", "osGetTime", "osSetTime", "osSetTimer", "osStopTimer"]),
    ("PI/ROM DMA", ["osPiStartDma", "osEPiStartDma", "osPiRawReadIo", "osPiReadIo", "osCartRomInit",
                    "osDriveRomInit", "osCreatePiManager", "osPiGetStatus"]),
    ("cache/TLB/address", ["osInvalDCache", "osInvalICache", "osWritebackDCache", "osWritebackDCacheAll",
                           "osVirtualToPhysical", "osPhysicalToVirtual", "osMapTLB", "osUnmapTLB"]),
    ("VI/video", ["osCreateViManager", "osViSetMode", "osViSetEvent", "osViSwapBuffer", "osViBlack",
                  "osViGetCurrentFramebuffer", "osViGetNextFramebuffer", "osViSetSpecialFeatures",
                  "osViSetYScale", "osViSetXScale", "osViRepeatLine", "osViFade"]),
    ("RSP tasks", ["osSpTaskLoad", "osSpTaskStartGo", "osSpTaskYield", "osSpTaskYielded"]),
    ("AI/audio DAC", ["osAiGetLength", "osAiSetFrequency", "osAiSetNextBuffer", "osAiGetStatus"]),
    ("SI/controllers", ["osContInit", "osContStartReadData", "osContGetReadData", "osContStartQuery",
                        "osContGetQuery", "osContReset"]),
    ("SI/EEPROM", ["osEepromProbe", "osEepromLongRead", "osEepromLongWrite", "osEepromRead",
                   "osEepromWrite"]),
    ("host I/O (SN)", ["PCopen", "PCwrite", "PCclose", "PCread", "PCcreat", "PClseek", "PCinit"]),
    ("libc", ["memcpy", "bcopy", "bzero", "memset", "memFill", "strlen", "strcpy", "strcmp", "sprintf",
              "printf", "osSyncPrintf"]),
    ("libm", ["sinf", "cosf", "sqrtf"]),
    ("libgcc", ["__udivdi3", "__divdi3", "__umoddi3", "__moddi3", "__udivmoddi4"]),
]
PREFIXES = [("al", "libaudio"), ("_init_lpfilter", "libaudio"), ("gu", "gu (matrices)"),
            ("sp", "sprite library"), ("sn_", "host I/O (SN)")]
SUB_OF = {n: s for s, ns in SUBSYSTEMS for n in ns}
SUB_OF.update({n: "host I/O (SN)" for n in ("snInit", "snCommandLoop", "snPiRead", "snPiWrite", "snMemTransfer")})
SUB_OF["sprintf"] = "libc (sprintf)"
# Not SDK although the prefix says so.
NOT_SDK = {"sprDrawList", "spikesUpdate", "spBtweenUpdate"}

# What a port layer of each kind supplies, as their own documentation states
# it (notes/PORT.md cites the pages): LUS = libultraship's porting guide,
# MR = N64ModernRuntime's README (ultramodern + librecomp).
PROVIDES = {
    "boot/OS": "both: not needed (host entry point)",
    "threads": "MR: threads; LUS: guide says stub thread creation, LUS runs its own",
    "messages/events": "MR: message queues; LUS: not listed",
    "timers/clock": "MR: timers, VI timing; LUS: not listed",
    "PI/ROM DMA": "MR (librecomp): PI DMA from the ROM; LUS: assets from an archive instead",
    "cache/TLB/address": "no-ops on a host",
    "VI/video": "MR: VI timing (renderer RT64 supplied by the project); LUS: own window/swap",
    "RSP tasks": "MR: RSP task handling; LUS: display lists go to its Fast3D renderer",
    "AI/audio DAC": "MR: audio (samples via project callback); LUS: PC audio drivers only",
    "SI/controllers": "MR: controllers; LUS: controllers (SDL)",
    "SI/EEPROM": "MR (librecomp): EEPROM saving; LUS: not listed",
    "host I/O (SN)": "neither: replace with stdio or drop (debug-only)",
    "libc": "host libc",
    "libc (sprintf)": "host libc",
    "libm": "host libm (single-precision results may differ in the last bit)",
    "libgcc": "host compiler",
    "libaudio": "neither: build lib/libultra/src/libaudio for the host + a C aspMain (audio ABI) mixer",
    "gu (matrices)": "build lib/libultra/src/gu for the host (or LUS's reimplementation)",
    "sprite library": "neither: build lib/libultra/src/sp for the host; its output is F3DEX commands",
}

# Functions whose argument is a byte count: (callee, size arg, destination arg).
SIZE_FUNCS = {"memcpy": (2, 0), "bcopy": (2, 1), "bzero": (1, 0), "memZero": (1, 0), "memset": (2, 0),
              "memFill": (2, 0), "osInvalDCache": (1, 0), "osWritebackDCache": (1, 0),
              "landRead": (2, 0), "jalloc": (0, None), "romRead": (2, 1)}

# The typed script readers over landRead (landload.c, nmeai.c): the field type
# is in the name, so the port swaps there; listed, not counted as raw reads.
TYPED_READER = re.compile(r"^landRead(U8|S16|U16|S32|U32|F32|Vec3f)(s?)$")

# Relocation helpers (cat 2): the callee and the argument that is the slot.
RELOC_FUNCS = {"objReloc": 0, "sndRelocate": 0}

# The records whose C layout must equal file bytes, by loader: their sizes
# and pointer members are computed from the parsed definitions. Each loader
# is listed in notes/PORT.md with what it patches.
FILE_RECORDS = [
    ("objBankLoad / mdlRelocate / dlRelocate (objbank.c)",
     ["ObjBankEntry", "ActSkel", "MdlNode", "MdlMesh", "MdlSpr", "MdlKey", "Obj", "S1", "Unk80150EA4Obj",
      "Tri", "Uv", "Gfx", "Vtx"]),
    ("texBankLoad (texbank.c)", ["Texture", "TexRecord", "TexPalAnim"]),
    ("sndPlaySong / sndBankInit (sequencer.c)", ["SeqSong", "SeqBank", "ALWaveTable", "ALADPCMloop",
                                                  "ALADPCMBook", "ALADPCMWaveInfo"]),
    ("textLoadFonts / screenSprTile (text.c, screen.c): buf from bank pixels + offset", ["Bitmap"]),
]

TIMING = [
    (r"\bgFrameInterval\b", "frame interval (retraces per game frame)"),
    (r"\bosGetCount\b|\bosGetTime\b|\bOS_CYCLES_TO_\w+|\bOS_USEC_TO_CYCLES\b|\bOS_NSEC_TO_CYCLES\b|\bosClockRate\b",
     "CPU clock reads / conversions"),
    (r"\bosSetTimer\b|\bOS_EVENT_VI\b|\bosViSetEvent\b|\bmeasureRetrace\b|\bgRetrace\w*",
     "retrace / timer events"),
    (r"\bgModeFrames\b|\bgModeTicks\b|\bgGfxFrameCount\b|\bgFrameCount\b",
     "frame counters"),
    (r"\bgSndFieldRate\b|\bgSndFieldUs\b|\bframesPerField\b|\boutputRate\b|\b22050\b|\bosAiSetFrequency\b|\bosAiGetLength\b",
     "audio rate / field timing"),
    (r"\bgProf\w*|\bprofStart\b|\bprofStop\b", "profiler (CPU/RSP/RDP timing)"),
]

ODDITY_RE = re.compile(r"ODDITY|uninitiali[sz]ed|unassigned|past[- ]the[- ]end|out of bounds|overflow|"
                       r"undefined behaviou?r|reads? beyond|reads? past|one past", re.I)
ASM_RE = re.compile(r"\b(__asm__|asm)\s*(volatile\s*)?\(")
GBI_MACRO_RE = re.compile(r"\b(g[s]?(SP|DP)\w+|gsSP\w+|gsDP\w+|gSPDisplayList|gDPPipeSync)\s*\(")

# Integer slots whose verdict is settled: by an owner ruling or because the
# integer is a display-list word.
RULED = {
    "Gfx.w0": "display-list word: integer on the N64 (port: Gfx is 64-bit words, address via macro)",
    "Gfx.w1": "display-list word: integer on the N64 (port: Gfx is 64-bit words, address via macro)",
    "Texture.pixels": "owner ruling 2026-12-09 (Src.unk1C): stays s32 unless ordinary pointer code is byte-identical",
    "Texture.palette": "owner ruling 2026-12-09 (Src.unk20): stays s32 unless ordinary pointer code is byte-identical",
}
# Integer slots known to hold addresses that the conversions alone do not
# show (used to recognise KSEG arithmetic on them).
ADDRESS_SLOTS = {"gGfxFrame", "gFramebuffers[]", "D_8028DA38"}

KSEG_CONSTS = {0x80000000: "K0 base", 0xA0000000: "K1 base", 0x1FFFFFFF: "physical mask",
               0x20000000: "K1-K0", 0x7FFFFFFF: "K0 mask", 0xE0000000: "segment mask"}

# --------------------------------------------------------------------------
# helpers


def is_int(t):
    return isinstance(t, INV.Prim) and t.kind in ("char", "s8", "u8", "s16", "u16", "s32", "u32", "s64", "u64")


def is_float(t):
    return isinstance(t, INV.Prim) and t.kind in ("f32", "f64")


def is_unsigned(t):
    return isinstance(t, INV.Prim) and t.kind in ("u8", "u16", "u32", "u64")


def is_ptr(t):
    return isinstance(t, (INV.Ptr, INV.Arr, INV.Fn))


def pointee(t):
    if isinstance(t, INV.Ptr):
        return t.to
    if isinstance(t, INV.Arr):
        return t.of
    return None


def strip_casts(n):
    while isinstance(n, c_ast.Cast):
        n = n.expr
    return n


def spell(t):
    try:
        return INV.spell(t)
    except Exception:
        return "?"


def has_pointer(t, seen=None):
    """Does a record (or array of records) hold a pointer anywhere?"""
    seen = seen or set()
    while isinstance(t, INV.Arr):
        t = t.of
    if isinstance(t, (INV.Ptr, INV.Fn)):
        return True
    if isinstance(t, INV.Rec):
        if id(t) in seen or t.fields is None:
            return False
        seen.add(id(t))
        return any(has_pointer(ft, seen) for _, ft in t.fields)
    return False


def ptr_members(rec, base=0, prefix="", seen=None):
    """[(offset, name, spelled type)] of every pointer member, nested records
    flattened."""
    out = []
    seen = seen or set()
    lay = INV.layout(rec) if isinstance(rec, INV.Rec) else None
    if lay is None or id(rec) in seen:
        return out
    seen = seen | {id(rec)}
    for off, size, name, t in lay[2]:
        nm = prefix + (name or "")
        tt = t
        while isinstance(tt, INV.Arr):
            tt = tt.of
        if isinstance(tt, (INV.Ptr, INV.Fn)):
            out.append((base + off, nm, spell(t)))
        elif isinstance(tt, INV.Rec):
            out += ptr_members(tt, base + off, nm + ".", seen)
    return out


def subsystem(name):
    if name in SUB_OF:
        return SUB_OF[name]
    if name in NOT_SDK:
        return None
    for p, s in PREFIXES:
        if name.startswith(p) and (len(name) == len(p) or name[len(p)].isupper() or p.endswith("_")
                                   or name == p):
            return s
    return None


def hardcoded_aliases():
    """func_XXXXXXXX = sdkName; lines of linker_scripts/hardcoded_syms.txt."""
    out = {}
    p = os.path.join(ROOT, "linker_scripts", "hardcoded_syms.txt")
    if os.path.exists(p):
        for ln in open(p):
            m = re.match(r"\s*(\w+)\s*=\s*([A-Za-z_]\w*)\s*;", ln)
            if m:
                out[m.group(1)] = m.group(2)
    return out


ALIAS = hardcoded_aliases()


class Src:
    def __init__(self):
        self.cache = {}

    def lines(self, f):
        if f not in self.cache:
            p = os.path.join(ROOT, f)
            self.cache[f] = open(p, errors="replace").read().split("\n") if os.path.exists(p) else []
        return self.cache[f]

    def line(self, f, ln):
        ls = self.lines(f)
        return ls[ln - 1] if 0 < ln <= len(ls) else ""


SRC = Src()


class Site:
    __slots__ = ("cat", "kind", "file", "line", "fn", "slot", "detail", "text")

    def __init__(self, **kw):
        for k in self.__slots__:
            setattr(self, k, kw.get(k))

    def d(self):
        return {k: getattr(self, k) for k in self.__slots__}


# --------------------------------------------------------------------------
# the walk


class PortTU(INV.TU):

    def __init__(self, path):
        super().__init__(path)
        self.types = {}
        self.sites = []
        self.params = []
        self.slot_uses = collections.defaultdict(collections.Counter)   # slot -> {kind: n}
        self.slot_type = {}
        self.inline_fns = []
        self.gfx_words = []

    # ---- bookkeeping
    def add(self, cat, kind, node, slot=None, detail=""):
        c = node.coord if node is not None else None
        f, ln = (c.file, c.line) if c else ("?", 0)
        if not f.startswith(("src/", "lib/", "include/")):
            return
        self.sites.append(Site(cat=cat, kind=kind, file=f, line=ln, fn=self.cur, slot=slot, detail=detail,
                               text=SRC.line(f, ln).strip()))

    def gen(self, n):
        try:
            return GEN.visit(n)
        except Exception:
            return "?"

    # ---- slots (tools/magic.py's, simplified)
    def where(self, name, scopes):
        for i in range(len(scopes) - 1, -1, -1):
            if name in scopes[i]:
                return "param" if i == 0 and self.cur else "local"
        d = self.file_syms.get(name)
        if d is not None:
            return "fn" if d.kind in ("fn", "fndef") else "global"
        return None

    def slot(self, n, scopes):
        n = strip_casts(n)
        if isinstance(n, c_ast.ID):
            w = self.where(n.name, scopes)
            if w == "param" and n.name in self.params:
                return "%s#%s" % (self.cur, n.name)
            if w in ("param", "local"):
                return "%s:%s" % (self.cur, n.name)
            if w == "global":
                return n.name
            return None
        if isinstance(n, c_ast.StructRef):
            rec = self.rec_of(self.types.get(id(n.name)), n.type == "->")
            if rec is None:
                return "?." + n.field.name
            return "%s.%s" % (rec.name.replace("struct ", ""), n.field.name)
        if isinstance(n, c_ast.ArrayRef):
            b = self.slot(n.name, scopes)
            return b + "[]" if b else None
        if isinstance(n, c_ast.UnaryOp) and n.op == "*":
            b = self.slot(n.expr, scopes)
            return b + "*" if b else None
        if isinstance(n, c_ast.UnaryOp) and n.op in ("p++", "p--", "++", "--"):
            return self.slot(n.expr, scopes)
        if isinstance(n, c_ast.Assignment):
            return self.slot(n.lvalue, scopes)
        return None

    def note_slot(self, sl, kind, t):
        if sl is None:
            return
        self.slot_uses[sl][kind] += 1
        if t is not None and sl not in self.slot_type:
            self.slot_type[sl] = spell(t)

    # ---- declarations
    def do_funcdef(self, n):
        t = self.ctype(n.decl.type)
        self.params = list(t.pnames) if isinstance(t, INV.Fn) else []
        if "inline" in (n.decl.funcspec or []):
            c = n.decl.coord
            self.inline_fns.append((c.file, c.line, n.decl.name, "static" in n.decl.storage))
        super().do_funcdef(n)
        self.params = []

    def do_decl(self, n, scope, local_scope=None, scopes=None):
        r = super().do_decl(n, scope, local_scope, scopes)
        # integer tables initialised with addresses
        if n.name and isinstance(n.init, c_ast.InitList):
            t = self.ctype(n.type)
            base = t
            while isinstance(base, INV.Arr):
                base = base.of
            if is_int(base):
                k = 0
                for e in self.flat_init(n.init):
                    e0 = strip_casts(e)
                    if isinstance(e0, c_ast.UnaryOp) and e0.op == "&" or \
                            isinstance(e0, c_ast.ID) and is_ptr(self.lookup(e0.name, scopes or [{}])) or \
                            isinstance(e0, c_ast.Constant) and e0.type == "string":
                        k += 1
                if k:
                    self.add(1, "int table of addresses", n, n.name, "%s, %d address entries" % (spell(t), k))
        return r

    def flat_init(self, il):
        for e in il.exprs:
            if isinstance(e, c_ast.InitList):
                yield from self.flat_init(e)
            elif isinstance(e, c_ast.NamedInitializer):
                yield e.expr
            else:
                yield e

    # ---- expressions
    def _expr(self, n, scopes):
        t = super()._expr(n, scopes)
        if n is None:
            return t
        self.types[id(n)] = t
        try:
            self.inspect(n, t, scopes)
        except RecursionError:
            pass
        return t

    def address_valued(self, n, scopes):
        """An expression that carries an address: pointer-typed, or holding a
        pointer cast to an integer, or an integer slot known to hold one."""
        if is_ptr(self.types.get(id(strip_casts(n)))):
            return True
        for x in self.walk(n):
            if isinstance(x, c_ast.Cast) and is_int(self.types.get(id(x))) and is_ptr(self.types.get(id(x.expr))):
                return True
        sl = self.slot(n, scopes)
        if sl is None:
            return False
        u = self.slot_uses.get(sl, {})
        return sl in ADDRESS_SLOTS or sl in RULED or any(k.startswith("holds address") or k == "int->ptr" for k in u)

    def lit(self, n):
        n = strip_casts(n)
        if isinstance(n, c_ast.Constant) and n.type not in ("string", "char", "float", "double"):
            return self.const(n)
        if isinstance(n, c_ast.UnaryOp) and n.op == "-":
            v = self.lit(n.expr)
            return -v if v is not None else None
        return None

    def inspect(self, n, t, scopes):
        T = self.types.get
        if isinstance(n, c_ast.Cast):
            src = T(id(n.expr))
            if is_int(t) and is_ptr(src):
                sl = self.slot(n.expr, scopes)
                self.add(1, "cast ptr->int", n, sl, "(%s) of %s" % (spell(t), spell(src)))
            elif isinstance(t, INV.Ptr) and is_int(src):
                v = self.lit(n.expr)
                if v is None:
                    sl = self.slot(n.expr, scopes)
                    self.note_slot(sl, "int->ptr", src)
                    self.add(1, "cast int->ptr", n, sl, "(%s) of %s" % (spell(t), spell(src)))
                    e = strip_casts(n.expr)
                    if isinstance(e, c_ast.BinaryOp) and e.op in ("+", "-"):
                        a, b = e.left, e.right
                        if self.address_valued(a, scopes) or self.address_valued(b, scopes):
                            if self.lit(a) is None and self.lit(b) is None and \
                                    not (self.address_valued(a, scopes) and self.address_valued(b, scopes)):
                                self.add(2, "pointer from base + offset", n, self.slot(n, scopes) or sl,
                                         "(%s)(%s)" % (spell(t), self.gen(e)))
                            else:
                                self.add(6, "address arithmetic in bytes", n, sl, "(%s)(%s)" % (spell(t), self.gen(e)))
                elif v != 0:
                    self.add(1, "literal address", n, None, "(%s) 0x%X" % (spell(t), v & 0xFFFFFFFF))
            elif isinstance(t, INV.Ptr) and isinstance(src, (INV.Ptr, INV.Arr)):
                self.pun(n, t.to, pointee(src), scopes)
            elif is_unsigned(t) and is_float(src):
                self.add(8, "float->unsigned cast", n, self.slot(n.expr, scopes), "(%s) of %s" % (spell(t), spell(src)))
            if is_int(t) and is_ptr(src):
                self.note_slot(self.slot(n, scopes) or None, "ptr->int", t)
        elif isinstance(n, c_ast.Assignment):
            lt, rt = T(id(n.lvalue)), T(id(n.rvalue))
            lsl = self.slot(n.lvalue, scopes)
            r0 = n.rvalue
            if is_int(lt) and is_ptr(rt) and not isinstance(r0, c_ast.Cast):
                self.add(1, "implicit ptr->int", n, lsl, "%s = %s" % (spell(lt), spell(rt)))
                self.note_slot(lsl, "holds address (implicit)", lt)
            elif isinstance(lt, INV.Ptr) and is_int(rt) and self.lit(r0) is None and not isinstance(r0, c_ast.Cast):
                self.add(1, "implicit int->ptr", n, lsl, "%s = %s" % (spell(lt), spell(rt)))
                self.note_slot(self.slot(r0, scopes), "int->ptr", rt)
            if is_int(lt):
                r = strip_casts(r0)
                if isinstance(r0, c_ast.Cast) and is_ptr(T(id(r0.expr))):
                    self.note_slot(lsl, "holds address (cast)", lt)
                if isinstance(r, c_ast.FuncCall) and isinstance(r.name, c_ast.ID) and r.name.name in RELOC_FUNCS:
                    self.note_slot(lsl, "holds address (reloc)", lt)
            if is_unsigned(lt) and is_float(rt) and n.op == "=":
                self.add(8, "float->unsigned store", n, lsl, "%s = %s" % (spell(lt), spell(rt)))
            self.reloc(n, lsl, scopes)
            self.gfx(n, lsl, scopes)
            if n.op == "=":
                self.alloc_size(n, lt, scopes)
        elif isinstance(n, c_ast.FuncCall) and isinstance(n.name, c_ast.ID):
            name = ALIAS.get(n.name.name, n.name.name)
            args = n.args.exprs if n.args else []
            sub = subsystem(name)
            if sub:
                self.add(5, sub, n, name, "%s%s" % (name, " (as %s)" % n.name.name if name != n.name.name else ""))
            ft = self.lookup(n.name.name, scopes)
            if isinstance(ft, INV.Ptr):
                ft = ft.to
            if isinstance(ft, INV.Fn) and ft.params:
                for i, a in enumerate(args[:len(ft.params)]):
                    pt, at = ft.params[i], T(id(a))
                    if is_int(pt) and is_ptr(at) and not isinstance(a, c_ast.Cast):
                        self.add(1, "implicit ptr->int (argument)", a, "%s#%d" % (name, i),
                                 "%s takes %s, given %s" % (name, spell(pt), spell(at)))
                    elif isinstance(pt, INV.Ptr) and is_int(at) and self.lit(a) is None and not isinstance(a, c_ast.Cast):
                        self.add(1, "implicit int->ptr (argument)", a, self.slot(a, scopes),
                                 "%s takes %s, given %s" % (name, spell(pt), spell(at)))
                        self.note_slot(self.slot(a, scopes), "int->ptr", at)
            if name in RELOC_FUNCS:
                self.add(2, "relocation helper", n, self.slot(args[RELOC_FUNCS[name]], scopes) if args else None, name)
            m = TYPED_READER.match(name)
            if m and args:
                count = self.lit(args[2]) if m.group(2) and len(args) > 2 else 1
                self.add(4, "typed script read (%s)" % name, n, self.slot(args[0], scopes),
                         "%s x%s" % (m.group(1), count if count is not None else "?"))
            if name in SIZE_FUNCS and args:
                si, di = SIZE_FUNCS[name]
                if name == "memcpy" and len(args) > 1 and re.match(r"\*\s*\(?\s*pp", self.gen(args[1])):
                    name = "landRead"           # a script read spelled as memcpy(dst, *pp, n)
                if si < len(args):
                    self.size_arg(n, name, args[si], args[di] if di is not None and di < len(args) else None, scopes)
        elif isinstance(n, c_ast.BinaryOp):
            for side in (n.left, n.right):
                v = self.lit(side)
                other = n.right if side is n.left else n.left
                vv = v & 0xFFFFFFFF if v is not None else None
                folded = vv is not None and n.op in ("+", "-") and vv not in KSEG_CONSTS and \
                    (vv & 0xFFF00000) in (0x80000000, 0xA0000000)
                if vv is not None and (vv in KSEG_CONSTS or folded) and n.op in ("+", "-", "|", "&", "^") \
                        and self.address_valued(other, scopes):
                    self.add(1, "KSEG arithmetic", n, self.slot(other, scopes),
                             "%s 0x%X (%s)" % (n.op, vv, KSEG_CONSTS.get(vv, "K0 base + offset folded")))
            if n.op in ("+", "-", "&", "|", "^", "<<", ">>", "*", "/", "%"):
                for side in (n.left, n.right):
                    st = T(id(side))
                    if is_int(st) and not isinstance(side, c_ast.Cast):
                        sl = self.slot(side, scopes)
                        if sl:
                            self.slot_uses[sl]["arith"] += 1
            if n.op in ("|", "+"):
                for a, b in ((n.left, n.right), (n.right, n.left)):
                    a0 = strip_casts(a)
                    if isinstance(a0, c_ast.BinaryOp) and a0.op == "<<" and self.lit(a0.right) in (8, 16, 24):
                        inner = strip_casts(a0.left)
                        it = T(id(inner))
                        if isinstance(inner, c_ast.ArrayRef) or isinstance(inner, c_ast.UnaryOp) and inner.op == "*" \
                                or isinstance(it, INV.Prim) and it.kind in ("u8", "s8", "char"):
                            text = SRC.line(n.coord.file, n.coord.line) if n.coord else ""
                            kind = "value packing into a display-list word (portable)" \
                                if re.search(r"\bw[01]\b", text) else "byte assembly"
                            self.add(4, kind, n, self.slot(inner, scopes), "x << %d | ..." % self.lit(a0.right))
                        break
        elif isinstance(n, c_ast.Constant):
            if n.type == "double" and not n.value.rstrip().lower().endswith("f"):
                self.add(8, "double literal", n, None, n.value)
            elif n.type not in ("string", "char", "float", "double"):
                v = self.const(n)
                if v is not None:
                    v &= 0xFFFFFFFF
                    if 0xA4000000 <= v < 0xA4900000 or 0xA0000000 <= v < 0xA0800000 and v != 0xA0000000:
                        self.add(5, "hardware address literal", n, None, "0x%08X" % v)
                    elif 0x80000000 < v < 0x80800000 and v & 0xF == 0 and v not in KSEG_CONSTS:
                        self.add(1, "literal RDRAM address", n, None, "0x%08X" % v)

    # ---- cat 4: pointer casts that reinterpret memory
    def pun(self, n, to, frm, scopes):
        def cls(t):
            while isinstance(t, INV.Arr):
                t = t.of
            if isinstance(t, INV.Prim):
                if t.kind == "void":
                    return "void", 0
                return ("float" if t.kind in ("f32", "f64") else "int"), INV.Prim.SIZES[t.kind]
            if isinstance(t, INV.Rec):
                sa = INV.size_align(t)
                return "rec:" + t.name, sa[0] if sa else None
            if isinstance(t, (INV.Ptr, INV.Fn)):
                return "ptr", 4
            return "?", None
        a, b = cls(to), cls(frm)
        if a[0] == "void" or b[0] == "void" or a == b:
            return
        src = strip_casts(n.expr)
        detail = "%s* from %s*" % (spell(to), spell(frm))
        if {a[0], b[0]} == {"float", "int"} and a[1] == b[1]:
            self.add(4, "float bits through a pointer", n, self.slot(src, scopes), detail)
        elif a[0] in ("int", "float", "ptr") and b[0] in ("int", "float", "ptr"):
            if a[1] != b[1] or a[0] != b[0]:
                self.add(4, "scalar reinterpretation", n, self.slot(src, scopes), detail)
        elif a[0].startswith("rec:") and b[0] == "int" and b[1] == 1:
            self.add(6, "record view of bytes", n, self.slot(src, scopes), detail)
        elif a[0] == "int" and a[1] == 1 and b[0].startswith("rec:"):
            pass                                         # a record walked as bytes: harmless
        elif a[0].startswith("rec:") and b[0].startswith("rec:"):
            self.add(6, "record view cast", n, self.slot(src, scopes), detail)
        elif a[0].startswith("rec:") or b[0].startswith("rec:"):
            rec, sc = (to, frm) if a[0].startswith("rec:") else (frm, to)
            while isinstance(rec, INV.Arr):
                rec = rec.of
            while isinstance(sc, INV.Arr):
                sc = sc.of
            leaves = set()

            def walk(t):
                while isinstance(t, INV.Arr):
                    t = t.of
                if isinstance(t, INV.Rec) and t.fields is not None:
                    for _, ft in t.fields:
                        walk(ft)
                else:
                    leaves.add(t.kind if isinstance(t, INV.Prim) else "ptr")
            walk(rec)
            if isinstance(sc, INV.Prim) and leaves == {sc.kind}:
                self.add(6, "same-element view (portable)", n, self.slot(src, scopes), detail)
            elif isinstance(sc, (INV.Ptr, INV.Fn)) and isinstance(rec, INV.Rec) and rec.fields and \
                    isinstance(rec.fields[0][1], (INV.Ptr, INV.Fn)):
                self.add(6, "list-head view (layout: link member first)", n, self.slot(src, scopes), detail)
            else:
                self.add(4, "record/scalar reinterpretation", n, self.slot(src, scopes), detail)
        # raw offset: (T *)(base + k)
        if isinstance(src, c_ast.BinaryOp) and src.op == "+" and self.lit(src.right) is not None:
            self.add(6, "raw-offset access", n, self.slot(src.left, scopes),
                     "(%s *)(%s + 0x%X)" % (spell(to), self.gen(src.left), self.lit(src.right) & 0xFFFFFFFF))

    # ---- cat 2
    def reloc(self, n, lsl, scopes):
        if n.op not in ("=", "+="):
            return
        L = self.gen(strip_casts(n.lvalue))
        r = strip_casts(n.rvalue)
        hit = None
        if n.op == "+=":
            # p += base, where base is an address (a pointer cast to an integer)
            for x in self.walk(n.rvalue):
                if isinstance(x, c_ast.Cast) and is_ptr(self.types.get(id(x.expr))):
                    hit = "+= " + self.gen(x)
                    break
        elif isinstance(r, c_ast.BinaryOp) and r.op == "+":
            # self + base where the sum is an address: a pointer (or an
            # integer holding one) offset by a pointer cast to an integer
            for a, b in ((r.left, r.right), (r.right, r.left)):
                if self.gen(strip_casts(a)) == L and self.lit(b) is None and \
                        (self.address_valued(b, scopes) and not is_ptr(self.types.get(id(b)))):
                    hit = "= self + " + self.gen(b)
                    break
        elif isinstance(r, c_ast.FuncCall) and isinstance(r.name, c_ast.ID) and r.name.name in RELOC_FUNCS and r.args:
            if self.gen(strip_casts(r.args.exprs[0])) == L:
                hit = "= %s(self, ...)" % r.name.name
        if hit:
            self.add(2, "self-relocating store", n, lsl, hit)

    def walk(self, n):
        yield n
        for _, c in n.children():
            yield from self.walk(c)

    # ---- cat 3
    def gfx(self, n, lsl, scopes):
        lv = n.lvalue
        if not (isinstance(lv, c_ast.StructRef) and lv.field.name in ("w0", "w1")):
            return
        text = SRC.line(lv.coord.file, lv.coord.line) if lv.coord else ""
        # A store a gbi macro expands to is not hand-built: the macro table
        # counts it.
        if re.search(r"\bgs?(SP|DP)\w*\s*\(", text):
            return
        names = sorted(set(re.findall(r"\bG_[A-Z0-9_]+\b", text)))
        op = None
        if lv.field.name == "w0":
            v = self.lit(n.rvalue)
            r = strip_casts(n.rvalue)
            if v is None and isinstance(r, c_ast.BinaryOp) and r.op == "|":
                for side in (r.left, r.right):
                    s = strip_casts(side)
                    vv = self.lit(s)
                    if vv is not None and vv & 0xFF000000:
                        v = vv
                    if isinstance(s, c_ast.BinaryOp) and s.op == "<<" and self.lit(s.right) == 24:
                        vv = self.lit(s.left)
                        if vv is not None:
                            v = vv << 24
            if v is not None:
                op = (v >> 24) & 0xFF
        addr = any(isinstance(x, c_ast.Cast) and is_ptr(self.types.get(id(x.expr))) or
                   (x is not n.rvalue and False) for x in self.walk(n.rvalue))
        if lv.field.name == "w1" and is_ptr(self.types.get(id(strip_casts(n.rvalue)))):
            addr = True
        kseg = bool(re.search(r"0x8000000|0x80000000", text))
        raw = op is not None and not any(nm for nm in names if not nm.startswith(("G_IM_", "G_TX_")))
        self.gfx_words.append((lv.coord.file, lv.coord.line, self.cur, lv.field.name, op, names, addr, kseg, raw))
        kind = "w0" if lv.field.name == "w0" else ("w1 address" if addr else "w1")
        self.add(3, kind, n, None, ",".join(names) + (" raw 0x%02X" % op if raw else ""))

    # ---- cat 6
    def dest_type(self, d, scopes):
        d0 = strip_casts(d)
        if isinstance(d0, c_ast.UnaryOp) and d0.op == "&":
            return self.types.get(id(d0.expr))
        return pointee(self.types.get(id(d0)))

    def size_arg(self, n, name, sz, dst, scopes):
        v = self.lit(sz)
        if v is None:
            if name in ("memcpy", "bcopy", "bzero", "memZero", "jalloc") and isinstance(sz, c_ast.UnaryOp) and sz.op == "sizeof":
                self.add(6, "sizeof already", n, None, name)
            return
        if name == "landRead":
            t = self.dest_type(dst, scopes) if dst is not None else None
            base = t
            while isinstance(base, INV.Arr):
                base = base.of
            if v > 1 and not (isinstance(base, INV.Prim) and INV.Prim.SIZES.get(base.kind) == 1):
                self.add(4, "script read of %d bytes" % v, n, self.slot(dst, scopes) if dst is not None else None,
                         "into %s" % spell(t))
            elif v > 1:
                self.add(4, "script read of %d bytes into a byte offset" % v, n,
                         self.slot(dst, scopes) if dst is not None else None, "into %s" % self.gen(dst))
            return
        if dst is None:
            return
        t = self.dest_type(dst, scopes)
        self.size_check(n, name, v, t, self.slot(dst, scopes))

    def size_check(self, n, name, v, t, sl):
        if t is None or isinstance(t, INV.Prim) and t.kind == "void":
            self.add(6, "literal size, untyped destination", n, sl, "%s(.., 0x%X)" % (name, v))
            return
        sa = INV.size_align(t)
        elem = t
        while isinstance(elem, INV.Arr):
            elem = elem.of
        esa = INV.size_align(elem)
        ptrs = has_pointer(t)
        tag = " (holds pointers: size changes on LP64)" if ptrs else ""
        if sa and sa[0] == v:
            self.add(6, "literal size == sizeof", n, sl, "%s(.., 0x%X) = sizeof(%s)%s" % (name, v, spell(t), tag))
        elif esa and esa[0] and v % esa[0] == 0 and isinstance(elem, INV.Rec):
            self.add(6, "literal size == n * sizeof", n, sl,
                     "%s(.., 0x%X) = %d * sizeof(%s)%s" % (name, v, v // esa[0], spell(elem), tag))
        else:
            self.add(6, "literal size, other", n, sl, "%s(.., 0x%X) into %s%s" % (name, v, spell(t), tag))

    def alloc_size(self, n, lt, scopes):
        r = strip_casts(n.rvalue)
        if isinstance(r, c_ast.FuncCall) and isinstance(r.name, c_ast.ID) and r.name.name == "jalloc" and r.args:
            v = self.lit(r.args.exprs[0])
            if v is not None and isinstance(lt, INV.Ptr):
                self.size_check(n, "jalloc", v, lt.to, self.slot(n.lvalue, scopes))
            elif v is not None:
                self.add(6, "literal size, untyped destination", n, self.slot(n.lvalue, scopes),
                         "jalloc(0x%X) into %s" % (v, spell(lt)))


# --------------------------------------------------------------------------
# struct-level facts: unions and bitfields


def struct_facts(ast, path):
    out = []

    class V(c_ast.NodeVisitor):
        def visit_Union(self, n):
            if n.decls and n.coord and n.coord.file.startswith(("src/", "include/", "lib/audiodrv", "lib/libsn")):
                kinds = []
                for d in n.decls:
                    kinds.append(GEN.visit(d.type).strip() if d.type is not None else "?")
                out.append(("union", n.coord.file, n.coord.line, n.name or "(anonymous)", "; ".join(kinds)))
            self.generic_visit(n)

        def visit_Struct(self, n):
            if n.decls and n.coord and n.coord.file.startswith(("src/", "include/", "lib/audiodrv", "lib/libsn")):
                for d in n.decls:
                    if getattr(d, "bitsize", None) is not None:
                        out.append(("bitfield", n.coord.file, d.coord.line if d.coord else n.coord.line,
                                    (n.name or "(anonymous)") + "." + (d.name or "?"), GEN.visit(d.bitsize)))
            self.generic_visit(n)
    V().visit(ast)
    return out


# --------------------------------------------------------------------------
# raw-source passes


def blank_comments(text):
    """The text with every comment replaced by spaces (newlines kept), and
    the comment text alone per line, so that code patterns and comment
    patterns are searched apart."""
    code, com = [], []
    i, n = 0, len(text)
    state = None
    while i < n:
        c = text[i]
        if state is None:
            if text.startswith("/*", i):
                state = "block"
                code.append("  ")
                com.append("/*")
                i += 2
                continue
            if text.startswith("//", i):
                state = "line"
                code.append("  ")
                com.append("//")
                i += 2
                continue
            if c in "\"'":
                j = i + 1
                while j < n and text[j] != c:
                    j += 2 if text[j] == "\\" else 1
                code.append(text[i:j + 1])
                com.append(re.sub(r"[^\n]", " ", text[i:j + 1]))
                i = j + 1
                continue
            code.append(c)
            com.append("\n" if c == "\n" else " ")
        elif state == "block":
            if text.startswith("*/", i):
                state = None
                code.append("  ")
                com.append("*/")
                i += 2
                continue
            code.append("\n" if c == "\n" else " ")
            com.append(c)
        else:
            if c == "\n":
                state = None
            code.append("\n" if c == "\n" else " ")
            com.append(c)
        i += 1
    return "".join(code).split("\n"), "".join(com).split("\n")


def regex_sites(files):
    sites = []
    for f in files:
        lines = SRC.lines(f)
        codes, coms = blank_comments("\n".join(lines))
        for i, ln in enumerate(lines, 1):
            code = codes[i - 1] if i - 1 < len(codes) else ""
            com = coms[i - 1] if i - 1 < len(coms) else ""
            for pat, what in TIMING:
                if re.search(pat, code):
                    sites.append(Site(cat=7, kind=what, file=f, line=i, fn=None, slot=None, detail="",
                                      text=ln.strip()))
            if ASM_RE.search(code):
                sites.append(Site(cat=8, kind="inline assembly", file=f, line=i, text=ln.strip(), detail=""))
            if ODDITY_RE.search(com):
                sites.append(Site(cat=8, kind="documented oddity (comment)", file=f, line=i, text=ln.strip(),
                                  detail=""))
            for m in GBI_MACRO_RE.finditer(code):
                sites.append(Site(cat=3, kind="gbi macro", file=f, line=i, text=ln.strip(), detail=m.group(1)))
            for m in GBI_MACRO_RE.finditer(com):
                sites.append(Site(cat=3, kind="gbi macro named in a comment", file=f, line=i, text=ln.strip(),
                                  detail=m.group(1)))
    return sites


def asm_files():
    """The game-side assembly that a port must replace."""
    out = []
    for f in ["src/entry.s", "src/header.s", "src/bss_unowned.s", "src/linker_debris.s",
              "lib/libsn/src/exception.s"] + sorted(glob.glob(os.path.join(ROOT, "lib/libultra/src/**/*.s"),
                                                             recursive=True)) + \
            sorted(glob.glob(os.path.join(ROOT, "lib/ucode/src/*.s"))):
        f = os.path.relpath(f, ROOT) if os.path.isabs(f) else f
        if os.path.exists(os.path.join(ROOT, f)):
            out.append((f, len(SRC.lines(f))))
    return out


def o3_files():
    out = []
    mk = os.path.join(ROOT, "Makefile")
    for ln in open(mk):
        m = re.match(r"build/(\S+)\.o:\s*CC1FLAGS\s*:=\s*(.*)", ln)
        if m:
            out.append((m.group(1), m.group(2).strip()))
    return out


# --------------------------------------------------------------------------
# asset display lists (when assets_dump/ exists)


def asset_dl_histogram():
    banks = sorted(glob.glob(os.path.join(ROOT, "assets_dump", "rom_files", "objbanks", "*.bin")))
    if not banks:
        return None
    sys.path.insert(0, os.path.join(ROOT, "tools", "gloverassets"))
    try:
        from gloverassets import model
    except Exception:
        return None
    ops = collections.Counter()
    vtx_hi = collections.Counter()
    settimg_next = collections.Counter()
    nodes = dls = meshes = 0
    bad = 0
    for path in banks:
        data = open(path, "rb").read()
        try:
            objs = model.parse_bank(data)
        except Exception:
            bad += 1
            continue
        seen = set()

        def walk(nd):
            nonlocal nodes, dls, meshes
            if nd.offset in seen:
                return
            seen.add(nd.offset)
            nodes += 1
            if nd.mesh:
                meshes += 1
            if nd.dl:
                dls += 1
                p = nd.dl & 0xFFFFFF
                while p + 8 <= len(data):
                    w0, w1 = struct.unpack_from(">II", data, p)
                    op = w0 >> 24
                    ops[op] += 1
                    if op == 0x04:
                        vtx_hi[w1 >> 24] += 1
                    if op == 0xFD and p + 8 < len(data):
                        settimg_next[data[p + 8]] += 1
                    p += 8
                    if op == 0xB8:
                        break
            for c in nd.children:
                walk(c)
        for o in objs:
            walk(o.root)
    return {"banks": len(banks), "unparsed": bad, "nodes": nodes, "dls": dls, "meshes": meshes,
            "ops": ops, "vtx_hi": vtx_hi, "settimg_next": settimg_next}


def gbi_names():
    names = {}
    p = os.path.join(ROOT, "lib", "libultra", "include", "PR", "gbi.h")
    for ln in open(p):
        m = re.match(r"#define\s+(G_[A-Z0-9_]+)\s+(0x[0-9a-fA-F]+|\d+)\s*$", ln)
        if m and not m.group(1).startswith(("G_IM_", "G_TX_", "G_MDSFT", "G_CYC", "G_MW", "G_MV", "G_MTX_")):
            v = int(m.group(2), 0)
            if v <= 0xFF and m.group(1) not in ("G_ZBUFFER", "G_SHADE"):
                names.setdefault(v, m.group(1))
    names[0x09] = "G_SPRITE2D_BASE (Sprite2D)"
    names[0xBE] = "G_CULLDL (F3DEX) / G_SPRITE2D_SCALEFLIP (Sprite2D)"
    names[0xBD] = "G_POPMTX (F3DEX) / G_SPRITE2D_DRAW (Sprite2D)"
    names.setdefault(0xB3, "G_RDPHALF_2")
    names.setdefault(0xB4, "G_RDPHALF_1")
    names.setdefault(0xE4, "G_TEXRECT")
    return names


# --------------------------------------------------------------------------
# report


def load(path):
    txt, pragmas = INV.preprocess(path)
    txt = INV.fix_text(txt)
    ast = INV.CParser().parse(txt, path)
    tu = PortTU(path)
    tu.cur = None
    tu.pragmas = pragmas
    tu.run(ast)
    return tu, ast


def short(f):
    return os.path.splitext(os.path.basename(f))[0]


def per_file(sites):
    c = collections.Counter(short(s.file) for s in sites)
    return ", ".join("%s %d" % (k, v) for k, v in c.most_common())


def table(rows, head):
    out = ["| " + " | ".join(head) + " |", "|" + "---|" * len(head)]
    for r in rows:
        out.append("| " + " | ".join(str(x).replace("|", "\\|") for x in r) + " |")
    return out


def code(s, n=110):
    s = s.replace("`", "'")
    return "`" + (s if len(s) <= n else s[:n - 3] + "...") + "`"


def site_rows(sites, with_slot=True):
    rows = []
    for s in sorted(sites, key=lambda s: (s.file, s.line)):
        r = ["%s:%d" % (s.file, s.line), s.fn or "", s.kind]
        if with_slot:
            r.append(code(s.slot or ""))
        r += [s.detail.replace("|", "/") if s.detail else "", code(s.text)]
        rows.append(r)
    return rows


def write(name, lines):
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, name), "w") as f:
        f.write("\n".join(lines).rstrip() + "\n")


HDR = "Generated by `tools/portscan.py`; do not edit by hand. notes/PORT.md explains the categories.\n"


def classify_slot(sl, uses, gfx_slots):
    """A verdict for an integer slot that holds an address."""
    n_int = uses.get("arith", 0)
    if sl in RULED:
        return "ruled: " + RULED[sl]
    if n_int == 0:
        return "(a) candidate: pointer type"
    return "integer arithmetic on an address (%d uses)" % n_int


def run(args):
    files = sorted(INV.GF.game_files())
    files = [f for f in files if f.startswith(("src/game/", "lib/audiodrv/", "lib/libsn/"))]
    tus, facts = [], []
    for f in files:
        tu, ast = load(f)
        tus.append(tu)
        facts += struct_facts(ast, f)
    facts = sorted(set(facts), key=lambda x: (x[1], x[2]))

    sites = []
    seen = set()
    for tu in tus:
        for s in tu.sites:
            k = (s.cat, s.kind, s.file, s.line, s.slot, s.detail)
            if k in seen:       # a header's initialiser seen by every file
                continue
            seen.add(k)
            sites.append(s)
    sites += regex_sites(files)
    by = collections.defaultdict(list)
    for s in sites:
        by[s.cat].append(s)

    # merge slot uses over all TUs
    slot_uses = collections.defaultdict(collections.Counter)
    slot_type = {}
    for tu in tus:
        for sl, c in tu.slot_uses.items():
            slot_uses[sl].update(c)
        for sl, t in tu.slot_type.items():
            slot_type.setdefault(sl, t)
    gfx_words = sorted(set(w[:4] + (w[4], tuple(w[5]), w[6], w[7], w[8]) for tu in tus for w in tu.gfx_words))

    summary = ["# Port inventory: counts", "", HDR,
               "%d files parsed (%s)." % (len(files), ", ".join(sorted(set(os.path.dirname(f) for f in files)))), ""]

    # ---------------- 1 ptrint
    c1 = by[1]
    kinds1 = collections.Counter(s.kind for s in c1)
    addr_slots = {}
    for sl, c in slot_uses.items():
        hold = sum(v for k, v in c.items() if k.startswith("holds address")) + c.get("int->ptr", 0)
        if hold and sl and not sl.startswith("?"):
            addr_slots[sl] = c
    gfx_slots = set()
    L = ["# 1. Pointers held as integers", "", HDR]
    L += ["## Counts by kind", ""] + table(sorted(kinds1.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]
    L += ["## Integer slots that hold addresses", "",
          "A slot is a member (`Rec.member`), a global, a parameter (`fn#name`) or a local (`fn:name`) of",
          "integer type that is stored a pointer (by cast, implicitly, or from a relocation helper) or is",
          "cast to a pointer. `arith` counts its uses as an operand of integer arithmetic; a slot",
          "with none is a candidate for a pointer type (test each with objcheck: on the N64 a pointer",
          "and an s32 are the same size, but cc1 can still choose different code).", ""]
    rows = []
    for sl, c in sorted(addr_slots.items(), key=lambda x: (-(sum(x[1].values())), x[0])):
        rows.append([code(sl), slot_type.get(sl, "?"), c.get("holds address (cast)", 0) + c.get("holds address (implicit)", 0)
                     + c.get("holds address (reloc)", 0), c.get("int->ptr", 0), c.get("arith", 0),
                     classify_slot(sl, c, gfx_slots)])
    L += table(rows, ["slot", "type", "stored a pointer", "cast to a pointer", "arith", "verdict"]) + [""]
    for k in sorted(kinds1):
        ss = [s for s in c1 if s.kind == k]
        L += ["## %s (%d)" % (k, len(ss)), "", "Per file: " + per_file(ss), ""]
        L += table(site_rows(ss), ["site", "function", "kind", "slot", "detail", "source"]) + [""]
    write("ptrint.md", L)
    summary += ["## 1. pointers as integers: %d sites, %d integer slots holding addresses" % (len(c1), len(addr_slots)), ""]
    summary += table(sorted(kinds1.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]
    summary += ["Per file: " + per_file(c1), ""]
    verdicts = collections.Counter(classify_slot(sl, c, gfx_slots).split(" (")[0] for sl, c in addr_slots.items())
    summary += table(sorted(verdicts.items()), ["slot verdict", "slots"]) + [""]

    # ---------------- 2 reloc
    c2 = by[2]
    recs = {}
    for tu in tus:
        for r in tu.recs:
            for nm in r.names + ([r.tag] if r.tag else []):
                if r.fields is not None and (nm not in recs or r.origin.startswith("include/")):
                    recs[nm] = r
    patched = collections.defaultdict(set)
    for s in c2:
        if s.slot and "." in s.slot and not s.slot.startswith("?"):
            rec, mem = s.slot.split(".", 1)
            patched[rec].add(mem.rstrip("[]*"))
    L = ["# 2. In-place relocation of loaded data", "", HDR]
    L += ["## Relocating stores and helper calls by function", ""]
    byfn = collections.defaultdict(list)
    for s in c2:
        byfn[(s.file, s.fn)].append(s)
    L += table([["%s" % f, fn, len(v), ", ".join(sorted(set(code(x.slot or "?") for x in v)))]
                for (f, fn), v in sorted(byfn.items())], ["file", "function", "sites", "slots patched"]) + [""]
    L += ["## Records whose C layout must equal the file's bytes", "",
          "Size and pointer members as laid out for MIPS o32 (inventory.py's layout); `patched` lists",
          "the members the scanner saw relocated in place. On LP64 every pointer member is 8 bytes,",
          "so each record becomes a file-layout struct (u32 offsets) parsed into a native one.", ""]
    rows = []
    for loader, names in FILE_RECORDS:
        for nm in names:
            r = recs.get(nm)
            if r is None:
                rows.append([loader, nm, "(not defined in the game's C)", "", ""])
                continue
            lay = INV.layout(r)
            pm = ptr_members(r)
            rows.append([loader, "`%s` (%s)" % (nm, r.origin.split(":")[0]), "0x%X" % lay[0] if lay else "?",
                         ", ".join("+0x%X %s" % (o, n) for o, n, _ in pm) or "none",
                         ", ".join(sorted(patched.get(nm, ()))) or ""])
    L += table(rows, ["loader", "record", "size", "pointer members", "patched (integer or pointer)"]) + [""]
    L += ["## All sites", ""] + table(site_rows(c2), ["site", "function", "kind", "slot", "detail", "source"])
    write("reloc.md", L)
    summary += ["## 2. relocation: %d sites in %d functions" % (len(c2), len(byfn)), "",
                "Per file: " + per_file(c2), ""]

    # ---------------- 3 gfx
    c3 = by[3]
    names = gbi_names()
    L = ["# 3. Display lists", "", HDR]
    wf = collections.Counter(short(w[0]) for w in gfx_words)
    ops = collections.Counter()
    raw = collections.Counter()
    addr = [w for w in gfx_words if w[6]]
    for w in gfx_words:
        if w[4] is not None:
            ops[w[4]] += 1
            if w[8]:
                raw[short(w[0])] += 1
    L += ["## Hand-built words (`g->w0 = ...; g->w1 = ...`) per file", ""]
    L += table([[k, v, raw.get(k, 0), sum(1 for w in addr if short(w[0]) == k)] for k, v in wf.most_common()],
               ["file", "word stores", "w0 with a raw opcode (no G_ name on the line)", "w1 holding an address"]) + [""]
    L += ["## Opcodes the game builds by hand (from w0)", ""]
    L += table([["0x%02X" % k, names.get(k, "?"), v] for k, v in sorted(ops.items())], ["opcode", "name", "w0 stores"]) + [""]
    macros = collections.Counter(s.detail for s in c3 if s.kind == "gbi macro")
    L += ["## gbi macros used", ""] + (table(sorted(macros.items()), ["macro", "uses"]) if macros else ["none"]) + [""]
    hist = asset_dl_histogram() if not args.no_assets else None
    if hist:
        L += ["## Commands in the object banks' display lists (assets_dump/)", "",
              "%d banks (%d unparsed), %d nodes, %d display lists, %d CPU-drawn meshes." % (
                  hist["banks"], hist["unparsed"], hist["nodes"], hist["dls"], hist["meshes"]), ""]
        L += table([["0x%02X" % k, names.get(k, "?"), v] for k, v in sorted(hist["ops"].items())],
                   ["opcode", "name", "count"]) + [""]
        L += ["G_VTX address high bytes (segment/offset form before objReloc): " +
              ", ".join("0x%02X: %d" % kv for kv in sorted(hist["vtx_hi"].items())), "",
              "Byte after G_SETTIMG (0xF5 = texture image, 0xE8 = palette path): " +
              ", ".join("0x%02X: %d" % kv for kv in sorted(hist["settimg_next"].items())), ""]
    L += ["## Word stores holding an address (w1)", ""]
    L += table([["%s:%d" % (w[0], w[1]), w[2] or "", ",".join(w[5]), "yes" if w[7] else "", code(SRC.line(w[0], w[1]).strip())]
                for w in addr], ["site", "function", "G_ names", "KSEG math on line", "source"]) + [""]
    L += ["## Every word store", ""]
    L += table([["%s:%d" % (w[0], w[1]), w[2] or "", w[3], "0x%02X" % w[4] if w[4] is not None else "",
                 ",".join(w[5]), "raw" if w[8] else ""] for w in gfx_words],
               ["site", "function", "word", "opcode", "G_ names", "raw"])
    write("gfx.md", L)
    summary += ["## 3. display lists: %d hand-built word stores (%d w0 with a raw opcode, %d w1 holding an address), %d gbi macro uses, %d distinct opcodes built by hand" % (
        len(gfx_words), sum(raw.values()), len(addr), sum(macros.values()), len(ops)), "",
        "Per file: " + ", ".join("%s %d" % kv for kv in wf.most_common()), ""]
    if hist:
        summary += ["Asset display lists: %d lists, opcodes %s" % (
            hist["dls"], ", ".join("%s %d" % (names.get(k, "0x%02X" % k), v) for k, v in sorted(hist["ops"].items()))), ""]

    # ---------------- 4 endian
    c4 = by[4]
    k4 = collections.Counter(s.kind for s in c4)
    L = ["# 4. Endianness and type punning", "", HDR]
    L += table(sorted(k4.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]
    unions = [f for f in facts if f[0] == "union"]
    bits = [f for f in facts if f[0] == "bitfield"]
    L += ["## Unions in the game's C (%d)" % len(unions), ""]
    L += table([["%s:%d" % (f[1], f[2]), f[3], code(f[4], 140)] for f in unions], ["site", "union", "members"]) + [""]
    L += ["## Bitfields (%d)" % len(bits), ""]
    L += (table([["%s:%d" % (f[1], f[2]), f[3], f[4]] for f in bits], ["site", "member", "bits"]) if bits else ["none"]) + [""]
    for k in sorted(k4):
        ss = [s for s in c4 if s.kind == k]
        L += ["## %s (%d)" % (k, len(ss)), "", "Per file: " + per_file(ss), ""]
        L += table(site_rows(ss), ["site", "function", "kind", "slot", "detail", "source"]) + [""]
    write("endian.md", L)
    summary += ["## 4. endianness: %d sites, %d unions, %d bitfields" % (len(c4), len(unions), len(bits)), ""]
    summary += table(sorted(k4.items(), key=lambda x: -x[1]), ["kind", "sites"]) + ["", "Per file: " + per_file(c4), ""]

    # ---------------- 5 sdk
    c5 = by[5]
    calls = [s for s in c5 if s.kind != "hardware address literal"]
    hw = [s for s in c5 if s.kind == "hardware address literal"]
    bysub = collections.defaultdict(list)
    for s in calls:
        bysub[s.kind].append(s)
    L = ["# 5. Hardware and OS dependencies", "", HDR]
    rows = []
    for sub, ss in sorted(bysub.items(), key=lambda x: -len(x[1])):
        fns = collections.Counter(s.slot for s in ss)
        rows.append([sub, len(ss), len(fns), ", ".join("%s %d" % kv for kv in sorted(fns.items())),
                     PROVIDES.get(sub, "")])
    L += table(rows, ["subsystem", "call sites", "functions", "functions (sites)", "port layer coverage (see PORT.md)"]) + [""]
    L += ["## Literal hardware addresses (%d)" % len(hw), ""] + table(site_rows(hw), ["site", "function", "kind", "slot", "detail", "source"]) + [""]
    L += ["## Assembly a port replaces", ""] + table(asm_files(), ["file", "lines"]) + [""]
    for sub, ss in sorted(bysub.items()):
        L += ["## %s (%d)" % (sub, len(ss)), "", "Per file: " + per_file(ss), ""]
        L += table([["%s:%d" % (s.file, s.line), s.fn or "", s.detail, code(s.text)] for s in sorted(ss, key=lambda s: (s.file, s.line))],
                   ["site", "function", "call", "source"]) + [""]
    write("sdk.md", L)
    summary += ["## 5. SDK/hardware: %d call sites in %d subsystems, %d literal hardware addresses" % (len(calls), len(bysub), len(hw)), ""]
    summary += table([[r[0], r[1], r[2]] for r in rows], ["subsystem", "call sites", "functions"]) + [""]

    # ---------------- 6 sizes
    c6 = by[6]
    k6 = collections.Counter(s.kind for s in c6)
    L = ["# 6. Size and layout assumptions", "", HDR]
    L += table(sorted(k6.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]
    ptrs6 = [s for s in c6 if "holds pointers" in (s.detail or "")]
    L += ["%d literal sizes are of records that hold pointers (their sizeof changes on LP64)." % len(ptrs6), ""]
    for k in sorted(k6):
        ss = [s for s in c6 if s.kind == k]
        L += ["## %s (%d)" % (k, len(ss)), "", "Per file: " + per_file(ss), ""]
        L += table(site_rows(ss), ["site", "function", "kind", "slot", "detail", "source"]) + [""]
    write("sizes.md", L)
    summary += ["## 6. sizes: %d sites (%d literal sizes of pointer-holding records)" % (len(c6), len(ptrs6)), ""]
    summary += table(sorted(k6.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]

    # ---------------- 7 timing
    c7 = by[7]
    k7 = collections.Counter(s.kind for s in c7)
    L = ["# 7. Timing", "", HDR]
    L += table(sorted(k7.items(), key=lambda x: -x[1]), ["kind", "lines"]) + [""]
    for k in sorted(k7):
        ss = [s for s in c7 if s.kind == k]
        L += ["## %s (%d)" % (k, len(ss)), "", "Per file: " + per_file(ss), ""]
        L += table([["%s:%d" % (s.file, s.line), code(s.text, 140)] for s in sorted(ss, key=lambda s: (s.file, s.line))],
                   ["site", "source"]) + [""]
    write("timing.md", L)
    summary += ["## 7. timing: %d lines" % len(c7), ""] + table(sorted(k7.items(), key=lambda x: -x[1]), ["kind", "lines"]) + [""]

    # ---------------- 8 behave
    c8 = by[8]
    k8 = collections.Counter(s.kind for s in c8)
    inl = sorted(set(x for tu in tus for x in tu.inline_fns))
    L = ["# 8. Behaviour that may differ on a host compiler", "", HDR]
    L += table(sorted(k8.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]
    L += ["## inline functions (%d)" % len(inl), "",
          "cc1 (gcc 2.7) `inline` without `static` also emits an external copy; C99 `inline` alone does",
          "not. Port: `static inline`, or compile with -fgnu89-inline.", ""]
    L += table([["%s:%d" % (f, ln), nm, "static" if st else "extern (gnu89)"] for f, ln, nm, st in inl],
               ["site", "function", "linkage"]) + [""]
    L += ["## Per-file compiler flags (Makefile)", ""] + table(o3_files(), ["object", "CC1FLAGS"]) + [""]
    dbl = [s for s in c8 if s.kind == "double literal"]
    L += ["## double literals per file (%d)" % len(dbl), "", per_file(dbl), ""]
    for k in sorted(k8):
        if k == "double literal":
            continue
        ss = [s for s in c8 if s.kind == k]
        L += ["## %s (%d)" % (k, len(ss)), "", "Per file: " + per_file(ss), ""]
        L += table(site_rows(ss), ["site", "function", "kind", "slot", "detail", "source"]) + [""]
    L += ["## double literals, every site", ""] + table(site_rows(dbl, False), ["site", "function", "kind", "detail", "source"])
    write("behave.md", L)
    summary += ["## 8. behaviour: %d sites, %d inline functions" % (len(c8), len(inl)), ""]
    summary += table(sorted(k8.items(), key=lambda x: -x[1]), ["kind", "sites"]) + [""]

    write("summary.md", summary)
    if args.json:
        with open(args.json, "w") as f:
            json.dump([s.d() for s in sites], f, indent=0)
    print("\n".join(summary))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[1])
    ap.add_argument("--json", help="also write every site to this file")
    ap.add_argument("--no-assets", action="store_true", help="skip the asset display-list histogram")
    run(ap.parse_args())


if __name__ == "__main__":
    main()
