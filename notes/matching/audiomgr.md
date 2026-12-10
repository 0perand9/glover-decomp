# src/audio/audiomgr.c: what the ROM decided

Moved out of the source in refactor step 2 (2026-12-10).

IDO-compiled audio object 2 of 3: vram [0x801C2C10, 0x801C3710), 7 functions
in [0x801C2C10, 0x801C3708) and then IDO's padding of .text to 16 bytes.
Lower seam pad-proved: two zero words after sndSetFlags's spent delay slot.
IDO 7.1 -O2 -mips2, like the object below it (Makefile, IDO_TUS;
notes/IDO_AUDIO.md).

amCreateAudioMgr creates the manager: osCreateMesgQueue,
osCreateThread/osStartThread, alHeapDBAlloc, osAiSetFrequency, osCartRomInit
and osDriveRomInit in one function. amHandleFrameMsg is the per-frame AI feed
(osAiGetLength, osVirtualToPhysical, osAiSetNextBuffer, osSendMesg). The
shape is that of the SDK sample audio manager, extended with a choice of
cartridge or 64DD ROM for the sample DMA (amDma) and with the buffer count,
buffer length and field rate as parameters.

- **amHandleDoneMsg's flag is a function-local static** (`firstTime`, the
  sample's name, since step 2; it was D_801F4184): that is the only form IDO
  addresses with a fresh lui at the load and at the store (a file-scope static
  or an extern shares one address register, 12/16). IDO writes no ELF symbol
  for it, so the name is free of symcheck.
- **amCreateAudioMgr's `i` is unsigned**: the DMA-buffer loop's entry test is
  `beqz` on numBuffers - 1, where an s32 counter gives `blez`.
- **amMain's `done` is unsigned**: with s32, IDO reuses the 1 it keeps in $s4
  for OS_MESG_BLOCK (`move $s2,$s4`); the ROM sets it with its own
  `li $s2,1`.
- The scheduler's message numbers are the game scheduler's (src/game/sched.c
  sets retraceMsg 1 and prenmiMsg 3); 10 is the sample's QUIT_MSG, which
  nothing in the game sends.
- No `static` (step 2): IDO writes no symbol for a static, so symcheck loses
  the name; see notes/matching/sequencer.md.
