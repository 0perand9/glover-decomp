#!/usr/bin/env python3
"""
Object-level regression check for changes that must not move a byte.

A header or declaration edit is a refactor: every C object must come out
exactly as it did before. `make verify` proves that for the linked ROM; this
proves it per object, and names the function that changed.

    make objcheck                       rebuild the C objects, compare with the baseline
    python notes/reconcile/objcheck.py check [objects...]
    python notes/reconcile/objcheck.py save      (only from a tree `make verify` has passed)

The baseline, notes/reconcile/objcheck.baseline, is a digest of every C object
of a verified build. `save` also writes notes/reconcile/objcheck.linked, the
addresses that build's link gave the names only a link defines, so `check`
works without a linked build/glover.elf (CI, which has no ROM to link with). What is compared is each section AS THE LINKER WILL WRITE
IT: every relocation is applied here, with the address the symbol has in the
ROM (taken from its name, D_8029030C, or from linker_scripts/), so the digest
is of the bytes that reach the ROM. `check` fails on any difference in those
bytes, in a section's size or in a symbol the object defines, and exits
non-zero.

Why resolved and not the raw object: `D_8029030C` and `D_802902D8.unk34` are
the same address, and an object that swaps one for the other has different
relocation entries and different in-place addends while linking to identical
bytes. Comparing raw objects called every such change a failure; it was
caught on the first one tried. A relocation against a symbol whose address is
not known here (a function-local label, a section) is resolved relative to
its section, which is exact as long as the object's own layout is unchanged,
and a changed layout shows up as changed sizes.

It takes over when a function is decompiled or a pragma changes: that is a
real change to the object, so re-run `save` after the `make verify` that
accepts it.

Renamed symbols (tools/rename.py, notes/names/*.tsv) are read back under the
name the table renamed them from, before anything else looks at them: the
address of `jalloc` is that of func_8013FCDC, and an object that defines
`jalloc` where the baseline's defined func_8013FCDC has the same symbols. So a
rename batch is checked against the baseline it started from, and the
baseline needs no re-save for it. A rename chain (a -> b, then b -> c) is
followed to its start.
"""
import glob
import hashlib
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASELINE = os.path.join(ROOT, "notes", "reconcile", "objcheck.baseline")
# The addresses the baseline's link gave the names only a link defines
# (linked_symbols), for a check with no linked ELF to read them from.
LINKED = os.path.join(ROOT, "notes", "reconcile", "objcheck.linked")
SKIP = {".symtab", ".strtab", ".shstrtab",
        # IDO's debug section (the three IDO audio objects). It differs from
        # build to build, in size too, and the link discards it.
        ".mdebug"}


def sha(b):
    return hashlib.sha1(b).hexdigest()[:16]


_ADDR = None
_CANON = None


def canonical(name):
    """The name a renamed symbol had before notes/names/*.tsv renamed it."""
    global _CANON
    if _CANON is None:
        _CANON = {}
        for f in sorted(glob.glob(os.path.join(ROOT, "notes", "names", "*.tsv"))):
            for ln in open(f):
                if not ln.strip() or ln.lstrip().startswith("#"):
                    continue
                c = [x.strip() for x in ln.rstrip("\n").split("\t")]
                if len(c) >= 3 and c[0] in ("func", "var", "static"):
                    _CANON[c[2]] = c[1]
    seen = set()
    while name in _CANON and name not in seen:
        seen.add(name)
        name = _CANON[name]
    return name


