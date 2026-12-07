# Globals declared in several files: the `var.py auto` pass

2026-12-08, branch `cleanup/globals`. 182 globals were declared `extern` in two or more game files and were
not in `include/variables.h`. `var.py auto` took each one whose declarations all spell the same type: the
declaration moves to the header, the local ones are removed, every object must be unchanged (`make objcheck`)
and the ROM byte-for-byte (`make verify`), and the global is committed by itself.

| | globals |
|---|---|
| now declared once, in `include/variables.h` | 99 (270 local declarations removed) |
| skipped: the files declare it differently | 67 |
| tried and undone: every file spells the type alike, but the type is a struct each file still defines for itself | 16 |

## Tried and undone

These wait on their struct (`ObjB`, `ObjC`, `Meter`, `ListB`, `ListC`, `Bank`), which `UNIFY_LOG.md` lists as
not yet shared.

| global | declaration |
|---|---|
| `D_801F6098` | `extern ObjC *D_801F6098;` |
| `D_801F8BD0` | `extern ObjB D_801F8BD0[];` |
| `D_801F9208` | `extern ObjB D_801F9208;` |
| `D_80284DC0` | `extern Meter D_80284DC0[];` |
| `D_8028D9C0` | `extern ListB D_8028D9C0;` |
| `D_8028DA40` | `extern ObjB D_8028DA40[];` |
| `D_8028F350` | `extern ListC D_8028F350;` |
| `D_8028F3D0` | `extern ObjB D_8028F3D0[];` |
| `D_8028F5A0` | `extern ObjB D_8028F5A0;` |
| `D_8028F618` | `extern ObjB D_8028F618;` |
| `D_8028F708` | `extern ObjB D_8028F708;` |
| `D_8028F828` | `extern Bank D_8028F828[];` |
| `D_80290300` | `extern Blk D_80290300;` |
| `D_802AA720` | `extern ObjB D_802AA720;` |
| `D_802AA828` | `extern ObjB D_802AA828;` |
| `D_802AA8A0` | `extern ObjB D_802AA8A0;` |

## Skipped: declared differently

Each of these is a question for the ROM (which type the code that reaches it needs), and then
`var.py land D_X --decl '...'`. `inventory_globals.md` has the per-file declarations and how they differ.

