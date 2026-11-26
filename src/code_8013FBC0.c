#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 19'S OBJECT, WHOLE: vram [0x8013FBC0, 0x801425C8), 13 functions, 10760
 * bytes. Previously the whole of asm/main1b, with no translation unit.
 *
 * Shape: NOT a model loader, as this header used to say. It is the game's
 * heap allocator -- it calls itself "Jalloc" in its own messages -- plus the
 * two ROM readers that sit on top of it. func_8013FC38 gives it a heap,
 * func_8013FCDC allocates (static blocks from the top of the heap down via
 * func_8013FDF8, dynamic blocks from the base up via func_80140528),
 * func_80141720 frees, func_80141874 prints the block list, and
 * func_80141C2C / func_80141DD8 size and load a ROM file through the PI,
 * decompressing it if it carries the "FLA2" magic. Other files had already
 * named three of these from their call sites: src/code_8014F400.c and
 * src/code_80155B90.c declare `func_8013FCDC(s32 size, s32 count, u8 *tag)`
 * returning a pointer, and src/code_8014F400.c declares
 * `func_80141C2C(void *start, void *end)` and
 * `func_80141DD8(s32, void *, void *)`. Two of those guesses do not survive
 * the bodies: func_8013FCDC's second argument is a clear flag (1 zeroes the
 * block), not a count, and func_80141DD8's first is the destination pointer.
 * Neither changes a byte at a call site.
 *
 * THE RCSID PARTITION SAYS "ONE OBJECT" AND LEAVES NOTHING OVER. Every
 * %hi/%lo pair in .text 0x8013FBB8-0x801425D0, parsed from the ROM rather
 * than asm/*.s and matched only within three instructions, lands in rodata
 * run 19 (pair 0x80105D60, literals 0x80105D84..0x80105F20) and in NO other
 * run -- 26 references, zero exceptions, spanning instructions
 * 0x8013FCAC..0x80142524, the full width of the text. Run 18 is
 * code_80139D70's and run 20 is code_801425D0's; both objects are already
 * declared, so there is no room for anything else.
 *
 * BOTH SEAMS were already established and nothing new is claimed at either:
 * the 8-byte SN record at 0x8013FBB8 below (now asm/main1b), and above, the
 * OPT-LEVEL seam that code_801425D0's own yaml comment derives -- every
 * function from 0x8013FBC0 to 0x801425C8 builds an $fp frame and not one
 * function from 0x801425D0 up does. What is new here is only that the text
 * between them is a TU.
 *
 * OPT LEVEL: -O0, and this is the object that measures it: `addu $fp,$sp,$zero`
 * (0x03A0F021, SN cc1's -O0 frame-pointer setup) occurs exactly 13 times in
 * the range. The assembler stays at -O1 as for every game TU.
 *
 * SPLAT MIS-SPLITS THIS OBJECT 13 -> 40. At -O0 gcc gives each loop its own
 * epilogue block and reaches it with an unconditional `j`, so spimdisasm sees
 * `j` + delay slot and reads it as the end of a function. 27 of its 40 labels
 * are such fragments, and a pragma for an epilogue block cannot be
 * decompiled, so the real extents are declared in
 * linker_scripts/symbol_addrs.txt. Every merged address was checked three
 * ways (no jal, no function pointer, preceded by `j` + slot) and THE COUNT IS
 * CONFIRMED INDEPENDENTLY: the 13 frame setups land one per declared function
 * start and none inside any fragment.
 *
 * Two things in there are worth knowing before working the file:
 *
 *  - func_801420E0 is the target of no jal and of no function pointer
 *    anywhere in the ROM. It is still a real function -- 0x801420C8 is a
 *    complete epilogue and 0x801420E0 is a prologue with its own frame setup
 *    -- and it is the standing reminder that "not called" alone never
 *    identifies a fragment.
 *
 *  - THERE IS NO JUMP TABLE. This header used to say func_80141874
 *    dispatches a switch through `jr $reg` at 0x80141A70. That word is
 *    0x0805064E, `j 0x80141938`, the function's first loop branching back to
 *    its head; no function here contains a `jr` other than `jr $ra`.
 *
 * RODATA: the object owns run 19's literals, ROM 0x6D84..0x6F44 (glover.yaml).
 * They are eighteen strings and nothing else, in order of first use, so every
 * message below is written as a literal and the functions must stay in text
 * order. Six are shared -- by two functions or by two call sites in one --
 * and cc1 emits a repeated literal once, at its first use: that is what puts
 * "Compressed file found" ahead of func_80141C2C and nowhere near
 * func_80141DD8, and why functions that share one have to land together.
 */


