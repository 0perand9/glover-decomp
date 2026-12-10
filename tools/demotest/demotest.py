#!/usr/bin/env python3
"""Behavioural regression harness: replays Glover's recorded demos (and a
few scripted runs) in a headless, deterministic emulator and compares the
screen and the game's state, sample by sample, with references recorded from
the original ROM. notes/DEMOTEST.md has the design and the evidence.

    demotest.py ref     [--quick] [-j N] [scenario ...]   record references from baserom.z64
    demotest.py test    [--quick] [-j N] [scenario ...]   run build/glover.z64 against them
    demotest.py control [--quick]                         the timing-only control ROM must pass
    demotest.py trace   SCENARIO [--rom R] [--png N]      print the game's state as it changes
    demotest.py list                                       the scenarios

`test` exits 1 when a behaviour class (the game's .data/.bss, the heap, the
screen) differs anywhere, and reports for each failing scenario the first
differing VI (exact: both ROMs are re-run in lockstep to find it), what the
game was doing, and the symbols (by each build's own ELF) whose bytes
differ there. Differences in the volatile classes alone are reported, not
failed.
"""

import argparse
import array
import gzip
import hashlib
import json
import mmap
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)

import layout as L  # noqa: E402
import retro  # noqa: E402
import scenarios as scen  # noqa: E402

REF_DIR = os.path.join(ROOT, "demotest_ref")
SCRATCH = os.environ.get("DEMOTEST_TMP", os.path.join(ROOT, "build", "demotest"))
FORMAT = 2
# The scenarios the timing scan (ref) runs the control ROM through.
SCAN = ["boot", "demo-10", "practice", "rec-15"]


def h(data):
    return hashlib.sha1(data).hexdigest()[:16]


def find_core():
    p = os.environ.get("DEMOTEST_CORE")
    if p:
        return p
    try:
        out = subprocess.run(["nix-build", "<nixpkgs>", "-A", "libretro.mupen64plus", "--no-out-link"],
                             check=True, capture_output=True, text=True).stdout.strip().splitlines()[-1]
    except (OSError, subprocess.CalledProcessError) as e:
        sys.exit("demotest: no emulator core: set DEMOTEST_CORE to mupen64plus_next_libretro.so "
                 "or make `nix-build '<nixpkgs>' -A libretro.mupen64plus` work (%s)" % e)
    return os.path.join(out, "lib", "retroarch", "cores", "mupen64plus_next_libretro.so")


def file_sha1(path):
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


def heap_of(mem, lay):
    j = lay.sym("gJalloc") - L.RAM_BASE
    base, size = struct.unpack_from(">II", mem, j + 0x6400)
    if L.RAM_BASE <= base < L.RAM_BASE + L.RAM_SIZE and 0 < size <= L.RAM_SIZE:
        return base, base + size
    return None


def threads_of(mem, lay):
    """The OSThread records on libultra's active queue (linked by tlnext, +0x0C)."""
    out = []
    if "__osActiveQueue" not in lay.addr:
        return out
    tail = lay.addr.get("__osThreadTail")      # the sentinel that ends the queue
    t, = struct.unpack_from(">I", mem, lay.addr["__osActiveQueue"] - L.RAM_BASE)
    while (L.RAM_BASE <= t < L.RAM_BASE + L.RAM_SIZE - L.OSTHREAD_SIZE and t != tail and t not in out
           and len(out) < 64):
        out.append(t)
        t, = struct.unpack_from(">I", mem, t - L.RAM_BASE + 0x0C)
    return sorted(out)


