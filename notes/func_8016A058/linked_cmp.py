"""linked_cmp.py -- the three-way comparison linked.sh ends with.

usage: linked_cmp.py <baserom> <linked.z64> <linked.elf> <standalone dir>
                     <text pad bytes> <pool pad bytes>

Part 1, ROM vs the linked build, every differing byte put in exactly one of
  TEXT   func_8016A058's own code      vram 0x8016A058..0x80171924
  POOL   its literal pool/jump tables  vram 0x80107B90..0x801081DC
  ELSE   anything else in the image -- must be empty
Part 2, the linked build vs the standalone build (bytes.sh's link) of the same
source: the function's code and its pool, word for word.  Any row here is a
way the real translation unit changes what the harness measures.

All counts are POSITIONAL (word i against word i), not LCS-aligned like
./w score, so a one-word length difference ahead of the tail shows up as every
absolute `j` behind it.  The point of this file is identity, not progress.
"""
import os
import subprocess
import sys

import rabbitizer

VBASE = 0x800FF000                      # main segment: vram = rom offset + this
F_LO, F_HI = 0x8016A058, 0x80171924     # the function
P_LO, P_HI = 0x80107B90, 0x801081DC     # its pool
NEXT_FN, NEXT_LIT, PREV_LIT = "func_80171924", "D_801081DC", "D_80107B8C"


def words(b):
    return [int.from_bytes(b[i:i + 4], "big") for i in range(0, len(b) - len(b) % 4, 4)]


def dis(w, vram):
    return rabbitizer.Instruction(w, vram=vram).disassemble()


def ranges(a, b):
    """maximal runs of differing bytes, as (start, end)"""
    out, i, n = [], 0, min(len(a), len(b))
    if a == b:
        return out
    # chunked scan: 8 MB of mostly-equal bytes
    step = 4096
    for base in range(0, n, step):
        if a[base:base + step] == b[base:base + step]:
            continue
        for i in range(base, min(base + step, n)):
            if a[i] != b[i]:
                if out and out[-1][1] == i:
                    out[-1][1] = i + 1
                else:
                    out.append([i, i + 1])
    return out


def nm(elf):
    syms = {}
    txt = subprocess.run(["mips-unknown-linux-gnu-nm", elf], capture_output=True, text=True).stdout
    for line in txt.splitlines():
        p = line.split()
        if len(p) == 3:
            syms[p[2]] = int(p[0], 16)
    return syms


def nearest(syms_sorted, vram):
    lo, hi = 0, len(syms_sorted)
    while lo < hi:
        mid = (lo + hi) // 2
        if syms_sorted[mid][0] <= vram:
            lo = mid + 1
        else:
            hi = mid
    if lo == 0:
        return "?"
    a, n = syms_sorted[lo - 1]
    return "%s+0x%X" % (n, vram - a) if vram != a else n


