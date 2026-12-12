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
0x801BB710 and 0x801D3B38. **That upper endpoint is the address of the first
record, not the end of the evidence**: there are three SN records at 0x801D3B38,
0x801D419C and 0x801D41CC, and they prove two of the seams in the libgcc
cluster. See "The `ll.c` question, answered" below. What works:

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
| 0x801C48A0–0x801C52F8 | `guLookAtHiliteF`, `guLookAtHilite` | `gu/lookathil.c` | **landed as C 2026-10-30, byte-exact on the first pass of the reference text** — 664+55 instructions and .rodata 0x8010C2A0–0x8010C2C8 (five pooled doubles) in one object. The decode that made it a transcription is `notes/history/nearmiss/gu_lookathil_decode.md`; it held up instruction for instruction, with one prose slip (the FTOFRAC8 clamp is the 127.0f its own quoted hex shows, not "254.0") |
| 0x801C5300–0x801C5580 | `guMtxF2L`, `guMtxL2F`, `guMtxIdentF`, `guMtxIdent` | `gu/mtxutil.c` | **160/160** — the four-function run is confirmed exactly as recorded |
| 0x801C5580–0x801C5708 | `guMtxCatF`, `guMtxXFMF` | `gu/mtxcatf.c` | **98/98** |
| 0x801C5710–0x801C5810 | `guMtxCatL`, `guMtxXFML` | `gu/mtxcatl.c` | **64/64** |
| 0x801C5810–0x801C5B88 | `guPerspectiveF`, `guPerspective` | `gu/perspective.c` | **222/222** — owns .rodata 0x8010C2D0–0x8010C310 |
| 0x801C5B90–0x801C5E64 | `guRotateF`, `guRotate` | `gu/rotate.c` | **landed as C 2026-10-30, 181/181** — the blocker was the arm of the source: `xxsine/yxsine/zxsine` as macros (pre-K SDK text), not named locals; see `notes/history/nearmiss/gu_rotate_100of181.c` |
| 0x801C5E70–0x801C5F18 | `guNormalize` | `gu/normalize.c` | **42/42** |
| 0x801C5F20–0x801C5FFC | `guScaleF`, `guScale` | `gu/scale.c` | **55/55** |
| 0x801C6000–0x801C61A0 | **`sinf`** | `gu/sinf.c` | **104/104** — owns .rodata 0x8010C310–0x8010C368 |
| 0x801C61A0–0x801C6270 | `guTranslateF`, `guTranslate` | `gu/translate.c` | not carved (outside the range worked) |
| 0x801C6270–0x801C62B0 | `guSprite2DInit` | `gu/usprite.c` | **16/16** — a leaf that fills a `uSprite` member by member. Identified by its callers, not its body: both call sites (0x8014B50C, 0x8014B650) follow it with the display-list word 0x09000018, i.e. `gSPSprite2DBase` carrying `sizeof(uSprite)`. 12-byte pad below (proof); flush above against the hand-written `os/getcount.s`. File name is the references', not the ROM's — no rodata |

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
  zero bytes after. Non-`const`, so `.data` and not `.rodata`. That run was
  said to block decompiling the object — it did not: the object landed
  2026-10-30 with `main_data` split (now `main_data` → 0xF53A0, the rotate
  `.data` subsegment, and `main_data_b` from 0xF53B0), the twelve pad bytes
  emitted by the object's own `--pad-data16`.

### 0x801C62B0–0x801C7EA8 — `os/` core

**Fully carved.** Every object below has its own subsegment, and every
boundary is pad-proved except the four marked *flush*. The whole block
partitions into 29 objects; `glover.yaml` carries the evidence for each.

