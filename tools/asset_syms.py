#!/usr/bin/env python3
"""Check that the link takes every asset address from the asset pack.

The code reaches its asset files through addresses (D_B0xxxxxx = 0xB0000000
+ ROM offset). The pack's symbol file (gloverassets pack --syms) assigns each
of those names the address its file has in the region actually linked, so a
file that grows and pushes the files behind it along takes the code's
references with it. That only holds if nothing else assigns them.

This fails, rather than linking a ROM that would read the wrong bytes, when a
linker script the link uses assigns a name the pack defines, or assigns any
other symbol a number inside the asset region (an address that would not
follow a shift). It writes a script holding one ASSERT: that the layout puts
the region where the pack laid it out.

    asset_syms.py build/assets_syms.ld -o build/assets_check.ld \\
        --check linker_scripts/hardcoded_syms.txt ...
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
    ap.add_argument("-o", "--output", required=True)
    ap.add_argument("--check", nargs="*", default=[],
                    help="the other linker scripts of the link")
    a = ap.parse_args()

    packed = {name for _, _, name, _ in assignments(a.pack_syms)}
    errors = []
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
    with open(a.output, "w") as f:
        f.write('ASSERT(assets_ROM_START == 0x%X, "the asset region must start at '
                'ROM 0x%X (tools/gloverassets catalog.REGION_START)");\n'
                % (catalog.REGION_START, catalog.REGION_START))
    return 0


if __name__ == "__main__":
    sys.exit(main())
