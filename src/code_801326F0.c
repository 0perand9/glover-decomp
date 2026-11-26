/*
 * vram 0x801326F0-0x80132940 (0x250 bytes, 2 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all before this. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 13: 0x80101F70-0x80101FA0, which is the 0x24-byte rcsid pair
 * plus 0xC and NOTHING ELSE -- this object emitted no literals, which is why
 * no rodata is claimed for it in glover.yaml and why nothing here needs any.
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

typedef void *OSMesg;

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
extern u8 D_80201008[];

extern void osInvalDCache(void *vaddr, s32 nbytes);
extern s32 osRecvMesg(void *mq, OSMesg *msg, s32 flag);

/* 0x801D1C50 takes exactly the seven arguments of osPiStartDma in exactly
 * that order -- message block, priority, direction, device address, RAM
 * address, byte count, reply queue. Left under its address because nothing
 * here establishes the name. */
extern s32 func_801D1C50(IoMesg *mb, s32 pri, s32 dir, u32 devAddr,
                         void *vAddr, u32 nbytes, void *mq);

#pragma GLOBAL_ASM("asm/nonmatchings/code_801326F0/func_801326F0.s")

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
        func_801D1C50(&mb, 0, 0, devAddr, vAddr, chunk, D_80201008);
        osRecvMesg(D_80201008, &msg, 1);
        devAddr += chunk;
        len -= chunk;
        vAddr = (u8 *)vAddr + chunk;
    }
}
