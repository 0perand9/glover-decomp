"""A minimal libretro frontend over ctypes, for headless, frame-stepped runs
of mupen64plus-next with the angrylion software RDP.

One retro_run() is one vertical interrupt (the core returns to the
frontend from new_vi()). RDRAM is the core's own array, read in place; the
core keeps it as host-endian 32-bit words, so `rdram_be()` swaps it into the
console's byte order.

The core reads its ROM database (mupen64plus.ini, keyed by the ROM's MD5)
from <system dir>/Mupen64plus/. `Core` writes that file itself, with one
entry for the loaded ROM's MD5 and fixed settings, and makes it read-only so
retro_init's copy of the built-in database cannot replace it: the reference
ROM and any rebuilt ROM run under identical settings, whatever their hash.
"""

import array
import ctypes as C
import hashlib
import os
import struct

RETRO_ENVIRONMENT_EXPERIMENTAL = 0x10000

ENV_GET_CAN_DUPE = 3
ENV_SET_MESSAGE = 6
ENV_SHUTDOWN = 7
ENV_SET_PERFORMANCE_LEVEL = 8
ENV_GET_SYSTEM_DIRECTORY = 9
ENV_SET_PIXEL_FORMAT = 10
ENV_SET_INPUT_DESCRIPTORS = 11
ENV_SET_HW_RENDER = 14
ENV_GET_VARIABLE = 15
ENV_SET_VARIABLES = 16
ENV_GET_VARIABLE_UPDATE = 17
ENV_GET_RUMBLE_INTERFACE = 23
ENV_GET_LOG_INTERFACE = 27
ENV_GET_SAVE_DIRECTORY = 31
ENV_GET_INPUT_BITMASKS = 51
ENV_GET_CORE_OPTIONS_VERSION = 52

RETRO_DEVICE_JOYPAD = 1
RETRO_DEVICE_ANALOG = 5
RETRO_DEVICE_ID_JOYPAD_MASK = 256
RETRO_MEMORY_SYSTEM_RAM = 2

# N64 controller bits (OSContPad.button) -> RetroPad ids, as the core's
# default mapping (emulate_game_controller_via_libretro.c, alternate_mapping
# off, C buttons on the right stick).
N64_A, N64_B, N64_Z, N64_START = 0x8000, 0x4000, 0x2000, 0x1000
N64_DUP, N64_DDOWN, N64_DLEFT, N64_DRIGHT = 0x0800, 0x0400, 0x0200, 0x0100
N64_L, N64_R = 0x0020, 0x0010
N64_CUP, N64_CDOWN, N64_CLEFT, N64_CRIGHT = 0x0008, 0x0004, 0x0002, 0x0001
_RETRO = {"B": 0, "Y": 1, "SELECT": 2, "START": 3, "UP": 4, "DOWN": 5, "LEFT": 6, "RIGHT": 7,
          "A": 8, "X": 9, "L": 10, "R": 11, "L2": 12, "R2": 13}
_N64_TO_RETRO = [(N64_A, "B"), (N64_B, "Y"), (N64_Z, "L2"), (N64_START, "START"),
                 (N64_DUP, "UP"), (N64_DDOWN, "DOWN"), (N64_DLEFT, "LEFT"), (N64_DRIGHT, "RIGHT"),
                 (N64_L, "L"), (N64_R, "R")]

# Options forced on the core. Everything else keeps the core's default (and
# the defaults are recorded with each reference, see Core.options).
OPTIONS = {
    "mupen64plus-rdp-plugin": "angrylion",
    "mupen64plus-rsp-plugin": "cxd4",
    "mupen64plus-cpucore": "dynamic_recompiler",
    "mupen64plus-angrylion-sync": "High",
    "mupen64plus-angrylion-multithread": "1",
    "mupen64plus-angrylion-vioverlay": "Unfiltered",
    "mupen64plus-angrylion-overscan": "disabled",
    "mupen64plus-pak1": "none", "mupen64plus-pak2": "none",
    "mupen64plus-pak3": "none", "mupen64plus-pak4": "none",
    "mupen64plus-CountPerOp": "0",
    "mupen64plus-Framerate": "Original",
    "mupen64plus-ForceDisableExtraMem": "False",
    "mupen64plus-alt-map": "False",
    "mupen64plus-astick-deadzone": "0",
    "mupen64plus-astick-sensitivity": "100",
}

# The ROM database entry every ROM is given: the one the built-in database
# has for "Glover (U) [!]" (md5 87AA5740DFF79291EE97832DA1F86205).
ROMDB_ENTRY = "GoodName=Glover (U) [!]\nPlayers=1\nSaveType=Eeprom 4KB\n"


class GameInfo(C.Structure):
    _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]


class Variable(C.Structure):
    _fields_ = [("key", C.c_char_p), ("value", C.c_void_p)]


