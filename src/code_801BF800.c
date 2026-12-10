#include "common.h"
#include "libaudio/synthInternals.h"
#include "audiomgr.h"

/* IDO-COMPILED AUDIO OBJECT 1 of 3: vram [0x801BF800, 0x801C2C10), 93
 * functions in [0x801BF800, 0x801C2C08) and then IDO's own padding of .text
 * to a multiple of 16 bytes.
 *
 * Until 2026-12-09 these bytes were the tail of asm/main1f2.s and were counted
 * as RSP microcode. They are CPU code, and NOT the game's compiler's: see the
 * glover.yaml comment on this segment and notes/FUNCTION_REGIONS.md for the
 * counts (`or` moves, home-slot stores of unused arguments in leaf
 * functions, 0 `addu` moves where every SN-built object has them).
 *
 * What it is: a music sequencer. The first 43 functions are leaf event
 * handlers, each taking (state, stream pointer) and returning the advanced
 * stream pointer; their addresses are the table at 0x801F40C0 (the end of
 * this file), which func_801C15B8 indexes and calls through `jalr`. The
 * stream is read a byte at a time with MIDI-style variable-length numbers
 * (the `andi 0x80` continuation test in func_801BF824). func_801C0300 is its
 * initialiser (alHeapInit, alHeapDBAlloc, alSynAllocVoice, alSynAddPlayer,
 * and the audio-manager constructor func_801C2C10 in the next object);
 * func_801C1338 is the synthesizer player's tick and func_801C15B8 steps one
 * track. func_801C0694 starts a song (relocating its offset tables in place
 * the first time), func_801C08E4/func_801C0808 a sound effect; the
 * func_801C0A2C..func_801C0FD8 group are the per-song controls; requests
 * from other threads go through the ring in func_801C12A0/func_801C1184.
 * .rodata 0x8010C170..0x8010C200, .data 0x801F40C0..0x801F4170 (the handler
 * table) and .bss 0x802AB010..0x802AB090 are this object's own.
 *
 * The count loops over the track array are spelt `while (i < n) { i++; ...`
 * where the ROM requires it: that is the form whose counter is live in $v0
 * from before the bounds load (func_801C0C1C 21/21, 14/21 as a `for`).
 *
 * In func_801C0B00, func_801C0C70 and func_801C0CD4 `i = 0; tr = ...;` share
 * a line, and that is what the ROM records: IDO's as1 does not move an
 * instruction across a source-line boundary (the .loc it carries), and only
 * with both on one line does it schedule the track-base load ahead of the
 * counter's `move $v0,$zero`, as the ROM has. Measured: the same function
 * with that one line break and nothing else changed swaps the two
 * instructions (26/28 against 28/28).
 *
 * Still GLOBAL_ASM (near-miss notes in notes/nearmiss/ido_audio/):
 *   none: every function in this file is C.
 *
 * Built by IDO 7.1 -O2 -mips2 (Makefile, IDO_TUS; notes/IDO_AUDIO.md).
 */

#define PI 3.1415926

#define TRUE 1
#define FALSE 0

typedef struct SeqTrack {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 *unk004;
    /* 0x008 */ s32 unk008;
    /* 0x00C */ u32 unk00C;
    /* 0x010 */ s32 unk010;
    /* 0x014 */ u32 unk014;
    /* 0x018 */ u32 unk018;
    /* 0x01C */ s32 unk01C;
    /* 0x020 */ f32 unk020;
    /* 0x024 */ f32 unk024;
    /* 0x028 */ f32 unk028;
    /* 0x02C */ f32 unk02C;
    /* 0x030 */ f32 unk030;
    /* 0x034 */ u8 *unk034;
    /* 0x038 */ u8 *unk038;
    /* 0x03C */ u32 unk03C;
    /* 0x040 */ u32 unk040;
    /* 0x044 */ s32 unk044;
    /* 0x048 */ s32 unk048;
    /* 0x04C */ f32 unk04C;
    /* 0x050 */ f32 unk050;
    /* 0x054 */ u32 unk054;
    /* 0x058 */ f32 unk058;
    /* 0x05C */ f32 unk05C;
    /* 0x060 */ f32 unk060;
    /* 0x064 */ s32 unk064;
    /* 0x068 */ f32 unk068;
    /* 0x06C */ f32 unk06C;
    /* 0x070 */ f32 unk070;
    /* 0x074 */ struct SeqSong *song;
    /* 0x078 */ s32 unk078;
    /* 0x07C */ u8 *unk07C;
    /* 0x080 */ u8 *unk080;
    /* 0x084 */ u8 *unk084;
    /* 0x088 */ u8 *unk088;
    /* 0x08C */ f32 unk08C;
    /* 0x090 */ u32 unk090;
    /* 0x094 */ s16 unk094;
    /* 0x096 */ u16 unk096;
    /* 0x098 */ u16 unk098;
    /* 0x09A */ s16 unk09A;
    /* 0x09C */ u16 unk09C;
    /* 0x09E */ u16 unk09E;
    /* 0x0A0 */ u16 unk0A0;
    /* 0x0A2 */ u16 unk0A2;
    /* 0x0A4 */ u16 unk0A4;
    /* 0x0A6 */ u16 unk0A6;
    /* 0x0A8 */ u16 unk0A8;
    /* 0x0AA */ u16 unk0AA;
    /* 0x0AC */ s16 unk0AC;
    /* 0x0AE */ u16 unk0AE;
    /* 0x0B0 */ u16 unk0B0;
    /* 0x0B2 */ u8 unk0B2;
    /* 0x0B3 */ u8 unk0B3;
    /* 0x0B4 */ u8 unk0B4;
    /* 0x0B5 */ u8 unk0B5;
    /* 0x0B6 */ u8 unk0B6;
    /* 0x0B7 */ u8 unk0B7;
    /* 0x0B8 */ u8 unk0B8;
    /* 0x0B9 */ u8 unk0B9;
    /* 0x0BA */ u8 unk0BA;
    /* 0x0BB */ u8 unk0BB;
    /* 0x0BC */ u8 unk0BC;
    /* 0x0BD */ u8 unk0BD;
    /* 0x0BE */ u8 unk0BE;
    /* 0x0BF */ u8 unk0BF;
    /* 0x0C0 */ u8 unk0C0;
    /* 0x0C1 */ u8 unk0C1;
    /* 0x0C2 */ u8 unk0C2;
    /* 0x0C3 */ u8 unk0C3;
    /* 0x0C4 */ u8 unk0C4;
    /* 0x0C5 */ u8 unk0C5;
    /* 0x0C6 */ u8 unk0C6;
    /* 0x0C7 */ u8 unk0C7;
    /* 0x0C8 */ u8 unk0C8;
    /* 0x0C9 */ u8 unk0C9;
    /* 0x0CA */ u8 unk0CA;
    /* 0x0CB */ u8 unk0CB;
    /* 0x0CC */ u8 unk0CC;
    /* 0x0CD */ s8 unk0CD;
    /* 0x0CE */ u8 unk0CE;
    /* 0x0CF */ u8 unk0CF;
    /* 0x0D0 */ u8 unk0D0;
    /* 0x0D1 */ u8 unk0D1;
    /* 0x0D2 */ u8 unk0D2;
    /* 0x0D3 */ u8 unk0D3;
    /* 0x0D4 */ s8 unk0D4;
    /* 0x0D5 */ u8 unk0D5;
    /* 0x0D6 */ u8 unk0D6;
    /* 0x0D7 */ u8 depth;
    /* 0x0D8 */ f32 unk0D8;
    /* 0x0DC */ u8 *retPtr[4];
    /* 0x0EC */ u8 *ret038[4];
    /* 0x0FC */ u8 *ret034[4];
    /* 0x10C */ u16 ret09E[4];
    /* 0x114 */ u16 ret0A0[4];
    /* 0x11C */ u8 retCount[4];
    /* 0x120 */ u8 ret0B8[4];
    /* 0x124 */ u8 ret070[4];
    /* 0x128 */ u8 pad128[0x134 - 0x128];
} SeqTrack;

