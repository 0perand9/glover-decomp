#!/usr/bin/env python3
"""
Compare a single function in the built ROM against the original.

This is the inner loop of decompilation: rewrite a function in C, rebuild, then
run this to see instruction-by-instruction whether it still matches.

    tools/diff_func.py func_80139DE8
    tools/diff_func.py 0x80139DE8 --context 40

Exit code 0 if the function matches, 1 if it does not.
"""
import argparse
import re
import struct
import sys

BASE_VRAM = 0x80100000
BASE_ROM = 0x1000
JR_RA = 0x03E00008

GREEN = "\033[32m"
RED = "\033[31m"
DIM = "\033[2m"
OFF = "\033[0m"


def vram_to_rom(vram):
    return vram - BASE_VRAM + BASE_ROM


def resolve(name, symfiles):
    """Turn 'func_80139DE8' or '0x80139DE8' into a vram address."""
    m = re.fullmatch(r"(?:0x)?([0-9a-fA-F]{8})", name)
    if m:
        return int(m.group(1), 16)
    m = re.search(r"_([0-9a-fA-F]{8})$", name)
    if m:
        return int(m.group(1), 16)
    for path in symfiles:
        try:
            text = open(path, errors="replace").read()
        except OSError:
            continue
        m = re.search(rf"^\s*{re.escape(name)}\s*=\s*(0x[0-9a-fA-F]+)", text, re.M)
        if m:
            return int(m.group(1), 16)
    raise SystemExit(f"error: cannot resolve symbol {name!r} to an address")


def find_end(data, start_off, limit=0x4000):
    """Walk to the function's 'jr $ra' and include its delay slot."""
    off = start_off
    while off < start_off + limit and off + 8 <= len(data):
        if struct.unpack(">I", data[off:off + 4])[0] == JR_RA:
            return off + 8
        off += 4
    return start_off + limit


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("symbol", help="function name or vram address")
    ap.add_argument("--base", default="baserom.z64")
    ap.add_argument("--built", default="build/glover.z64")
    ap.add_argument("--context", type=int, default=0,
                    help="extra instructions to show past the end")
    args = ap.parse_args()

    try:
        import rabbitizer
    except ImportError:
        raise SystemExit("error: rabbitizer not installed (use the project venv)")

    base = open(args.base, "rb").read()
    try:
        built = open(args.built, "rb").read()
    except OSError:
        raise SystemExit(f"error: no built ROM at {args.built}; run make first")

    vram = resolve(args.symbol, ["linker_scripts/undefined_funcs_auto.txt",
                                 "linker_scripts/symbol_addrs.txt"])
    start = vram_to_rom(vram)
    if not (0 <= start < len(base)):
        raise SystemExit(f"error: vram 0x{vram:08X} is outside the main segment")
    end = find_end(base, start) + args.context * 4

    print(f"{args.symbol}  vram 0x{vram:08X}  rom 0x{start:06X}-0x{end:06X} "
          f"({(end - start) // 4} instructions)\n")

    bad = 0
    for off in range(start, min(end, len(base)), 4):
        wb = struct.unpack(">I", base[off:off + 4])[0]
        wg = struct.unpack(">I", built[off:off + 4])[0] if off + 4 <= len(built) else None
        va = BASE_VRAM + (off - BASE_ROM)

        def dis(w):
            if w is None:
                return "<past end of built ROM>"
            i = rabbitizer.Instruction(w, va)
            return i.disassemble(None, 0) if i.isValid() else f".word 0x{w:08X}"

        if wb == wg:
            print(f"  {DIM}{va:08X}  {wb:08X}  {dis(wb)}{OFF}")
        else:
            bad += 1
            print(f"{RED}- {va:08X}  {wb:08X}  {dis(wb)}{OFF}")
            print(f"{GREEN}+ {va:08X}  "
                  f"{'--------' if wg is None else format(wg, '08X')}  {dis(wg)}{OFF}")

    total = (min(end, len(base)) - start) // 4
    if bad == 0:
        print(f"\n{GREEN}MATCH{OFF}  all {total} instructions identical")
        return 0
    print(f"\n{RED}DIFFERS{OFF}  {bad}/{total} instructions differ")
    return 1


if __name__ == "__main__":
    sys.exit(main())
