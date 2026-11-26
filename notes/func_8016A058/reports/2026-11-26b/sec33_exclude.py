#!/usr/bin/env python3
"""Re-measure alternatives to the final sec33 against the ROM.
usage: exclude.py [name ...]      (no args = all).  Restores ws/sections.c afterwards."""
import subprocess, sys, itertools, re
D = '/tmp/opencode/mega/s33'
P = D + '/ws/sections.c'
final = open(P).read()

A = '''            sp38.x = D_8029F978.unk034.x + sp28.x;
            sp38.y = D_8029F978.unk034.y + sp28.y;
            sp38.z = D_8029F978.unk034.z + sp28.z;
'''
B = A.replace('D_8029F978', 'D_802902D8')
assert A in final and B in final

def both(f):
    def g(s):
        return s.replace(A, f(A)).replace(B, f(B))
    return g

def perm(order):
    def f(blk):
        L = blk.splitlines(True)
        d = {'x': L[0], 'y': L[1], 'z': L[2]}
        return ''.join(d[c] for c in order)
    return both(f)

def old(blk):
    L = blk.splitlines(True)
    y0 = L[1].replace(' + sp28.y', '')
    return L[0] + y0 + L[2] + '            sp38.y = sp38.y + sp28.y;\n'

def pluseq(blk):
    L = blk.splitlines(True)
    y0 = L[1].replace(' + sp28.y', '')
    return L[0] + y0 + L[2] + '            sp38.y += sp28.y;\n'

def sub(a, b, count=0):
    def g(s):
        assert re.search(a, s, re.S), a
        return re.sub(a, b, s, count=count, flags=re.S)
    return g

V = {}
V['final'] = lambda s: s
V['old_double_store'] = both(old)
V['y_pluseq_last'] = both(pluseq)
for o in ('xzy', 'yxz', 'yzx', 'zxy', 'zyx'):
    V['order_' + o] = perm(o)
# only one arm in the old form
V['old_arm1_only'] = lambda s: s.replace(A, old(A))
V['old_arm2_only'] = lambda s: s.replace(B, old(B))

# --- locals: is each one required by the ROM? ---
V['blendb_is_blend'] = lambda s: s.replace('blendb', 'blend').replace('    f32    blend;\n    f32    blend;\n', '    f32    blend;\n')
def with_sc(s):
    a = '    if (D_8029F978.unk02C == &D_802902D8 && D_8029F47E == 0) {'
    assert s.count(a) == 1
    s = s.replace(a, '    sc_33 = D_8029F978.unk02C;\n    if (sc_33 == &D_802902D8 && D_8029F47E == 0) {')
    return s.replace('    f32    v_33;\n', '    Scene *sc_33;\n    f32    v_33;\n', 1)
V['with_sc_33_local'] = with_sc
def with_ed(s):
    a = '        hi = D_801ED680 * 5.0f *'; b = '        lo = -D_801ED680 * 6.0f *'
    assert s.count(a) == 1 and s.count(b) == 1
    s = s.replace(a, '        ed = D_801ED680;\n        hi = ed * 5.0f *').replace(b, '        lo = -ed * 6.0f *')
    return s.replace('    f32    blend;\n', '    f32    ed;\n    f32    blend;\n', 1)
V['with_ed_local'] = with_ed
def blend_after(s):
    for nm, blk in (('blend', A), ('blendb', B)):
        st = '            %s = (f32)D_80290000.unkDC / (f32)D_801EF45C;\n' % nm
        assert st + blk in s
        s = s.replace(st + blk, blk + st)
    return s
V['blend_after_sums'] = blend_after
def blend_inline(s):
    e = '(f32)D_80290000.unkDC / (f32)D_801EF45C'
    for nm in ('blendb', 'blend'):
        st = '            %s = %s;\n' % (nm, e)
        assert st in s
        s = s.replace(st, '')
        s = s.replace(', %s, &sp38,' % nm, ', %s, &sp38,' % e).replace('1.0f - %s);' % nm, '1.0f - %s);' % e)
    return s
V['blend_inline'] = blend_inline
V['vb_is_vc'] = lambda s: s.replace('vc_33', 'vb_33').replace('    f32    vb_33;\n    f32    vb_33;\n', '    f32    vb_33;\n')

names = sys.argv[1:] or list(V)
def run(cmd):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True, cwd=D).stdout
try:
    for n in names:
        open(P, 'w').write(V[n](final))
        sc = run('./w score').strip()
        rk = [l for l in run('./w rank').splitlines() if l.startswith('sec33')]
        md = run('./probes/md5.sh').strip()
        m = re.search(r'(\d+) exact.*?(\d+) effective', sc)
        tot = sum(int(l.split()[6]) for l in run('./w rank').splitlines() if re.match(r'(sec\d\d|head|tail)\s', l))
        print('%-22s exact %s eff %s  fixable(all) %3d  md5 %s  | %s' % (n, m.group(1), m.group(2), tot, md, ' '.join(rk[0].split()[:6]) if rk else '?'))
finally:
    open(P, 'w').write(final)
