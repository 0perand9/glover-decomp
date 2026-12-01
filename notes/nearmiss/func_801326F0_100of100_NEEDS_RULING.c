/*
 * func_801326F0 (src/code_801326F0.c): 100/100 in tools/try_match.sh
 * (AS_OPT=-O1, '-O2 -G0'). `make verify` was run with it in place and
 * reported "OK build matches baserom byte-for-byte", with coverage going from
 * 60.95% to 60.99%. NOT committed: it needs a ruling on two aliased ROM
 * symbols (Ruling 1 below).
 *
 * Landing it takes three changes together:
 *   1. Makefile: the TU needs cc1 -G0. It currently gets the default
 *      CC1FLAGS (-O2, no -G0). Add
 *        build/src/code_801326F0.c.o: CC1FLAGS  := -O2 -G0 -quiet
 *      next to its ASFLAGS_C line. func_80132880 still scores 45/45 under
 *      -G0. Without -G0, cc1 never keeps a global's address in a register
 *      and the best score is 16/100.
 *   2. linker_scripts/hardcoded_syms.txt:
 *        D_B04DA9A0_end1 = 0xB04DA9A0;
 *        D_B04E3EE0_start3 = 0xB04E3EE0;
 *   3. Replace the GLOBAL_ASM pragma with the C below.
 *
 * What the function does: audio start-up. It loads the ROM file
 * [0xB04D58A0, 0xB04DA9A0) into the heap at D_80077070 and records it in
 * D_80290418. It loads the next file, [0xB04DA9A0, 0xB04E3EE0), right after
 * the first one, at D_80290410 (code_801779C0.c later finds its song area
 * from this as D_80290410 + (D_B04E3EE0 - D_B04DA9A0)). It fills the
 * 0x48-byte block at D_801FA940 and passes it to func_801C0300, then calls
 * func_801C0EC0(first file, 0xB04E3EE0).
 *
 * ---- Ruling 1 (why this is not committed): two names for one address.
 * The ROM keeps &0xB04D58A0 and &0xB04DA9A0 in $s0/$s1 across the first
 * call and uses them for that call and for the subtraction. The SECOND
 * call, though, rebuilds 0xB04DA9A0 with a fresh lui/addiu. The THIRD call
 * rebuilds 0xB04E3EE0 even though the second call has just built it. The
 * function has no branches. Under -G0, cse always replaces a repeated
 * SYMBOL_REF inside a block with the pseudo that already holds it
 * (tools/MATCHING_GUIDE.md, "cse merges two identical address
 * computations..."). A repeated reference that is NOT merged is therefore a
 * different symbol at the same address.
 * Measured with one symbol per address: the second call gets
 * `move $a1,$s1` and the third keeps 0xB04E3EE0 in an $s register,
 * scoring 17/100. Aliasing only the second-call argument also scores 17;
 * aliasing only the third scores 18. With both aliases it is 100/100.
 * Why the aliases are probably original: the three blobs are contiguous ROM
 * files, each ending exactly where the next begins. That is the
 * makerom/spec shape where `_xxxSegmentRomEnd` == `_yyySegmentRomStart`, so
 * "end of file 1" and "start of file 2" are naturally two symbols. The names
 * keep splat's D_B04DA9A0/D_B04E3EE0 for the second file's start and end,
 * matching code_801779C0.c's use of them as that file's bounds, and give
 * the other role a suffixed name.
 *
 * ---- Point 2 (has a precedent, flagged for completeness): D_80290418 is
 * an aggregate. The ROM builds `la $s2, 0x80290418` and uses 0($s2) for one
 * store and two loads. cc1 gives that address-in-a-register shape only to a
 * member of an aggregate; code_801779C0.c makes the same argument for
 * D_80290420. As a bare `void *` scalar it scores 16/100. The C uses a
 * one-member struct, so it adds nothing the ROM does not show. The object
 * has an 8-byte .bss slot (main_bss_r18: D_80290418, 0x8).
 * code_801779C0.c's single use, `extern void *D_80290418`, compiles the same
 * either way. Landing this would move PtrBank/D_80290418 into the headers
 * and change that one use to `.bank`.
 *
 * Other details:
 *  - The stores to D_801FA940 must be in this order (0x34 before 0x30).
 *    Plain member order scores 98/100.
 *  - The subtraction must be written `bank - (start - end)`.
 *    `bank + (end - start)` swaps start and end between the $s registers
 *    and emits addu, scoring 89/100.
 *  - Member names in AudioConfig are neutral except heap/heapSize/outputRate,
 *    which the values make plain (a heap address, 300000, 22050).
 */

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

typedef struct {
    /* 0x00 */ void *bank;
} PtrBank;

extern u8 D_80077070[];
extern u8 D_B04D58A0[], D_B04DA9A0[], D_B04E3EE0[], D_B0607280[];
extern u8 D_B04DA9A0_end1[], D_B04E3EE0_start3[];
extern u8 *D_80290410;
extern PtrBank D_80290418;
extern u8 D_801EC7AB;
extern u8 D_801FFE60[];
extern u8 D_8002DC90[];
extern u8 D_801E9CB4[], D_801EA344[];
extern AudioConfig D_801FA940;
extern s32 D_801E7750;
extern s32 func_801C0300(AudioConfig *config);
extern void func_801C0EC0(void *bank, u8 *romAddr);

void func_801326F0(void) {
    D_80290418.bank = D_80077070;
    func_80141DD8(D_80290418.bank, D_B04D58A0, D_B04DA9A0_end1);
    D_80290410 = (u8 *)D_80290418.bank - (D_B04D58A0 - D_B04DA9A0_end1);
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
    func_801C0EC0(D_80290418.bank, D_B04E3EE0_start3);
}
