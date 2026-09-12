# Identification map of the SDK library region, 0x801BB6A0–0x801D4200

What every object in the library region is, how each identification was made,
and where the object boundaries fall. This is the working map: use it to pick
the next carve, and correct it in place when the ROM contradicts it.

## How to read the confidence column

- **proved** — the ROM itself spells it: an assert `__FILE__` string, a
  constant that only one SDK function uses, or a register block only one
  function touches.
- **high** — behaviour, call graph and data footprint all fit one reference
  function and nothing else, and the object's boundaries are pad-proved.
- **medium** — behaviour fits, but a sibling function in the same reference
  file would fit nearly as well, or one seam is a flush bet.
- **low** — placed by neighbourhood and rough shape only. Treat as a lead.

Function names and file names are separate claims. Several objects here emit no
rodata at all, so the ROM names the function (through its callers and
constants) while the file name comes from the reference decompilations'
directory layout. Those are flagged.

## Boundary method in this region

Neither of the oracles that work lower down reaches here — the last `$Revision`
rcsid stamp is at ROM 0xCF40, and there is no SN object record anywhere between
0x801BB710 and 0x801D3B38. What works:

1. **Alignment padding.** A run of `nop`s padding up to a 16-byte boundary
   between functions that are otherwise only 4-aligned is a section start, and
   therefore an object boundary. **A pad never occurs inside an object** — this
   held everywhere it could be checked, including inside the already-carved
   sprite.c, and it is what proves `__osAiDeviceBusy` is its own object.
2. **Flush boundaries.** When the previous object's last function happens to
   end 16-aligned there is no pad and the seam is invisible. Roughly 78% of
   16-aligned unpadded starts are real section starts. Every flush bet made
   while building this map is called out.
3. **`.rodata` ordering.** Rodata runs are 16-aligned and appear in the same
   order as the `.text` they belong to, so a run bounded by two assert-named
   neighbours belongs to an object in the corresponding `.text` band. This is
   what assigns the lone `30.0f` at 0x8010C670 to `aisetfreq.c` and the one at
   0x8010C690 to `viswapcontext.c`.
4. **The reference decompilations' file lists.** A file that groups exactly the
   set of functions an unpadded run contains — `timerintr.c` with its four,
   `drvrnew.c` with its eight, `string.c` with its three — is strong
   corroboration of both the grouping and the name.

## An important correction to the function inventory

