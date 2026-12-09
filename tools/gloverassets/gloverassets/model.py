"""Object banks (the FLA2 files func_80150EA4 loads as "ObjBank").

Every pointer below is an offset into the unpacked bank; the loader adds the
bank's address (func_80150110 keeps the low 24 bits).

    directory   { u32 id, u32 object } ... up to an object of 0
    object      0x00 u32 id   0x0C node *root   0x18 extra (animation)
    node (0x3C) 0x00 u32 id
                0x04 char name[8]
                0x0C u16 flags, three u16 key counts
                0x14 mesh *
                0x18 Gfx *            F3DEX display list, 0 if the code draws it
                0x1C key *scale       keys are { f32 x, y, z, w; f32 time }
                0x20 key *translation
                0x24 key *rotation    quaternion x, y, z, w
                0x28 u32 n, 0x2C texture list *
                0x34 node *child, 0x38 node *sibling
    mesh        0x00 u16 faces, 0x02 u16 vertices
                0x04 f32 xyz[vertices]       0x08 s16 tri[faces][3]
                0x0C s8 normal[faces][4]     0x10 s16 st[faces][3][2]
                0x18 u8 rgba[vertices]       0x1C u8 face flags[faces]
                0x20 u32 texture id[faces]

The display list's G_SETTIMG carries a texture id, not an address, which
func_80150168 swaps for the texture's pixels (or, before G_RDPTILESYNC, its
palette) at load time.
"""
import math
import struct


class Node:
    __slots__ = ("offset", "id", "name", "flags", "counts", "mesh", "dl",
                 "scale", "translation", "rotation", "child", "sibling",
                 "children")


class Object:
    __slots__ = ("index", "id", "offset", "root")


def _key(data, off):
    if not off:
        return None
    return struct.unpack_from(">4f", data, off)


def parse_node(data, off, depth=0):
    if depth > 64:
        raise ValueError("node tree too deep at 0x%X" % off)
    n = Node()
    n.offset = off
    n.id = struct.unpack_from(">I", data, off)[0]
    n.name = data[off + 4:off + 12].split(b"\0")[0].decode("latin-1")
    f = struct.unpack_from(">4H", data, off + 0x0C)
    n.flags, n.counts = f[0], f[1:]
    (n.mesh, n.dl, sk, tk, rk, _n, _list, _x, n.child,
     n.sibling) = struct.unpack_from(">10I", data, off + 0x14)
    n.scale, n.translation, n.rotation = _key(data, sk), _key(data, tk), _key(data, rk)
    n.children = []
    c = n.child
    while c:
        cn = parse_node(data, c, depth + 1)
        n.children.append(cn)
        c = cn.sibling
    return n


def parse_bank(data):
    objs = []
    j = 0
    while True:
        oid, off = struct.unpack_from(">II", data, 8 * j)
        if not off:
            break
        o = Object()
        o.index, o.id, o.offset = j, oid, off
        o.root = parse_node(data, struct.unpack_from(">I", data, off + 0x0C)[0])
        objs.append(o)
        j += 1
    return objs


# --- transforms --------------------------------------------------------------

def _mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def local_matrix(n):
    sx, sy, sz = n.scale[:3] if n.scale else (1.0, 1.0, 1.0)
    tx, ty, tz = n.translation[:3] if n.translation else (0.0, 0.0, 0.0)
    x, y, z, w = n.rotation if n.rotation else (0.0, 0.0, 0.0, 1.0)
    l = math.sqrt(x * x + y * y + z * z + w * w) or 1.0
    x, y, z, w = x / l, y / l, z / l, w / l
    r = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return [[r[0][0] * sx, r[0][1] * sy, r[0][2] * sz, tx],
            [r[1][0] * sx, r[1][1] * sy, r[1][2] * sz, ty],
            [r[2][0] * sx, r[2][1] * sy, r[2][2] * sz, tz],
            [0.0, 0.0, 0.0, 1.0]]


