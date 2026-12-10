#!/usr/bin/env python3
"""
The program's call graph, read off the linked build.

    callgraph.py build                     write build/callgraph.json (needs a linked build/glover.elf)
    callgraph.py callers NAME|ADDR         who calls it, directly or by pointer
    callgraph.py callees NAME|ADDR         what it calls, its jalr sites, the pointers it takes
    callgraph.py info NAME|ADDR            all of the above plus globals and strings it reaches
    callgraph.py tree [ROOT] [--depth N] [--all]
                                           the call tree from ROOT (default: the entry point)
    callgraph.py threads                   every osCreateThread site and its entry function
    callgraph.py tables                    every data object holding function pointers
    callgraph.py refs NAME|ADDR            the functions (and files) that reach a global
    callgraph.py file SRC                  one object: its functions, what calls in, what it calls out
    callgraph.py strings [PATTERN]         string literals and the functions that load them
    callgraph.py globals                   every global the game's code reaches, with its files

The commands other than `build` read build/callgraph.json and rebuild it when
the ELF is newer. Names are whatever the linked ELF calls each address, so the
tool follows renames by itself.

How it reads the code. Every word of every input .text section (from
build/glover.map) is decoded; nothing is taken from the C. Per function:

- jal T: a direct call. j T to another function's first instruction: a tail
  call (listed as a call, kind "j").
- jalr / jr to a register other than $ra: an indirect call or jump. The
  register is traced back, in straight-line order, through lw/addu/sll to the
  global its value was loaded from where that is visible ("via D_...").
- lui/addiu (or ori, or a load/store's %lo) pairs: the address they build. A
  function's first instruction is a pointer taken ("addr"); anything else is a
  global reached, recorded with the symbol containing it and the offset.
  At a jal, the values known in $a0..$a3 are kept with the call (this is how
  osCreateThread's entry function is found).
- The register tracking is linear and forgets at every branch target it
  cannot see, i.e. it is a heuristic for evidence, not a data-flow analysis.

Data: every aligned word of every .data/.rodata input section that equals a
function's start address is a stored function pointer, attributed to the
symbol containing it. Jump-table entries point inside functions and are not
counted.

Symbols: an address can carry several names (an object's own definition and
an absolute alias in linker_scripts/hardcoded_syms.txt). The one an object
defines wins; absolute aliases are listed as aliases.
"""
import bisect
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (a file by any of its names)
sys.path.insert(0, os.path.join(ROOT, "tools"))
import components  # noqa: E402
ELF = os.path.join(ROOT, "build", "glover.elf")
MAP = os.path.join(ROOT, "build", "glover.map")
OUT = os.path.join(ROOT, "build", "callgraph.json")
ENTRY = 0x80100000

REGS = ["zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
        "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"]


# ---------------------------------------------------------------- inputs

