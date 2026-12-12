/*
 * libsn.c: SN Systems' PC file-server client and debugger stub, SN's library
 * code linked into the game (the hand-written half is exception.s).
 *
 * Everything talks to the SN development board through PI space: snPiWrite /
 * snPiRead move a word once the PI is idle, the next group moves bytes and
 * blocks on top of those, and snHostCommand posts a command and three
 * arguments to the mailbox and spins until the host answers. The seven PC*
 * wrappers are SN's file server (the game's demo recorder, debug.c, uses
 * PCopen/PCwrite/PCclose). snInit installs the exception vectors and
 * snCommandLoop is the debugger's command loop sn_exception_handler enters;
 * snMemTransfer serves its memory reads and writes through gSnMemMap
 * (memmap.c, the library's text-less object).
 *
 * Entry points: PCinit .. PClseek, snInit, snCommandLoop (from exception.s).
 * The object's extent and evidence: notes/matching/libsn.md.
 */
#include "common.h"
#include "libsn.h"
#include "memmap.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* PI_STATUS, through KSEG1; its low two bits are the DMA and I/O busy flags. */
#define SN_PI_STATUS    0xA4600010
#define SN_PI_BUSY      3

/* The board's mailbox and buffers in PI space. */
#define SN_HOST_ANSWER  0xB1FFFFDC /* the host's answer to a command */
#define SN_HOST_CMD     0xB1FFFFE0 /* a PC* command; zero once the host took it */
#define SN_HOST_ARG0    0xB1FFFFE4
#define SN_HOST_ARG1    0xB1FFFFE8
#define SN_HOST_ARG2    0xB1FFFFEC
#define SN_DBG_CMD      0xB1FFFFF0 /* a debugger command from the host */
#define SN_DBG_ADDR     0xB1FFFFF4 /* snMemTransfer's address */
#define SN_DBG_LEN      0xB1FFFFF8 /* and length */
#define SN_DBG_ACK      0xB1FFFFFC
#define SN_DBG_BUF      0xB1FE0000 /* snMemTransfer's data, and the state report */
#define SN_FILE_BUF     0xB1FF0000 /* file names and file data */
#define SN_FILE_CHUNK   0x8000     /* the most PCread/PCwrite move at once */

/* The file server's commands. */
#define PC_CMD_INIT     0x101
#define PC_CMD_OPEN     0x202
#define PC_CMD_CREAT    0x303
#define PC_CMD_CLOSE    0x404
#define PC_CMD_READ     0x505
#define PC_CMD_WRITE    0x606
#define PC_CMD_LSEEK    0x707

extern u32 sn_get_sr(void);
extern void sn_set_sr(u32 sr);
extern void sn_install_vectors(void);
extern volatile s32 gSnDelayCount;
extern u8 gSnSaveArea[];
extern u8 gSnStopCode;
extern u8 gSnRunState;
extern s32 gSnSavedStatus;

/* The memory map snMemTransfer checks a host request against: defined in
 * memmap.c (MemRegion is in memmap.h). */
extern MemRegion gSnMemMap[];

s32 snIntDisable(void) {
    u32 sr = sn_get_sr();

    sn_set_sr(sr & ~1);
    return sr & 1;
}

void snIntRestore(s32 ie) {
    sn_set_sr(sn_get_sr() | ie);
}

void snPiWrite(u32 addr, u32 value) {
    while (*(volatile u32 *)SN_PI_STATUS & SN_PI_BUSY) {
    }
    *(u32 *)addr = value;
}

u32 snPiRead(u32 addr) {
    while (*(volatile u32 *)SN_PI_STATUS & SN_PI_BUSY) {
    }
    return *(u32 *)addr;
}

void snDelay(s32 n) {
    for (gSnDelayCount = 0; gSnDelayCount < n; gSnDelayCount++) {
    }
}

u8 snPiReadByte(u32 addr) {
    s32 shift = (~addr & 3) * 8;

    return snPiRead(addr & ~3) >> shift;
}

void snPiReadBlock(u32 src, u8 *dst, u32 n) {
    u32 w;

    while (n != 0) {
        if ((src & 3) == 0) {
            break;
        }
        *dst++ = snPiReadByte(src++);
        n--;
    }
    while (n >= 4) {
        w = snPiRead(src);
        *dst++ = w >> 24;
        *dst++ = w >> 16;
        *dst++ = w >> 8;
        *dst++ = w;
        src += 4;
        n -= 4;
    }
    while (n != 0) {
        *dst++ = snPiReadByte(src++);
        n--;
    }
}

void snPokeByte(u32 addr, u8 value) {
    s32 shift = (~addr & 3) * 8;
    u32 *p = (u32 *)(addr & ~3);

    *p = (*p & ~(0xFF << shift)) | (value << shift);
}

