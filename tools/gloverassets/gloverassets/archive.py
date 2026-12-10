"""Split the asset region into files, and put it back together.

extract() writes every file the game loads into <out>/rom_files/ in its
loaded (decompressed) form, plus <out>/manifest.json recording where each one
lives in the ROM and how it is stored. pack() reverses it: it recompresses,
re-prefixes and lays the files out with the original alignment, so an
unedited tree rebuilds the region byte for byte. An edited file keeps its
offset as long as it fits in its original slot; one that outgrows it pushes
the files behind it along, and pack() reports their new addresses (the
game's code holds the old ones as constants).
"""
import hashlib
import json
import os
import struct

from . import catalog, fla2

MANIFEST = "manifest.json"
FILES = "rom_files"
FORMAT = "gloverassets/1"

ROM_SIZE = catalog.REGION_END
REGION_SIZE = catalog.REGION_END - catalog.REGION_START


def sha1(b):
    return hashlib.sha1(b).hexdigest()


def align_up(v, a):
    return (v + a - 1) // a * a


# --- input ------------------------------------------------------------------

def to_big_endian(rom):
    """Accept .z64, .v64 (16-bit swapped) and .n64 (32-bit little) dumps."""
    head = rom[:4]
    if head == b"\x80\x37\x12\x40":
        return bytes(rom)
    b = bytearray(rom)
    if head == b"\x37\x80\x40\x12":
        b[0::2], b[1::2] = rom[1::2], rom[0::2]
        return bytes(b)
    if head == b"\x40\x12\x37\x80":
        b[0::4], b[1::4], b[2::4], b[3::4] = rom[3::4], rom[2::4], rom[1::4], rom[0::4]
        return bytes(b)
    raise ValueError("not an N64 ROM image (unknown byte order)")


def read_region(path):
    """Return (region bytes, full ROM or None) from a ROM or an assets.bin."""
    data = open(path, "rb").read()
    if len(data) == REGION_SIZE:
        return data, None
    rom = to_big_endian(data)
    if len(rom) != ROM_SIZE:
        raise ValueError("%s: %d bytes; expected the 8 MB ROM or the %d-byte "
                         "assets.bin" % (path, len(data), REGION_SIZE))
    if rom[0x3B:0x3F] != b"NGVE":
        raise ValueError("%s is not Glover (USA): cartridge id %r"
                         % (path, rom[0x3B:0x3F]))
    return rom[catalog.REGION_START:], rom


# --- records ------------------------------------------------------------------

def split_records(blob):
    """Size-prefixed records; each size counts its own four bytes."""
    out = []
    p = 0
    while p < len(blob):
        size = struct.unpack_from(">I", blob, p)[0]
        if size < 4 or p + size > len(blob):
            raise ValueError("bad record size 0x%X at +0x%X" % (size, p))
        out.append(blob[p + 4:p + size])
        p += size
    return out


def join_records(payloads):
    return b"".join(struct.pack(">I", len(r) + 4) + r for r in payloads)


def landscape_name(index, payload):
    raw = payload[:8].split(b"\0")[0].decode("ascii", "replace")
    stem = raw.split(".")[0].strip() or "unnamed"
    return "%02d_%s.lnd" % (index, stem)


# --- extract -------------------------------------------------------------------

def plan():
    """Every catalogued file, in ROM order, as manifest skeletons."""
    ents = []
    a, b = catalog.DEBRIS
    ents.append(dict(name="debris_%06X" % a, kind="debris", start=a, end=b,
                     storage="raw", path="misc/debris_%06X.bin" % a))
    for a, b, kind, ident, name in catalog.BANKS:
        ents.append(dict(name=name, kind=kind, id=ident, start=a, end=b,
                         storage="fla2", path="%ss/%s.bin" % (kind, name)))
    a, b = catalog.LANDSCAPES
    ents.append(dict(name="landscapes", kind="landscapes", start=a, end=b,
                     storage="records", path="landscapes"))
    for a, b, kind, name in catalog.AUDIO:
        ents.append(dict(name="%s_%s" % (name, kind), kind=kind, start=a, end=b,
                         storage="raw", path="audio/%s.%s" % (name, kind)))
    for a, b, kind, ident, name in catalog.SONGS:
        ents.append(dict(name=name, kind=kind, id=ident, start=a, end=b,
                         storage="raw", path="songs/%s.bin" % name))
    a, b = catalog.RECKEYS
    ents.append(dict(name="reckeys", kind="reckeys", start=a, end=b,
                     storage="records", path="reckeys"))
    ents.sort(key=lambda e: e["start"])
    return ents