| vram | object | file | conf |
|---|---|---|---|
| 0x801C62B0 | `osGetCount` | `os/getcount.s` | **proved** — `mfc0 $v0, $9`. Assembly |
| 0x801C62C0 | `osInvalDCache` | `os/invaldcache.s` | **proved** — cache ops 0x15/0x11/0x01 over D, 0x2000/16. Assembly |
| 0x801C6370–0x801C63D0 | `os/parameters.s` — 96 zero bytes | `os/parameters.s` | **proved** — see below. Assembly |
| 0x801C63D0 | `osSetIntMask` | `os/setintmask.s` | **proved** — it is the only SDK function that indexes `__osRcpImTable`, and it does: `srl $t0, $t0, 15` then `lhu $t2, %lo(0x8010C370)($t2)`. Assembly |
| 0x801C6470 | `osWritebackDCache` | `os/writebackdcache.s` | high — cache 0x19, D. Assembly |
| 0x801C64F0 | `osWritebackDCacheAll` | `os/writebackdcacheall.s` | high. Assembly |
| 0x801C6520 | `osCreateMesgQueue` | `os/createmesgqueue.c` | **matched 9/9** |
| 0x801C6550 | `osCreateThread` | `os/createthread.c` | **matched 52/52**. Upper seam *flush* |
| 0x801C6620–0x801C6F6C | `__osException`, `send_mesg`, `__osEnqueueAndYield`, `__osEnqueueThread`, `__osPopThread`, `__osDispatchThread` | `os/exceptasm.s` | **high** — six functions, no pads. Hand-written kernel assembly; will never be C |
| 0x801C6F70, 0x801C6F90 | `__osDisableInt`, `__osRestoreInt` | `os/interrupt.s` | **proved**. Assembly |
| 0x801C6FB0 | `osDestroyThread` | `os/destroythread.c` | **matched 51/51** |
| 0x801C7080 | `osGetTime` | `os/gettime.c` | **matched 33/33** |
| 0x801C7110–0x801C7320 | `osInitialize` **alone** | `os/initialize.c` | high — not yet matched, see below. Upper seam *flush* |
| 0x801C7320 | `__osGetSR` | `os/getsr.s` | **proved** — `mfc0 $v0, $12; jr $ra; nop`. Assembly |
| 0x801C7330 | `osInvalICache` | `os/invalicache.s` | **proved** — cache 0x10/0x00 over I, 0x4000/32. Assembly |
| 0x801C73B0 | `__osSetFpcCsr` | `os/setfpccsr.s` | **proved** — `cfc1 $v0, $31; ctc1 $a0, $31`. Assembly. *Flush* both sides |
| 0x801C73C0 | `__osSetSR` | `os/setsr.s` | **proved** — `mtc0 $a0, $12; nop`. Assembly |
| 0x801C73D0 | `osMapTLBRdb` | `os/maptlbrdb.s` | **proved** — `tlbwi` into index 31 mapping 0xC0000000. Assembly |
| 0x801C7430 | `osRecvMesg` | `os/recvmesg.c` | **matched 73/73** |
| 0x801C7560 | `osSendMesg` | `os/sendmesg.c` | **matched 76/76**. Upper seam *flush* |
| 0x801C7690 | `osSetEventMesg` | `os/seteventmesg.c` | **matched 23/23** |
| 0x801C76F0 | `osSetThreadPri` | `os/setthreadpri.c` | **matched 50/50** |
| 0x801C77C0 | `osSetTimer` | `os/settimer.c` | **matched 37/37** |
| 0x801C7860 | `osStartThread` | `os/startthread.c` | **landed as C 2026-10-30, 70/70** — the missing word was never in the C: old gas never swaps the first instruction after a noreorder block into the following branch's delay slot; fixup_asm pass `_old_gas_no_swap_after_noreorder` now emulates that under `--sdk`. History in `notes/history/nearmiss/startthread_69of70.c` |
| 0x801C7980 | `osStopThread` | `os/stopthread.c` | **matched 45/45** |
| 0x801C7A40 | `__osDequeueThread` | `os/thread.c` | **matched 13/13** |
| 0x801C7A80–0x801C7D78 | `__osTimerServicesInit`, `__osTimerInterrupt`, `__osSetTimerIntr`, `__osInsertTimer` | `os/timerintr.c` | **matched whole** — 21/21, 79/79, 24/24, 66/66 |
| 0x801C7D80 | `__osSetCompare` | `os/setcompare.s` | **proved** — `mtc0 $a0, $11`. Assembly |
| 0x801C7D90 | `osVirtualToPhysical` | `os/virtualtophysical.c` | **matched 21/21** |
| 0x801C7DF0 | `__osProbeTLB` | `os/probetlb.s` | **carved** as assembly |

Two rows of the previous map were wrong and are corrected above:

- **0x801C63D0 is `osSetIntMask`**, not `__osSetGlobalIntMask`. The latter is a
  separate object at 0x801D17F0.
- **`initialize.c` is `osInitialize` alone**, ending at 0x801C7320. What the
  map counted as "one accessor" inside it is `os/getsr.s`, its own object.
  The four "CP0 accessors, not yet told apart" are five, and all five are now
  identified instruction-for-instruction against the reference `.s` files.

**The 96-byte hole at 0x801C6370–0x801C63D0 is `os/parameters.s`.** Resolved.
That file consists of `ABS()` directives binding the boot globals — `leoBootID`
at 0x800001A0, then `osTvType`, `osRomType`, `osRomBase`, `osResetType`,
`osCicId`, `osVersion`, `osMemSize` and `osAppNMIBuffer` through 0x8000031C —
to fixed absolute addresses in the boot block, followed by a trailing
`.space 0x60`. `ABS()` emits no bytes, so that `.space` *is* the object's
entire `.text` contribution: exactly 96 zero bytes. This explains the thing
that made it look anomalous — neither end sits at an alignment that 96 bytes
could be padding to, because it is content, not padding. The same boot globals
are the ones `osInitialize` writes at 0x80000300, which independently confirms
the object is linked in.

