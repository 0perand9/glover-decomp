#include "common.h"
#include "structs.h"

/* SN SYSTEMS' PC FILE-SERVER CLIENT: vram [0x8010C920, 0x8010D860), 3904
 * bytes, 24 functions, -O2. The compiled half of what used to be asm/main.s;
 * the hand-written half is src/sn/exception.s.
 *
 * This was carried as "SN's host-comms and exception code, assembly in the
 * original". That holds only for [0x8010D860, 0x8010E0D0). Counted over whole
 * words (notes/FUNCTION_REGIONS.md has the script):
 *
 *                              [0x8010C920,   [0x8010D860,
 *                               0x8010D860)    0x8010E0D0)
 *   mfc0/mtc0/eret                   0             51
 *   cache                            0              2
 *   ld/sd                            0            121
 *   $k0/$k1 as an operand            0            153
 *   addiu $sp,$sp,-N prologue       20              0
 *   addu rd,rs,$zero (cc1 move)    164              0
 *
 * and every function below has cc1's shape: $s registers saved in the
 * prologue interleaved with argument copies, the first call's delay slot
 * filled by a save, returns through `jr $ra`. 0x8010D860 is 16-aligned and is
 * where the language changes, so it is the upper seam. Nothing inside the
 * range is fill and every function end is flush, so whether this is one
 * object or several cannot be told; it is carved as one.
 *
 * What it is. Everything talks to the SN development board through PI space:
 * func_8010C988/func_8010C9C0 write/read a word after polling PI_STATUS
 * (0xA4600010) for idle, the next group moves bytes and blocks between RAM
 * and the board on top of those, and func_8010D39C posts a four-word command
 * to the mailbox at 0xB1FFFFE0..0xB1FFFFEC and spins until the host answers.
 * The seven wrappers above it issue commands 0x101..0x707, which are SN's
 * PCinit, PCopen(name, mode), PCcreat(name, attr), PCclose(fd),
 * PCread(fd, buf, len), PCwrite(fd, buf, len), PClseek(fd, offset, mode);
 * the game's demo recorder calls PCopen/PCwrite/PCclose
 * (func_8010D4DC/func_8010D728/func_8010D5FC, src/code_80180A80.c).
 * func_8010D104 installs the hand-written vectors (sn_install_vectors,
 * src/sn/exception.s) and func_8010D170 is the debugger's command loop that
 * sn_exception_handler there enters.
 *
 * All 24 functions are C and byte-exact. The object's .rodata is
 * func_8010D170's switch table, jtbl_80100040, the first nine words of
 * .rodata (ROM 0x1040..0x1064, its subsegment in glover.yaml); it has no
 * "$Revision:" pair. It has no .data or .bss of its own: D_801F5680..
 * D_801F59B2 and D_801F5808, which it uses, are at the head of .bss, below
 * everything any game object defines, and are not claimed here.
 */

#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern u32 sn_get_sr(void);
extern void sn_set_sr(u32 sr);
extern void sn_install_vectors(void);
extern volatile s32 D_801F5680;
extern u8 D_801F5690[];
extern u8 D_801F59B0;
extern u8 D_801F59B2;
extern s32 D_801F5808;

/* The memory map func_8010CF54 checks a host request against: defined in
 * src/code_801E5840.c (MemRegion is in include/structs.h). */
extern MemRegion D_801E5840[];

s32 func_8010C920(void) {
    u32 sr = sn_get_sr();

    sn_set_sr(sr & ~1);
    return sr & 1;
}

void func_8010C958(s32 ie) {
    sn_set_sr(sn_get_sr() | ie);
}

void func_8010C988(u32 addr, u32 value) {
    while (*(volatile u32 *)0xA4600010 & 3) {
    }
    *(u32 *)addr = value;
}

u32 func_8010C9C0(u32 addr) {
    while (*(volatile u32 *)0xA4600010 & 3) {
    }
    return *(u32 *)addr;
}

void func_8010C9FC(s32 n) {
    for (D_801F5680 = 0; D_801F5680 < n; D_801F5680++) {
    }
}

u8 func_8010CA44(u32 addr) {
    s32 shift = (~addr & 3) * 8;

    return func_8010C9C0(addr & ~3) >> shift;
}

void func_8010CA84(u32 src, u8 *dst, u32 n) {
    u32 w;

    while (n != 0) {
        if ((src & 3) == 0) {
            break;
        }
        *dst++ = func_8010CA44(src++);
        n--;
    }
    while (n >= 4) {
        w = func_8010C9C0(src);
        *dst++ = w >> 24;
        *dst++ = w >> 16;
        *dst++ = w >> 8;
        *dst++ = w;
        src += 4;
        n -= 4;
    }
    while (n != 0) {
        *dst++ = func_8010CA44(src++);
        n--;
    }
}

void func_8010CB60(u32 addr, u8 value) {
    s32 shift = (~addr & 3) * 8;
    u32 *p = (u32 *)(addr & ~3);

    *p = (*p & ~(0xFF << shift)) | (value << shift);
}

