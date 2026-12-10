#!/usr/bin/env python3
"""Behavioural regression harness: replays Glover's recorded demos (and a
few scripted runs) in a headless, deterministic emulator and compares the
framebuffer and the game's state, sample by sample, with references recorded
from the original ROM. notes/DEMOTEST.md has the design and the evidence.

    demotest.py ref    [--quick] [-j N] [scenario ...]   record references from baserom.z64
    demotest.py test   [--quick] [-j N] [scenario ...]   run build/glover.z64 against them
    demotest.py trace  SCENARIO [--rom R]                print the game's state as it changes
    demotest.py list                                      the scenarios

test exits 1 on any difference and reports, per failing scenario, the first
differing VI, what the game was doing, the classes and the symbols (by the
builds' own ELF symbols) whose bytes differ there.
"""

import argparse
import array
import ctypes
import gzip
import hashlib
import json
import os
import struct
import subprocess
import sys
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)

import layout as layout_mod  # noqa: E402
import retro  # noqa: E402
import scenarios as scen  # noqa: E402

REF_DIR = os.path.join(ROOT, "demotest_ref")
SCRATCH = os.environ.get("DEMOTEST_TMP", os.path.join(ROOT, "build", "demotest"))
CLASSES = ["game", "os", "heap", "stack", "gfx", "audio", "fb", "other"]
STATE = ("game", "os", "heap")
FORMAT = 1


def h(data):
    return hashlib.sha1(data).hexdigest()[:16]


# ------------------------------------------------------------------ the core

def find_core():
    p = os.environ.get("DEMOTEST_CORE")
    if p:
        return p
    try:
        out = subprocess.run(["nix-build", "<nixpkgs>", "-A", "libretro.mupen64plus", "--no-out-link"],
                             check=True, capture_output=True, text=True).stdout.strip().splitlines()[-1]
    except (OSError, subprocess.CalledProcessError) as e:
        sys.exit("demotest: no emulator core: set DEMOTEST_CORE to mupen64plus_next_libretro.so "
                 "or make nix-build <nixpkgs> -A libretro.mupen64plus work (%s)" % e)
    return os.path.join(out, "lib", "retroarch", "cores", "mupen64plus_next_libretro.so")


def file_sha1(path):
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


# ---------------------------------------------------------------- the runner

