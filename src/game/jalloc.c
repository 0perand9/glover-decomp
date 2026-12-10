/*
 * jalloc.c: Jalloc, the game's heap allocator ("Jalloc" in its own
 * messages), and the two ROM readers on top of it.
 *
 * Records: Jalloc (gJalloc), a table of 0x500 JallocBlock entries over one
 * heap. Static blocks are carved from the top of the heap downwards and take
 * table entries upwards from 0; dynamic blocks are carved from the base
 * upwards and take entries downwards from 0x4FF. jalloc picks the dynamic
 * end once the game is running (gModeFrames and two frames drawn).
 * Entry points: jallocInit, jalloc, jfree, jallocDump; DMAGetSize and
 * DMAMemory size and load a ROM file through the PI, unpacking an "FLA2"
 * file with lzssDecode.
 * The object's extent, the split and the literals: notes/matching/jalloc.md.
 */
/* The rcsid pair stays ahead of everything that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"
#include "common.h"
#include "types.h"
#include "PR/os_message.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "lzss.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nmetype.h"
#include "objbank.h"
#include "platform.h"
#include "records.h"
#include "screen.h"
#include "sequencer.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

#define JALLOC_BLOCKS 0x500
#define FLA2_MAGIC    0x464C4132 /* "FLA2": an LZSS-compressed file */

/* One entry of the block table. `name` is the allocation tag. */
typedef struct {
    /* 0x00 */ u8 *addr;
    /* 0x04 */ s32 size;
    /* 0x08 */ char name[11];
    /* 0x13 */ u8  used;
} JallocBlock; /* 0x14 */

/* The allocator: the block table, the heap, and the two ends' indices and
 * byte counts. lastStatic starts at -1 and firstDynamic at JALLOC_BLOCKS. */
typedef struct {
    /* 0x0000 */ JallocBlock blocks[JALLOC_BLOCKS];
    /* 0x6400 */ u8 *base;
    /* 0x6404 */ s32 size;
    /* 0x6408 */ s32 lastStatic;
    /* 0x640C */ s32 firstDynamic;
    /* 0x6410 */ s32 staticBytes;
    /* 0x6414 */ s32 dynamicBytes;
} Jalloc; /* 0x6418 */

extern Jalloc gJalloc;

extern s32 sprintf(char *s, const char *fmt, ...);
extern u32 strlen(const char *s);
extern void *memcpy(void *dst, const void *src, u32 n);
extern void osInvalDCache(void *vaddr, s32 nbytes);
extern void osWritebackDCache(void *vaddr, s32 nbytes);
extern s32 osPiStartDma(void *mb, s32 pri, s32 dir, u32 devAddr, void *vAddr, u32 nbytes, void *mq);

static void *jallocStatic(s32 size, s32 clear, char *name);
static void *jallocDynamic(s32 size, s32 clear, char *name);
static s32 jfreeStatic(void **p);
static s32 jfreeDynamic(void **p);
static void jallocReset(void);
static void jallocCheck(void);

/* Zero n bytes. */
void memZero(u8 *ptr, s32 n) {
    u8 *p = ptr;
    s32 i;

    for (i = 0; i < n; i++) {
        p[i] = 0;
    }
}

/* Give the allocator its heap, rounding the size down to a multiple of 16
 * (`%`, not `&`: notes/matching/jalloc.md). */
void jallocInit(u8 *base, u32 size) {
    Jalloc *j = &gJalloc;

    if (size % 16) {
        size -= size % 16;
    }
    j->base = base;
    j->size = size;
    jallocReset();
    debugPrint(sprintf(gDebugBuf, "Jalloc initialised\n"));
}

/* Allocate `size` bytes, rounded up to a multiple of 16, tagged with `name`;
 * `clear` == 1 zeroes the block. The spelling of the round-up is the ROM's:
 * notes/matching/jalloc.md. */