def main():
    rom_p, lk_p, elf_p, sa, tpad, ppad = sys.argv[1:7]
    tpad, ppad = int(tpad), int(ppad)
    rom = open(rom_p, "rb").read()
    lk = open(lk_p, "rb").read()
    syms = nm(elf_p)
    ssort = sorted((a, n) for n, a in syms.items() if 0x80000000 <= a < 0x80400000)
    ok = True

    print()
    print("=" * 78)
    print("PART 1 -- ROM vs linked build")
    print("=" * 78)
    f_at, nf_at = syms.get("func_8016A058"), syms.get(NEXT_FN)
    nl_at, pl_at = syms.get(NEXT_LIT), syms.get(PREV_LIT)
    for need in ("func_8016A058", NEXT_FN, NEXT_LIT, PREV_LIT):
        if need not in syms:
            print("  %s is not a symbol in this link -- cannot locate the function/pool." % need)
            print("  (%s and %s come from the neighbours' migrated rodata; see the" % (NEXT_LIT, PREV_LIT))
            print("  code_80165340 block in linker_scripts/symbol_addrs.txt)")
            return 1
    print("  func_8016A058 at %08X (ROM %08X)   %s at %08X (ROM %08X)" %
          (f_at, F_LO, NEXT_FN, nf_at, F_HI))
    print("  pool starts   at %08X (ROM %08X)   %s at %08X (ROM %08X)" %
          (pl_at + 4, P_LO, NEXT_LIT, nl_at, P_HI))
    if tpad or ppad:
        print("  (padded for this run: %d bytes of text, %d bytes of pool -- the C is that much short)" % (tpad, ppad))
    slid = (f_at != F_LO or nf_at != F_HI or pl_at + 4 != P_LO or nl_at != P_HI or len(lk) != len(rom))
    if slid:
        ok = False
        print("  IMAGE HAS SLID: the function or its pool is not the ROM's length, so every")
        print("  address behind it moved.  The ELSE bucket below is that slide, not a finding")
        print("  about any other object.  Text is %+d bytes, pool is %+d bytes against the ROM." %
              ((nf_at - f_at) - (F_HI - F_LO), (nl_at - pl_at - 4) - (P_HI - P_LO)))

    rr = ranges(rom, lk)
    tb = [F_LO - VBASE, F_HI - VBASE]
    pb = [P_LO - VBASE, P_HI - VBASE]
    buckets = {"TEXT": [], "POOL": [], "ELSE": []}
    for s, e in rr:
        # split a run that straddles a bucket edge
        cuts = sorted(set([s, e] + [x for x in tb + pb if s < x < e]))
        for a, b in zip(cuts, cuts[1:]):
            k = "TEXT" if tb[0] <= a < tb[1] else "POOL" if pb[0] <= a < pb[1] else "ELSE"
            buckets[k].append((a, b))
    rw, lw = words(rom), words(lk)

    def wdiff(lo, hi):
        return sum(1 for i in range(lo // 4, hi // 4) if rw[i] != lw[i])
    nt, npl = (tb[1] - tb[0]) // 4, (pb[1] - pb[0]) // 4
    dt, dp = wdiff(*tb), wdiff(*pb)
    print()
    print("  TEXT  0x8016A058..0x80171924   %5d of %d words differ  (%d exact, %.2f%%)   %d byte ranges" %
          (dt, nt, nt - dt, 100.0 * (nt - dt) / nt, len(buckets["TEXT"])))
    print("  POOL  0x80107B90..0x801081DC   %5d of %d words differ  (%d exact)            %d byte ranges" %
          (dp, npl, npl - dp, len(buckets["POOL"])))
    eb = sum(b - a for a, b in buckets["ELSE"])
    print("  ELSE  the rest of the image    %5d bytes differ in %d ranges%s" %
          (eb, len(buckets["ELSE"]), "" if eb == 0 else "   <-- MUST BE ZERO"))
    if eb:
        ok = False
        for a, b in buckets["ELSE"][:40]:
            v = a + VBASE if 0x1000 <= a < 0xF6680 else None
            print("      rom 0x%06X..0x%06X  %s  rom %s  ours %s" %
                  (a, b, ("vram %08X %s" % (v, nearest(ssort, v))) if v else "(outside main)",
                   rom[a:min(b, a + 8)].hex(), lk[a:min(b, a + 8)].hex()))
        if len(buckets["ELSE"]) > 40:
            print("      ... %d more" % (len(buckets["ELSE"]) - 40))
    if dp:
        print("  pool words that differ from the ROM:")
        n = 0
        for i in range(pb[0] // 4, pb[1] // 4):
            if rw[i] != lw[i]:
                n += 1
                if n <= 24:
                    print("      %08X  rom %08X  ours %08X" % (i * 4 + VBASE, rw[i], lw[i]))
        if n > 24:
            print("      ... %d more" % (n - 24))

    print()
    print("=" * 78)
    print("PART 2 -- linked build vs standalone build, same source")
    print("=" * 78)
    st = open(os.path.join(sa, "text.bin"), "rb").read()
    sp = open(os.path.join(sa, "rodata.bin"), "rb").read()
    lt = lk[f_at - VBASE:f_at - VBASE + len(st)]
    lp = lk[pl_at + 4 - VBASE:pl_at + 4 - VBASE + len(sp)]
    # the linked function without the pad, for viewer.py (./w score's scorer)
    lkdir = os.path.join(os.path.dirname(os.path.abspath(sa)), "lk")
    os.makedirs(lkdir, exist_ok=True)
    open(os.path.join(lkdir, "y.bin"), "wb").write(lk[f_at - VBASE:nf_at - VBASE - tpad])
    sw, ltw = words(st), words(lt)
    td = [i for i in range(len(sw)) if sw[i] != ltw[i]]
    print("  text: %d words compared, %d differ" % (len(sw), len(td)))
    for i in td[:60]:
        v = F_LO + 4 * i
        print("      %08X  standalone %08X %-34s linked %08X %s" %
              (v, sw[i], dis(sw[i], v), ltw[i], dis(ltw[i], v)))
    if len(td) > 60:
        print("      ... %d more" % (len(td) - 60))
    spw, lpw = words(sp), words(lp)
    pd = [i for i in range(len(spw)) if spw[i] != lpw[i]]
    print("  pool: %d words compared, %d differ" % (len(spw), len(pd)))
    for i in pd[:40]:
        print("      %08X  standalone %08X  linked %08X" % (P_LO + 4 * i, spw[i], lpw[i]))
    if len(pd) > 40:
        print("      ... %d more" % (len(pd) - 40))
    # the same positional score for both builds, so the two can be read together
    romt = rw[tb[0] // 4:tb[1] // 4]
    se = sum(1 for i in range(min(len(sw), len(romt))) if sw[i] == romt[i])
    le = nt - dt
    print("  exact words against the ROM, positional:  standalone %d/%d   linked %d/%d" %
          (se, nt, le, nt))
    if td or pd:
        ok = False

    print()
    print("=" * 78)
    if slid:
        print("RESULT: the image slid -- fix the lengths (or drop --no-pad) before reading ELSE")
    elif eb:
        print("RESULT: %d bytes differ OUTSIDE the function and its pool" % eb)
    elif td or pd:
        print("RESULT: rest of the image untouched; linked codegen DIFFERS from standalone (%d text, %d pool words)" %
              (len(td), len(pd)))
    else:
        print("RESULT: rest of the image untouched; linked == standalone; "
              "%d text + %d pool words left to match" % (dt, dp))
    print("=" * 78)
    return 0 if (not slid and eb == 0) else 1


if __name__ == "__main__":
    sys.exit(main())