def read_elf(path):
    d = open(path, "rb").read()
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
    secs = []
    for i in range(shnum):
        secs.append(struct.unpack_from(">10I", d, shoff + i * shentsize))
    shstr = secs[shstrndx]

    def cstr(off):
        return d[off:d.index(b"\0", off)].decode()

    sections = []
    for s in secs:
        sections.append(dict(name=cstr(shstr[4] + s[0]), type=s[1], addr=s[3], off=s[4], size=s[5]))
    syms = []
    for s in secs:
        if s[1] != 2:
            continue
        strtab = secs[s[6]]
        for k in range(s[5] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(">IIIBBH", d, s[4] + k * 16)
            if not name:
                continue
            n = cstr(strtab[4] + name)
            syms.append(dict(name=n, value=value, size=size, type=info & 0xF, bind=info >> 4, shndx=shndx))
    return d, sections, syms


def read_map(path):
    """Input sections that land in the image: (start, size, kind, object)."""
    out = []
    lines = open(path).read().split("\n")
    pend = None
    for ln in lines:
        m = re.match(r"^ (\.\w+|COMMON)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
        if not m and pend:
            m2 = re.match(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
            if m2:
                m = (pend,) + m2.groups()
            pend = None
        elif not m:
            m1 = re.match(r"^ (\.[\w.]+)$", ln)
            pend = m1.group(1) if m1 else None
            continue
        if not m:
            continue
        if not isinstance(m, tuple):
            m = m.groups()
        kind, start, size, obj = m[0], int(m[1], 16), int(m[2], 16), m[3]
        if size == 0 or start < 0x80000000:
            continue
        kind = {"COMMON": "bss", ".bss": "bss", ".text": "text", ".data": "data",
                ".rodata": "rodata", ".rdata": "rodata"}.get(kind)
        if kind is None:
            continue
        # an archive member, build/lib/libultra_d.a(vimgr.o): its object
        obj = components.object_path(obj)
        obj = obj.replace("build/", "", 1)
        obj = re.sub(r"\.o$", "", obj)
        out.append((start, size, kind, obj))
    out.sort()
    return out


def short(obj):
    """The object's source path (build/ and .o already stripped by ranges())."""
    return obj


# ---------------------------------------------------------------- analysis

def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def build():
    if not os.path.exists(ELF):
        sys.exit("callgraph: %s not found; run make first" % os.path.relpath(ELF, ROOT))
    data, sections, syms = read_elf(ELF)
    ranges = read_map(MAP)
    main_secs = [s for s in sections if s["type"] == 1 and s["addr"] >= 0x80000000]

    def rom_word(a):
        for s in main_secs:
            if s["addr"] <= a < s["addr"] + s["size"]:
                return struct.unpack_from(">I", data, s["off"] + a - s["addr"])[0]
        return None

    def rom_bytes(a, n):
        for s in main_secs:
            if s["addr"] <= a < s["addr"] + s["size"]:
                o = s["off"] + a - s["addr"]
                return data[o:min(o + n, s["off"] + s["size"])]
        return b""

    starts = [r[0] for r in ranges]

    def range_of(a):
        i = bisect.bisect_right(starts, a) - 1
        if i >= 0 and ranges[i][0] <= a < ranges[i][0] + ranges[i][1]:
            return ranges[i]
        return None

    # Names: an object's own definition before an absolute alias, global
    # before local, a real name before an address-shaped one.
    def rank(y):
        addr_named = bool(re.match(r"^(func|D|jtbl|B)_[0-9A-F]{8}$", y["name"]))
        return (y["shndx"] == 0xFFF1, y["type"] != 2, y["bind"] == 0, addr_named, y["name"])

    by_addr = {}
    for y in syms:
        if y["type"] in (3, 4) or y["name"].startswith((".L", "$")) or y["shndx"] == 0:
            continue
        if y["value"] < 0x80000000:
            continue
        by_addr.setdefault(y["value"], []).append(y)
    names = {}
    aliases = {}
    for a, ys in by_addr.items():
        ys.sort(key=rank)
        names[a] = ys[0]["name"]
        al = sorted(set(y["name"] for y in ys[1:]) - {ys[0]["name"]})
        if al:
            aliases[a] = al

    # Functions: names an object defines inside an input .text section.
    # Absolute names (linker_scripts/*.txt, undefined_*_auto.txt) are only
    # aliases: some sit inside a function. splat's segment markers and
    # `.NON_MATCHING` twins are not functions.
    marker = re.compile(r"(_(TEXT|DATA|RODATA|BSS|ROM|VRAM)(_START|_END|_SIZE)?$)|\.|^gcc2_compiled|^__gnu_compiled")
    fstarts = set()
    for y in syms:
        if y["shndx"] in (0, 0xFFF1) or y["type"] not in (0, 2) or marker.search(y["name"]):
            continue
        if y["type"] == 0 and y["bind"] == 0:
            continue
        r = range_of(y["value"])
        if r and r[2] == "text":
            fstarts.add(y["value"])
    for a, ys in by_addr.items():
        good = [y for y in ys if not marker.search(y["name"])]
        if good:
            names[a] = good[0]["name"]
    funcs = sorted(fstarts)
    func_set = set(funcs)
    fend = {}
    for i, a in enumerate(funcs):
        r = range_of(a)
        end = r[0] + r[1]
        if i + 1 < len(funcs) and funcs[i + 1] < end:
            end = funcs[i + 1]
        fend[a] = end

    # Data symbols, for "address X is symbol Y + off".
    dsyms = sorted(a for a in names if a not in func_set and not marker.search(names[a]))

    def where(a):
        """(symbol address, offset) of the named object containing a."""
        i = bisect.bisect_right(dsyms, a) - 1
        if i < 0:
            return None
        base = dsyms[i]
        r = range_of(a)
        rb = range_of(base)
        if r is None or rb is None or r != rb:
            # a stray past its object; still report the nearest symbol below
            if a - base > 0x10000:
                return None
        return base, a - base

    def cstring(a):
        b = rom_bytes(a, 256)
        if not b:
            return None
        e = b.find(b"\0")
        if e < 2:
            return None
        s = b[:e]
        if all(32 <= c < 127 or c in (9, 10) for c in s):
            return s.decode()
        return None

    F = {}
    for a in funcs:
        r = range_of(a)
        F[a] = dict(addr=a, name=names[a], obj=r[3], size=fend[a] - a,
                    calls=[], icalls=[], addr_taken=[], refs={}, strings=[])

    for a in funcs:
        f = F[a]
        reg = {}            # reg -> ("v", value) | ("hi", value) | ("from", symaddr)
        pend_call = None
        end = fend[a]
        pc = a
        prev_branch = False
        while pc < end:
            w = rom_word(pc)
            if w is None:
                break
            op = w >> 26
            rs = (w >> 21) & 31
            rt = (w >> 16) & 31
            rd = (w >> 11) & 31
            imm = w & 0xFFFF
            funct = w & 0x3F
            this_branch = False
            written = None

            def ref(addr, how):
                if addr in func_set:
                    if addr not in f["addr_taken"]:
                        f["addr_taken"].append(addr)
                    return
                wh = where(addr)
                if wh:
                    key = "%08X" % wh[0]
                    f["refs"].setdefault(key, set()).add(wh[1])
                s = cstring(addr) if how == "addr" else None
                if s is not None and s not in f["strings"]:
                    f["strings"].append(s)

            if op == 3 or op == 2:                       # jal / j
                tgt = ((pc + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
                this_branch = True
                if op == 3 or (tgt in func_set and tgt != a and not (a <= tgt < end)):
                    pend_call = ("jal" if op == 3 else "j", tgt, pc)
            elif op == 0 and funct in (8, 9):              # jr / jalr
                this_branch = True
                if not (funct == 8 and rs == 31):
                    via = None
                    v = reg.get(rs)
                    if v and v[0] == "from":
                        via = v[1]
                    elif v and v[0] == "v" and v[1] in func_set:
                        via = ("func", v[1])
                    pend_call = ("jalr" if funct == 9 else "jr", via, pc)
                if funct == 9:
                    written = rd
            elif op == 0xF:                                # lui
                reg[rt] = ("hi", imm << 16)
                written = -1
            elif op in (9, 0xD):                           # addiu / ori
                v = reg.get(rs)
                if v and v[0] == "hi":
                    val = (v[1] + s16(imm)) & 0xFFFFFFFF if op == 9 else v[1] | imm
                    reg[rt] = ("v", val)
                    ref(val, "addr")
                    written = -1
                elif v and v[0] == "v" and op == 9:
                    reg[rt] = ("v", (v[1] + s16(imm)) & 0xFFFFFFFF)
                    written = -1
                elif v and v[0] == "from" and op == 9:
                    reg[rt] = v
                    written = -1
                else:
                    written = rt
            elif op in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x31, 0x35):   # loads
                v = reg.get(rs)
                if v and v[0] in ("hi", "v"):
                    addr = (v[1] + s16(imm)) & 0xFFFFFFFF
                    ref(addr, "load")
                    if op in (0x31, 0x35):
                        written = None
                    else:
                        wh = where(addr)
                        reg[rt] = ("from", wh[0] if wh else addr)
                        written = -1
                elif v and v[0] == "hix":
                    addr = (v[1] + s16(imm)) & 0xFFFFFFFF
                    ref(addr, "load")
                    if op not in (0x31, 0x35):
                        wh = where(addr)
                        reg[rt] = ("from", wh[0] if wh else addr)
                        written = -1
                elif v and v[0] == "from" and op not in (0x31, 0x35):
                    reg[rt] = v
                    written = -1
                elif op not in (0x31, 0x35):
                    written = rt
            elif op in (0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x39, 0x3D):   # stores
                v = reg.get(rs)
                if v and v[0] in ("hi", "v", "hix"):
                    ref((v[1] + s16(imm)) & 0xFFFFFFFF, "store")
            elif op == 0 and funct in (0x21, 0x20, 0x25):    # addu / add / or: keep a table base
                a1, a2 = reg.get(rs), reg.get(rt)
                pick = None
                for v in (a1, a2):
                    if v and v[0] == "hi" and pick is None:
                        pick = ("hix", v[1])
                    elif v and v[0] == "from":
                        pick = v
                    elif v and v[0] == "v" and pick is None:
                        pick = ("from", where(v[1])[0]) if where(v[1]) else None
                if funct == 0x25 and rt == 0 and a1:
                    pick = a1                              # move
                if pick:
                    reg[rd] = pick
                    written = -1
                else:
                    written = rd
            elif op == 0:
                if funct in (0x10, 0x12):                  # mfhi/mflo
                    written = rd
                elif funct not in (0x18, 0x19, 0x1A, 0x1B, 0x0C, 0x0D, 0x0F):
                    written = rd
            elif op in (1, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17):   # branches
                this_branch = True
            elif op == 0x11:                               # cop1: mfc1 writes rt
                if rs in (0, 1, 2):
                    written = rt
                if rs == 8:
                    this_branch = True
            elif op == 0x10:
                if rs == 0:
                    written = rt
            elif op in (8, 0xA, 0xB, 0xC, 0xE, 0x18, 0x19):
                written = rt
            if written is not None and written >= 0:
                reg.pop(written, None)

            if prev_branch and pend_call:
                kind, tgt, site = pend_call
                if kind in ("jal", "j"):
                    args = {}
                    for i, rr in enumerate((4, 5, 6, 7)):
                        v = reg.get(rr)
                        if v and v[0] == "v":
                            args["a%d" % i] = v[1]
                    f["calls"].append(dict(to=tgt, site=site, kind=kind, args=args))
                else:
                    if kind == "jr" and isinstance(tgt, int) and (range_of(tgt) or (0, 0, ""))[2] == "rodata":
                        kind = "switch"
                    f["icalls"].append(dict(site=site, kind=kind,
                                            via=(["func", tgt[1]] if isinstance(tgt, tuple) else tgt)))
                pend_call = None
                for rr in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31):
                    reg.pop(rr, None)
            prev_branch = this_branch
            pc += 4
        f["refs"] = {k: sorted(v) for k, v in f["refs"].items()}

    # Stored function pointers.
    tables = {}
    for (start, size, kind, obj) in ranges:
        if kind not in ("data", "rodata"):
            continue
        b = rom_bytes(start, size)
        for o in range(0, len(b) - 3, 4):
            if (start + o) & 3:
                continue
            w = struct.unpack_from(">I", b, o)[0]
            if w in func_set:
                wh = where(start + o)
                key = "%08X" % (wh[0] if wh else start + o)
                t = tables.setdefault(key, dict(obj=obj, entries=[]))
                t["entries"].append([(wh[1] if wh else 0), w])

    out = dict(
        names={"%08X" % a: n for a, n in names.items()},
        aliases={"%08X" % a: v for a, v in aliases.items()},
        functions={"%08X" % a: dict(f, addr="%08X" % a,
                                    calls=[dict(c, to="%08X" % c["to"], site="%08X" % c["site"],
                                                args={k: "%08X" % v for k, v in c["args"].items()})
                                           for c in f["calls"]],
                                    icalls=[dict(c, site="%08X" % c["site"],
                                                 via=(None if c["via"] is None else
                                                      ("func:%08X" % c["via"][1] if isinstance(c["via"], list)
                                                       else "%08X" % c["via"])))
                                            for c in f["icalls"]],
                                    addr_taken=["%08X" % x for x in f["addr_taken"]])
                   for a, f in F.items()},
        tables=tables and {k: dict(obj=v["obj"], entries=[[o, "%08X" % x] for o, x in v["entries"]])
                           for k, v in tables.items()},
        ranges=[[("%08X" % s), z, k, o] for s, z, k, o in ranges],
    )
    with open(OUT, "w") as fh:
        json.dump(out, fh, indent=0, sort_keys=True)
    print("callgraph: %d functions, %d direct call sites, %d indirect sites, %d pointer tables -> %s" % (
        len(F), sum(len(f["calls"]) for f in F.values()), sum(len(f["icalls"]) for f in F.values()),
        len(tables), os.path.relpath(OUT, ROOT)))
    return out


# ---------------------------------------------------------------- queries

class G:
    def __init__(self, j):
        self.j = j
        self.names = j["names"]
        self.F = j["functions"]
        self.by_name = {}
        for a, n in self.names.items():
            self.by_name.setdefault(n, a)
        for a, al in j["aliases"].items():
            for n in al:
                self.by_name.setdefault(n, a)
        self.callers = {}
        for a, f in self.F.items():
            for c in f["calls"]:
                self.callers.setdefault(c["to"], []).append((a, c["kind"], c["site"]))
            for t in f["addr_taken"]:
                self.callers.setdefault(t, []).append((a, "addr", None))
            for c in f["icalls"]:
                if c["via"] and c["via"].startswith("func:"):
                    self.callers.setdefault(c["via"][5:], []).append((a, c["kind"], c["site"]))
        self.in_tables = {}
        for k, t in (j["tables"] or {}).items():
            for o, x in t["entries"]:
                self.in_tables.setdefault(x, []).append((k, o))

    def addr(self, s):
        if s in self.by_name:
            return self.by_name[s]
        m = re.match(r"^(?:0x)?([0-9A-Fa-f]{8})$", s) or re.match(r"^(?:func|D)_([0-9A-Fa-f]{8})$", s)
        if m:
            return m.group(1).upper()
        sys.exit("callgraph: no symbol %r" % s)

    def n(self, a):
        return self.names.get(a, "?%s" % a)

    def sym(self, key):
        """A data reference key 'XXXXXXXX' -> name."""
        return self.names.get(key, "D_" + key)

    def obj(self, a):
        f = self.F.get(a)
        return f["obj"] if f else "?"


def load():
    if not os.path.exists(OUT) or (os.path.exists(ELF) and os.path.getmtime(ELF) > os.path.getmtime(OUT)):
        return G(json.loads(json.dumps(build())))
    return G(json.load(open(OUT)))


def cmd_callers(g, s):
    a = g.addr(s)
    print("%s (%s) %s" % (g.n(a), a, g.obj(a)))
    for c, kind in sorted(set((c, k) for c, k, _ in g.callers.get(a, [])), key=lambda x: (g.obj(x[0]), x[0])):
        print("  %-5s %-28s %s" % (kind, g.n(c), g.obj(c)))
    for k, o in g.in_tables.get(a, []):
        print("  table %-28s +0x%X (%s)" % (g.sym(k), o, g.j["tables"][k]["obj"]))


def cmd_callees(g, s, full=False):
    a = g.addr(s)
    f = g.F[a]
    print("%s (%s) %s, %d bytes" % (f["name"], a, f["obj"], f["size"]))
    seen = []
    for c in f["calls"]:
        args = " ".join("%s=%s" % (k, g.names.get(v, "0x" + v)) for k, v in sorted(c["args"].items()))
        line = "  %-4s %-28s %s%s" % (c["kind"], g.n(c["to"]), g.obj(c["to"]), ("  [" + args + "]") if args and full else "")
        if full or line not in seen:
            seen.append(line)
    print("\n".join(seen))
    for c in f["icalls"]:
        via = c["via"]
        if via and via.startswith("func:"):
            v = "-> " + g.n(via[5:])
        elif via:
            v = "via " + g.sym(via)
        else:
            v = ""
        print("  %-4s @%s %s" % (c["kind"], c["site"], v))
    for t in f["addr_taken"]:
        print("  addr %-28s %s" % (g.n(t), g.obj(t)))
    if full:
        if f["strings"]:
            print("  strings: " + "; ".join(repr(x) for x in f["strings"]))
        if f["refs"]:
            print("  globals: " + ", ".join(
                g.sym(k) + ("" if offs == [0] else "{" + ",".join("+0x%X" % o for o in offs) + "}")
                for k, offs in sorted(f["refs"].items())))


def cmd_tree(g, root, depth, show_all):
    a = g.addr(root) if root else "%08X" % ENTRY
    seen = set()

    def walk(x, d, how):
        f = g.F.get(x)
        mark = ""
        if x in seen and not show_all:
            mark = " ..."
        print("%s%s%s %s%s" % ("  " * d, how, g.n(x), "" if not f else "[" + os.path.basename(f["obj"]) + "]", mark))
        if mark or d >= depth or not f:
            return
        seen.add(x)
        kids = []
        for c in f["calls"]:
            if c["to"] not in [k for k, _ in kids]:
                kids.append((c["to"], "" if c["kind"] == "jal" else "j "))
        for t in f["addr_taken"]:
            if t not in [k for k, _ in kids]:
                kids.append((t, "& "))
        for k, h in kids:
            walk(k, d + 1, h)
    walk(a, 0, "")


def cmd_threads(g):
    for a, f in sorted(g.F.items()):
        for c in f["calls"]:
            if g.n(c["to"]) == "osCreateThread":
                e = c["args"].get("a2")
                print("%-24s %-28s thread %s entry %s" % (
                    os.path.basename(f["obj"]), f["name"],
                    g.names.get(c["args"].get("a0", ""), c["args"].get("a0", "?")),
                    g.n(e) if e else "(not a constant)"))


def cmd_tables(g):
    for k, t in sorted((g.j["tables"] or {}).items()):
        print("%s (%s) %s: %d entries" % (g.sym(k), k, t["obj"], len(t["entries"])))
        for o, x in t["entries"]:
            print("    +0x%-4X %-28s %s" % (o, g.n(x), g.obj(x)))


def cmd_refs(g, s):
    a = g.addr(s)
    rows = []
    for fa, f in g.F.items():
        if a in f["refs"]:
            rows.append((f["obj"], f["name"], f["refs"][a]))
    print("%s (%s)" % (g.sym(a), a))
    for o, n, offs in sorted(rows):
        print("  %-30s %-28s %s" % (o, n, ",".join("+0x%X" % x for x in offs)))


def cmd_file(g, s):
    key = s if s.startswith(("src/", "lib/", "asm/")) else (GF.resolve(s) or "src/" + s)
    key = re.sub(r"\.o$", "", key)
    fs = sorted(a for a, f in g.F.items() if f["obj"] == key)
    if not fs:
        sys.exit("callgraph: no functions in %s" % key)
    mine = set(fs)
    print("%s: %d functions" % (key, len(fs)))
    for a in fs:
        f = g.F[a]
        ext_in = sorted(set(os.path.basename(g.obj(c)) for c, k, _ in g.callers.get(a, []) if c not in mine))
        tbl = ["%s+0x%X" % (g.sym(k), o) for k, o in g.in_tables.get(a, [])]
        print("  %s %-24s %5d B  in: %s%s" % (a, f["name"], f["size"], ", ".join(ext_in) or "-",
                                              ("  tables: " + ", ".join(tbl)) if tbl else ""))
        if f["strings"]:
            print("        strings: " + "; ".join(repr(x) for x in f["strings"][:8]))
    out = {}
    for a in fs:
        for c in g.F[a]["calls"]:
            if c["to"] not in mine:
                out.setdefault(g.obj(c["to"]), set()).add(g.n(c["to"]))
    print("  calls out:")
    for o, ns in sorted(out.items()):
        print("    %-30s %s" % (o, ", ".join(sorted(ns))))


def cmd_strings(g, pat):
    for a, f in sorted(g.F.items()):
        for s in f["strings"]:
            if not pat or re.search(pat, s):
                print("%-28s %-26s %r" % (f["name"], os.path.basename(f["obj"]), s))


def cmd_globals(g):
    use = {}
    for a, f in g.F.items():
        for k in f["refs"]:
            use.setdefault(k, set()).add(f["obj"])
    for k in sorted(use):
        print("%s %-28s %s" % (k, g.sym(k), " ".join(sorted(os.path.basename(o) for o in use[k]))))


def main(argv):
    if not argv:
        sys.exit(__doc__)
    cmd, rest = argv[0], argv[1:]
    if cmd == "build":
        build()
        return
    g = load()
    if cmd == "callers":
        cmd_callers(g, rest[0])
    elif cmd == "callees":
        cmd_callees(g, rest[0])
    elif cmd == "info":
        cmd_callers(g, rest[0])
        cmd_callees(g, rest[0], full=True)
    elif cmd == "tree":
        depth, show_all, root = 6, False, None
        i = 0
        while i < len(rest):
            if rest[i] == "--depth":
                depth = int(rest[i + 1]); i += 2; continue
            if rest[i] == "--all":
                show_all = True
            else:
                root = rest[i]
            i += 1
        cmd_tree(g, root, depth, show_all)
    elif cmd == "threads":
        cmd_threads(g)
    elif cmd == "tables":
        cmd_tables(g)
    elif cmd == "refs":
        cmd_refs(g, rest[0])
    elif cmd == "file":
        cmd_file(g, rest[0])
    elif cmd == "strings":
        cmd_strings(g, rest[0] if rest else None)
    elif cmd == "globals":
        cmd_globals(g)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
