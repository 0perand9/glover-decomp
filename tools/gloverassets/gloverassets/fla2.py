"""FLA2: the game's LZSS container.

    "FLA2"  u32 unpacked size, LITTLE-endian  stream...

Decoder: func_8012C3BC (src/code_8012C2B0.c). One flag byte per eight items,
MSB first, a set bit meaning a back-reference; a reference is two bytes
DDDDLLLL DDDDDDDD, distance 1..0xFFF into a 4 KB ring that starts zeroed,
length (L + 2). A reference whose first byte is zero ends the stream.

Encoder: not in the ROM. Recovered by matching all 76 compressed files:
  * greedy, longest match first, lengths 3..17 (no 2-byte references);
  * on equal length the NEAREST source wins;
  * sources never reach in front of the data (the zeroed ring is not used);
  * the terminator gets its own flag byte of 0xFF when it starts a group,
    otherwise it is one more set bit and the rest of the byte stays clear.
compress() reproduces every file in the ROM byte for byte.
"""
import struct

MAGIC = b"FLA2"
WINDOW = 0x1000
MIN_MATCH = 3
MAX_MATCH = 17


def is_fla2(blob, offset=0):
    return blob[offset:offset + 4] == MAGIC


def unpacked_size(blob, offset=0):
    return struct.unpack_from("<I", blob, offset + 4)[0]


def decompress_stream(src, pos=0):
    """Decode one LZSS stream. Returns (data, position after the terminator)."""
    hist = bytearray(WINDOW)
    while True:
        flags = src[pos]
        pos += 1
        for _ in range(8):
            if flags & 0x80:
                b = src[pos]
                if b == 0:
                    return bytes(hist[WINDOW:]), pos + 1
                dist = ((b & 0xF0) << 4) | src[pos + 1]
                length = (b & 0x0F) + 2
                pos += 2
                start = len(hist) - (dist if dist else WINDOW)
                if start + length <= len(hist):
                    hist += hist[start:start + length]
                else:
                    for i in range(length):
                        hist.append(hist[start + i])
            else:
                hist.append(src[pos])
                pos += 1
            flags = (flags << 1) & 0xFF


def decompress(blob, offset=0):
    """Unpack the FLA2 file at blob[offset:]. Returns (data, packed length)."""
    if not is_fla2(blob, offset):
        raise ValueError("not an FLA2 file at 0x%X" % offset)
    size = unpacked_size(blob, offset)
    data, end = decompress_stream(blob, offset + 8)
    if len(data) != size:
        raise ValueError("FLA2 at 0x%X unpacked to %d bytes, header says %d"
                         % (offset, len(data), size))
    return data, end - offset


def compress_stream(data):
    data = bytes(data)
    n = len(data)
    out = bytearray()
    flagpos = 0
    bit = 8
    p = 0
    rfind = data.rfind
    while p < n:
        if bit == 8:
            flagpos = len(out)
            out.append(0)
            bit = 0
        length = 0
        src = -1
        if p + MIN_MATCH <= n:
            lo = p - (WINDOW - 1)
            if lo < 0:
                lo = 0
            src = rfind(data[p:p + MIN_MATCH], lo, p + MIN_MATCH - 1)
            if src >= 0:
                length = MIN_MATCH
                limit = min(MAX_MATCH, n - p)
                while length < limit:
                    if data[src + length] == data[p + length]:
                        length += 1
                        continue
                    # The nearest source of length+1, if any; the search end
                    # p+length lets it overlap the bytes being encoded.
                    s2 = rfind(data[p:p + length + 1], lo, p + length)
                    if s2 < 0:
                        break
                    src = s2
                    length += 1
        if length >= MIN_MATCH:
            dist = p - src
            out[flagpos] |= 0x80 >> bit
            out.append(((dist >> 4) & 0xF0) | (length - 2))
            out.append(dist & 0xFF)
            p += length
        else:
            out.append(data[p])
            p += 1
        bit += 1
    if bit == 8:
        out.append(0xFF)
    else:
        out[flagpos] |= 0x80 >> bit
    out.append(0)
    return bytes(out)


def compress(data):
    """Build a complete FLA2 file, exactly as the original tool did."""
    return MAGIC + struct.pack("<I", len(data)) + compress_stream(data)
