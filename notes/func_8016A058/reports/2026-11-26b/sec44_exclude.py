#!/usr/bin/env python3
"""exclude.py [name ...] -- measure the alternatives the ROM excludes in sec44.

Each variant is a list of textual substitutions applied to sec44 of the FINAL
ws/sections.c (the file is restored afterwards, also on error).  For every
variant it prints `w score`, sec44's and sec01's rows of `w rank`, the md5 of
the linked function, and sec44's non-exact, non-BRANCH rows.  No arguments =
all of them (~15 s each).  The harness is ./w and ./md5.sh; this only swaps
text in and out.
"""
import os, subprocess, sys

D = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(D, 'ws', 'sections.c')

AMP = '''            D_8029020C->unk03C.x = (&D_8029F398[pick])->x + D_802902D8.unk034.x;
            D_8029020C->unk03C.y = (&D_8029F398[pick])->y + D_802902D8.unk034.y;
            D_8029020C->unk03C.z = (&D_8029F398[pick])->z + D_802902D8.unk034.z;'''

def elem(pre, x):
    return pre + f'''            D_8029020C->unk03C.x = {x}x + D_802902D8.unk034.x;
            D_8029020C->unk03C.y = {x}y + D_802902D8.unk034.y;
            D_8029020C->unk03C.z = {x}z + D_802902D8.unk034.z;'''

FOR_I = '    for (i = 0; i <= pick; i++) {\n        if (i < pick) {'
INNER_HEAD = '''            for (j = 0; (f32)j < D_801EEC00; j++) {
                u = (f32)j / D_801EEC00;
'''
INNER_TAIL = '''                func_80177888(&sp28);
            }
        } else {'''
LERP = '&D_8029F398[i + 1], 1.0f - u);'
BIG_IF = '    if (D_8029020C != NULL && D_8029020C->unk000 != 0) {\n'
THIRD = '''            D_802901FC = 1;
        }
    }
    if (D_801EEC04 + D_801EEC04 + 1.0f <= (f32)D_8028FBD8.unk12) {'''
IN_IF = '''                if (D_802901FC == 0 && in->unk0D != 0 && in->unk0F != 10) {
                    if (func_80148EBC(&in->pos, &D_8029020C->unk03C) <
                        256.0f) {
                        in->unk0F = 10;
                        if (D_801EEC04 >= (f32)D_8028FBD8.unk12) {
                            D_801EEC04 = (f32)D_8028FBD8.unk12;
                        }
                        D_802901FC = 1;
                    }
                }
                if (in->unk0F == 10) {'''
ON_FOR = '        for (on = D_802993A0.next; on != &D_802993A0; on = on->next) {\n'
ELSE_ARM = '''            ve = &D_8029F398[i];
            { Vec3 *vp = &D_802902D8.unk034;
              sp28.x = ve->x + vp->x;
              sp28.y = ve->y + vp->y;
              sp28.z = ve->z + vp->z; }'''