void func_8010CB9C(u32 src, u32 dst, u32 n) {
    u32 w;

    while (n != 0) {
        if ((src & 3) == 0) {
            break;
        }
        func_8010CB60(dst++, func_8010CA44(src++));
        n--;
    }
    while (n >= 4) {
        w = func_8010C9C0(src);
        func_8010CB60(dst++, w >> 24);
        func_8010CB60(dst++, w >> 16);
        func_8010CB60(dst++, w >> 8);
        func_8010CB60(dst++, w);
        src += 4;
        n -= 4;
    }
    while (n != 0) {
        func_8010CB60(dst++, func_8010CA44(src++));
        n--;
    }
}

void func_8010CCB0(u32 addr, u8 value) {
    s32 shift = (~addr & 3) * 8;

    addr &= ~3;
    func_8010C988(addr, (func_8010C9C0(addr) & ~(0xFF << shift)) | (value << shift));
}

void func_8010CD28(u32 dst, u8 *src, u32 n) {
    while (n != 0) {
        if ((dst & 3) == 0) {
            break;
        }
        func_8010CCB0(dst++, *src++);
        n--;
    }
    while (n >= 4) {
        func_8010C988(dst, (src[0] << 24) | (src[1] << 16) | (src[2] << 8) | src[3]);
        dst += 4;
        src += 4;
        n -= 4;
    }
    while (n != 0) {
        func_8010CCB0(dst++, *src++);
        n--;
    }
}

void func_8010CE14(u32 dst, u8 c, u32 n) {
    u32 w;

    while (n != 0) {
        if ((dst & 3) == 0) {
            break;
        }
        func_8010CCB0(dst++, c);
        n--;
    }
    /* The fill word is built after the n >= 4 test and held in $s2. Built
     * inside a plain while, loop.c hoists only part of it (6/53). */
    if (n >= 4) {
        w = (c << 24) | (c << 16) | (c << 8) | c;
        do {
            func_8010C988(dst, w);
            n -= 4;
            dst += 4;
        } while (n >= 4);
    }
    while (n != 0) {
        func_8010CCB0(dst++, c);
        n--;
    }
}

void func_8010CEE0(u32 dst, u32 src, u32 n) {
    while (n--) {
        func_8010CCB0(dst++, func_8010CA44(src++));
    }
}

void func_8010CF54(s32 mode) {
    u32 buf = 0xB1FE0000;
    u32 addr = func_8010C9C0(0xB1FFFFF4);
    u32 len = func_8010C9C0(0xB1FFFFF8);
    u32 n;
    u32 flags;
    s32 i;

    if (addr > 0xEFFFFFFF) {
        addr += (u32)D_801F5690 - 0xF1000000;
    }
    while (len != 0) {
        for (i = 0; D_801E5840[i].end < addr; i++) {
        }
        /* `end - addr + 1` is 103/108: fold reassociates it into an add of 1
         * after the subtract, where the ROM subtracts addr - 1. */
        n = D_801E5840[i].end + 1 - addr;
        if (len < n) {
            n = len;
        }
        flags = D_801E5840[i].flags;
        if (!(flags & mode)) {
            if (mode == 1) {
                func_8010CE14(buf, 0, n);
            }
        } else if (flags & 4) {
            if (mode == 1) {
                func_8010CEE0(buf, addr, n);
            } else {
                func_8010CEE0(addr, buf, n);
            }
        } else if (mode == 1) {
            func_8010CD28(buf, (u8 *)addr, n);
        } else if (flags & 8) {
            func_8010CB9C(buf, addr, n);
        } else {
            func_8010CA84(buf, (u8 *)addr, n);
        }
        buf += n;
        len -= n;
        addr += n;
    }
}

void func_8010D104(void) {
    s32 ie = func_8010C920();

    sn_install_vectors();
    func_8010C988(0xB1FFFFF0, 0);
    func_8010C988(0xB1FFFFFC, 0);
    D_801F59B0 = 1;
    D_801F59B2 = 0xFF;
    func_8010C958(ie);
}

/* The debugger's command loop, which sn_exception_handler
 * (src/sn/exception.s) enters: wait for the host to post a command in the mailbox word at
 * 0xB1FFFFF0, acknowledge it with 0x101 at 0xB1FFFFFC, wait for the host to
 * take the acknowledgement, and act on it. 2 means the host has gone away.
 * Commands 0x10..0x18. 0x10 is acknowledged and does nothing: the ROM's
 * switch table is nine words based at 0x10 (jtbl_80100040, owned here now),
 * and its first entry is the end of the switch, where a `break` goes; with
 * no 0x10 label cc1 builds eight words based at 0x11. 0x11 leaves the loop once the debugger is running
 * (D_801F59B2 nonzero); 0x12 stops it and masks the interrupt again; 0x13,
 * 0x14 and 0x15 set its state; 0x16 reports that state at 0xB1FE0000; 0x17
 * and 0x18 call func_8010CF54 with 2 and 1. */
