#!/usr/bin/env python3
"""
Search compiler flags for the combination that reproduces a function's bytes.

Given a C file and a target function in the base ROM, compile the C under many
flag combinations and report how many instruction words match the original.
This is how the project pins down which compiler and flags built each file.

    tools/calibrate.py /tmp/cal/t.c func_801CB2D0
"""
import argparse
import os
import re
import struct
import subprocess
import sys
import tempfile

BASE_VRAM = 0x80100000
BASE_ROM = 0x1000
JR_RA = 0x03E00008

FLAG_SETS = [
    "-O0", "-O1", "-O2", "-Os", "-O3",
    "-O1 -fomit-frame-pointer", "-O2 -fomit-frame-pointer",
    "-O0 -fomit-frame-pointer",
    "-O1 -fno-delayed-branch", "-O2 -fno-delayed-branch",
    "-O1 -mno-abicalls -fno-pic", "-O2 -mno-abicalls -fno-pic",
    "-O1 -mno-abicalls -fno-pic -G0", "-O2 -mno-abicalls -fno-pic -G0",
    "-O2 -mno-abicalls -fno-pic -G0 -fno-strict-aliasing",
    "-O1 -mno-abicalls -fno-pic -G0 -fno-strict-aliasing",
]


def target_words(rom, vram):
    off = vram - BASE_VRAM + BASE_ROM
    words = []
    while off + 4 <= len(rom):
        w = struct.unpack(">I", rom[off:off + 4])[0]
        words.append(w)
        if w == JR_RA:
            words.append(struct.unpack(">I", rom[off + 4:off + 8])[0])
            break
        off += 4
    return words


def compile_words(gcc, objcopy, cfile, flags, extra):
    with tempfile.TemporaryDirectory() as td:
        obj = os.path.join(td, "o.o")
        binf = os.path.join(td, "o.bin")
        cmd = [gcc, "-c", "-EB", "-mabi=32"] + extra.split() + flags.split() + \
              ["-o", obj, cfile]
        p = subprocess.run(cmd, capture_output=True, text=True)
        if p.returncode != 0:
            return None, p.stderr.strip().splitlines()[-1] if p.stderr else "compile failed"
        p = subprocess.run([objcopy, "-O", "binary", "--only-section=.text", obj, binf],
                           capture_output=True, text=True)
        if p.returncode != 0:
            return None, "objcopy failed"
        data = open(binf, "rb").read()
        return [struct.unpack(">I", data[i:i + 4])[0]
                for i in range(0, len(data) - 3, 4)], None


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cfile")
    ap.add_argument("symbol", help="target function, e.g. func_801CB2D0")
    ap.add_argument("--base", default="baserom.z64")
    ap.add_argument("--gcc", default=os.environ.get("MIPS_GCC", "mips-unknown-linux-gnu-gcc"))
    ap.add_argument("--objcopy", default=os.environ.get("MIPS_OBJCOPY",
                                                        "mips-unknown-linux-gnu-objcopy"))
    ap.add_argument("--extra", default="-mips2", help="flags applied to every attempt")
    ap.add_argument("--show-best", action="store_true", help="dump best disassembly diff")
    args = ap.parse_args()

    m = re.search(r"_([0-9a-fA-F]{8})$", args.symbol)
    if not m:
        raise SystemExit(f"cannot parse address from {args.symbol!r}")
    vram = int(m.group(1), 16)

    rom = open(args.base, "rb").read()
    want = target_words(rom, vram)
    print(f"target {args.symbol} @ 0x{vram:08X}: {len(want)} instructions\n")

    results = []
    for flags in FLAG_SETS:
        got, err = compile_words(args.gcc, args.objcopy, args.cfile, flags, args.extra)
        if got is None:
            print(f"  {flags:<48} -- {err}")
            continue
        n = min(len(want), len(got))
        exact = sum(1 for i in range(n) if want[i] == got[i])
        note = "" if len(got) == len(want) else f"  (len {len(got)} vs {len(want)})"
        print(f"  {flags:<48} {exact:3d}/{len(want)} words{note}")
        results.append((exact, len(got) == len(want), flags, got))

    if not results:
        print("\nno flag set compiled successfully")
        return 1
    results.sort(key=lambda r: (r[0], r[1]), reverse=True)
    exact, samelen, flags, got = results[0]
    print(f"\nbest: {flags}  -> {exact}/{len(want)} words"
          f"{' (exact length)' if samelen else ''}")

    if exact == len(want) and samelen:
        print("FULL MATCH")
        return 0

    if args.show_best:
        try:
            import rabbitizer
        except ImportError:
            return 1
        print("\n  addr      want      got")
        for i in range(max(len(want), len(got))):
            wv = want[i] if i < len(want) else None
            gv = got[i] if i < len(got) else None
            va = vram + i * 4
            mark = " " if wv == gv else "*"
            def dis(v):
                if v is None:
                    return "--"
                ins = rabbitizer.Instruction(v, va)
                return ins.disassemble(None, 0) if ins.isValid() else f".word 0x{v:08X}"
            print(f" {mark}{va:08X}  {'--------' if wv is None else format(wv,'08X')}"
                  f"  {'--------' if gv is None else format(gv,'08X')}   "
                  f"{dis(wv)}   |   {dis(gv)}")
    return 1


if __name__ == "__main__":
    sys.exit(main())