def regions_of(mem, lay):
    return lay.regions(heap_of(mem, lay), threads_of(mem, lay))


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
        self.sync = None             # lockstep: (shared map, every, from VI, pipe in, pipe out)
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

    def settled(self):
        """Whether the game thread is waiting for its next frame message: its
        OSThread (gMainThread) blocked (state 8, OS_STATE_WAITING) on gGameMesgQ.
        Only then is the game state a whole frame's; while the thread is busy
        (a level loading, a slow frame) what RAM holds depends on how far it
        has got when the VI fires, which is timing, not behaviour."""
        lay = self.lay
        if not lay.has("gMainThread") or not lay.has("gGameMesgQ"):
            return True
        t = lay.sym("gMainThread")
        queue, = struct.unpack(">I", self.core.read(t + 0x08, 4))
        state, = struct.unpack(">H", self.core.read(t + 0x10, 2))
        return state == 8 and queue == lay.sym("gGameMesgQ")

    def screen(self):
        fr = self.core.frame()
        return h(fr[2]) if fr else None

    def sample(self):
        mem = self.ram()
        regions = regions_of(mem, self.lay)
        hs = {c: hashlib.sha1() for c in L.CLASSES}
        for s, e, c in regions:
            if c in hs:
                hs[c].update(mem[s - L.RAM_BASE:e - L.RAM_BASE])
        beh = hashlib.sha1()
        for c in L.BEHAVIOUR:
            beh.update(hs[c].digest())
        self.samples.append({
            "vi": self.core.vi, "ctx": self.context(), "screen": self.screen(), "settled": self.settled(),
            "beh": beh.hexdigest()[:16],
            "cls": {c: hs[c].hexdigest()[:16] for c in L.CLASSES},
            "rec": {n: h(mem[s - L.RAM_BASE:e - L.RAM_BASE]) for n, s, e in self.lay.tracked},
        })

    def step_vi(self):
        self.core.run()
        vi = self.core.vi
        if vi % self.every == 0:
            self.sample()
        if self.sync:
            shm, every, start, fin, fout = self.sync
            if vi >= start and vi % every == 0:
                shm.seek(0)
                shm.write(self.ram())
                fout.write("vi %d %s %d %s\n" % (vi, self.screen(), self.settled(), json.dumps(self.context())))
                fout.flush()
                while True:
                    line = fin.readline()
                    cmd = line.split(None, 1)
                    if not line or (cmd and cmd[0] == "q"):
                        raise StopIteration
                    if cmd[0] == "png":
                        fr = self.core.frame()
                        if fr:
                            write_png(cmd[1].strip(), *fr)
                        continue
                    break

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
            self.core.write(self.ev(step[1]), struct.pack(step[2], self.ev(step[3])))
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
        b = 0 if ln[1] == "-" else int(ln[1], 16) if ln[1].lower().startswith("0x") else buttons(ln[1])
        stick = (int(ln[2]), int(ln[3])) if len(ln) >= 4 else (0, 0)
        out.append((b, stick, int(ln[0])))
    return out


def write_png(path, w, hgt, xrgb):
    rows = bytearray()
    for y in range(hgt):
        row = xrgb[y * w * 4:(y + 1) * w * 4]
        px = bytearray(w * 3)
        px[0::3] = row[2::4]
        px[1::3] = row[1::4]
        px[2::3] = row[0::4]
        rows += b"\0" + px

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, hgt, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(rows), 6)) + chunk(b"IEND", b""))


# ------------------------------------------------------- worker (subprocess)

def load_layout(path):
    return L.Layout.from_json(json.load(open(path)))


def worker(args):
    """One scenario on one ROM, in its own process (a libretro core is global)."""
    lay = load_layout(args.layout)
    os.makedirs(args.work, exist_ok=True)
    r = Runner(args.core, args.rom, lay, args.work, threads=args.threads)
    if args.sync:
        path, every, start, rfd, wfd = args.sync.split(":")
        f = open(path, "r+b")
        shm = mmap.mmap(f.fileno(), L.RAM_SIZE)
        r.sync = (shm, int(every), int(start), os.fdopen(int(rfd), "r"), os.fdopen(int(wfd), "w"))
    t = time.time()
    r.run(scen.SCENARIOS[args.scenario])
    if args.sync:
        try:
            r.sync[4].write("end %d\n" % r.core.vi)
            r.sync[4].flush()
        except BrokenPipeError:
            pass
        return
    out = {"format": FORMAT, "scenario": args.scenario, "error": r.error, "vis": r.core.vi,
           "seconds": round(time.time() - t, 1), "samples": r.samples,
           "rom_sha1": hashlib.sha1(r.core.rom).hexdigest(), "missing": lay.missing}
    with gzip.open(args.out, "wt") as f:
        json.dump(out, f)