**`osInitialize` is the one unmatched C object left in this block** (132
instructions). It is not blocked on anything in `os/`: it needs a handful of
boot-global declarations plus two symbols that live in the `libc/` range
another subsystem owns — the 64-bit divide helper at 0x801D3B40, which gcc
emits itself and would need an alias in `hardcoded_syms.txt`, and `bzero` at
0x801D2020. Left for whoever owns that range to coordinate with. Its shape is
already legible: save/patch SR and FPCSR, spin on `__osSiRawReadIo` /
`__osSiRawWriteIo` against 0x1FC007FC, copy the 16 bytes at `__osException`
into each of the four exception vectors at 0x80000000/0x80/0x100/0x180,
writeback and invalidate those 0x190 bytes, `osMapTLBRdb`, read the ROM header
through `osPiRawReadIo`, then derive the counter frequency (the constants
0x02F5B2D2 and 0x02E6025C are the NTSC and PAL counts per second) and clear
`osAppNMIBuffer` with `bzero` when the reset type says cold boot.

### 0x801C7EB0–0x801CC010 — `audio/`

| vram | object | file | conf |
|---|---|---|---|
| 0x801C7EB0–0x801C86DC | `_init_lpfilter`, `alFxNew`, `alEnvmixerNew`, `alLoadNew`, `alResampleNew`, `alAuxBusNew`, `alMainBusNew`, `alSaveNew` | `audio/drvrnew.c` | **carved** — six of eight byte-exact (46/44/35/23/23/17). `_init_lpfilter` (39/41) and `alFxNew` (289/294) keep pragmas for ONE word each, the same word twice: cc1 lowers the signed 16-bit `lp->fc >> 1` as lhu/sll 16/sra 17 where the ROM has lh/sra 1, one word LONGER. Not a spelling and not a hazard nop — a compiler difference; see notes/history/LIBAUDIO.md and notes/fixup_asm-sdk-narrow-shift.patch. Upper seam PAD-proved; all seven interior seams unpadded. `_init_lpfilter` is a non-static `inline`, emitted out-of-line AND expanded into `alFxNew`. Filter type ids read off the ROM: ADPCM **0**, resample 1, save 3, envmix 4, fx 5, aux 6, main 7 — the id nothing passes is 2 |
| 0x801C86E0–0x801C91E4 | `alAdpcmPull`, `alRaw16Pull`, `alLoadParam`, static `_decodeChunk` | `audio/load.c` | **carved** — all four byte-exact (273/231/107/94). Pad-proved both seams. Emits no .rodata/.data/.bss at all. Recovered `ALLoadFilter` (0x48, exactly the size `alSynNew` pins), `ALWaveTable`, `ALADPCMBook`, `ALRawLoop`, `ALADPCMloop`, `ADPCM_STATE`, `ALDMAproc`. The `0x38E38E39` magic is a SIGNED divide by 9 at both sites |
| 0x801C91F0–0x801C92FC | `alAuxBusPull`, `alAuxBusParam` | `audio/auxbus.c` | **carved** — both byte-exact. Pad-proved both seams |
| 0x801C9300–0x801C9D00 | the envelope mixer | `audio/env.c` | **carved** (names itself via assert) |
| 0x801C9D00–0x801CA028 | `_ldexpf`, `_getRate`, `_getVol` | **NOT a separate object** | **this row was wrong.** There is no `cents2ratio.c`: these three are the tail of `env.c`, which is ONE TU running 0x801C9300–0x801CA028 with seven functions and owning rodata 0x8010C480–0x8010C580. Proved by a full linked verify — see notes/history/LIBAUDIO.md and notes/libaudio-env-onefile.patch (applied; git history). The old rodata-alignment argument for a split is retracted: env.c's pool at 0x8010C4D8 is 0x18 bytes and ends exactly at 0x8010C4F0, so the log2 table's 16-alignment is arithmetic, not a section start. `_frexpf`/`_ldexpf` are non-static `__inline__`, which is why the ROM holds bodies no `jal` reaches |
| 0x801CA030 | `__assert` | `libultra/debug/assert.c` | **carved** — 2/2, and it is a STUB: `jr $ra` plus its delay nop. Pad-proved 8 bytes each side. Which archive owned it is still not settled by the ROM; placed under `debug/` because that is where the references keep `__assert`, and nothing in the build depends on the choice |
| 0x801CA040 | `alFilterNew` | `audio/filter.c` | **carved** — byte-exact. Pad-proved both seams. It pins ALFilter's tail: `inp`/`outp` are the halfwords at +0x0C/+0x0E, `type` the word at +0x10 |
| 0x801CA060–0x801CA1D0 | `alMainBusPull`, `alMainBusParam` | `audio/mainbus.c` | **carved** — both byte-exact. Pad-proved below, *flush* above |
| 0x801CA1D0–0x801CA47C | `alResamplePull`, `alResampleParam` | `audio/resample.c` | **carved** — both byte-exact (123/123, 48/48). FLUSH below (backed by the `alResampleNew` registration), one-word PAD above. Owns rodata 0x8010C580–0x8010C5B0; cc1's pool is 4 bytes short of the run, so the trailing align pad is carried as its own splat blob |
| 0x801CA480–0x801CB054 | the FX/reverb filter | `audio/reverb.c` | **carved** (names itself) |
| 0x801CB060–0x801CB188 | the save filter | `audio/save.c` | **carved** (names itself) |
| 0x801CB190–0x801CB23C | `alInit`, `alClose`, `alLink`, `alUnlink` | `audio/sl.c` | **carved** — all four byte-exact. Pad-proved both seams, and all three interior starts are non-16-aligned so the grouping is proved, not bet. The heap is NOT in this object |
| 0x801CB240–0x801CB274 | `alHeapInit` **alone** | `audio/heapinit.c` | **carved** — byte-exact, pad-proved both seams. The map guessed `heapcheck.c` here, which is wrong -- this is the heap constructor. Where `alHeapCheck` lives was not established; note its reference body is entirely `_DEBUG`-guarded and this build has `_DEBUG` off, so it would compile to a two-instruction `return 0` |
| 0x801CB280–0x801CB2C8 | `alHeapDBAlloc` **alone** | `audio/heapalloc.c` | **carved** — byte-exact, pad-proved both seams |
| 0x801CB2D0 | small audio helper | — | low |
| 0x801CB310–0x801CB9A8 | the synthesizer | `audio/synthesizer.c` | **carved** (names itself) |
| 0x801CB9B0 | `alSynAddPlayer` | `audio/synaddplayer.c` | **carved** — 20/20. A list insert into `drvr->head` bracketed by `osSetIntMask`, writing `drvr->curSamples` into the client's `samplesLeft`. NOT `alSynGetPriority`/`alSynFreeVoice`. PAD below, FLUSH above |
| 0x801CBA00–0x801CBBDC | `alSynAllocVoice`, static `_allocatePVoice` | `audio/synallocvoice.c` | **carved** — both byte-exact (74/74, 46/46). The interior seam is PROOF, not a bet: 0x801CBB28 is 8 mod 16 so it cannot be an object head. Both outer seams FLUSH. Recovered `ALVoiceConfig`; `PVoice::vvoice` retyped to `ALVoice *`. `ALVoice`'s total size is still not pinned |
| 0x801CBBE0 | `alSynStopVoice` | `audio/synstopvoice.c` | **carved** — byte-exact. Type 0x0F |
| 0x801CBC60 | `alSynStartVoice` | `audio/synstartvoice.c` | **carved** — byte-exact. Type 0x0E |
| 0x801CBD00 | `alSynSetPitch` | `audio/synsetpitch.c` | **carved**, still asm — 35/36, see below. Type 0x07, f32 payload |
| 0x801CBD90 | `alSynSetVol` | `audio/synsetvol.c` | **carved** — byte-exact. Type 0x0B, the only one with four arguments |
| 0x801CBE50 | `alSynSetFXMix` | `audio/synsetfxmix.c` | **carved** — byte-exact. Type 0x10 |
| 0x801CBEE0 | `alSynSetPan` | `audio/synsetpan.c` | **carved** — byte-exact. Type 0x0C |
| 0x801CBF70 | `alSynAllocFX` | `audio/synallocfx.c` | **carved** — 37/37, returns the `ALFx *` it built. Indexes the aux-bus array by 0x4C = sizeof(ALAuxBus) and calls `alMainBusParam`, not `alAuxBusParam`. FLUSH below, 12-byte PAD above |

