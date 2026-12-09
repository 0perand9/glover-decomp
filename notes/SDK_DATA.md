# The SDK objects' data: who owns what, and what is defined in C

Scope: the prebuilt SDK objects (`src/libultra/`, `src/libaudio/`, `src/sp/`,
`src/libgcc/`; text 0x801C4030..0x801D4200). The game objects' data is
someone else's and is not touched here. Recipe: `notes/STITCH_FREE.md`.

Evidence used for each claim, in this order: who references the address
(`notes/stitchfree/xref.py dump`, every relocation of the verified build);
the bytes; the 16-byte alignment the original linker gave each object's
`.data`/`.rodata` (every SDK seam carved so far starts on 16); the order of
the objects' text (a `.data` sibling is emitted at its text position, so the
data must ascend with it); and the two reference decompilations for names
and types only (`notes/SDK_REFERENCES.md`). Where a reference disagrees with
the ROM, the ROM is followed and the difference is written down below.

## Where the SDK's `.data` starts

Everything below 0x801F43A0 is referenced only by game objects or by blob
words (the last game words are 0x801F4384..0x801F43A0, six pointers into
0x801F4190..0x801F4358 that nothing else uses). The first SDK address is
gu/rotate.c's pi/180 at 0x801F43A0 (already C). From there to the end of
`.data` at 0x801F5680 every referenced address is the SDK's except
0x801F4790/0x801F47B8 (osViModeTable and its +0x28, named by the game's
`code_8017F25C.c` as `D_801F4790`/`D_801F47B8`).

## `.data`, 0x801F43A0..0x801F5680

| vram | bytes | owner | what | status before this branch |
|---|---|---|---|---|
| 0x801F43A0 | 0x10 | gu/rotate.c | pi/180 | C |
| 0x801F43B0 | 0x20 | os/exceptasm.s | 0x801F43B0 is read by the exception handler (D_801C6630) only: the hardware-interrupt table. Hand-written assembly; stays a blob (`main_data_b`) | blob |
| 0x801F43D0 | 0x14 + 0xC pad | os/initialize.c | osClockRate, osViClock, __osShutdown, **__OSGlobalIntMask** (0x801F43E0 = 0x003FFF01 = OS_IM_ALL) | first three C; the mask was in `main_data_a` |
| 0x801F43F0 | 0x18 + 0x8 pad | os/thread.c | __osThreadTail {NULL, -1}, __osRunQueue and __osActiveQueue (both &__osThreadTail, already relocations in the blob), __osRunningThread, __osFaultedThread (0x801F4404, read by exceptasm only) | blob |
| 0x801F4410 | 0x4 + 0xC pad | os/timerintr.c | __osTimerList = &__osBaseTimer (0x802AD600, a relocation in the blob) | blob |
| 0x801F4420 | 0x190 | libaudio/drvrnew.c | the six effect tables | C |
| 0x801F45B0 | 0x100 | libaudio/env.c | eqpower[128] (s16, read by _pullSubFrame only) | blob |
| 0x801F46B0 | 0x18 + 0x8 pad | libaudio/reverb.c | L_INC[3] = {16, 16, 32}, then three f32 0.0, -10.0, 0.0 | blob, unreferenced |
| 0x801F46D0 | 0x4 + 0xC pad | libaudio/sl.c | alGlobals | blob |
| 0x801F46E0 | 0x6 + 0xA pad | sp/sprite.c | prev_bmbuf, sp_attr (u16) | blob |
| 0x801F46F0 | 0x1 + 0xF pad | io/aisetnextbuf.c | | C |
| 0x801F4700 | 0x68 | io/vi.c | | C |
| 0x801F4768 | 0x8 | pad | | filler |
| 0x801F4770 | 0x1C + 0x4 pad | io/vimgr.c | __osViDevMgr | C (pad in blob) |
| 0x801F4790 | 0xD20 | io/vitbl.c (no text) | osViModeTable[42] | blob |
| 0x801F54B0 | 0x4 + 0xC pad | io/siacs.c | | C (pad in filler) |
| 0x801F54C0 | 0x4 + 0xC pad | io/controller.c | | C (pad in blob) |
| 0x801F54D0 | 0x50 | io/vimodentsclan1.c (no text) | osViModeNtscLan1 | blob |
| 0x801F5520 | 0x50 | io/vimodepallan1.c (no text) | osViModePalLan1 | blob |
| 0x801F5570 | 0x50 | io/vimodempallan1.c (no text) | osViModeMpalLan1 | blob |
| 0x801F55C0 | 0x28 + 0x8 pad | io/pimgr.c | __osPiDevMgr, **__osPiTable** (0x801F55DC), **__osCurrentHandle[2]** = {&CartRomHandle, &LeoDiskHandle} (0x801F55E0, raw words in the blob) | first C, the rest blob |
| 0x801F55F0 | 0x4 + 0xC pad | io/piacs.c | | C (pad in blob) |
| 0x801F5600 | 0x50 | libc/xprintf.c | | C |
| 0x801F5650 | 0x30 | libc/xlitob.c | | C |