void snPiReadBlockPoke(u32 src, u32 dst, u32 n) {
    u32 w;

    while (n != 0) {
        if ((src & 3) == 0) {
            break;
        }
        snPokeByte(dst++, snPiReadByte(src++));
        n--;
    }
    while (n >= 4) {
        w = snPiRead(src);
        snPokeByte(dst++, w >> 24);
        snPokeByte(dst++, w >> 16);
        snPokeByte(dst++, w >> 8);
        snPokeByte(dst++, w);
        src += 4;
        n -= 4;
    }
    while (n != 0) {
        snPokeByte(dst++, snPiReadByte(src++));
        n--;
    }
}

void snPiWriteByte(u32 addr, u8 value) {
    s32 shift = (~addr & 3) * 8;

    addr &= ~3;
    snPiWrite(addr, (snPiRead(addr) & ~(0xFF << shift)) | (value << shift));
}

void snPiWriteBlock(u32 dst, u8 *src, u32 n) {
    while (n != 0) {
        if ((dst & 3) == 0) {
            break;
        }
        snPiWriteByte(dst++, *src++);
        n--;
    }
    while (n >= 4) {
        snPiWrite(dst, (src[0] << 24) | (src[1] << 16) | (src[2] << 8) | src[3]);
        dst += 4;
        src += 4;
        n -= 4;
    }
    while (n != 0) {
        snPiWriteByte(dst++, *src++);
        n--;
    }
}

void snPiFill(u32 dst, u8 c, u32 n) {
    u32 w;

    while (n != 0) {
        if ((dst & 3) == 0) {
            break;
        }
        snPiWriteByte(dst++, c);
        n--;
    }
    /* The fill word is built behind the test: notes/matching/libsn.md. */
    if (n >= 4) {
        w = (c << 24) | (c << 16) | (c << 8) | c;
        do {
            snPiWrite(dst, w);
            n -= 4;
            dst += 4;
        } while (n >= 4);
    }
    while (n != 0) {
        snPiWriteByte(dst++, c);
        n--;
    }
}

void snPiCopy(u32 dst, u32 src, u32 n) {
    while (n--) {
        snPiWriteByte(dst++, snPiReadByte(src++));
    }
}

void snMemTransfer(s32 mode) {
    u32 buf = SN_DBG_BUF;
    u32 addr = snPiRead(SN_DBG_ADDR);
    u32 len = snPiRead(SN_DBG_LEN);
    u32 n;
    u32 flags;
    s32 i;

    if (addr > 0xEFFFFFFF) {
        addr += (u32)gSnSaveArea - 0xF1000000;
    }
    while (len != 0) {
        for (i = 0; gSnMemMap[i].end < addr; i++) {
        }
        /* Not `end - addr + 1`: notes/matching/libsn.md. */
        n = gSnMemMap[i].end + 1 - addr;
        if (len < n) {
            n = len;
        }
        flags = gSnMemMap[i].flags;
        if (!(flags & mode)) {
            if (mode == MEMMAP_READ) {
                snPiFill(buf, 0, n);
            }
        } else if (flags & MEMMAP_PI) {
            if (mode == MEMMAP_READ) {
                snPiCopy(buf, addr, n);
            } else {
                snPiCopy(addr, buf, n);
            }
        } else if (mode == MEMMAP_READ) {
            snPiWriteBlock(buf, (u8 *)addr, n);
        } else if (flags & MEMMAP_WORD) {
            snPiReadBlockPoke(buf, addr, n);
        } else {
            snPiReadBlock(buf, (u8 *)addr, n);
        }
        buf += n;
        len -= n;
        addr += n;
    }
}

void snInit(void) {
    s32 ie = snIntDisable();

    sn_install_vectors();
    snPiWrite(SN_DBG_CMD, 0);
    snPiWrite(SN_DBG_ACK, 0);
    gSnStopCode = 1;
    gSnRunState = 0xFF;
    snIntRestore(ie);
}

/* The debugger's command loop, which sn_exception_handler (lib/libsn/src/exception.s)
 * enters: wait for the host to post a command at SN_DBG_CMD, acknowledge it
 * with 0x101, wait for the host to take the acknowledgement, and act on it.
 * 2 means the host has gone away. 0x10 does nothing (the label is the ROM's:
 * notes/matching/libsn.md); 0x11 leaves the loop once the debugger is running
 * (D_801F59B2 nonzero); 0x12 stops it and masks the interrupt again; 0x13,
 * 0x14 and 0x15 set its state; 0x16 reports that state at SN_DBG_BUF; 0x17
 * and 0x18 serve a memory write and read. */