class Runner:
    """Runs one scenario on one ROM and samples it."""

    def __init__(self, core_path, rom, lay, workdir, threads=None):
        if threads:
            retro.OPTIONS["mupen64plus-angrylion-multithread"] = str(threads)
        self.core = retro.Core(core_path, rom, workdir)
        self.lay = lay
        self.every = 4
        self.samples = []
        self.error = None
        self._regions_key = None
        self.dump = None             # (lo, hi, directory): write full RAM + frame at each VI in [lo, hi]
        self.stop_at = None
        self.env = {
            "sym": lay.sym,
            "s8": lambda n, o=0: self._rd(n, o, ">b"), "u8": lambda n, o=0: self._rd(n, o, ">B"),
            "s16": lambda n, o=0: self._rd(n, o, ">h"), "u16": lambda n, o=0: self._rd(n, o, ">H"),
            "s32": lambda n, o=0: self._rd(n, o, ">i"), "u32": lambda n, o=0: self._rd(n, o, ">I"),
            "f32": lambda n, o=0: self._rd(n, o, ">f"),
            "mode": lambda: self._rd("gGameState", 0, ">b"),
            "level": lambda: self._rd("gGameState", 1, ">b"),
            "menu": lambda: self._rd("gMenuState", 0, ">i"),
            "demo": lambda: self._rd("gDemoMode", 0, ">i"),
            "frames": lambda: self._rd("gModeFrames", 0, ">i"),
        }

    def _rd(self, name, off, fmt):
        return struct.unpack(fmt, self.core.read(self.lay.sym(name) + off, struct.calcsize(fmt)))[0]

    def ev(self, expr):
        return eval(expr, {"__builtins__": {}}, self.env) if isinstance(expr, str) else expr

    def context(self):
        return [self.env[k]() for k in ("mode", "level", "menu", "demo", "frames")]

    def ram(self):
        """The whole RDRAM in console byte order, as a memoryview."""
        a = array.array("I", self.core.rdram_raw())
        a.byteswap()
        return memoryview(a).cast("B")

    def regions(self, mem):
        j = self.lay.sym("gJalloc") - layout_mod.RAM_BASE
        base, size = struct.unpack_from(">II", mem, j + 0x6400)
        key = (base, size)
        if key != self._regions_key:
            heap = (base, base + size) if layout_mod.RAM_BASE <= base < layout_mod.RAM_BASE + layout_mod.RAM_SIZE else None
            self._regions = self.lay.regions(heap)
            self._regions_key = key
        return self._regions

    def sample(self):
        mem = self.ram()
        hs = {c: hashlib.sha1() for c in CLASSES}
        for s, e, c in self.regions(mem):
            if c in hs:
                hs[c].update(mem[s - layout_mod.RAM_BASE:e - layout_mod.RAM_BASE])
        st = hashlib.sha1()
        for c in STATE:
            st.update(hs[c].digest())
        rec = {n: h(mem[s - layout_mod.RAM_BASE:e - layout_mod.RAM_BASE]) for n, s, e in self.lay.tracked}
        fr = self.core.frame()
        self.samples.append({
            "vi": self.core.vi, "ctx": self.context(),
            "fb": h(fr[2]) if fr else None,
            "state": st.hexdigest()[:16],
            "cls": {c: hs[c].hexdigest()[:16] for c in CLASSES},
            "rec": rec,
        })

    def step_vi(self):
        self.core.run()
        vi = self.core.vi
        if self.dump and self.dump[0] <= vi <= self.dump[1]:
            d = self.dump[2]
            with open(os.path.join(d, "ram_%d.bin" % vi), "wb") as f:
                f.write(self.ram())
            fr = self.core.frame()
            if fr:
                write_png(os.path.join(d, "frame_%d.png" % vi), *fr)
        if vi % self.every == 0:
            self.sample()
        if self.stop_at is not None and vi >= self.stop_at:
            raise StopIteration

    def run(self, steps):
        try:
            for i, step in enumerate(steps):
                self.do(i, step)
            self.sample()
        except StopIteration:
            pass
        except TimeoutError as e:
            self.error = str(e)
            self.sample()

    def do(self, i, step):
        op = step[0]
        if op == "sample":
            self.every = step[1]
        elif op == "wait":
            for _ in range(step[1]):
                self.step_vi()
        elif op == "until":
            start = self.core.vi
            while not self.ev(step[1]):
                if self.core.vi - start >= step[2]:
                    raise TimeoutError("step %d %r: not true after %d VIs (VI %d, ctx %s)"
                                       % (i, step[1], step[2], self.core.vi, self.context()))
                self.step_vi()
        elif op == "press":
            self.core.pad = buttons(step[1])
            for _ in range(step[2]):
                self.step_vi()
            self.core.pad = 0
        elif op == "poke":
            addr = self.ev(step[1])
            self.core.write(addr, struct.pack(step[2], self.ev(step[3])))
        elif op == "play":
            for pad, stick, n in read_inputs(os.path.join(HERE, "inputs", step[1])):
                self.core.pad, self.core.stick = pad, stick
                for _ in range(n):
                    self.step_vi()
            self.core.pad, self.core.stick = 0, (0, 0)
        else:
            raise ValueError("unknown step %r" % (step,))


def buttons(spec):
    if isinstance(spec, int):
        return spec
    v = 0
    for name in filter(None, spec.split("+")):
        v |= getattr(retro, "N64_" + name.strip().upper())
    return v


def read_inputs(path):
    """An input stream: one line per change, '<VIs> <buttons> [<stick x> <stick y>]';
    the state holds for that many VIs. Buttons are names joined with '+', '-' for
    none, or a hex OSContPad.button value; the stick is -80..80 (up positive)."""
    out = []
    for ln in open(path):
        ln = ln.split("#", 1)[0].split()
        if not ln:
            continue
        n = int(ln[0])
        b = 0 if ln[1] == "-" else int(ln[1], 16) if ln[1].lower().startswith("0x") else buttons(ln[1])
        stick = (int(ln[2]), int(ln[3])) if len(ln) >= 4 else (0, 0)
        out.append((b, stick, n))
    return out