**0x801BC710–0x801BF880 is not code.** It is RSP microcode, three blobs of it,
disassembled as MIPS by the splitter because it lives in `.text` (which is
where the SDK's ucode objects put it). Detecting it is easy: scan for primary
opcodes 0x12 (COP2), 0x32 (LWC2) and 0x3A (SWC2), which the main CPU never
emits. Dense runs sit at roughly

    0x801BCA40–0x801BDB80    0x801BDFC0–0x801BE5C0    0x801BEB40–0x801BF800

and the interleaved "functions" splat labels there `jal` to addresses like
`0x84001FD4`, which no MIPS `jal` from a `0x801Bxxxx` PC can reach. Every
"function" between 0x801BC710 and 0x801BF880 should be treated as ucode until
shown otherwise; that is about **60 of the 354** and they are not decompilation
work at all.

**0x801CEDB0 is not a function** either. Those eight instructions are
`viMgrMain`'s epilogue, reached by an early return — they restore `$s0`–`$s4`
and `$ra` from a frame no prologue there sets up. Expect more of these: the
splitter starts a new function at any label it cannot prove is interior.

## The map

Ranges are `[start, end)` of the object's `.text`, excluding its trailing pad.
"seam" notes only the non-obvious ones.

### 0x801BB6A0–0x801BC710 — the game's own code

Above the last rcsid stamp but below the libraries. `func_801BB9AC` is the
first function of the file whose stamp is #50; see `TU_MAP.md`.

### 0x801BC710–0x801BF880 — RSP microcode

See the correction above. Not C, not compiled, not decompilation work.

### 0x801BF880–0x801C4030 — the game's audio front end

| vram | probable identity | conf | evidence |
|---|---|---|---|
| 0x801BF88C | float helper (fixed↔float) | low | `0x4F800000` / `0x3FF00000` constants, no calls |
| 0x801BFAF4, 0x801BFB88 | angle helpers | low | both carry `0x40490000` (π) and their own rodata double |
| 0x801C0300 | audio subsystem init | medium | calls `alHeapAlloc`, `alHeapCheck`, the syn\* entry points and eleven `D_802AB0xx` globals |
| 0x801C1338, 0x801C15B8 | per-voice update | medium | drive the syn\* setters (`0x801CBBE0`–`0x801CBEE0`) |
| 0x801C2C10 | audio thread creation | high | `osCreateMesgQueue`, `osCreateThread`, `osStartThread`, `alHeapInit`, `alHeapAlloc`, `osAiSetFrequency`, `osCartRomInit`, `osDriveRomInit` in one function |
| 0x801C3198 | audio DMA / AI feed | high | `osAiGetLength`, `osAiSetNextBuffer`, `osVirtualToPhysical`, `osSendMesg` |
| 0x801C3758 | player-to-synth wiring | medium | calls the same `drvrnew.c` constructors `alSynNew` does |
| 0x801C3C34 | reverb/FX parameter setup | medium | calls `_init_lpfilter` (0x801C7EB0), carries 0x41F00000/0x447A0000 |

This block calls into libaudio but is **not** libaudio: no function here matches
a reference file's shape, and it references the game's own `D_802AB0xx` and
`D_802AD3xx` state. Treat it as game code that happens to sit above the stamp
boundary.

### 0x801C4030–0x801C6270 — `gu/` (graphics utility) and the math it uses

**Carved, and mostly matched.** Twelve objects, nine of them now built from C
and byte-exact; see `src/libultra/gu/` and the block in `glover.yaml`. Scores
below are whole-object comparisons — every word of the object's `.text`,
plus its `.rodata` where it owns any.

**Correction: `sinf` and `cosf` were listed the wrong way round.** The earlier
table had 0x801C4040 as `sinf` and 0x801C6000 as `cosf`. The ROM says the
opposite, on three independent signals:

* 0x801C4040 begins `mtc1 $zero,$f0 / c.lt.s $f0,$f12 / bc1t / mov.s / neg.s`,
  which is `|x|`. Replacing an argument by its absolute value is only valid for
  an **even** function, so this is the cosine.
* 0x801C4040 adds a half before rounding and takes it off again — the shift
  by a half period that turns the sine polynomial into a cosine.
* 0x801C6000 has a small-argument early exit (`xpt >= 0xE6`, i.e.
  |x| >= 2^-12, else `return x`) and a second one for |x| < 1.5. `sin x ≈ x`
  near zero; there is no such shortcut for cos, and 0x801C4040 has neither.

| vram | object | file | state |
|---|---|---|---|
| 0x801C4030–0x801C4038 | `sqrtf` | `gu/sqrtf.s` | **carved** as an `asm` subsegment — two instructions, `sqrt.s` in a `jr`'s delay slot, hand-written. It is the NaN-fixup target cc1 emits for the `sqrtf()` builtin. |
| 0x801C4040–0x801C4190 | **`cosf`** | `gu/cosf.c` | **84/84** — owns .rodata 0x8010C210–0x8010C268 |
| 0x801C4190–0x801C4894 | `guLookAtF`, `guLookAt` | `gu/lookat.c` | **449/449** — owns .rodata 0x8010C280–0x8010C2A0 (−1.0 and 1.0, once per function) |
| 0x801C48A0–0x801C52F8 | `guLookAtHiliteF`, `guLookAtHilite` | `gu/lookathil.c` | carved, still asm — the only one left for want of work rather than of a mechanism. Owns .rodata 0x8010C2A0–0x8010C2C8. Fully decoded in `notes/nearmiss/gu_lookathil_decode.md` |
| 0x801C5300–0x801C5580 | `guMtxF2L`, `guMtxL2F`, `guMtxIdentF`, `guMtxIdent` | `gu/mtxutil.c` | **160/160** — the four-function run is confirmed exactly as recorded |
| 0x801C5580–0x801C5708 | `guMtxCatF`, `guMtxXFMF` | `gu/mtxcatf.c` | **98/98** |
| 0x801C5710–0x801C5810 | `guMtxCatL`, `guMtxXFML` | `gu/mtxcatl.c` | **64/64** |
| 0x801C5810–0x801C5B88 | `guPerspectiveF`, `guPerspective` | `gu/perspective.c` | **222/222** — owns .rodata 0x8010C2D0–0x8010C310 |
| 0x801C5B90–0x801C5E64 | `guRotateF`, `guRotate` | `gu/rotate.c` | **confirmed as recorded**, still asm. 100/181; see `notes/nearmiss/` |
| 0x801C5E70–0x801C5F18 | `guNormalize` | `gu/normalize.c` | **42/42** |
| 0x801C5F20–0x801C5FFC | `guScaleF`, `guScale` | `gu/scale.c` | **55/55** |
| 0x801C6000–0x801C61A0 | **`sinf`** | `gu/sinf.c` | **104/104** — owns .rodata 0x8010C310–0x8010C368 |
| 0x801C61A0–0x801C6270 | `guTranslateF`, `guTranslate` | `gu/translate.c` | not carved (outside the range worked) |

**A thirteenth object has no `.text` at all.** 0x8010C270 is `__libm_qnan_f`,
four bytes of quiet NaN (0x7F810000) on their own 16-byte boundary with twelve
of padding after — which is `gu/libm_vals.s`'s `.align 4`. Both trig objects
return it for a NaN argument. It is why `cosf.c`'s pool stops at 0x8010C268
and cannot reach the next boundary: those eight bytes are the linker aligning
the *next* object, not this one's data.

**Seams.** Eight are pad-proved (0x801C4040, 0x801C48A0, 0x801C5300,
0x801C5710, 0x801C5B90, 0x801C5E70, 0x801C5F20, 0x801C6000) and four are
**flush bets**, each corroborated by something else:

* **0x801C4190** (cosf → lookat) — corroborated by the `.rodata` split:
  nothing above 0x801C4190 touches cosf's run and nothing below touches
  lookat's at 0x8010C280.
* **0x801C5580** (mtxutil → mtxcatf) — corroborated by mtxutil's function set
  closing exactly at four, and by mtxcatf's own upper pad.
* **0x801C5810** (mtxcatl → perspective) — corroborated by perspective owning
  its own `.rodata` run and by its upper pad.
* **0x801C61A0** (sinf → translate) — corroborated by the `.rodata` split.

**Where the ROM disagrees with the reference decompilations.** Nowhere
structurally. Both `decompals/ultralib` and `n64decomp/libreultra` group
exactly the function sets this ROM's pads delimit, in the same order, for every
one of the twelve objects. Two differences are worth recording and neither is
evidence about a version:

* `guMtxIdentF`, `guMtxF2L`, `guScaleF`, `guPerspectiveF` and `guRotateF` are
  **non-static `__inline`** here. Each is open-coded inside the fixed-point
  wrapper that follows it *and* kept out of line for the other objects that
  call it. The references carry them as ordinary functions; that is a build
  flag or a keyword, not a different source file.
* `gu/rotate.c` owns a `.data` run: the `static float` at 0x801F43A0
  (0x3C8EFA35 = pi/180 as a float) on its own 16-byte boundary with twelve
  zero bytes after. Non-`const`, so `.data` and not `.rodata`. That run is
  what blocks decompiling the object — owning it means splitting `main_data`.

### 0x801C62B0–0x801C7EA8 — `os/` core

| vram | object | file | conf |
|---|---|---|---|
| 0x801C62B0 | `osGetCount` | `os/getcount.s` | **proved** — `mfc0 $v0, $9` |
| 0x801C62C0 | `osInvalDCache` | `os/invaldcache.s` | medium |
| 0x801C6370–0x801C63D0 | **96 bytes of zeros** | — | anomaly, see below |
| 0x801C63D0 | `__osSetGlobalIntMask` or `osSetIntMask` | `os/…intmask` | medium — writes MI_INTR_MASK (0xA430000C) through `__OSGlobalIntMask` (0x801F43E0) |
| 0x801C6470 | `osWritebackDCache` | `os/writebackdcache.s` | high |
| 0x801C64F0 | `osWritebackDCacheAll` | `os/writebackdcacheall.s` | medium |
| 0x801C6520 | `osCreateMesgQueue` | `os/createmesgqueue.c` | **high** — nine instructions initialising both queue heads to `__osThreadTail` (0x801F43F0), then count/first/msg |
| 0x801C6550 | `osCreateThread` | `os/createthread.c` | high — plants the address of 0x801C6F60 as the thread's return address, appends to the active queue under `__osDisableInt` |
| 0x801C6620–0x801C6F6C | `__osException`, `send_mesg`, `__osEnqueueAndYield`, `__osEnqueueThread`, `__osPopThread`, `__osDispatchThread` | `os/exceptasm.s` | **high** — six functions, no pads between them; the first reads MI_INTR, MI_INTR_MASK, SP_STATUS, VI_CURRENT, AI_STATUS, PI_STATUS and SI_STATUS in one jump-table dispatch, which is the exception handler and nothing else |
| 0x801C6F70, 0x801C6F90 | `__osDisableInt`, `__osRestoreInt` | `os/interrupt.s` | **proved** — `mfc0 $12`, clear/or the IE bit, `mtc0` |
| 0x801C6FB0 | `osDestroyThread` | `os/destroythread.c` | medium |
| 0x801C7080 | `osGetTime` | `os/gettime.c` | high — `osGetCount` plus the 64-bit counter base at 0x802AD5E0 |
| 0x801C7110–0x801C732C | `osInitialize` (+ one accessor) | `os/initialize.c` | **high** — installs exception vectors at 0x80000000/0x80/0x100/0x180 from `__osException`, reads the ROM header through `osPiRawReadIo`, drives `__osSiRawReadIo`/`__osSiRawWriteIo` and writes the boot globals at 0x80000300 |
| 0x801C7330, 0x801C73B0, 0x801C73C0, 0x801C73D0 | CP0 accessors (`getsr`/`setsr`/`getfpccsr`/`setfpccsr`/`getconfig`) | `os/*.s` | low — four tiny handwritten objects, not yet told apart |
| 0x801C7430 | `osRecvMesg` | `os/recvmesg.c` | **high** |
| 0x801C7560 | `osSendMesg` | `os/sendmesg.c` | **high** |
| 0x801C7690 | `osSetEventMesg` | `os/seteventmesg.c` | high — writes `__osEventStateTab` (0x802AD560), the table `send_mesg` reads |
| 0x801C76F0 | `osSetThreadPri` | `os/setthreadpri.c` | high — `__osDequeueThread` + `__osEnqueueThread` + `__osEnqueueAndYield`, and it is what `osCreateViManager`/`osCreatePiManager` bracket their thread creation with |
| 0x801C77C0 | `osSetTimer` | `os/settimer.c` | high |
| 0x801C7860 | `osStartThread` | `os/startthread.c` | high |
| 0x801C7980 | `osStopThread` | `os/stopthread.c` | medium |
| 0x801C7A40 | `__osDequeueThread` | `os/thread.c` | **high** — thirteen instructions, and the reference's `thread.c` holds exactly this one function |
| 0x801C7A80–0x801C7D78 | `__osTimerServicesInit`, `__osTimerInterrupt`, `__osSetTimerIntr`, `__osInsertTimer` | `os/timerintr.c` | **high** — four functions, no pads, and the reference file holds exactly those four in that order |
| 0x801C7D80 | `__osSetCompare` | `os/setcompare.s` | **proved** — `mtc0 $a0, $11` |
| 0x801C7D90 | `osVirtualToPhysical` | `os/virtualtophysical.c` | **carved, 21/21** |
| 0x801C7DF0 | `__osProbeTLB` | `os/probetlb.s` | **carved** (as an `asm` subsegment — it is handwritten: `tlbp`, `tlbr`, free use of `$at`, no frame) |

**The 96-byte hole at 0x801C6370–0x801C63D0** is not an alignment pad: pads in
this region are 4, 8 or 12 bytes. Ninety-six zero bytes sitting between two
functions is either an object whose content is all zeros or a region the
splitter failed to label. Worth resolving before anything is carved across it.

### 0x801C7EB0–0x801CC010 — `audio/`

| vram | object | file | conf |
|---|---|---|---|
| 0x801C7EB0–0x801C86D8 | `_init_lpfilter`, `alFxNew`, `alEnvmixerNew`, `alLoadNew`, `alResampleNew`, `alAuxBusNew`, `alMainBusNew`, `alSaveNew` | `audio/drvrnew.c` | **high** — eight functions, no pads between them, and the reference file holds exactly those eight in that order. Each constructor stores a (handler, param) function-pointer pair, and those pairs are what name the objects below |
| 0x801C86E0–0x801C91E4 | the load filter: handler, ADPCM and raw decoders, param | `audio/load.c` | **high** — `alLoadNew` stores 0x801C86E0 and 0x801C8EC0 as its pair; the `0x38E38E39` magic is division by 9, the ADPCM frame size |
| 0x801C91F0–0x801C92FC | `alAuxBusPull`, `alAuxBusParam` | `audio/auxbus.c` | **high** — the pair `alAuxBusNew` stores |
| 0x801C9300–0x801C9D00 | the envelope mixer | `audio/env.c` | **carved** (names itself via assert) |
| 0x801C9D00–0x801CA028 | cents/ratio conversion, 3 functions | `audio/cents2ratio.c` | medium — a log2 table plus ten pooled doubles; called from `env.c` |
| 0x801CA030 | `__assert` | — | **proved** — the IRIX assert handler every asserting object calls |
| 0x801CA040 | `alFilterNew` | `audio/filter.c` | **high** — seven instructions storing handler/param/type; the reference's `filter.c` holds exactly this one function |
| 0x801CA060–0x801CA1D0 | `alMainBusPull`, `alMainBusParam` | `audio/mainbus.c` | **high** — the pair `alMainBusNew` stores |
| 0x801CA1D0–0x801CA47C | `alResamplePull`, `alResampleParam` | `audio/resample.c` | **high** — the pair `alResampleNew` stores |
| 0x801CA480–0x801CB054 | the FX/reverb filter | `audio/reverb.c` | **carved** (names itself) |
| 0x801CB060–0x801CB188 | the save filter | `audio/save.c` | **carved** (names itself) |
| 0x801CB190–0x801CB22C | `alInit`, `alClose`, `alHeapInit`, `alHeapAlloc`-family | `audio/sl.c` + heap | medium — `alInit` sets `alGlobals` (0x801F46D0) and calls `alSynNew`; four functions, no pads |
| 0x801CB240 | heap accessor | `audio/heapcheck.c` | low |
| 0x801CB280 | `alHeapDBAlloc`/`alHeapAlloc` | `audio/heapalloc.c` | medium |
| 0x801CB2D0 | small audio helper | — | low |
| 0x801CB310–0x801CB9A8 | the synthesizer | `audio/synthesizer.c` | **carved** (names itself) |
| 0x801CB9B0 | `alSynGetPriority`/`alSynFreeVoice` | `audio/syn*.c` | low |
| 0x801CBA00–0x801CBBDC | `alSynAllocVoice` (+ its helper) | `audio/synallocvoice.c` | medium |
| 0x801CBBE0 | `alSynStartVoice` | `audio/synstartvoice.c` | medium |
| 0x801CBC60 | `alSynStopVoice` | `audio/synstopvoice.c` | medium |
| 0x801CBD00 | `alSynSetVol` | `audio/synsetvol.c` | medium |
| 0x801CBD90 | `alSynSetPitch` | `audio/synsetpitch.c` | medium |
| 0x801CBE50 | `alSynSetPan` | `audio/synsetpan.c` | medium |
| 0x801CBEE0 | `alSynSetFXMix` | `audio/synsetfxmix.c` | medium |
| 0x801CBF70 | `alSynAllocFX` | `audio/synallocfx.c` | high — it is the only caller of `alFxNew` outside `drvrnew.c` |

The `syn*` block is nine one-function objects, each calling the same
synthesizer-internal at 0x801CB78C. The reference has one file per function
with exactly these names; which function is which within the block is medium
confidence, resting on argument shape rather than anything the ROM spells.

### 0x801CC010–0x801CE2E4 — `sp/` (the sprite library)

`spColor` 0x801CC010, `spClearAttribute` 0x801CC030, `spScale` 0x801CC050 (each
its own object), then the carved `sprite.c` at 0x801CC0D0–0x801CE2E4.

### 0x801CE2F0–0x801CF410 — carved this session

`aigetlen.c`, `aisetfreq.c`, `aisetnextbuf.c`, `ai.c`, `sptask.c`, `sp.c`,
`spsetstat.c`, `spsetpc.c`, `sprawdma.c`, `sptaskyield.c`, `sptaskyielded.c`,
`spgetstat.c`, `vigetcurrframebuf.c`, `vi.c`, `vigetnextframebuf.c`,
`vimgr.c`, `getthreadpri.c`, `vigetcurrcontext.c`, `visetevent.c`,
`visetmode.c`, `visetspecial.c`, `visetyscale.c`, `viswapbuf.c`,
`viswapcontext.c`, `viblack.c`. See `glover.yaml` for each one's evidence.

### 0x801CF410–0x801D0480 — `io/` SI, controller and EEPROM

| vram | object | file | conf |
|---|---|---|---|
| 0x801CF410 | `__osSiRawReadIo` | `io/sirawread.c` | **carved** |
| 0x801CF4A0 | `__osSiDeviceBusy` | `io/si.c` | proved (function), medium (file) |
| 0x801CF4C0 | `__osSiRawWriteIo` | `io/sirawwrite.c` | **carved** |
| 0x801CF530–0x801CF70C | `osContStartReadData`, `osContGetReadData`, `__osPackReadData` | `io/contreaddata.c` | high — three functions, no pads; they bracket `__osSiRawStartDma` with `__osSiGetAccess`/`__osSiRelAccess` and read `__osContPifRam` at 0x802AE900 |
| 0x801CF710 | `__osSiRawStartDma` | `io/sirawdma.c` | **carved** |
| 0x801CF7D0–0x801CF8B8 | `__osSiCreateAccessQueue`, `__osSiGetAccess`, `__osSiRelAccess` | `io/siacs.c` | **high** — three functions, no pads, exactly the shape of `piacs.c` at 0x801D1B60 |
| 0x801CF8C0–0x801CFBCC | `osContInit`, `__osContGetInitData`, `__osPackRequestData` | `io/controller.c` | high — the first waits on `osGetTime`/`osSetTimer` before its first `__osSiRawStartDma`, which is `osContInit`'s signature |
| 0x801CFBD0 | `osEepromProbe` | `io/conteepprobe.c` | medium |
| 0x801CFC50–0x801D002C | `osEepromWrite`, `__osPackEepWriteData` (+1) | `io/conteepwrite.c` | medium |
| 0x801D0030–0x801D0278 | `osEepromRead`, `__osPackEepReadData` | `io/conteepread.c` | medium |
| 0x801D0280 | `osEepromLongWrite` | `io/conteeplongwrite.c` | medium |
| 0x801D0370 | `osEepromLongRead` | `io/conteeplongread.c` | medium |
| 0x801D03E0 | `osPiRawReadIo` | `io/pirawread.c` | **carved** |

### 0x801D0480–0x801D1D00 — `io/` PI, devmgr, 64DD; `os/` odds

| vram | object | file | conf |
|---|---|---|---|
| 0x801D0480 | `osCreatePiManager` | `io/pimgr.c` | **high** — same setup sequence as `osCreateViManager`, and it stores 0x801D0610/0x801D06E0/0x801D13E0 into the device-manager record as its dma/edma/thread entries |
| 0x801D0610 | `__osPiRawStartDma` | `io/pirawdma.c` | **high** — PI_DRAM_ADDR/CART_ADDR/RD_LEN/WR_LEN plus `osRomBase` |
| 0x801D06E0 | `__osEPiRawStartDma` | `io/epirawdma.c` | **high** — same, plus the four domain registers |
| 0x801D08B0 | `osPiStartDma` | `io/pidma.c` | high — `osPiGetCmdQueue` then `osJamMesg`/`osSendMesg` |
| 0x801D0950 | `osJamMesg` | `os/jammesg.c` | high — `osSendMesg`'s twin, differing only in which end of the ring it writes |
| 0x801D0A90 | `osPiGetCmdQueue` | `io/pigetcmdq.c` | **high** — eight instructions returning `&__osPiDevMgr.cmdQueue` if initialised |
| 0x801D0AB0 | `osCartRomInit` | `io/cartrominit.c` | **high** — reads the cartridge header through `osPiRawReadIo` at 0xB0000000 and fills an `OSPiHandle` |
| 0x801D0B90 | `osLeoDiskInit` | `io/leodiskinit.c` | high — the same, over the 0xA5000000 (64DD) block |
| 0x801D0C90–0x801D1318 | `__osLeoInterrupt` and helpers | `io/leointerrupt.c` | medium — three functions, the ASIC registers 0xA5000508/0xA5000510, `__osEPiRawStartDma` |
| 0x801D1320 | `osDriveRomInit` | `io/driverominit.c` | high — the same shape again over 0xA6000000 |
| 0x801D13E0–0x801D1798 | `__osDevMgrMain` (+1) | `io/devmgr.c` | **high** — the seven-entry jump table at 0x8010C6EC dispatches inside it, and it is the thread entry `osCreatePiManager` installs |
| 0x801D17A0 | `__osSetGlobalIntMask` | `os/setglobalintmask.c` | medium |
| 0x801D17F0 | `__osResetGlobalIntMask` | `os/resetglobalintmask.c` | medium |
| 0x801D1830 | `osYieldThread` | `os/yieldthread.c` | low |
| 0x801D1880 | `osEPiRawReadIo` | `io/epirawread.c` | **proved** — it asserts, and the `__FILE__` string at 0x8010C714 is `epirawread.c` |
| 0x801D1A10 | `osEPiRawWriteIo` | `io/epirawwrite.c` | high — instruction-for-instruction the read function with the transfer reversed, and it does not assert (consistent with only eleven objects asserting) |
| 0x801D1B60–0x801D1C48 | `__osPiCreateAccessQueue`, `__osPiGetAccess`, `__osPiRelAccess` | `io/piacs.c` | **high** |
| 0x801D1C50 | `osEPiStartDma` | `io/epidma.c` | high |

### 0x801D1D00–0x801D4200 — `libc/`

| vram | object | file | conf |
|---|---|---|---|
| 0x801D1D00 | `bcopy` | `libc/bcopy.s` | high — 199 instructions, no symbol references, called by `osSpTaskLoad` |
| 0x801D2020 | `bzero` | `libc/bzero.s` | **high** — called by `__osViInit`, `osCartRomInit`, `osLeoDiskInit` and `osDriveRomInit`, each of which clears a handle |
| 0x801D20C0 | `strchr` | `libc/string.c` | **proved** — `_Printf` calls it on the flag string `" +-#0"` at 0x8010C730 |
| 0x801D20F8 | `strlen` | `libc/string.c` | **proved** — same object, called by `_Putfld` |
| 0x801D211C | `memcpy` | `libc/string.c` | **proved** — same object, called by `_Litob` and the `sprintf` callback |
| 0x801D2150–0x801D21DC | `sprintf` + its output callback | `libc/sprintf.c` | **high** — 22 instructions taking the address of the 13-instruction callback and passing both to `_Printf` |
| 0x801D21E0 | `_Printf` | `libc/xprintf.c` | **proved** — owns `" +-#0"` at 0x8010C730, the `{1,2,4,8,0x10}` flag-bit table at 0x8010C738 and `"hlL"` at 0x8010C750 |
| 0x801D2750 | `_Putfld` | `libc/xprintf.c` | **proved** — same object, and the 84-entry conversion jump table at 0x8010C758 is its `switch (code)` |
| 0x801D2C10 | `_Litob` | `libc/xlitob.c` | high — called by `_Putfld`, drives the 64-bit divide helpers, uses `memcpy` |
| 0x801D2E60–0x801D3018 | two long-long conversion helpers | `libc/llcvt.c` | medium — called by both `_Ldtob` and `_Litob` |
| 0x801D3020 | `_Ldtob` | `libc/xldtob.c` | **proved** — owns the powers-of-ten table 10…1e256 at 0x8010C8B0 and the `"NaN"`/`"Inf"` strings at 0x8010C8F8 |
| 0x801D3460 | `_Ldunscale` | `libc/xldtob.c` | high — same object, 38 instructions, called only by `_Ldtob` |
| 0x801D34F8 | `_Genld` | `libc/xldtob.c` | high — same object, owns the `"0"` pad string at 0x8010C910 and the divide-by-ten magic constants |
| 0x801D3AA0, 0x801D3B40, 0x801D41A0 | `__ull_div` / `__ull_rem` / `__ll_div`-family wrappers | `libc/ll.c` | medium |
| 0x801D3B60 | `__ull_divremi` | `libc/ll.c` | **high** — 399 instructions, and the table at 0x8010C070 it indexes is a significant-bit-count lookup (`0,1,2,2,3,3,3,3,4×8,5×16,6×16…`), which is the divide normalisation step |

Note that the ROM puts those four long-long routines in **four separate
objects** (pads between all of them), where the reference keeps them in one
`ll.c`. Recorded as an observation; do not read a version claim into it.

## Where the oracles stood

- rcsid stamps: **useless here**, as documented — nothing above ROM 0xCF40.
- SN object records: **useless here** — none between 0x801BB710 and
  0x801D3B38.
- assert `__FILE__` names: **exhausted** — the eleven were already known, and
  this pass found no twelfth.
- alignment padding: **the workhorse.** It partitioned the whole region and was
  never once contradicted.
- inter-section rodata padding: confirmed two more section ends
  (`"lein"`, `"_p__winminor"`, `"therr\0___thr +-#0"`, `"\0__alloc"` — the last
  at 0x8010C8A8, ending `_Putfld`'s jump table and starting `_Ldtob`'s pool).
- rodata **ordering** (not padding): new here, and it earned its keep twice —
  it assigned the lone `30.0f` runs at 0x8010C670 and 0x8010C690 to
  `aisetfreq.c` and `viswapcontext.c` by nothing but their position between two
  assert-named neighbours.
