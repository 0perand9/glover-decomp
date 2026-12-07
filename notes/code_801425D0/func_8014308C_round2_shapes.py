import sys,itertools,subprocess,re; sys.path.insert(0,'/tmp/opencode/allc-mid/own')
from sw import score
src=open('.claude/worktrees/allc-mid/src/code_801425D0.c').read()
o='#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_8014308C.s")\n'
assert src.count(o)==1
PRE='''extern void func_80149940(void);
extern void guMtxF2L(f32 *mf, void *m);
extern f32 D_80284D74[];
'''
WORK='''            func_801C61A0(m2, p->unk34.x, p->unk34.y, p->unk34.z);
            func_80149834((MtxF *)m2);
            func_801484F0(&p->unk9C, m0);
            func_80149834((MtxF *)m0);
            func_801C5F20(m1, p->unkBC.x, p->unkBC.y, p->unkBC.z);
            func_80149834((MtxF *)m1);
            func_80149940();
            guMtxF2L(D_80284D74, (void *)p->unk1C);
            func_801498CC();
            func_801498CC();
            func_801498CC();
'''
ALLOC='''            if (p->unkC8 != NULL) {
                func_80141720((void **)&p->unk1C);
            }
            p->unk1C = (s32)func_8013FCDC(0x40, 1, "statMtx");
'''
V={
 'A_ifelse':'        if (p->unk20 == 0x3C) {\n'+ALLOC+WORK+'        } else {\n            p->unk1C = 0;\n        }\n',
 'two_ifs':'        if (p->unk20 == 0x3C) {\n'+ALLOC+'        } else {\n            p->unk1C = 0;\n        }\n        if (p->unk20 == 0x3C) {\n'+WORK+'        }\n',
 'two_ifs_b':'        if (p->unk20 != 0x3C) {\n            p->unk1C = 0;\n        } else {\n'+ALLOC+'        }\n        if (p->unk20 == 0x3C) {\n'+WORK+'        }\n',
 'ptr_if':'        if (p->unk20 == 0x3C) {\n'+ALLOC+'        } else {\n            p->unk1C = 0;\n        }\n        if (p->unk1C != 0) {\n'+WORK+'        }\n',
 'k_var':'        if (p->unk20 == k) {\n'+ALLOC+WORK+'        } else {\n            p->unk1C = 0;\n        }\n',
}
for k,v in V.items():
    body='''void func_8014308C(void) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    ActorList *l;
    Actor *p;
    s32 k = 0x3C;

    l = &D_8026A148;
    for (p = l->sentinel.unk00; p != &D_8026A148.sentinel; p = p->unk00) {
'''+v+'''    }
}
'''
    if k!='k_var': body=body.replace('    s32 k = 0x3C;\n','')
    t=src.replace(o,PRE+body)
    r,out=score(t,'func_8014308C',flags='-O2 -G0',tmn='6')
    print(k,r); 
    open('/tmp/opencode/allc-mid/g308/%s.c'%k,'w').write(t)
    if r[0]==72: print(out)
