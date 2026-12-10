/*
 * vram 0x801326F0-0x80132940 (0x250 bytes, 2 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all before this. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 13: 0x80101F70-0x80101F94, the 0x24-byte rcsid pair and
 * nothing else (two `#ident` lines below); the twelve bytes behind it,
 * "ic_string<ch", are linker debris and stay in glover.yaml's
 * main_rdata1b_r13. Its .data is gAudioHeapUsed and its .bss gAudioConfig, both
 * defined here (notes/code_801E7760_DATA.md has both neighbours' evidence).
 *
 * LOWER boundary 0x801326F0 -- FILL, the 0x00000600 word described as
 * levelcode.c's upper seam.
 *
 * UPPER boundary 0x80132940 -- FILL. jr $ra at 0x8013292C, delay slot
 * 0x80132930, then three words at 0x80132934 -- 0x04000577 0x48050000
 * 0x00001300. Corroborated by optimisation level: the object above is -O0
 * (see savegame.c) and this one is -O2.
 *
 * -O2 with the ASSEMBLER at -O1, which is not the project default for a -O2
 * TU and was measured rather than assumed. romRead's epilogue is
 * "addiu $sp / jr $ra / nop" in the ROM -- the delay slot is left empty --
 * and gas -O2 fills it, which drops the nop and scores 42/45. At gas -O1 the
 * same C is 45/45. See the Makefile.
 */
#include "common.h"
#include "types.h"
#include "PR/os_message.h"
#include "actor.h"
#include "anim.h"
#include "assets.h"
#include "draw.h"
#include "jalloc.h"
#include "landload.h"
#include "maths.h"
#include "objbank.h"
#include "platform.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The 0x18-byte I/O message osPiStartDma takes. The size is proved by the
 * frame: the outgoing-argument area ends at $sp+0x20, the block lives at
 * $sp+0x20, and the OSMesg that follows it is at $sp+0x38. The member names
 * and offsets inside it are the SDK's, not something this ROM shows -- the
 * function only ever passes the block's address. */
typedef struct {
    /* 0x00 */ u32    type;
    /* 0x04 */ u32    pri;
    /* 0x08 */ OSMesg retQueue;
    /* 0x0C */ void  *dramAddr;
    /* 0x10 */ u32    devAddr;
    /* 0x14 */ u32    size;
} IoMesg; /* 0x18 */

/* The message queue the transfers are issued on and waited for. */

extern void osInvalDCache(void *vaddr, s32 nbytes);

/* 0x801D1C50 takes exactly the seven arguments of osPiStartDma in exactly
 * that order -- message block, priority, direction, device address, RAM
 * address, byte count, reply queue. Left under its address because nothing
 * here establishes the name. */
extern s32 func_801D1C50(IoMesg *mb, s32 pri, s32 dir, u32 devAddr,
                         void *vAddr, u32 nbytes, void *mq);

/* The configuration block sndInit is handed and whose result lands in
 * gAudioHeapUsed. Only the members this function writes are named by what they
 * hold; 0x28/0x2C are never written here. */
typedef struct {
    /* 0x00 */ s32   flags;
    /* 0x04 */ s32   numTracks;
    /* 0x08 */ void *sched;
    /* 0x0C */ s32   pri;
    /* 0x10 */ u8   *heap;
    /* 0x14 */ s32   heapSize;
    /* 0x18 */ u8   *bank;
    /* 0x1C */ u8   *bankBase;
    /* 0x20 */ void *sounds;
    /* 0x24 */ void *soundPrios;
    /* 0x28 */ s32   numMesgs;
    /* 0x2C */ s32   unk2C;
    /* 0x30 */ s32   maxUpdates;
    /* 0x34 */ s32   outputRate;
    /* 0x38 */ s32   maxACMDSize;
    /* 0x3C */ s32   framesPerField;
    /* 0x40 */ s32   numDMABuffers;
    /* 0x44 */ s32   dmaBufferLength;
} AudioConfig; /* 0x48 */

extern u8 gAudioBankData[];
extern u8 D_B04D58A0[], D_B0607280[];
/* Two names for each of two addresses: see linker_scripts/hardcoded_syms.txt.
 * cse merges a repeated symbol in this branch-free function, and the ROM
 * rebuilds 0xB04DA9A0 for the second call and 0xB04E3EE0 for the third, so
 * each is a second symbol. Landed by owner ruling 2026-12-01. */
extern u8 _B04D58A0SegmentRomEnd[], _B04E3EE0SegmentRomStart[];
extern u8 gAudioThreadPri;
extern u8 gSched[];
extern u8 gAudioHeap[];
/* The sound effects' stream table and per-effect values: src/game/sfxdata.c,
 * the text-less object above this one in .data. */
extern u8 *gSfxStreams[];
extern s32 gSfxPrios[];

/* This object's .data, vram 0x801E7750: what sndInit returns. It is
 * referenced by this function alone; behind it are twelve bytes of linker
 * debris up to the next object. */
static s32 gAudioHeapUsed = 0;

/* This object's .bss, vram 0x801FA940..0x801FA988, the one block it fills;
 * no other file uses it. static: alone in the block, so it lands on the
 * object's 16-byte start under either alignment rule (notes/BSS_ALIGNMENT.md;
 * symcheck: same address). */
static AudioConfig gAudioConfig;
extern s32 sndInit(AudioConfig *config);
extern void sndLoadBank(void *bank, u8 *romAddr);

void audioInit(void) {
    gMusicBank.bank = gAudioBankData;
    DMAMemory(gMusicBank.bank, D_B04D58A0, _B04D58A0SegmentRomEnd);
    gSfxBank = (u8 *)gMusicBank.bank - (D_B04D58A0 - _B04D58A0SegmentRomEnd);
    DMAMemory(gSfxBank, D_B04DA9A0, D_B04E3EE0);
    gAudioConfig.flags = 0;
    gAudioConfig.numTracks = 24;
    gAudioConfig.sched = gSched;
    gAudioConfig.pri = gAudioThreadPri;
    gAudioConfig.heap = gAudioHeap;
    gAudioConfig.heapSize = 300000;
    gAudioConfig.bank = gSfxBank;
    gAudioConfig.bankBase = D_B0607280;
    gAudioConfig.sounds = gSfxStreams;
    gAudioConfig.soundPrios = gSfxPrios;
    gAudioConfig.outputRate = 22050;
    gAudioConfig.maxUpdates = 0x400;
    gAudioConfig.maxACMDSize = 0x2000;
    gAudioConfig.framesPerField = 3;
    gAudioConfig.numDMABuffers = 40;
    gAudioConfig.dmaBufferLength = 0x600;
    gAudioHeapUsed = sndInit(&gAudioConfig);
    sndLoadBank(gMusicBank.bank, _B04E3EE0SegmentRomStart);
}

/* Blocking cartridge read, split into 0x4000-byte transfers. */
void romRead(u32 devAddr, void *vAddr, s32 len) {
    IoMesg mb;
    OSMesg msg;
    s32 chunk;

    while (len != 0) {
        if (len > 0x4000) {
            chunk = 0x4000;
        } else {
            chunk = len;
        }
        osInvalDCache(vAddr, chunk);
        func_801D1C50(&mb, 0, 0, devAddr, vAddr, chunk, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, &msg, 1);
        devAddr += chunk;
        len -= chunk;
        vAddr = (u8 *)vAddr + chunk;
    }
}
