#!/usr/bin/env python3
"""
Check every object boundary declared in glover.yaml against the ROM.

The yaml's addresses are hand-entered claims about where one object ends and
the next begins. They are the most expensive kind of thing to get wrong -- a
bad boundary does not fail the build, it makes a function's correct source
spelling impossible, and the next person spends a session fighting a
contradiction instead of a codegen problem. This turns each claim into a
checked fact.

Three oracles, in descending strength (see notes/TU_MAP.md):

  PAD     a run of zero words immediately before the boundary, ending on a
          16-byte line. The previous object did not end 16-aligned, so the
          linker padded it. This is proof.
  FLUSH   16-aligned, but the preceding word is real code. The previous object
          happened to end on the line, so no pad exists and the boundary is
          indistinguishable from an interior function. About a 78% bet -- of
          74 starts measured in the library region, 43 were padded, 13 were
          non-aligned interiors, and 18 were aligned-but-unpadded of which
          roughly 14 are real.
  UNALIGNED  not 16-aligned. Object starts are 16-aligned 16 for 16 across
          every record-confirmed boundary, so this cannot be an object start.

Exit status is 1 if any boundary is UNALIGNED, else 0. FLUSH is reported, not
failed: plenty are real, and the point is that they are visible.

    tools/check_boundaries.py            # all boundaries
    tools/check_boundaries.py --flush    # only the bets
"""
import re
import struct
import sys

BASE_VRAM = 0x80100000
BASE_ROM = 0x1000

GREEN = "\033[32m"; YELLOW = "\033[33m"; RED = "\033[31m"; DIM = "\033[2m"; OFF = "\033[0m"


def segments(path="glover.yaml"):
    out = []
    for line in open(path):
        m = re.match(r"\s*- \[(0x[0-9A-Fa-f]+), ([.\w]+), ([\w/]+)\]", line)
        if m:
            out.append((int(m.group(1), 16), m.group(2), m.group(3)))
    return sorted(out)


JR_RA = 0x03E00008


def fill_before(rom, off):
    """A pad does not have to be zeros.

    If the last thing before a boundary is a complete function end -- "jr $ra"
    followed by its delay slot -- then whatever words sit between that slot and
    the boundary are FILL, and fill only exists at an object's end. That proves
    the boundary exactly as a run of zero words does.

    Returns the list of fill words, or None if no function end is in reach.
    Searched only 4 words back: a longer gap would be data, not alignment.
    """
    for k in range(2, 6):
        if off - 4 * k < 0:
            break
        if struct.unpack(">I", rom[off - 4 * k:off - 4 * (k - 1)])[0] == JR_RA:
            n = k - 2                      # words after the delay slot
            return [struct.unpack(">I", rom[off - 4 * (n - i):
                                            off - 4 * (n - i - 1)])[0]
                    for i in range(n)]
    return None


def is_branch_or_jump(w):
    """True if W is a MIPS branch or jump, i.e. the word after it is a delay
    slot. Used to tell a one-word PAD from a "jr $ra" + nop function tail:
    both are a single zero word before the boundary, but only one is padding.
    """
    op = w >> 26
    if op in (2, 3):                       # j, jal
        return True
    if op in (1, 4, 5, 6, 7, 20, 21, 22, 23):   # regimm, beq/bne/blez/bgtz, +likely
        return True
    if op == 0x11 and ((w >> 21) & 0x1F) == 8:  # COP1 bc1t/bc1f
        return True
    if op == 0 and (w & 0x3F) in (8, 9):   # jr, jalr
        return True
    return False


def main():
    only_flush = "--flush" in sys.argv
    rom = open("baserom.z64", "rb").read()
    segs = segments()

    # Only .text-hosted OBJECT STARTS are checkable this way. Two kinds of
    # segment are not object starts and must not be flagged:
    #   - a rodata run's head, decided by the stamp/ordering oracles rather
    #     than by code padding;
    #   - a "main*" asm segment, which resumes the still-unclaimed pool where
    #     a carved object ended. Those legitimately begin mid-line, directly
    #     after the previous object's last instruction.
    # Flagging either would make this tool cry wolf, and a check people learn
    # to ignore is worse than no check.
    def is_object_start(kind, name):
        if name.startswith("pad_"):
            return False
        if kind == "c":
            return True
        return kind == "asm" and not re.match(r"main|entry|boot", name)
    pad = flush = bad = skipped = 0
    print(f"{'segment':<34} {'vram':>10}  verdict")
    print("-" * 62)
    for off, kind, name in segs:
        if not is_object_start(kind, name):
            skipped += 1
            continue
        vram = BASE_VRAM + off - BASE_ROM
        if off < 4 or off + 4 > len(rom):
            skipped += 1
            continue
        prev = struct.unpack(">I", rom[off - 4:off])[0]
        if vram % 16:
            bad += 1
            verdict = f"{RED}UNALIGNED{OFF}  cannot be an object start"
        elif prev == 0:
            n = 1
            while off - 4 * (n + 1) >= 0 and struct.unpack(
                    ">I", rom[off - 4 * (n + 1):off - 4 * n])[0] == 0:
                n += 1
            # A SINGLE zero word is only padding if it is not a delay slot.
            # "jr $ra" followed by its nop is the ordinary tail of a leaf
            # function, and it looks identical to one word of padding unless
            # the word before it is checked. 0x801D0AB0 was reported as a
            # one-word pad proof on exactly this mistake -- the zero word is
            # pigetcmdq.c's jr $ra delay slot, so the seam there is a bet.
            prev2 = (struct.unpack(">I", rom[off - 8:off - 4])[0]
                     if n == 1 and off >= 8 else None)
            if prev2 is not None and is_branch_or_jump(prev2):
                flush += 1
                verdict = (f"{YELLOW}SLOT{OFF}       lone zero word is "
                           f"{prev2:08X}'s delay slot, not padding -- bet")
            else:
                pad += 1
                if only_flush:
                    continue
                verdict = (f"{GREEN}PAD{OFF}        {n} zero word(s) "
                           f"before it -- proof")
        else:
            words = fill_before(rom, off)
            if words:
                pad += 1
                if only_flush:
                    continue
                raw = b"".join(struct.pack(">I", w) for w in words)
                txt = "".join(chr(c) if 32 <= c < 127 else "." for c in raw)
                verdict = (f"{GREEN}FILL{OFF}       {len(words)} word(s) of "
                           f"non-zero fill after a jr $ra -- proof |{txt}|")
            else:
                flush += 1
                verdict = (f"{YELLOW}FLUSH{OFF}      prev word {prev:08X} "
                           f"is code -- ~78% bet")
        print(f"{name:<34} {vram:#010x}  {verdict}")

    print("-" * 62)
    print(f"  {GREEN}{pad} pad-proved{OFF}   {YELLOW}{flush} flush bets{OFF}   "
          f"{RED}{bad} unaligned{OFF}   {DIM}{skipped} not checkable this way{OFF}")
    if bad:
        print(f"\n{RED}An unaligned boundary is not an object start.{OFF} Either the "
              f"address is wrong or\nthe segment is an interior split, which "
              f"splat accepts silently.")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