def worker_cmd(core, rom, lay_path, scenario, work, threads, out=None, sync=None):
    cmd = [sys.executable, os.path.abspath(__file__), "_worker", "--core", core, "--rom", rom,
           "--layout", lay_path, "--scenario", scenario, "--work", work, "--threads", str(threads)]
    if out:
        cmd += ["--out", out]
    if sync:
        cmd += ["--sync", sync]
    return cmd


def run_many(jobs, parallel):
    """jobs: [(key, worker_cmd kwargs)]; returns {key: (returncode, output)}."""
    pending = list(jobs)
    running = {}
    done = {}
    while pending or running:
        while pending and len(running) < parallel:
            key, kw = pending.pop(0)
            running[key] = subprocess.Popen(worker_cmd(**kw), stdout=subprocess.PIPE,
                                            stderr=subprocess.STDOUT, text=True)
        for key, p in list(running.items()):
            if p.poll() is not None:
                done[key] = (p.returncode, p.stdout.read())
                del running[key]
        time.sleep(0.05)
    return done


def load(path):
    """A run's samples, their record keys by the newest names (notes/names), so
    that references recorded before a rename compare with a run after it."""
    with gzip.open(path, "rt") as f:
        r = json.load(f)
    ren = L.renames()
    for s in r.get("samples", ()):
        if any(n in ren for n in s.get("rec", ())):
            s["rec"] = {ren.get(n, n): h for n, h in s["rec"].items()}
    return r


class Lockstep:
    """Two ROMs through one scenario, stopping together every `every` VIs from
    VI `start` on, each side's whole RDRAM in a shared buffer."""

    def __init__(self, core, threads, a, b, scenario, every=1, start=0):
        self.dir = tempfile.mkdtemp(prefix="demotest-", dir="/dev/shm" if os.path.isdir("/dev/shm") else None)
        self.sides = []
        for k, (rom, lay_path) in enumerate((a, b)):
            path = os.path.join(self.dir, "ram%d" % k)
            with open(path, "wb") as f:
                f.truncate(L.RAM_SIZE)
            to_r, to_w = os.pipe()
            from_r, from_w = os.pipe()
            cmd = worker_cmd(core, rom, lay_path, scenario, os.path.join(self.dir, "work%d" % k), threads,
                             sync="%s:%d:%d:%d:%d" % (path, every, start, to_r, from_w))
            log = open(os.path.join(self.dir, "log%d" % k), "w")
            p = subprocess.Popen(cmd, pass_fds=(to_r, from_w), stdout=log, stderr=subprocess.STDOUT)
            os.close(to_r)
            os.close(from_w)
            f = open(path, "r+b")
            self.sides.append({"p": p, "cmd": os.fdopen(to_w, "w"), "msg": os.fdopen(from_r, "r"),
                               "mem": mmap.mmap(f.fileno(), L.RAM_SIZE), "file": f})

    def __iter__(self):
        """Yields (vi, (screen, ctx, settled) of a, the same of b) with both
        buffers filled; stops when either side ends."""
        while True:
            msgs = [s["msg"].readline().split(None, 4) for s in self.sides]
            if any(not m or m[0] != "vi" for m in msgs):
                for k, m in enumerate(msgs):
                    if not m:
                        log = open(os.path.join(self.dir, "log%d" % k)).read()
                        if "Traceback" in log:
                            raise RuntimeError("lockstep worker failed:\n" + log[-2000:])
                return
            if msgs[0][1] != msgs[1][1]:
                raise RuntimeError("lockstep lost step: %s / %s" % (msgs[0][1], msgs[1][1]))
            yield int(msgs[0][1]), *((m[2], json.loads(m[4]), m[3] == "1") for m in msgs)

    def tell(self, line):
        for s in self.sides:
            s["cmd"].write(line + "\n")
            s["cmd"].flush()

    def png(self, paths):
        for s, p in zip(self.sides, paths):
            s["cmd"].write("png %s\n" % p)
            s["cmd"].flush()

    def mems(self):
        return [memoryview(s["mem"]) for s in self.sides]

    def close(self):
        for s in self.sides:
            try:
                s["cmd"].write("q\n")
                s["cmd"].flush()
            except (BrokenPipeError, ValueError):
                pass
            try:
                s["cmd"].close()
            except (BrokenPipeError, ValueError):
                pass
        for s in self.sides:
            try:
                s["p"].wait(timeout=20)
            except subprocess.TimeoutExpired:
                s["p"].kill()
            try:
                s["mem"].close()
            except BufferError:      # a view is still held; the map goes with it
                pass
            s["file"].close()
        shutil.rmtree(self.dir, ignore_errors=True)