Ownership arguments, per row that changes:

- **__OSGlobalIntMask is initialize.c's.** It is flush against __osShutdown
  (0x801F43DC + 4), and the twelve zero bytes after it reach the 16-byte
  line where thread.c's block starts; both references define it in
  initialize.c directly after __osShutdown. The old cut put the boundary
  at 0x801F43E0 only because the first three were what that carve needed.
  Its readers (setintmask.s, exceptasm.s, leointerrupt.c and the two
  global-int-mask accessors) all sit elsewhere in text with their own data
  or none, so position is the deciding evidence.
- **thread.c** owns 0x801F43F0..0x801F4408: the block is referenced by
  thirteen os objects and exceptasm, so the reference table cannot pick an
  owner; position does (between initialize.c and timerintr.c in text, as in
  data) and both references define exactly these five, in this order, in
  thread.c. The ROM agrees on every value.
- **timerintr.c** owns 0x801F4410: the word holds 0x802AD600, inside the
  `.bss` block timerintr.c's own code addresses (0x802AD5E0..0x802AD600 plus
  the 0x20-byte timer at 0x802AD600), and position fits.
- **eqpower is env.c's** (only _pullSubFrame reads it).
- **0x801F46B0..0x801F46C8 is reverb.c's.** Nothing references it. It sits
  between env.c's and sl.c's data, so its owner is one of the objects with
  text between them (assert, filter, mainbus, resample, reverb, save, sl).
  The words are {16, 16, 32} and three floats {0.0, -10.0, 0.0}; the
  references' reverb.c has a file-scope `L_INC[3]` whose values work out to
  16, 16, 32, and three function-scope initialised f32 statics in
  `_loadOutputBuffer` with exactly these values -- six values, same order,
  and no other candidate defines initialised data. Nothing reads any of
  them, which is why the ROM has no reference to the block.
- **alGlobals is sl.c's**, **prev_bmbuf/sp_attr sprite.c's**: closed by
  reference.