/* One entry of the allocator's block table. 0x14 is not a guess: every index
 * is multiplied by 0x14, spelled ((i << 2) + i) << 2, and the shuffle loops
 * copy an entry as five words. `used` is loaded with lbu and stored with sb;
 * `size` is compared with slt against the s32 request. `name` is the
 * allocation tag: memcpy'd to +8 and terminated at +8+strlen when shorter
 * than ten characters. Its length of 11 is the room between +8 and the flag
 * byte at 0x13, not something an opcode shows -- the copy is not bounded. */
typedef struct {
    /* 0x00 */ u8 *addr;
    /* 0x04 */ s32 size;
    /* 0x08 */ char name[11];
    /* 0x13 */ u8  used;
} JallocBlock; /* 0x14 */

/* The allocator ("Jalloc" in its own messages): 0x500 block entries followed
 * by the heap's base and size and four counters. Static blocks fill the table
 * upwards from entry 0 and dynamic blocks downwards from entry 0x4FF, so
 * `lastStatic` starts at -1 and `firstDynamic` at 0x500. Every function here
 * reaches it through a local pointer initialised to &D_8025D690, which is why
 * the members appear in the ROM as plain 0x64xx($reg) displacements. */
typedef struct {
    /* 0x0000 */ JallocBlock blocks[0x500];
    /* 0x6400 */ u8 *base;
    /* 0x6404 */ s32 size;
    /* 0x6408 */ s32 lastStatic;
    /* 0x640C */ s32 firstDynamic;
    /* 0x6410 */ s32 staticBytes;
    /* 0x6414 */ s32 dynamicBytes;
} Jalloc; /* 0x6418 */

extern Jalloc D_8025D690;

/* The shared buffer every file formats its debug output into; the result
 * goes to func_80139D70 / func_80139D94 in code_80139D70.c. */
extern u8 D_8025D578[];

/* func_8013FCDC's switch between the two ends of the table: allocations made
 * once the frame counter D_802004E0 is running, with D_801EC7CC at 2 or more,
 * are dynamic. Both are s32 in the files that own them. */
extern s32 D_802004E0;
extern s32 D_801EC7CC;

/* The PI I/O message and the message queue its completion is posted to,
 * shared with every other file that reads the ROM (code_8014F400.c and
 * code_80150110.c declare both the same way). */
extern u8 D_8025D558[];
extern u8 D_80201008[];

/* The controller read-back and the active controller's index, for
 * func_801420E0's wait-for-A. D_801FB280 is the array code_80139D70.c hands
 * to osContGetReadData, so this is src/libultra/io/controller.h's OSContPad;
 * this object shows the 6-byte stride (index * 6, spelled ((i << 1) + i) << 1)
 * and the lhu at +0, nothing more. */
typedef struct {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} OSContPad; /* 0x6 */

extern OSContPad D_801FB280[];
extern u8 D_80202218;

