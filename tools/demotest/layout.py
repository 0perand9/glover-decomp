"""What the harness knows about a build: its symbols and how RDRAM divides
into classes, read from the build's own glover.elf and glover.map so that it
follows renames and moves.

Classes, each hashed separately at every sample:

  behaviour (a difference fails the test)
    game    .data/.bss of the game: src/code_*.c, src/copy.c, the unowned
            .bss and the variables placed as linker debris
    heap    Jalloc's heap, [gJalloc.base, gJalloc.base + gJalloc.size)
  volatile (reported, never a failure on its own)
    os      .data/.bss of the SDK, libaudio, libgcc, SN and the RSP objects
    timing  game symbols that hold clock readings or thread contexts: the
            profiler, the controller thread's start count, every OSThread
            on libultra's active queue, the unnamed thread stacks (found by
            trying, below)
    stack   the named thread stacks
    gfx     what is built each frame for the RSP/RDP: the display-list
            frames, vertex buffers, RDP FIFO, task records, yield buffer
    audio   the audio heap, the bank data, the audio DMA buffers, and the
            .data/.bss of the objects that run on the audio thread's side
            (AUDIO_ANCHORS)
    fb      the two colour buffers and the depth buffer in RDRAM (the screen
            itself, the VI output, is compared as `screen`, a behaviour)
    other   the rest of the 8 MB: low memory, gaps, the unused top 4 MB

The image's code, read-only data and linker debris (`static`) are not
sampled: the build's bytes are `make verify`'s business.

"Found by trying": a ROM that differs from the original only in one
unreferenced byte of linker debris (CONTROL, made by demotest.py) runs the
same game, but the IPL3 checksum loop takes a slightly different time, so
every clock reading after boot differs. The words that differ between the
two runs are, by construction, the ones that hold timing and nothing the
game does with it; `demotest.py ref` finds them (volatile.json) and the
symbols holding them become `timing`.
"""

import functools
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import components  # noqa: E402

RAM_BASE = 0x80000000
RAM_SIZE = 0x800000

BEHAVIOUR = ("game", "heap")
VOLATILE_CLASSES = ("os", "timing", "stack", "gfx", "audio", "fb", "other")
CLASSES = BEHAVIOUR + VOLATILE_CLASSES

# Records hashed on their own at each sample, in the order a report lists them:
# (name, size, element size for an array); a size of None runs to the next
# named symbol. Names here and in VOLATILE resolve through notes/names/*.tsv
# (any name of a rename chain finds the build's symbol). A name the build no
# longer has under any name is skipped (and listed in the report).
TRACKED = [
    ("gGameState", 0x60, 0), ("gModeFrames", 4, 0), ("gMenuState", 4, 0), ("gDemoMode", 4, 0),
    ("sDemoIndex", 1, 0), ("gDemoCursor", 4, 0), ("gPads", 5 * 0x190, 0x190), ("gContPads", 4 * 6, 6),
    ("sRandSeed", 4, 0), ("gPlayer", 0x5AC, 0), ("gPlayerActor", 0xE4, 0), ("gPlayerStats", 25 * 4, 4),
    ("gBall", 0xE4, 0), ("gCamera", 0x1D0, 0), ("gCamEye", 0xE4, 0), ("gNmes", 30 * 0x300, 0x300),
    ("gBullets", None, 0), ("gPcls", 120 * 0x120, 0x120), ("gActors", None, 0), ("gPlatList", None, 0),
    ("gCollectList", 0x108, 0), ("gSprs", None, 0), ("gScreenSprs", None, 0), ("gJalloc", 0x6418, 0x14),
]
# gCollectList's 0x108: the CollectList (0x104) and gLastGaribTotal[0] after
# it, the extent the references were recorded with while that word was still
# address-named (a None size skips D_ names).

# Symbols put in a volatile class by name (a regular expression on the whole
# name), with a size where the next symbol is not the end of the record.
VOLATILE = [
    ("fb", r"gDepthBuffer", None),          # the depth buffer
    ("fb", r"gFramebuffer0", 0x25800),      # colour buffer 0
    ("fb", r"gFramebuffer1", 0x25800),      # colour buffer 1
    ("gfx", r"gGfxFifo", None),
    ("gfx", r"gGfxFrames", 2 * 0x2B230),
    ("gfx", r"gGfxTaskRecords", None),
    ("gfx", r"gGfxYieldBuf", None),
    ("gfx", r"gVtxBufs", None),
    ("audio", r"gAudioHeap", None),
    ("audio", r"gAudioBankData", None),
    ("audio", r"gAudioDmaBuffs", None),
    ("stack", r"(?!gMtx).*Stack", None),
    ("timing", r"gProf(Cur|Last)|gFrameStartCount|g[A-Za-z]*Thread", None),
    ("timing", r"g\w*Mesg\w*", None),       # message queues and their buffers: what is pending
    ("audio", r"gAudioMgr", None),          # the audio manager thread's record
]

