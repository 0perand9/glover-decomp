"""Texture banks (the FLA2 files func_8014F510 loads as "TexBank").

    u32 count, then count entries, each a 0x24-byte header and its pixels:

    0x00 u32 id          CRC of the texture's file name (see names.py)
    0x04 u8  cycle_first palette-cycling range, used when flags & 4
    0x05 u8  cycle_last  (func_8014FE88 rotates these palette entries)
    0x06 u16 flags
    0x08 s16 cycle_speed
    0x0A s16 cycle_phase
    0x0C u16 width
    0x0E u16 height
    0x10 u16 mask_s      log2 width
    0x12 u16 mask_t      log2 height
    0x14 u32 size        of the whole entry, header included
    0x18 u16 mode
    0x1A u16 format      0 CI4, 1 CI8, 2 16-bit
    0x1C u32 pixels      offset from the entry (0x24)
    0x20 u32 palette     offset from the entry, 0 if none

The 16-bit format is RGBA5551 except where mode is 3, which is IA16 (the
N64's own code for IA in that field).
"""
import struct

HEADER = struct.Struct(">IBBHhhHHHHIHHII")

FORMATS = {0: "CI4", 1: "CI8", 2: "RGBA16"}


class Texture:
    __slots__ = ("index", "offset", "id", "cycle_first", "cycle_last", "flags",
                 "cycle_speed", "cycle_phase", "width", "height", "mask_s",
                 "mask_t", "size", "mode", "format", "pixel_offset",
                 "palette_offset", "raw")

    @property
    def format_name(self):
        if self.format == 2 and self.mode == 3:
            return "IA16"
        return FORMATS.get(self.format, "fmt%d" % self.format)

    @property
    def palette_cycling(self):
        return bool(self.flags & 4)

    def info(self):
        d = {k: getattr(self, k) for k in (
            "index", "width", "height", "flags", "mode", "format")}
        d["id"] = "%08X" % self.id
        d["offset"] = "0x%X" % self.offset
        d["kind"] = self.format_name
        if self.palette_cycling:
            d["palette_cycle"] = dict(first=self.cycle_first, last=self.cycle_last,
                                      speed=self.cycle_speed)
        return d


def parse_bank(data):
    count = struct.unpack_from(">I", data, 0)[0]
    out = []
    p = 4
    for i in range(count):
        t = Texture()
        (t.id, t.cycle_first, t.cycle_last, t.flags, t.cycle_speed, t.cycle_phase,
         t.width, t.height, t.mask_s, t.mask_t, t.size, t.mode, t.format,
         t.pixel_offset, t.palette_offset) = HEADER.unpack_from(data, p)
        if t.size < HEADER.size or p + t.size > len(data):
            raise ValueError("texture %d: bad entry size 0x%X at 0x%X" % (i, t.size, p))
        t.index = i
        t.offset = p
        t.raw = data[p:p + t.size]
        out.append(t)
        p += t.size
    if p != len(data):
        raise ValueError("texture bank has 0x%X trailing bytes" % (len(data) - p))
    return out


def _c5(x):
    return (x << 3) | (x >> 2)


RGBA5551 = [(_c5((v >> 11) & 31), _c5((v >> 6) & 31), _c5((v >> 1) & 31), 255 if v & 1 else 0)
            for v in range(0x10000)]
RGBA5551_BYTES = [bytes(c) for c in RGBA5551]
IA16_BYTES = [bytes((v >> 8, v >> 8, v >> 8, v & 0xFF)) for v in range(0x10000)]


def _palette(t, n):
    raw = t.raw[t.palette_offset:t.palette_offset + 2 * n]
    return [RGBA5551_BYTES[v] for v in struct.unpack(">%dH" % (len(raw) // 2), raw)]


def to_rgba(t):
    """RGBA8 pixels, row-major from the top-left."""
    w, h = t.width, t.height
    px = t.raw[t.pixel_offset:]
    kind = t.format_name
    if kind in ("RGBA16", "IA16"):
        table = IA16_BYTES if kind == "IA16" else RGBA5551_BYTES
        vals = struct.unpack_from(">%dH" % (w * h), px)
        return b"".join(table[v] for v in vals)
    if kind == "CI8":
        pal = _palette(t, 256)
        return b"".join(pal[i] for i in px[:w * h])
    if kind == "CI4":
        pal = _palette(t, 16)
        out = []
        for b in px[:(w * h + 1) // 2]:
            out.append(pal[b >> 4])
            out.append(pal[b & 15])
        return b"".join(out[:w * h])
    raise ValueError("unknown texture format %d/%d" % (t.mode, t.format))
