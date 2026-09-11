#!/usr/bin/env python3
"""
Report decompilation progress.

Classifies every byte of the ROM's code segment by its provenance:
  C        - built from src/*.c   (decompiled)
  asm      - built from asm/*.s   (disassembled, not yet decompiled)
  raw      - built from assets/*.bin (not yet classified at all)

Reads the linker .map when present; otherwise falls back to counting the
sizes of the split output on disk.
"""
import os
import re
import sys

CODE_SEG_START = 0x1000
CODE_SEG_END = 0xF6680  # end of the main linked segment (start of assets)


def map_symbol_sizes(map_path):
    """Size of every symbol in the linker map: delta to the next address."""
    import bisect
    try:
        text = open(map_path, errors="replace").read()
    except OSError:
        return {}
    syms = re.findall(r"^\s+0x([0-9a-fA-F]{8,16})\s+(\S+)\s*$", text, re.M)
    addr = {n: int(a, 16) & 0xFFFFFFFF for a, n in syms}
    slist = sorted(set(addr.values()))
    sizes = {}
    for n, a in addr.items():
        i = bisect.bisect_right(slist, a)
        if i < len(slist):
            sizes[n] = slist[i] - a
    return sizes


def global_asm_bytes(map_path="build/glover.map"):
    """Bytes that live in a .c but are still assembly via #pragma GLOBAL_ASM.

    Those must not count as decompiled: the .c is only a container. The size
    of each pragma'd chunk comes from a "nonmatching <sym>, 0xSIZE" line in
    its .s when present; splat's C-segment output omits the size, so the
    fallback is the symbol's extent in the linker map (delta to the next
    symbol address, exact for this fully-labelled ROM).
    """
    import glob, os.path
    pragma = re.compile(r'#pragma\s+GLOBAL_ASM\s*\(\s*"([^"]+)"\s*\)')
    size_re = re.compile(r'^\s*nonmatching\s+(\S+?),\s*(0x[0-9A-Fa-f]+|\d+)\s*$', re.M)
    map_sizes = map_symbol_sizes(map_path)
    per_obj = {}
    for c in glob.glob("src/**/*.c", recursive=True):
        total = 0
        try:
            text = open(c, errors="replace").read()
        except OSError:
            continue
        for m in pragma.finditer(text):
            path = m.group(1)
            size = None
            try:
                sm = size_re.search(open(path, errors="replace").read())
                if sm:
                    size = int(sm.group(2), 0)
            except OSError:
                pass
            if size is None:
                sym = os.path.splitext(os.path.basename(path))[0]
                size = map_sizes.get(sym)
            if size:
                total += size
        if total:
            per_obj["build/" + c + ".o"] = total
    return per_obj


def from_map(path):
    """Sum section sizes per input object from a GNU ld map."""
    try:
        text = open(path, errors="replace").read()
    except OSError:
        return None
    pat = re.compile(
        r"^\s*(\.[\w.\-$]+)\s*\n?\s*0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(\S+)", re.M
    )
    buckets = {"C": 0, "asm": 0, "raw": 0}
    per_file = {}
    seen = set()  # a map can list the same input section more than once
    for m in pat.finditer(text):
        sec, addr, size, obj = m.groups()
        size = int(size, 16)
        # Only sections that actually reach the ROM. The assembler also emits
        # .pdr/.reginfo/.MIPS.abiflags metadata, which the linker discards --
        # counting those inflated the total by ~43 KB.
        if size == 0 or not sec.startswith((".text", ".data", ".rodata")):
            continue
        # The map lists both output sections (".main 0x.. 0x.. load address ..")
        # and the input sections that feed them. Counting both double-counts
        # every byte, so keep only real input objects.
        if not (obj.endswith(".o") or "/" in obj):
            continue
        key = (obj, sec, addr)
        if key in seen:
            continue
        seen.add(key)
        if "/src/" in obj or obj.endswith(".c.o"):
            k = "C"
        elif "/assets/" in obj:
            k = "raw"
        else:
            k = "asm"
        buckets[k] += size
        per_file[obj] = per_file.get(obj, 0) + size
    if not any(buckets.values()):
        return None
    # Reclassify GLOBAL_ASM bytes: they sit in a .c but are still assembly.
    for obj, n in global_asm_bytes().items():
        n = min(n, per_file.get(obj, 0))
        buckets["C"] -= n
        buckets["asm"] += n
    return buckets, per_file


def from_disk():
    """Fallback: size split output directly."""
    buckets = {"C": 0, "asm": 0, "raw": 0}

    def walk(root, key, exts):
        n = 0
        for dirpath, _, files in os.walk(root):
            for f in files:
                if f.endswith(exts):
                    n += os.path.getsize(os.path.join(dirpath, f))
        buckets[key] += n

    # .s files are text, so their byte size is not code size; count instructions
    if os.path.isdir("asm"):
        insns = 0
        for dirpath, _, files in os.walk("asm"):
            for f in files:
                if not f.endswith(".s"):
                    continue
                with open(os.path.join(dirpath, f), errors="replace") as fh:
                    for ln in fh:
                        s = ln.strip()
                        if not s or s.startswith(("#", "/*", "*", ".")) or s.endswith(":"):
                            continue
                        insns += 1
        buckets["asm"] = insns * 4
    walk("assets", "raw", (".bin",))
    return buckets, {}


def bar(frac, width=40):
    n = int(frac * width)
    return "[" + "#" * n + "-" * (width - n) + "]"


def main():
    res = from_map("build/glover.map")
    src = "linker map"
    if res is None:
        res = from_disk()
        src = "split output on disk"
    buckets, per_file = res

    # Raw asset blobs (textures, audio, level data) are not decompilation work --
    # they link verbatim in any matching decomp. Progress is measured against
    # code only, which is what there is actually C to write for.
    code_total = buckets["C"] + buckets["asm"]
    total = sum(buckets.values())
    if total == 0:
        print("nothing to measure yet - run 'make split' first")
        return 1

    print(f"Glover (USA) decompilation progress   (source: {src})")
    print("=" * 62)
    for k, label in (("C", "decompiled (C)"), ("asm", "remaining (asm)")):
        v = buckets[k]
        frac = v / code_total if code_total else 0
        print(f"  {label:<22} {bar(frac)} {100 * frac:6.2f}%  {v:>9,} B")
    print("=" * 62)
    print(f"  {'code total':<22} {'':40}  {'':6}  {code_total:>9,} B")

    print(f"\n  matching C coverage: {100 * buckets['C'] / code_total:.2f}% of code")
    if buckets["raw"]:
        print(f"\n  (excluded: {buckets['raw']:,} B of raw assets -- textures, audio and\n"
              f"   level data that link verbatim and are not decompilation work.\n"
              f"   ROM total {total:,} B)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
