"""What the harness knows about a build: its symbols and how RDRAM divides
into classes, read from the build's own glover.elf and glover.map so that it
follows renames and moves.

Classes (each hashed separately at every sample):

  game    .data/.bss of the game's own objects (src/code_*.c, src/copy.c)
  os      .data/.bss of the SDK, libaudio, libgcc, SN and RSP objects
  heap    Jalloc's heap, [gJalloc.base, gJalloc.base + gJalloc.size)
  stack   thread stacks
  gfx     what the renderer builds each frame for the RSP/RDP: the
          display-list frames, the vertex buffers, the RDP FIFO, the task
          records and the yield buffer
  audio   the audio heap and the audio thread's buffers
  fb      the two colour buffers and the depth buffer
  other   everything else in the 8 MB (low memory, gaps, the unused top 4 MB)

.text and .rodata are not sampled: the code is not state, and the build's
code is compared byte for byte by `make verify` anyway.

`state` is game + os + heap: the whole RDRAM minus the volatile classes.
"""

import os
import re
import struct

RAM_BASE = 0x80000000
RAM_SIZE = 0x800000

# Records hashed on their own at each sample, in the order a report lists them,
# with their sizes (include/structs.h); None = up to the next named symbol.
# A name the build no longer has is skipped with a warning.
TRACKED = [
    ("gGameState", 0x60), ("gModeFrames", 4), ("gMenuState", 4), ("gDemoMode", 4),
    ("gDemoIndex", 1), ("gDemoCursor", 4), ("gPads", 5 * 0x190), ("gContPads", 4 * 6),
    ("gRandSeed", 4), ("gPlayer", 0x5AC), ("gPlayerActor", 0xE4), ("gPlayerStats", 25 * 4),
    ("gBall", 0xE4), ("gCamera", 0x1D0), ("gCamEye", 0xE4), ("gNmes", 30 * 0x300),
    ("gBullets", None), ("gPcls", 120 * 0x120), ("gActors", None), ("gPlatList", None),
    ("gCollectList", None), ("gSprs", None), ("gScreenSprs", None), ("gJalloc", 0x6418),
]

# Symbols (by name, or a regular expression on the name) placed in a volatile
# class, with a size where the next symbol is not the end of the record.
VOLATILE = [
    ("fb", r"D_80000430$", None),           # the depth buffer (core.md)
    ("fb", r"D_80092030$", 0x25800),        # colour buffer 0
    ("fb", r"D_800B7830$", 0x25800),        # colour buffer 1
    ("gfx", r"gGfxFifo$", None),
    ("gfx", r"gGfxFrames$", 2 * 0x2B230),
    ("gfx", r"gGfxTaskRecords$", None),
    ("gfx", r"gGfxYieldBuf$", None),
    ("gfx", r"gVtxBufs$", None),
    ("gfx", r"gMtxStack$", None),
    ("audio", r"gAudioHeap$", None),
    ("audio", r"gAudioBankData$", None),
    ("audio", r"gAudioDmaBuffs$", None),
    ("stack", r"(?!gMtx).*Stack$", None),
]

GAME_OBJ = re.compile(r"(^|/)src/(code_[0-9A-Fa-f]+|copy)\.c")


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


