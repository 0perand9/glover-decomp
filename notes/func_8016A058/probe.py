"""probe.py secNN [outfile] -- extract one section from sections.c into a
standalone probe C file (shared extern preamble + that one function).
Prints the ROM range for the section so the caller can pass it to secdiff."""
import re, sys, os
d = os.path.dirname(os.path.abspath(__file__)) + '/'
RANGE = {
 'sec03': ('8016A874','8016ACBC'), 'sec00': ('8016ACBC','8016AF64'),
 'sec21': ('8016AF64','8016AFB8'), 'sec01': ('8016AFB8','8016B5AC'),
 'sec28': ('8016B5AC','8016B5CC'), 'sec08': ('8016B5CC','8016B634'),
 'sec09': ('8016B634','8016B8FC'), 'sec16': ('8016B8FC','8016B9D4'),
 'sec05': ('8016B9D4','8016BAD0'), 'sec11': ('8016BAD0','8016BD34'),
 'sec04': ('8016BD34','8016BE90'), 'sec07': ('8016BE90','8016BF6C'),
 'sec14': ('8016BF6C','8016C3EC'), 'sec18': ('8016C3EC','8016C46C'),
 'sec19': ('8016C46C','8016C508'), 'sec02': ('8016C508','8016C8C0'),
 'sec20': ('8016C8C0','8016CED0'), 'sec22': ('8016CED0','8016D054'),
 'sec23': ('8016D054','8016D0EC'), 'sec24': ('8016D0EC','8016D224'),
 'sec26': ('8016D224','8016D318'), 'sec25': ('8016D318','8016D420'),
 'sec17': ('8016D420','8016D444'), 'sec27': ('8016D444','8016D604'),
 'sec30': ('8016D604','8016D8C4'), 'sec31': ('8016D8C4','8016DD44'),
 'sec32': ('8016DD44','8016DEE0'), 'sec33': ('8016DEE0','8016E790'),
 'sec34': ('8016E790','8016EAFC'), 'sec35': ('8016EAFC','8016EDD0'),
 'sec36': ('8016EDD0','8016F02C'), 'sec44': ('8016F02C','8016F908'),
 'sec37': ('8016F908','8016F9B8'), 'sec38': ('8016F9B8','8016FA98'),
 'sec39': ('8016FA98','8016FBC0'), 'sec40': ('8016FBC0','80170288'),
 'sec41': ('80170288','8017035C'), 'sec42': ('8017035C','801710D4'),
 'sec43': ('801710D4','80171480'),
}
name = sys.argv[1]
out = sys.argv[2] if len(sys.argv) > 2 else d + 'probe_' + name + '.c'
c = open(d + 'sections.c').read()
first = re.search(r'^void sec\d+\(void\) \{', c, re.M)
pre = c[:first.start()]
m = re.search(rf'void {name}\(void\) \{{\n.*?\n\}}\n', c, re.S)
if not m:
    sys.exit(f'{name}: not found in sections.c')
open(out, 'w').write(pre + m.group(0))
lo, hi = RANGE[name]
print(f'{out} {lo} {hi}')