void *jalloc(s32 size, s32 clear, char *name) {
    void *ret;

    if (size == 0) {
        debugPrint(sprintf(gDebugBuf, "ZERO MALLOC!!\n"));
        return NULL;
    }
    if (size % 16) {
        size += 0x10 - (size % 16);
    }
    if (gModeFrames != 0 && gGfxFrameCount >= 2) {
        ret = jallocDynamic(size, clear, name);
    } else {
        ret = jallocStatic(size, clear, name);
    }
    return ret;
}

/* Allocate a static block, from the top of the heap down:
 *  - empty table: the block is the top `size` bytes of the heap, entry 0;
 *  - otherwise look for a free entry that is big enough. If there is none
 *    (the search ran off the end, i == lastStatic + 1) append one below the
 *    lowest block, provided the heap has that much left;
 *  - a free entry that is bigger than needed is split when the table has
 *    room for another entry: the entries above it shuffle up one and the
 *    remainder becomes a free entry of its own. With no room the entry keeps
 *    its old size.
 * On failure it reports, dumps the block list and hangs.
 * The gotos, the empty loop and the dead return are the ROM's:
 * notes/matching/jalloc.md. */
static void *jallocStatic(s32 size, s32 clear, char *name) {
    u32 k;
    u32 old;
    s32 i;
    Jalloc *j = &gJalloc;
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
        debugPrint(sprintf(gDebugBuf, "Oops! trying to malloc 0 bytes\n"));
    } else {
        debugPrint(sprintf(gDebugBuf, "Cannot malloc %d - out of memory\n", size));
    }
    debugPrint(sprintf(gDebugBuf, "Jalloc size: %d\nStatic: %d\nDynamic: %d\n", j->size, j->staticBytes,
                          j->dynamicBytes));
    debugCrash((s32)"JALLOC");
    jallocDump();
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
        memZero(ret, size);
    }
    return ret;
}

/* Allocate a dynamic block: jallocStatic mirrored. Dynamic blocks are
 * carved from the base of the heap upwards and take table entries downwards
 * from 0x4FF, so the first block is at the base itself, an appended block
 * starts where the lowest-numbered one ends, and a split leaves the
 * remainder in the entry below. The failure path does not report the heap
 * totals. Same gotos as jallocStatic. */
static void *jallocDynamic(s32 size, s32 clear, char *name) {
    u32 k;
    u32 old;
    s32 i;
    Jalloc *j = &gJalloc;
    u8 *ret;

    if (j->firstDynamic == JALLOC_BLOCKS) {
        ret = j->base;
        i = JALLOC_BLOCKS - 1;
        j->blocks[i].used = 1;
        j->blocks[i].size = size;
        j->blocks[i].addr = ret;
        j->firstDynamic = i;
        goto found;
    }
    for (i = JALLOC_BLOCKS - 1; i > j->firstDynamic - 1; i--) {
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
        debugPrint(sprintf(gDebugBuf, "Oops! trying to malloc 0 bytes\n"));
    } else {
        debugPrint(sprintf(gDebugBuf, "Cannot malloc %d - out of memory\n", size));
    }
    debugCrash((s32)"JALLOC");
    jallocDump();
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
        memZero(ret, size);
    }
    return ret;
}

/* Free a static block: find *p in entries 0..lastStatic, clear the caller's
 * pointer, and release the entry. Returns 0 if the address is not a static
 * block, so jfree can tell the two ends apart. The top entry is simply popped
 * (and the free entry under it with it); any other entry is marked free and
 * coalesced with a free neighbour on either side. */