- **osViModeTable** (0x801F4790, 42 entries of 0x50, closing exactly at
  siacs.c's flag) and the three single modes are text-less objects. The
  table is referenced only by the game; the three singles only by vi.c's
  __osViInit. One object per mode, as both references have it: each is a
  whole 0x50 on a 16-byte line, so the ROM cannot tell one object from
  three; the references' file split is taken.
- **__osPiTable and __osCurrentHandle are pimgr.c's.** They are flush behind
  __osPiDevMgr (0x801F55C0 + 0x1C, then + 4), the eight bytes after them
  reach the 16-byte line where piacs.c's flag is, and both references
  define all three in pimgr.c in this order. The ultralib version has an
  `ALIGNED(0x8)` on __osCurrentHandle; here it lands on 0x801F55E0 anyway,
  so the ROM cannot see it.

## `.rodata`

The SDK's runs are already C except: 0x8010C064 (12 bytes of linker debris),
0x8010C170..0x8010C210 (two copies of an exp/log series table and five
floats; referenced by nothing anywhere, owner not established -- left),
0x8010C268..0x8010C280 (cosf.c's alignment and gu/libm_vals.s, assembly),
0x8010C370..0x8010C440 (exceptasm.s's and setintmask.s's tables, assembly),
and the pads/debris after individual objects (listed in `glover.yaml`).

## `.bss`

Referenced SDK addresses below sptask.c's 0x802AD630: __osFinalrom 0x802AD3A0
(initialize.c), __osThreadSave 0x802AD3B0 (0x1B0; read by exceptasm), the
event table 0x802AD560 (seteventmesg.c), timerintr.c's block
0x802AD5E0..0x802AD620, sprite.c's four scissor words 0x802AD620..0x802AD630.
The last game reference below them is 0x802AB000 (code_801BB710).

## The IDO audio objects (merged from main, notes/FUNCTION_REGIONS.md)

FUNCTION_REGIONS.md gives their `.data` as 0x801F3E00-0x801F46D0. Measured
after the merge with xref.py, the three objects (code_801BF800,
code_801C2C10, code_801C3710) reference 0x801F3E00..0x801F41F8 and nothing
at or above 0x801F43A0. Their text lies below gu/'s and data follows text
order, so their data must end by gu/rotate.c's pi/180 at 0x801F43A0, which
was C on main before this branch, as was drvrnew.c's block at 0x801F4420.
Everything this branch defines in 0x801F43A0..0x801F46D0 is the SDK's by the
table above, so the upper bound in that note is wider than the references
show. This branch does not touch their .rodata 0x8010C170-0x8010C200, their
.data below 0x801F43A0 or at 0x801F0000-0x801F008C, their .bss (0x802AB010..,
0x802AD370, 0x802B0000..), or jtbl_80100040.

## Landed on feat/data-sdk

- .data, all C: os/initialize.c (+__OSGlobalIntMask), os/thread.c (five),
  os/timerintr.c (__osTimerList), libaudio/env.c (eqpower), libaudio/reverb.c
  (L_INC + three statics), libaudio/sl.c (alGlobals), sp/sprite.c (two),
  io/pimgr.c (+__osPiTable, __osCurrentHandle), and four text-less objects:
  io/vitbl.c (osViModeTable[42]), io/vimodentsclan1.c, io/vimodepallan1.c,
  io/vimodempallan1.c. Every 16-byte pad behind an SDK object is now that
  object's --pad-data16 / --pad-rodata16 tail.
- .rodata: xldtob.c emits _Genld's "0" and its tail.
- .bss: sprite.c's scissor words, initialize.c's __osFinalrom,
  seteventmesg.c's __osEventStateTab[15], kdebugserver.c's __osThreadSave
  (text-less), timerintr.c's five commons (new SDK_COMM_IN_ORDER in the
  Makefile).

## Left, and why (updated after the second round)

- Assembly in the SDK, and staying so (both references carry them as `.s`):
  os/exceptasm.s's `.data` `__osHwIntTable` (0x801F43B0, five one-word slots
  -- the handler loads slot 1 at offset 4, so this is the references'
  pre-VERSION_J layout, not the later {handler, sp} pairs) and its `.rdata`
  `__osIntOffTable` (0x8010C3F0) and `__osIntTable` (0x8010C410), with no
  `__osCauseTable_pt` (non-final-ROM only in the references, consistent with
  `__osFinalrom`); os/setintmask.s's `__osRcpImTable` (0x8010C370); and
  gu/libm_vals.s's `__libm_qnan_f` (0x8010C270). Each is now a subsegment
  named for its object, and the zeros ahead of each are the lower C
  object's trailing `.align` (cosf.c, sinf.c), as everywhere else here.
- 0x8010C200..0x8010C210 is IDO's: 0x8010C200 is read only by
  code_801C3710's func_801C3C34, nothing reads the rest, and IDO's text
  precedes cosf.c's, so the block sits in IDO's run. Left to feat/ido-audio.
- 0x8010C064 (linker debris after code_801BB710's run): not SDK.
- Done in the second round: io/controller.c's six commons and
  `__osEepPifRam` (conteepread.c, the references' file; the ROM cannot tell
  it from conteepwrite.c) via SDK_COMM_IN_ORDER; `__osDiskHandle` defined in
  leodiskinit.c, the references' file, laid out after LeoDiskHandle the same
  way. Every SDK `.bss` address from 0x802AD3A0 up is now defined by an
  object; what remains in the fillers there is alignment.

## Shift test (notes/stitchfree/shift_sdk.sh, result shift_result_sdk.txt)

16 bytes padded at the head of os/initialize.c's .data and a 16-byte static
at the head of its .bss, so every SDK address from 0x801F43D0 (.data) and
0x802AD3A0 (.bss) up has to move +16 / +32. Result, after giving vi.c's
vi[2] its size in symbol_addrs.txt (it had left D_801F4702 and D_801F4732
pinned as numbers, referenced by nothing): 2879 symbols defined by objects
in the region all moved; no pinned name inside the extents; 386 of 386
references to the extents followed; no image word changed that is not a
relocation site. The 22 references that did not follow are to three game
names above the SDK's data (D_801F5690, D_80269F70, D_802994B0), outside
scope. The seven word-aligned raw hits not at a relocation site are all in
the asset pack (ROM >= 0xF6680). Not tested: .rodata (no pad was put there).
