/* io/aisetfreq.c -- osAiSetFrequency, vram 0x801CE300-0x801CE428. One
 * function, which is the whole object.
 *
 * Identified from the three registers it writes -- AI_CONTROL_REG,
 * AI_DACRATE_REG and AI_BITRATE_REG -- and from the arithmetic between them:
 * the video clock is divided by the requested rate, the quotient rounded with
 * a 0.5 and rejected below 132, and the bit rate derived from it by dividing
 * by 66 and capped at the 16 the hardware allows. Each of those three numbers
 * is an immediate in the ROM: the 0x84 of the two "sltiu $v0, $a2, 0x84", the
 * 0x3E0F83E1 multiply-high-then-shift-4 that is division by 66, and the
 * "addiu $a3, $zero, 0x10" in the annulled delay slot at 0x801CE3B4.
 *
 * The dividend is the .data word at 0x801F43D8, whose value 0x02E6D354 =
 * 48681812 is the NTSC pixel clock, so the word is osViClock; it is read twice,
 * once as a float for the division and once as an int for the return value.
 *
 * .rodata: the eight bytes at 0x8010C670, which are 0x41F0000000000000 = 2^32
 * as a double. They are not a program constant at all -- they are what cc1's
 * unsigned-int-to-float conversion asks the assembler for, as "li.d", to bias
 * a u32 whose top bit is set. The ROM's "bgezl $a0, .L801CE330" ahead of the
 * add.d is the other half of that conversion, and it is what proves `frequency`
 * is unsigned while osViClock (reached by cvt.s.w, no bias) is signed. The
 * eight zero bytes from 0x8010C678 to 0x8010C680 are the original linker
 * aligning the next object's run up to 16 and are carved as their own rodata
 * subsegment.
 *
 * (The region map recorded this run as "a lone 30.0f". That was a misreading of
 * 0x41F00000 as a single -- it is the HIGH word of the double above. The same
 * correction applies to the run at 0x8010C690, which io/viswapcontext.c owns
 * for exactly the same reason: it too converts a u32 to a float.)
 *
 * Boundaries: below, osAiGetLength ends flush on the 16-byte boundary at
 * 0x801CE300 (a flush bet, argued from the rodata above); the 8-byte pad at
 * 0x801CE428 proves the upper seam.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>

extern s32 osViClock;

s32 osAiSetFrequency(u32 frequency) {
    register u32 dacRate;
    register u8 bitRate;
    register f32 f;

    f = osViClock / (f32)frequency + 0.5f;
    dacRate = f;

    /* Below 132 the division by 66 leaves a bit rate of 1, which programs
     * AI_BITRATE_REG with 0 and produces no output at all. */
    if (dacRate < AI_MIN_DAC_RATE) {
        return -1;
    }

    bitRate = dacRate / 66;
    if (bitRate > AI_MAX_BIT_RATE) {
        bitRate = AI_MAX_BIT_RATE;
    }

    IO_WRITE(AI_DACRATE_REG, dacRate - 1);
    IO_WRITE(AI_BITRATE_REG, bitRate - 1);
    IO_WRITE(AI_CONTROL_REG, AI_CONTROL_DMA_ON);

    /* The frequency actually programmed, which is not in general the one
     * asked for. The signed divide in the ROM is what forces the cast. */
    return osViClock / (s32)dacRate;
}