def differing_words(a, b):
    """Addresses of the 32-bit words that differ between two RDRAM images."""
    if a == b:
        return []
    out = []
    wa = wb = None
    for off in range(0, len(a), 0x4000):
        if a[off:off + 0x4000] != b[off:off + 0x4000]:
            if wa is None:
                wa, wb = a.cast("I"), b.cast("I")
            for w in range(off // 4, (off + 0x4000) // 4):
                if wa[w] != wb[w]:
                    out.append(L.RAM_BASE + w * 4)
    return out


def class_lookup(regions):
    starts = [s for s, e, c in regions]
    import bisect

    def cls(addr):
        i = bisect.bisect_right(starts, addr) - 1
        return regions[i][2] if i >= 0 else "other"
    return cls


# ------------------------------------------------------- the control ROM

def make_control(rom, lay_map, out):
    """The original ROM with one byte of unreferenced linker debris in the first
    megabyte flipped, the header CRCs fixed: the same game, booting a few CPU
    cycles later (the IPL3 checksum loop's time depends on the bytes)."""
    debris = [(s, z) for s, z, k, o in L.read_map(lay_map) if k == "debris" and s < 0x80100000 + 0xFF000]
    if not debris:
        sys.exit("demotest: no linker debris in the first megabyte to make the control ROM from")
    s, z = debris[0]
    b = bytearray(open(rom, "rb").read())
    off = s - 0x80100000 + 0x1000
    b[off] ^= 0xFF
    with open(out, "wb") as f:
        f.write(b)
    sys.path.insert(0, os.path.join(ROOT, "tools", "gloverassets"))
    subprocess.run([sys.executable, "-m", "gloverassets", "checksum", out], check=True,
                   env=dict(os.environ, PYTHONPATH=os.path.join(ROOT, "tools", "gloverassets")),
                   stdout=subprocess.DEVNULL)
    return "ROM offset 0x%X (linker debris at 0x%08X)" % (off, s)


def scan_timing(core, threads, rom, control, lay, lay_path, names, parallel):
    """The game (.data/.bss) symbols whose bytes differ between the original and
    the control ROM at any even VI of the given scenarios: they hold clock
    readings; and the heap words that differ (a load in flight). Returns
    ({name: (scenario, first VI)}, {heap word: (scenario, VI)}, [notes])."""
    found = {}
    words = {}
    notes = []
    import concurrent.futures as cf

    def one(name):
        ls = Lockstep(core, threads, (rom, lay_path), (control, lay_path), name, every=2)
        local, extra, heap = {}, set(), {}
        try:
            for vi, sa, sb in ls:
                if not (sa[2] and sb[2]):
                    ls.tell("c")
                    continue
                ma, mb = ls.mems()
                words = differing_words(ma, mb)
                if words:
                    cls = class_lookup(regions_of(ma, lay))
                    for w in words:
                        c = cls(w)
                        if c == "game":
                            x = lay.data_symbol_at(w)
                            if x and x[0] not in local:
                                local[x[0]] = vi
                        elif c == "heap":
                            heap.setdefault(w, vi)
                if sa[0] != sb[0]:
                    extra.add("the screen differs at VI %d" % vi)
                ls.tell("c")
        finally:
            ls.close()
        return name, local, heap, sorted(extra)[:10]

    with cf.ThreadPoolExecutor(max_workers=max(1, parallel // 2)) as ex:
        for name, local, heap, extra in ex.map(one, names):
            for k, v in local.items():
                found.setdefault(k, (name, v))
            for k, v in heap.items():
                words.setdefault(k, (name, v))
            notes += ["%s: %s" % (name, e) for e in extra]
    return found, words, notes


# ------------------------------------------------------------------ compare

def first_difference(ref, test):
    """(index, reason) of the first sample whose behaviour differs, or None;
    and the index of the first sample where only volatile classes differ."""
    rs, ts = ref["samples"], test["samples"]
    vol = None
    for i in range(min(len(rs), len(ts))):
        a, b = rs[i], ts[i]
        if a["vi"] != b["vi"]:
            return (i, "sampling diverged (VI %d against %d)" % (a["vi"], b["vi"])), vol
        settled = a["settled"] and b["settled"]
        if a["screen"] != b["screen"] or (settled and (a["beh"] != b["beh"] or a["rec"] != b["rec"])):
            return (i, None), vol
        if vol is None and a["cls"] != b["cls"]:
            vol = i
    if len(rs) != len(ts):
        return (min(len(rs), len(ts)) - 1, "the runs end at different VIs (%d against %d)"
                % (ref["vis"], test["vis"])), vol
    if ref.get("error") != test.get("error"):
        return (len(rs) - 1, "error: %s" % test.get("error")), vol
    return None, vol


def describe_sample(a, b):
    out = []
    if a["screen"] != b["screen"]:
        out.append("screen")
    out += ["class " + c for c in L.CLASSES if a["cls"].get(c) != b["cls"].get(c)]
    out += [n for n in a["rec"] if a["rec"].get(n) != b["rec"].get(n)]
    return out


def jalloc_blocks(mem, lay):
    """Jalloc's block table: (addr, size, name) of the blocks in use."""
    j = lay.sym("gJalloc") - L.RAM_BASE
    out = []
    for k in range(0x500):
        o = j + k * 0x14
        addr, size = struct.unpack_from(">Ii", mem, o)
        if mem[o + 0x13] and size > 0:
            out.append((addr, size, bytes(mem[o + 8:o + 0x13]).split(b"\0")[0].decode("latin-1")))
    return sorted(out)


def group_words(words, mem, lay):
    """Differing words grouped by symbol (or heap block), with their class."""
    cls = class_lookup(regions_of(mem, lay))
    blocks = jalloc_blocks(mem, lay)
    groups = []
    cur = None
    for addr in words:
        c = cls(addr)
        name = None
        if c == "heap":
            for ba, bs, bn in blocks:
                if ba <= addr < ba + bs:
                    name, off = "heap block '%s' @%08X" % (bn, ba), addr - ba
                    break
            if name is None:
                name, off = "heap (free) @%08X" % (addr & ~0xFFF), addr & 0xFFF
        elif c in ("game", "os", "timing", "stack", "gfx", "audio", "fb"):
            name, off = lay.name_of(addr)
        else:
            name, off = "0x%08X" % (addr & ~0xFFF), addr & 0xFFF
        if cur and cur["name"] == name and cur["cls"] == c:
            cur["bytes"] += 4
            cur["last"] = off
        else:
            cur = {"name": name, "cls": c, "first": off, "last": off, "bytes": 4, "addr": addr,
                   "obj": lay.object_of(addr)}
            groups.append(cur)
    return groups


def format_group(g):
    span = "+0x%X" % g["first"] if g["first"] == g["last"] else "+0x%X..+0x%X" % (g["first"], g["last"] + 3)
    obj = "  (%s)" % g["obj"].replace("build/", "", 1) if g.get("obj") else ""
    return "    %-6s %08X  %s%s  %d bytes%s" % (g["cls"], g["addr"], g["name"], span, g["bytes"], obj)


def localize(name, tag, ref, test, i, core, threads, rom_ref, rom_test, lay_ref_path, lay_test_path,
             lay_ref, lay_test, limit=20):
    """Re-run both ROMs in lockstep over the samples before the first differing
    one, find the first VI whose behaviour differs and list its symbols."""
    lo = test["samples"][i - 1]["vi"] + 1 if i > 0 else 1
    wd = os.path.join(SCRATCH, "diff-" + tag, name)
    os.makedirs(wd, exist_ok=True)
    same = ({lay_ref.canon(k): v for k, v in lay_ref.addr.items()}
            == {lay_test.canon(k): v for k, v in lay_test.addr.items()})    # renames aside
    ls = Lockstep(core, threads, (rom_ref, lay_ref_path), (rom_test, lay_test_path), name, every=1, start=lo)
    lines = []
    try:
        for vi, sa, sb in ls:
            ma, mb = ls.mems()
            beh = []
            vol = []
            if same:
                words = differing_words(ma, mb)
                if words:
                    for g in group_words(words, ma, lay_test):    # the same addresses; the build's own names
                        (beh if g["cls"] in L.BEHAVIOUR else vol).append(g)
            else:
                for n, s, e in lay_ref.tracked:
                    t = next(((s2, e2) for n2, s2, e2 in lay_test.tracked if n2 == n), None)
                    if t and ma[s - L.RAM_BASE:e - L.RAM_BASE] != mb[t[0] - L.RAM_BASE:t[1] - L.RAM_BASE]:
                        beh.append({"name": n, "cls": "game", "first": 0, "last": e - s - 4, "bytes": e - s,
                                    "addr": s, "obj": None})
            screen = sa[0] != sb[0]
            if not (sa[2] and sb[2]):
                beh = []
            if not beh and not screen:
                ls.tell("c")
                continue
            ls.png([os.path.join(wd, "ref_%d.png" % vi), os.path.join(wd, "test_%d.png" % vi)])
            mode, level, menu, demo, frames = sb[1]
            lines.append("  first difference at VI %d (game mode %d, level %d, gModeFrames %d)%s"
                         % (vi, mode, level, frames, ", the screen differs" if screen else ""))
            if beh:
                order = {n: k for k, (n, s, e) in enumerate(lay_ref.tracked)}
                first = beh[0]
                lines.append("  FIRST DIFFERING SYMBOL: %s+0x%X (%s)%s" % (
                    first["name"], first["first"], first["cls"],
                    "  in " + first["obj"].replace("build/", "", 1) if first.get("obj") else ""))
                lines.append("  behaviour (game state, heap) that differs:")
                lines += [format_group(g) for g in beh[:limit]]
                if len(beh) > limit:
                    lines.append("    ... and %d more" % (len(beh) - limit))
                base = lambda g: g["name"].split("[")[0]
                tracked = [g["name"] for g in sorted(beh, key=lambda g: order.get(base(g), 99))
                           if base(g) in order]
                if tracked:
                    lines.append("  tracked records among them: " + ", ".join(dict.fromkeys(tracked)))
            vol = [g for g in vol if g["cls"] != "static"]
            if vol:
                names = list(dict.fromkeys("%s (%s)" % (g["name"].split("[")[0], g["cls"]) for g in vol))
                lines.append("  volatile regions differing too (not a failure): " + ", ".join(names[:8])
                             + (" ..." if len(names) > 8 else ""))
            lines.append("  screens: %s/{ref,test}_%d.png" % (os.path.relpath(wd, ROOT), vi))
            time.sleep(0.5)
            return lines
    finally:
        ls.close()
    return ["  (re-run in lockstep from VI %d found no behaviour difference; the sampled hashes differ: %s)"
            % (lo, ", ".join(describe_sample(ref["samples"][i], test["samples"][i])))]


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


def default_paths(args, rom_default):
    rom = args.rom or os.path.join(ROOT, rom_default)
    elf = args.elf or os.path.join(ROOT, "build", "glover.elf")
    mp = args.map or os.path.splitext(elf)[0] + ".map"
    return rom, elf, mp


def cmd_ref(args):
    core = find_core()
    rom, elf, mp = default_paths(args, "baserom.z64")
    built = os.path.join(ROOT, "build", "glover.z64")
    if not os.path.exists(built) or file_sha1(rom) != file_sha1(built):
        sys.exit("demotest: build/glover.z64 is not the reference ROM, so build/glover.elf does not "
                 "describe it; record references from a matching build (make verify first)")
    lay = L.Layout(elf, mp)
    os.makedirs(REF_DIR, exist_ok=True)
    os.makedirs(SCRATCH, exist_ok=True)
    meta_path = os.path.join(REF_DIR, "meta.json")
    vol_path = os.path.join(REF_DIR, "volatile.json")
    meta = {"core": core, "core_sha1": file_sha1(core), "rom_sha1": file_sha1(rom),
            "options": retro.OPTIONS, "threads": args.threads, "format": FORMAT, "vis": {}}
    names = pick(args)
    old = json.load(open(meta_path)) if os.path.exists(meta_path) else None
    same_setup = old and all(old.get(k) == meta[k] for k in ("core_sha1", "rom_sha1", "options", "threads", "format"))
    if old and not same_setup and set(names) != set(scen.SCENARIOS):
        sys.exit("demotest: the core, ROM, options or format changed since the references were recorded; "
                 "re-record all of them (make demotest-ref with no scenario names)")
    if same_setup:
        meta["vis"] = old.get("vis", {})
    t = time.time()
    lay_path = os.path.join(REF_DIR, "layout.json")
    # The timing symbols decide the classes every reference is hashed with, so
    # they are found again only when all the references are recorded again.
    if (set(names) != set(scen.SCENARIOS) or args.no_scan) and os.path.exists(vol_path):
        v = json.load(open(vol_path))
        lay.set_timing(v["timing"], v.get("heap_words", ()))
    else:
        save_layout(lay, lay_path)
        control = os.path.join(SCRATCH, "control.z64")
        how = make_control(rom, mp, control)
        print("timing scan: the original against the control ROM (%s), every second VI of %s"
              % (how, " ".join(SCAN)), flush=True)
        found, words, notes = scan_timing(core, args.threads, rom, control, lay, lay_path, SCAN, args.jobs)
        for n in notes:
            print("  note: " + n)
        lay.set_timing(found.keys(), words.keys())
        with open(vol_path, "w") as f:
            json.dump({"timing": sorted(found), "first_seen": found, "heap_words": sorted(words),
                       "heap_seen": {"%08X" % k: v for k, v in words.items()}, "notes": notes, "control": how},
                      f, indent=1)
        print("  %d symbols hold timing: %s; %d heap words differ in flight: %s (%.0f s)"
              % (len(found), " ".join(sorted(found)), len(words), " ".join("%08X" % w for w in sorted(words)),
                 time.time() - t))
    save_layout(lay, lay_path)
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


def cmd_test(args, rom=None, elf=None, mp=None):
    core = find_core()
    if rom is None:
        rom, elf, mp = default_paths(args, os.path.join("build", "glover.z64"))
    meta_path = os.path.join(REF_DIR, "meta.json")
    if not os.path.exists(meta_path):
        sys.exit("demotest: no references in %s: run make demotest-ref first" % os.path.relpath(REF_DIR, ROOT))
    meta = json.load(open(meta_path))
    if meta.get("format") != FORMAT:
        sys.exit("demotest: the references are from another version of the tool; re-record them (make demotest-ref)")
    if meta["core_sha1"] != file_sha1(core):
        print("demotest: warning: the emulator core is not the one the references were recorded with "
              "(%s); if scenarios fail everywhere, re-record them (make demotest-ref)" % meta["core"])
    if meta.get("options") != retro.OPTIONS or meta.get("threads") != args.threads:
        sys.exit("demotest: the emulator options differ from the references'; re-record them (make demotest-ref)")
    lay_ref_path = os.path.join(REF_DIR, "layout.json")
    lay_ref = load_layout(lay_ref_path)
    lay = L.Layout(elf, mp, timing=lay_ref.timing_names, timing_words=lay_ref.timing_words)
    if lay.missing:
        print("demotest: note: tracked records not in this build: " + " ".join(lay.missing))
    os.makedirs(SCRATCH, exist_ok=True)
    tag = hashlib.sha1(os.path.abspath(rom).encode()).hexdigest()[:8]
    lay_path = os.path.join(SCRATCH, "layout-%s.json" % tag)
    save_layout(lay, lay_path)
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
        d, vol = first_difference(ref, test)
        if d is None:
            note = ""
            if vol is not None:
                a, b = ref["samples"][vol], test["samples"][vol]
                note = "  (volatile only, from VI %d: %s)" % (b["vi"], ", ".join(describe_sample(a, b)))
            print("%-10s ok      %6d VIs %5d samples %6.1f s%s" % (n, test["vis"], len(test["samples"]),
                                                               test["seconds"], note))
            continue
        failed.append(n)
        i, why = d
        b = test["samples"][min(i, len(test["samples"]) - 1)]
        a = ref["samples"][min(i, len(ref["samples"]) - 1)]
        mode, level, menu, demo, frames = b["ctx"]
        print("%-10s DIFFERS by sample VI %d (game mode %d, level %d, menu state %d, demo mode %d, gModeFrames %d)"
              % (n, b["vi"], mode, level, menu, demo, frames))
        if why:
            print("  " + why)
        print("  sampled hashes that differ there: " + ", ".join(describe_sample(a, b)))
        if not args.no_localize and why is None:
            for ln in localize(n, tag, ref, test, i, core, args.threads, args.ref_rom or os.path.join(ROOT, "baserom.z64"),
                               rom, lay_ref_path, lay_path, lay_ref, lay):
                print(ln)
        sys.stdout.flush()
    print("%d of %d scenarios behave as the references (%.0f s)" % (len(names) - len(failed), len(names), time.time() - t))
    return 1 if failed else 0


def cmd_control(args):
    rom, elf, mp = default_paths(args, "baserom.z64")
    os.makedirs(SCRATCH, exist_ok=True)
    control = os.path.join(SCRATCH, "control.z64")
    print("control ROM: %s" % make_control(rom, mp, control))
    return cmd_test(args, control, elf, mp)


def cmd_trace(args):
    core = find_core()
    rom = args.rom or os.path.join(ROOT, "build", "glover.z64")
    lay = L.Layout(args.elf or os.path.join(ROOT, "build", "glover.elf"))
    wd = os.path.join(SCRATCH, "work", "trace")
    r = Runner(core, rom, lay, wd, threads=args.threads)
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
                write_png(os.path.join(wd, "vi_%06d.png" % r.core.vi), *fr)
    r.step_vi = step
    r.run(scen.SCENARIOS[args.scenario])
    print("end at VI %d%s" % (r.core.vi, ("  ERROR: " + r.error) if r.error else ""))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("ref", "test", "control"):
        p = sub.add_parser(name)
        p.add_argument("scenarios", nargs="*")
        p.add_argument("--quick", action="store_true", help="the quick subset: " + " ".join(scen.QUICK))
        p.add_argument("-j", "--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2),
                       help="scenarios run at once (default: half the CPUs)")
        p.add_argument("--threads", type=int, default=1, help="angrylion threads per run")
        p.add_argument("--rom")
        p.add_argument("--elf")
        p.add_argument("--map")
        p.add_argument("--ref-rom", help="the ROM the references came from (default baserom.z64)")
        p.add_argument("--no-localize", action="store_true", help="do not re-run to find the first VI and symbol")
        p.add_argument("--no-scan", action="store_true", help="(ref) keep the timing symbols found last time")
    p = sub.add_parser("trace")
    p.add_argument("scenario")
    p.add_argument("--rom")
    p.add_argument("--elf")
    p.add_argument("--threads", type=int, default=1)
    p.add_argument("--png", type=int, default=0, help="write the screen every N VIs")
    sub.add_parser("list")
    p = sub.add_parser("_worker")
    for a in ("core", "rom", "layout", "scenario", "out", "work", "sync"):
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
    return {"ref": cmd_ref, "test": cmd_test, "control": cmd_control, "trace": cmd_trace}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