ENV_CB = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)
VIDEO_CB = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
AUDIO_CB = C.CFUNCTYPE(None, C.c_int16, C.c_int16)
AUDIO_BATCH_CB = C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)
INPUT_POLL_CB = C.CFUNCTYPE(None)
INPUT_STATE_CB = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)
LOG_CB = C.CFUNCTYPE(None, C.c_int, C.c_char_p)
RUMBLE_CB = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_int, C.c_uint16)


class Core:
    """One loaded game. Only one per process: libretro cores are global."""

    def __init__(self, core_path, rom_path, workdir, verbose=False):
        self.verbose = verbose
        self.rom = open(rom_path, "rb").read()
        self.md5 = hashlib.md5(self.rom).hexdigest().upper()
        self.sysdir = os.path.join(workdir, "system")
        self.savedir = os.path.join(workdir, "save")
        os.makedirs(os.path.join(self.sysdir, "Mupen64plus"), exist_ok=True)
        os.makedirs(self.savedir, exist_ok=True)
        ini = os.path.join(self.sysdir, "Mupen64plus", "mupen64plus.ini")
        if os.path.exists(ini):
            os.chmod(ini, 0o644)
        crc1, crc2 = struct.unpack_from(">II", self.rom, 0x10)
        with open(ini, "w") as f:
            f.write("[%s]\n%sCRC=%08X %08X\n\n" % (self.md5, ROMDB_ENTRY, crc1, crc2))
        os.chmod(ini, 0o444)

        self.keep = []
        self.options = {}          # every option the core declared: key -> value used
        self.pad = 0               # N64 button bits for port 0
        self.stick = (0, 0)        # N64 stick x, y (-80..80)
        self.frame_ptr = None
        self.frame_geom = (0, 0, 0)
        self.frames_drawn = 0

        self.lib = C.CDLL(core_path)
        L = self.lib
        L.retro_get_memory_data.restype = C.c_void_p
        L.retro_get_memory_size.restype = C.c_size_t
        L.retro_load_game.restype = C.c_bool
        L.retro_load_game.argtypes = [C.POINTER(GameInfo)]

        self._env = ENV_CB(self._environment)
        self._video = VIDEO_CB(self._video_refresh)
        self._audio = AUDIO_CB(lambda l, r: None)
        self._audio_batch = AUDIO_BATCH_CB(lambda d, n: n)
        self._poll = INPUT_POLL_CB(lambda: None)
        self._state = INPUT_STATE_CB(self._input_state)
        self._log = LOG_CB(self._log_cb)
        self._rumble = RUMBLE_CB(lambda p, e, s: True)

        L.retro_set_environment(self._env)
        L.retro_set_video_refresh(self._video)
        L.retro_set_audio_sample(self._audio)
        L.retro_set_audio_sample_batch(self._audio_batch)
        L.retro_set_input_poll(self._poll)
        L.retro_set_input_state(self._state)
        L.retro_init()

        self._rombuf = C.create_string_buffer(self.rom, len(self.rom))
        info = GameInfo(os.path.abspath(rom_path).encode(), C.cast(self._rombuf, C.c_void_p), len(self.rom), None)
        if not L.retro_load_game(C.byref(info)):
            raise RuntimeError("retro_load_game failed")
        L.retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD)
        for port in (1, 2, 3):
            L.retro_set_controller_port_device(port, 0)
        self.ram_size = L.retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)
        self.vi = 0
        self.run()     # RDRAM is allocated when the emulation thread first starts
        self.ram_ptr = L.retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)

    # ------------------------------------------------------------ callbacks

    def _cstr(self, s):
        b = C.create_string_buffer(s.encode())
        self.keep.append(b)
        return C.cast(b, C.c_void_p).value

    def _environment(self, cmd, data):
        cmd &= 0xFFFF
        if cmd == ENV_GET_CAN_DUPE:
            C.cast(data, C.POINTER(C.c_bool))[0] = True
            return True
        if cmd in (ENV_GET_SYSTEM_DIRECTORY, ENV_GET_SAVE_DIRECTORY):
            d = self.sysdir if cmd == ENV_GET_SYSTEM_DIRECTORY else self.savedir
            C.cast(data, C.POINTER(C.c_void_p))[0] = self._cstr(d)
            return True
        if cmd == ENV_SET_PIXEL_FORMAT:
            return C.cast(data, C.POINTER(C.c_uint))[0] == 1   # XRGB8888 only
        if cmd == ENV_SET_HW_RENDER:
            return False
        if cmd == ENV_GET_CORE_OPTIONS_VERSION:
            C.cast(data, C.POINTER(C.c_uint))[0] = 0
            return True
        if cmd == ENV_SET_VARIABLES:
            v = C.cast(data, C.POINTER(Variable))
            i = 0
            while v[i].key:
                key = v[i].key.decode()
                desc = C.cast(v[i].value, C.c_char_p).value.decode(errors="replace")
                choices = desc.split("; ", 1)[1].split("|") if "; " in desc else [""]
                self.options[key] = OPTIONS.get(key, choices[0])
                i += 1
            unknown = set(OPTIONS) - set(self.options)
            if unknown:
                raise RuntimeError("core does not declare options %s" % sorted(unknown))
            return True
        if cmd == ENV_GET_VARIABLE:
            v = C.cast(data, C.POINTER(Variable))[0]
            key = v.key.decode()
            val = self.options.get(key, OPTIONS.get(key))
            if val is None:
                return False
            C.cast(data, C.POINTER(Variable))[0].value = self._cstr(val)
            return True
        if cmd == ENV_GET_VARIABLE_UPDATE:
            C.cast(data, C.POINTER(C.c_bool))[0] = False
            return True
        if cmd == ENV_GET_LOG_INTERFACE:
            C.cast(data, C.POINTER(C.c_void_p))[0] = C.cast(self._log, C.c_void_p).value
            return True
        if cmd == ENV_GET_RUMBLE_INTERFACE:
            C.cast(data, C.POINTER(C.c_void_p))[0] = C.cast(self._rumble, C.c_void_p).value
            return True
        if cmd == ENV_GET_INPUT_BITMASKS:
            return True
        if cmd in (ENV_SET_MESSAGE, ENV_SET_PERFORMANCE_LEVEL, ENV_SET_INPUT_DESCRIPTORS):
            return True
        return False

    def _log_cb(self, level, msg):
        if self.verbose or level >= 3:
            print("[core]", msg.decode(errors="replace").rstrip())

    def _video_refresh(self, data, w, h, pitch):
        if data:
            self.frame_ptr = data
            self.frame_geom = (w, h, pitch)
            self.frames_drawn += 1

    def _input_state(self, port, device, index, ident):
        if port != 0:
            return 0
        if device == RETRO_DEVICE_JOYPAD:
            mask = 0
            for bit, name in _N64_TO_RETRO:
                if self.pad & bit:
                    mask |= 1 << _RETRO[name]
            if ident == RETRO_DEVICE_ID_JOYPAD_MASK:
                return mask
            return (mask >> ident) & 1
        if device == RETRO_DEVICE_ANALOG:
            if index == 0:     # left stick: the N64 stick, -80..80 -> -32768..32767
                x, y = self.stick
                v = x if ident == 0 else -y
                return max(-32768, min(32767, int(round(v * 32767 / 80))))
            if index == 1:     # right stick: the C buttons
                if ident == 0:
                    return -32767 if self.pad & N64_CRIGHT else 32767 if self.pad & N64_CLEFT else 0
                return -32767 if self.pad & N64_CUP else 32767 if self.pad & N64_CDOWN else 0
        return 0

    # --------------------------------------------------------------- driving

    def run(self):
        self.lib.retro_run()
        self.vi += 1

    def rdram_raw(self, start=0, size=None):
        """Host-order bytes of RDRAM [start, start+size), start/size multiples of 4."""
        if size is None:
            size = self.ram_size - start
        return C.string_at(self.ram_ptr + start, size)

    def rdram_be(self, start=0, size=None):
        a = array.array("I", self.rdram_raw(start, size))
        a.byteswap()
        return a.tobytes()

    def read32(self, addr):
        off = addr & 0x7FFFFF
        return C.cast(self.ram_ptr + (off & ~3), C.POINTER(C.c_uint32))[0]

    def write32(self, addr, value):
        off = addr & 0x7FFFFF
        C.cast(self.ram_ptr + (off & ~3), C.POINTER(C.c_uint32))[0] = value & 0xFFFFFFFF

    def read(self, addr, n):
        """Console-order bytes at a KSEG0 address (any alignment)."""
        off = addr & 0x7FFFFF
        a0 = off & ~3
        a1 = (off + n + 3) & ~3
        return self.rdram_be(a0, a1 - a0)[off - a0:off - a0 + n]

    def write(self, addr, data):
        """Write console-order bytes at a KSEG0 address."""
        off = addr & 0x7FFFFF
        a0 = off & ~3
        a1 = (off + len(data) + 3) & ~3
        buf = bytearray(self.rdram_be(a0, a1 - a0))
        buf[off - a0:off - a0 + len(data)] = data
        a = array.array("I", bytes(buf))
        a.byteswap()
        C.memmove(self.ram_ptr + a0, a.tobytes(), len(buf))

    def frame(self):
        """(width, height, XRGB8888 rows with the pitch removed) of the last drawn frame."""
        if not self.frame_ptr:
            return None
        w, h, pitch = self.frame_geom
        raw = C.string_at(self.frame_ptr, h * pitch)
        if pitch == w * 4:
            return w, h, raw
        return w, h, b"".join(raw[y * pitch:y * pitch + w * 4] for y in range(h))