typedef u8 *(*SeqHandler)(struct SeqTrack *t, u8 *p);

extern SeqHandler D_801F40C0[];

typedef struct SeqSong {
    /* 0x00 */ s32 numTracks;
    /* 0x04 */ u8 **tracks;
    /* 0x08 */ u8 **unk08;
    /* 0x0C */ u8 **unk0C;
    /* 0x10 */ u8 *unk10;
    /* 0x14 */ s32 *unk14;
} SeqSong;

typedef struct {
    /* 0x00 */ u8 type;
    /* 0x04 */ s32 arg;
} SeqMsg;

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ u32 flags;
    /* 0x14 */ u8 pad14[0x20 - 0x14];
    /* 0x20 */ s32 numWaves;
    /* 0x24 */ u8 *unk24;
    /* 0x28 */ f32 *unk28;
    /* 0x2C */ ALWaveTable **waves;
} SeqBank;

typedef SeqSong SeqSongHdr;

extern ALGlobals D_802AB2C8;

ALPlayer D_802AB010;
ALHeap D_802AB028;
s32 D_802AB038;
ALVoice *D_802AB03C;
SeqTrack *D_802AB040;
u8 **D_802AB044;
s32 *D_802AB048;
s32 D_802AB04C;
s32 D_802AB050;
u16 D_802AB054;
u16 D_802AB056;
s32 D_802AB058;
u32 D_802AB05C;
SeqBank *D_802AB060;
SeqBank *D_802AB064;
s32 D_802AB068;
s32 D_802AB06C;
s32 D_802AB070;
s32 D_802AB074;
s32 D_802AB078;
s32 D_802AB07C;
SeqMsg *D_802AB080;

extern f32 sinf(f32);
f32 func_801C2314(f32 x);

typedef struct {
    /* 0x00 */ s32 flags;
    /* 0x04 */ s32 numTracks;
    /* 0x08 */ void *sched;
    /* 0x0C */ s32 pri;
    /* 0x10 */ u8 *heap;
    /* 0x14 */ s32 heapLen;
    /* 0x18 */ SeqBank *bank;
    /* 0x1C */ u8 *bankBase;
    /* 0x20 */ u8 **sounds;
    /* 0x24 */ s32 *soundPrios;
    /* 0x28 */ s32 numMesgs;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 maxUpdates;
    /* 0x34 */ u32 outputRate;
    /* 0x38 */ u32 maxACMDSize;
    /* 0x3C */ u32 framesPerField;
    /* 0x40 */ s32 numDMABuffers;
    /* 0x44 */ s32 dmaBufferLength;
} SeqConfig;

extern s32 osTvType;
extern void func_801C2C10(void *sched, ALSynConfig *c, s32 pri, AMConfig *amc, s32 numBuffers, s32 bufferLength, s32 rate);
void func_801C066C(s32 mask, s32 vol);
void func_801C2A18(u8 *dst, u8 value, s32 n);
void func_801C1100(s32 n);
s32 func_801C1338(void *player);
void func_801C15B8(SeqTrack *t, s32 voice);
void func_801C19FC(SeqTrack *t, s32 voice);
void func_801C1A90(SeqTrack *t, s32 voice);
void func_801C1C1C(SeqTrack *t, s32 voice, f32 offset);
void func_801C1D48(SeqTrack *t);
void func_801C1DB4(SeqTrack *t);
void func_801C1FBC(SeqTrack *t);
void func_801C1FD8(SeqTrack *t);
f32 func_801C2088(SeqTrack *t);
f32 func_801C20D8(SeqTrack *t);
void func_801C2144(SeqTrack *t);
void func_801C21FC(SeqTrack *t);
void func_801C1184(void);
u8 *func_801BF800(SeqTrack *t, u8 *p);


s32 func_801C2668(s32 n);
extern s32 func_801C3FC0(s32);
u8 *func_801BF88C(SeqTrack *t, u8 *p);
s32 func_801C08E4(s32 id, s32 arg1, s32 arg2, s32 any, s32 prio);
s32 func_801C0694(SeqSongHdr *song);
s32 func_801C0808(s32 id);
s32 func_801C1080(s32 arg);
void func_801C1228(SeqMsg *msg);
s32 func_801C12A0(SeqMsg *msg);
s32 func_801C2B24(SeqTrack *t, s32 id, s32 arg1, s32 arg2, s32 prio);
void func_801C2768(SeqTrack *t);
void func_801C249C(SeqBank *bank, u8 *base);
void func_801C2A84(void *table, u32 base, s32 n);
s32 func_801C28A0(SeqSongHdr *song, s32 idx);
s32 func_801C1054(s32 id);
extern void osWritebackDCacheAll(void);
void func_801C2BB0(s32 id, u32 clear, u32 set);
void func_801C2A4C(void *src, void *dst, s32 n);

u8 *func_801BF800(SeqTrack *t, u8 *p) {
    t->unk038 = NULL;
    t->unk034 = NULL;
    t->song = NULL;
    t->unk0A2 = 0;
    t->unk044 = 0;
    t->unk008 = 0;
    return NULL;
}

u8 *func_801BF824(SeqTrack *t, u8 *p) {
    u16 v = *p++;

    if (v & 0x80) {
        v = (v & 0x7F) << 8;
        v |= *p++;
    }
    t->unk0AA = v;
    return p;
}

u8 *func_801BF85C(SeqTrack *t, u8 *p) {
    t->unk0B4 = *p++;
    if (t->unk0B4) {
        t->unk050 = t->unk02C;
    }
    return p;
}

u8 *func_801BF880(SeqTrack *t, u8 *p) {
    t->unk0B4 = 0;
    return p;
}

u8 *func_801BF88C(SeqTrack *t, u8 *p) {
    u8 v;

    v = *p++;
    if (v == 0) {
        v = 1;
    }
    t->unk0BB = v;
    t->unk064 = 0x400 / v;
    t->unk0BC = *p++;
    v = *p++;
    t->unk0C2 = v;
    t->unk0BD = *p++;
    t->unk058 = (1.0 / (f32)v) * (f32)(t->unk0BD - t->unk0BC);
    v = *p++;
    t->unk0C3 = v;
    t->unk0BE = *p++;
    t->unk05C = (1.0 / (f32)v) * (f32)(t->unk0BE - t->unk0BD);
    v = *p++;
    t->unk0C4 = v;
    t->unk060 = 1.0 / (f32)v;
    return p;
}