# name: (what it tests, [(old, new), ...])
V = {
 # --- the variable ---------------------------------------------------------
 'own_n': ('count in a variable of its own instead of case 1\'s `pick`',
           [('pick', 'n_44')]),
 'init': ('`pick = -1;` ahead of the first test (no uninitialised path)',
          [('    if ((f32)D_8028FBD8.unk12 <= D_801EEC04) {\n        D_8029F398[D_8028FBD8.unk12].x',
            '    pick = -1;\n    if ((f32)D_8028FBD8.unk12 <= D_801EEC04) {\n        D_8029F398[D_8028FBD8.unk12].x')]),
 'init_else': ('`else { pick = -1; }` on the NULL path only',
               [('''            D_8029020C->unk0F8 = D_8029020C->unk03C;
        }
    }''', '''            D_8029020C->unk0F8 = D_8029020C->unk03C;
        }
    } else {
        pick = -1;
    }''')]),
 # --- the element read at 0x8016F1BC ---------------------------------------
 'elem_ptr': ('`ve = &D_8029F398[pick]; ve->x`',
              [(AMP, elem('            ve = &D_8029F398[pick];\n', 've->'))]),
 'elem_plus': ('`ve = D_8029F398 + pick; ve->x`',
               [(AMP, elem('            ve = D_8029F398 + pick;\n', 've->'))]),
 'elem_block': ('block-scoped `Vec3 *vq = &D_8029F398[pick];`',
                [(AMP, '            {\n                Vec3 *vq = &D_8029F398[pick];\n'
                       + elem('', 'vq->') + '\n            }')]),
 'elem_direct': ('`D_8029F398[pick].x`',
                 [(AMP, elem('', 'D_8029F398[pick].'))]),
 'elem_inc': ('`ve = D_8029F398; ve += pick; ve->x`',
              [(AMP, elem('            ve = D_8029F398;\n            ve += pick;\n', 've->'))]),
 'elem_base': ('EQUIVALENT, not excluded: `ve = D_8029F398; ve[pick].x`',
               [(AMP, elem('            ve = D_8029F398;\n', 've[pick].'))]),
 # --- the i loop -------------------------------------------------------------
 'guard': ('`if (pick >= 0) { for ... }` around the i loop',
           [(FOR_I, '    if (pick >= 0)\n' + FOR_I)]),
 'lim': ('`lim = 1.0f;` before the i loop, `lim - u` in it',
         [('    Vec3  *ve;\n', '    Vec3  *ve;\n    f32    lim;\n'),
          (FOR_I, '    lim = 1.0f;\n' + FOR_I), (LERP, '&D_8029F398[i + 1], lim - u);')]),
 # --- the j loop -------------------------------------------------------------
 'dowhile': ('the old shape: `if (D > 0.0f) { j = 0; u = 0.0f; do { ...; j = j + 1; u = (f32)j / D; } while (D > (f32)j); }`',
             [(INNER_HEAD, '''            if (D_801EEC00 > 0.0f) {
                j = 0;
                u = 0.0f;
                do {
'''),
              (INNER_TAIL, '''                func_80177888(&sp28);
                j = j + 1;
                u = (f32)j / D_801EEC00;
                } while (D_801EEC00 > (f32)j);
            }
        } else {''')]),
 'while': ('EQUIVALENT, not excluded: `j = 0; while ((f32)j < D) { ...; j++; }`',
           [('            for (j = 0; (f32)j < D_801EEC00; j++) {\n',
             '            j = 0;\n            while ((f32)j < D_801EEC00) {\n'),
            (INNER_TAIL, '''                func_80177888(&sp28);
                j++;
            }
        } else {''')]),
 'u_inline': ('no `u`: the quotient written out in both arguments',
              [('                u = (f32)j / D_801EEC00;\n', ''),
               ('&D_8029F398[i], u,', '&D_8029F398[i], (f32)j / D_801EEC00,'),
               (LERP, '&D_8029F398[i + 1], 1.0f - (f32)j / D_801EEC00);')]),
 'gt': ('test written `D_801EEC00 > (f32)j`',
        [('for (j = 0; (f32)j < D_801EEC00; j++)', 'for (j = 0; D_801EEC00 > (f32)j; j++)')]),
 'u_late': ('quotient not first: `u = ...` after a statement that precedes it',
            [(INNER_HEAD, '''            for (j = 0; (f32)j < D_801EEC00; j++) {
                ve = &D_8029F398[i];
                u = (f32)j / D_801EEC00;
'''), ('func_80149398(&sp28, &D_8029F398[i], u,', 'func_80149398(&sp28, ve, u,')]),
 'else_amp': ('EQUIVALENT, not excluded: else arm reads `(&D_8029F398[i])->x`, no `ve` at all',
              [(ELSE_ARM, '''            { Vec3 *vp = &D_802902D8.unk034;
              sp28.x = (&D_8029F398[i])->x + vp->x;
              sp28.y = (&D_8029F398[i])->y + vp->y;
              sp28.z = (&D_8029F398[i])->z + vp->z; }''')]),
 'else_direct': ('else arm reads `D_8029F398[i].x`',
                 [(ELSE_ARM, '''            { Vec3 *vp = &D_802902D8.unk034;
              sp28.x = D_8029F398[i].x + vp->x;
              sp28.y = D_8029F398[i].y + vp->y;
              sp28.z = D_8029F398[i].z + vp->z; }''')]),
 # --- the second half --------------------------------------------------------
 'return': ('`if (D_8029020C == NULL || D_8029020C->unk000 == 0) { return; }` and no enclosing if',
            [(BIG_IF, '    if (D_8029020C == NULL || D_8029020C->unk000 == 0) { return; }\n    {\n')]),
 'third_out': ('the `unk0E0` block after the big if instead of inside it',
               [('''        if (D_802901FC == 0 && D_8029020C->unk0E0 != NULL &&''',
                 '''    }
    if (D_802901FC == 0 && D_8029020C->unk0E0 != NULL &&'''),
                (THIRD, '''            D_802901FC = 1;
        }
    if (D_801EEC04 + D_801EEC04 + 1.0f <= (f32)D_8028FBD8.unk12) {''')]),
 'nest10': ('the old nesting: `== 10` block inside `if (D_802901FC == 0 && in->unk0D != 0)`',
            [(IN_IF, '''                if (D_802901FC == 0 && in->unk0D != 0) {
                if (in->unk0F != 10) {
                    if (func_80148EBC(&in->pos, &D_8029020C->unk03C) <
                        256.0f) {
                        in->unk0F = 10;
                        if (D_801EEC04 >= (f32)D_8028FBD8.unk12) {
                            D_801EEC04 = (f32)D_8028FBD8.unk12;
                        }
                        D_802901FC = 1;
                    }
                }
                if (in->unk0F == 10) {'''),
             ('''                    on->radius = on->radius + 3.0e1f;
                }''', '''                    on->radius = on->radius + 3.0e1f;
                }
                }''')]),
 'split10': ('EQUIVALENT, not excluded: `if (A && B) { if (unk0F != 10) { ... } }` then the `== 10` test',
             [('if (D_802901FC == 0 && in->unk0D != 0 && in->unk0F != 10) {\n                    if (func',
               'if (D_802901FC == 0 && in->unk0D != 0) { if (in->unk0F != 10) {\n                    if (func'),
              ('''                        D_802901FC = 1;
                    }
                }
                if (in->unk0F == 10) {''', '''                        D_802901FC = 1;
                    }
                } }
                if (in->unk0F == 10) {''')]),
 'limb': ('`limb = 1.0f;` before the node loop, used for `limb - tb` and `limb / count`',
          [('    Vec3  *ve;\n', '    Vec3  *ve;\n    f32    limb;\n'),
           (ON_FOR, '        limb = 1.0f;\n' + ON_FOR),
           ('1.0f - tb', 'limb - tb'), ('(1.0f / (f32)on->count)', '(limb / (f32)on->count)')]),
 'plus1': ('true arm: `D_8029F398[D_8028FBD8.unk12 + 1].x` for the second element',
           [('(&D_8029F398[D_8028FBD8.unk12])[1].', 'D_8029F398[D_8028FBD8.unk12 + 1].')]),
 'pad': ('MEASUREMENT ONLY: two nops at the top of sec44, to show its 3 BRANCH rows are alignment',
         [('    s32    pick;\n\n', '    s32    pick;\n\n    __asm__("nop"); __asm__("nop");\n')]),
 'tab': ('EQUIVALENT?: `ta` and `tb` one variable',
         [('    f32    tb;\n', ''), ('tb', 'ta')]),
}

