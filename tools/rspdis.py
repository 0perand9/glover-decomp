#!/usr/bin/env python3
"""Disassemble the ROM's RSP microcode into armips source that reassembles
byte-for-byte (notes/MICROCODE.md).

    python3 tools/rspdis.py baserom.z64 gspF3DEX_fifo > lib/ucode/src/gspF3DEX_fifo.s
    python3 tools/rspdis.py baserom.z64 --check     # every microcode, round trip

The decoder is this file's own (the RSP ISA is small); nothing is taken from
any other disassembly. Each microcode's layout -- where its text and data sit
in the ROM, and which IMEM address each block of text runs at -- is in
MICROCODES below, with the evidence for it in notes/MICROCODE.md.

Output conventions:
  * text addresses are SP addresses (0x04001080 for IMEM 0x080 ...), so a
    `j` assembles to the same 26-bit target the ROM has; labels carry the
    low 16 bits (L_1738, func_1FD4).
  * an overlay's labels carry its name (ovl1_L_1760): overlays share IMEM
    addresses, so a bare address would not be unique.
  * general registers are numbered ($1..$31; the RSP has no ABI), COP0
    registers by name, vector elements as armips spells them.
  * DMEM data is emitted as directives: strings as .ascii, zero runs as
    .fill, the rest as words.
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile

ROM_TO_VRAM = 0x800FF000  # main segment: vram = ROM + this
SP_BASE = 0x04000000  # IMEM 0x1000-0x1FFF is SP 0x04001000-0x04001FFF


# Each microcode: name, text [start, end) and data [start, end) as vram, the
# text blocks as (text offset, end offset, IMEM address, label prefix), and
# the DMEM jump tables. A table is (DMEM start, DMEM end): halfwords that are
# IMEM addresses in the resident image, emitted as labels. `dispatch` says how
# the code indexes them, which is what names the handlers (see names_for()).
GFX_CLASSES = ["dispatch_dma", None, "dispatch_immediate", "rdp_passthrough"]
# The F3D-family GBI numbers that are the same in every F3D-family GBI.
GBI_IMM = {0xBF: "cmd_G_TRI1", 0xBE: "cmd_G_CULLDL", 0xBD: "cmd_G_POPMTX",
           0xBC: "cmd_G_MOVEWORD", 0xBB: "cmd_G_TEXTURE",
           0xBA: "cmd_G_SETOTHERMODE_H", 0xB9: "cmd_G_SETOTHERMODE_L",
           0xB8: "cmd_G_ENDDL", 0xB7: "cmd_G_SETGEOMETRYMODE",
           0xB6: "cmd_G_CLEARGEOMETRYMODE", 0xB4: "cmd_G_RDPHALF_1",
           0xB3: "cmd_G_RDPHALF_2"}
GBI_DMA = {1: "cmd_G_MTX", 3: "cmd_G_MOVEMEM", 4: "cmd_G_VTX", 6: "cmd_G_DL"}
# Sprite2D reuses two immediate numbers (G_IMMFIRST-1, G_IMMFIRST-2).
S2D_IMM = {**GBI_IMM, 0xBE: "cmd_G_SPRITE2D_SCALEFLIP",
           0xBD: "cmd_G_SPRITE2D_DRAW"}
ABI = ["A_SPNOOP", "A_ADPCM", "A_CLEARBUFF", "A_ENVMIXER", "A_LOADBUFF",
       "A_RESAMPLE", "A_SAVEBUFF", "A_SEGMENT", "A_SETBUFF", "A_SETVOL",
       "A_DMEMMOVE", "A_LOADADPCM", "A_MIXER", "A_INTERLEAVE", "A_POLEF",
       "A_SETLOOP"]

MICROCODES = {
    # rspboot: loads the task's microcode into IMEM 0x080 and jumps to it.
    "rspboot": dict(
        text=(0x8011C720, 0x8011C7F0),
        data=None,
        blocks=[(0x0000, 0x00D0, 0x1000, "")],
        tables=[],
        # load_text: DMA the task's ucode (0xF80 bytes) to IMEM 0x080, run it.
        # load_data: DMA ucode_data (ucode_data_size bytes) to DMEM 0.
        # check_yield: if SP_STATUS signal 0 is set, stop with a break.
        names={0x1008: "load_text", 0x103C: "check_yield",
               0x108C: "load_data"},
    ),
    "gspF3DEX_fifo": dict(
        text=(0x801BC710, 0x801BDB40),
        data=(0x801F2640, 0x801F2E40),
        # The overlay table at DMEM 0x000: {u32 text offset, u16 size-1,
        # u16 IMEM address} x5. Entry 0 is the resident image rspboot loads.
        blocks=[
            (0x0000, 0x0F80, 0x1080, ""),
            (0x0F80, 0x1008, 0x1000, "ovl0_"),
            (0x1008, 0x1228, 0x1720, "ovl1_"),
            (0x1228, 0x13C0, 0x1720, "ovl2_"),
            (0x13C0, 0x1430, 0x1720, "ovl3_"),
        ],
        # lh $2,0xB8($1) by command class; lh $2,0xC0($2) for DMA commands
        # (cmd*2); lh $2,0x76($2) for immediates ((cmd*2)&0xFE). The two
        # command tables overlap: DMA n and immediate 0xA5+n share a slot.
        tables=[(0xB8, 0xF6)],
        dispatch=dict(classes=0xB8, dma=0xC0, imm=0x76, imm_names=GBI_IMM),
        # dma_start: $20 DMEM, $19 DRAM, $18 length-1, $17 > 0 writes.
        names={0x1FC4: "dma_wait", 0x1FD4: "dma_read", 0x1FD8: "dma_start"},
    ),
    "gspSprite2D": dict(
        text=(0x801BDB40, 0x801BE9E0),
        data=(0x801F2E40, 0x801F3640),
        blocks=[(0x0000, 0x0EA0, 0x1080, "")],
        # Same scheme at 0xBC / 0xC4 / 0x74.
        tables=[(0xBC, 0xF4)],
        dispatch=dict(classes=0xBC, dma=0xC4, imm=0x74, imm_names=S2D_IMM),
        # dma_segmented: a segmented address in $19 made physical through
        # the segment table at DMEM 0x160, then dma_start (as F3DEX's).
        names={0x1220: "dma_wait", 0x11D8: "dma_segmented",
               0x11F8: "dma_start"},
    ),
    "aspMain": dict(
        text=(0x801BE9E0, 0x801BF800),
        data=(0x801F3E00, 0x801F40C0),
        blocks=[(0x0000, 0x0E20, 0x1080, "")],
        # lh $2,0x10($2), $2 = command*2: the sixteen ABI commands.
        tables=[(0x10, 0x30)],
        audio=0x10,
        # both take $1 DMEM, $2 DRAM, $3 length-1, under SP_SEMAPHORE
        names={0x1184: "dma_read", 0x11B0: "dma_write"},
    ),
}

GPR = ["$zero"] + ["$%d" % i for i in range(1, 32)]
COP0 = [
    "sp_mem_addr", "sp_dram_addr", "sp_rd_len", "sp_wr_len",
    "sp_status", "sp_dma_full", "sp_dma_busy", "sp_semaphore",
    "dpc_start", "dpc_end", "dpc_current", "dpc_status",
    "dpc_clock", "dpc_bufbusy", "dpc_pipebusy", "dpc_tmem",
]
COP2_CTRL = ["$vco", "$vcc", "$vce"]

VU_OPS = {
    0x00: "vmulf", 0x01: "vmulu", 0x02: "vrndp", 0x03: "vmulq",
    0x04: "vmudl", 0x05: "vmudm", 0x06: "vmudn", 0x07: "vmudh",
    0x08: "vmacf", 0x09: "vmacu", 0x0A: "vrndn", 0x0B: "vmacq",
    0x0C: "vmadl", 0x0D: "vmadm", 0x0E: "vmadn", 0x0F: "vmadh",
    0x10: "vadd", 0x11: "vsub", 0x13: "vabs", 0x14: "vaddc", 0x15: "vsubc",
    0x1D: "vsar",
    0x20: "vlt", 0x21: "veq", 0x22: "vne", 0x23: "vge",
    0x24: "vcl", 0x25: "vch", 0x26: "vcr", 0x27: "vmrg",
    0x28: "vand", 0x29: "vnand", 0x2A: "vor", 0x2B: "vnor",
    0x2C: "vxor", 0x2D: "vnxor",
    0x30: "vrcp", 0x31: "vrcpl", 0x32: "vrcph", 0x33: "vmov",
    0x34: "vrsq", 0x35: "vrsql", 0x36: "vrsqh", 0x37: "vnop",
}
VU_SINGLE = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36}

# LWC2/SWC2 sub-opcodes and the scale of their 7-bit offset.
LWC2 = {0: ("lbv", 1), 1: ("lsv", 2), 2: ("llv", 4), 3: ("ldv", 8),
        4: ("lqv", 16), 5: ("lrv", 16), 6: ("lpv", 8), 7: ("luv", 8),
        8: ("lhv", 16), 9: ("lfv", 16), 11: ("ltv", 16)}
SWC2 = {0: ("sbv", 1), 1: ("ssv", 2), 2: ("slv", 4), 3: ("sdv", 8),
        4: ("sqv", 16), 5: ("srv", 16), 6: ("spv", 8), 7: ("suv", 8),
        8: ("shv", 16), 9: ("sfv", 16), 10: ("swv", 16), 11: ("stv", 16)}

SPECIAL = {0x08: "jr", 0x09: "jalr", 0x0D: "break",
           0x20: "add", 0x21: "addu", 0x22: "sub", 0x23: "subu",
           0x24: "and", 0x25: "or", 0x26: "xor", 0x27: "nor",
           0x2A: "slt", 0x2B: "sltu",
           0x00: "sll", 0x02: "srl", 0x03: "sra",
           0x04: "sllv", 0x06: "srlv", 0x07: "srav"}
IMM_OPS = {0x08: "addi", 0x09: "addiu", 0x0A: "slti", 0x0B: "sltiu",
           0x0C: "andi", 0x0D: "ori", 0x0E: "xori", 0x0F: "lui"}
MEM_OPS = {0x20: "lb", 0x21: "lh", 0x23: "lw", 0x24: "lbu", 0x25: "lhu",
           0x28: "sb", 0x29: "sh", 0x2B: "sw"}
BRANCH = {0x04: "beq", 0x05: "bne", 0x06: "blez", 0x07: "bgtz"}
REGIMM = {0x00: "bltz", 0x01: "bgez", 0x10: "bltzal", 0x11: "bgezal"}


def shex(v):
    return "-0x%X" % -v if v < 0 else "0x%X" % v


def s16(v):
    return v - 0x10000 if v & 0x8000 else v


def vu_elem(e):
    if e == 0:
        return ""
    if e == 1:
        return None
    if e < 4:
        return "[%dq]" % (e - 2)
    if e < 8:
        return "[%dh]" % (e - 4)
    return "[%d]" % (e - 8)


class Insn:
    """One decoded word: kind is 'op', 'branch' or 'jump'; text has a {T}
    placeholder for a branch or jump target, filled in once labels exist."""

    def __init__(self, text, kind="op", target=None, call=False):
        self.text, self.kind, self.target, self.call = text, kind, target, call


def decode(w, pc):
    """Decode one RSP word at SP address pc. Returns an Insn, or None for a
    word this decoder will not spell (emitted as .word)."""
    op = w >> 26
    rs, rt, rd = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    sa, fn = (w >> 6) & 31, w & 63
    imm = w & 0xFFFF
    if w == 0:
        return Insn("nop")
    if op == 0:
        name = SPECIAL.get(fn)
        if name is None:
            return None
        if fn in (0x00, 0x02, 0x03):
            if rs:
                return None
            return Insn("%s %s, %s, %d" % (name, GPR[rd], GPR[rt], sa))
        if fn in (0x04, 0x06, 0x07):
            if sa:
                return None
            return Insn("%s %s, %s, %s" % (name, GPR[rd], GPR[rt], GPR[rs]))
        if fn == 0x08:
            if rt or rd or sa:
                return None
            return Insn("jr %s" % GPR[rs])
        if fn == 0x09:
            # armips reads a two-operand jalr as (rs, rd); only the
            # one-operand form, which links $31, is spelled.
            if rt or sa or rd != 31:
                return None
            return Insn("jalr %s" % GPR[rs])
        if fn == 0x0D:
            code = (w >> 6) & 0xFFFFF
            return Insn("break %d" % code) if code < 0x400 else None
        if sa:
            return None
        return Insn("%s %s, %s, %s" % (name, GPR[rd], GPR[rs], GPR[rt]))
    if op == 1:
        name = REGIMM.get(rt)
        if name is None:
            return None
        return Insn("%s %s, {T}" % (name, GPR[rs]), "branch",
                    pc + 4 + (s16(imm) << 2))
    if op in (2, 3):
        tgt = ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        return Insn(("j" if op == 2 else "jal") + " {T}", "jump", tgt, op == 3)
    if op in BRANCH:
        tgt = pc + 4 + (s16(imm) << 2)
        name = BRANCH[op]
        if op in (6, 7):
            if rt:
                return None
            return Insn("%s %s, {T}" % (name, GPR[rs]), "branch", tgt)
        if op == 4 and rs == 0 and rt == 0:
            return Insn("b {T}", "branch", tgt)
        if rt == 0:
            return Insn("%s %s, {T}" % (name + "z", GPR[rs]), "branch", tgt)
        return Insn("%s %s, %s, {T}" % (name, GPR[rs], GPR[rt]), "branch", tgt)
    if op in IMM_OPS:
        name = IMM_OPS[op]
        if op == 0x0F:
            if rs:
                return None
            return Insn("lui %s, 0x%X" % (GPR[rt], imm))
        if op in (0x0C, 0x0D, 0x0E):
            return Insn("%s %s, %s, 0x%X" % (name, GPR[rt], GPR[rs], imm))
        return Insn("%s %s, %s, %s" % (name, GPR[rt], GPR[rs], shex(s16(imm))))
    if op in MEM_OPS:
        return Insn("%s %s, %s(%s)" % (MEM_OPS[op], GPR[rt], shex(s16(imm)),
                                       GPR[rs]))
    if op == 0x10:  # COP0
        if w & 0x7FF:
            return None
        if rs == 0:
            return Insn("mfc0 %s, %s" % (GPR[rt], COP0[rd & 15]))
        if rs == 4:
            return Insn("mtc0 %s, %s" % (GPR[rt], COP0[rd & 15]))
        return None
    if op == 0x12:  # COP2
        if w & (1 << 25):
            e = (w >> 21) & 15
            vt, vs, vd = (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31
            name = VU_OPS.get(fn)
            if name is None:
                return None
            if fn == 0x37:
                return Insn("vnop") if (w & 0x1FFFFC0) == 0 else None
            if fn in VU_SINGLE:
                # vd's element lives in the vs field. armips writes it as
                # element + 8 there, so only those encodings round-trip.
                if vs < 8 or e < 8:
                    return None
                return Insn("%s $v%d[%d], $v%d[%d]" % (name, vd, vs - 8, vt, e - 8))
            if fn == 0x1D:
                if e < 8:
                    return None
                return Insn("vsar $v%d, $v%d, $v%d[%d]" % (vd, vs, vt, e - 8))
            el = vu_elem(e)
            if el is None:
                return None
            return Insn("%s $v%d, $v%d, $v%d%s" % (name, vd, vs, vt, el))
        if w & 0x7F:
            return None
        el = (w >> 7) & 15
        if rs == 0:
            return Insn("mfc2 %s, $v%d[%d]" % (GPR[rt], rd, el))
        if rs == 4:
            return Insn("mtc2 %s, $v%d[%d]" % (GPR[rt], rd, el))
        if rs in (2, 6) and el == 0 and rd < 3:
            return Insn("%s %s, %s" % ("cfc2" if rs == 2 else "ctc2", GPR[rt],
                                       COP2_CTRL[rd]))
        return None
    if op in (0x32, 0x3A):
        table = LWC2 if op == 0x32 else SWC2
        sub = (w >> 11) & 31
        if sub not in table:
            return None
        name, scale = table[sub]
        el = (w >> 7) & 15
        off = w & 0x7F
        if off & 0x40:
            off -= 0x80
        return Insn("%s $v%d[%d], %s(%s)" % (name, rt, el, shex(off * scale),
                                             GPR[rs]))
    return None


def words(rom, vstart, vend):
    r = vstart - ROM_TO_VRAM
    return [struct.unpack(">I", rom[r + i:r + i + 4])[0]
            for i in range(0, vend - vstart, 4)]


def u16_at(rom, spec, dmem):
    r = spec["data"][0] - ROM_TO_VRAM + dmem
    return struct.unpack(">H", rom[r:r + 2])[0]


def names_for(rom, spec):
    """IMEM address -> name, for the handlers the DMEM tables dispatch to.
    A name is given only where exactly one named role lands on an address."""
    roles = {}

    def add(addr, name):
        roles.setdefault(addr, set()).add(name)

    d = spec.get("dispatch")
    if d:
        cls = [u16_at(rom, spec, d["classes"] + 2 * k) for k in range(4)]
        # the class of 0x40-0x7F does nothing: its entry is the head of the
        # command loop, which checks for a yield and fetches the next command
        add(cls[1], "next_command")
        for k, n in enumerate(GFX_CLASSES):
            if n:
                add(cls[k], n)
        for cmd, n in GBI_DMA.items():
            add(u16_at(rom, spec, d["dma"] + 2 * cmd), n)
        for cmd, n in d["imm_names"].items():
            add(u16_at(rom, spec, d["imm"] + ((cmd << 1) & 0xFE)), n)
        loop = cls[1]
        roles[loop] = {"next_command"}
    if "audio" in spec:
        for cmd, n in enumerate(ABI):
            add(u16_at(rom, spec, spec["audio"] + 2 * cmd), "cmd_" + n)
    return {a: next(iter(s)) for a, s in roles.items() if len(s) == 1}


# armips refuses a branch or jump in a delay slot; those few words stay .word.
def is_cti(ins):
    return ins is not None and (ins.kind in ("branch", "jump") or
                                ins.text.startswith(("jr ", "jalr ")))


class Text:
    """A microcode's text, decoded, with its labels."""

    def __init__(self, rom, spec):
        self.blocks = spec["blocks"]
        ts, te = spec["text"]
        ws = words(rom, ts, te)
        self.rows = []
        for (bo, be, imem, pfx) in self.blocks:
            rows = []
            for i in range(bo, be, 4):
                pc = SP_BASE + imem + (i - bo)
                w = ws[i // 4]
                rows.append([pc, w, decode(w, pc)])
            for k in range(1, len(rows)):
                if is_cti(rows[k - 1][2]) and is_cti(rows[k][2]):
                    rows[k][2] = None
            self.rows.append(rows)
        self.labels = {}  # (block, SP address) -> name
        named = names_for(rom, spec) if spec["data"] else {}
        # the resident image starts by jumping to its initialisation
        first = self.rows[0][0][2]
        if first is not None and first.kind == "jump" and not first.call:
            named[first.target - SP_BASE] = "init"
        named.update(spec.get("names", {}))
        for addr, n in named.items():
            self.labels[(0, SP_BASE + addr)] = n
        for k, rows in enumerate(self.rows):
            for row in rows:
                ins = row[2]
                if ins is not None and ins.kind in ("branch", "jump"):
                    key = self.label(ins.target, k, ins.call)
                    t = "0x%08X" % ins.target if key is None else "%d:%X" % key
                    row[2] = Insn(ins.text.replace("{T}", "{%s}" % t))

    def block_of(self, addr, cur):
        order = [cur] + [k for k in range(len(self.blocks)) if k != cur]
        for k in order:
            bo, be, imem, pfx = self.blocks[k]
            if imem <= addr - SP_BASE < imem + (be - bo):
                return k
        return None

    def label(self, addr, cur, call=False):
        k = self.block_of(addr, cur)
        if k is None or addr & 3:
            return None
        key = (k, addr)
        old = self.labels.get(key)
        if old is None or (call and old.startswith(self.blocks[k][3] + "L_")):
            self.labels[key] = "%s%s_%04X" % (self.blocks[k][3],
                                              "func" if call else "L", addr & 0xFFFF)
        return key

    def emit(self):
        out = []
        for k, ((bo, be, imem, pfx), rows) in enumerate(zip(self.blocks, self.rows)):
            what = "resident image" if k == 0 else "overlay %s" % pfx.rstrip("_")
            out.append("")
            out.append("; %s: text 0x%04X..0x%04X, runs at IMEM 0x%04X"
                       % (what, bo, be, imem))
            out.append(".headersize 0x%08X - orga()" % (SP_BASE + imem))
            for pc, w, ins in rows:
                lab = self.labels.get((k, pc))
                if lab:
                    out.append("%s:" % lab)
                if ins is None:
                    out.append("    .word 0x%08X" % w)
                    continue
                t = ins.text
                if "{" in t:
                    a, rest = t.split("{", 1)
                    op, b = rest.split("}", 1)
                    if not op.startswith("0x"):
                        kb, addr = op.split(":")
                        op = self.labels[(int(kb), int(addr, 16))]
                    t = a + op + b
                out.append("    " + t)
        return out


def printable(b):
    return 0x20 <= b < 0x7F and b != 0x22 and b != 0x5C


def gen_data(rom, spec, text):
    ds, de = spec["data"]
    d = rom[ds - ROM_TO_VRAM:de - ROM_TO_VRAM]
    tables = {}
    for a, b in spec["tables"]:
        for o in range(a, b, 2):
            tables[o] = text.label(SP_BASE + struct.unpack(">H", d[o:o + 2])[0], 0)
    out = ["", ".headersize 0x%08X - orga()" % SP_BASE]
    i = 0
    n = len(d)
    in_table = False
    while i < n:
        if i in tables:
            if not in_table:
                out.append("; jump table: IMEM addresses of handlers")
                in_table = True
            out.append("    .halfword %s  ; DMEM 0x%03X" % (text.labels[tables[i]], i))
            i += 2
            continue
        in_table = False
        nxt = min([t for t in tables if t > i] + [n])
        # a string: eight or more printable bytes
        j = i
        while j < nxt and printable(d[j]):
            j += 1
        if j - i >= 8:
            out.append('    .ascii "%s"  ; DMEM 0x%03X' % (d[i:j].decode(), i))
            i = j
            continue
        if i % 4 == 0:
            j = i
            while j < nxt and d[j] == 0:
                j += 1
            run = (j - i) & ~3 if j < n else j - i
            if run >= 16:
                out.append("    .fill 0x%X  ; DMEM 0x%03X" % (run, i))
                i += run
                continue
        if i % 4 == 0 and i + 4 <= nxt:
            ws = []
            k = i
            while k + 4 <= nxt and len(ws) < 4:
                if ws and k + 8 <= nxt and all(printable(x) for x in d[k:k + 8]):
                    break
                if ws and k + 16 <= nxt and not any(d[k:k + 16]):
                    break
                ws.append(struct.unpack(">I", d[k:k + 4])[0])
                k += 4
            out.append("    .word %s  ; DMEM 0x%03X" %
                       (", ".join("0x%08X" % x for x in ws), i))
            i = k
            continue
        if i % 2 == 0 and i + 2 <= nxt:
            out.append("    .halfword 0x%04X  ; DMEM 0x%03X" %
                       (struct.unpack(">H", d[i:i + 2])[0], i))
            i += 2
            continue
        out.append("    .byte 0x%02X  ; DMEM 0x%03X" % (d[i], i))
        i += 1
    return out


def generate(rom, name):
    spec = MICROCODES[name]
    ts, te = spec["text"]
    text = Text(rom, spec)
    data = gen_data(rom, spec, text) if spec["data"] else []
    body = text.emit()
    if spec["data"]:
        ds, de = spec["data"]
        where = ("; text 0x%X bytes at vram 0x%08X, data 0x%X bytes at 0x%08X."
                 % (te - ts, ts, de - ds, ds))
    else:
        where = "; text 0x%X bytes at vram 0x%08X; no data." % (te - ts, ts)
    head = [
        "; %s -- RSP microcode, generated from the ROM by tools/rspdis.py." % name,
        "; notes/MICROCODE.md has what it is and how it was identified.",
        where,
        "; armips writes TEXT_BIN and DATA_BIN (see the Makefile).",
        "",
        ".rsp",
        "",
        ".create TEXT_BIN, 0",
    ]
    # rspboot has no data; its DATA_BIN is written empty so that every
    # microcode builds the same way
    tail = [".close", "", ".create DATA_BIN, 0"]
    return "\n".join(head + body + tail + data + [".close", ""])


def assemble(src_text, workdir):
    s = os.path.join(workdir, "u.s")
    with open(s, "w") as f:
        f.write(src_text)
    t, d = os.path.join(workdir, "t.bin"), os.path.join(workdir, "d.bin")
    r = subprocess.run(["armips", "-strequ", "TEXT_BIN", t, "-strequ", "DATA_BIN",
                        d, s], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return open(t, "rb").read(), (open(d, "rb").read() if os.path.exists(d) else b"")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("rom")
    ap.add_argument("name", nargs="?")
    ap.add_argument("--check", action="store_true",
                    help="assemble the generated source and compare with the ROM")
    a = ap.parse_args()
    rom = open(a.rom, "rb").read()
    if not a.check:
        sys.stdout.write(generate(rom, a.name))
        return
    bad = 0
    for name in ([a.name] if a.name else MICROCODES):
        spec = MICROCODES[name]
        with tempfile.TemporaryDirectory() as tmp:
            t, d = assemble(generate(rom, name), tmp)
        ts, te = spec["text"]
        ds, de = spec["data"] or (0, 0)
        want_t = rom[ts - ROM_TO_VRAM:te - ROM_TO_VRAM]
        want_d = rom[ds - ROM_TO_VRAM:de - ROM_TO_VRAM] if de else b""
        for what, got, want, base in (("text", t, want_t, ts), ("data", d, want_d, ds)):
            if got == want:
                print("%s %s: identical (0x%X bytes)" % (name, what, len(want)))
                continue
            bad += 1
            print("%s %s: DIFFERS (got 0x%X bytes, want 0x%X)" % (name, what, len(got), len(want)))
            for i in range(0, min(len(got), len(want)), 4):
                if got[i:i + 4] != want[i:i + 4]:
                    print("   +0x%04X (vram %08X): %s want %s" % (
                        i, base + i, got[i:i + 4].hex(), want[i:i + 4].hex()))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
