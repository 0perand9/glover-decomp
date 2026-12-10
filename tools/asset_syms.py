#!/usr/bin/env python3
"""Make the link take every asset address from the asset pack.

The code reaches its asset files through addresses (D_B0xxxxxx = 0xB0000000
+ ROM offset). splat writes each one it saw referenced into
undefined_syms_auto.txt as a number, which is the ORIGINAL address. The
pack's symbol file (gloverassets pack --syms) assigns the same names the
address each file has in the region actually linked. This writes a copy of
splat's file without the names the pack defines, so the link has one
definition of each and it is the pack's: a file that grows and pushes the
files behind it along takes the code's references with it.

It fails, rather than linking a ROM that would read the wrong bytes, when a
linker script the link uses still assigns a name the pack defines, or
assigns any other symbol a number inside the asset region (an address that
would not follow a shift).

    asset_syms.py build/assets_syms.ld linker_scripts/undefined_syms_auto.txt \\
        -o build/undefined_syms_auto.ld --check linker_scripts/hardcoded_syms.txt ...
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "gloverassets"))
from gloverassets import catalog  # noqa: E402

ASSIGN = re.compile(r"^\s*([A-Za-z_.$][\w.$]*)\s*=\s*([^;]*);")
NUMBER = re.compile(r"^(0[xX][0-9a-fA-F]+|\d+)$")
LO = 0xB0000000 + catalog.REGION_START
HI = 0xB0000000 + catalog.REGION_END


def assignments(path):
    with open(path) as f:
        for n, line in enumerate(f, 1):
            m = ASSIGN.match(line)
            if m:
                yield n, line, m.group(1), m.group(2).strip()


def raw_asset_address(value):
    return NUMBER.match(value) and LO <= int(value, 0) < HI


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("pack_syms", help="gloverassets pack --syms output")
    ap.add_argument("splat_syms", help="splat's undefined_syms_auto.txt")
    ap.add_argument("-o", "--output", required=True)
    ap.add_argument("--check", nargs="*", default=[],
                    help="other linker scripts of the link, checked but not copied")
    a = ap.parse_args()

    packed = {name for _, _, name, _ in assignments(a.pack_syms)}
    errors = []
    out = []
    with open(a.splat_syms) as f:
        for n, line in enumerate(f, 1):
            m = ASSIGN.match(line)
            if m and m.group(1) in packed:
                continue
            if m and raw_asset_address(m.group(2).strip()):
                errors.append("%s:%d: %s is a raw asset address the pack does not "
                              "define" % (a.splat_syms, n, m.group(1)))
            out.append(line)
    for path in a.check:
        for n, _, name, value in assignments(path):
            if name in packed:
                errors.append("%s:%d: %s is defined by the asset pack; remove it here"
                              % (path, n, name))
            elif raw_asset_address(value):
                errors.append("%s:%d: %s = %s is a raw asset address; it would not "
                              "follow the files if they move" % (path, n, name, value))
    if errors:
        for e in errors:
            print("error: " + e, file=sys.stderr)
        return 1

    # The pack lays the region out from REGION_START; the link must put it
    # there too, or every asset address is off by the difference.
    out.append('ASSERT(assets_ROM_START == 0x%X, "the asset region must start at '
               'ROM 0x%X (tools/gloverassets catalog.REGION_START)");\n'
               % (catalog.REGION_START, catalog.REGION_START))
    with open(a.output, "w") as f:
        f.writelines(out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
