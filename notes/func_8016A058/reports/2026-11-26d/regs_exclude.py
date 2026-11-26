"""Alternatives to the final ws/, each applied to a clean copy and measured (python3 try.py exclude.py)."""
S='sections.c'
# ---- sec40: unkDC at 0x8016FBC8 ($a1) and 0x8016FFD8 ($a0)
F1='''    func_80145298(*(void **)((u8 *)*(void **)((u8 *)D_80290000.unkC8->unkC8 +
                                              0xC) + 0x34),
                  D_80290000.unkC8->unkDC->unk4C,
                  D_80290000.unkC8->unkDC->unk48[D_80290000.unkC8->unkDC->unk02].unk00,
                  D_80290000.unkC8->unkDC->unk48[D_80290000.unkC8->unkDC->unk02].unk02,
                  D_80290000.unkC8->unkDC->unk0C);'''
def loc1(n): return '''    %s = D_80290000.unkC8->unkDC;
    func_80145298(*(void **)((u8 *)*(void **)((u8 *)D_80290000.unkC8->unkC8 +
                                              0xC) + 0x34),
                  %s->unk4C, %s->unk48[%s->unk02].unk00,
                  %s->unk48[%s->unk02].unk02, %s->unk0C);''' % ((n,)*7)
F2='''            if (D_80290000.unkC8->unkDC->unk4C <
                D_80290000.unkC8->unkDC->unk48[D_80290000.unkC8->unkDC->unk02].unk04 + lim) {'''
def loc2(n): return '''            %s = D_80290000.unkC8->unkDC;
            if (%s->unk4C < %s->unk48[%s->unk02].unk04 + lim) {''' % ((n,)*4)
DC=('    Seg  *sg;\n    Rec  *r;\n    f32   v_40;', '    Ctx  *cx;\n    Seg  *sg;\n    Rec  *r;\n    f32   v_40;')
DC2=(DC[0], DC[1].replace('    Ctx  *cx;','    Ctx  *cx;\n    Ctx  *cy;'))
# ---- sec03
M='''        h = h + MIN(td / 2.0, 0.5);'''
DS=('    f64 td;\n    f64 drop;','    f64 td;\n    f64 step;\n    f64 drop;')
# ---- sec02
Q='''            w = sqrtf(D_802902D8.unk058.x * D_802902D8.unk058.x +
                      D_802902D8.unk058.z * D_802902D8.unk058.z) / 4.0f;
            D_802902D8.unk058.x = D_802902D8.unk058.z = 0.0f;
            func_8016049C(&D_802902D8, -w, D_802902D8.unk0D0->unk08);'''
DW='    f32 v_02;\n    f32 w;\n    s32 ec;'
def q(n): return [(S,Q,Q.replace('w = sqrtf','%s = sqrtf'%n).replace('-w,','-%s,'%n)),(S,DW,DW.replace('f32 w;','f32 %s;'%n))]
import re
src=open('/tmp/opencode/mega/regs/ws/sections.c').read()
def ren(sec,a,b):
    o=re.search(r'void %s\(void\) \{\n.*?\n\}\n'%sec, src, re.S).group(0)
    n=re.sub(r'\b%s\b'%a,b,o); out=[]; seen=False
    for l in n.split('\n'):
        mm=re.match(r'\s*f32\s+(\w+);\s*$',l)
        if mm and mm.group(1)==b:
            if seen: continue
            seen=True
        out.append(l)
    return [(S,o,'\n'.join(out))]
VARIANTS={
 'final': [],
 's40 one cx at both sites (old)': [(S,F1,loc1('cx')),(S,F2,loc2('cx')),(S,)+DC],
 's40 cx at the call only': [(S,F1,loc1('cx')),(S,)+DC],
 's40 cx at the test only': [(S,F2,loc2('cx')),(S,)+DC],
 's40 cx at the call, cy at the test': [(S,F1,loc1('cx')),(S,F2,loc2('cy')),(S,)+DC2],
 's40 test through sec42 xp': [(S,F2,loc2('xp')),(S,DC[0],'    Ctx  *xp;\n'+DC[0])],
 's03 if/else with step (old)': [(S,M,'''        step = td / 2.0;
        if (step < 0.5) {
            h = h + step;
        } else {
            h = h + 0.5;
        }'''),(S,)+DS],
 's03 if/else, quotient written twice': [(S,M,'''        if (td / 2.0 < 0.5) {
            h = h + td / 2.0;
        } else {
            h = h + 0.5;
        }''')],
 's03 step = td / 2.0; MIN(step, 0.5)': [(S,M,'        step = td / 2.0;\n        h = h + MIN(step, 0.5);'),(S,)+DS],
 's03 h += MIN(..)': [(S,M,'        h += MIN(td / 2.0, 0.5);')],
 's03 ?: written out': [(S,M,'        h = h + (td / 2.0 < 0.5 ? td / 2.0 : 0.5);')],
 's02 quotient in lim (old)': q('lim'),
 's02 quotient in v2': q('v2'),
 's02 quotient in hi': q('hi'),
 's02 quotient private': q('q02'),
 's02 w = sqrtf(); w = w / 4.0f': [(S,Q,Q.replace(') / 4.0f;',');\n            w = w / 4.0f;'))],
 's02 w = -w; f(w)': [(S,Q,Q.replace('            func_8016049C(&D_802902D8, -w,','            w = -w;\n            func_8016049C(&D_802902D8, w,'))],
 'merge sec42 w -> lim (and sec02)': ren('sec42','w','lim')+ren('sec02','w','lim'),
 'merge sec42 v2 -> lim': ren('sec42','v2','lim'),
 'merge sec33 hi -> lim': ren('sec33','hi','lim'),
 'merge sec42 v2 -> w': ren('sec42','v2','w'),
 'merge sec33 hi -> w': ren('sec33','hi','w'),
 'merge sec33 hi -> v2': ren('sec33','hi','v2'),
}
