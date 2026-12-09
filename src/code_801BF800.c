#include "common.h"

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
 * stream pointer; their addresses are the table at 0x801F40C0 (in the
 * .data blob), which func_801C15B8 indexes and calls through `jalr`. The
 * stream is read a byte at a time with MIDI-style variable-length numbers
 * (the `andi 0x80` continuation test in func_801BF824). func_801C0300 is its
 * initialiser (alHeapInit, alHeapDBAlloc, alSynAllocVoice, alSynAddPlayer,
 * and the audio-manager constructor func_801C2C10 in the next object);
 * func_801C1338/func_801C15B8 drive the alSynSet* setters per voice. Its
 * pooled constants are .rodata 0x8010C170..0x8010C1F0 (2*pi twice, ln 2 and
 * an exp2 polynomial), its handler table and state are .data 0x801F3E00..,
 * its .bss is 0x802AB010.. -- none of which this file owns yet.
 *
 * Built by IDO 7.1 -O2 -mips2 (Makefile, IDO_TUS; notes/IDO_AUDIO.md).
 */

typedef struct SeqTrack {
    /* 0x000 */ u32 flags;
    /* 0x004 */ s32 unk004;
    /* 0x008 */ s32 unk008;
    /* 0x00C */ u8 pad00C[0x10 - 0xC];
    /* 0x010 */ s32 unk010;
    /* 0x014 */ u8 pad014[0x1C - 0x14];
    /* 0x01C */ s32 unk01C;
    /* 0x020 */ f32 unk020;
    /* 0x024 */ f32 unk024;
    /* 0x028 */ u8 pad028[0x2C - 0x28];
    /* 0x02C */ f32 unk02C;
    /* 0x030 */ f32 unk030;
    /* 0x034 */ u8 *unk034;
    /* 0x038 */ u8 *unk038;
    /* 0x03C */ u8 pad03C[0x44 - 0x3C];
    /* 0x044 */ s32 unk044;
    /* 0x048 */ s32 unk048;
    /* 0x04C */ u8 pad04C[0x50 - 0x4C];
    /* 0x050 */ f32 unk050;
    /* 0x054 */ u8 pad054[0x58 - 0x54];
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
    /* 0x090 */ u8 pad090[0x94 - 0x90];
    /* 0x094 */ s16 unk094;
    /* 0x096 */ u8 pad096[0x98 - 0x96];
    /* 0x098 */ s16 unk098;
    /* 0x09A */ s16 unk09A;
    /* 0x09C */ u8 pad09C[0x9E - 0x9C];
    /* 0x09E */ u16 unk09E;
    /* 0x0A0 */ u16 unk0A0;
    /* 0x0A2 */ u16 unk0A2;
    /* 0x0A4 */ s16 unk0A4;
    /* 0x0A6 */ u8 pad0A6[0xA8 - 0xA6];
    /* 0x0A8 */ u16 unk0A8;
    /* 0x0AA */ u16 unk0AA;
    /* 0x0AC */ s16 unk0AC;
    /* 0x0AE */ s16 unk0AE;
    /* 0x0B0 */ s16 unk0B0;
    /* 0x0B2 */ u8 unk0B2;
    /* 0x0B3 */ u8 unk0B3;
    /* 0x0B4 */ u8 unk0B4;
    /* 0x0B5 */ u8 unk0B5;
    /* 0x0B6 */ u8 unk0B6;
    /* 0x0B7 */ u8 pad0B7;
    /* 0x0B8 */ u8 unk0B8;
    /* 0x0B9 */ u8 unk0B9;
    /* 0x0BA */ u8 pad0BA;
    /* 0x0BB */ u8 unk0BB;
    /* 0x0BC */ u8 unk0BC;
    /* 0x0BD */ u8 unk0BD;
    /* 0x0BE */ u8 unk0BE;
    /* 0x0BF */ u8 pad0BF[0xC2 - 0xBF];
    /* 0x0C2 */ u8 unk0C2;
    /* 0x0C3 */ u8 unk0C3;
    /* 0x0C4 */ u8 unk0C4;
    /* 0x0C5 */ u8 unk0C5;
    /* 0x0C6 */ u8 unk0C6;
    /* 0x0C7 */ u8 pad0C7[0xCA - 0xC7];
    /* 0x0CA */ u8 unk0CA;
    /* 0x0CB */ u8 unk0CB;
    /* 0x0CC */ u8 pad0CC[0xCE - 0xCC];
    /* 0x0CE */ u8 unk0CE;
    /* 0x0CF */ u8 unk0CF;
    /* 0x0D0 */ u8 unk0D0;
    /* 0x0D1 */ u8 unk0D1;
    /* 0x0D2 */ u8 unk0D2;
    /* 0x0D3 */ u8 unk0D3;
    /* 0x0D4 */ u8 unk0D4;
    /* 0x0D5 */ u8 pad0D5[0xD7 - 0xD5];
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

typedef struct SeqSong {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ u8 *unk10;
    /* 0x14 */ s32 *unk14;
} SeqSong;

extern s32 D_802AB038;
extern SeqTrack *D_802AB040;
extern s32 D_802AB04C;
extern s32 D_802AB068;

extern u8 func_801C2668(u8);
extern s32 func_801C3FC0(s32);
u8 *func_801BF88C(SeqTrack *t, u8 *p);
s32 func_801C08E4(s32, s32, s32, s32, s32);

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFAF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFB88.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C017C.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0300.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C066C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0694.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0808.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C08E4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0A2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0B00.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0B70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0C1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0C70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0CD4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0D40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0DAC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0E3C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0EC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0EE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0F28.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0F70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0FD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C102C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1080.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C10B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1100.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1184.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1228.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C12A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1338.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C15B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C19FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1A90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1C1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1D48.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1DB4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1FBC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1FD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2088.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C20D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2144.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C21FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2314.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C249C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2668.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2768.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C28A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2A18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2A4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2A84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2B24.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2BB0.s")