def run(cmd):
    return subprocess.run(cmd, shell=True, capture_output=True, text=True).stdout

def sec44(s):
    a = s.index('void sec44(void) {')
    return a, s.index('\n}\n', a) + 3

def main():
    names = sys.argv[1:] or list(V)
    final = open(SRC).read()
    try:
        for n in names:
            what, subs = V[n]
            s = final
            a, b = sec44(s)
            t = s[a:b]
            for old, new in subs:
                if old not in t:
                    print(f'{n}: substitution text not found: {old[:50]!r}'); t = None; break
                t = t.replace(old, new)
            if t is None:
                continue
            open(SRC, 'w').write(s[:a] + t + s[b:])
            print(f'== {n}: {what}')
            print('   ' + run(f'{D}/w score').strip().split(' = exact')[0])
            for l in run(f'{D}/w rank').splitlines():
                if l.startswith(('sec44', 'sec01')):
                    print('   ' + l)
            print('   md5 ' + run(f'{D}/md5.sh').strip())
            for l in run(f'{D}/w diag sec44 -v').splitlines():
                if l.startswith(('  REG', '  REAL', '  ADDED', '  REMOVED')) and '  0' != l[9:12]:
                    if not any(k in l for k in ('%',)):
                        print('     ' + l.strip()[:118])
    finally:
        open(SRC, 'w').write(final)

if __name__ == '__main__':
    main()