u8 *func_801BF9E4(SeqTrack *t, u8 *p) {
    s32 i;
    SeqTrack *tr;
    s32 scaled;
    s32 tempo;

    tempo = *p++ * 0x6000 / 120 / D_802AB04C;
    scaled = (t->unk094 * tempo) >> 7;
    if (t->unk0A2) {
        t->unk098 = tempo;
    } else {
        for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
            if (tr->song == t->song) {
                tr->unk0A4 = tempo;
                tr->unk098 = scaled;
            }
        }
    }
    return p;
}

u8 *func_801BFAB0(SeqTrack *t, u8 *p) {
    t->unk0B0 = *p++;
    t->unk0AE = 0;
    return p;
}

u8 *func_801BFAC4(SeqTrack *t, u8 *p) {
    s16 v;

    v = *p++ << 8;
    v |= *p++;
    t->unk0AE = v;
    t->unk0B0 = 0;
    return p;
}

u8 *func_801BFAF4(SeqTrack *t, u8 *p) {
    t->unk0B2 = *p++;
    t->unk0D1 = *p++;
    t->unk020 = (f32)*p++ / 50.0;
    t->unk0D8 = (2 * PI) / (f32)t->unk0D1;
    return p;
}

u8 *func_801BFB88(SeqTrack *t, u8 *p) {
    t->unk0B2 = *p++;
    t->unk0D1 = *p++;
    t->unk020 = -(f32)*p++ / 50.0;
    t->unk0D8 = (2 * PI) / (f32)t->unk0D1;
    return p;
}

u8 *func_801BFC20(SeqTrack *t, u8 *p) {
    t->unk0D1 = 0;
    t->unk068 = 0.0f;
    return p;
}

u8 *func_801BFC34(SeqTrack *t, u8 *p) {
    u8 v = *p++;

    if (v < 0x80) {
        t->unk0A8 = v;
    } else {
        t->unk0A8 = (v & 0x7F) << 8;
        t->unk0A8 += *p++;
    }
    return p;
}

u8 *func_801BFC78(SeqTrack *t, u8 *p) {
    t->unk0B3 = 1;
    return p;
}

u8 *func_801BFC88(SeqTrack *t, u8 *p) {
    t->unk0B5 = *p++;
    return p;
}

u8 *func_801BFC98(SeqTrack *t, u8 *p) {
    t->unk0B6 = 1;
    return p;
}

u8 *func_801BFCA8(SeqTrack *t, u8 *p) {
    s32 v = *p++;

    if (v & 0x80) {
        v |= ~0xFF;
    }
    t->unk030 -= t->unk08C;
    t->unk08C = (f32)v / 100.0;
    t->unk030 += t->unk08C;
    return p;
}

u8 *func_801BFD0C(SeqTrack *t, u8 *p) {
    s32 n = *p++;

    if (n & 0x80) {
        n = (n & 0x7F) << 8;
        n |= *p++;
    }
    func_801BF88C(t, t->song->unk10 + n * 7);
    return p;
}

u8 *func_801BFD6C(SeqTrack *t, u8 *p) {
    t->unk0D2 = 1;
    return p;
}

u8 *func_801BFD7C(SeqTrack *t, u8 *p) {
    t->unk0D2 = 0;
    return p;
}

u8 *func_801BFD88(SeqTrack *t, u8 *p) {
    t->unk0D3 = 1;
    return p;
}

u8 *func_801BFD98(SeqTrack *t, u8 *p) {
    t->unk0D3 = 0;
    return p;
}

u8 *func_801BFDA4(SeqTrack *t, u8 *p) {
    u8 d = t->depth;

    t->retCount[d] = *p++;
    t->retPtr[d] = p;
    t->ret038[d] = t->unk038;
    t->ret034[d] = t->unk034;
    t->ret0B8[d] = t->unk0B8;
    t->ret070[d] = t->unk070;
    t->ret09E[d] = t->unk09E;
    t->ret0A0[d] = t->unk0A0;
    t->depth++;
    return p;
}

u8 *func_801BFE90(SeqTrack *t, u8 *p) {
    s32 d = t->depth - 1;

    if (t->retCount[d] != 0xFF) {
        if (--t->retCount[d] == 0) {
            t->depth = d;
            d = -1;
        }
    }
    if (d >= 0) {
        p = t->retPtr[d];
        t->unk038 = t->ret038[d];
        t->unk034 = t->ret034[d];
        t->unk0B8 = t->ret0B8[d];
        t->unk070 = t->ret070[d];
        t->unk09E = t->ret09E[d];
        t->unk0A0 = t->ret0A0[d];
        t->unk024 = t->unk070 * t->unk06C;
    }
    return p;
}

u8 *func_801BFF40(SeqTrack *t, u8 *p) {
    t->unk0D4 = p[0];
    t->unk0CA = p[1];
    t->unk0CB = p[2];
    return p + 3;
}

u8 *func_801BFF60(SeqTrack *t, u8 *p) {
    t->unk0CA = 0;
    return p;
}

u8 *func_801BFF6C(SeqTrack *t, u8 *p) {
    t->unk0CE = 1;
    return p;
}

u8 *func_801BFF7C(SeqTrack *t, u8 *p) {
    t->unk0CE = 0;
    return p;
}

u8 *func_801BFF88(SeqTrack *t, u8 *p) {
    t->unk0CF = *p++;
    t->unk0CE = 0;
    return p;
}

u8 *func_801BFF9C(SeqTrack *t, u8 *p) {
    t->unk0B9 = *p++ / 2;
    return p;
}

u8 *func_801BFFBC(SeqTrack *t, u8 *p) {
    return p + 2;
}

u8 *func_801BFFC8(SeqTrack *t, u8 *p) {
    u8 *q;

    q = (u8 *)t->song + t->song->unk14[*p++];
    t->unk080 = q;
    return p;
}

u8 *func_801BFFF0(SeqTrack *t, u8 *p) {
    t->unk080 = NULL;
    return p;
}

u8 *func_801BFFFC(SeqTrack *t, u8 *p) {
    return p + 1;
}

u8 *func_801C0008(SeqTrack *t, u8 *p) {
    s32 off;
    s32 v;

    off = *p++ << 8;
    off += *p++;
    v = *p++ << 8;
    v += *p++;
    t->unk038 = t->unk088 + v;
    t->unk09E = 1;
    v = *p++ << 8;
    v += *p;
    t->unk034 = t->unk084 + v;
    t->unk0A0 = 1;
    return t->unk07C + off;
}

u8 *func_801C006C(SeqTrack *t, u8 *p) {
    t->unk0C6 = *p++;
    return p;
}

u8 *func_801C007C(SeqTrack *t, u8 *p) {
    t->unk0B5 = func_801C2668(*p++);
    t->unk0B5 += *p++;
    return p;
}

u8 *func_801C00CC(SeqTrack *t, u8 *p) {
    t->unk0B8 = func_801C2668(*p++);
    t->unk0B8 += *p++;
    return p;
}

u8 *func_801C011C(SeqTrack *t, u8 *p) {
    t->unk0B9 = func_801C2668(*p++);
    t->unk0B9 += *p++;
    return p;
}

