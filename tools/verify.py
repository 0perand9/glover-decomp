#!/usr/bin/env python3
"""
Verify that a built ROM is byte-for-byte identical to the base ROM.

Exit codes:
  0 - identical (match)
  1 - mismatch (differences reported)
  2 - usage/IO error

On mismatch this reports every differing byte range and attributes each range
to the object/section that produced it, using the linker .map file when
available, so you know exactly which file broke the match.
"""
import argparse
import hashlib
import re
import sys
from bisect import bisect_right

EXPECTED_SHA1 = "270be17b3c8da9b88a7b99c2a545b0bce16837f4"


def sha1(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def diff_ranges(a, b, max_gap=16):
    """Yield (start, end) half-open ranges where a and b differ.

    Adjacent differing bytes separated by fewer than max_gap matching bytes are
    coalesced into one range so the report stays readable.
    """
    n = max(len(a), len(b))
    ranges = []
    start = None
    gap = 0
    for i in range(n):
        av = a[i] if i < len(a) else None
        bv = b[i] if i < len(b) else None
        if av != bv:
            if start is None:
                start = i
            gap = 0
        elif start is not None:
            gap += 1
            if gap >= max_gap:
                ranges.append((start, i - gap + 1))
                start = None
                gap = 0
    if start is not None:
        ranges.append((start, n - gap if gap else n))
    return ranges


class MapFile:
    """Parses a GNU ld .map to attribute ROM offsets to input objects."""

    def __init__(self, path, rom_base_vram=None):
        self.entries = []  # (vram_start, size, object, section)
        self.starts = []
        try:
            with open(path, "r", errors="replace") as f:
                text = f.read()
        except OSError:
            return
        # Lines look like:  .text          0x80100000     0x1234 build/asm/main.o
        pat = re.compile(
            r"^\s*(\.[\w.\-$]+)\s*\n?\s*0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(\S+)",
            re.M,
        )
        for m in pat.finditer(text):
            sec, addr, size, obj = m.groups()
            self.entries.append((int(addr, 16), int(size, 16), obj, sec))
        self.entries.sort()
        self.starts = [e[0] for e in self.entries]

    def lookup(self, vram):
        if not self.entries:
            return None
        i = bisect_right(self.starts, vram) - 1
        if i < 0:
            return None
        start, size, obj, sec = self.entries[i]
        if start <= vram < start + size:
            return obj, sec, vram - start
        return None


class SegmentMap:
    """ROM-offset -> segment-name, parsed from the splat yaml (no yaml dep)."""

    def __init__(self, path):
        self.segs = []  # (start, name, vram_or_None)
        try:
            with open(path) as f:
                lines = f.readlines()
        except OSError:
            return
        name = None
        start = None
        vram = None
        in_segments = False
        for ln in lines:
            if re.match(r"^segments:", ln):
                in_segments = True
                continue
            if not in_segments:
                continue
            m = re.match(r"\s*-\s*name:\s*(\S+)", ln)
            if m:
                if start is not None:
                    self.segs.append((start, name, vram))
                name, start, vram = m.group(1), None, None
                continue
            m = re.match(r"\s*start:\s*(0x[0-9a-fA-F]+|\d+)", ln)
            if m:
                start = int(m.group(1), 0)
                continue
            m = re.match(r"\s*vram:\s*(0x[0-9a-fA-F]+|\d+)", ln)
            if m:
                vram = int(m.group(1), 0)
                continue
            # The end of the segment list, at the segments' own indent. A
            # one-element "- [0x...]" further in is a subsegment end marker
            # (in front of a linker-fill gap, notes/LINKER_FILL.md).
            m = re.match(r"^ {0,2}-\s*\[(0x[0-9a-fA-F]+)\]", ln)
            if m and start is not None:
                self.segs.append((start, name, vram))
                self.segs.append((int(m.group(1), 0), "<end>", None))
                start = None
        if start is not None:
            self.segs.append((start, name, vram))
        self.segs.sort()

    def lookup(self, off):
        prev = None
        for start, name, vram in self.segs:
            if start > off:
                break
            prev = (start, name, vram)
        return prev


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("built", nargs="?", default="build/glover.z64",
                    help="the ROM produced by the build (default: build/glover.z64)")
    ap.add_argument("--base", default="baserom.z64", help="reference ROM")
    ap.add_argument("--map", default="build/glover.map", help="linker map file")
    ap.add_argument("--yaml", default="glover.yaml", help="splat config")
    ap.add_argument("--max-report", type=int, default=40,
                    help="max differing ranges to print")
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    try:
        with open(args.built, "rb") as f:
            built = f.read()
    except OSError as e:
        print(f"error: cannot read built ROM: {e}", file=sys.stderr)
        return 2
    try:
        with open(args.base, "rb") as f:
            base = f.read()
    except OSError as e:
        print(f"error: cannot read base ROM: {e}", file=sys.stderr)
        return 2

    got = hashlib.sha1(built).hexdigest()
    want = hashlib.sha1(base).hexdigest()

    if built == base:
        if not args.quiet:
            print("\033[32mOK\033[0m  build matches baserom byte-for-byte")
            print(f"    sha1 {got}")
            print(f"    size {len(built)} bytes")
            if want != EXPECTED_SHA1:
                print(f"    \033[33mnote\033[0m baserom sha1 differs from the known-good "
                      f"USA rev0 hash ({EXPECTED_SHA1}); your dump may be a different revision")
        return 0

    print("\033[31mMISMATCH\033[0m  build does not match baserom")
    print(f"    built sha1 {got}  ({len(built)} bytes)")
    print(f"    base  sha1 {want}  ({len(base)} bytes)")
    if len(built) != len(base):
        print(f"    \033[33msize differs by {len(built) - len(base):+d} bytes\033[0m")

    ranges = diff_ranges(base, built)
    total_bad = sum(e - s for s, e in ranges)
    print(f"\n    {len(ranges)} differing range(s), {total_bad} bytes total "
          f"({100.0 * total_bad / max(len(base), 1):.4f}% of ROM)\n")

    mapf = MapFile(args.map)
    segs = SegmentMap(args.yaml)

    for i, (s, e) in enumerate(ranges[: args.max_report]):
        seg = segs.lookup(s)
        loc = ""
        if seg:
            seg_start, seg_name, seg_vram = seg
            loc = f"seg {seg_name}+0x{s - seg_start:X}"
            if seg_vram is not None:
                vram = seg_vram + (s - seg_start)
                loc += f" vram 0x{vram:08X}"
                hit = mapf.lookup(vram)
                if hit:
                    obj, sec, delta = hit
                    loc += f"  <- {obj}({sec})+0x{delta:X}"
        print(f"    [{i:3d}] rom 0x{s:06X}-0x{e:06X} ({e - s:5d} B)  {loc}")
        # show first 16 differing bytes side by side
        w = min(16, e - s)
        print(f"          base  {base[s:s + w].hex(' ')}")
        print(f"          built {built[s:s + w].hex(' ')}")

    if len(ranges) > args.max_report:
        print(f"    ... and {len(ranges) - args.max_report} more "
              f"(raise --max-report to see them)")

    # summarise which objects are implicated
    culprits = {}
    for s, e in ranges:
        seg = segs.lookup(s)
        if not seg or seg[2] is None:
            key = f"seg {seg[1] if seg else '?'}"
        else:
            hit = mapf.lookup(seg[2] + (s - seg[0]))
            key = hit[0] if hit else f"seg {seg[1]}"
        culprits[key] = culprits.get(key, 0) + (e - s)
    if culprits:
        print("\n    bytes wrong per object:")
        for k, v in sorted(culprits.items(), key=lambda kv: -kv[1]):
            print(f"      {v:8d}  {k}")

    return 1


if __name__ == "__main__":
    sys.exit(main())