void snCommandLoop(void) {
    s32 cmd;
    s32 stay;

    do {
        stay = 1;
        while ((cmd = snPiRead(SN_DBG_CMD)) == 0) {
            snDelay(1000);
        }
        if (cmd == 2) {
            snPiWrite(SN_DBG_ACK, 0);
            snDelay(1000);
            continue;
        }
        snPiWrite(SN_DBG_ACK, 0x101);
        while (snPiRead(SN_DBG_CMD) == cmd) {
            snDelay(500);
        }
        if (snPiRead(SN_DBG_CMD) == 2) {
            snPiWrite(SN_DBG_ACK, 0);
            continue;
        }
        switch (cmd) {
        case 0x10:
            break;
        case 0x11:
            stay = 0;
            break;
        case 0x12:
            gSnStopCode = 0;
            gSnRunState = 0;
            gSnSavedStatus &= ~1;
            sn_set_sr(sn_get_sr() & ~1);
            break;
        case 0x13:
            gSnRunState = 0;
            gSnStopCode = 0;
            break;
        case 0x14:
            gSnRunState = 0xFF;
            break;
        case 0x15:
            gSnRunState = 0;
            break;
        case 0x16:
            snPiWrite(SN_DBG_BUF, (gSnRunState << 24) | (gSnStopCode << 16));
            break;
        case 0x17:
            snMemTransfer(MEMMAP_WRITE);
            break;
        case 0x18:
            snMemTransfer(MEMMAP_READ);
            break;
        }
        snPiWrite(SN_DBG_ACK, 0);
        while (snPiRead(SN_DBG_CMD) == 1) {
            snDelay(500);
        }
    } while (stay || gSnRunState == 0);
}

s32 snHostCommand(s32 cmd, s32 arg0, s32 arg1, s32 arg2) {
    snPiWrite(SN_HOST_ARG0, arg0);
    snPiWrite(SN_HOST_ARG1, arg1);
    snPiWrite(SN_HOST_ARG2, arg2);
    snPiWrite(SN_HOST_CMD, cmd);
    do {
        snDelay(1000);
        if (snPiRead(SN_DBG_CMD) != 0) {
            snPiWrite(SN_HOST_CMD, 0);
            /* A debugger trap C cannot spell (owner ruling of 2026-12-09). */
            __asm__("break 1");
            snPiWrite(SN_HOST_CMD, cmd);
        }
    } while (snPiRead(SN_HOST_CMD) != 0);
    return snPiRead(SN_HOST_ANSWER);
}

s32 snStrSize(char *s) {
    char *p = s;

    while (*p++ != 0) {
    }
    return p - s;
}

s32 PCinit(void) {
    s32 ie = snIntDisable();
    s32 ret = snHostCommand(PC_CMD_INIT, 0, 0, 0);

    snIntRestore(ie);
    return ret;
}

s32 PCopen(char *name, s32 mode) {
    s32 ie = snIntDisable();
    s32 len = snStrSize(name);
    s32 ret;

    snPiWriteBlock(SN_FILE_BUF, (u8 *)name, len);
    ret = snHostCommand(PC_CMD_OPEN, len, mode, 0);
    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    snIntRestore(ie);
    return ret;
}

s32 PCcreat(char *name, s32 attr) {
    s32 ie = snIntDisable();
    s32 len = snStrSize(name);
    s32 ret;

    snPiWriteBlock(SN_FILE_BUF, (u8 *)name, len);
    ret = snHostCommand(PC_CMD_CREAT, len, attr, 0);
    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    snIntRestore(ie);
    return ret;
}

s32 PCclose(s32 fd) {
    s32 ie = snIntDisable();
    s32 ret = snHostCommand(PC_CMD_CLOSE, fd, 0, 0);

    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    snIntRestore(ie);
    return ret;
}

/* A zero-length reply returns without restoring the interrupt state, as the
 * ROM does; PCwrite does the same. */
s32 PCread(s32 fd, u8 *buf, u32 len) {
    s32 ie = snIntDisable();
    s32 total = 0;
    u32 n;

    while (len != 0) {
        n = snHostCommand(PC_CMD_READ, fd, MIN(len, SN_FILE_CHUNK), 0);
        if (n == 0) {
            return total;
        }
        snPiReadBlock(SN_FILE_BUF, buf, n);
        buf += n;
        len -= n;
        total += n;
    }
    snIntRestore(ie);
    return total;
}

s32 PCwrite(s32 fd, u8 *buf, u32 len) {
    s32 ie = snIntDisable();
    s32 total = 0;
    u32 chunk;
    u32 n;

    while (len != 0) {
        chunk = MIN(len, SN_FILE_CHUNK);
        snPiWriteBlock(SN_FILE_BUF, buf, chunk);
        n = snHostCommand(PC_CMD_WRITE, fd, chunk, 0);
        if (n == 0) {
            return total;
        }
        buf += n;
        len -= n;
        total += n;
    }
    snIntRestore(ie);
    return total;
}

s32 PClseek(s32 fd, s32 offset, s32 whence) {
    s32 ie = snIntDisable();
    s32 ret = snHostCommand(PC_CMD_LSEEK, fd, offset, whence);

    snIntRestore(ie);
    return ret;
}