u8 *func_801C016C(SeqTrack *t, u8 *p) {
    t->unk0B8 = *p++;
    return p;
}

u8 *func_801C017C(SeqTrack *t, u8 *p) {
    s32 i;
    SeqTrack *tr;
    s32 id;
    s32 n = *p++;

    if (n >= 0x80) {
        n = ((n & 0x7F) << 8) + *p++;
    }
    id = func_801C08E4(n, t->unk09A, t->unk0AC, 0, t->unk048++);
    t->unk048--;
    if (id == 0) {
        return p;
    }
    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if (id == tr->unk044) {
            tr->unk044 = t->unk044;
            tr->unk078 = t->unk078;
        }
    }
    return p;
}

u8 *func_801C025C(SeqTrack *t, u8 *p) {
    t->unk06C = (f32)*p++ / 64.0;
    t->unk024 = t->unk070 * t->unk070;
    return p;
}

u8 *func_801C02AC(SeqTrack *t, u8 *p) {
    t->unk0D0 = *p++;
    return p;
}

u8 *func_801C02BC(SeqTrack *t, u8 *p) {
    s32 n = *p++;

    if (D_802AB068 == 1) {
        func_801C3FC0(n);
    }
    return p;
}

s32 func_801C0300(SeqConfig *c) {
    ALVoiceConfig vc;
    ALSynConfig syn;
    AMConfig amc;
    s32 i;

    D_802AB070 = c->flags;
    D_802AB038 = c->numTracks;
    D_802AB044 = c->sounds;
    D_802AB048 = c->soundPrios;
    if (osTvType == 0) {
        D_802AB04C = 50;
    } else {
        D_802AB04C = 60;
    }
    D_802AB050 = 1000000 / D_802AB04C;
    func_801C2A18(c->heap, 0, c->heapLen);
    alHeapInit(&D_802AB028, c->heap, c->heapLen);
    D_802AB03C = alHeapAlloc(&D_802AB028, 1, D_802AB038 * sizeof(ALVoice));
    D_802AB040 = alHeapAlloc(&D_802AB028, 1, D_802AB038 * sizeof(SeqTrack));
    func_801C1100(c->numMesgs);
    func_801C2A18((u8 *)D_802AB03C, 0, D_802AB038 * sizeof(ALVoice));
    func_801C2A18((u8 *)D_802AB040, 0, D_802AB038 * sizeof(SeqTrack));
    if (c->bank != NULL) {
        func_801C249C(c->bank, c->bankBase);
        D_802AB064 = D_802AB060 = c->bank;
    } else {
        D_802AB064 = NULL;
    }
    syn.maxVVoices = D_802AB038;
    syn.maxPVoices = D_802AB038;
    syn.maxUpdates = c->maxUpdates;
    syn.dmaproc = NULL;
    syn.fxType = AL_FX_BIGROOM;
    syn.outputRate = 0;
    syn.heap = &D_802AB028;
    D_802AB06C = 2;
    amc.outputRate = c->outputRate;
    amc.framesPerField = c->framesPerField;
    amc.maxACMDSize = c->maxACMDSize;
    func_801C2C10(c->sched, &syn, c->pri, &amc, c->numDMABuffers, c->dmaBufferLength, D_802AB04C);
    func_801C066C(3, 0x7FFF);
    D_802AB058 = 1;
    D_802AB05C = 0x12345678;
    D_802AB010.next = NULL;
    D_802AB010.handler = (ALVoiceHandler)func_801C1338;
    D_802AB010.clientData = &D_802AB010;
    alSynAddPlayer(&D_802AB2C8.drvr, &D_802AB010);
    for (i = 0; i < D_802AB038; i++) {
        D_802AB040[i].unk0C5 = 0;
        func_801C2768(&D_802AB040[i]);
        vc.unityPitch = 0;
        vc.priority = c->pri;
        vc.fxBus = 0;
        alSynAllocVoice(&D_802AB2C8.drvr, &D_802AB03C[i], &vc);
    }
    return D_802AB028.cur - D_802AB028.base;
}

void func_801C066C(s32 mask, s32 vol) {
    if (mask & 1) {
        D_802AB054 = vol;
    }
    if (mask & 2) {
        D_802AB056 = vol;
    }
}

s32 func_801C0694(SeqSongHdr *song) {
    s32 n = song->numTracks;
    s32 id;
    s32 i;
    SeqTrack *tr;

    if ((u32)song->tracks < 0x400) {
        func_801C2A84(&song->tracks, (u32)song, 5);
        func_801C2A84(song->tracks, (u32)song, n);
        func_801C2A84(song->unk08, (u32)song, n);
        func_801C2A84(song->unk0C, (u32)song, n);
    }
    id = D_802AB058++;
    for (i = 0; i < n; i++) {
        if (song->tracks[i] == NULL) {
            continue;
        }
        tr = &D_802AB040[func_801C28A0(song, i)];
        func_801C2768(tr);
        tr->flags |= 1;
        tr->song = song;
        tr->unk038 = tr->unk088 = song->unk08[i];
        tr->unk034 = tr->unk084 = song->unk0C[i];
        tr->unk004 = tr->unk07C = song->tracks[i];
        tr->unk044 = id;
    }
    func_801C1054(id);
    return id;
}

s32 func_801C0808(s32 id) {
    SeqTrack *tr = D_802AB040;
    SeqTrack *oldest;
    s32 i = 0;
    s32 min;
    s32 prio = D_802AB048[id];

    min = prio + 1;
    while (i < D_802AB038) {
        i++;
        if (tr->unk004 == 0) {
            return func_801C2B24(tr, id, 0x80, 0x80, prio);
        }
        if (tr->unk0A2 && tr->unk048 < min) {
            min = tr->unk048;
            oldest = tr;
        }
        tr++;
    }
    if (min < prio) {
        return func_801C2B24(oldest, id, 0x80, 0x80, prio);
    }
    return 0;
}

s32 func_801C08E4(s32 id, s32 arg1, s32 arg2, s32 any, s32 prio) {
    s32 i;
    SeqTrack *oldest;
    SeqTrack *tr;
    s32 min;

    if (prio == -1) {
        prio = D_802AB048[id];
    }
    if (any) {
        tr = D_802AB040;
        i = 0;
        while (i < D_802AB038) {
            i++;
            if (id == tr->unk0A2) {
                return func_801C2B24(tr, id, arg1, arg2, prio);
            }
            tr++;
        }
    }
    min = prio + 1;
    tr = D_802AB040;
    i = 0;
    while (i < D_802AB038) {
        i++;
        if (tr->unk004 == 0) {
            return func_801C2B24(tr, id, arg1, arg2, prio);
        }
        if (tr->unk0A2 && tr->unk048 < min) {
            min = tr->unk048;
            oldest = tr;
        }
        tr++;
    }
    if (min < prio) {
        return func_801C2B24(oldest, id, arg1, arg2, prio);
    }
    return 0;
}

void func_801C0A2C(s32 mask, s32 time) {
    s32 i;
    SeqTrack *tr;
    s32 t = time ? time : 1;

    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if ((tr->unk0A2 && (mask & 1)) || (!tr->unk0A2 && (mask & 2))) {
            if (tr->unk004 && tr->unk010 == -1) {
                if (tr->flags & 1) {
                    tr->unk01C = 1;
                    tr->unk010 = 0;
                    tr->flags &= ~1;
                } else {
                    tr->unk01C = t;
                    tr->unk010 = time;
                }
            }
        }
    }
}

