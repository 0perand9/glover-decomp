# src/audio/synth.c: what the ROM decided

Moved out of the source in refactor step 2 (2026-12-10).

IDO-compiled audio object 3 of 3: vram [0x801C3710, 0x801C4030), 9 functions
in [0x801C3710, 0x801C4024), then IDO's padding of .text to 16 bytes, then
gu/sqrtf.s. Lower seam pad-proved: two zero words after amClearDma's spent
delay slot. IDO 7.1 -O2 -mips2, like the two objects below it (Makefile,
IDO_TUS; notes/IDO_AUDIO.md).

- **synNew's unused locals.** `vv` and `vvoices` are declared and never used.
  The library's own alSynNew, which this function copies, declares the same
  two unused locals in the same places, and the ROM's frame requires them:
  without either it is 8 bytes short (0x70 for 0x78, 190/192), with only one
  the spill slots of `save` and &drvr->pFreeList move (187/192). Owner's
  ruling of 2026-12-09 (HANDOFF.md, second set).
- **FxStore is one record, not six globals**: fxNew stores all six buffers
  off a single base register. Nothing in these objects touches +0x04..+0x0F.
- **gFxChorus is 34 words**: the ROM has 24 zero words after this setting's
  ten, referenced by nothing, before the next one; 34 is the size of the
  largest (four-section) setting.
- No `static` (step 2): IDO writes no symbol for a static, so symcheck loses
  the name; see notes/matching/sequencer.md.