def write_png(path, w, hgt, xrgb):
    rows = bytearray()
    for y in range(hgt):
        rows.append(0)
        row = xrgb[y * w * 4:(y + 1) * w * 4]
        px = bytearray(w * 3)
        px[0::3] = row[2::4]
        px[1::3] = row[1::4]
        px[2::3] = row[0::4]
        rows += px

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, hgt, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(rows), 6)) + chunk(b"IEND", b""))


# ------------------------------------------------------- worker (subprocess)

def worker(args):
    """One scenario on one ROM, in its own process (a libretro core is global)."""
    lay = layout_mod.Layout.from_json(json.load(open(args.layout))) if args.layout.endswith(".json") \
        else layout_mod.Layout(args.layout)
    os.makedirs(args.work, exist_ok=True)
    r = Runner(args.core, args.rom, lay, args.work, threads=args.threads)
    if args.dump:
        lo, hi = map(int, args.dump.split(":"))
        r.dump = (lo, hi, args.work)
        r.stop_at = hi
    t = time.time()
    r.run(scen.SCENARIOS[args.scenario])
    out = {"format": FORMAT, "scenario": args.scenario, "error": r.error, "vis": r.core.vi,
           "seconds": round(time.time() - t, 1), "samples": r.samples,
           "rom_sha1": hashlib.sha1(r.core.rom).hexdigest(), "core_sha1": file_sha1(args.core),
           "options": r.core.options, "missing": lay.missing}
    with gzip.open(args.out, "wt") as f:
        json.dump(out, f)


def spawn(core, rom, lay_path, scenario, out, work, threads, dump=None):
    cmd = [sys.executable, os.path.abspath(__file__), "_worker", "--core", core, "--rom", rom,
           "--layout", lay_path, "--scenario", scenario, "--out", out, "--work", work,
           "--threads", str(threads)]
    if dump:
        cmd += ["--dump", dump]
    return subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)


def run_many(jobs, parallel):
    """jobs: list of (key, spawn-args). Returns {key: (returncode, output)}."""
    pending = list(jobs)
    running = {}
    done = {}
    while pending or running:
        while pending and len(running) < parallel:
            key, kw = pending.pop(0)
            running[key] = spawn(**kw)
        for key, p in list(running.items()):
            if p.poll() is not None:
                done[key] = (p.returncode, p.stdout.read())
                del running[key]
        time.sleep(0.05)
    return done


def load(path):
    with gzip.open(path, "rt") as f:
        return json.load(f)


# ------------------------------------------------------------------ compare

def first_difference(ref, test):
    """(index, reason) of the first sample that differs, or None."""
    rs, ts = ref["samples"], test["samples"]
    for i in range(min(len(rs), len(ts))):
        a, b = rs[i], ts[i]
        if a["vi"] != b["vi"]:
            return i, "sampling diverged (VI %d against %d)" % (a["vi"], b["vi"])
        if a["state"] != b["state"] or a["cls"] != b["cls"] or a["fb"] != b["fb"] or a["rec"] != b["rec"]:
            return i, None
    if len(rs) != len(ts):
        return min(len(rs), len(ts)), "the runs end at different VIs (%d against %d samples)" % (len(rs), len(ts))
    if ref.get("error") != test.get("error"):
        return len(rs) - 1, "error: %s" % test.get("error")
    return None


def describe_sample(a, b):
    out = []
    if a["fb"] != b["fb"]:
        out.append("framebuffer")
    out += ["class " + c for c in CLASSES if a["cls"].get(c) != b["cls"].get(c)]
    out += [n for n in a["rec"] if a["rec"].get(n) != b["rec"].get(n)]
    return out


