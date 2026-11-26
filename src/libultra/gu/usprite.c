/* gu/usprite.c -- guSprite2DInit, vram 0x801C6270-0x801C62B0. One leaf
 * function, 16 instructions, which is the whole object.
 *
 * It copies nine arguments into the record its first argument points at and
 * does nothing else: two words at +0x00/+0x04, three halfwords at +0x08/+0x0A
 * /+0x0C, two bytes at +0x0E/+0x0F and two halfwords at +0x10/+0x12. Six of
 * the nine arrive on the caller's frame, at 0x10..0x24($sp).
 *
 * WHAT IDENTIFIES IT. Not the body alone -- any ten-argument initialiser of a
 * 0x14-byte record would look like this -- but what its callers do next. Both
 * call sites in the image (0x8014B50C and 0x8014B650, in the game's HUD
 * object) follow the call by emitting the display-list word 0x09000018 with
 * the address of the record just filled, and then commands 0xBE and 0xBD.
 * Command 9 with a length of 0x18 is gSPSprite2DBase, whose length field is
 * sizeof(uSprite); 0xBE and 0xBD are the Sprite2D microcode's scale/flip and
 * draw commands. So the record is a uSprite, 0x14 bytes of members padded to
 * 0x18, and the function that fills one member by member is guSprite2DInit.
 *
 * THE FILE NAME is the reference decompilations' and not the ROM's: this
 * object emits no rodata, so nothing in the image spells it. Both references
 * keep guSprite2DInit alone in gu/usprite.c.
 *
 * What the ROM decides about the spelling, and what it does not:
 *
 *  * The nine stores are in ascending offset, which is the references'
 *    statement order.
 *  * It does NOT decide the signedness of the narrow members. The halfword
 *    and byte arguments are fetched with lhu and lbu, but those are plain
 *    HImode/QImode moves feeding an sh or sb and cc1 emits the same loads for
 *    signed and unsigned types alike (measured: s16/s8 and short/char give
 *    the same 16 words). The types below are therefore the references'.
 *
 * The ROM disagrees with the references nowhere.
 *
 * uSprite is declared here and not in a header because this object is its
 * only user among the library sources in the tree; in the SDK it lives in
 * gbi.h, next to the gSPSprite2DBase macro that takes its size. The game's
 * caller keeps its own 0x18-byte view of the same record (Prim in
 * src/code_8014A5C0.c).
 *
 * Boundaries. Below: the 12-byte pad at 0x801C6264 that ends gu/translate.c,
 * a proof. Above: FLUSH against os/getcount.s at 0x801C62B0 -- the word at
 * 0x801C62AC is this function's own "jr $ra" delay slot, not a pad -- which
 * is nonetheless certain, because osGetCount is a hand-written assembly
 * object and cannot share an object with compiled C.
 *
 * No .rodata, .data or .bss.
 */
#include "common.h"

typedef struct {
    /* 0x00 */ void *SourceImagePointer;
    /* 0x04 */ void *TlutPointer;
    /* 0x08 */ short Stride;
    /* 0x0A */ short SubImageWidth;
    /* 0x0C */ short SubImageHeight;
    /* 0x0E */ char SourceImageType;
    /* 0x0F */ char SourceImageBitSize;
    /* 0x10 */ short SourceImageOffsetS;
    /* 0x12 */ short SourceImageOffsetT;
    /* 0x14 */ char dummy[4];
} uSprite_t; /* 0x18 */

typedef union {
    uSprite_t s;
    long long int force_structure_allignment[3];
} uSprite; /* 0x18 */

void guSprite2DInit(uSprite *SpritePointer, void *SourceImagePointer, void *TlutPointer, short Stride,
                    short SubImageWidth, short SubImageHeight, char SourceImageType,
                    char SourceImageBitSize, short SourceImageOffsetS, short SourceImageOffsetT) {
    SpritePointer->s.SourceImagePointer = SourceImagePointer;
    SpritePointer->s.TlutPointer = TlutPointer;
    SpritePointer->s.Stride = Stride;
    SpritePointer->s.SubImageWidth = SubImageWidth;
    SpritePointer->s.SubImageHeight = SubImageHeight;
    SpritePointer->s.SourceImageType = SourceImageType;
    SpritePointer->s.SourceImageBitSize = SourceImageBitSize;
    SpritePointer->s.SourceImageOffsetS = SourceImageOffsetS;
    SpritePointer->s.SourceImageOffsetT = SourceImageOffsetT;
}
