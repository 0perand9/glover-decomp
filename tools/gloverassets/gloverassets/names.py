"""Recovering names from ids.

Textures and objects are looked up by a CRC of their file name (func_80139CA0,
src/code_80139C40.c: CRC-32 polynomial 0x04C11DB7, MSB first, initial value
0, no final xor). The ROM keeps few names, but every printable run in it and
in the unpacked files is a candidate, and a candidate whose CRC equals an id
is that file's name.
"""
import re

_TABLE = []
for _i in range(256):
    _c = _i << 24
    for _ in range(8):
        _c = ((_c << 1) ^ 0x04C11DB7) & 0xFFFFFFFF if _c & 0x80000000 else (_c << 1) & 0xFFFFFFFF
    _TABLE.append(_c)


def crc(name):
    if isinstance(name, str):
        name = name.encode("latin-1")
    c = 0
    for b in name:
        c = ((c << 8) & 0xFFFFFFFF) ^ _TABLE[(c >> 24) ^ b]
    return c


_RUN = re.compile(rb"[\x21-\x7e]{3,}")
_FILE = re.compile(rb"[A-Za-z0-9_\-]+\.[A-Za-z0-9]{2,3}")


class NameBook:
    def __init__(self):
        self.names = {}

    def add_strings(self, blob):
        for m in _RUN.finditer(blob):
            run = m.group(0)
            for s in [run] + _FILE.findall(run):
                for v in (s, s.lower()):
                    self.names.setdefault(crc(v), v.decode("latin-1"))

    def get(self, ident):
        return self.names.get(ident)


def stem(name):
    """A name as a file-name fragment: no extension, safe characters."""
    base = name.rsplit(".", 1)[0] if "." in name else name
    return re.sub(r"[^A-Za-z0-9_\-]+", "_", base).strip("_") or "unnamed"