**The `syn*` setter block names itself, and the map had it transposed in
pairs.** Every one of these objects stores its message type as an immediate --
`addiu $v0, $zero, N` then `sh $v0, 0x8(update)` -- so the ROM spells which
function is which, and six rows above were corrected from it:

| vram | type id | is | map said |
|---|---|---|---|
| 0x801CBBE0 | 0x0F `AL_FILTER_STOP_VOICE` | `alSynStopVoice` | start |
| 0x801CBC60 | 0x0E `AL_FILTER_START_VOICE` | `alSynStartVoice` | stop |
| 0x801CBD00 | 0x07 `AL_FILTER_SET_PITCH` | `alSynSetPitch` | setvol |
| 0x801CBD90 | 0x0B `AL_FILTER_SET_VOLUME` | `alSynSetVol` | setpitch |
| 0x801CBE50 | 0x10 `AL_FILTER_SET_FXAMT` | `alSynSetFXMix` | setpan |
| 0x801CBEE0 | 0x0C `AL_FILTER_SET_PAN` | `alSynSetPan` | setfxmix |

Three things corroborate independently of the type ids: only 0x801CBD00 moves
an `f32` (`mtc1`/`swc1`), only 0x801CBD90 takes a fourth argument and converts
it with `_timeToSamples`, and the two `u8` setters mask with `andi 0xFF`.