def jalloc_blocks(mem, lay):
    """Jalloc's block table: (addr, size, name) of the blocks in use."""
    j = lay.sym("gJalloc") - layout_mod.RAM_BASE
    out = []
    for k in range(0x500):
        o = j + k * 0x14
        addr, size = struct.unpack_from(">Ii", mem, o)
        used = mem[o + 0x13]
        if used and size > 0:
            name = bytes(mem[o + 8:o + 0x13]).split(b"\0")[0].decode("latin-1")
            out.append((addr, size, name))
    return sorted(out)


def symbol_diff(mem_a, mem_b, lay_a, lay_b, limit=25):
    """The differing bytes, grouped by symbol (or heap block), in address order.
    The two layouts must agree (a matching or same-size build); for builds whose
    layouts differ only the tracked records are compared, by name."""
    base = layout_mod.RAM_BASE
    same = lay_a.addr == lay_b.addr
    groups = []
    if same:
        regions = lay_a.regions(None)
        cls_at = []
        for s, e, c in regions:
            cls_at.append((s, e, c))
        blocks = jalloc_blocks(mem_a, lay_a)
        a = array.array("I", bytes(mem_a))
        b = array.array("I", bytes(mem_b))
        diffs = []
        for off in range(0, len(mem_a), 4096):
            if mem_a[off:off + 4096] != mem_b[off:off + 4096]:
                for w in range(off // 4, (off + 4096) // 4):
                    if a[w] != b[w]:
                        diffs.append(base + w * 4)
        cur = None
        for addr in diffs:
            name = None
            for ba, bs, bn in blocks:
                if ba <= addr < ba + bs:
                    name = "heap block '%s' @%08X" % (bn, ba)
                    off = addr - ba
                    break
            if name is None:
                full = lay_a.name_of(addr)
                name, _, offs = full.partition("+")
                off = int(offs, 16) if offs else 0
            cls = next((c for s, e, c in cls_at if s <= addr < e), "heap")
            if cur and cur["name"] == name:
                cur["bytes"] += 4
                cur["last"] = off
            else:
                cur = {"name": name, "cls": cls, "first": off, "last": off, "bytes": 4, "addr": addr,
                       "obj": lay_a.object_of(addr)}
                groups.append(cur)
    else:
        for n, s, e in lay_a.tracked:
            t = next(((s2, e2) for n2, s2, e2 in lay_b.tracked if n2 == n), None)
            if t and mem_a[s - base:e - base] != mem_b[t[0] - base:t[1] - base]:
                groups.append({"name": n, "cls": "tracked", "first": 0, "last": e - s, "bytes": e - s,
                               "addr": s, "obj": None})
    return groups


def report_symbols(groups, lay, limit=25):
    order = {n: i for i, (n, s, e) in enumerate(lay.tracked)}
    pri = {"game": 0, "heap": 1, "os": 2, "stack": 3, "gfx": 4, "audio": 5, "fb": 6, "other": 7}
    lines = []
    for g in groups[:limit]:
        span = "+0x%X" % g["first"] if g["first"] == g["last"] else "+0x%X..+0x%X" % (g["first"], g["last"] + 3)
        obj = " (%s)" % g["obj"] if g.get("obj") else ""
        lines.append("    %-6s %08X  %s%s  %d bytes%s" % (g["cls"], g["addr"], g["name"], span, g["bytes"], obj))
    if len(groups) > limit:
        lines.append("    ... %d more" % (len(groups) - limit))
    # the most telling one: the first game-state symbol, tracked records first
    key = sorted(groups, key=lambda g: (pri.get(g["cls"], 9), order.get(g["name"], 99), g["addr"]))
    return lines, (key[0] if key else None)


def localize(name, tag, ref, test, core, rom_ref, rom_test, lay_ref_path, lay_test_path, threads, lay_ref, lay_test):
    """Re-run both ROMs over the window before the first differing sample, dumping
    RAM at every VI, and find the exact first differing VI and its symbols."""
    i, why = first_difference(ref, test)
    hi = test["samples"][i]["vi"]
    lo = test["samples"][i - 1]["vi"] + 1 if i > 0 else max(1, hi - 8)
    wd = os.path.join(SCRATCH, "diff-" + tag, name)
    for sub in ("ref", "test"):
        d = os.path.join(wd, sub)
        os.makedirs(d, exist_ok=True)
        for f in os.listdir(d):
            os.remove(os.path.join(d, f))
    jobs = [("ref", dict(core=core, rom=rom_ref, lay_path=lay_ref_path, scenario=name,
                         out=os.path.join(wd, "ref.json.gz"), work=os.path.join(wd, "ref"), threads=threads,
                         dump="%d:%d" % (lo, hi))),
            ("test", dict(core=core, rom=rom_test, lay_path=lay_test_path, scenario=name,
                          out=os.path.join(wd, "test.json.gz"), work=os.path.join(wd, "test"), threads=threads,
                          dump="%d:%d" % (lo, hi)))]
    res = run_many(jobs, 2)
    for k, (rc, out) in res.items():
        if rc:
            return ["    (re-run of the %s ROM failed: %s)" % (k, out.strip()[-400:])]
    lines = []
    for vi in range(lo, hi + 1):
        pa = os.path.join(wd, "ref", "ram_%d.bin" % vi)
        pb = os.path.join(wd, "test", "ram_%d.bin" % vi)
        if not (os.path.exists(pa) and os.path.exists(pb)):
            continue
        ma, mb = memoryview(open(pa, "rb").read()), memoryview(open(pb, "rb").read())
        fa, fb = os.path.join(wd, "ref", "frame_%d.png" % vi), os.path.join(wd, "test", "frame_%d.png" % vi)
        frame_differs = os.path.exists(fa) and os.path.exists(fb) and open(fa, "rb").read() != open(fb, "rb").read()
        groups = symbol_diff(ma, mb, lay_ref, lay_test)
        if not groups and not frame_differs:
            continue
        lines.append("  first difference at VI %d%s" % (vi, " (the framebuffer differs too)" if frame_differs else ""))
        body, key = report_symbols(groups, lay_ref)
        if key:
            lines.insert(0, "  FIRST DIFFERING SYMBOL: %s (%s, %s)" % (
                key["name"] + ("+0x%X" % key["first"] if key["first"] else ""), key["cls"], key.get("obj") or "-"))
        lines += body
        lines.append("  frames and RAM dumps: %s/{ref,test}/" % os.path.relpath(wd, ROOT))
        # keep only the VI that matters
        for sub in ("ref", "test"):
            for f in os.listdir(os.path.join(wd, sub)):
                if not f.endswith("_%d.bin" % vi) and not f.endswith("_%d.png" % vi):
                    os.remove(os.path.join(wd, sub, f))
        return lines
    return ["  (no RAM difference found in VIs %d..%d; the sampled hashes differ: %s)"
            % (lo, hi, ", ".join(describe_sample(ref["samples"][i], test["samples"][i])))]


# --------------------------------------------------------------------- CLI

def pick(args):
    names = args.scenarios or (scen.QUICK if args.quick else list(scen.SCENARIOS))
    for n in names:
        if n not in scen.SCENARIOS:
            sys.exit("demotest: no scenario %r (demotest.py list)" % n)
    return names


def save_layout(lay, path):
    with open(path, "w") as f:
        json.dump(lay.to_json(), f)


def longest_first(names):
    try:
        vis = json.load(open(os.path.join(REF_DIR, "meta.json"))).get("vis", {})
    except (OSError, ValueError):
        vis = {}
    return sorted(names, key=lambda n: -vis.get(n, 0))


def cmd_ref(args):
    core = find_core()
    rom = args.rom or os.path.join(ROOT, "baserom.z64")
    elf = args.elf or os.path.join(ROOT, "build", "glover.elf")
    lay = layout_mod.Layout(elf, args.map)
    if file_sha1(rom) != file_sha1(args.built or os.path.join(ROOT, "build", "glover.z64")):
        print("demotest: warning: build/glover.z64 is not the reference ROM, so build/glover.elf may not "
              "describe it; references are best recorded from a matching build", file=sys.stderr)
    os.makedirs(REF_DIR, exist_ok=True)
    meta_path = os.path.join(REF_DIR, "meta.json")
    meta = {"core": core, "core_sha1": file_sha1(core), "rom_sha1": file_sha1(rom),
            "options": retro.OPTIONS, "threads": args.threads, "vis": {}}
    names = pick(args)
    if os.path.exists(meta_path):
        old = json.load(open(meta_path))
        if all(old.get(k) == meta[k] for k in ("core_sha1", "rom_sha1", "options", "threads")):
            meta["vis"] = old.get("vis", {})
        elif set(names) != set(scen.SCENARIOS):
            sys.exit("demotest: the core, ROM or options changed since the references were recorded; "
                     "re-record all of them (make demotest-ref with no scenario names)")
    lay_path = os.path.join(REF_DIR, "layout.json")
    save_layout(lay, lay_path)
    t = time.time()
    jobs = [(n, dict(core=core, rom=rom, lay_path=lay_path, scenario=n, out=os.path.join(REF_DIR, n + ".json.gz"),
                     work=os.path.join(SCRATCH, "work", "ref-" + n), threads=args.threads))
            for n in longest_first(names)]
    res = run_many(jobs, args.jobs)
    bad = 0
    for n in names:
        rc, out = res[n]
        if rc:
            print("%-10s FAILED TO RUN\n%s" % (n, out))
            bad += 1
            continue
        r = load(os.path.join(REF_DIR, n + ".json.gz"))
        print("%-10s %6d VIs %5d samples %6.1f s%s" % (n, r["vis"], len(r["samples"]), r["seconds"],
                                                     "  ERROR: " + r["error"] if r["error"] else ""))
        bad += bool(r["error"])
        meta["vis"][n] = r["vis"]
    meta["recorded"] = time.strftime("%Y-%m-%d %H:%M:%S")
    with open(meta_path, "w") as f:
        json.dump(meta, f, indent=1)
    print("references in %s (%.0f s)" % (os.path.relpath(REF_DIR, ROOT), time.time() - t))
    return 1 if bad else 0


def cmd_test(args):
    core = find_core()
    rom = args.rom or os.path.join(ROOT, "build", "glover.z64")
    elf = args.elf or os.path.join(ROOT, "build", "glover.elf")
    meta_path = os.path.join(REF_DIR, "meta.json")
    if not os.path.exists(meta_path):
        sys.exit("demotest: no references in %s: run make demotest-ref first" % os.path.relpath(REF_DIR, ROOT))
    meta = json.load(open(meta_path))
    if meta["core_sha1"] != file_sha1(core):
        print("demotest: warning: the emulator core differs from the one the references were recorded "
              "with (%s); re-record them with make demotest-ref" % meta["core"], file=sys.stderr)
    if meta.get("options") != retro.OPTIONS or meta.get("threads") != args.threads:
        sys.exit("demotest: the emulator options differ from the references'; re-record them (make demotest-ref)")
    lay = layout_mod.Layout(elf, args.map)
    os.makedirs(SCRATCH, exist_ok=True)
    tag = hashlib.sha1(os.path.abspath(rom).encode()).hexdigest()[:8]
    lay_path = os.path.join(SCRATCH, "layout-%s.json" % tag)
    save_layout(lay, lay_path)
    lay_ref_path = os.path.join(REF_DIR, "layout.json")
    lay_ref = layout_mod.Layout.from_json(json.load(open(lay_ref_path)))
    names = pick(args)
    for n in names:
        if not os.path.exists(os.path.join(REF_DIR, n + ".json.gz")):
            sys.exit("demotest: no reference for %s: run make demotest-ref" % n)
    t = time.time()
    outdir = os.path.join(SCRATCH, "runs-%s" % tag)
    os.makedirs(outdir, exist_ok=True)
    jobs = [(n, dict(core=core, rom=rom, lay_path=lay_path, scenario=n, out=os.path.join(outdir, n + ".json.gz"),
                     work=os.path.join(SCRATCH, "work", "test-%s-%s" % (tag, n)), threads=args.threads))
            for n in longest_first(names)]
    res = run_many(jobs, args.jobs)
    failed = []
    for n in names:
        rc, out = res[n]
        if rc:
            print("%-10s FAILED TO RUN\n%s" % (n, out))
            failed.append(n)
            continue
        ref = load(os.path.join(REF_DIR, n + ".json.gz"))
        test = load(os.path.join(outdir, n + ".json.gz"))
        d = first_difference(ref, test)
        if d is None:
            print("%-10s ok      %6d VIs %5d samples %6.1f s" % (n, test["vis"], len(test["samples"]), test["seconds"]))
            continue
        failed.append(n)
        i, why = d
        a, b = ref["samples"][min(i, len(ref["samples"]) - 1)], test["samples"][min(i, len(test["samples"]) - 1)]
        mode, level, menu, demo, frames = b["ctx"]
        print("%-10s DIFFERS at sample VI %d (game mode %d, level %d, menu state %d, demo mode %d, gModeFrames %d)"
              % (n, b["vi"], mode, level, menu, demo, frames))
        if why:
            print("  " + why)
        else:
            print("  sampled hashes that differ: " + ", ".join(describe_sample(a, b)))
            if not args.no_localize:
                for ln in localize(n, tag, ref, test, core, os.path.join(ROOT, "baserom.z64") if not args.ref_rom
                                   else args.ref_rom, rom, lay_ref_path, lay_path, args.threads, lay_ref, lay):
                    print(ln)
    print("%d of %d scenarios match the references (%.0f s)" % (len(names) - len(failed), len(names), time.time() - t))
    return 1 if failed else 0


def cmd_trace(args):
    core = find_core()
    rom = args.rom or os.path.join(ROOT, "build", "glover.z64")
    lay = layout_mod.Layout(args.elf or os.path.join(ROOT, "build", "glover.elf"))
    r = Runner(core, rom, lay, os.path.join(SCRATCH, "work", "trace"), threads=args.threads)
    prev = [None]
    orig = r.step_vi

    def step():
        orig()
        c = r.context()
        if c[:4] != prev[0]:
            print("VI %6d  mode %d level %d menu %d demo %d gModeFrames %d" % ((r.core.vi,) + tuple(c)), flush=True)
            prev[0] = c[:4]
        if args.png and r.core.vi % args.png == 0:
            fr = r.core.frame()
            if fr:
                write_png(os.path.join(SCRATCH, "work", "trace", "vi_%06d.png" % r.core.vi), *fr)
    r.step_vi = step
    r.run(scen.SCENARIOS[args.scenario])
    print("end at VI %d%s" % (r.core.vi, ("  ERROR: " + r.error) if r.error else ""))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("ref", "test"):
        p = sub.add_parser(name)
        p.add_argument("scenarios", nargs="*")
        p.add_argument("--quick", action="store_true", help="the quick subset: " + " ".join(scen.QUICK))
        p.add_argument("-j", "--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2),
                       help="scenarios run at once (default: half the CPUs)")
        p.add_argument("--threads", type=int, default=1, help="angrylion threads per run")
        p.add_argument("--rom")
        p.add_argument("--elf")
        p.add_argument("--map")
        p.add_argument("--built", help=argparse.SUPPRESS)
        p.add_argument("--ref-rom", help="the ROM the references came from (default baserom.z64)")
        p.add_argument("--no-localize", action="store_true", help="do not re-run to find the first VI and symbol")
    p = sub.add_parser("trace")
    p.add_argument("scenario")
    p.add_argument("--rom")
    p.add_argument("--elf")
    p.add_argument("--threads", type=int, default=1)
    p.add_argument("--png", type=int, default=0, help="write the frame every N VIs")
    sub.add_parser("list")
    p = sub.add_parser("_worker")
    for a in ("core", "rom", "layout", "scenario", "out", "work", "dump"):
        p.add_argument("--" + a)
    p.add_argument("--threads", type=int)
    args = ap.parse_args()
    if args.cmd == "_worker":
        worker(args)
        return 0
    if args.cmd == "list":
        for n in scen.SCENARIOS:
            print(n + ("  (quick)" if n in scen.QUICK else ""))
        return 0
    return {"ref": cmd_ref, "test": cmd_test, "trace": cmd_trace}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
