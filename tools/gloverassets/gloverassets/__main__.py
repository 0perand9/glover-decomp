"""gloverassets: dump Glover's assets to a browsable folder, and pack them back.

    gloverassets extract  baserom.z64 assets_dump    files + manifest + views
    gloverassets pack     assets_dump -o assets.bin  byte-exact asset region
    gloverassets pack     assets_dump --rom baserom.z64 -o new.z64
    gloverassets checksum build/glover.z64           fix the header CRCs in place
    gloverassets verify   assets_dump baserom.z64    pack and compare
    gloverassets views    assets_dump                rebuild PNG/OBJ/WAV/HTML
    gloverassets list                                the file table
"""
import argparse
import os
import sys
import time

from . import __version__, archive, catalog, views


def cmd_extract(a):
    t = time.time()
    region, rom = archive.read_region(a.input)
    print("extracting %s -> %s" % (a.input, a.out))
    m = archive.extract(a.input, a.out)
    print("  %d files in %s/" % (len(m["entries"]), os.path.join(a.out, archive.FILES)))
    if not a.no_check:
        packed, _ = archive.pack(a.out)
        if packed != region:
            print("error: the extracted tree does not pack back to the input", file=sys.stderr)
            return 1
        print("  repack check: identical")
    if not a.no_views:
        views.generate(a.out, rom=rom if rom is not None else region, rate=a.rate)
        print("  open %s" % os.path.join(a.out, "index.html"))
    print("done in %.1fs" % (time.time() - t))
    return 0


def cmd_pack(a):
    region, layout = archive.pack(a.tree, compact=a.compact, cache=a.cache)
    moved = archive.moved(layout)
    if a.rom:
        _, rom = archive.read_region(a.rom)
        if rom is None:
            print("error: --rom needs a full ROM image", file=sys.stderr)
            return 1
        out = archive.patch_rom(rom, region)
    else:
        out = region
    with open(a.output, "wb") as f:
        f.write(out)
    print("wrote %s (%d bytes)" % (a.output, len(out)))
    if moved:
        print("warning: %d files no longer fit their original ROM slots. The game's "
              "code holds those addresses as constants, so it must be relinked "
              "against the new ones (--syms writes them):" % len(moved))
        for e, s, t in moved[:20]:
            print("  %-26s 0x%06X-0x%06X, was 0x%06X-0x%06X"
                  % (e["name"], s, t, e["start"], e["end"]))
        if len(moved) > 20:
            print("  ... and %d more" % (len(moved) - 20))
    if a.syms:
        with open(a.syms, "w") as f:
            f.write(archive.symbol_map(layout))
        print("wrote %s" % a.syms)
    return 0


def cmd_verify(a):
    region, layout = archive.pack(a.tree)
    want, _ = archive.read_region(a.reference)
    if region == want:
        print("OK: %s packs to exactly the asset region of %s (sha1 %s)"
              % (a.tree, a.reference, archive.sha1(region)))
        return 0
    base = catalog.REGION_START
    for e, s, t in layout:
        if region[s - base:t - base] != want[e["start"] - base:e["end"] - base][:t - s] or s != e["start"]:
            print("differs: %-26s packed at 0x%06X-0x%06X, original 0x%06X-0x%06X"
                  % (e["name"], s, t, e["start"], e["end"]))
    print("MISMATCH")
    return 1


def cmd_checksum(a):
    with open(a.rom, "rb") as f:
        rom = f.read()
    if rom[:4] != b"\x80\x37\x12\x40" or len(rom) < 0x101000:
        print("error: %s is not a big-endian (.z64) ROM image" % a.rom, file=sys.stderr)
        return 1
    fixed = archive.fix_checksum(rom)
    if fixed != rom:
        with open(a.rom, "wb") as f:
            f.write(fixed)
        print("%s: header checksum updated" % a.rom)
    return 0


def cmd_views(a):
    rom = None
    if a.rom:
        region, full = archive.read_region(a.rom)
        rom = full if full is not None else region
    views.generate(a.tree, rom=rom, rate=a.rate)
    print("open %s" % os.path.join(a.tree, "index.html"))
    return 0


def cmd_list(a):
    rows = [(catalog.DEBRIS[0], catalog.DEBRIS[1], "debris", "", "")]
    rows += [(s, e, k, i, n) for s, e, k, i, n in catalog.BANKS]
    rows.append((catalog.LANDSCAPES[0], catalog.LANDSCAPES[1], "landscapes", "", "48 .lnd records"))
    rows += [(s, e, k, "", n) for s, e, k, n in catalog.AUDIO]
    rows += [(s, e, k, i, n) for s, e, k, i, n in catalog.SONGS]
    rows.append((catalog.RECKEYS[0], catalog.RECKEYS[1], "reckeys", "", "44 input recordings"))
    for s, e, k, i, n in sorted(rows):
        print("0x%06X-0x%06X %8X  %-10s %3s  %s" % (s, e, e - s, k, i, n))
    return 0


def main(argv=None):
    p = argparse.ArgumentParser(prog="gloverassets", description=__doc__.split("\n")[0],
                                formatter_class=argparse.RawDescriptionHelpFormatter,
                                epilog="\n".join(__doc__.split("\n")[2:]))
    p.add_argument("--version", action="version", version=__version__)
    sub = p.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("extract", help="dump every asset to a folder")
    s.add_argument("input", help="Glover (USA) ROM (.z64/.v64/.n64) or assets.bin")
    s.add_argument("out", help="output folder")
    s.add_argument("--no-views", action="store_true", help="files and manifest only")
    s.add_argument("--no-check", action="store_true", help="skip the repack self-check")
    s.add_argument("--rate", type=int, default=22050, help="WAV sample rate (default 22050)")
    s.set_defaults(fn=cmd_extract)

    s = sub.add_parser("pack", help="rebuild the asset region from a folder")
    s.add_argument("tree", help="folder written by extract")
    s.add_argument("-o", "--output", required=True, help="assets.bin, or a ROM with --rom")
    s.add_argument("--rom", help="write a whole ROM: this one with the assets replaced "
                                 "and the CIC-6102 checksum fixed")
    s.add_argument("--syms", help="write linker assignments for every file's new address")
    s.add_argument("--compact", action="store_true",
                   help="lay files end to end instead of keeping original offsets")
    s.add_argument("--cache", help="folder to keep FLA2 compressions in between runs")
    s.set_defaults(fn=cmd_pack)

    s = sub.add_parser("checksum", help="recompute a .z64 ROM's CIC-6102 header "
                                        "checksum in place")
    s.add_argument("rom")
    s.set_defaults(fn=cmd_checksum)

    s = sub.add_parser("verify", help="pack a folder and compare it with a ROM or assets.bin")
    s.add_argument("tree")
    s.add_argument("reference")
    s.set_defaults(fn=cmd_verify)

    s = sub.add_parser("views", help="regenerate PNG/OBJ/WAV/HTML from rom_files/")
    s.add_argument("tree")
    s.add_argument("--rom", help="the ROM, to recover more names (optional)")
    s.add_argument("--rate", type=int, default=22050)
    s.set_defaults(fn=cmd_views)

    s = sub.add_parser("list", help="print the asset file table")
    s.set_defaults(fn=cmd_list)

    a = p.parse_args(argv)
    try:
        return a.fn(a)
    except (OSError, ValueError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