All seven objects in the block share one shape -- return at once if the virtual
voice has no physical voice, allocate a parameter message, fill it, and hand it
to the voice's channel knob as an `AL_FILTER_ADD_UPDATE`. The shared call is
`__allocParam` at 0x801CB78C, in `synthesizer.c`; `alSynAddPlayer` at
0x801CB9B0 is the exception and calls only `osSetIntMask`.

### 0x801CC010–0x801CE2E4 — `sp/` (the sprite library)

Three one-function objects, each padded out to its own 16-byte boundary, then
the carved `sprite.c` at 0x801CC0D0–0x801CE2E4. None of the three emits
rodata, so the file names are the reference's layout and not the ROM's.
`spSetAttribute` is NOT a fourth: it is the first function of this ROM's
`sprite.c` (0x801CC0D0), where the reference gives it a file of its own.

| vram | object | file | state |
|---|---|---|---|
| 0x801CC010–0x801CC028 | `spColor` | `sp/color.c` | **6/6** — 12-byte pad below, 8-byte pad above |
| 0x801CC030–0x801CC044 | `spClearAttribute` | `sp/clearattribute.c` | **5/5** — 8-byte pad below, 12-byte pad above |
| 0x801CC050–0x801CC0CC | `spScale` | `sp/spscale.c` | **31/31** — 12-byte pad below, 4-byte pad above. The one object of the three that needs the SDK assembler regime: inline `lui`/`mtc1` 1.0f and two FP compare/`bc1t` sites with hazard nops (8/31 without `--sdk`) |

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
| 0x801CF530–0x801CF70C | `osContStartReadData`, `osContGetReadData`, `__osPackReadData` | `io/contreaddata.c` | **matched 34/34, 39/39, 46/46** — owns no data; the PIF image and the two bytes it reads are `controller.c`'s |
| 0x801CF710 | `__osSiRawStartDma` | `io/sirawdma.c` | **carved** |
| 0x801CF7D0–0x801CF8B8 | `__osSiCreateAccessQueue`, `__osSiGetAccess`, `__osSiRelAccess` | `io/siacs.c` | **high** — three functions, no pads, exactly the shape of `piacs.c` at 0x801D1B60 |
| 0x801CF8C0–0x801CFBCC | `osContInit`, `__osContGetInitData`, `__osPackRequestData` | `io/controller.c` | **matched 103/103, 45/45, 47/47** — owns its `.data` flag at 0x801F54C0; its six commons at 0x802AE8C0–0x802AE941 stay `extern` in the `.bss` filler because their ROM order is not expressible under `--sort-common=ascending` (IO_REST_NOTES, correction 7) |
| 0x801CFBD0 | `osEepromProbe` | `io/conteepprobe.c` | **matched 29/29** |
| 0x801CFC50–0x801D002C | `osEepromWrite`, `__osPackEepWriteData`, `__osEepStatus` | `io/conteepwrite.c` | **matched 98/98, 49/49, 101/101** — the pre-2.0J shape throughout; `__osEepStatus` (0x801CFE9C) fills an `OSContStatus` |
| 0x801D0030–0x801D0278 | `osEepromRead`, `__osPackEepReadData` | `io/conteepread.c` | **matched 101/101, 47/47** — `__osEepPifRam` (0x802AE950, 0x40) is still `extern` in the `.bss` filler; the references define it here and nothing in the ROM separates this object from `conteepwrite.c` as its owner |
| 0x801D0280 | `osEepromLongWrite` | `io/conteeplongwrite.c` | **matched 57/57** |
| 0x801D0370 | `osEepromLongRead` | `io/conteeplongread.c` | **matched 28/28** |
| 0x801D03E0 | `osPiRawReadIo` | `io/pirawread.c` | **carved** |

### 0x801D0480–0x801D1D00 — `io/` PI, devmgr, 64DD; `os/` odds

