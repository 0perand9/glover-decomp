"""Assemble head + switch + tail into one func_8016A058.

The eleven cross-case arms cannot be expressed by `break`, so each case body
gets a label and those arms `goto` it. Jumps that land in the MIDDLE of another
case (4->30, 5/11->39, 6/16->42, 7->20) target the case head here and are
flagged -- that is the remaining structural work, not a transcription gap.
"""
import os, re
d=os.path.dirname(os.path.abspath(__file__))+'/'  # was a session scratchpad; repo copy is canonical now
sec=open(d+'sections.c').read()
head=open(d+'head_wip.c').read()
tail=open(d+'tail.c').read()

CASES={3:0x8016A874,0:0x8016ACBC,21:0x8016AF64,1:0x8016AFB8,28:0x8016B5AC,
8:0x8016B5CC,9:0x8016B634,6:0x8016B8FC,5:0x8016B9D4,11:0x8016BAD0,4:0x8016BD34,
7:0x8016BE90,14:0x8016BF6C,18:0x8016C3EC,19:0x8016C46C,2:0x8016C508,20:0x8016C8C0,
22:0x8016CED0,23:0x8016D054,24:0x8016D0EC,26:0x8016D224,25:0x8016D318,17:0x8016D420,
27:0x8016D444,30:0x8016D604,31:0x8016D8C4,32:0x8016DD44,33:0x8016DEE0,34:0x8016E790,
35:0x8016EAFC,36:0x8016EDD0,37:0x8016F908,38:0x8016F9B8,39:0x8016FA98,40:0x8016FBC0,
41:0x80170288,42:0x8017035C,43:0x801710D4,44:0x8016F02C}
TGT=eval(open(d+'targets.txt').read())
ALIAS={29:1,16:6}; TAILONLY=[10,12,13,15]
DECL=re.compile(r'\s*(Vec3|Quat|Seg|Prop|Plane|Pcl|Ctx|Scene|Ctl|Obj|Rec|Actor|ONode|INode|Rig|Ent|Gbl|Tmr|Sub7530|Sub|Mode|Mat|Ply|SfxSlot|Pad190|f64|f32|s32|s16|s8|u16|u8|u32|Cam)\s+\*{0,2}\w+;\s*$')


# A case body's early exit is `j func_80171480` in the ROM -- the shared TAIL,
# not the epilogue. In a switch that is `break`, so a probe's `return;` must be
# translated or the wired function skips the tail entirely.
#
# Cross-case arms need two markers, both spelled as COMMENTS so the per-section
# probes still compile untouched:
#   /* LABEL Lfoo */         on its own line  -> emits `Lfoo:` here
#   /* TAIL-> Lfoo */ return;  or  TAIL-> case N  -> emits `goto Lfoo;`
_ARM  = re.compile(r'TAIL->\s*(?:case\s*(\d+)|(L\w+))')
_LBL  = re.compile(r'^\s*/\*\s*LABEL\s+(L\w+)\s*\*/\s*$')
def xlate(line):
    m = _LBL.match(line)
    if m: return f'  {m.group(1)}: ;'
    m = _ARM.search(line)
    if m and 'return;' in line:
        tgt = f'Lcase_{m.group(1)}' if m.group(1) else m.group(2)
        return line.replace('return;', f'goto {tgt};')
    return re.sub(r'\breturn\s*;', 'break;', line)

bodies={}
for m in re.finditer(r'void sec(\d+)\(void\) \{\n(.*?)\n\}\n', sec, re.S):
    bodies[int(m.group(1))]=m.group(2)
bodies[6]=bodies.get(16,'')

# collect every local declared by any section, deduped, for the one function
# dedupe by IDENTIFIER, not by the whole line -- sections align their
# declarations differently, so identical variables do not compare equal.
seen={}; locals_=[]; conflicts=[]
def add(line):
    t=' '.join(line.split())
    m=re.match(r'([A-Za-z_]\w*)\s+(\*{0,2})(\w+);', t)
    if not m: return
    ty, star, name = m.group(1), m.group(2), m.group(3)
    key=name; sig=ty+star
    if key in seen:
        if seen[key]!=sig: conflicts.append((name, seen[key], sig))
        return
    seen[key]=sig; locals_.append(f"{ty} {star}{name};")
# HEAD FIRST. gcc assigns stack slots in declaration order, and the ROM puts
# the head's sp28 at 0x28 and sp38 at 0x38 -- collecting the case bodies first
# pushed sp38 out to 0x58 and dragged every later slot with it (stackmap.py).
for l in head[head.index('void func_8016A058(void) {'):].splitlines()[1:]:
    if DECL.match(l): add(l)
    elif l.strip()=='': break