s32 func_801C0B00(s32 mask) {
    s32 i, n;
    SeqTrack *tr;

    i = 0; tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (tr->unk004) {
            if ((tr->unk0A2 && (mask & 1)) || (!tr->unk0A2 && (mask & 2))) {
                n++;
            }
        }
        tr++;
    }
    return n;
}

s32 func_801C0B70(s32 id, s32 time) {
    SeqTrack *tr;
    s32 i;
    s32 n;
    s32 t;

    if (!id) {
        return 0;
    }
    t = time ? time : 1;
    i = 0;
    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044 && tr->unk010 == -1) {
            if (tr->flags & 1) {
                tr->unk01C = 1;
                tr->unk010 = 0;
                tr->flags &= ~1;
            } else {
                tr->unk01C = t;
                tr->unk010 = time;
            }
            n++;
        }
        tr++;
    }
    return n;
}

s32 func_801C0C1C(s32 id) {
    s32 i = 0;
    SeqTrack *tr;
    s32 n;

    if (!id) {
        return 0;
    }
    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            n++;
        }
        tr++;
    }
    return n;
}

s32 func_801C0C70(s32 id, s32 value) {
    s32 i, n;
    SeqTrack *tr;

    if (!id) {
        return 0;
    }
    i = 0; tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            tr->unk09A = value;
            n++;
        }
        tr++;
    }
    return n;
}

s32 func_801C0CD4(s32 id, s32 value) {
    s32 i, n;
    SeqTrack *tr;

    if (!id) {
        return 0;
    }
    i = 0; tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            tr->unk0AC = value;
            tr->unk0BA = 0xFF;
            n++;
        }
        tr++;
    }
    return n;
}

s32 func_801C0D40(s32 id, f32 value) {
    SeqTrack *tr;
    s32 i = 0;
    s32 n;

    if (!id) {
        return 0;
    }
    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            tr->unk030 = tr->unk08C + value;
            n++;
        }
        tr++;
    }
    return n;
}

s32 func_801C0DAC(s32 id, s32 value) {
    SeqTrack *tr;
    s32 i = 0;
    s32 n;

    if (!id) {
        return 0;
    }
    if (value <= 0) {
        value = 1;
    } else if (value > 0x100) {
        value = 0x100;
    }
    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            tr->unk094 = value;
            tr->unk098 = (tr->unk0A4 * value) >> 7;
            n++;
        }
        tr++;
    }
    return n;
}

s32 func_801C0E3C(s32 id, s32 value) {
    SeqTrack *tr;
    s32 i = 0;
    s32 n;

    if (!id) {
        return 0;
    }
    if (value < 0) {
        value = 0;
    } else if (value > 0x7F) {
        value = 0x7F;
    }
    tr = D_802AB040;
    n = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            tr->unk0C7 = value;
            tr->unk0C8 = 0xFF;
            n++;
        }
        tr++;
    }
    return n;
}

void func_801C0EC0(SeqBank *bank, u8 *table) {
    func_801C249C(bank, table);
}

s32 func_801C0EE0(SeqBank *bank, SeqSongHdr *song) {
    s32 id;

    if (bank && (bank->flags & 0x80000000)) {
        D_802AB060 = bank;
    }
    id = func_801C0694(song);
    D_802AB060 = D_802AB064;
    return id;
}

s32 func_801C0F28(SeqBank *bank, s32 sound) {
    s32 id;

    if (bank && (bank->flags & 0x80000000)) {
        D_802AB060 = bank;
    }
    id = func_801C0808(sound);
    D_802AB060 = D_802AB064;
    return id;
}

s32 func_801C0F70(SeqBank *bank, s32 sound, s32 arg1, s32 arg2, s32 any, s32 prio) {
    s32 id;

    if (bank && (bank->flags & 0x80000000)) {
        D_802AB060 = bank;
    }
    id = func_801C08E4(sound, arg1, arg2, any, prio);
    D_802AB060 = D_802AB064;
    return id;
}

s32 func_801C0FD8(s32 id) {
    SeqTrack *tr;
    s32 i;

    if (!id) {
        return 0;
    }
    tr = D_802AB040;
    i = 0;
    while (i < D_802AB038) {
        i++;
        if (id == tr->unk044) {
            return tr->unk078;
        }
        tr++;
    }
    return 0;
}

s32 func_801C102C(s32 id) {
    SeqMsg msg;

    msg.type = 0;
    msg.arg = id;
    return func_801C12A0(&msg);
}

s32 func_801C1054(s32 id) {
    SeqMsg msg;

    msg.type = 1;
    msg.arg = id;
    return func_801C12A0(&msg);
}

s32 func_801C1080(s32 arg) {
    SeqMsg msg;

    msg.type = 2;
    msg.arg = arg;
    D_802AB06C = arg;
    return func_801C12A0(&msg);
}

s32 func_801C10B4(s32 arg) {
    s32 ok = TRUE;

    if (!arg) {
        ok = func_801C1080(D_802AB06C);
    }
    if (ok) {
        D_802AB068 = arg;
    }
    return ok;
}

void func_801C1100(s32 n) {
    if (n < 0x40) {
        n = 0x40;
    } else if (n > 0x400) {
        n = 0x400;
    }
    D_802AB080 = alHeapAlloc(&D_802AB028, 1, n * sizeof(SeqMsg));
    D_802AB07C = n;
    D_802AB074 = D_802AB078 = 0;
}

void func_801C1184(void) {
    if (D_802AB074 != D_802AB078) {
        while (D_802AB074 != D_802AB078) {
            func_801C1228(&D_802AB080[D_802AB074]);
            if (++D_802AB074 == D_802AB07C) {
                D_802AB074 = 0;
            }
        }
    }
}

void func_801C1228(SeqMsg *msg) {
    switch (msg->type) {
        case 0:
            func_801C2BB0(msg->arg, -2, 1);
            break;
        case 1:
            func_801C2BB0(msg->arg, -2, 0);
            break;
        case 2:
            func_801C3FC0(msg->arg);
            break;
    }
}

s32 func_801C12A0(SeqMsg *msg) {
    s32 next = (D_802AB078 + 1) % D_802AB07C;

    if (next == D_802AB074) {
        return FALSE;
    }
    func_801C2A4C(msg, &D_802AB080[D_802AB078], sizeof(SeqMsg));
    D_802AB078 = next;
    return TRUE;
}

