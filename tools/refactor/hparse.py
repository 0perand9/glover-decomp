"""Split a C header into items: (kind, name, text).

kind: 'decl' (a declaration ending in ';' at depth 0, with the comment block
directly above it attached), 'pp' (a preprocessor line), 'blank', 'comment'
(a comment not attached to a declaration).  The concatenation of every
item's text is the header, byte for byte.
"""
import re


def items(text):
    out = []
    i, n = 0, len(text)
    pending = []          # comment/blank text waiting to see what follows

    def flush_pending():
        for k, t in pending:
            out.append((k, None, t))
        pending.clear()

    while i < n:
        if text.startswith("/*", i):
            j = text.index("*/", i) + 2
            # include the rest of the line if it is only whitespace
            m = re.match(r"[ \t]*\n", text[j:])
            if m:
                j += m.end()
            pending.append(("comment", text[i:j]))
            i = j
            continue
        if text[i] == "\n":
            # a blank line separates a comment from what follows
            pending.append(("blank", "\n"))
            i += 1
            continue
        if text[i] in " \t":
            j = i
            while j < n and text[j] in " \t":
                j += 1
            if j < n and text[j] == "\n":
                pending.append(("blank", text[i:j + 1]))
                i = j + 1
                continue
        line_start = i
        if text[i:].lstrip(" \t").startswith("#"):
            j = text.index("\n", i) + 1 if "\n" in text[i:] else n
            while text[i:j].rstrip("\n").endswith("\\"):
                j = text.index("\n", j) + 1
            flush_pending()
            out.append(("pp", None, text[i:j]))
            i = j
            continue
        # a declaration: scan to ';' at depth 0, skipping comments
        j, depth = i, 0
        while j < n:
            if text.startswith("/*", j):
                j = text.index("*/", j) + 2
                continue
            c = text[j]
            if c in "{(":
                depth += 1
            elif c in "})":
                depth -= 1
            elif c == ";" and depth == 0:
                break
            j += 1
        j += 1
        # the rest of the line: a trailing comment, which may run on to
        # further lines, belongs to this declaration
        while True:
            m = re.match(r"[ \t]*/\*", text[j:])
            if not m:
                break
            j = text.index("*/", j) + 2
        m = re.match(r"[^\n]*\n", text[j:])
        if m:
            j += m.end()
        body = text[line_start:j]
        # attach the comment block directly above (no blank line between)
        attach = []
        while pending and pending[-1][0] == "comment":
            attach.insert(0, pending.pop()[1])
        flush_pending()
        out.append(("decl", decl_name(body), "".join(attach) + body))
        i = j
    flush_pending()
    return out


def strip_comments(s):
    return re.sub(r"/\*.*?\*/", " ", s, flags=re.S)


def decl_name(body):
    s = " ".join(strip_comments(body).split())
    s = s[:s.rindex(";")] if ";" in s else s
    if s.startswith("typedef"):
        if "{" in s:
            tail = s[s.rindex("}") + 1:]
            m = re.search(r"(\w+)\s*$", tail)
            return m.group(1) if m else None
        m = re.search(r"\(\s*\*\s*(\w+)\s*\)", s) or re.search(r"(\w+)\s*(\[[^\]]*\]\s*)*$", s)
        return m.group(1) if m else None
    if re.match(r"^(struct|union|enum)\s+\w+\s*\{", s):
        return re.match(r"^(?:struct|union|enum)\s+(\w+)", s).group(1)
    if re.match(r"^(struct|union)\s+\w+$", s):
        return re.match(r"^(?:struct|union)\s+(\w+)", s).group(1)
    m = re.search(r"\(\s*\*\s*(\w+)\s*\)\s*\(", s)
    if m:
        return m.group(1)
    if "(" in s:
        head = s[:s.index("(")]
        m = re.search(r"(\w+)\s*$", head)
        return m.group(1) if m else None
    m = re.search(r"(\w+)\s*(\[[^\]]*\]\s*)*$", s)
    return m.group(1) if m else None


if __name__ == "__main__":
    import sys
    for h in sys.argv[1:]:
        t = open(h).read()
        it = items(t)
        assert "".join(x[2] for x in it) == t, h
        kinds = {}
        for k, nme, _ in it:
            kinds[k] = kinds.get(k, 0) + 1
        print(h, kinds, "unnamed decls:", [x[2][:60] for x in it if x[0] == "decl" and not x[1]][:5])