def _apply(m, p):
    x, y, z = p
    return (m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3],
            m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3],
            m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3])


# --- geometry ----------------------------------------------------------------
# A triangle is (texture id or None, ((xyz, st, rgba, normal) * 3)); st is in
# texels and normal is None for an unlit vertex.

G_LIGHTING = 0x00020000


def _s8(v):
    return v - 256 if v > 127 else v


def dl_triangles(data, dl):
    """Every list opens by clearing G_LIGHTING and sets it around the lit
    vertices, whose colour bytes are then a normal (the RSP lights at load)."""
    tris = []
    vbuf = [None] * 64
    tex = None
    lit = False
    p = dl
    while p + 8 <= len(data):
        w0, w1 = struct.unpack_from(">II", data, p)
        op = w0 >> 24
        p += 8
        if op == 0xB8:                                   # G_ENDDL
            break
        if op == 0xB7 and w1 & G_LIGHTING:               # G_SETGEOMETRYMODE
            lit = True
        elif op == 0xB6 and w1 & G_LIGHTING:             # G_CLEARGEOMETRYMODE
            lit = False
        elif op == 0x04:                                 # G_VTX
            n = (w0 >> 10) & 0x3F
            v0 = ((w0 >> 16) & 0xFF) >> 1
            a = w1 & 0xFFFFFF
            for i in range(n):
                x, y, z, _f, s, t, r, g, b, al = struct.unpack_from(">hhhHhhBBBB", data, a + 16 * i)
                if lit:
                    vbuf[v0 + i] = [(x, y, z), (s / 32.0, t / 32.0), (255, 255, 255, al),
                                    (_s8(r) / 127.0, _s8(g) / 127.0, _s8(b) / 127.0)]
                else:
                    vbuf[v0 + i] = [(x, y, z), (s / 32.0, t / 32.0), (r, g, b, al), None]
        elif op == 0xB2:                                 # G_MODIFYVTX
            where = (w0 >> 16) & 0xFF
            v = vbuf[(w0 & 0xFFFF) >> 1]
            if v is None:
                continue
            v = vbuf[(w0 & 0xFFFF) >> 1] = list(v)
            if where == 0x14:
                s, t = struct.unpack(">hh", struct.pack(">I", w1))
                v[1] = (s / 32.0, t / 32.0)
            elif where == 0x10:
                v[2] = tuple(struct.pack(">I", w1))
        elif op in (0xBF, 0xB1):                         # G_TRI1, G_TRI2
            words = (w1,) if op == 0xBF else (w0, w1)
            for w in words:
                idx = (((w >> 16) & 0xFF) >> 1, ((w >> 8) & 0xFF) >> 1, (w & 0xFF) >> 1)
                vs = [vbuf[i] for i in idx]
                if None not in vs:
                    tris.append((tex, tuple(tuple(v) for v in vs)))
        elif op == 0xFD:                                 # G_SETTIMG
            nxt = data[p] if p < len(data) else 0
            if nxt == 0xF5:                              # image, not palette
                tex = w1
    return tris


def mesh_triangles(data, mesh):
    nf, nv, vp, tp, _np, uvp, _rt, cp, _fp, txp = struct.unpack_from(">HH8I", data, mesh)
    if not nf or not vp or not tp:
        return []
    verts = [struct.unpack_from(">3f", data, vp + 12 * i) for i in range(nv)]
    tris = []
    for f in range(nf):
        idx = struct.unpack_from(">3h", data, tp + 6 * f)
        tex = struct.unpack_from(">I", data, txp + 4 * f)[0] if txp else None
        st = (struct.unpack_from(">6h", data, uvp + 12 * f) if uvp else (0,) * 6)
        corners = []
        for k, i in enumerate(idx):
            if not 0 <= i < nv:
                break
            rgba = tuple(data[cp + 4 * i:cp + 4 * i + 4]) if cp else (255, 255, 255, 255)
            corners.append((verts[i], (st[2 * k] / 32.0, st[2 * k + 1] / 32.0), rgba, None))
        if len(corners) == 3:
            tris.append((tex or None, tuple(corners)))
    return tris