def address(name):
    """The ROM address of an external symbol, or None."""
    global _ADDR
    m = re.match(r"^(?:D|func|jtbl|B)_([0-9A-Fa-f]{8})$", name)
    if m:
        return int(m.group(1), 16)
    if _ADDR is None:
        _ADDR = {}
        aliases = {}
        for f in glob.glob(os.path.join(ROOT, "linker_scripts", "*.txt")):
            for ln in open(f):
                m = re.match(r"\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*0x([0-9A-Fa-f]+)\s*;", ln)
                if m:
                    _ADDR.setdefault(m.group(1), int(m.group(2), 16))
                    _ADDR.setdefault(canonical(m.group(1)), int(m.group(2), 16))
                m = re.match(r"\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", ln)
                if m:
                    aliases.setdefault(m.group(1), m.group(2))
        # A second name for an address (`_B04D58A0SegmentRomEnd = D_B04DA9A0;`,
        # whose target the asset pack defines): the target's address.
        for n, target in aliases.items():
            if n not in _ADDR:
                v = address(target)
                if v is not None:
                    _ADDR[n] = v
        # Last: the RSP microcode's SDK names (rspbootTextEnd, aspMainDataStart,
        # ...), which build/lib/ucode/*.o define rather than a linker_scripts line
        # (Makefile), and the names the assembly objects define. Their address
        # is the one the link gave them: from build/glover.elf when there is
        # one, else as `save` recorded them from a verified link (CI has no ROM,
        # so no link). Only those names: anything else still unknown is
        # reported as before.
        linked = linked_symbols()
        if not linked:
            try:
                linked = {n: int(v, 16) for n, v in json.load(open(LINKED)).items()}
            except OSError:
                linked = {}
        for n, v in linked.items():
            _ADDR.setdefault(n, v)
        # Aliases written by name in the linker scripts (`func_801C4030 =
        # sqrtf;`, `gX = gY + 0x34;`): resolved once their right side is known.
        alias = []
        for f in glob.glob(os.path.join(ROOT, "linker_scripts", "*.txt")):
            for ln in open(f):
                m = re.match(r"\s*([A-Za-z_]\w*)\s*=\s*([A-Za-z_]\w*)\s*(?:\+\s*(0x[0-9A-Fa-f]+|\d+))?\s*;", ln)
                if m:
                    alias.append((m.group(1), m.group(2), int(m.group(3), 0) if m.group(3) else 0))
        for _ in range(4):
            for a, b, off in alias:
                if a not in _ADDR and b in _ADDR:
                    _ADDR[a] = _ADDR[b] + off
                    _ADDR.setdefault(canonical(a), _ADDR[a])
    return _ADDR.get(name)


def linked_symbols():
    """name -> address in build/glover.elf, for the names the microcode objects
    (build/lib/ucode/*.o) and the assembly objects (src/**/*.s: sqrtf in
    lib/libultra/src/gu/sqrtf.s) define, which no linker_scripts line gives.
    Empty when there is no linked ELF."""
    names = set()
    for o in glob.glob(os.path.join(ROOT, "build", "lib", "ucode", "*.o")):
        names |= set(elf_symbols(o))
    for d in ("src", "lib"):
        for o in glob.glob(os.path.join(ROOT, "build", d, "**", "*.s.o"), recursive=True):
            names |= set(elf_symbols(o))
    return {n: v for n, v in elf_symbols(os.path.join(ROOT, "build", "glover.elf")).items()
            if n in names and not n.startswith(".L")}