# Matched against object paths (an archive member is read back to the object
# it was built from, tools/components.py): libultra with its libaudio and
# sprite objects, libgcc, libsn, the microcode. Not the IDO audio driver,
# which AUDIO_ANCHORS classes.
OS_OBJ = re.compile(r"(^|/)(libultra|libaudio|libgcc|libsn|ucode|sp)/")
# The audio thread's side of the game: the objects that define these (the
# sound player and its message queue, the audio manager and the synthesizer
# globals, the effects) are 'audio', whatever the files are called. The audio
# thread runs on its own clock, so their contents at a VI are timing.
AUDIO_ANCHORS = ("gSndPlayer", "gAudioMgr", "gAudioGlobals", "gAudioFrameCount", "gFxSettings")
OSTHREAD_SIZE = 0x1B0
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


@functools.lru_cache(maxsize=None)
def renames():
    """old name -> newest name, through notes/names/*.tsv (as symcheck.py)."""
    fwd = {}
    for f in sorted(glob.glob(os.path.join(ROOT, "notes", "names", "*.tsv"))):
        for ln in open(f):
            if not ln.strip() or ln.lstrip().startswith("#"):
                continue
            c = [x.strip() for x in ln.rstrip("\n").split("\t")]
            if len(c) >= 3 and c[0] in ("func", "var", "static"):
                fwd[c[1]] = c[2]
    out = {}
    for o in fwd:
        n, seen = o, set()
        while n in fwd and n not in seen:
            seen.add(n)
            n = fwd[n]
        out[o] = n
    return out