| global | the declarations |
|---|---|
| `D_80092030` | declared 3 ways: extern u16 D_80092030[]; / extern u8 D_80092030; / extern u8 D_80092030[]; |
| `D_800B7830` | declared 2 ways: extern u8 D_800B7830; / extern u8 D_800B7830[]; |
| `D_801E6910` | declared 2 ways: extern Ent D_801E6910[]; / extern Level D_801E6910[]; |
| `D_801EAB9C` | declared 2 ways: extern char *D_801EAB9C[]; / extern char *D_801EAB9C[][3]; |
| `D_801EC7BC` | declared 2 ways: extern Vec3f D_801EC7BC; / extern s32 D_801EC7BC; |
| `D_801EC878` | declared 2 ways: extern s16 D_801EC878; / extern u16 D_801EC878; |
| `D_801ED34C` | declared 2 ways: extern Sprite D_801ED34C; / extern TextCtx D_801ED34C; |
| `D_801ED400` | declared 2 ways: extern Fog D_801ED400; / extern u8 D_801ED400; |
| `D_801ED62C` | declared 2 ways: extern Entry *D_801ED62C; / extern void *D_801ED62C; |
| `D_801ED630` | declared 2 ways: extern Entry *D_801ED630; / extern void *D_801ED630; |
| `D_801ED634` | declared 2 ways: extern Entry *D_801ED634; / extern void *D_801ED634; |
| `D_801ED8D4` | declared 2 ways: extern s32 D_801ED8D4; / extern u32 D_801ED8D4; |
| `D_801ED934` | declared 2 ways: extern BallKind D_801ED934[]; / extern Slot D_801ED934[]; |
| `D_801EEB7C` | declared 2 ways: extern f32 D_801EEB7C; / extern f32 D_801EEB7C[]; |
| `D_801EF494` | declared 2 ways: extern Cue D_801EF494[]; / extern u8 D_801EF494[]; |
| `D_801EFDD0` | declared 2 ways: extern GaribGp *D_801EFDD0; / extern s32 D_801EFDD0; |
| `D_801EFDE4` | declared 2 ways: extern NmeType D_801EFDE4[]; / extern Unk12 D_801EFDE4[]; |
| `D_801F0330` | declared 2 ways: extern Kind D_801F0330[]; / extern Slot D_801F0330[]; |
| `D_801F1B24` | declared 2 ways: extern PclTex D_801F1B24[]; / extern Unk801F1B24 D_801F1B24[]; |
| `D_801F2198` | declared 2 ways: extern u8 D_801F2198[8]; / extern u8 D_801F2198[]; |
| `D_801F21A4` | declared 2 ways: extern Entry *D_801F21A4; / extern s32 D_801F21A4; |
| `D_801F21BC` | declared 2 ways: extern Cheat D_801F21BC[]; / extern Unk801F21BC D_801F21BC[]; |
| `D_801F92F8` | declared 3 ways: extern ObjB D_801F92F8; / extern struct ObjB D_801F92F8; / extern u8 D_801F92F8[]; |
| `D_801F95C8` | declared 2 ways: extern Joint D_801F95C8; / extern Vec3f D_801F95C8; |
| `D_801F95F0` | declared 2 ways: extern Joint D_801F95F0; / extern Vec3f D_801F95F0; |
| `D_801FA9B0` | declared 2 ways: extern u8 D_801FA9B0; / extern u8 D_801FA9B0[]; |
| `D_801FFC98` | declared 2 ways: extern u8 D_801FFC98; / extern u8 D_801FFC98[]; |
| `D_801FFE60` | declared 2 ways: extern Obj_80180024 D_801FFE60; / extern u8 D_801FFE60[]; |
| `D_80202240` | declared 2 ways: extern Gfx *D_80202240; / extern u8 *D_80202240; |
| `D_80202270` | declared 2 ways: extern s16 D_80202270; / extern s16 D_80202270[8]; |
| `D_802586E8` | declared 2 ways: extern s32 D_802586E8; / extern u32 D_802586E8; |
| `D_80269F3C` | declared 2 ways: extern Vtx *D_80269F3C; / extern u8 *D_80269F3C; |
| `D_802846F8` | declared 2 ways: extern char D_802846F8[]; / extern u8 D_802846F8[]; |
| `D_80289320` | declared 2 ways: extern ObjB D_80289320; / extern Spr D_80289320; |
| `D_8028DA38` | declared 2 ways: extern s32 *D_8028DA38; / extern u32 D_8028DA38; |
| `D_802900F8` | declared 2 ways: extern Vec3f D_802900F8; / extern f32 D_802900F8; |
| `D_802903C0` | declared 3 ways: extern ListR D_802903C0; / extern NodeP D_802903C0; / extern NodeR D_802903C0; |
| `D_80290430` | declared 2 ways: extern Chain D_80290430[10]; / extern PlatRec D_80290430[]; |
| `D_80296C30` | declared 3 ways: extern s32 D_80296C30; / extern u32 D_80296C30; / extern u8 D_80296C30[]; |
| `D_80297900` | declared 3 ways: extern Asset *D_80297900; / extern Src *D_80297900; / extern Thing *D_80297900; |
| `D_80297904` | declared 2 ways: extern Asset *D_80297904; / extern Thing *D_80297904; |
| `D_80297908` | declared 2 ways: extern Asset *D_80297908; / extern void *D_80297908; |
| `D_8029790C` | declared 2 ways: extern Asset *D_8029790C; / extern s32 D_8029790C; |
| `D_80297910` | declared 3 ways: extern Asset *D_80297910; / extern s32 D_80297910; / extern void *D_80297910; |
| `D_8029793C` | declared 2 ways: extern Asset *D_8029793C; / extern void *D_8029793C; |
| `D_80297BEC` | declared 2 ways: extern s32 D_80297BEC; / extern u32 D_80297BEC; |
| `D_80297BF0` | declared 2 ways: extern Asset *D_80297BF0; / extern s32 D_80297BF0; |
| `D_802988BC` | declared 2 ways: extern Asset *D_802988BC; / extern Unk80154300 *D_802988BC; |
| `D_802991A0` | declared 3 ways: extern Ambient D_802991A0; / extern Group D_802991A0; / extern Lights D_802991A0; |
| `D_802991A8` | declared 2 ways: extern List D_802991A8; / extern NodeU D_802991A8; |
| `D_80299210` | declared 2 ways: extern List D_80299210; / extern NodeF D_80299210; |
| `D_80299250` | declared 3 ways: extern ColNode D_80299250; / extern LinkJ D_80299250; / extern ListJ D_80299250; |
| `D_80299290` | declared 4 ways: extern Link D_80299290; / extern ListB D_80299290; / extern PickupList D_80299290; / extern Shadow D_80299290; |
| `D_802993A0` | declared 6 ways: extern CGroup D_802993A0; / extern GaribList D_802993A0; / extern Group D_802993A0; / extern ListC D_802993A0; / extern NodeG D_802993A0; / extern ONode D_802993A0; |
| `D_802994B0` | declared 2 ways: extern ListH D_802994B0; / extern NodeH D_802994B0; |
| `D_802996E4` | declared 3 ways: extern Skel *D_802996E4; / extern UnkC8 *D_802996E4; / extern struct ActSkel *D_802996E4; |
| `D_8029F0F0` | declared 2 ways: extern Skel *D_8029F0F0; / extern struct ActSkel *D_8029F0F0; |
| `D_8029F170` | declared 2 ways: extern Link D_8029F170; / extern PtclList D_8029F170; |
| `D_8029F43C` | declared 2 ways: extern Skel *D_8029F43C; / extern s32 D_8029F43C; |
| `D_8029F440` | declared 2 ways: extern Grid *D_8029F440[]; / extern Pal *D_8029F440[]; |
| `D_8029F460` | declared 2 ways: extern Skel *D_8029F460; / extern s32 D_8029F460; |
| `D_8029F5CC` | declared 2 ways: extern Skel *D_8029F5CC; / extern s32 D_8029F5CC; |
| `D_8029F970` | declared 2 ways: extern Skel *D_8029F970; / extern s32 D_8029F970; |
| `D_8029FA60` | declared 2 ways: extern Skel *D_8029FA60; / extern s32 D_8029FA60; |
| `D_802AA798` | declared 2 ways: extern Src *D_802AA798[2]; / extern void *D_802AA798[2]; |
| `D_802AA918` | declared 4 ways: extern Decal D_802AA918; / extern Link D_802AA918; / extern ListP D_802AA918; / extern Tip D_802AA918; |
| `D_802AA9E0` | declared 2 ways: extern Link D_802AA9E0; / extern ListQ D_802AA9E0; |

