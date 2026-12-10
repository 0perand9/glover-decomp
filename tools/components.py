"""The tree's components: the libraries built as archives, and their objects.

notes/LIBRARIES.md has the why. Every library lives in lib/<dir>/ with its
sources under lib/<dir>/src/ and its own build file, lib/<dir>/Makefile, and
the link takes its archive. An object keeps its build path (the source path
plus .o: build/lib/libultra/src/io/vimgr.c.o) and is stored in the archive
under its member name, the source's stem plus .o (vimgr.o).

The layout names a member as `build/lib/libultra_d.a:vimgr.o`, the linker
map as `build/lib/libultra_d.a(vimgr.o)`. Tools that think in objects turn
either into the object path here, and back:

    object_path(p)   any spelling (layout spec, map name, object, source)
                     -> the object path; anything else is returned unchanged
    layout_spec(p)   an object path -> `archive:member` for a library object,
                     else the path unchanged
    source(p)        any spelling -> the source path, or None
    library(p)       any spelling -> the Component it belongs to, or None
    include_flags(p) the -I flags the build compiles source p with
    objects()        every library object path, archive order not implied

Only libraries with an archive are listed with one; the RSP microcode is a
component that builds plain objects (build/lib/ucode/<name>.o), which the
layout names as files, so its paths need no translation.
"""
import collections
import glob
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

Component = collections.namedtuple("Component", "name dir archive")

# In link order (the order the archives are given to ld).
COMPONENTS = (
    Component("audiodrv", "lib/audiodrv", "build/lib/libaudiodrv.a"),
    Component("libsn", "lib/libsn", "build/lib/libsn.a"),
    Component("libultra", "lib/libultra", "build/lib/libultra_d.a"),
    Component("libgcc", "lib/libgcc", "build/lib/libgcc.a"),
    Component("ucode", "lib/ucode", None),
)

_SPEC = re.compile(r"^(?P<a>\S+?\.a)(?::(?P<m1>[^()\s]+)|\((?P<m2>[^()\s]+)\))$")
_members = None


def member_name(path):
    """vimgr.c / build/.../vimgr.c.o -> vimgr.o"""
    b = os.path.basename(path)
    b = re.sub(r"\.o$", "", b)
    return re.sub(r"\.(c|s)$", "", b) + ".o"


def _index():
    """{archive: {member: source path}} from the sources on disk."""
    global _members
    if _members is None:
        _members = {}
        for c in COMPONENTS:
            if not c.archive:
                continue
            m = {}
            for ext in ("c", "s"):
                for src in glob.glob(os.path.join(ROOT, c.dir, "src", "**", "*." + ext), recursive=True):
                    rel = os.path.relpath(src, ROOT).replace(os.sep, "/")
                    name = member_name(rel)
                    if name in m:
                        raise SystemExit("components: %s and %s are both member %s of %s"
                                         % (m[name], rel, name, c.archive))
                    m[name] = rel
            _members[c.archive] = m
    return _members


def _rel(p):
    p = (p or "").replace(os.sep, "/")
    if os.path.isabs(p):
        p = os.path.relpath(p, ROOT).replace(os.sep, "/")
    return p


def source(p):
    p = _rel(p)
    m = _SPEC.match(p)
    if m:
        return _index().get(m.group("a"), {}).get(m.group("m1") or m.group("m2"))
    if p.startswith("build/"):
        p = p[len("build/"):]
        if p.endswith((".c.o", ".s.o")):
            return p[:-2]
        return None
    return p if p.endswith((".c", ".s")) else None


def object_path(p):
    r = _rel(p)
    m = _SPEC.match(r)
    if m:
        s = source(r)
        return "build/%s.o" % s if s else p
    return p


def library(p):
    s = source(p) or _rel(p)
    for c in COMPONENTS:
        if s.startswith(c.dir + "/") or s.startswith("build/" + c.dir + "/") or \
                (c.archive and s.startswith(c.archive)):
            return c
    return None


def layout_spec(p):
    s = source(p)
    c = library(p)
    if s and c and c.archive:
        return "%s:%s" % (c.archive, member_name(s))
    return p


# The include path of each component's C, as its build file sets it
# (Makefile INCLUDES for the game, lib/<dir>/Makefile for a library), for
# tools that preprocess a source the way the build does. A quoted include
# also resolves beside the source; add -I<its directory> for that.
INCLUDES = {
    "game": ["-Iinclude", "-Ilib/libultra/include", "-Ilib/libsn/include", "-Ilib/audiodrv/include"],
    "libultra": ["-Ilib/libultra/include"],
    "libsn": ["-Ilib/libsn/include", "-Ilib/libultra/include", "-Iinclude"],
    "audiodrv": ["-Ilib/audiodrv/include", "-Ilib/audiodrv/src", "-Ilib/libultra/include", "-Ilib/libultra/src"],
    "libgcc": [],
}


def include_flags(p):
    """-I flags (relative to the repository root) for the source p."""
    c = library(p)
    return list(INCLUDES.get(c.name if c else "game", []))


def objects():
    return ["build/%s.o" % s for m in _index().values() for s in m.values()]


if __name__ == "__main__":
    for c in COMPONENTS:
        n = len(_index().get(c.archive, {})) if c.archive else len(glob.glob(os.path.join(ROOT, c.dir, "src", "*.s")))
        print("%-9s %-14s %-24s %d sources" % (c.name, c.dir, c.archive or "(objects)", n))