| vram | object | file | conf |
|---|---|---|---|
| 0x801D0480 | `osCreatePiManager` | `io/pimgr.c` | **high** — same setup sequence as `osCreateViManager`, and it stores 0x801D0610/0x801D06E0/0x801D13E0 into the device-manager record as its dma/edma/thread entries |
| 0x801D0610 | `__osPiRawStartDma` | `io/pirawdma.c` | **high** — PI_DRAM_ADDR/CART_ADDR/RD_LEN/WR_LEN plus `osRomBase` |
| 0x801D06E0 | `__osEPiRawStartDma` | `io/epirawdma.c` | **high** — same, plus the four domain registers |
| 0x801D08B0 | `osEPiStartDma` | `io/epidma.c` | **matched 37/37** — the EXTENDED entry point: three arguments, message types 15/16, plants the `OSPiHandle` at +0x14, then `osPiGetCmdQueue` and `osJamMesg`/`osSendMesg`. This row used to read `osPiStartDma` / `io/pidma.c`; it and the 0x801D1C50 row were the wrong way round (IO_REST_NOTES correction 3). File name is the references', not the ROM's — the object emits no rodata |
| 0x801D0950 | `osJamMesg` | `os/jammesg.c` | high — `osSendMesg`'s twin, differing only in which end of the ring it writes |
| 0x801D0A90 | `osPiGetCmdQueue` | `io/pigetcmdq.c` | **high** — eight instructions returning `&__osPiDevMgr.cmdQueue` if initialised |
| 0x801D0AB0 | `osCartRomInit` | `io/cartrominit.c` | **high** — reads the cartridge header through `osPiRawReadIo` at 0xB0000000 and fills an `OSPiHandle` |
| 0x801D0B90 | `osLeoDiskInit` | `io/leodiskinit.c` | high — the same, over the 0xA5000000 (64DD) block |
| 0x801D0C90–0x801D1318 | `__osLeoInterrupt`, `__osLeoAbnormalResume`, `__osLeoResume` | `io/leointerrupt.c` | **matched 323/323, 52/52, 45/45** — owns `leoDiskStack` (.bss 0x802AFC60, 0x1000), the stack `os/exceptasm.s` loads into `$sp`; nothing in the image takes `__osLeoInterrupt`'s address |
| 0x801D1320 | `osDriveRomInit` | `io/driverominit.c` | high — the same shape again over 0xA6000000 |
| 0x801D13E0–0x801D1798 | `__osDevMgrMain` (+1) | `io/devmgr.c` | **high** — the seven-entry jump table at 0x8010C6EC dispatches inside it, and it is the thread entry `osCreatePiManager` installs |
| 0x801D17A0 | `__osResetGlobalIntMask` | `os/resetglobalintmask.c` | **matched 18/18** — the map had this and the next row SWAPPED; see below |
| 0x801D17F0 | `__osSetGlobalIntMask` | `os/setglobalintmask.c` | **matched 16/16**. Upper seam *flush* |
| 0x801D1830 | `osYieldThread` | `os/yieldthread.c` | **matched 18/18** |
| 0x801D1880 | `osEPiRawReadIo` | `io/epirawread.c` | **proved** — it asserts, and the `__FILE__` string at 0x8010C714 is `epirawread.c` |
| 0x801D1A10 | `osEPiRawWriteIo` | `io/epirawwrite.c` | high — instruction-for-instruction the read function with the transfer reversed, and it does not assert (consistent with only eleven objects asserting) |
| 0x801D1B60–0x801D1C48 | `__osPiCreateAccessQueue`, `__osPiGetAccess`, `__osPiRelAccess` | `io/piacs.c` | **high** |
| 0x801D1C50 | `osPiStartDma` | `io/pidma.c` | **matched 42/42** — the PLAIN entry point: seven arguments, message types 11/12, fills pri/retQueue/dramAddr/devAddr/size and stores zero at +0x14. This row used to read `osEPiStartDma` / `io/epidma.c`, which is the object at 0x801D08B0. 8-byte pads both sides, both proofs. File name is the references', not the ROM's |

**The two global interrupt mask accessors were swapped in this map.** The ROM
settles it on a constant rather than on shape. 0x801D17A0 builds `~mask | 0x401`
with a `nor`/`ori` pair before its `and`, and 0x401 is `OS_IM_RCP` — that is
`~(mask & ~OS_IM_RCP)` by De Morgan, which is the *clearing* operation, so it
is `__osResetGlobalIntMask`. 0x801D17F0 is a plain `or` that never mentions
`OS_IM_RCP`, because turning a bit on cannot drop the RCP bits the way turning
one off could; that is the setter. The two-instruction length difference
between the objects is exactly that `nor`/`ori` pair.