def elf_symbols(path):
    """Defined symbols of an ELF32 big-endian file, name -> value."""
    try:
        d = open(path, "rb").read()
    except OSError:
        return {}
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum = struct.unpack_from(">HH", d, 0x2E)
    out = {}
    for i in range(shnum):
        sh = struct.unpack_from(">10I", d, shoff + i * shentsize)
        if sh[1] != 2:               # SHT_SYMTAB
            continue
        st = struct.unpack_from(">10I", d, shoff + sh[6] * shentsize)
        for k in range(sh[5] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(">IIIBBH", d, sh[4] + k * 16)
            if name and shndx:
                e = d.index(b"\0", st[4] + name)
                out.setdefault(d[st[4] + name:e].decode(), value)
    return out


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def apply_relocs(data, relocs, syms, unknown):
    """Apply REL relocations the way ld does. relocs: [(offset, type, symbol index)]."""
    b = bytearray(data)

    def word(o):
        return struct.unpack_from(">I", b, o)[0]

    def put(o, v):
        struct.pack_into(">I", b, o, v & 0xFFFFFFFF)

    def value(i):
        y = syms[i]
        if y["sec"] == "UND":
            a = address(y["name"])
            if a is None:
                unknown.add(y["name"])
                return 0x70000000 + (int(hashlib.sha1(y["name"].encode()).hexdigest()[:6], 16) & ~3)
            return a
        return y["value"]            # defined here: section-relative

    # A REL HI16's addend is completed by the low half of the next LO16
    # AGAINST THE SAME SYMBOL (ld's mips_elf_next_relocation), not by whatever
    # LO16 comes next: two pairs can be interleaved by a filled delay slot.
    los = [(i, off, idx) for i, (off, typ, idx) in enumerate(relocs) if typ == 6]
    lo_addend = {i: s16(word(off) & 0xFFFF) for i, off, idx in los}
    for i, (off, typ, idx) in enumerate(relocs):
        S = value(idx)
        w = word(off)
        if typ == 5:                 # R_MIPS_HI16
            lo = next((lo_addend[j] for j, loff, lidx in los if j > i and lidx == idx), None)
            if lo is None:
                unknown.add("HI16 with no LO16 against the same symbol")
                lo = 0
            ahl = ((w & 0xFFFF) << 16) + lo
            put(off, (w & 0xFFFF0000) | (((S + ahl + 0x8000) >> 16) & 0xFFFF))
        elif typ == 6:               # R_MIPS_LO16
            lo = lo_addend[i]
            put(off, (w & 0xFFFF0000) | ((S + lo) & 0xFFFF))
        elif typ == 4:               # R_MIPS_26
            put(off, (w & 0xFC000000) | (((S + ((w & 0x03FFFFFF) << 2)) >> 2) & 0x03FFFFFF))
        elif typ == 2:               # R_MIPS_32
            put(off, w + S)
        else:
            unknown.add("relocation type %d" % typ)
    return bytes(b)


def digest(path):
    d = open(path, "rb").read()
    if d[:4] != b"\x7fELF" or d[4] != 1 or d[5] != 2:
        raise SystemExit("%s: not a big-endian ELF32 object" % path)
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
    secs = []
    for i in range(shnum):
        name, typ, flags, addr, off, size, link, info, align, entsize = struct.unpack_from(">10I", d, shoff + i * shentsize)
        secs.append(dict(name=name, type=typ, flags=flags, off=off, size=size, link=link, info=info, align=align, entsize=entsize))

    def cstr(tab, o):
        e = d.index(b"\0", tab["off"] + o)
        return d[tab["off"] + o:e].decode()

    for s in secs:
        s["sname"] = cstr(secs[shstrndx], s["name"])
        s["data"] = b"" if s["type"] == 8 else d[s["off"]:s["off"] + s["size"]]
    syms = []
    symtab = next((s for s in secs if s["type"] == 2), None)
    if symtab:
        strtab = secs[symtab["link"]]
        for i in range(symtab["size"] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(">IIIBBH", symtab["data"], i * 16)
            sec = {0: "UND", 0xFFF1: "ABS", 0xFFF2: "COMMON"}.get(shndx) or (secs[shndx]["sname"] if shndx < len(secs) else hex(shndx))
            n = canonical(cstr(strtab, name))
            if info & 0xF == 3:      # section symbol
                n = sec
            syms.append(dict(name=n, value=value, size=size, info=info, other=other, sec=sec))
    out = {"sections": {}, "functions": {}, "unknown": []}
    unknown = set()
    rels = {}
    for s in secs:
        if s["type"] == 9:           # SHT_REL: applies to section s["info"]
            rows = []
            for i in range(s["size"] // 8):
                off, info = struct.unpack_from(">II", s["data"], i * 8)
                rows.append((off, info & 0xFF, info >> 8))
            rels[s["info"]] = rows
    linked = {}
    for i, s in enumerate(secs):
        if s["sname"] in SKIP or s["type"] in (0, 9) or s["sname"] in (".pdr", ".reginfo", ".MIPS.abiflags", ".gnu.attributes"):
            continue
        data = apply_relocs(s["data"], rels.get(i, []), syms, unknown) if s["data"] else b""
        linked[s["sname"]] = data
        out["sections"][s["sname"]] = "%x %x %x %d %s" % (s["type"], s["flags"], s["size"], s["align"], sha(data))
    rows = sorted("%s %s %x %x %x %x" % (y["name"], y["sec"], y["value"], y["size"], y["info"], y["other"])
                  for y in syms if y["name"] and y["info"] & 0xF not in (3, 4) and y["sec"] != "UND"
                  and y["info"] >> 4 != 0)
    out["symbols"] = {"n": len(rows), "sha": sha("\n".join(rows).encode()), "rows": rows}
    text = next((s for s in secs if s["sname"] == ".text"), None)
    if text:
        funcs = sorted((y["value"], y["name"]) for y in syms if y["sec"] == ".text" and y["info"] & 0xF == 2)
        for i, (v, n) in enumerate(funcs):
            end = funcs[i + 1][0] if i + 1 < len(funcs) else text["size"]
            out["functions"][n] = sha(linked[".text"][v:end])
    out["unknown"] = sorted(unknown)
    return out


def defines_bss(obj):
    try:
        for ln in open(os.path.join(ROOT, "Makefile")):
            if ln.startswith(obj + ":") and "COMM_IN_ORDER" in ln and ":= 1" in ln.replace(" ", " "):
                return True
    except OSError:
        pass
    return False


def objects():
    """Every C object: the game's under build/src/, the libraries' under
    build/lib/ (notes/LIBRARIES.md)."""
    return sorted(os.path.relpath(p, ROOT) for d in ("src", "lib")
                  for p in glob.glob(os.path.join(ROOT, "build", d, "**", "*.c.o"), recursive=True))


def slim(dg):
    """What is stored: digests only, not the row lists they were taken over."""
    return {"sections": dg["sections"],
            "symbols": "%d %s" % (dg["symbols"]["n"], dg["symbols"]["sha"]),
            "functions": dg["functions"]}


def save():
    linked = linked_symbols()
    if not linked:
        raise SystemExit("objcheck: save needs the linked build/glover.elf of a verified build")
    data = {o: slim(digest(os.path.join(ROOT, o))) for o in objects()}
    with open(BASELINE, "w") as f:
        json.dump(data, f, indent=0, sort_keys=True)
        f.write("\n")
    with open(LINKED, "w") as f:
        json.dump({n: "%08X" % v for n, v in linked.items()}, f, indent=0, sort_keys=True)
        f.write("\n")
    print("objcheck: baseline of %d objects written to %s" % (len(data), os.path.relpath(BASELINE, ROOT)))


def check(which):
    base = json.load(open(BASELINE))
    objs = which or objects()
    bad = 0
    if not which:
        for o in sorted(set(base) - set(objs)):
            print("GONE     %s (in the baseline, not built)" % o)
            bad += 1
    for o in objs:
        o = os.path.relpath(os.path.join(ROOT, o), ROOT) if not os.path.isabs(o) else os.path.relpath(o, ROOT)
        if o not in base:
            print("NEW      %s (not in the baseline)" % o)
            bad += 1
            continue
        if not os.path.exists(os.path.join(ROOT, o)):
            print("MISSING  %s" % o)
            bad += 1
            continue
        got = slim(digest(os.path.join(ROOT, o)))
        want = base[o]
        if got == want:
            continue
        bad += 1
        print("DIFFERS  %s" % o)
        for k in sorted(set(got["sections"]) | set(want["sections"])):
            if got["sections"].get(k) != want["sections"].get(k):
                print("    section %-16s baseline [%s]  now [%s]" % (k, want["sections"].get(k), got["sections"].get(k)))
        if got["symbols"] != want["symbols"]:
            print("    symbols          baseline [%s]  now [%s]" % (want["symbols"], got["symbols"]))
        fd = sorted(k for k in set(got["functions"]) | set(want["functions"]) if got["functions"].get(k) != want["functions"].get(k))
        if fd:
            print("    functions whose bytes or relocations changed: %s" % ", ".join(fd))
        if got["symbols"] != want["symbols"] and got["sections"].get(".text", "").split()[2:3] == want["sections"].get(".text", "").split()[2:3] and defines_bss(o):
            print("    LIKELY CAUSE, if this file's code was not edited: the object defines its own .bss, its symbols"
                  " moved and .text kept its size. cc1 places a file's .bss in FIRST-DECLARATION order, so an"
                  " `extern` for one of its uninitialised globals in a header (include/<module>.h) reorders the"
                  " block. The rule is all of them or none: `python notes/reconcile/var.py check`.")
    gone = [o for o in base if not which and not os.path.exists(os.path.join(ROOT, o))]
    for o in gone:
        if o not in objs:
            print("MISSING  %s" % o)
            bad += 1
    if bad:
        print("objcheck: FAIL, %d of %d objects differ from the baseline" % (bad, len(objs)))
        return 1
    print("objcheck: OK, %d objects link to the same bytes as the baseline" % len(objs))
    return 0


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "save":
        save()
    elif len(sys.argv) >= 2 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2:]))
    else:
        sys.exit(__doc__)