def _rotate(m, n):
    if n is None:
        return None
    x, y, z = (m[0][0] * n[0] + m[0][1] * n[1] + m[0][2] * n[2],
               m[1][0] * n[0] + m[1][1] * n[1] + m[1][2] * n[2],
               m[2][0] * n[0] + m[2][1] * n[1] + m[2][2] * n[2])
    l = math.sqrt(x * x + y * y + z * z) or 1.0
    return (x / l, y / l, z / l)


def object_triangles(data, obj):
    """All triangles of an object in object space, grouped by node name."""
    out = []

    def walk(n, parent):
        m = _mul(parent, local_matrix(n))
        tris = dl_triangles(data, n.dl) if n.dl else mesh_triangles(data, n.mesh)
        placed = [(tex, tuple((_apply(m, c[0]), c[1], c[2], _rotate(m, c[3])) for c in corners))
                  for tex, corners in tris]
        if placed:
            out.append((n.name, placed))
        for c in n.children:
            walk(c, m)

    ident = [[1.0, 0, 0, 0], [0, 1.0, 0, 0], [0, 0, 1.0, 0], [0, 0, 0, 1.0]]
    walk(obj.root, ident)
    return out


# --- OBJ / MTL --------------------------------------------------------------------

def face_normal(corners):
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = (c[0] for c in corners)
    ux, uy, uz, vx, vy, vz = bx - ax, by - ay, bz - az, cx - ax, cy - ay, cz - az
    x, y, z = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
    l = math.sqrt(x * x + y * y + z * z) or 1.0
    return (x / l, y / l, z / l)


def write_obj(path_obj, path_mtl, groups, textures):
    """groups: [(node name, triangles)]. textures: id -> (png path relative
    to the .obj, width, height) for the ids that are known."""
    mtl_name = path_mtl.replace("\\", "/").rsplit("/", 1)[-1]
    lines = ["# Glover object, exported by gloverassets", "mtllib %s" % mtl_name]
    used = set()
    nv = 1
    for name, tris in groups:
        lines.append("o %s" % (name or "node"))
        by_tex = {}
        for tex, corners in tris:
            by_tex.setdefault(tex, []).append(corners)
        for tex, faces in by_tex.items():
            mat = "tex_%08X" % tex if tex is not None and tex in textures else "untextured"
            used.add((mat, tex))
            lines.append("usemtl %s" % mat)
            w, h = (textures[tex][1], textures[tex][2]) if mat != "untextured" else (32, 32)
            for corners in faces:
                fn = face_normal(corners)
                for (x, y, z), (s, t), (r, g, b, _a), n in corners:
                    lines.append("v %.4f %.4f %.4f %.4f %.4f %.4f" % (x, y, z, r / 255, g / 255, b / 255))
                    lines.append("vt %.5f %.5f" % (s / w, 1.0 - t / h))
                    lines.append("vn %.4f %.4f %.4f" % (n or fn))
                lines.append("f %d/%d/%d %d/%d/%d %d/%d/%d" % ((nv,) * 3 + (nv + 1,) * 3 + (nv + 2,) * 3))
                nv += 3
    with open(path_obj, "w") as f:
        f.write("\n".join(lines) + "\n")
    mtl = []
    for mat, tex in sorted(used, key=lambda u: u[0]):
        mtl += ["newmtl %s" % mat, "Kd 1.000 1.000 1.000", "illum 0"]
        if mat != "untextured":
            mtl += ["map_Kd %s" % textures[tex][0], "map_d %s" % textures[tex][0]]
        mtl.append("")
    with open(path_mtl, "w") as f:
        f.write("\n".join(mtl))