void func_8010D170(void) {
    s32 cmd;
    s32 stay;

    do {
        stay = 1;
        while ((cmd = func_8010C9C0(0xB1FFFFF0)) == 0) {
            func_8010C9FC(1000);
        }
        if (cmd == 2) {
            func_8010C988(0xB1FFFFFC, 0);
            func_8010C9FC(1000);
            continue;
        }
        func_8010C988(0xB1FFFFFC, 0x101);
        while (func_8010C9C0(0xB1FFFFF0) == cmd) {
            func_8010C9FC(500);
        }
        if (func_8010C9C0(0xB1FFFFF0) == 2) {
            func_8010C988(0xB1FFFFFC, 0);
            continue;
        }
        switch (cmd) {
        case 0x10:
            break;
        case 0x11:
            stay = 0;
            break;
        case 0x12:
            D_801F59B0 = 0;
            D_801F59B2 = 0;
            D_801F5808 &= ~1;
            sn_set_sr(sn_get_sr() & ~1);
            break;
        case 0x13:
            D_801F59B2 = 0;
            D_801F59B0 = 0;
            break;
        case 0x14:
            D_801F59B2 = 0xFF;
            break;
        case 0x15:
            D_801F59B2 = 0;
            break;
        case 0x16:
            func_8010C988(0xB1FE0000, (D_801F59B2 << 24) | (D_801F59B0 << 16));
            break;
        case 0x17:
            func_8010CF54(2);
            break;
        case 0x18:
            func_8010CF54(1);
            break;
        }
        func_8010C988(0xB1FFFFFC, 0);
        while (func_8010C9C0(0xB1FFFFF0) == 1) {
            func_8010C9FC(500);
        }
    } while (stay || D_801F59B2 == 0);
}

s32 func_8010D39C(s32 cmd, s32 arg0, s32 arg1, s32 arg2) {
    func_8010C988(0xB1FFFFE4, arg0);
    func_8010C988(0xB1FFFFE8, arg1);
    func_8010C988(0xB1FFFFEC, arg2);
    func_8010C988(0xB1FFFFE0, cmd);
    do {
        func_8010C9FC(1000);
        if (func_8010C9C0(0xB1FFFFF0) != 0) {
            func_8010C988(0xB1FFFFE0, 0);
            /* `break 1` at 0x8010D420: a debugger trap, which C has no
             * spelling for. The original had inline assembly here too. */
            __asm__("break 1");
            func_8010C988(0xB1FFFFE0, cmd);
        }
    } while (func_8010C9C0(0xB1FFFFE0) != 0);
    return func_8010C9C0(0xB1FFFFDC);
}

s32 func_8010D470(char *s) {
    char *p = s;

    while (*p++ != 0) {
    }
    return p - s;
}

s32 func_8010D490(void) {
    s32 ie = func_8010C920();
    s32 ret = func_8010D39C(0x101, 0, 0, 0);

    func_8010C958(ie);
    return ret;
}

s32 func_8010D4DC(char *name, s32 mode) {
    s32 ie = func_8010C920();
    s32 len = func_8010D470(name);
    s32 ret;

    func_8010CD28(0xB1FF0000, (u8 *)name, len);
    ret = func_8010D39C(0x202, len, mode, 0);
    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    func_8010C958(ie);
    return ret;
}

s32 func_8010D56C(char *name, s32 attr) {
    s32 ie = func_8010C920();
    s32 len = func_8010D470(name);
    s32 ret;

    func_8010CD28(0xB1FF0000, (u8 *)name, len);
    ret = func_8010D39C(0x303, len, attr, 0);
    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    func_8010C958(ie);
    return ret;
}

s32 func_8010D5FC(s32 fd) {
    s32 ie = func_8010C920();
    s32 ret = func_8010D39C(0x404, fd, 0, 0);

    if (ret & 0x8000) {
        ret |= 0xFFFF0000;
    }
    func_8010C958(ie);
    return ret;
}

/* A zero-length reply returns without restoring the interrupt state: the ROM
 * branches straight to the epilogue at 0x8010D6F8, past the call at
 * 0x8010D6F0. func_8010D728 does the same at 0x8010D7A0. */
s32 func_8010D664(s32 fd, u8 *buf, u32 len) {
    s32 ie = func_8010C920();
    s32 total = 0;
    u32 n;

    while (len != 0) {
        n = func_8010D39C(0x505, fd, MIN(len, 0x8000), 0);
        if (n == 0) {
            return total;
        }
        func_8010CA84(0xB1FF0000, buf, n);
        buf += n;
        len -= n;
        total += n;
    }
    func_8010C958(ie);
    return total;
}

s32 func_8010D728(s32 fd, u8 *buf, u32 len) {
    s32 ie = func_8010C920();
    s32 total = 0;
    u32 chunk;
    u32 n;

    while (len != 0) {
        chunk = MIN(len, 0x8000);
        func_8010CD28(0xB1FF0000, buf, chunk);
        n = func_8010D39C(0x606, fd, chunk, 0);
        if (n == 0) {
            return total;
        }
        buf += n;
        len -= n;
        total += n;
    }
    func_8010C958(ie);
    return total;
}

s32 func_8010D7F0(s32 fd, s32 offset, s32 whence) {
    s32 ie = func_8010C920();
    s32 ret = func_8010D39C(0x707, fd, offset, whence);

    func_8010C958(ie);
    return ret;
}