## Landed

`D_801E5894`, `D_801E5898`, `D_801E589C`, `D_801E58A0`, `D_801E58A4`, `D_801E58B4`, `D_801E58B8`, `D_801E64C0`, `D_801E64C8`, `D_801E650C`, `D_801E6598`, `D_801E65B0`, `D_801E65C0`, `D_801E65C4`, `D_801E6608`, `D_801E6614`, `D_801E7460`, `D_801E7464`, `D_801E7500`, `D_801E7620`, `D_801E7658`, `D_801E76B0`, `D_801E76D4`, `D_801E76DC`, `D_801EAA44`, `D_801EAD20`, `D_801EAD8C`, `D_801EADC8`, `D_801EAE70`, `D_801EAF00`, `D_801EC7A0`, `D_801EC7A4`, `D_801EC7E2`, `D_801EC7E3`, `D_801EC86C`, `D_801EC879`, `D_801ED403`, `D_801ED408`, `D_801ED684`, `D_801ED68C`, `D_801ED6EC`, `D_801ED74C`, `D_801ED8F0`, `D_801EE8E4`, `D_801EEB68`, `D_801EEB70`, `D_801EEB74`, `D_801EEB78`, `D_801EEBAC`, `D_801EEC14`, `D_801EF474`, `D_801EF480`, `D_801EF484`, `D_801EFCA0`, `D_801EFCCC`, `D_801EFDC0`, `D_801EFDE8`, `D_801F00A0`, `D_801F00A8`, `D_801F0238`, `D_801F19B0`, `D_801F19C0`, `D_801F1A94`, `D_801F21A0`, `D_801F21A1`, `D_801F21A8`, `D_801F21AC`, `D_801F60A0`, `D_801F6128`, `D_801F63FC`, `D_801F6400`, `D_801F6528`, `D_801F6C88`, `D_801F6CB0`, `D_801F7D84`, `D_801F7D88`, `D_801FA750`, `D_801FA754`, `D_801FA840`, `D_8025D678`, `D_80284870`, `D_80284E98`, `D_80289398`, `D_8028D7E0`, `D_8028F1FC`, `D_8028F7D8`, `D_8028F7DC`, `D_8028F82C`, `D_8029019C`, `D_80290410`, `D_80290420`, `D_802978F4`, `D_8029F5D8`, `D_802AA708`, `D_802AA7A0`, `D_802AAF60`, `D_802AAFD8`, `D_B04DA9A0`, `D_B04E3EE0`