def read_elf_symbols(path):
    d = open(path, "rb").read()
    if d[:4] != b"\x7fELF":
        raise ValueError("%s: not an ELF file" % path)
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
    secs = [struct.unpack_from(">10I", d, shoff + i * shentsize) for i in range(shnum)]

    def cstr(off):
        return d[off:d.index(b"\0", off)].decode()

    syms = []
    for s in secs:
        if s[1] != 2:          # SHT_SYMTAB
            continue
        strtab = secs[s[6]]
        for k in range(s[5] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(">IIIBBH", d, s[4] + k * 16)
            if not name:
                continue
            typ = info & 0xF
            if typ in (3, 4):  # section, file
                continue
            syms.append((cstr(strtab[4] + name), value, size, typ))
    return syms


def _kind(section):
    s = section.lower()
    if s == "common" or s.startswith((".bss", ".sbss", ".scommon")):
        return "bss"
    if s.startswith((".data", ".sdata", ".objdata", ".unowned")):
        return "data"
    if s.startswith((".rodata", ".rdata")):
        return "rodata"
    if s.startswith(".text"):
        return "text"
    if s.startswith(".debris"):
        return "debris"
    return None


def read_map(path):
    """Input sections placed in RAM: (start, size, kind, object)."""
    out = []
    pend = None
    for ln in open(path).read().split("\n"):
        m = re.match(r"^ (\.[\w.]+|COMMON)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
        if m:
            g = m.groups()
            pend = None
        elif pend:
            m2 = re.match(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
            g = (pend,) + m2.groups() if m2 else None
            pend = None
        else:
            m1 = re.match(r"^ (\.[\w.]+)$", ln)
            pend = m1.group(1) if m1 else None
            continue
        if not g:
            continue
        kind, start, size, obj = _kind(g[0]), int(g[1], 16), int(g[2], 16), components.object_path(g[3])
        if kind is None or size == 0 or not (RAM_BASE <= start < RAM_BASE + RAM_SIZE):
            continue
        out.append((start, size, kind, obj))
    out.sort()
    return out


def _is_data_name(n):
    return not (n.startswith((".", "L8", "jtbl_", "gcc2_compiled", "__")) or
                re.search(r"_(ROM_START|ROM_END|VRAM|VRAM_END|TEXT_START|TEXT_END|DATA_START|DATA_END|"
                          r"BSS_START|BSS_END|RODATA_START|RODATA_END)$|Segment(Rom)?(Start|End)$|"
                          r"(Text|Data)(Start|End)$", n))


class Layout:
    def __init__(self, elf_path, map_path=None, timing=(), timing_words=()):
        if map_path is None:
            map_path = os.path.splitext(elf_path)[0] + ".map"
        self.elf_path = elf_path
        raw = read_elf_symbols(elf_path)
        sections = [x for x in read_map(map_path) if not x[3].endswith("assets.o")]
        self.addr = {}
        for name, value, size, typ in raw:
            if RAM_BASE <= value < RAM_BASE + RAM_SIZE and name not in self.addr:
                self.addr[name] = value
        self._init_names()
        self.writable = [(s, s + z, o) for s, z, k, o in sections if k in ("data", "bss")]
        anchors = [self.sym(n) for n in AUDIO_ANCHORS if self.has(n)]
        self.audio_objs = sorted({o for s, e, o in self.writable if any(s <= a < e for a in anchors)})
        lo = min(s for s, z, k, o in sections if k == "text")
        hi = max(s + z for s, z, k, o in sections)
        self.static = []
        cur = lo
        for s, e, o in self.writable:
            if s > cur:
                self.static.append((cur, s))
            cur = max(cur, e)
        if hi > cur:
            self.static.append((cur, hi))

        funcs = {v for n, v, s, t in raw if t == 2}
        data = {}
        for name, value, size, typ in raw:
            if typ == 2 or value in funcs or not _is_data_name(name):
                continue
            if not (RAM_BASE <= value < RAM_BASE + RAM_SIZE) or self._in(self.static, value):
                continue
            data.setdefault(value, name)
        self.data_syms = sorted(data.items())
        self._build_tracked()
        self.set_timing(timing, timing_words)

    @staticmethod
    def _in(ranges, a):
        return any(s <= a < e for s, e in ranges)

    # Names resolve through notes/names/*.tsv, as symcheck's do: a scenario, a
    # tracked record or a reference's timing symbol may spell any name of a
    # rename chain, older or newer than the build's.
    def _init_names(self):
        self.ren = renames()
        self.by_canon = {}
        self.olds = {}
        for o, n in self.ren.items():
            self.olds.setdefault(n, []).append(o)
        for k in self.addr:
            self.by_canon.setdefault(self.canon(k), k)

    def canon(self, name):
        """The newest name of a rename chain."""
        return self.ren.get(name, name)

    def resolve(self, name):
        """The build's own spelling of name, or None."""
        if name in self.addr:
            return name
        return self.by_canon.get(self.canon(name))

    def spellings(self, name):
        """Every name of name's rename chain."""
        c = self.canon(name)
        return [c] + self.olds.get(c, [])

    def has(self, name):
        return self.resolve(name) is not None

    def sym(self, name):
        n = self.resolve(name)
        if n is None:
            raise KeyError("symbol %s is not in %s (nor any name notes/names/*.tsv gives it)"
                           % (name, self.elf_path))
        return self.addr[n]

    def extent(self, name):
        """[start, end) of a data symbol: to the next data symbol or the end of
        its input section, whichever is first."""
        a = self.sym(name)
        end = RAM_BASE + RAM_SIZE
        for v, n in self.data_syms:
            if v > a:
                end = v
                break
        for s, e, o in self.writable:
            if s <= a < e:
                end = min(end, e)
                break
        return a, end

    def _build_tracked(self):
        named = sorted(v for v, n in self.data_syms if not n.startswith("D_"))
        self.tracked = []
        self.missing = []
        self.elem = {}
        for name, size, elem in TRACKED:
            if not self.has(name):
                self.missing.append(name)
                continue
            a = self.sym(name)
            name = self.canon(name)    # the key a reference's samples are compared by
            if size is None:
                size = min([v for v in named if v > a] + [a + 0x1000]) - a
            self.tracked.append((name, a, a + size))
            if elem:
                self.elem[name] = elem

    def set_timing(self, names, words=()):
        """What the timing scan found (volatile.json): symbols, by name, and
        single heap words that a load in progress leaves different."""
        self.timing_names = sorted(set(names))
        self.timing_words = sorted(set(words))
        self._regions_cache = {}

    def _volatile_pieces(self):
        vol = []
        rules = [(cls, re.compile(pat + r"$"), size) for cls, pat, size in VOLATILE]
        timing = sorted({s for n in self.timing_names for s in self.spellings(n)})
        rules.append(("timing", re.compile("|".join(re.escape(n) for n in timing) + "$")
                      if timing else None, None))
        for cls, rx, size in rules:
            if rx is None:
                continue
            for n, v in self.addr.items():
                if not any(rx.match(s) for s in self.spellings(n)) or self._in(self.static, v) or n.startswith("."):
                    continue
                if v < 0x80100000:    # absolute symbols below the image: to the next one
                    end = min([x for x in self.addr.values() if x > v] + [0x80100000])
                else:
                    end = self.extent(n)[1] if any(v == a for a, _ in self.data_syms) else v + 4
                vol.append((v, v + size if size else end, cls))
        vol += [(w, w + 4, "timing") for w in self.timing_words]
        return sorted(vol)

    def regions(self, heap, threads=()):
        """Cover RAM with (start, end, class): the volatile pieces (and the
        OSThread records at `threads`) over the heap over the image's
        .data/.bss, the rest 'other' (and 'static')."""
        key = (tuple(heap) if heap else None, tuple(threads))
        if key in self._regions_cache:
            return self._regions_cache[key]
        marks = bytearray(b"o" * (RAM_SIZE // 4))     # one class letter per word
        code = {"game": b"g", "os": b"s", "heap": b"h", "timing": b"t", "fb": b"f", "gfx": b"x",
                "audio": b"a", "stack": b"k", "other": b"o", "static": b"c"}

        def paint(s, e, cls):
            s = max(s, RAM_BASE) - RAM_BASE
            e = min(e, RAM_BASE + RAM_SIZE) - RAM_BASE
            if e > s:
                marks[s // 4:(e + 3) // 4] = code[cls] * ((e + 3) // 4 - s // 4)

        for s, e in self.static:
            paint(s, e, "static")
        for s, e, o in self.writable:
            # linker_debris.s's writable pieces are game variables waiting for
            # their .c (.objdata) or unowned game data, not SN's: as "game",
            # a piece moving into its object's .data changes no class.
            paint(s, e, "game" if os.path.basename(o).startswith("linker_debris.") else
                  "os" if OS_OBJ.search(o) else "audio" if o in self.audio_objs else "game")
        if heap:
            paint(heap[0], heap[1], "heap")
        for s, e, cls in self._volatile_pieces():
            paint(s, e, cls)
        for t in threads:
            paint(t, t + OSTHREAD_SIZE, "timing")
        rev = {v[0]: k for k, v in code.items()}
        out = []
        start = 0
        for i in range(1, len(marks) + 1):
            if i == len(marks) or marks[i] != marks[start]:
                out.append((RAM_BASE + start * 4, RAM_BASE + i * 4, rev[marks[start]]))
                start = i
        self._regions_cache[key] = out
        return out

    def data_symbol_at(self, addr):
        """(name, start) of the data symbol at or below addr, or None."""
        lo, hi = 0, len(self.data_syms)
        while lo < hi:
            mid = (lo + hi) // 2
            if self.data_syms[mid][0] <= addr:
                lo = mid + 1
            else:
                hi = mid
        if lo == 0:
            return None
        v, n = self.data_syms[lo - 1]
        return n, v

    def name_of(self, addr):
        """(name, offset): a tracked record that holds addr, else the nearest data
        symbol at or below it."""
        for n, s, e in self.tracked:
            if s <= addr < e:
                el = self.elem.get(n)
                if el:
                    return "%s[%d]" % (n, (addr - s) // el), (addr - s) % el
                return n, addr - s
        x = self.data_symbol_at(addr)
        if x is None:
            return "0x%08X" % addr, 0
        return x[0], addr - x[1]

    def object_of(self, addr):
        for s, e, o in self.writable:
            if s <= addr < e:
                return o
        return None

    def to_json(self):
        return {"addr": self.addr, "data_syms": self.data_syms, "writable": self.writable,
                "static": self.static, "tracked": self.tracked, "missing": self.missing,
                "timing": self.timing_names, "timing_words": self.timing_words,
                "audio_objs": self.audio_objs, "elem": self.elem, "elf": self.elf_path}

    @classmethod
    def from_json(cls, j):
        self = cls.__new__(cls)
        self.addr = j["addr"]
        self._init_names()
        self.data_syms = [tuple(x) for x in j["data_syms"]]
        self.writable = [tuple(x) for x in j["writable"]]
        self.static = [tuple(x) for x in j["static"]]
        self.tracked = [(self.canon(n), s, e) for n, s, e in j["tracked"]]
        self.missing = j["missing"]
        self.elf_path = j["elf"]
        self.audio_objs = j.get("audio_objs", [])
        self.elem = {self.canon(n): v for n, v in j.get("elem", {}).items()}
        self.set_timing(j.get("timing", ()), j.get("timing_words", ()))
        return self
