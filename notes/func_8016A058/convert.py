"""Re-apply the global->member conversions to a C fragment (stdin -> stdout).
Ports section bodies written against the older extern spellings up to the
current types.h. Evidence for each conversion is in types.h's comments."""
import re, sys
REP = [
 ('D_8029F9A0','D_8029F978.flags'),
 ('D_8029F9A4','D_8029F978.unk02C'),
 ('D_8029F9A8','D_8029F978.unk030'),
 ('D_8029F9AC','D_8029F978.unk034'),
 ('D_8029F9B0','D_8029F978.unk034.y'),
 ('D_8029F9B4','D_8029F978.unk034.z'),
 ('D_8029F9B8v','D_8029F978.unk040'),
 ('D_8029F9B8','D_8029F978.unk040.x'),
 ('D_8029F9D0','D_8029F978.unk058'),
 ('D_8029F9E0v','D_8029F978.unk068'),
 ('D_8029F9E0','D_8029F978.unk068'),
 ('D_8029F9EC','D_8029F978.unk074'),
 ('D_8029F9F4','D_8029F978.unk07C'),
 ('D_8029FA00','D_8029F978.unk088'),
 ('D_8029FA44','D_8029F978.unkCC'),
 ('D_8029FA48f','D_8029F978.unk0D0'),
 ('D_8029FA48','D_8029F978.unk0D0'),
 ('D_8029FA4C','D_8029F978.unk0D4'),
 ('D_8029FA50','D_8029F978.unk0D8'),
 ('D_80290394','D_802902D8.unk0BC.x'),
 ('D_80290350','D_802902D8.unk078'),
 ('D_8029035C','D_802902D8.unk084'),
 ('D_8028FBFA','D_8028FBD8.unk22'),
 ('D_8028FBDC','D_8028FBD8.unk04'),
 ('D_8028FBE0','D_8028FBD8.unk08'),
 ('D_8028FBEA','D_8028FBD8.unk12'),
 ('D_8028FBEE','D_8028FBD8.unk16'),
 ('D_802900DC','D_80290000.unkDC'),
 ('D_802900E0p','D_80290000.unkE0'),
 ('D_802900E0','D_80290000.unkE0'),
 ('D_802900E4','D_80290000.unkE4'),
 ('D_8028FBDA','D_8028FBD8.unk02'),
]
c = sys.stdin.read()
for old, new in REP:
    c = re.sub(rf'(?<![\w.]){old}(?![\w])', new, c)
c = re.sub(r'(?<![\w.])D_8028FBD8(?!\.)(?![\w])', 'D_8028FBD8.unk00', c)
c = c.replace('*D_8029F978.unk0D0', 'D_8029F978.unk0D0->unk00')
c = c.replace('D_8029F978.unk0D0[2]', 'D_8029F978.unk0D0->unk08')
c = c.replace('D_8029F978.unk0D0[3]', 'D_8029F978.unk0D0->unk0C')
c = c.replace('D_80290168.unk04', 'D_8029014C[1].unk04')
c = c.replace('D_80290168.handle', 'D_8029014C[1].handle')
c = c.replace('D_80290168.unk10', 'D_8029014C[1].unk10')
c = c.replace('&D_80290168', '&D_8029014C[1]')
sys.stdout.write(c)
