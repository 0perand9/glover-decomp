#!/usr/bin/env python3
"""exclude.py [name ...] -- measure the alternatives the ROM excludes in sec42.

Each variant is one textual substitution applied to the FINAL ws/sections.c
(the file is restored afterwards, also on error).  For every variant it prints
`w score`, sec42's row of `w rank`, and the rows of the given ROM window that
are not exact.  Run with no arguments for all of them (~10 s each).

The harness is ./w; this script only swaps text in and out.
"""
import os, subprocess, sys

D = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(D, 'ws', 'sections.c')

MASK = 'D_801EAA44[D_801EAB24].unk04'
SHIFT = '(D_801E7530[0].unk03 - 1) * 5'

def chain(mask, sh, pre):
    return pre + f'''                if ((({mask} >>
                      ({sh})) & 1) == 0) {{
                    if (ob->unk018 == 0x10) {{ VSUB42(ob); }}
                }} else if ((({mask} >>
                             ({sh} + 1)) & 1) == 0) {{
                    if (ob->unk018 == 0x11) {{ VSUB42(ob); }}
                }} else if ((({mask} >>
                             ({sh} + 2)) & 1) == 0) {{
                    if (ob->unk018 == 0x12) {{ VSUB42(ob); }}
                }} else if ((({mask} >>
                             ({sh} + 3)) & 1) == 0) {{
                    if (ob->unk018 == 0x13) {{ VSUB42(ob); }}
                }} else if (ob->unk018 == 0x14) {{'''

FINAL_CHAIN = chain(MASK, SHIFT, '')