`osYieldThread` at 0x801D1830 also pins two layout facts used throughout the
`os/` carve: its `sh $a1, 0x10($v1)` with `$a1 = 2` makes `OSThread.state` a
**u16 at offset 0x10**, and its queue argument `&__osRunQueue` at 0x801F43F8
lands directly above the two words of `__osThreadTail` at 0x801F43F0, with
`__osActiveQueue` and `__osRunningThread` following at 0x801F43FC and
0x801F4400 — the declaration order of the reference's `thread.c`.

### 0x801D1D00–0x801D4200 — `libc/`

| vram | object | file | conf |
|---|---|---|---|
| 0x801D1D00 | `bcopy` | `libc/bcopy.s` | **carved as `asm`** — hand-written, not C: no frame, free `$at`, trapping `add`, `b` for `j` |
| 0x801D2020 | `bzero` | `libc/bzero.s` | **carved as `asm`** — hand-written too (no frame, `$at`, `swl`). Upper seam is **flush** |
| 0x801D20C0 | `strchr` | `libc/string.c` | **carved, 14/14** |
| 0x801D20F8 | `strlen` | `libc/string.c` | **carved, 9/9** |
| 0x801D211C | `memcpy` | `libc/string.c` | **carved, 10/10** |
| 0x801D2150–0x801D21DC | `sprintf` + its output callback | `libc/sprintf.c` | **carved, 35/35** |
| 0x801D21E0 | `_Printf` | `libc/xprintf.c` | **proved** — owns `" +-#0"` at 0x8010C730, the `{1,2,4,8,0x10}` flag-bit table at 0x8010C738 and `"hlL"` at 0x8010C750 |
| 0x801D2750 | `_Putfld` | `libc/xprintf.c` | **proved** — same object, and the 84-entry conversion jump table at 0x8010C758 is its `switch (code)` |
| 0x801D2C10 | `_Litob` | `libc/xlitob.c` | **landed as C, 145/145** — pad-proved both sides; body matches the clone text (re-verified 2026-10-30 by scoring the adapted libreultra text: full match); the function name is the reference's, not the ROM's |
| 0x801D2E60–0x801D3018 | `ldiv`, `lldiv` | `libc/ldiv.c` | **carved, 110/110** — NOT `llcvt.c`; see the correction below |
| 0x801D3020 | `_Ldtob` | `libc/xldtob.c` | **landed as C 2026-10-30, 272/272** (ce139f1) — owns the powers-of-ten ladder 10…1e256 at 0x8010C8B0 and `"NaN"`/`"Inf"` at 0x8010C8F8/FC; the six-word residual closed on STATEMENT structure, not spelling (see the file header) |
| 0x801D3460 | `_Ldunscale` | `libc/xldtob.c` | **carved, 38/38** |
| 0x801D34F8 | `_Genld` | `libc/xldtob.c` | **landed as C 2026-10-30, 360/360** (d406728) — the libreultra reference text, adapted with repo names, matched first try; the `"0"` pad at 0x8010C910 stays in main_rdata2c2e and is referenced by name |
| 0x801D3AA0 | `__divdi3` | libgcc, **not** `libc/ll.c` | **carved** — named by cc1 itself; `lldiv`'s matched call site lands here |
| 0x801D3B40 | `__udivdi3` | libgcc, **not** `libc/ll.c` | **carved, 8/8** |
| 0x801D41A0 | `__umoddi3` | libgcc, **not** `libc/ll.c` | high — passes the address of a local as the remainder pointer and returns what was stored |
| 0x801D3B60 | `__udivmoddi4` | libgcc, **not** `libc/ll.c` | **high** — 399 instructions; it reads a fifth argument off the stack at sp+0x18 and stores the remainder through it only when non-null, which is libgcc's signature exactly. The bit-count table at 0x8010C070 is its normalisation step |

#### The `ll.c` question, answered

**Four separate objects: confirmed. But they are not `ll.c`, and that is why.**
`__divdi3`, `__udivdi3`, `__udivmoddi4` and `__umoddi3` are the *compiler's*
64-bit integer runtime, not the SDK's. libgcc is built one function per object
(libgcc2.c compiled once per `-DL_<name>`), so one object per routine is the
normal and expected layout, and no disagreement with any SDK version is
involved. The reference decompilations' `ll.c` is a different file that happens
to declare similarly-named wrappers.