def extract(src, out, log=print):
    region, _ = read_region(src)
    base = catalog.REGION_START
    files = os.path.join(out, FILES)
    ents = plan()

    def slot(e):
        return region[e["start"] - base:e["end"] - base]

    def write(rel, data):
        path = os.path.join(files, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as f:
            f.write(data)

    for i, e in enumerate(ents):
        blob = slot(e)
        e["align"] = catalog.ALIGN[e["kind"]]
        if e["storage"] == "fla2":
            data, packed = fla2.decompress(blob)
            again = fla2.compress(data)
            pad = blob[packed:]
            if again != blob[:packed] or any(pad) or len(pad) >= e["align"]:
                # Not reproducible from the unpacked form: keep it verbatim.
                log("warning: %s does not recompress exactly; stored packed"
                    % e["name"])
                e["storage"] = "raw"
                e["path"] = e["path"][:-4] + ".fla2"
                data = blob
            write(e["path"], data)
            e["sha1"] = sha1(data)
        elif e["storage"] == "records":
            recs = split_records(blob)
            names = []
            for k, r in enumerate(recs):
                n = (landscape_name(k, r) if e["kind"] == "landscapes"
                     else "%02d.bin" % k)
                names.append(n)
                write(e["path"] + "/" + n, r)
            e["records"] = names
            e["sha1"] = sha1(blob)
        else:
            write(e["path"], blob)
            e["sha1"] = sha1(blob)
        e["packed_sha1"] = sha1(blob)

    tail = region[ents[-1]["end"] - base:]
    manifest = {
        "format": FORMAT,
        "game": "Glover (USA)",
        "region": {"start": "0x%06X" % base, "end": "0x%06X" % catalog.REGION_END},
        "source_sha1": sha1(region),
        "tail_fill": 0 if not any(tail) else None,
        "entries": [],
    }
    if any(tail):
        write("misc/tail.bin", tail)
        manifest["tail_path"] = "misc/tail.bin"
    for e in ents:
        m = dict(e)
        m["start"] = "0x%06X" % e["start"]
        m["end"] = "0x%06X" % e["end"]
        manifest["entries"].append(m)
    with open(os.path.join(out, MANIFEST), "w") as f:
        json.dump(manifest, f, indent=1)
        f.write("\n")
    return manifest


# --- pack ---------------------------------------------------------------------

def load_manifest(tree):
    with open(os.path.join(tree, MANIFEST)) as f:
        m = json.load(f)
    if m.get("format") != FORMAT:
        raise ValueError("%s: not a %s manifest" % (tree, FORMAT))
    for e in m["entries"]:
        e["start"] = int(e["start"], 16)
        e["end"] = int(e["end"], 16)
    return m


def compress_cached(data, cache):
    """fla2.compress(data), remembered in the folder cache by the input's
    sha1. Compression is nearly all of pack()'s time, and an edit touches
    one file."""
    if not cache:
        return fla2.compress(data)
    path = os.path.join(cache, "%s.fla2" % sha1(data))
    try:
        with open(path, "rb") as f:
            return f.read()
    except OSError:
        pass
    packed = fla2.compress(data)
    os.makedirs(cache, exist_ok=True)
    with open(path + ".tmp", "wb") as f:
        f.write(packed)
    os.replace(path + ".tmp", path)
    return packed


def build_entry(tree, e, cache=None):
    """The bytes an entry occupies in the ROM, from its files."""
    path = os.path.join(tree, FILES, e["path"])
    if e["storage"] == "records":
        recs = []
        for n in e["records"]:
            with open(os.path.join(path, n), "rb") as f:
                recs.append(f.read())
        return join_records(recs)
    with open(path, "rb") as f:
        data = f.read()
    if e["storage"] == "fla2":
        return compress_cached(data, cache)
    return data


def pack(tree, compact=False, log=print, cache=None):
    """Rebuild the asset region. Returns (region bytes, layout).

    By default every file stays at its original ROM offset unless the file
    before it has grown into that space; the game holds those offsets as
    constants, so this is what keeps an edited ROM bootable. compact=True
    lays the files end to end at their alignment instead. Either way an
    unedited tree packs to the original bytes.

    layout is a list of (entry, new start, new end). cache names a folder
    in which FLA2 compressions are kept between runs (compress_cached).
    """
    m = load_manifest(tree)
    base = catalog.REGION_START
    out = bytearray()
    layout = []
    for e in m["entries"]:
        pos = align_up(base + len(out), e["align"])
        if not compact:
            pos = max(pos, e["start"])
        out += bytes(pos - base - len(out))
        blob = build_entry(tree, e, cache)
        out += blob
        layout.append((e, pos, pos + len(blob)))
    if m.get("tail_path"):
        with open(os.path.join(tree, FILES, m["tail_path"]), "rb") as f:
            tail = f.read()
        out += tail
    if len(out) > REGION_SIZE:
        raise ValueError("assets overflow the cartridge by %d bytes"
                         % (len(out) - REGION_SIZE))
    out += bytes(REGION_SIZE - len(out))
    return bytes(out), layout


def moved(layout):
    """Entries whose start changed, or that now run past their original end
    (into what the code passes as their DMA end)."""
    return [(e, s, t) for e, s, t in layout if s != e["start"] or t > e["end"]]


def symbol_map(layout):
    """Linker assignments for every boundary address the code holds.

    The code names a file by its start (D_B0xxxxxx) and passes the next file's
    start as the end, so a start symbol follows its file; an end that is no
    file's start (the landscape and input blocks) follows its own file's end.
    """
    starts = {e["start"]: s for e, s, _ in layout}
    lines = []
    for e, s, t in layout:
        lines.append("D_B0%06X = 0x%08X; /* %s */" % (e["start"], 0xB0000000 + s, e["name"]))
    for e, s, t in layout:
        if e["end"] not in starts:
            lines.append("D_B0%06X = 0x%08X; /* end of %s */" % (e["end"], 0xB0000000 + t, e["name"]))
    return "\n".join(lines) + "\n"


# --- ROM output -------------------------------------------------------------------

def cic6102_crc(rom):
    """The boot checksum of a CIC-6102 cartridge over ROM 0x1000-0x101000.

    The asset region starts at 0xF6680, inside that megabyte, so any change
    to the first texture bank changes the checksum.
    """
    M = 0xFFFFFFFF
    t1 = t2 = t3 = t4 = t5 = t6 = 0xF8CA4DDC
    words = struct.unpack_from(">262144I", rom, 0x1000)
    for d in words:
        if (t6 + d) & M < t6:
            t4 = (t4 + 1) & M
        t6 = (t6 + d) & M
        t3 ^= d
        s = d & 0x1F
        r = ((d << s) | (d >> (32 - s))) & M if s else d
        t5 = (t5 + r) & M
        if t2 > d:
            t2 ^= r
        else:
            t2 ^= t6 ^ d
        t1 = (t1 + (t5 ^ d)) & M
    return (t6 ^ t4 ^ t3) & M, (t5 ^ t2 ^ t1) & M


def fix_checksum(rom):
    """The ROM with its header CRCs (0x10, 0x18) recomputed."""
    out = bytearray(rom)
    struct.pack_into(">II", out, 0x10, *cic6102_crc(out))
    return bytes(out)


def patch_rom(rom, region):
    out = bytearray(rom)
    out[catalog.REGION_START:] = region
    return fix_checksum(out)