# name: (what it tests, window, [(old, new), ...])
V = {
 'or': ('leading tests as one `(A && B) || C` if',
        ('80170A8C', '80170AB0'),
        [('''            if (D_801EFD00 == 8 && ob->unk018 == 0xC) {
                VSUB42(ob);
                break;
            }
            if (D_801EFD00 == ob->unk018 + 0x24) {''',
          '''            if ((D_801EFD00 == 8 && ob->unk018 == 0xC) ||
                D_801EFD00 == ob->unk018 + 0x24) {''')]),
 'u32': ('unk01 range tests spelled (u32)(x - k) < 2',
         ('80170BB0', '80170D98'),
         [('D_801E7530[0].unk01 >= 2 && D_801E7530[0].unk01 <= 3',
           '(u32)(D_801E7530[0].unk01 - 2) < 2'),
          ('D_801E7530[0].unk01 >= 4 && D_801E7530[0].unk01 <= 5',
           '(u32)(D_801E7530[0].unk01 - 4) < 2')]),
 'elseif': ('EQUIVALENT, not excluded: arms as `if { ...; continue; }` instead of else-if',
            ('80170BB0', '80170D98'),
            [('''            } else if (ob->unk018 == 6 && D_801E7530[0].unk01 == 1) {
                VSUB42(ob);
            } else if (D_801E7530[0].unk01 >= 2''',
              '''                continue;
            }
            if (ob->unk018 == 6) { if (D_801E7530[0].unk01 == 1) { VSUB42(ob); continue; } }
            if (D_801E7530[0].unk01 >= 2'''),
             ('''            if (D_801E7530[0].unk01 == 8) {
                if (ob->unk018 != 0) { VSUB42(ob); }
            } else if (D_801E7530[0].unk01 == 0x2A) {''',
              '''            if (D_801E7530[0].unk01 == 8) {
                if (ob->unk018 != 0) { VSUB42(ob); }
                continue;
            }
            if (D_801E7530[0].unk01 == 0x2A) {''')]),
 's32arr': ('slot word as `extern s32 D_801EAA48[]` indexed by D_801EAB24 * 7',
            ('80170A54', '80170B04'),
            [('extern SaveSlot D_801EAA44[]; extern s16 D_801EAB24;',
              'extern SaveSlot D_801EAA44[]; extern s16 D_801EAB24; extern s32 D_801EAA48[];'),
             (FINAL_CHAIN, chain('D_801EAA48[D_801EAB24 * 7]', SHIFT, ''))]),
 'maskvar': ('slot word and shift count in locals (mask, then sh)',
             ('80170AE0', '80170B14'),
             [('    s32    dd;\n\n    /* sp28 = o->unk0B4',
               '    s32    dd;\n    s32    mask;\n    s32    sh;\n\n    /* sp28 = o->unk0B4'),
              (FINAL_CHAIN, chain('mask', 'sh',
               f'                mask = {MASK};\n                sh = {SHIFT};\n'))]),
 'shfirst': ('same locals, sh assigned before mask',
             ('80170AE0', '80170B14'),
             [('    s32    dd;\n\n    /* sp28 = o->unk0B4',
               '    s32    dd;\n    s32    mask;\n    s32    sh;\n\n    /* sp28 = o->unk0B4'),
              (FINAL_CHAIN, chain('mask', 'sh',
               f'                sh = {SHIFT};\n                mask = {MASK};\n'))]),
 'v2': ('16.0 held in the variable v2 instead of a literal',
        ('80170480', '801704A8'),
        [('            p1 = D_80290140[1];\n            wa =',
          '            p1 = D_80290140[1];\n            v2 = 16.0f;\n            wa ='),
         ('func_80149724(v, (f32)D_802004E0, 0) * 16.0f;',
          'func_80149724(v, (f32)D_802004E0, 0) * v2;'),
         ('func_80149724(v, (f32)D_802004E0, 0) * 16.0f);',
          'func_80149724(v, (f32)D_802004E0, 0) * v2);')]),
 'vb': ('1.0 in its own variable vb instead of v',
        ('801706C8', '80170810'),
        [('            v = 1.0f;\n            p1 = D_80290140[1];',
          '            vb = 1.0f;\n            p1 = D_80290140[1];'),
         ('    f32    vq;\n    s16    sv;', '    f32    vq;\n    f32    vb;\n    s16    sv;'),
         ('func_80149724(v, (f32)D_802004E0, 0) * 16.0f;',
          'func_80149724(vb, (f32)D_802004E0, 0) * 16.0f;'),
         ('func_80149724(v, (f32)D_802004E0, 0) * 16.0f);',
          'func_80149724(vb, (f32)D_802004E0, 0) * 16.0f);')]),
 'lit1': ('1.0f as a literal at both calls',
          ('801706C8', '80170810'),
          [('            v = 1.0f;\n            p1 = D_80290140[1];',
            '            p1 = D_80290140[1];'),
           ('func_80149724(v, (f32)D_802004E0, 0) * 16.0f;',
            'func_80149724(1.0f, (f32)D_802004E0, 0) * 16.0f;'),
           ('func_80149724(v, (f32)D_802004E0, 0) * 16.0f);',
            'func_80149724(1.0f, (f32)D_802004E0, 0) * 16.0f);')]),
 'v20': ('20.0 assigned to v before the first loop',
         ('8017035C', '801703A0'),
         [('    for (i = 0; i < 2; i++) {\n        if (D_80290140[i] != NULL) {\n            func_80149374(',
           '    v = 20.0f;\n    for (i = 0; i < 2; i++) {\n        if (D_80290140[i] != NULL) {\n            func_80149374('),
          ('D_802902D8.unk034.y + 20.0f;', 'D_802902D8.unk034.y + v;')]),
 'hsorder': ('-1 store between the two *hs reads',
             ('801709A0', '801709D8'),
             [('''            D_802901E4 = *hs;
            D_802901E8 = *hs;
            D_8029012E = -1;''',
               '''            D_802901E4 = *hs;
            D_8029012E = -1;
            D_802901E8 = *hs;''')]),
 'arr': ('array element read twice, no pointer local',
         ('801709A0', '801709D8'),
         [('''            hs = &D_801F1A98[D_8029F487];
            D_802901E4 = *hs;
            D_802901E8 = *hs;''',
           '''            D_802901E4 = D_801F1A98[D_8029F487];
            D_802901E8 = D_801F1A98[D_8029F487];''')]),
 'pp': ('last loop reusing the first loop\'s pp and the unk18 block\'s sv',
        ('8017103C', '80171074'),
        [('''            pq = D_80290140[i];
            if (pq != NULL) {
                svb = (s16)((u16)pq->unk2E >> 1);
                pq->unk2E = svb;
                pq->unk2C = svb;
                pq->unk1A = svb;
                pq->unk18 = svb;''',
          '''            pp = D_80290140[i];
            if (pp != NULL) {
                sv = (s16)((u16)pp->unk2E >> 1);
                pp->unk2E = sv;
                pp->unk2C = sv;
                pp->unk1A = sv;
                pp->unk18 = sv;''')]),
 'sec07': ('sec07 WITHOUT its func_8017797C() call (the pre-existing text)',
           ('801710B4', '801710D4'),
           [('if (D_802902D8.unk0DC->unk04 == 0x3E) { func_8017797C(); return; }',
             'if (D_802902D8.unk0DC->unk04 == 0x3E) { return; }')]),
}

def sh(*a):
    return subprocess.run(a, cwd=D, capture_output=True, text=True).stdout

def main():
    names = sys.argv[1:] or list(V)
    orig = open(SRC).read()
    try:
        print('final      :', sh('./w', 'score').strip())
        print('            ', [l for l in sh('./w', 'rank').splitlines() if l.startswith('sec42')][0])
        for n in names:
            what, win, subs = V[n]
            s = orig
            for old, new in subs:
                if s.count(old) != 1:
                    raise SystemExit(f'{n}: anchor not unique/absent: {old[:60]!r}')
                s = s.replace(old, new)
            open(SRC, 'w').write(s)
            print(f'\n== {n}: {what}')
            print('  ', sh('./w', 'score').strip())
            print('  ', [l for l in sh('./w', 'rank').splitlines() if l.startswith('sec42')][0])
            for l in sh('./w', 'win', *win).splitlines():
                if l[:2] in ('->', '- ', '+ '):
                    print('  ', l)
    finally:
        open(SRC, 'w').write(orig)

if __name__ == '__main__':
    main()
