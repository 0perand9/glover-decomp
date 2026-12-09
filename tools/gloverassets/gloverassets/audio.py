"""Audio banks: "N64 PtrTablesV2" sample tables over "N64 WaveTables" data.

func_801326F0 loads the music table (ROM 0x4D58A0) and the effects table
(0x4DA9A0); the IDO-compiled driver streams samples out of the wave tables
(0x4E3EE0 "nosfx.wbk", 0x607280 "SFX.WBK") by ROM address.

ptr table   0x00 "N64 PtrTablesV2\\0"   0x14 char wbk name[12]
            0x20 u32 waves, two table offsets (instruments etc.), and the
            offset of a u32[waves] table locating each wave record:
wave        u32 offset into the wbk, u32 length, u32 type,
            u32 loop *, u32 book *, u32 0          (pointers from the table)
book        u32 order, u32 predictors, s16 coefs[predictors][order][8]
loop        u32 start, u32 end, u32 count, s16 state[16]

Samples are VADPCM: 9-byte frames of 16 samples. The tables carry no sample
rate (it lives with the driver's instrument data), so WAVs get one chosen
by the caller.
"""
import struct
import wave

PTR_MAGIC = b"N64 PtrTablesV2\0"
WBK_MAGIC = b"N64 WaveTables \0"


class Wave:
    __slots__ = ("index", "offset", "length", "type", "loop", "order",
                 "predictors", "book")

    def info(self):
        d = dict(index=self.index, offset="0x%X" % self.offset, length=self.length,
                 type=self.type, order=self.order, predictors=self.predictors)
        if self.loop:
            d["loop"] = dict(zip(("start", "end", "count"), self.loop))
        return d


def parse_ptr(data):
    if data[:16] != PTR_MAGIC:
        raise ValueError("not an N64 PtrTablesV2 file")
    wbk = data[0x14:0x20].split(b"\0")[0].decode("latin-1")
    count, t1, t2, t3 = struct.unpack_from(">4I", data, 0x20)
    waves = []
    for i, p in enumerate(struct.unpack_from(">%dI" % count, data, t3)):
        w = Wave()
        w.index = i
        w.offset, w.length, w.type, loop, book, _ = struct.unpack_from(">6I", data, p)
        w.order, w.predictors = struct.unpack_from(">II", data, book)
        n = w.order * w.predictors * 8
        w.book = struct.unpack_from(">%dh" % n, data, book + 8)
        w.loop = struct.unpack_from(">3I", data, loop) if loop else None
        waves.append(w)
    return wbk, waves


def _expand(book, order, npred):
    """The decoder's coefficient table, as the SDK's vadpcm_dec builds it."""
    tables = []
    for i in range(npred):
        t = [[0] * (order + 8) for _ in range(8)]
        for j in range(order):
            for k in range(8):
                t[k][j] = book[(i * order + j) * 8 + k]
        for k in range(1, 8):
            t[k][order] = t[k - 1][order - 1]
        t[0][order] = 1 << 11
        for k in range(1, 8):
            for j in range(k):
                t[j][k + order] = 0
            for j in range(k, 8):
                t[j][k + order] = t[j - k][order]
        tables.append(t)
    return tables


def decode(w, wbk):
    """16-bit PCM samples of one wave."""
    data = wbk[w.offset:w.offset + w.length]
    order = w.order
    tables = _expand(w.book, order, w.predictors)
    out = []
    state = [0] * 16
    for f in range(len(data) // 9):
        frame = data[9 * f:9 * f + 9]
        scale = 1 << (frame[0] >> 4)
        coefs = tables[(frame[0] & 0xF) % len(tables)]
        ix = []
        for c in frame[1:]:
            for v in (c >> 4, c & 0xF):
                ix.append((v - 16 if v > 7 else v) * scale)
        for j in range(2):
            vec = [0] * (order + 8)
            for i in range(order):
                vec[i] = state[16 - order + i] if j == 0 else state[8 * j - order + i]
            for i in range(8):
                vec[order + i] = ix[8 * j + i]
            for i in range(8):
                row = coefs[i]
                acc = sum(row[k] * vec[k] for k in range(order + 8))
                v = acc >> 11
                state[8 * j + i] = -32768 if v < -32768 else 32767 if v > 32767 else v
        out.extend(state)
    return out


def write_wav(path, samples, rate):
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes(struct.pack("<%dh" % len(samples), *samples))