s32 func_801C1338(void *player) {
    s32 i;
    SeqTrack *tr;
    f32 pitch;

    func_801C1184();
    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if (tr->unk004 == NULL || (tr->flags & 1)) {
            continue;
        }
        if (tr->unk008) {
            func_801C19FC(tr, i);
        }
        tr->unk00C += tr->unk098;
        if (tr->unk096 != 0x7FFF) {
            while (tr->unk03C < tr->unk00C && tr->unk004) {
                func_801C15B8(tr, i);
            }
            if (!tr->unk004) {
                continue;
            }
        }
        if (tr->unk038 && tr->unk014 < tr->unk00C) {
            func_801C2144(tr);
        }
        if (tr->unk034 && tr->unk018 < tr->unk00C) {
            func_801C21FC(tr);
        }
        if (tr->unk010 != -1 && --tr->unk010 == -1) {
            tr->unk004 = func_801BF800(tr, NULL);
            if (tr->unk0C5) {
                tr->unk0C5 = 0;
                alSynStopVoice(&D_802AB2C8.drvr, &D_802AB03C[i]);
            }
        }
        if (tr->unk0C5) {
            if (tr->unk0BF) {
                func_801C1DB4(tr);
            }
            if (tr->unk0D0 && tr->unk090 < tr->unk00C) {
                func_801C1FD8(tr);
            }
            pitch = tr->unk030;
            if (tr->unk0D1) {
                pitch += func_801C20D8(tr);
            }
            if (tr->unk0CA) {
                pitch += func_801C2088(tr);
            }
            if (tr->unk008 == 0) {
                func_801C1C1C(tr, i, pitch);
                func_801C1A90(tr, i);
            }
        }
        tr->unk0A6 = (tr->unk00C - tr->unk040) >> 8;
    }
    return D_802AB050;
}

void func_801C15B8(SeqTrack *t, s32 voice) {
    u8 *p = t->unk004;
    u8 cmd;
    s32 note;
    u16 sound;
    SeqBank *bank;
    u32 start;
    ALWaveTable *wave;
    u8 mix;

    if (p != NULL) {
        cmd = *p;
        while (cmd >= 0x80) {
            p = D_801F40C0[cmd & 0x7F](t, p + 1);
            if (p == NULL) {
                break;
            }
            cmd = *p;
        }
    }
    t->unk004 = p;
    if (p != NULL) {
        t->unk04C = t->unk050;
        note = *t->unk004++;
        if (t->unk0CE) {
            t->unk0B7 = *t->unk004++;
        } else {
            t->unk0B7 = t->unk0CF;
        }
        if (t->unk0A8) {
            if (!t->unk0B3) {
                t->unk096 = t->unk0A8;
            } else {
                t->unk0B3 = 0;
                cmd = *t->unk004++;
                if (cmd < 0x80) {
                    t->unk096 = cmd;
                } else {
                    t->unk096 = ((cmd & 0x7F) << 8) + *t->unk004++;
                }
            }
        } else {
            cmd = *t->unk004++;
            if (cmd < 0x80) {
                t->unk096 = cmd;
            } else {
                t->unk096 = ((cmd & 0x7F) << 8) + *t->unk004++;
            }
        }
        start = t->unk03C;
        t->unk03C += t->unk096 << 8;
        t->unk0A6 = 0;
        t->unk0CD = 0;
        t->unk040 = start;
        t->unk0CC = t->unk0CB;
        if (note != 0x60) {
            bank = (SeqBank *)t->unk078;
            if (t->unk080 != NULL) {
                t->unk0AA = t->unk080[note * 4];
                t->unk0B9 = t->unk080[note * 4 + 2] / 2;
                func_801BF88C(t, t->song->unk10 + t->unk080[note * 4 + 1] * 7);
                note = t->unk080[note * 4 + 3];
            }
            if (!t->unk0D2) {
                func_801C1D48(t);
            }
            if (t->unk0D0) {
                func_801C1FBC(t);
            }
            sound = t->unk0AA;
            if (!t->unk0D3) {
                wave = bank->waves[sound];
                t->unk008 = (s32)wave;
                if (t->unk0C5 && t->unk09C) {
                    t->unk09C = 0;
                    alSynSetVol(&D_802AB2C8.drvr, &D_802AB03C[voice], 0, D_802AB050);
                } else {
                    func_801C19FC(t, voice);
                }
            }
            /* The transpose is tested as a float in the ROM (cvt.s.w of
             * cmd & 0x80, c.eq.s against 0.0): an integer test builds six
             * words short (267 of 273), an if/else ten long, and
             * `(f32)(cmd & 0x80) ? ...` is the same bytes. The base pitch
             * is stored before the transpose is computed: the other order
             * gives the same instructions with ugen's temporaries rotated
             * from here on (241 of 273). */
            t->unk02C = bank->unk28[sound] + (f32)note;
            cmd = t->unk0B5 * (1 - t->unk0B6);
            t->unk02C += (cmd & 0x80) != 0.0f ? -(0x100 - cmd) : cmd;
            /* unk0C6 first: the other way round swaps the beq's operands. */
            if (t->unk0C6 != t->unk0C8) {
                t->unk0C8 = t->unk0C6;
                /* One register for the dry level and the sum ($a2): as one
                 * expression the level is loaded into $v0 (266 of 273). */
                mix = t->unk0C7;
                mix += ((0x80 - mix) * t->unk0C6) >> 7;
                alSynSetFXMix(&D_802AB2C8.drvr, &D_802AB03C[voice], mix);
            }
        } else if (t->unk0BF < 4) {
            /* This order only: the other 23 rotate ugen's temporaries. */
            t->unk0BF = 4;
            t->unk054 = t->unk00C;
            t->unk0C1 = 1;
            t->unk0C9 = t->unk0C0;
        }
    } else if (t->unk0C5) {
        t->unk0C5 = 0;
        alSynSetVol(&D_802AB2C8.drvr, &D_802AB03C[voice], 0, D_802AB050);
        alSynStopVoice(&D_802AB2C8.drvr, &D_802AB03C[voice]);
    }
}

void func_801C19FC(SeqTrack *t, s32 voice) {
    if (t->unk0C5) {
        alSynStopVoice(&D_802AB2C8.drvr, &D_802AB03C[voice]);
    }
    t->unk0C5 = 1;
    alSynStartVoice(&D_802AB2C8.drvr, &D_802AB03C[voice], (void *)t->unk008);
    t->unk008 = 0;
}

void func_801C1A90(SeqTrack *t, s32 voice) {
    u32 v;

    v = t->unk0B8 * t->unk0C0 * t->unk0B7 * t->unk09A;
    v >>= 13;
    if (v >= 0x8000) {
        v = 0x7FFF;
    }
    if (t->unk0A2 == 0) {
        v *= D_802AB056;
    } else {
        v *= D_802AB054;
    }
    v >>= 15;
    if (t->unk010 != -1) {
        v = (t->unk010 * v) / t->unk01C;
    }
    if (v != t->unk09C) {
        t->unk09C = v;
        alSynSetVol(&D_802AB2C8.drvr, &D_802AB03C[voice], v, D_802AB050);
    }
    if (t->unk0B9 != t->unk0BA) {
        v = ((t->unk0B9 * t->unk0AC) >> 7) & 0x7F;
        t->unk0BA = v;
        alSynSetPan(&D_802AB2C8.drvr, &D_802AB03C[voice], t->unk0BA);
    }
}

