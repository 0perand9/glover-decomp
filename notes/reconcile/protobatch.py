#!/usr/bin/env python3
"""
Many prototypes into their module headers in one measured step.

    protobatch.py [--skip NAME,NAME] NAME [NAME ...]

`proto.py land` verifies one function at a time, which is the right thing
when a caller may stop matching. When a round has made dozens of prototypes
expressible at once (a type they all name was shared), that is hours of
rebuilds for a result that is usually "nothing changed". This applies them
all (proto.apply: the definition's first line goes to the header, the local
declarations go), runs `make objcheck` ONCE, and reports. If every object is
identical the tree is left for one commit; if not, nothing is undone: the
differing objects and compile errors are printed, and the names involved are
to be taken out with --skip and run through `proto.py land` singly, which
measures and marks exceptions.

A caller that already carries a PROTOTYPE EXCEPTION must be skipped (its
function is in the header behind a guard already).

Nothing is committed. Run inside the project's nix-shell, from the root.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proto as P


def main():
    a = sys.argv[1:]
    skip = set()
    if a and a[0] == "--skip":
        skip = set(a[1].split(","))
        a = a[2:]
    done = []
    for n in a:
        if n in skip:
            continue
        try:
            P.apply(n)
        except SystemExit as e:
            print("SKIP  %s: %s" % (n, str(e)[:120]))
            continue
        done.append(n)
    print("applied %d" % len(done))
    rc, log = P.make("objcheck")
    for e in P.compile_errors(log):
        print("  " + e.strip()[:170])
    d = P.differing(log)
    print("objcheck: %s" % ("every object identical" if rc == 0 else "FAIL " + ", ".join(d)))
    return rc


if __name__ == "__main__":
    sys.exit(main())
