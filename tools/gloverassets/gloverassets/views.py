"""Turn the extracted files into things you can look at.

    textures/<bank>/NNN_<id>[_<name>].png     every texture, plus textures.json
    models/<bank>/NNN_<node>_<id>.obj/.mtl    every object, textured
    sounds/{music,sfx}/NNN.wav                every sample, plus sounds.json
    index.html, viewer.html                   a browsable gallery

All of it is derived from rom_files/ and is rebuilt by `gloverassets views`;
pack never reads it.
"""
import base64
import json
import os
import shutil

from . import archive, audio, html, model, names, png, texture

VIEW_DIRS = ("textures", "models", "sounds", "viewer")
NAMES_JSON = "names.json"


def _dump(path, obj):
    with open(path, "w") as f:
        json.dump(obj, f, indent=1)
        f.write("\n")


def _core(bank):
    """'03_ATLANTIS_TEX_BANK' -> 'ATLANTIS'."""
    return bank.split("_", 1)[1].replace("_TEX_BANK", "")


def generate(tree, rom=None, rate=22050, log=print):
    m = archive.load_manifest(tree)
    files = os.path.join(tree, archive.FILES)
    ents = m["entries"]

    def read(e, rel=None):
        with open(os.path.join(files, rel or e["path"]), "rb") as f:
            return f.read()

    for d in VIEW_DIRS:
        shutil.rmtree(os.path.join(tree, d), ignore_errors=True)

    # Names: from the ROM when we have it, cached for later runs without it.
    names_path = os.path.join(tree, NAMES_JSON)
    book = names.NameBook()
    if rom is not None:
        book.add_strings(rom)
    elif os.path.exists(names_path):
        with open(names_path) as f:
            book.names.update({int(k, 16): v for k, v in json.load(f).items()})
    for e in ents:
        if e["storage"] == "records":
            for r in e["records"]:
                book.add_strings(read(e, e["path"] + "/" + r))
        elif e["kind"] in ("objbank", "texbank"):
            book.add_strings(read(e))
    used = {}

    summary = {"textures": [], "models": [], "sounds": [], "files": []}

    # --- textures
    texbanks = [e for e in ents if e["kind"] == "texbank" and e["storage"] == "fla2"]
    tex_index = {}          # bank -> id -> (relative png path, w, h)
    for e in texbanks:
        bank = e["name"]
        outdir = os.path.join(tree, "textures", bank)
        os.makedirs(outdir, exist_ok=True)
        infos, uris = [], {}
        tex_index[bank] = {}
        for t in texture.parse_bank(read(e)):
            nm = book.get(t.id)
            if nm:
                used["%08X" % t.id] = nm
            fn = "%03d_%08X%s.png" % (t.index, t.id, "_" + names.stem(nm) if nm else "")
            blob = png.encode(t.width, t.height, texture.to_rgba(t))
            with open(os.path.join(outdir, fn), "wb") as f:
                f.write(blob)
            info = t.info()
            info["file"] = fn
            if nm:
                info["name"] = nm
            infos.append(info)
            tex_index[bank].setdefault(t.id, ("textures/%s/%s" % (bank, fn), t.width, t.height))
            uris["%08X" % t.id] = "data:image/png;base64," + base64.b64encode(blob).decode()
        _dump(os.path.join(outdir, "textures.json"), infos)
        os.makedirs(os.path.join(tree, "viewer", "textures"), exist_ok=True)
        with open(os.path.join(tree, "viewer", "textures", bank + ".js"), "w") as f:
            f.write("GLOVER.textures(%s,%s);\n" % (json.dumps(bank), json.dumps(uris)))
        summary["textures"].append(dict(bank=bank, items=infos))
        log("  textures  %-26s %4d" % (bank, len(infos)))

    # --- models
    for e in ents:
        if e["kind"] != "objbank" or e["storage"] != "fla2":
            continue
        bank = e["name"]
        data = read(e)
        order = [b for b in tex_index if _core(b) in bank]
        order += [b for b in tex_index if "GENERIC" in b and b not in order]
        order += [b for b in tex_index if b not in order]

        def find(tid):
            for b in order:
                if tid in tex_index[b]:
                    return b, tex_index[b][tid]
            return None, None

        outdir = os.path.join(tree, "models", bank)
        vdir = os.path.join(tree, "viewer", "models", bank)
        os.makedirs(outdir, exist_ok=True)
        os.makedirs(vdir, exist_ok=True)
        items = []
        for o in model.parse_bank(data):
            groups = model.object_triangles(data, o)
            nm = book.get(o.id)
            if nm:
                used["%08X" % o.id] = nm
            label = names.stem(nm) if nm else names.stem(o.root.name)
            stem = "%03d_%s_%08X" % (o.index, label, o.id)
            textures, tbanks, vgroups = {}, [], {}
            ntris = 0
            for _node, tris in groups:
                for tid, corners in tris:
                    ntris += 1
                    b, hit = find(tid) if tid is not None else (None, None)
                    if hit:
                        textures[tid] = ("../../" + hit[0], hit[1], hit[2])
                        if b not in tbanks:
                            tbanks.append(b)
                    key = "%s/%08X" % (b, tid) if hit else None
                    g = vgroups.setdefault(key, dict(tex=key, pos=[], uv=[], col=[], nrm=[]))
                    w, h = (hit[1], hit[2]) if hit else (32, 32)
                    for (x, y, z), (s, t), rgba, n in corners:
                        g["pos"] += [round(x, 3), round(y, 3), round(z, 3)]
                        g["uv"] += [round(s / w, 5), round(t / h, 5)]
                        g["col"] += list(rgba)
                        # A zero normal tells the viewer the vertex is unlit.
                        g["nrm"] += [round(v, 3) for v in (n or (0.0, 0.0, 0.0))]
            model.write_obj(os.path.join(outdir, stem + ".obj"),
                            os.path.join(outdir, stem + ".mtl"), groups, textures)
            with open(os.path.join(vdir, stem + ".js"), "w") as f:
                f.write("GLOVER.model(%s);\n" % json.dumps(dict(
                    name=stem, banks=tbanks, groups=list(vgroups.values())),
                    separators=(",", ":")))
            info = dict(index=o.index, id="%08X" % o.id, node=o.root.name, file=stem,
                        triangles=ntris, textures=len(textures))
            if nm:
                info["name"] = nm
            items.append(info)
        _dump(os.path.join(outdir, "models.json"), items)
        summary["models"].append(dict(bank=bank, items=items))
        log("  models    %-26s %4d" % (bank, len(items)))

    # --- sounds
    by_name = {e["name"]: e for e in ents}
    for which in ("music", "sfx"):
        ptr, wbk = by_name.get(which + "_ptr"), by_name.get(which + "_wbk")
        if not ptr or not wbk:
            continue
        wbk_name, waves = audio.parse_ptr(read(ptr))
        wbk_data = read(wbk)
        outdir = os.path.join(tree, "sounds", which)
        os.makedirs(outdir, exist_ok=True)
        infos = []
        for w in waves:
            fn = "%03d.wav" % w.index
            pcm = audio.decode(w, wbk_data)
            audio.write_wav(os.path.join(outdir, fn), pcm, rate)
            info = w.info()
            info["file"] = fn
            info["samples"] = len(pcm)
            infos.append(info)
        _dump(os.path.join(outdir, "sounds.json"), dict(wavetable=wbk_name, rate=rate, waves=infos))
        summary["sounds"].append(dict(bank=which, wavetable=wbk_name, rate=rate, items=infos))
        log("  sounds    %-26s %4d" % (which, len(infos)))

    # --- everything else, by file
    for e in ents:
        if e["kind"] in ("texbank", "objbank") and e["storage"] == "fla2":
            continue
        paths = ([e["path"] + "/" + r for r in e["records"]] if e["storage"] == "records"
                 else [e["path"]])
        summary["files"].append(dict(name=e["name"], kind=e["kind"], start=e["start"],
                                     paths=["%s/%s" % (archive.FILES, p) for p in paths]))

    if rom is not None or not os.path.exists(names_path):
        _dump(names_path, dict(sorted(used.items())))
    html.write(tree, summary)
    return summary