void func_801C1C1C(SeqTrack *t, s32 voice, f32 offset) {
    f32 pitch = t->unk02C;
    f32 delta;

    /* `!= 0` is what the ROM records: written `if (t->unk0B4)` the same
     * function homes t->unk0A6 in $v1 where the ROM has $a1 (71/75 against
     * 75/75, nothing else changed; `> 0` is 74/75). */
    if (t->unk0B4 != 0) {
        if (t->unk0B4 >= t->unk0A6) {
            /* Two statements: the ROM divides and multiplies into the one
             * register ($f0) and keeps t->unk04C in $f12. As one expression,
             * or with the multiply in the sum below, both land elsewhere
             * (52/75 and 56/75). */
            delta = (pitch - t->unk04C) / t->unk0B4;
            delta *= t->unk0A6;
            pitch = t->unk04C + delta;
        }
        t->unk050 = pitch;
    }
    pitch += offset + t->unk024;
    if (pitch != t->unk028) {
        t->unk028 = pitch;
        pitch = func_801C2314(pitch * (1.0 / 12));
        if (pitch > 2.0) {
            pitch = 2.0f;
            t->unk0B7 = 0;
        }
        alSynSetPitch(&D_802AB2C8.drvr, &D_802AB03C[voice], pitch);
    }
}

void func_801C1D48(SeqTrack *t) {
    if (t->unk096 != 0x7FFF) {
        if (t->unk0AE) {
            t->unk054 = t->unk040 + (t->unk0AE << 8);
        } else {
            t->unk054 = t->unk03C - (t->unk0B0 << 8);
        }
    } else {
        t->unk054 = 0x7FFFFFFF;
    }
    t->unk0C0 = t->unk0BC;
    t->unk0C1 = t->unk0BB;
    t->unk0BF = 1;
}

void func_801C1DB4(SeqTrack *t) {
    s32 v;

    if (t->unk00C >= t->unk054 && t->unk0BF < 4) {
        t->unk0BF = 4;
        t->unk0C1 = 1;
        t->unk0C9 = t->unk0C0;
    }
    if (--t->unk0C1 == 0) {
        t->unk0C1 = t->unk0BB;
        switch (t->unk0BF) {
            case 1:
                v = (((t->unk00C - t->unk040) >> 8) * t->unk064) >> 10;
                if (v < t->unk0C2) {
                    t->unk0C0 = t->unk0BC + (s32)(t->unk058 * v);
                    return;
                }
                t->unk0BF++;
                t->unk0C0 = t->unk0BD;
                return;
            case 2:
                v = ((((t->unk00C - t->unk040) >> 8) - t->unk0C2) * t->unk064) >> 10;
                if (v < t->unk0C3) {
                    t->unk0C0 = t->unk0BD + (s32)(t->unk05C * v);
                    return;
                }
                t->unk0BF++;
                t->unk0C0 = t->unk0BE;
                return;
            case 3:
                return;
            case 4:
                v = (((t->unk00C - t->unk054) >> 8) * t->unk064) >> 10;
                if (v < t->unk0C4) {
                    t->unk0C0 = t->unk0C9 - (s32)(t->unk060 * v * t->unk0C9);
                    return;
                }
                t->unk0BF++;
                t->unk0C0 = 0;
                return;
        }
    }
}

void func_801C1FBC(SeqTrack *t) {
    t->unk090 = t->unk040;
    t->unk0D5 = 0;
    t->unk0D6 = t->unk0B9 & 0x40;
}

void func_801C1FD8(SeqTrack *t) {
    u32 v;

    do {
        t->unk090 += 0x100;
        v = t->unk0D5 + t->unk0D0;
        if (v < 0x40) {
            t->unk0D5 = v;
        } else {
            t->unk0D5 = v & 0x3F;
            v >>= 6;
            if (!t->unk0D6) {
                t->unk0B9 += v;
                if (t->unk0B9 >= 0x80) {
                    t->unk0B9 = 0x7F;
                    t->unk0D6 = 1;
                }
            } else {
                t->unk0B9 -= v;
                if (t->unk0B9 >= 0x80 || t->unk0B9 == 0) {
                    t->unk0B9 = 0;
                    t->unk0D6 = 0;
                }
            }
        }
    } while (t->unk090 < t->unk00C);
}

f32 func_801C2088(SeqTrack *t) {
    if (--t->unk0CC == 0) {
        if (t->unk0CD == 0) {
            t->unk0CD = t->unk0D4;
            t->unk0CC = t->unk0CA;
        } else {
            t->unk0CD = 0;
            t->unk0CC = t->unk0CB;
        }
    }
    return t->unk0CD;
}

f32 func_801C20D8(SeqTrack *t) {
    s32 n = t->unk0A6 - t->unk0B2;
    f32 v;

    if (n > 0) {
        v = sinf(n * t->unk0D8) * t->unk020;
        t->unk068 = v;
    } else {
        t->unk068 = 0.0f;
    }
    return t->unk068;
}

void func_801C2144(SeqTrack *t) {
    u8 v;

    do {
        t->unk014 += 0x100;
        if (--t->unk09E == 0) {
            v = *t->unk038++;
            if (v >= 0x80) {
                t->unk0B8 = v & 0x7F;
                v = *t->unk038++;
                if (v >= 0x80) {
                    t->unk09E = (v & 0x7F) << 8;
                    t->unk09E += *t->unk038++ + 2;
                } else {
                    t->unk09E = v + 2;
                }
            } else {
                t->unk0B8 = v;
                t->unk09E = 1;
            }
        }
    } while (t->unk014 < t->unk00C);
}

void func_801C21FC(SeqTrack *t) {
    u8 v;

    do {
        t->unk018 += 0x100;
        if (--t->unk0A0 == 0) {
            v = *t->unk034++;
            if (v >= 0x80) {
                t->unk070 = (f32)(v & 0x7F) - 64.0;
                t->unk024 = t->unk070 * t->unk06C;
                v = *t->unk034++;
                if (v >= 0x80) {
                    t->unk0A0 = (v & 0x7F) << 8;
                    t->unk0A0 += *t->unk034++ + 2;
                } else {
                    t->unk0A0 = v + 2;
                }
            } else {
                t->unk070 = (f32)v - 64.0;
                t->unk0A0 = 1;
                t->unk024 = t->unk070 * t->unk06C;
            }
        }
    } while (t->unk018 < t->unk00C);
}

f32 func_801C2314(f32 x) {
    f32 x2;
    f32 x4;

    if (x == 0.0f) {
        return 1.0f;
    }
    if (x > 0.0f) {
        x2 = x * x;
        x4 = x2 * x2;
        return 1.0 + x * 0.693147180559945 + x2 * 0.240226506959101 + x2 * x * 0.0555041086648216 +
               x4 * 0.00961812910762848 + x4 * x * 0.00133335581464284 + x4 * x2 * 0.000154035303933816;
    }
    x = -x;
    x2 = x * x;
    x4 = x2 * x2;
    return 1.0 / (1.0 + x * 0.693147180559945 + x2 * 0.240226506959101 + x2 * x * 0.0555041086648216 +
                  x4 * 0.00961812910762848 + x4 * x * 0.00133335581464284 + x4 * x2 * 0.000154035303933816);
}