extern void func_801C066C(s32 arg0, s32 arg1);
extern void func_801793DC(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
extern s32 sprintf(char *s, const char *fmt, ...);
extern void func_80139D70(s32 arg0);
extern void func_80139D94(s32 arg0);
extern u32 strlen(const char *s);
extern void *memcpy(void *dst, const void *src, u32 n);
extern void osInvalDCache(void *vaddr, s32 nbytes);
extern void osWritebackDCache(void *vaddr, s32 nbytes);
extern s32 osPiStartDma(void *mb, s32 pri, s32 dir, u32 devAddr, void *vAddr, u32 nbytes, void *mq);
extern s32 osRecvMesg(void *mq, void *msg, s32 flag);
extern s32 func_8012C3BC(u8 *src, u8 *dst);

void func_8013FBC0(u8 *ptr, s32 n);
void *func_8013FCDC(s32 size, s32 clear, char *name);
void *func_8013FDF8(s32 size, s32 clear, char *name);
void *func_80140528(s32 size, s32 clear, char *name);
s32 func_80140C1C(void **p);
s32 func_801411DC(void **p);
void func_80141720(void **p);
void func_8014178C(void);
void func_80141874(void);
void func_801420E0(void);

/* Zero n bytes. The copy of the pointer into a local is the ROM's: the store
 * goes through 0($fp), not through the spilled argument at 0x10($fp). */
void func_8013FBC0(u8 *ptr, s32 n) {
    u8 *p = ptr;
    s32 i;

    for (i = 0; i < n; i++) {
        p[i] = 0;
    }
}

/* Give the allocator its heap, rounding the size down to a multiple of 16.
 * The rounding is written with %, on an unsigned size: "size & 0xF" builds
 * the same andi but is 33/41, with $v0 and $v1 exchanged through the test and
 * the subtraction. */
void func_8013FC38(u8 *base, u32 size) {
    Jalloc *j = &D_8025D690;

    if (size % 16) {
        size -= size % 16;
    }
    j->base = base;
    j->size = size;
    func_8014178C();
    func_80139D70(sprintf(D_8025D578, "Jalloc initialised\n"));
}

/* Allocate `size` bytes, rounded up to a multiple of 16, tagged with `name`;
 * `clear` == 1 zeroes the block. Here the size is signed -- the remainder is
 * the bgez / addiu 0xF / sra / sll / subu sequence of a signed % 16 -- and the
 * round-up is a compound assignment: "size = (size + 0x10) - (size % 16)" is
 * 58/71, because fold() reassociates (VAR + CON) - X into VAR - (X - CON),
 * while the ROM adds the 0x10 first and then subtracts the remainder. */
void *func_8013FCDC(s32 size, s32 clear, char *name) {
    void *ret;

    if (size == 0) {
        func_80139D70(sprintf(D_8025D578, "ZERO MALLOC!!\n"));
        return NULL;
    }
    if (size % 16) {
        size += 0x10 - (size % 16);
    }
    if (D_802004E0 != 0 && D_801EC7CC >= 2) {
        ret = func_80140528(size, clear, name);
    } else {
        ret = func_8013FDF8(size, clear, name);
    }
    return ret;
}

/* Allocate a static block. Static blocks are carved from the top of the heap
 * downwards and take table entries upwards from 0.
 *
 *  - empty table: the block is the top `size` bytes of the heap, entry 0;
 *  - otherwise look for a free entry that is big enough. If there is none
 *    (the search ran off the end, i == lastStatic + 1) append one below the
 *    lowest block, provided the heap has that much left;
 *  - a free entry that is bigger than needed is split when the table has
 *    room for another entry: the entries above it shuffle up one and the
 *    remainder becomes a free entry of its own. With no room the entry keeps
 *    its old size.
 *
 * On failure it reports, dumps the block list and hangs.
 *
 * THE GOTOS ARE THE ROM'S. Five unconditional jumps reach two shared
 * addresses, 0x80140344 (fail, from 0x8013FF4C and 0x8013FF9C) and
 * 0x80140420 (found, from 0x8013FE88, 0x80140074 and 0x8014033C), and at -O0
 * nothing redirects a jump. Each structured spelling was built and excluded:
 *   - neither target is a loop exit reached by `break`: a loop's end label
 *     is preceded by its back edge, and the instructions ahead of the two
 *     targets jump forwards (to `found`, and to the epilogue);
 *   - "if (i < j->firstDynamic) { ... }" with the failure block after it
 *     tests with a single beqz to the block; the ROM has "bnez over; j fail",
 *     the shape of "if (c) <jump statement>". Measured: 459 instructions
 *     for 460;
 *   - "if (i == j->lastStatic + 1) {...} else {...}" followed by one goto
 *     sends the jump at 0x80140074 to the jump that ends the else part, not
 *     past it to `found`. Measured, linked: two bytes differ, the target
 *     field of that one jump -- a difference tools/try_match.sh cannot see;
 *   - "if (j->lastStatic == -1) {...} else { <everything down to the
 *     return NULL> }" in place of the first goto loses the nop at
 *     0x8013FE90, which the `for` rule only emits straight after a label.
 *     Measured, linked: 1425 bytes differ.
 *
 * The empty "while (1)" is literal: 0x801403FC..0x80140410 are j +0x10 /
 * j +0x10 / j -0x10, cc1's unconditional entry test, its exit jump and the
 * back edge, with no body between them. The "return NULL" after it is dead
 * code and is also there, at 0x80140414.
 *
 * `old` and `k` are unsigned (sltu against the s32 size and index), `i` is
 * signed (slt). The tag is copied without its terminator and terminated
 * only when it is shorter than ten characters; strlen is called three times
 * because the source calls it three times. */
void *func_8013FDF8(s32 size, s32 clear, char *name) {
    u32 k;
    u32 old;
    s32 i;
    Jalloc *j = &D_8025D690;
    u8 *ret;

    if (j->lastStatic == -1) {
        ret = j->base + j->size - size;
        j->blocks[0].used = 1;
        j->blocks[0].size = size;
        j->blocks[0].addr = ret;
        j->lastStatic = 0;
        i = 0;
        goto found;
    }
    for (i = 0; i < j->lastStatic + 1; i++) {
        if (j->blocks[i].used == 0 && j->blocks[i].size >= size) {
            break;
        }
    }
    if (i >= j->firstDynamic) {
        goto fail;
    }
    if (i == j->lastStatic + 1) {
        if (j->size - j->staticBytes - j->dynamicBytes < size) {
            goto fail;
        }
        ret = j->blocks[j->lastStatic].addr - size;
        j->lastStatic++;
        j->blocks[j->lastStatic].used = 1;
        j->blocks[j->lastStatic].size = size;
        j->blocks[j->lastStatic].addr = ret;
        i = j->lastStatic;
        goto found;
    }
    old = j->blocks[i].size;
    j->blocks[i].size = size;
    j->blocks[i].used = 1;
    if (size < old && j->lastStatic < j->firstDynamic - 1) {
        for (k = j->lastStatic; k > i; k--) {
            j->blocks[k + 1] = j->blocks[k];
        }
        k = i + 1;
        j->lastStatic++;
        j->blocks[k].used = 0;
        j->blocks[k].size = old - size;
        j->blocks[k].addr = j->blocks[i].addr;
        j->blocks[i].addr = j->blocks[k].addr + j->blocks[k].size;
    } else if (size < old) {
        j->blocks[i].size = old;
    }
    ret = j->blocks[i].addr;
    goto found;

fail:
    if (size == 0) {
        func_80139D70(sprintf(D_8025D578, "Oops! trying to malloc 0 bytes\n"));
    } else {
        func_80139D70(sprintf(D_8025D578, "Cannot malloc %d - out of memory\n", size));
    }
    func_80139D70(sprintf(D_8025D578, "Jalloc size: %d\nStatic: %d\nDynamic: %d\n", j->size, j->staticBytes,
                          j->dynamicBytes));
    func_80139D94((s32)"JALLOC");
    func_80141874();
    while (1) {
    }
    return NULL;

found:
    j->staticBytes += j->blocks[i].size;
    memcpy(j->blocks[i].name, name, strlen(name));
    if (strlen(name) < 10) {
        j->blocks[i].name[strlen(name)] = 0;
    }
    if (clear == 1) {
        func_8013FBC0(ret, size);
    }
    return ret;
}

/* Allocate a dynamic block: func_8013FDF8 mirrored. Dynamic blocks are
 * carved from the base of the heap upwards and take table entries downwards
 * from 0x4FF, so the first block is at the base itself, an appended block
 * starts where the lowest-numbered one ends, and a split leaves the
 * remainder in the entry below. The failure path prints one line less -- it
 * does not report the heap totals. Same five jumps, same reasoning. */
void *func_80140528(s32 size, s32 clear, char *name) {
    u32 k;
    u32 old;
    s32 i;
    Jalloc *j = &D_8025D690;
    u8 *ret;

    if (j->firstDynamic == 0x500) {
        ret = j->base;
        i = 0x4FF;
        j->blocks[i].used = 1;
        j->blocks[i].size = size;
        j->blocks[i].addr = ret;
        j->firstDynamic = i;
        goto found;
    }
    for (i = 0x4FF; i > j->firstDynamic - 1; i--) {
        if (j->blocks[i].used == 0 && j->blocks[i].size >= size) {
            break;
        }
    }
    if (i <= j->lastStatic) {
        goto fail;
    }
    if (i == j->firstDynamic - 1) {
        if (j->size - j->staticBytes - j->dynamicBytes < size) {
            goto fail;
        }
        ret = j->blocks[j->firstDynamic].addr + j->blocks[j->firstDynamic].size;
        j->firstDynamic--;
        j->blocks[j->firstDynamic].used = 1;
        j->blocks[j->firstDynamic].size = size;
        j->blocks[j->firstDynamic].addr = ret;
        i = j->firstDynamic;
        goto found;
    }
    old = j->blocks[i].size;
    j->blocks[i].size = size;
    j->blocks[i].used = 1;
    if (size < old && j->lastStatic < j->firstDynamic - 1) {
        for (k = j->firstDynamic; k < i; k++) {
            j->blocks[k - 1] = j->blocks[k];
        }
        k = i - 1;
        j->firstDynamic--;
        j->blocks[k].used = 0;
        j->blocks[k].size = old - size;
        j->blocks[k].addr = j->blocks[i].addr + size;
    } else if (size < old) {
        j->blocks[i].size = old;
    }
    ret = j->blocks[i].addr;
    goto found;

fail:
    if (size == 0) {
        func_80139D70(sprintf(D_8025D578, "Oops! trying to malloc 0 bytes\n"));
    } else {
        func_80139D70(sprintf(D_8025D578, "Cannot malloc %d - out of memory\n", size));
    }
    func_80139D94((s32)"JALLOC");
    func_80141874();
    while (1) {
    }
    return NULL;

found:
    j->dynamicBytes += j->blocks[i].size;
    memcpy(j->blocks[i].name, name, strlen(name));
    if (strlen(name) < 10) {
        j->blocks[i].name[strlen(name)] = 0;
    }
    if (clear == 1) {
        func_8013FBC0(ret, size);
    }
    return ret;
}

/* Free a static block: find *p in entries 0..lastStatic, clear the caller's
 * pointer, and release the entry. Returns 0 if the address is not a static
 * block, so func_80141720 can tell the two ends apart.
 *
 * The top entry is simply popped (and the free entry under it with it). Any
 * other entry is marked free and coalesced with a free neighbour on either
 * side, each merge closing the gap by shuffling the entries above it down
 * one. The entry copies are struct assignments -- the ROM moves five words
 * through $t0-$t3, which is cc1's block move, not member-by-member stores.
 *
 * Compound assignment and its long form ("x -= y", "x = x - y") compile to
 * the same bytes at -O0 -- both reload the pointer for the read and again
 * for the store -- so the ROM does not say which the source used. */
s32 func_80140C1C(void **p) {
    s32 i;
    s32 k;
    Jalloc *j = &D_8025D690;

    if (j->lastStatic == -1) {
        return 0;
    }
    for (i = 0; i <= j->lastStatic; i++) {
        if (j->blocks[i].addr == *p) {
            break;
        }
    }
    if (i > j->lastStatic) {
        return 0;
    }
    *p = NULL;
    if (j->blocks[i].used == 0) {
        return 1;
    }
    if (i == j->lastStatic) {
        j->staticBytes -= j->blocks[j->lastStatic].size;
        j->lastStatic--;
        if (j->lastStatic >= 0 && j->blocks[j->lastStatic].used == 0) {
            j->lastStatic--;
        }
        return 1;
    }
    j->blocks[i].used = 0;
    j->staticBytes -= j->blocks[i].size;
    if (j->blocks[i + 1].used == 0) {
        j->blocks[i].size += j->blocks[i + 1].size;
        j->blocks[i].addr = j->blocks[i + 1].addr;
        for (k = i + 1; k < j->lastStatic; k++) {
            j->blocks[k] = j->blocks[k + 1];
        }
        j->blocks[j->lastStatic--].used = 0;
    }
    if (i > 0 && j->blocks[i - 1].used == 0) {
        j->blocks[i - 1].size += j->blocks[i].size;
        j->blocks[i - 1].addr = j->blocks[i].addr;
        for (k = i; k < j->lastStatic; k++) {
            j->blocks[k] = j->blocks[k + 1];
        }
        j->blocks[j->lastStatic--].used = 0;
    }
    return 1;
}

/* The same for the dynamic end, which grows downwards from entry 0x4FF:
 * every comparison and every shuffle is func_80140C1C's mirrored. Neither
 * merge here copies `addr` where func_80140C1C copies it in both, and that is
 * consistent rather than an omission: static blocks are carved from the top
 * of the heap downwards, so the surviving entry there has to take its
 * neighbour's lower address, while dynamic blocks are carved from the base
 * upwards and the surviving entry already holds the lower one. */
s32 func_801411DC(void **p) {
    s32 i;
    s32 k;
    Jalloc *j = &D_8025D690;

    if (j->firstDynamic == 0x500) {
        return 0;
    }
    for (i = 0x4FF; i >= j->firstDynamic; i--) {
        if (j->blocks[i].addr == *p) {
            break;
        }
    }
    if (i < j->firstDynamic) {
        return 0;
    }
    *p = NULL;
    if (j->blocks[i].used == 0) {
        return 1;
    }
    if (i == j->firstDynamic) {
        j->dynamicBytes -= j->blocks[j->firstDynamic].size;
        j->firstDynamic++;
        if (j->firstDynamic < 0x500 && j->blocks[j->firstDynamic].used == 0) {
            j->firstDynamic++;
        }
        return 1;
    }
    j->blocks[i].used = 0;
    j->dynamicBytes -= j->blocks[i].size;
    if (j->blocks[i - 1].used == 0) {
        j->blocks[i].size += j->blocks[i - 1].size;
        for (k = i - 1; k > j->firstDynamic; k--) {
            j->blocks[k] = j->blocks[k - 1];
        }
        j->blocks[j->firstDynamic++].used = 0;
    }
    if (i < 0x4FF && j->blocks[i + 1].used == 0) {
        j->blocks[i + 1].size += j->blocks[i].size;
        for (k = i; k > j->firstDynamic; k--) {
            j->blocks[k] = j->blocks[k - 1];
        }
        j->blocks[j->firstDynamic++].used = 0;
    }
    return 1;
}

/* Free *p and clear it: try the dynamic end of the table first, then the
 * static end. Does nothing for a null pointer. */
void func_80141720(void **p) {
    if (*p == NULL) {
        return;
    }
    if (func_801411DC(p)) {
        return;
    }
    func_80140C1C(p);
}

/* Empty the block table. `i` is unsigned (sltiu) and is declared ahead of the
 * pointer: it has the lower stack slot, though the pointer's initialiser is
 * emitted first. */
void func_8014178C(void) {
    u32 i;
    Jalloc *j = &D_8025D690;

    for (i = 0; i < 0x500; i++) {
        j->blocks[i].used = 0;
        j->blocks[i].addr = 0;
        j->blocks[i].size = 0;
    }
    j->lastStatic = -1;
    j->firstDynamic = 0x500;
    j->dynamicBytes = 0;
    j->staticBytes = 0;
}

/* Print the block list: the static entries upwards from 0, then the dynamic
 * entries downwards from 0x4FF, then the totals. Called when an allocation
 * fails. `i` is unsigned here -- both loop tests are sltu -- where the
 * allocation and free paths index with a signed int (slt).
 *
 * The lone nop ahead of each loop's initialiser is the parser's: gcc 2.7's
 * `for` rule calls emit_nop(), which at -O0 emits one when the last insn is a
 * label, and each of these loops directly follows a jump target. */
void func_80141874(void) {
    s32 used = 0;
    s32 empty = 0;
    u32 i;
    Jalloc *j = &D_8025D690;

    func_80139D70(sprintf(D_8025D578, "\nJalloc block list...\n"));
    func_80139D70(sprintf(D_8025D578, "-------------------------\n"));
    func_80139D70(sprintf(D_8025D578, "%d blocks:\n", j->lastStatic + 1));
    if (j->lastStatic == -1) {
        return;
    }
    for (i = 0; i <= j->lastStatic; i++) {
        if (j->blocks[i].used) {
            used++;
        } else {
            empty++;
        }
        func_80139D70(sprintf(D_8025D578, "    block #%d (%s): at (&%x), size %d status %d\n", i, j->blocks[i].name,
                              j->blocks[i].addr, j->blocks[i].size, j->blocks[i].used));
    }
    for (i = 0x4FF; i >= j->firstDynamic; i--) {
        if (j->blocks[i].used) {
            used++;
        } else {
            empty++;
        }
        func_80139D70(sprintf(D_8025D578, "    block #%d (%s): at (&%x), size %d status %d\n", i, j->blocks[i].name,
                              j->blocks[i].addr, j->blocks[i].size, j->blocks[i].used));
    }
    func_80139D70(sprintf(D_8025D578, "\n"));
    func_80139D70(sprintf(D_8025D578, "%d blocks used; %d blocks empty\n", used, empty));
}

/* The size a ROM file [start, end) will occupy once loaded. Reads the first
 * eight bytes; if they open with "FLA2" the file is compressed and the second
 * word is its unpacked size, stored little-endian, so it is byte-swapped.
 * Otherwise the size is just end - start.
 *
 * `p++` IS AN UNINITIALISED READ AND IT IS THE ROM'S. 0x80141D04..0x80141D10
 * are lw $v1,0x28($fp) / addiu $v0,$v1,4 / addu $v1,$v0,$zero /
 * sw $v1,0x28($fp) -- the post-increment of a pointer to a 4-byte type --
 * and nothing in the function stores to 0x28($fp) before them or reads it
 * after. It is the remains of a cursor the author stopped using (the size
 * word is read as hdr[1], straight from 0x34($fp)), and func_80141DD8 carries
 * the same four instructions. Without it the function is 103 instructions
 * for 107 and `v` moves down a slot; "+= 4" on an int or on a byte pointer
 * is 106, one move short of the post-increment.
 *
 * hdr sits at 0x30 here but at 0x38 in func_80141DD8, four bytes past the end
 * of that function's five scalars. cc1 puts the array on an 8-byte boundary
 * by itself, so there is no filler local there and none is needed.
 */
s32 func_80141C2C(u8 *start, u8 *end) {
    s32 size = end - start;
    u32 out;
    u32 *p;
    u32 v;
    u32 hdr[2];

    osInvalDCache(hdr, 8);
    osWritebackDCache(hdr, 8);
    osPiStartDma(D_8025D558, 0, 0, (u32)start, hdr, 8, D_80201008);
    osRecvMesg(D_80201008, NULL, 1);
    if (hdr[0] == 0x464C4132) {
        func_80139D70(sprintf(D_8025D578, "Compressed file found"));
        p++;
        v = hdr[1];
        out = (v >> 24) & 0xFF;
        out += ((v >> 16) & 0xFF) << 8;
        out += ((v >> 8) & 0xFF) << 16;
        out += (v & 0xFF) << 24;
    } else {
        out = size;
    }
    func_80139D70(sprintf(D_8025D578, "DMAGetSize:%d\n", out));
    return out;
}

/* Load the ROM file [start, end) to dst. A compressed file is read whole
 * into a temporary block and unpacked from there, skipping the 8-byte header;
 * anything else is read straight in. */
void func_80141DD8(u8 *dst, u8 *start, u8 *end) {
    s32 size = end - start;
    u32 out;
    u32 *p;
    u8 *tmp;
    u32 v;
    u32 hdr[2];

    osInvalDCache(hdr, 8);
    osWritebackDCache(hdr, 8);
    osPiStartDma(D_8025D558, 0, 0, (u32)start, hdr, 8, D_80201008);
    osRecvMesg(D_80201008, NULL, 1);
    if (hdr[0] == 0x464C4132) {
        func_80139D70(sprintf(D_8025D578, "Compressed file found"));
        p++;
        v = hdr[1];
        out = (v >> 24) & 0xFF;
        out += ((v >> 16) & 0xFF) << 8;
        out += ((v >> 8) & 0xFF) << 16;
        out += (v & 0xFF) << 24;
        tmp = func_8013FCDC(size, 1, "tempdecomp");
        osInvalDCache(tmp, size);
        osWritebackDCache(tmp, size);
        osPiStartDma(D_8025D558, 0, 0, (u32)start, tmp, size, D_80201008);
        osRecvMesg(D_80201008, NULL, 1);
        osInvalDCache(dst, out);
        osWritebackDCache(dst, out);
        func_8012C3BC(tmp + 8, dst);
        func_80141720((void **)&tmp);
        func_80139D70(sprintf(D_8025D578, "DMAMemory:%d\n", out));
    } else {
        osInvalDCache(dst, size);
        osWritebackDCache(dst, size);
        osPiStartDma(D_8025D558, 0, 0, (u32)start, dst, size, D_80201008);
        osRecvMesg(D_80201008, NULL, 1);
        func_80139D70(sprintf(D_8025D578, "DMAMemory:%d\n", size));
    }
}

/* Heap consistency check, for each end of the table in turn: every block
 * must end where its neighbour begins ("crobbed" if not), and the sizes of
 * the used blocks must add up to the running byte count ("clodged"). On a
 * failure it reports the frame number and hangs until A is pressed.
 *
 * Nothing in the ROM calls this -- no jal and no function pointer -- so it is
 * a debug routine left in the build.
 *
 * The andi 0xFFFF that follows the andi 0x8000 in each wait loop needs no
 * cast: a plain "button & 0x8000" on the u16 member produces both. */
void func_801420E0(void) {
    Jalloc *j = &D_8025D690;
    u32 i;
    s32 total;

    total = 0;
    for (i = 0; i <= j->lastStatic; i++) {
        if (j->blocks[i].used) {
            total += j->blocks[i].size;
        }
        if (i != 0 && j->blocks[i].addr + j->blocks[i].size != j->blocks[i - 1].addr) {
            func_80139D70(sprintf(D_8025D578, "Uh-oh - memory crobbed on frame %d\n", D_802004E0));
            func_801C066C(1, 0x55F0);
            func_801793DC(0xF8, 0x64, 0x80, 0x80);
            while (!(D_801FB280[D_80202218].button & 0x8000)) {
            }
        }
    }
    if (total != j->staticBytes) {
        func_80139D70(sprintf(D_8025D578, "Uh-oh - memory clodged on frame %d\n", D_802004E0));
        func_801C066C(1, 0x55F0);
        func_801793DC(0xF8, 0x64, 0x80, 0x80);
        while (!(D_801FB280[D_80202218].button & 0x8000)) {
        }
    }
    total = 0;
    for (i = 0x4FF; i >= j->firstDynamic; i--) {
        if (j->blocks[i].used) {
            total += j->blocks[i].size;
        }
        if (i < 0x4FF && j->blocks[i + 1].addr + j->blocks[i + 1].size != j->blocks[i].addr) {
            func_80139D70(sprintf(D_8025D578, "Uh-oh - memory crobbed on frame %d\n", D_802004E0));
            func_801C066C(1, 0x55F0);
            func_801793DC(0xF8, 0x64, 0x80, 0x80);
            while (!(D_801FB280[D_80202218].button & 0x8000)) {
            }
        }
    }
    if (total != j->dynamicBytes) {
        func_80139D70(sprintf(D_8025D578, "Uh-oh - memory clodged on frame %d\n", D_802004E0));
        func_801C066C(1, 0x55F0);
        func_801793DC(0xF8, 0x64, 0x80, 0x80);
        while (!(D_801FB280[D_80202218].button & 0x8000)) {
        }
    }
}