The names are not inferred from shape. This cc1 emits them: compiling `a / b`
on two `long long`s produces a call to `__divdi3`, `a % b` produces `__moddi3`,
and the unsigned forms produce `__udivdi3` and `__umoddi3`. `lldiv` at
0x801D2EE4 is a real, matched call site and its call lands on 0x801D3AA0.
`__udivmoddi4` is identified by its signature: 0x801D3B60 reads a fifth
argument off the stack at sp+0x18 and stores the remainder through it only when
it is non-null, 0x801D3B40 passes a null there and returns the quotient, and
0x801D41A0 passes the address of a local, ignores the return value and hands
back what was stored.

Three of the four seams are **proved**, one is flush:

| seam | evidence |
|---|---|
| 0x801D3A98 → 0x801D3AA0 | eight nops — pad-proof |
| 0x801D3B38 → 0x801D3B40 | **SN object record** (`tor@DU?$`) |
| 0x801D3B5C → 0x801D3B60 | **flush** — no padding, 16-aligned |
| 0x801D419C → 0x801D41A0 | **SN object record** (`$bas`) |
| 0x801D41CC | **SN object record** (`V?$b`) — end of `__umoddi3` |

These objects were also assembled differently from the SDK's libraries: they do
**not** have their delay slots filled. `__udivdi3`'s epilogue is
`lw $ra / addiu $sp / jr $ra / nop`, and it scores 8/8 with the assembler at
**-O1** and seven instructions (one short) at -O2, which is the level every SDK
object carved in this region needs. Consistent with a prebuilt `libgcc.a`.

#### Correction: 0x801D2E60–0x801D3018 is `ldiv.c`, not `llcvt.c`

The map called this run "two long-long conversion helpers, `libc/llcvt.c`" on
the strength of it being called by both `_Ldtob` and `_Litob`. That is wrong.
`llcvt.c` holds the long-long/floating conversions (`__d_to_ll` and its seven
siblings) and not one of them is here. What is here is `ldiv` and `lldiv`: each
divides, multiplies the quotient back, subtracts for the remainder, then
applies the C89 truncation fixup. Both are now carved and byte-exact, and the
reference's `ldiv.c` holds exactly this pair in exactly this order — the
same "reference file whose function set matches an unpadded run" corroboration
that named `string.c`. There is **no `llcvt.c` object anywhere in
0x801D1D00–0x801D4200**.

#### The SN object-record oracle is alive here after all

"no SN object record anywhere between 0x801BB710 and 0x801D3B38" was true, but
its upper endpoint was chosen as the address of the *first record*. There are
three, all in the libgcc cluster: 0x801D3B38, 0x801D419C and 0x801D41CC. The
search simply stopped one address short of them.

#### Codegen facts established while carving this region

All four measured, none inferred:

- **`char` is unsigned in this compiler.** Every character load in `string.c`
  is `lbu`, and `char ch = c;` at the head of `strchr` emits the
  `andi $a1, $a1, 0xFF` at 0x801D20C4. A signed `char` gives `sll`/`sra`
  there, and the function does not match.
- **`va_start` is `__builtin_next_arg`,** not the portable
  `(char *)&parmN + sizeof(parmN)`. `sprintf` forms its `va_list` with a bare
  `addiu $a3, $sp, 0x20` in a delay slot; taking the address of `fmt` makes the
  parameter addressable and costs an extra `sw $a2, 0x1C($sp)` the ROM does not
  have.
- **At -O2 this cc1 expands `memcpy()` and `strlen()` inline** when they are
  declared with their standard prototypes — `memcpy(d, s, 12)` becomes six
  `lwl`/`lwr`/`swl`/`swr` pairs. The ROM never does: every one of the ~40
  constant-size copies in `code_80182090.c` (an -O2 object) is a `jal` to
  0x801D211C. The game's call sites therefore keep their existing local
  `extern` declarations — no `const`, `s32` count — which conflict with the
  builtin and disable the expansion. **`-fno-builtin` is not the answer:** it
  also kills the builtin `abs()` that `code_801425D0.c`'s matching functions
  depend on, and the link fails on an undefined `abs`.
- **The libgcc objects assemble at -O1, the SDK's libc at -O2.** See above.

#### Mechanics trap worth knowing

splat will not emit `asm/nonmatchings/<seg>/<name>.s` for a user-named function
until the `.c` exists and already names that path in a pragma. Adding the name
to `symbol_addrs.txt` first renames every *call site* and then silently
produces no *definition*, and the link fails on an undefined symbol with no
warning from the split. Write the `.c` with the pragma paths you intend, then
split.

## Where the oracles stood

- rcsid stamps: **useless here**, as documented — nothing above ROM 0xCF40.
- SN object records: **not useless after all.** None between 0x801BB710 and
  0x801D3B38, but three at and above that address — 0x801D3B38, 0x801D419C,
  0x801D41CC — which is exactly the libgcc cluster whose object split was the
  open question. The original search stopped one address short of them.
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
