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
of a verified build: for each object, each section's contents, each relocation
(offset, type, symbol NAME, so a renumbered symbol table is not a difference
but a retargeted relocation is), every symbol, and the bytes of each function.
`check` fails on any difference at all and exits non-zero.

It takes over when a function is decompiled or a pragma changes: that is a
real change to the object, so re-run `save` after the `make verify` that
accepts it.
"""
import glob
import hashlib
import json
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASELINE = os.path.join(ROOT, "notes", "reconcile", "objcheck.baseline")
SKIP = {".symtab", ".strtab", ".shstrtab"}


def sha(b):
    return hashlib.sha1(b).hexdigest()[:16]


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
            n = cstr(strtab, name)
            if info & 0xF == 3:      # section symbol
                n = sec
            syms.append(dict(name=n, value=value, size=size, info=info, other=other, sec=sec))
    out = {"file": sha(d), "sections": {}, "relocs": {}, "functions": {}}
    for s in secs:
        if s["sname"] in SKIP or s["type"] == 0:
            continue
        if s["type"] == 9:           # SHT_REL
            rows = []
            for i in range(s["size"] // 8):
                off, info = struct.unpack_from(">II", s["data"], i * 8)
                rows.append("%x %d %s" % (off, info & 0xFF, syms[info >> 8]["name"]))
            out["relocs"][s["sname"]] = {"n": len(rows), "sha": sha("\n".join(rows).encode()), "rows": rows}
        else:
            out["sections"][s["sname"]] = "%x %x %x %d %s" % (s["type"], s["flags"], s["size"], s["align"], sha(s["data"]))
    rows = sorted("%s %s %x %x %x %x" % (y["name"], y["sec"], y["value"], y["size"], y["info"], y["other"])
                  for y in syms if y["name"] and y["info"] & 0xF != 4)
    out["symbols"] = {"n": len(rows), "sha": sha("\n".join(rows).encode()), "rows": rows}
    text = next((s for s in secs if s["sname"] == ".text"), None)
    if text:
        funcs = sorted((y["value"], y["name"]) for y in syms if y["sec"] == ".text" and y["info"] & 0xF == 2)
        for i, (v, n) in enumerate(funcs):
            end = funcs[i + 1][0] if i + 1 < len(funcs) else text["size"]
            rel = [r for r in out["relocs"].get(".rel.text", {}).get("rows", []) if v <= int(r.split()[0], 16) < end]
            rel = ["%x %s" % (int(r.split()[0], 16) - v, r.split(" ", 1)[1]) for r in rel]
            out["functions"][n] = sha(text["data"][v:end] + "\n".join(rel).encode())
    return out


def objects():
    return sorted(os.path.relpath(p, ROOT) for p in glob.glob(os.path.join(ROOT, "build", "src", "**", "*.c.o"), recursive=True))


def slim(dg):
    """What is stored: digests only, not the row lists they were taken over."""
    return {"file": dg["file"], "sections": dg["sections"],
            "relocs": {k: "%d %s" % (v["n"], v["sha"]) for k, v in dg["relocs"].items()},
            "symbols": "%d %s" % (dg["symbols"]["n"], dg["symbols"]["sha"]),
            "functions": dg["functions"]}


def save():
    data = {o: slim(digest(os.path.join(ROOT, o))) for o in objects()}
    with open(BASELINE, "w") as f:
        json.dump(data, f, indent=0, sort_keys=True)
        f.write("\n")
    print("objcheck: baseline of %d objects written to %s" % (len(data), os.path.relpath(BASELINE, ROOT)))


def check(which):
    base = json.load(open(BASELINE))
    objs = which or objects()
    bad = 0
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
        for k in sorted(set(got["relocs"]) | set(want["relocs"])):
            if got["relocs"].get(k) != want["relocs"].get(k):
                print("    relocs  %-16s baseline [%s]  now [%s]" % (k, want["relocs"].get(k), got["relocs"].get(k)))
        if got["symbols"] != want["symbols"]:
            print("    symbols          baseline [%s]  now [%s]" % (want["symbols"], got["symbols"]))
        fd = sorted(k for k in set(got["functions"]) | set(want["functions"]) if got["functions"].get(k) != want["functions"].get(k))
        if fd:
            print("    functions whose bytes or relocations changed: %s" % ", ".join(fd))
        if got["sections"] == want["sections"] and got["relocs"] == want["relocs"] and got["symbols"] == want["symbols"]:
            print("    only the file digest differs (section order or padding in the container)")
    gone = [o for o in base if not which and not os.path.exists(os.path.join(ROOT, o))]
    for o in gone:
        if o not in objs:
            print("MISSING  %s" % o)
            bad += 1
    if bad:
        print("objcheck: FAIL, %d of %d objects differ from the baseline" % (bad, len(objs)))
        return 1
    print("objcheck: OK, %d objects identical to the baseline (sections, relocations, symbols)" % len(objs))
    return 0


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "save":
        save()
    elif len(sys.argv) >= 2 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2:]))
    else:
        sys.exit(__doc__)