def read_map(path):
    """Input sections placed in RAM: (start, size, kind, object)."""
    out = []
    pend = None
    for ln in open(path).read().split("\n"):
        m = re.match(r"^ (\.\w+|COMMON)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
        if not m and pend:
            m2 = re.match(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
            g = (pend,) + m2.groups() if m2 else None
            pend = None
        elif not m:
            m1 = re.match(r"^ (\.[\w.]+)$", ln)
            pend = m1.group(1) if m1 else None
            continue
        else:
            g = m.groups()
        if not g:
            continue
        kind, start, size, obj = g[0], int(g[1], 16), int(g[2], 16), g[3]
        if size == 0 or not (RAM_BASE <= start < RAM_BASE + RAM_SIZE):
            continue
        kind = {"COMMON": "bss", ".bss": "bss", ".sbss": "bss", ".scommon": "bss",
                ".text": "text", ".data": "data", ".sdata": "data",
                ".rodata": "rodata", ".rdata": "rodata"}.get(kind)
        if kind is None:
            continue
        out.append((start, size, kind, obj))
    out.sort()
    return out


class Layout:
    def __init__(self, elf_path, map_path=None):
        if map_path is None:
            map_path = os.path.splitext(elf_path)[0] + ".map"
        self.elf_path, self.map_path = elf_path, map_path
        raw = read_elf_symbols(elf_path)
        self.sections = read_map(map_path)
        self.addr = {}
        for name, value, size, typ in raw:
            if RAM_BASE <= value < RAM_BASE + RAM_SIZE and name not in self.addr:
                self.addr[name] = value
        self.funcs = sorted({v: n for n, v, s, t in raw if t == 2 and RAM_BASE <= v < RAM_BASE + RAM_SIZE}.items())
        writable = [(s, s + z, o) for s, z, k, o in self.sections
                    if k in ("data", "bss") and not o.endswith("assets.o")]
        self.static = [(s, s + z) for s, z, k, o in self.sections if k in ("text", "rodata")]
        self.writable = writable

        # Data symbols: names that are not functions, local labels or linker
        # bookkeeping, outside .text/.rodata.
        def is_data_name(n):
            return not (n.startswith((".", "L8", "jtbl_", "gcc2_compiled", "__")) or
                        n.endswith(("_ROM_START", "_ROM_END", "_VRAM", "_VRAM_END", "_TEXT_START", "_TEXT_END",
                                    "_DATA_START", "_DATA_END", "_BSS_START", "_BSS_END", "_RODATA_START",
                                    "_RODATA_END", "SegmentRomStart", "SegmentRomEnd", "_START", "_END")))
        fset = {v for v, n in self.funcs}
        data = {}
        for name, value, size, typ in raw:
            if typ == 2 or value in fset or not is_data_name(name):
                continue
            if not (RAM_BASE <= value < RAM_BASE + RAM_SIZE):
                continue
            if self._in(self.static, value):
                continue
            data.setdefault(value, name)
        self.data_syms = sorted(data.items())
        self._build_tracked()
        self._build_regions()

    def _build_tracked(self):
        named = sorted(v for v, n in self.data_syms if not n.startswith("D_"))
        self.tracked = []
        self.missing = []
        for name, size in TRACKED:
            if name not in self.addr:
                self.missing.append(name)
                continue
            a = self.addr[name]
            if size is None:
                size = min([v for v in named if v > a] + [a + 0x1000]) - a
            self.tracked.append((name, a, a + size))

    @staticmethod
    def _in(ranges, a):
        return any(s <= a < e for s, e in ranges)

    def sym(self, name):
        if name not in self.addr:
            raise KeyError("symbol %s is not in %s" % (name, self.elf_path))
        return self.addr[name]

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

    def _build_regions(self):
        """(start, end, class) pieces, without the heap (only known at run time)."""
        pieces = []
        for s, e, o in self.writable:
            pieces.append((s, e, "game" if GAME_OBJ.search(o) else "os"))
        vol = []
        for cls, pat, size in VOLATILE:
            rx = re.compile(pat)
            for v, n in self.data_syms:
                if rx.match(n):
                    a, end = self.extent(n)
                    if size:
                        end = a + size
                    vol.append((a, end, cls))
            for n, v in self.addr.items():     # absolute symbols below the image
                if rx.match(n) and v < 0x80100000 and not any(a == v for a, _, _ in vol):
                    nxt = min([x for x in self.addr.values() if x > v] + [0x80100000])
                    vol.append((v, v + size if size else nxt, cls))
        self.base_pieces = pieces
        self.volatile = sorted(vol)

    def regions(self, heap):
        """Cover RAM with (start, end, class), volatile pieces taking precedence,
        then the heap, then the image's .data/.bss, then 'other'."""
        marks = bytearray(b"o" * (RAM_SIZE // 4))     # one class letter per word
        code = {"game": b"g", "os": b"s", "heap": b"h", "fb": b"f", "gfx": b"x",
                "audio": b"a", "stack": b"k", "other": b"o", "static": b"c"}

        def paint(s, e, cls):
            s = max(s, RAM_BASE) - RAM_BASE
            e = min(e, RAM_BASE + RAM_SIZE) - RAM_BASE
            if e > s:
                marks[s // 4:(e + 3) // 4] = code[cls] * ((e + 3) // 4 - s // 4)

        for s, e in self.static:
            paint(s, e, "static")
        for s, e, cls in self.base_pieces:
            paint(s, e, cls)
        if heap:
            paint(heap[0], heap[1], "heap")
        for s, e, cls in self.volatile:
            paint(s, e, cls)
        rev = {v[0]: k for k, v in code.items()}
        out = []
        start = 0
        for i in range(1, len(marks) + 1):
            if i == len(marks) or marks[i] != marks[start]:
                out.append((RAM_BASE + start * 4, RAM_BASE + i * 4, rev[marks[start]]))
                start = i
        return out

    def name_of(self, addr):
        """'symbol+0xoff' for a data address: a tracked record that holds it,
        else the nearest data symbol at or below it."""
        for n, s, e in self.tracked:
            if s <= addr < e:
                return n if s == addr else "%s+0x%X" % (n, addr - s)
        lo, hi = 0, len(self.data_syms)
        while lo < hi:
            mid = (lo + hi) // 2
            if self.data_syms[mid][0] <= addr:
                lo = mid + 1
            else:
                hi = mid
        if lo == 0:
            return "0x%08X" % addr
        v, n = self.data_syms[lo - 1]
        return n if v == addr else "%s+0x%X" % (n, addr - v)

    def object_of(self, addr):
        for s, e, o in self.writable:
            if s <= addr < e:
                return o
        return None

    def to_json(self):
        return {"addr": self.addr, "data_syms": self.data_syms, "writable": self.writable,
                "static": self.static, "base_pieces": self.base_pieces, "volatile": self.volatile,
                "funcs": self.funcs, "tracked": self.tracked, "missing": self.missing,
                "elf": self.elf_path}

    @classmethod
    def from_json(cls, j):
        self = cls.__new__(cls)
        self.addr = j["addr"]
        self.data_syms = [tuple(x) for x in j["data_syms"]]
        self.writable = [tuple(x) for x in j["writable"]]
        self.static = [tuple(x) for x in j["static"]]
        self.base_pieces = [tuple(x) for x in j["base_pieces"]]
        self.volatile = [tuple(x) for x in j["volatile"]]
        self.funcs = [tuple(x) for x in j["funcs"]]
        self.tracked = [tuple(x) for x in j["tracked"]]
        self.missing = j["missing"]
        self.elf_path = j["elf"]
        self.map_path = None
        return self