void func_801C249C(SeqBank *bank, u8 *base) {
    s32 i;
    u8 v;
    f32 f;
    /* A second pointer to the bank, read only for the loop bound: the ROM
     * keeps it apart from `bank` in its own register and stack slot ($t3 at
     * 0x20 against $a3 at the argument's home); with `bank` in the bound the
     * frame is 0x20 and the copies merge (6/115). */
    SeqBank *b = bank;
    /* The tune entry is addressed once and used three times: the ROM keeps
     * the address in one register across the store and the reload
     * (43/115 indexing bank->unk28[i] each time). */
    f32 *tune;
    u32 addr;

    if (bank->flags & 0x80000000) {
        return;
    }
    bank->flags |= 0x80000000;
    func_801C2A84(&bank->unk24, (u32)bank, 3);
    func_801C2A84(bank->waves, (u32)bank, bank->numWaves);
    for (i = 0; i < b->numWaves; i++) {
        tune = &bank->unk28[i];
        v = *(u8 *)tune;
        /* A signed byte. Converted as an int: the ROM has no unsigned
         * fix-up here (40/115 with `f = v`). */
        if (v & 0x80) {
            f = -(0x100 - v);
        } else {
            f = (s32)v;
        }
        *tune = f / 100.0;
        v = bank->unk24[i] - 0x30;
        if (v & 0x80) {
            f = -(0x100 - v);
        } else {
            f = (s32)v;
        }
        *tune += f;
        if (!bank->waves[i]->flags) {
            /* One value for the test and the sum: the ROM adds into the
             * register it tested (93/115 spelled as `->base +=`). */
            addr = (u32)bank->waves[i]->base;
            if ((addr & 0xFF000000) != 0xFF000000) {
                addr += (u32)base;
                bank->waves[i]->base = (u8 *)addr;
            }
            bank->waves[i]->flags = 1;
            if (bank->waves[i]->waveInfo.adpcmWave.loop) {
                bank->waves[i]->waveInfo.adpcmWave.loop = (ALADPCMloop *)((u32)bank->waves[i]->waveInfo.adpcmWave.loop + (u32)bank);
            }
            if (bank->waves[i]->type == AL_ADPCM_WAVE) {
                bank->waves[i]->waveInfo.adpcmWave.book = (ALADPCMBook *)((u32)bank->waves[i]->waveInfo.adpcmWave.book + (u32)bank);
            }
        }
    }
    osWritebackDCacheAll();
}

s32 func_801C2668(s32 n) {
    s32 i;
    u32 bits;
    f32 r;

    for (i = 0; i < 8; i++) {
        bits = D_802AB05C & 0x48000000;
        D_802AB05C <<= 1;
        if (bits == 0x48000000 || bits == 0x08000000) {
            D_802AB05C |= 1;
        }
    }
    r = (s32)D_802AB05C / 65536.0f;
    r /= 65536.0f;
    return n * r;
}

void func_801C2768(SeqTrack *t) {
    s32 i;
    u8 c5;
    u8 *p;
    u16 tempo;

    t->unk004 = NULL;
    c5 = t->unk0C5;
    p = (u8 *)t;
    for (i = 0; i < sizeof(SeqTrack); i++) {
        *p++ = 0;
    }
    t->unk09C = 0xFFFF;
    t->unk0C8 = 0xFF;
    t->unk0BA = 0xFF;
    t->unk028 = 99.9f;
    tempo = 0x6000 / D_802AB04C;
    t->unk0A4 = tempo;
    t->unk098 = tempo;
    t->unk096 = 1;
    t->unk0CE = 0;
    t->unk0CF = 0x7F;
    t->unk0B8 = 0x7F;
    t->unk0B9 = 0x40;
    t->unk09E = 1;
    t->unk0A0 = 1;
    t->unk010 = -1;
    t->unk09A = 0x80;
    t->unk0AC = 0x80;
    t->unk094 = 0x80;
    t->unk0BB = 1;
    t->unk0C2 = 1;
    t->unk0BD = 0x7F;
    t->unk0C3 = 0xFF;
    t->unk06C = 1.0f / 32;
    t->unk058 = 1.0f;
    t->unk05C = 1.0f / 255;
    t->unk0BE = 0x7F;
    t->unk0C4 = 15;
    t->unk060 = 1.0f / 15;
    t->unk078 = (s32)D_802AB060;
    t->unk0C5 = c5;
    t->unk0D1 = 0;
}

s32 func_801C28A0(SeqSongHdr *song, s32 idx) {
    s32 i;
    SeqTrack *tr;
    s32 min;
    s32 best;

    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if (tr->unk004 == 0) {
            return i;
        }
    }
    min = 0x7FFFFFFF;
    best = -1;
    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if (tr->unk0A2 && tr->unk048 <= min) {
            min = tr->unk048;
            best = i;
        }
    }
    if (best != -1) {
        return best;
    }
    for (i = 0, tr = D_802AB040; i < D_802AB038; i++) {
        if (!tr->unk0A2 && tr->song != song) {
            return i;
        }
    }
    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if (tr->song == song && tr->unk07C == song->tracks[idx]) {
            return i;
        }
    }
    return idx % D_802AB038;
}

void func_801C2A18(u8 *dst, u8 value, s32 n) {
    u8 *p = dst;

    while (n--) {
        *p++ = value;
    }
}

void func_801C2A4C(void *src, void *dst, s32 n) {
    u8 *d = dst;
    u8 *s = src;

    while (n--) {
        *d++ = *s++;
    }
}

void func_801C2A84(void *table, u32 base, s32 n) {
    s32 i;
    /* The tables are of different pointer types (tracks, waves, the bank's
     * own pointers), hence the void * parameter; indexing it through this
     * local is also what keeps `base` in $a1 (indexing a u32 * parameter
     * directly moves it out: 0/40, 41 words). */
    u32 *t = table;

    for (i = 0; i < n; i++) {
        if (t[i]) {
            t[i] += base;
        }
    }
}

s32 func_801C2B24(SeqTrack *t, s32 id, s32 arg1, s32 arg2, s32 prio) {
    func_801C2768(t);
    t->unk0A2 = id;
    t->unk09A = arg1;
    t->unk0AC = arg2;
    t->unk044 = D_802AB058++;
    t->unk048 = prio;
    t->unk004 = t->unk07C = D_802AB044[id];
    return t->unk044;
}

void func_801C2BB0(s32 id, u32 clear, u32 set) {
    s32 i;
    SeqTrack *tr;

    for (i = 0, tr = D_802AB040; i < D_802AB038; i++, tr++) {
        if (id == tr->unk044) {
            tr->flags &= clear;
            tr->flags |= set;
        }
    }
}

SeqHandler D_801F40C0[] = {
    func_801BF800, func_801BF824, func_801BF85C,
    func_801BF880, func_801BF88C, func_801BF9E4,
    func_801BFAC4, func_801BFAB0, func_801BFAF4,
    func_801BFB88, func_801BFC20, func_801BFC34,
    func_801BFC78, func_801BFC88, func_801BFC98,
    func_801BFCA8, func_801BFD0C, func_801BFD6C,
    func_801BFD7C, func_801BFD88, func_801BFD98,
    func_801BFDA4, func_801BFE90, func_801BFF40,
    func_801BFF60, func_801BFF6C, func_801BFF7C,
    func_801BFF88, func_801BFF9C, func_801BFFBC,
    func_801BFFC8, func_801BFFF0, func_801BFFFC,
    func_801C0008, func_801C006C, func_801C007C,
    func_801C00CC, func_801C011C, func_801C016C,
    func_801C017C, func_801C025C, func_801C02AC,
    func_801C02BC,
};