for b in bodies.values():
    for l in b.splitlines():
        if DECL.match(l): add(l)
for l in tail[tail.index('void tail(void) {'):].splitlines()[1:]:
    if DECL.match(l): add(l)
    elif l.strip()=='': break
for n,a,b_ in conflicts:
    print(f"  CONFLICT: {n} declared as both {a} and {b_}")

out=[]
out.append('''/* func_8016A058 -- 7,731 instructions, the largest function in the ROM.
 *
 * WORK IN PROGRESS, NOT A MATCH. Assembled from notes/func_8016A058/.
 * Do not remove the GLOBAL_ASM pragma in src/code_80165340.c until this
 * verifies byte-for-byte.
 *
 * Recovered by hand and cross-checked against a Ghidra decompile
 * (notes/func_8016A058/ghidra.c); both agree on the case layout. Every
 * D_8029_03xx "global" is a member of the Scene object at 0x802902D8.
 *
 * BLOCKER: jtbl_80107BA8 is 45 words, not the 44 splat emits. The symbol
 * named D_80107C58 must begin at 0x80107C5C. Fix glover.yaml before linking.
 *
 * The eleven cross-case arms are `goto Lcase_NN` below. Four of them really
 * land mid-body in the ROM (4->30, 5/11->39, 6/16->42, 7->20); they target
 * the case head here, which is the main structural work left.
 */
#include "types.h"
''')
decls=sec[:sec.index('void sec08(void)')]
import re as _re
_m=_re.search(r'^(extern|void|s32|f32|u8|s16)\b', decls, _re.M)
out.append(decls[_m.start():].rstrip())
out.append('\nvoid func_8016A058(void) {')
for l in locals_: out.append('    '+l)
# PROVISIONAL padding for unrecovered locals. Was 48; trimmed to 32 when
# q48 was recovered as a real local in sec42 (it was one of these). Frame
# size is 0x120 again -- keep it there; the addiu $sp must match the ROM.
# The ROM reserves locals out to 0xCF but never touches anything above 0x68, so
# the original declared aggregates that optimisation left unused. Their TOTAL
# size is measured exactly (frame 0x120 minus args, saves and the 0x28 base);
# their identity is not. Declaring them puts all 17 callee-saved slots and both
# $sp adjustments on the ROM's offsets. Replace with the real variables as they
# are identified -- see MAP.md.
out.append('    Vec3 z1; f32 z2[2];  /* PROVISIONAL: 20 bytes */')
out.append('')
hb=head[head.index('void func_8016A058(void) {'):]
hb=hb[hb.index('\n')+1:hb.rindex('\n}')]
out.append('    /* ---- head: 0x8016A058..0x8016A848, 519 insns ---- */')
for l in hb.splitlines():
    if l.strip() and not DECL.match(l): out.append(l)
out.append('\n    switch (D_802902D8.unk0D4->unk04) {')
drafted=0; words=0
# EMIT IN ROM PHYSICAL ORDER, not numeric order. gcc lays case bodies out in
# SOURCE order, so a numerically-ordered switch puts every body at the wrong
# address and nothing after the first case can align. Sorting CASES by its ROM
# start address reproduces the layout the ROM actually has.
share={}
for a,p in ALIAS.items(): share.setdefault(p,[]).append(a)
for i,addr in sorted(CASES.items(), key=lambda kv: kv[1]):
    b=bodies.get(i)
    t=TGT.get(f'sec{i:02d}')
    for L in sorted([i]+share.get(i,[])):
        out.append(f'    case {L}:')
    out.append(f'    Lcase_{i}:')
    if b:
        drafted+=1
        out.append(f'        /* 0x{addr:08X}, {t} insns */')
        for l in b.splitlines():
            if l.strip() and not DECL.match(l): out.append('    '+xlate(l))
        out.append('        break;')
    else:
        out.append(f'        /* TODO 0x{addr:08X}, {t} insns */\n        break;')
# the bare-jump cases share the default/tail, which sits after every body
for i in TAILONLY:
    out.append(f'    case {i}:   /* straight to the tail */')
out.append('    default:')
out.append('        break;')
out.append('    }\n')
tb=tail[tail.index('void tail(void) {'):]
tb=tb[tb.index('\n')+1:tb.rindex('\n}')]
out.append('    /* ---- tail: 0x80171480, 297 insns ---- */')
for l in tb.splitlines():
    if l.strip() and not DECL.match(l): out.append(l)
out.append('}')
open(d+'func_8016A058.c','w').write('\n'.join(out)+'\n')
print(f"assembled: {drafted} case bodies, {len(locals_)} locals hoisted")