static s32 jfreeStatic(void **p) {
    s32 i;
    s32 k;
    Jalloc *j = &gJalloc;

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

/* The same for the dynamic end, mirrored. Neither merge copies `addr`: the
 * surviving entry already holds the lower address. */
static s32 jfreeDynamic(void **p) {
    s32 i;
    s32 k;
    Jalloc *j = &gJalloc;

    if (j->firstDynamic == JALLOC_BLOCKS) {
        return 0;
    }
    for (i = JALLOC_BLOCKS - 1; i >= j->firstDynamic; i--) {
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
        if (j->firstDynamic < JALLOC_BLOCKS && j->blocks[j->firstDynamic].used == 0) {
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
    if (i < JALLOC_BLOCKS - 1 && j->blocks[i + 1].used == 0) {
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
void jfree(void **p) {
    if (*p == NULL) {
        return;
    }
    if (jfreeDynamic(p)) {
        return;
    }
    jfreeStatic(p);
}

/* Empty the block table. */
static void jallocReset(void) {
    u32 i;
    Jalloc *j = &gJalloc;

    for (i = 0; i < JALLOC_BLOCKS; i++) {
        j->blocks[i].used = 0;
        j->blocks[i].addr = 0;
        j->blocks[i].size = 0;
    }
    j->lastStatic = -1;
    j->firstDynamic = JALLOC_BLOCKS;
    j->dynamicBytes = 0;
    j->staticBytes = 0;
}

/* Print the block list: the static entries upwards from 0, then the dynamic
 * entries downwards from 0x4FF, then the totals. Called when an allocation
 * fails. */
void jallocDump(void) {
    s32 used = 0;
    s32 empty = 0;
    u32 i;
    Jalloc *j = &gJalloc;

    debugPrint(sprintf(gDebugBuf, "\nJalloc block list...\n"));
    debugPrint(sprintf(gDebugBuf, "-------------------------\n"));
    debugPrint(sprintf(gDebugBuf, "%d blocks:\n", j->lastStatic + 1));
    if (j->lastStatic == -1) {
        return;
    }
    for (i = 0; i <= j->lastStatic; i++) {
        if (j->blocks[i].used) {
            used++;
        } else {
            empty++;
        }
        debugPrint(sprintf(gDebugBuf, "    block #%d (%s): at (&%x), size %d status %d\n", i, j->blocks[i].name,
                              j->blocks[i].addr, j->blocks[i].size, j->blocks[i].used));
    }
    for (i = JALLOC_BLOCKS - 1; i >= j->firstDynamic; i--) {
        if (j->blocks[i].used) {
            used++;
        } else {
            empty++;
        }
        debugPrint(sprintf(gDebugBuf, "    block #%d (%s): at (&%x), size %d status %d\n", i, j->blocks[i].name,
                              j->blocks[i].addr, j->blocks[i].size, j->blocks[i].used));
    }
    debugPrint(sprintf(gDebugBuf, "\n"));
    debugPrint(sprintf(gDebugBuf, "%d blocks used; %d blocks empty\n", used, empty));
}

/* The size a ROM file [start, end) will occupy once loaded. If it opens
 * with "FLA2" it is compressed and the second word is its unpacked size,
 * little-endian. Otherwise the size is end - start.
 * `p++` is the ROM's own uninitialised read: notes/matching/jalloc.md. */
s32 DMAGetSize(u8 *start, u8 *end) {
    s32 size = end - start;
    u32 out;
    u32 *p;
    u32 v;
    u32 hdr[2];

    osInvalDCache(hdr, 8);
    osWritebackDCache(hdr, 8);
    osPiStartDma(gDmaIoMesg, 0, 0, (u32)start, hdr, 8, &gDmaMesgQ);
    osRecvMesg(&gDmaMesgQ, NULL, OS_MESG_BLOCK);
    if (hdr[0] == FLA2_MAGIC) {
        debugPrint(sprintf(gDebugBuf, "Compressed file found"));
        p++;
        v = hdr[1];
        out = (v >> 24) & 0xFF;
        out += ((v >> 16) & 0xFF) << 8;
        out += ((v >> 8) & 0xFF) << 16;
        out += (v & 0xFF) << 24;
    } else {
        out = size;
    }
    debugPrint(sprintf(gDebugBuf, "DMAGetSize:%d\n", out));
    return out;
}

/* Load the ROM file [start, end) to dst. A compressed file is read whole
 * into a temporary block and unpacked from there, skipping the 8-byte header;
 * anything else is read straight in. */
void DMAMemory(u8 *dst, u8 *start, u8 *end) {
    s32 size = end - start;
    u32 out;
    u32 *p;
    u8 *tmp;
    u32 v;
    u32 hdr[2];

    osInvalDCache(hdr, 8);
    osWritebackDCache(hdr, 8);
    osPiStartDma(gDmaIoMesg, 0, 0, (u32)start, hdr, 8, &gDmaMesgQ);
    osRecvMesg(&gDmaMesgQ, NULL, OS_MESG_BLOCK);
    if (hdr[0] == FLA2_MAGIC) {
        debugPrint(sprintf(gDebugBuf, "Compressed file found"));
        p++;
        v = hdr[1];
        out = (v >> 24) & 0xFF;
        out += ((v >> 16) & 0xFF) << 8;
        out += ((v >> 8) & 0xFF) << 16;
        out += (v & 0xFF) << 24;
        tmp = jalloc(size, 1, "tempdecomp");
        osInvalDCache(tmp, size);
        osWritebackDCache(tmp, size);
        osPiStartDma(gDmaIoMesg, 0, 0, (u32)start, tmp, size, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, NULL, OS_MESG_BLOCK);
        osInvalDCache(dst, out);
        osWritebackDCache(dst, out);
        lzssDecode(tmp + 8, dst);
        jfree((void **)&tmp);
        debugPrint(sprintf(gDebugBuf, "DMAMemory:%d\n", out));
    } else {
        osInvalDCache(dst, size);
        osWritebackDCache(dst, size);
        osPiStartDma(gDmaIoMesg, 0, 0, (u32)start, dst, size, &gDmaMesgQ);
        osRecvMesg(&gDmaMesgQ, NULL, OS_MESG_BLOCK);
        debugPrint(sprintf(gDebugBuf, "DMAMemory:%d\n", size));
    }
}

/* Heap consistency check, for each end of the table in turn: every block
 * must end where its neighbour begins ("crobbed" if not), and the sizes of
 * the used blocks must add up to the running byte count ("clodged"). On a
 * failure it reports the frame number and waits for A. Nothing calls it. */
static void jallocCheck(void) {
    Jalloc *j = &gJalloc;
    u32 i;
    s32 total;

    total = 0;
    for (i = 0; i <= j->lastStatic; i++) {
        if (j->blocks[i].used) {
            total += j->blocks[i].size;
        }
        if (i != 0 && j->blocks[i].addr + j->blocks[i].size != j->blocks[i - 1].addr) {
            debugPrint(sprintf(gDebugBuf, "Uh-oh - memory crobbed on frame %d\n", gModeFrames));
            sndSetMasterVolume(SND_MASK_SOUNDS, 0x55F0);
            sfxPlay(0xF8, 0x64, 0x80, 0x80);
            while (!(gContPads[gPadPort].button & A_BUTTON)) {
            }
        }
    }
    if (total != j->staticBytes) {
        debugPrint(sprintf(gDebugBuf, "Uh-oh - memory clodged on frame %d\n", gModeFrames));
        sndSetMasterVolume(SND_MASK_SOUNDS, 0x55F0);
        sfxPlay(0xF8, 0x64, 0x80, 0x80);
        while (!(gContPads[gPadPort].button & A_BUTTON)) {
        }
    }
    total = 0;
    for (i = JALLOC_BLOCKS - 1; i >= j->firstDynamic; i--) {
        if (j->blocks[i].used) {
            total += j->blocks[i].size;
        }
        if (i < JALLOC_BLOCKS - 1 && j->blocks[i + 1].addr + j->blocks[i + 1].size != j->blocks[i].addr) {
            debugPrint(sprintf(gDebugBuf, "Uh-oh - memory crobbed on frame %d\n", gModeFrames));
            sndSetMasterVolume(SND_MASK_SOUNDS, 0x55F0);
            sfxPlay(0xF8, 0x64, 0x80, 0x80);
            while (!(gContPads[gPadPort].button & A_BUTTON)) {
            }
        }
    }
    if (total != j->dynamicBytes) {
        debugPrint(sprintf(gDebugBuf, "Uh-oh - memory clodged on frame %d\n", gModeFrames));
        sndSetMasterVolume(SND_MASK_SOUNDS, 0x55F0);
        sfxPlay(0xF8, 0x64, 0x80, 0x80);
        while (!(gContPads[gPadPort].button & A_BUTTON)) {
        }
    }
}
