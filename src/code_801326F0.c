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
 * main_rdata1b_r13. Its .data is D_801E7750 and its .bss D_801FA940, both
 * defined here (notes/code_801E7760_DATA.md has both neighbours' evidence).
 *
 * LOWER boundary 0x801326F0 -- FILL, the 0x00000600 word described as
 * code_8012C5E0.c's upper seam.
 *
 * UPPER boundary 0x80132940 -- FILL. jr $ra at 0x8013292C, delay slot
 * 0x80132930, then three words at 0x80132934 -- 0x04000577 0x48050000
 * 0x00001300. Corroborated by optimisation level: the object above is -O0
 * (see code_80132940.c) and this one is -O2.
 *
 * -O2 with the ASSEMBLER at -O1, which is not the project default for a -O2
 * TU and was measured rather than assumed. func_80132880's epilogue is
 * "addiu $sp / jr $ra / nop" in the ROM -- the delay slot is left empty --
 * and gas -O2 fills it, which drops the nop and scores 42/45. At gas -O1 the
 * same C is 45/45. See the Makefile.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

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

/* The configuration block func_801C0300 is handed and whose result lands in
 * D_801E7750. Only the members this function writes are named by what they
 * hold; 0x28/0x2C are never written here. */
typedef struct {
    /* 0x00 */ s32   unk00;
    /* 0x04 */ s32   unk04;
    /* 0x08 */ void *unk08;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ u8   *heap;
    /* 0x14 */ s32   heapSize;
    /* 0x18 */ u8   *unk18;
    /* 0x1C */ u8   *unk1C;
    /* 0x20 */ void *unk20;
    /* 0x24 */ void *unk24;
    /* 0x28 */ s32   unk28;
    /* 0x2C */ s32   unk2C;
    /* 0x30 */ s32   unk30;
    /* 0x34 */ s32   outputRate;
    /* 0x38 */ s32   unk38;
    /* 0x3C */ s32   unk3C;
    /* 0x40 */ s32   unk40;
    /* 0x44 */ s32   unk44;
} AudioConfig; /* 0x48 */

extern u8 D_80077070[];
extern u8 D_B04D58A0[], D_B0607280[];
/* Two names for each of two addresses: see linker_scripts/hardcoded_syms.txt.
 * cse merges a repeated symbol in this branch-free function, and the ROM
 * rebuilds 0xB04DA9A0 for the second call and 0xB04E3EE0 for the third, so
 * each is a second symbol. Landed by owner ruling 2026-12-01. */
extern u8 _B04D58A0SegmentRomEnd[], _B04E3EE0SegmentRomStart[];
extern u8 D_801EC7AB;
extern u8 D_801FFE60[];
extern u8 D_8002DC90[];
/* The sound effects' stream table and per-effect values: src/code_801E7760.c,
 * the text-less object above this one in .data. */
extern u8 *D_801E9CB4[];
extern s32 D_801EA344[];

/* This object's .data, vram 0x801E7750: what func_801C0300 returns. It is
 * referenced by this function alone; behind it are twelve bytes of linker
 * debris up to the next object. */
s32 D_801E7750 = 0;

/* This object's .bss, vram 0x801FA940..0x801FA988, the one block it fills.
 * Not declared in include/variables.h (its type is this file's); no other
 * file uses it. */
AudioConfig D_801FA940;
extern s32 func_801C0300(AudioConfig *config);
extern void func_801C0EC0(void *bank, u8 *romAddr);

void func_801326F0(void) {
    D_80290418.bank = D_80077070;
    func_80141DD8(D_80290418.bank, D_B04D58A0, _B04D58A0SegmentRomEnd);
    D_80290410 = (u8 *)D_80290418.bank - (D_B04D58A0 - _B04D58A0SegmentRomEnd);
    func_80141DD8(D_80290410, D_B04DA9A0, D_B04E3EE0);
    D_801FA940.unk00 = 0;
    D_801FA940.unk04 = 24;
    D_801FA940.unk08 = D_801FFE60;
    D_801FA940.unk0C = D_801EC7AB;
    D_801FA940.heap = D_8002DC90;
    D_801FA940.heapSize = 300000;
    D_801FA940.unk18 = D_80290410;
    D_801FA940.unk1C = D_B0607280;
    D_801FA940.unk20 = D_801E9CB4;
    D_801FA940.unk24 = D_801EA344;
    D_801FA940.outputRate = 22050;
    D_801FA940.unk30 = 0x400;
    D_801FA940.unk38 = 0x2000;
    D_801FA940.unk3C = 3;
    D_801FA940.unk40 = 40;
    D_801FA940.unk44 = 0x600;
    D_801E7750 = func_801C0300(&D_801FA940);
    func_801C0EC0(D_80290418.bank, _B04E3EE0SegmentRomStart);
}

/* Blocking cartridge read, split into 0x4000-byte transfers. */
void func_80132880(u32 devAddr, void *vAddr, s32 len) {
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
        func_801D1C50(&mb, 0, 0, devAddr, vAddr, chunk, &D_80201008);
        osRecvMesg(&D_80201008, &msg, 1);
        devAddr += chunk;
        len -= chunk;
        vAddr = (u8 *)vAddr + chunk;
    }
}
