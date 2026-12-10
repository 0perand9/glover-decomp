#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "assets.h"
#include "camera.h"
#include "draw.h"
#include "game.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nmetype.h"
#include "objbank.h"
#include "platform.h"
#include "records.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* Object 0x801779C0-0x80179810, rodata run 30 (pair 0x80108570), 17
 * functions.  -O2, measured: no `addu $fp,$sp,$zero` in the object.
 *
 * Lower seam: FILL, the single NON-ZERO word 0x00000300 at 0x801779BC.
 * playerToIdle's jr $ra is at 0x801779B4 and its delay slot is the zero word
 * at 0x801779B8, so the slot is already spent; cc1's nop is always
 * 0x00000000, so a non-zero word above a spent delay slot is linker fill.
 * Upper seam: FILL, "24360000 00000000" at 0x80179808 -- a boundary
 * find_boundaries.py cannot see, because 0x24360000 decodes as
 * `addiu $s6,$at,0` and its is_code() therefore discards the fill.
 * notes/MAIN1D_CARVE.md has both derivations.
 */

/* The head of this object's .rodata run (rcsid run 30, ROM 0x9570..0x9780): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_80108570. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Circular doubly-linked registry with an embedded sentinel -- the idiom
 * notes/MAIN1F_CARVE.md documents, of which this is another instance.  The
 * node layout is NOT guessed: the already-matching src/game/worldobj.c
 * declares this very sentinel as `extern AmbSnd gAmbSnds;` with prev at
 * +0x00, next at +0x04 and sizeof 0x4C, and notes there that it is "a fourth
 * sentinel of the same node type, this one not adjacent to a count that any
 * function here touches".  This object is the one that touches the count, and
 * the count sits at 0x8029040C = 0x802903C0 + 0x4C, i.e. exactly one node
 * past the sentinel. */

/* A registered sound: a slot, the place it plays from (pos, kept at
 * offset `offset` from plat when it is attached to a platform) and its repeat
 * timing -- timer counts down to the next start, reloaded from period or from
 * delay plus a random part of delayRand. */

/* The count MUST be a member of the same object as the sentinel, and here the
 * ROM proves it rather than merely permitting it.  ambSndUnlink references
 * the count twice in one basic block and the ROM forms its address as
 * `lui`/`addiu` into $v1 and then uses `0($v1)` twice -- the `la` + offset
 * shape that cc1 emits for a struct member referenced two or more times in an
 * extended basic block.  A bare `extern s32 D_8029040C;` is excluded: it
 * gives `lw $2,SYM` / `addiu` / `sw $2,SYM`, which is the same FIVE words but
 * a different five instructions (two lui/%lo macro pairs instead of one
 * address computation).  The measured cc1 rule is tabulated in
 * notes/TU_MAP.md under screen.c. */

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802903C0,
 * 0x8029042C), in the order include/sound.h declares them (address
 * order; COMM_IN_ORDER keeps it). The pointer bank gMusicBank is four bytes
 * and the ladder puts a four-byte variable on 4, so the word at 0x80290414
 * is something nothing references: four unknown bytes, the type not known.
 * The word at 0x8029041C is the ladder's padding ahead of the 8-byte Song.
 * notes/DATA_HIGH_EXTENTS.md has the extent. */
AmbSndList gAmbSnds;
u8 *gSfxBank;
u8 D_80290414[4];
PtrBank gMusicBank;
Song gMusic;
s32 gMusicSong;

/* One entry of a cue table: a sound to start when the music clock reaches
 * (start, startSub) and to stop when it reaches (end, endSub).  A negative
 * start ends the table. */
typedef struct Cue {
    /* 0x00 */ s16 start;
    /* 0x02 */ s16 startSub;
    /* 0x04 */ s16 end;
    /* 0x06 */ s16 endSub;
    /* 0x08 */ s16 sound;
    /* 0x0A */ u8  vol;
    /* 0x0B */ u8  pitch;
    /* 0x0C */ s32 handle;
} Cue; /* 0x10 */

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EF480,
 * 0x801EFC74), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the two bytes at
 * 0x801EF48E are cc1's `.align 2` ahead of the pointer.
 *
 * The distance at which a positioned sound has faded to nothing, and the
 * flag that starts them with an effect mix of 0x1E (sndSetFxMix;
 * src/game/game.c sets it from the level); both in include/sound.h. */
s32 gSfxRange = 800;
s32 gSfxReverb = 0;
/* How many slots hold a sound handle; how many cues of the running table
 * have started; the table running. */
static s32 gSfxSlotsPlaying = 0;
static u16 gCueCount = 0;
static Cue *gCueTable = NULL;
/* The two cue tables, each closed by an entry whose start is -1 (the test
 * cueUpdate stops on). The handles are zero until a cue plays.
 * src/game/game.c starts them (cueTableSet) and declares them u8[]. */
Cue D_801EF494[64] = {
    { 1, 0, 190, 0, 296, 40, 0, 0 },
    { 3, 0, -1, 0, 224, 90, 0, 0 },
    { 13, 0, -1, 0, 225, 80, 0, 0 },
    { 27, 0, -1, 0, 227, 90, 0, 0 },
    { 73, 0, -1, 0, 226, 70, 0, 0 },
    { 100, 0, -1, 0, 224, 60, 0, 0 },
    { 131, 0, -1, 0, 228, 90, 0, 0 },
    { 139, 0, -1, 0, 225, 80, 0, 0 },
    { 160, 0, -1, 0, 227, 90, 0, 0 },
    { 173, 0, -1, 0, 228, 60, 0, 0 },
    { 182, 0, -1, 0, 224, 90, 0, 0 },
    { 232, 0, -1, 0, 257, 70, 80, 0 },
    { 237, 0, -1, 0, 137, 70, 0, 0 },
    { 296, 0, -1, 0, 310, 90, 160, 0 },
    { 300, 0, -1, 0, 310, 90, 155, 0 },
    { 311, 0, -1, 0, 168, 127, 0, 0 },
    { 317, 0, -1, 0, 201, 127, 0, 0 },
    { 317, 0, -1, 0, 309, 127, 0, 0 },
    { 318, 0, 448, 0, 287, 90, 0, 0 },
    { 338, 0, 445, 0, 294, 96, 0, 0 },
    { 445, 0, -1, 0, 295, 127, 0, 0 },
    { 472, 0, -1, 0, 186, 127, 0, 0 },
    { 472, 0, -1, 0, 88, 127, 0, 0 },
    { 491, 0, -1, 0, 219, 127, 200, 0 },
    { 493, 0, -1, 0, 292, 100, 0, 0 },
    { 506, 0, -1, 0, 293, 100, 0, 0 },
    { 563, 0, -1, 0, 309, 100, 0, 0 },
    { 563, 0, -1, 0, 201, 127, 0, 0 },
    { 564, 0, 576, 0, 287, 90, 0, 0 },
    { 582, 0, 631, 0, 160, 100, 0, 0 },
    { 632, 0, -1, 0, 299, 100, 0, 0 },
    { 639, 0, -1, 0, 300, 100, 0, 0 },
    { 669, 0, -1, 0, 301, 100, 0, 0 },
    { 706, 0, -1, 0, 182, 80, 152, 0 },
    { 711, 0, -1, 0, 182, 80, 150, 0 },
    { 772, 0, -1, 0, 288, 100, 0, 0 },
    { 808, 0, -1, 0, 325, 100, 0, 0 },
    { 821, 0, -1, 0, 152, 120, 0, 0 },
    { 831, 0, -1, 0, 176, 100, 0, 0 },
    { 841, 0, -1, 0, 176, 100, 0, 0 },
    { 851, 0, -1, 0, 176, 100, 0, 0 },
    { 872, 0, -1, 0, 297, 100, 0, 0 },
    { 898, 0, -1, 0, 298, 100, 0, 0 },
    { 908, 0, -1, 0, 298, 80, 0, 0 },
    { 914, 0, -1, 0, 298, 50, 0, 0 },
    { 918, 0, -1, 0, 88, 70, 0, 0 },
    { 935, 0, -1, 0, 298, 50, 0, 0 },
    { 939, 0, -1, 0, 298, 50, 0, 0 },
    { 954, 0, -1, 0, 298, 80, 0, 0 },
    { 959, 0, -1, 0, 298, 60, 0, 0 },
    { 965, 0, -1, 0, 298, 30, 0, 0 },
    { 972, 0, -1, 0, 298, 80, 0, 0 },
    { 984, 0, -1, 0, 298, 30, 0, 0 },
    { 1005, 0, -1, 0, 168, 100, 80, 0 },
    { 1035, 0, -1, 0, 171, 100, 0, 0 },
    { 1037, 0, -1, 0, 261, 100, 0, 0 },
    { 1051, 0, -1, 0, 298, 100, 0, 0 },
    { 1063, 0, -1, 0, 298, 80, 0, 0 },
    { 1071, 0, -1, 0, 298, 50, 0, 0 },
    { 1079, 0, -1, 0, 298, 20, 0, 0 },
    { 1083, 0, -1, 0, 298, 20, 0, 0 },
    { 1087, 0, 1210, 0, 287, 90, 0, 0 },
    { 1151, 0, -1, 0, 28, 120, 20, 0 },
    { -1, 0, -1, -1, 0, 40, 0, 0 },
};
Cue D_801EF894[62] = {
    { 0, 2, 3, 0, 319, 66, 0, 0 },
    { 0, 9, -1, -1, 320, 42, 0, 0 },
    { 0, 12, -1, -1, 320, 48, 0, 0 },
    { 0, 15, -1, -1, 320, 56, 0, 0 },
    { 0, 19, -1, -1, 320, 63, 0, 0 },
    { 0, 22, -1, -1, 320, 69, 0, 0 },
    { 1, 0, -1, -1, 320, 75, 0, 0 },
    { 1, 3, -1, -1, 320, 82, 0, 0 },
    { 1, 6, -1, -1, 320, 89, 0, 0 },
    { 1, 10, -1, -1, 320, 97, 0, 0 },
    { 3, 3, -1, -1, 321, 101, 0, 0 },
    { 3, 8, -1, -1, 321, 127, 0, 0 },
    { 3, 15, -1, -1, 321, 91, 0, 0 },
    { 3, 20, -1, -1, 321, 60, 0, 0 },
    { 4, 5, -1, -1, 322, 52, 0, 0 },
    { 4, 12, -1, -1, 322, 53, 0, 0 },
    { 4, 21, -1, -1, 323, 68, 0, 0 },
    { 4, 22, -1, -1, 322, 57, 0, 0 },
    { 5, 5, -1, -1, 323, 63, 0, 0 },
    { 5, 6, -1, -1, 322, 56, 0, 0 },
    { 5, 13, -1, -1, 324, 83, 0, 0 },
    { 5, 16, -1, -1, 322, 57, 0, 0 },
    { 5, 19, -1, -1, 324, 63, 0, 0 },
    { 6, 0, -1, -1, 322, 59, 0, 0 },
    { 6, 8, -1, -1, 323, 91, 0, 0 },
    { 6, 11, -1, -1, 322, 60, 0, 0 },
    { 6, 17, -1, -1, 324, 73, 0, 0 },
    { 6, 19, -1, -1, 322, 61, 0, 0 },
    { 7, 1, -1, -1, 323, 83, 0, 0 },
    { 7, 3, -1, -1, 322, 61, 0, 0 },
    { 7, 17, -1, -1, 323, 68, 0, 0 },
    { 8, 4, -1, -1, 324, 80, 0, 0 },
    { 8, 22, -1, -1, 324, 75, 0, 0 },
    { 9, 14, -1, -1, 325, 96, 0, 0 },
    { 11, 14, -1, -1, 326, 81, 0, 0 },
    { 11, 15, 13, 2, 327, 157, 0, 0 },
    { 13, 3, -1, -1, 328, 110, 0, 0 },
    { 14, 11, -1, -1, 329, 99, 0, 0 },
    { 14, 22, -1, -1, 330, 96, 0, 0 },
    { 20, 22, -1, -1, 331, 70, 0, 0 },
    { 21, 5, -1, -1, 331, 88, 0, 0 },
    { 21, 18, -1, -1, 331, 121, 0, 0 },
    { 21, 22, -1, -1, 331, 117, 0, 0 },
    { 22, 1, -1, -1, 331, 112, 0, 0 },
    { 22, 13, -1, -1, 332, 127, 0, 0 },
    { 22, 5, -1, -1, 331, 103, 0, 0 },
    { 22, 9, -1, -1, 331, 96, 0, 0 },
    { 23, 13, -1, -1, 331, 88, 0, 0 },
    { 23, 17, -1, -1, 331, 82, 0, 0 },
    { 23, 21, -1, -1, 331, 75, 0, 0 },
    { 24, 0, -1, -1, 331, 69, 0, 0 },
    { 24, 8, -1, -1, 333, 120, 0, 0 },
    { 23, 22, 24, 18, 327, 120, 0, 0 },
    { 24, 18, -1, -1, 328, 61, 0, 0 },
    { 25, 5, -1, -1, 334, 96, 0, 0 },
    { 26, 5, -1, -1, 335, 96, 0, 0 },
    { 28, 7, -1, -1, 336, 91, 0, 0 },
    { 29, 14, -1, -1, 337, 78, 0, 0 },
    { 30, 4, -1, -1, 337, 78, 0, 0 },
    { 30, 20, -1, -1, 337, 78, 0, 0 },
    { 34, 1, -1, -1, 270, 100, 0, 0 },
    { -1, 0, -1, -1, 0, 40, 0, 0 },
};



s32  sndStartSound(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void sndStop(s32 arg0, s32 arg1);
void sndSetPitch(s32 arg0, f32 arg1);
void sndSetTempo(s32 arg0, s32 arg1);

/* __inline, and ambSndUpdate is what shows it.  That function unlinks a
 * node with these same three statements, and there the count is decremented
 * through two symbolic `lui`/`%lo` macros, not through the register this
 * body uses out of line.  Written out in place the three statements give the
 * register form in ambSndUpdate as well (328/337); a call to this function,
 * inlined, gives the ROM's (337/337). */
__inline void ambSndUnlink(AmbSnd *n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
    gAmbSnds.count--;
}

/* The chained sentinel assignment, and the ROM fixes its direction.  Writing
 * `prev = next = &sentinel` evaluates `next` first, so the store to +0x04
 * precedes the store to +0x00 -- which is the ROM's order.  Spelling it the
 * other way round (`next = prev = ...`) reverses the two stores.
 *
 * The empty jr $ra delay slot is not a puzzle here and needs no device: the
 * last instruction is the second half of the `sw $zero, D_8029040C` macro,
 * whose cc1 length is 2, and MIPS's define_delay requires length == 1.  A
 * two-word absolute store can never be pulled into a delay slot. */
void ambSndInit(void) {
    gAmbSnds.sentinel.prev = gAmbSnds.sentinel.next = &gAmbSnds.sentinel;
    gAmbSnds.count = 0;
}

/* The streamed music.  gSfxBank is the base of the audio heap's song
 * area and gMusicSong the number of the song loaded there; both are bare
 * scalars (gMusicSong is read and written in one block here as two separate
 * `lui`/`%lo` macros).
 *
 * gMusic is NOT two scalars.  The ROM forms `la $s0, 0x80290424` and
 * reads 0($s0) three times across two calls, and does the same for
 * 0x80290420 around DMAMemory -- the address-in-a-register shape cc1
 * gives only to a member of an aggregate.  Measured: with `extern u8
 * *gMusic; extern s32 D_80290424;` every one of those sites is a
 * symbolic `lw $a0, SYM`, $s0 is never used and the function is 408/456.
 * The two words also share one 8-byte slot of .bss between objects that
 * each occupy a slot of their own (0x80290410, 0x80290418, 0x80290428), so
 * the object is this pair and nothing wider is claimed for it.
 * src/game/sched.c declares 0x80290424 as `extern void *D_80290424;`;
 * its one reference cannot tell the two forms apart. */


/* The songs in the ROM, as the cart-domain addresses of their first bytes;
 * each ends where the next begins.  D_B04DA9A0..D_B04E3EE0 is the sample
 * bank, whose length is the offset of the song area in the heap. */
extern u8 D_B06F8720[], D_B06FB420[];
extern u8 D_B06FE820[], D_B0701460[], D_B0706220[], D_B070C5E0[];
extern u8 D_B07126C0[], D_B07187E0[], D_B071D800[], D_B07245A0[];
extern u8 D_B07282E0[], D_B072DDC0[], D_B07318E0[], D_B07356A0[];
extern u8 D_B07371E0[], D_B073B320[], D_B073E7A0[], D_B07437C0[];
extern u8 D_B0747080[], D_B074C440[], D_B074F5C0[], D_B0752EC0[];
extern u8 D_B0756920[], D_B0758340[], D_B0758CE0[], D_B075C440[];
extern u8 D_B07630A0[], D_B0763DA0[], D_B0765980[], D_B07669C0[];
extern u8 D_B07683A0[], D_B0768D40[], D_B076A8A0[], D_B076D5A0[];
extern u8 D_B076D820[], D_B076DB00[], D_B076DF20[], D_B076E440[];
extern u8 D_B076E700[], D_B076EA80[], D_B076EDC0[], D_B076F0E0[];
extern u8 D_B076F340[], D_B076F540[], D_B076F7C0[], D_B076FB00[];
extern u8 D_B076FD80[], D_B076FF00[], D_B0770200[], D_B0770540[];
extern u8 D_B0770900[], D_B0770CA0[], D_B0771020[], D_B0771340[];
extern u8 D_B07717E0[], D_B0771A60[], D_B0771D60[], D_B0772040[];
extern u8 D_B0775580[], D_B0777420[];

s32  sprintf(void *buf, void *fmt, ...);
s32  sndIsPlaying(s32 arg0);
void sndSetVolume(s32 arg0, s32 arg1);
void sndSetFxMix(s32 arg0, s32 arg1);
s32  sndPlaySongBank(void *arg0, void *arg1);

/* Changes the music to song arg0 (1..60; 0 just stops it): fades and stops
 * the current one, waits for the player to let go of it, reads the new
 * song's bytes out of the ROM over the old and starts it.
 *
 * The 60 arms only pick a ROM range; the load and the start are written
 * once, after the switch.  The ROM's arms are `la $a1` / `la $a2` / `j` to
 * one tail, i.e. two locals that the tail passes on, and their order in
 * the text -- 28..33, 1..27, 42..45, 34..41, 46..60 -- is the order of the
 * case labels in the source, kept here.  Song 0x1A plays at a different
 * tempo when osTvType (0x80000300) is PAL. */
void musicPlay(u8 arg0) {
    u8 *start;
    u8 *end;

    sndSetFxMix(gMusic.handle, 0);
    sndSetVolume(gMusic.handle, 0x50);
    if (arg0 == gMusicSong) {
        return;
    }
    gMusicSong = arg0;
    sndStop(gMusic.handle, 1);
    while (sndIsPlaying(gMusic.handle)) {
    }
    if (arg0 == 0) {
        return;
    }
    switch (arg0) {
    case 28:
        start = D_B07630A0;
        end = D_B0763DA0;
        break;
    case 29:
        start = D_B0763DA0;
        end = D_B0765980;
        break;
    case 30:
        start = D_B0765980;
        end = D_B07669C0;
        break;
    case 31:
        start = D_B07669C0;
        end = D_B07683A0;
        break;
    case 32:
        start = D_B07683A0;
        end = D_B0768D40;
        break;
    case 33:
        start = D_B0768D40;
        end = D_B076A8A0;
        break;
    case 1:
        start = D_B06F8720;
        end = D_B06FB420;
        break;
    case 2:
        start = D_B06FB420;
        end = D_B06FE820;
        break;
    case 3:
        start = D_B06FE820;
        end = D_B0701460;
        break;
    case 4:
        start = D_B0701460;
        end = D_B0706220;
        break;
    case 5:
        start = D_B0706220;
        end = D_B070C5E0;
        break;
    case 6:
        start = D_B070C5E0;
        end = D_B07126C0;
        break;
    case 7:
        start = D_B07126C0;
        end = D_B07187E0;
        break;
    case 8:
        start = D_B075C440;
        end = D_B07630A0;
        break;
    case 9:
        start = D_B07187E0;
        end = D_B071D800;
        break;
    case 10:
        start = D_B071D800;
        end = D_B07245A0;
        break;
    case 11:
        start = D_B0758CE0;
        end = D_B075C440;
        break;
    case 12:
        start = D_B07245A0;
        end = D_B07282E0;
        break;
    case 13:
        start = D_B07282E0;
        end = D_B072DDC0;
        break;
    case 14:
        start = D_B072DDC0;
        end = D_B07318E0;
        break;
    case 15:
        start = D_B07318E0;
        end = D_B07356A0;
        break;
    case 16:
        start = D_B07356A0;
        end = D_B07371E0;
        break;
    case 17:
        start = D_B07371E0;
        end = D_B073B320;
        break;
    case 18:
        start = D_B073B320;
        end = D_B073E7A0;
        break;
    case 19:
        start = D_B073E7A0;
        end = D_B07437C0;
        break;
    case 20:
        start = D_B07437C0;
        end = D_B0747080;
        break;
    case 21:
        start = D_B0747080;
        end = D_B074C440;
        break;
    case 22:
        start = D_B074C440;
        end = D_B074F5C0;
        break;
    case 23:
        start = D_B074F5C0;
        end = D_B0752EC0;
        break;
    case 24:
        start = D_B0752EC0;
        end = D_B0756920;
        break;
    case 25:
        start = D_B076A8A0;
        end = D_B076D5A0;
        break;
    case 26:
        start = D_B0756920;
        end = D_B0758340;
        break;
    case 27:
        start = D_B0758340;
        end = D_B0758CE0;
        break;
    case 42:
        start = D_B076FB00;
        end = D_B076FD80;
        break;
    case 43:
        start = D_B076FD80;
        end = D_B076FF00;
        break;
    case 44:
        start = D_B076FF00;
        end = D_B0770200;
        break;
    case 45:
        start = D_B0770200;
        end = D_B0770540;
        break;
    case 34:
        start = D_B0770540;
        end = D_B0770900;
        break;
    case 35:
        start = D_B0770900;
        end = D_B0770CA0;
        break;
    case 36:
        start = D_B0770CA0;
        end = D_B0771020;
        break;
    case 37:
        start = D_B0771020;
        end = D_B0771340;
        break;
    case 38:
        start = D_B0771340;
        end = D_B07717E0;
        break;
    case 39:
        start = D_B07717E0;
        end = D_B0771A60;
        break;
    case 40:
        start = D_B0771A60;
        end = D_B0771D60;
        break;
    case 41:
        start = D_B0771D60;
        end = D_B0772040;
        break;
    case 46:
        start = D_B076D5A0;
        end = D_B076D820;
        break;
    case 47:
        start = D_B076D820;
        end = D_B076DB00;
        break;
    case 48:
        start = D_B076DB00;
        end = D_B076DF20;
        break;
    case 49:
        start = D_B076DF20;
        end = D_B076E440;
        break;
    case 50:
        start = D_B076F0E0;
        end = D_B076F340;
        break;
    case 51:
        start = D_B076F340;
        end = D_B076F540;
        break;
    case 52:
        start = D_B076F540;
        end = D_B076F7C0;
        break;
    case 53:
        start = D_B076F7C0;
        end = D_B076FB00;
        break;
    case 54:
        start = D_B076E440;
        end = D_B076E700;
        break;
    case 55:
        start = D_B076E700;
        end = D_B076EA80;
        break;
    case 56:
        start = D_B076EA80;
        end = D_B076EDC0;
        break;
    case 57:
        start = D_B076EDC0;
        end = D_B076F0E0;
        break;
    case 58:
        start = D_B0772040;
        end = D_B0775580;
        break;
    case 59:
        start = D_B0775580;
        end = D_B0777420;
        break;
    case 60:
        start = D_B0777420;
        end = D_B077BBE0;
        break;
    default:
        debugPrint(sprintf(gDebugBuf, "Error, so song specified\n"));
        return;
    }
    gMusic.data = gSfxBank + (D_B04E3EE0 - D_B04DA9A0);
    DMAMemory((s32)gMusic.data, start, end);
    gMusic.handle = sndPlaySongBank(gMusicBank.bank, gMusic.data);
    while (!sndIsPlaying(gMusic.handle)) {
    }
    sndSetVolume(gMusic.handle, 0x50);
    if (arg0 == 0x1A && D_80000300 == 0) {
        sndSetTempo(gMusic.handle, 0x6A);
    }
}


f32  sqrtf(f32 x);
f32  atan2Table(f32 y, f32 x);

/* Starts sound arg0 at position arg1, at a volume that falls off linearly
 * to nothing at gSfxRange units from the listener and panned by the bearing
 * of the source from the listener's heading, and returns its handle (0 when
 * out of range).  arg2 is the volume at no distance, arg3 the pitch.
 *
 * Callers elsewhere declare this `void sfxPlayAt(s32, Vec3f *, s32,
 * s32)`.  The body says otherwise on both counts: $v0 carries the handle out
 * on every path, and arg0, arg2 and arg3 are each sign-extended from 16 bits
 * (sll/sra 16) before use.
 *
 * What the ROM decides about the locals:
 *   - the square root is a statement of its own, not part of the
 *     subtraction: written as one expression the conversion of gSfxRange
 *     is evaluated first and has to survive the sqrtf() call in a
 *     callee-saved register (144/157 LCS, $f24 saved).  Whether it is
 *     assigned back to `d` or to a local of its own the ROM does not say
 *     (157/157 both ways); `d` is what sfxSlotUpdate does;
 *   - the fall-off is built in two steps in one register (sub.s then div.s
 *     in place) and that same register later carries the pan, so they are
 *     one variable assigned three times;
 *   - `d` is reused for the bearing, which has to outlive a call;
 *   - the pan scale is the pooled double 0x40544AD13D509D71.  That is not
 *     255/pi; it is 255.0 / 3.141592654 to the last bit, the same
 *     nine-decimal pi the heading offset 1.570796327 is half of, so the
 *     source divided and the compiler folded;
 *   - the volume passed to the player goes through `unsigned`, the
 *     compare-against-2^31 conversion, and is then masked to a byte: a (u8)
 *     cast.  sfxPlayAtRadius below has a plain trunc.w.s in the same place. */
s32 sfxPlayAt(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3) {
    Vec3f sp18;
    f32 vol;
    f32 d;
    f32 t;
    s32 h;

    vol = arg2;
    d = vec3DistSq(&gCamEye.pos, arg1);
    if ((f32)(gSfxRange * gSfxRange) < d) {
        return 0;
    }
    d = sqrtf(d);
    t = (f32)gSfxRange - d;
    t = t / (f32)gSfxRange;
    vol = vol * t;
    vecXZSub(&sp18, arg1, &gCamEye.pos);
    d = angleWrap(atan2Table(sp18.x, sp18.z));
    t = angleDist(angleWrap(gCamEye.rot.y + 1.570796327), d) * (255.0 / 3.141592654);
    if (arg0 != 0) {
        vol = vol * 1.8;
        if (vol > 255.0f) {
            vol = 255.0f;
        }
        h = sndStartSound(arg0, (u8)vol, t, 0, -1);
        sndSetPitch(h, (f32)(arg3 - 0x80) / 10.0);
        sndSetTempo(h, arg3);
    } else {
        h = 0;
    }
    if (gSfxReverb != 0 || gCamEye.stats->unk09 != 0) {
        sndSetFxMix(h, 0x1E);
    }
    return h;
}

/* The same, for a source with a size: arg4 is a radius inside which the
 * sound is at full volume, and the fall-off is over the distance beyond it
 * (not squared here, so no square root).
 *
 * The clamp calls vec3Dist twice, once to test and once to keep, which
 * is what a MAX() of the usual two-evaluation kind expands to.  `d` is a
 * local and NOT arg4 reassigned, although both live in $f20: the ROM keeps
 * the 0.0f and the fall-off in $f14, a register no local would get by
 * default, and the only route to it is global-alloc's preference
 * propagation -- `d` is copied to $f14 as angleDist's second argument,
 * and that preference passes to a pseudo whose set kills `d` without
 * conflicting with it.  The 0.0f copied into `d` and `t = max - d` both
 * qualify.  With arg4 as the distance the zero conflicts with it (arg4 is
 * still live in the other arm) and stays in $f2: 136/142 LCS. */
static s32 sfxPlayAtRadius(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3, f32 arg4) {
    Vec3f sp18;
    f32 vol;
    f32 d;
    f32 t;
    s32 h;

    vol = arg2;
    if (vec3Dist(&gCamEye.pos, arg1) - arg4 < 0.0f) {
        d = 0.0f;
    } else {
        d = vec3Dist(&gCamEye.pos, arg1) - arg4;
    }
    if ((f32)gSfxRange < d) {
        return 0;
    }
    t = (f32)gSfxRange - d;
    t = t / (f32)gSfxRange;
    vol = vol * t;
    vecXZSub(&sp18, arg1, &gCamEye.pos);
    d = angleWrap(atan2Table(sp18.x, sp18.z));
    t = angleDist(angleWrap(gCamEye.rot.y + 1.570796327), d) * (255.0 / 3.141592654);
    if (arg0 != 0) {
        vol = vol * 1.8;
        if (vol > 255.0f) {
            vol = 255.0f;
        }
        h = sndStartSound(arg0, vol, t, 0, -1);
        sndSetPitch(h, (f32)(arg3 - 0x80) / 10.0);
        sndSetTempo(h, arg3);
    } else {
        h = 0;
    }
    if (gSfxReverb != 0 || gCamEye.stats->unk09 != 0) {
        sndSetFxMix(h, 0x1E);
    }
    return h;
}


/* (Re)starts a slot: sound arg1 at volume arg2 from position arg3 with
 * pitch arg4, replacing whatever the slot was playing.  level is the level
 * the slot then asks for, 1.8 times arg2 capped at 255.
 *
 * Callers elsewhere declare the three numeric arguments s32; the body
 * sign-extends each from 16 bits.
 *
 * __inline: ambSndAddAt and ambSndUpdate each carry an open-coded copy.
 * Both copies reach sfxSlotStop with a jal even though that function is
 * __inline too, because it is defined below this one -- hence the plain
 * prototype above.
 *
 * The scaled volume is assigned back to arg2 rather than to a local, and it
 * is the copy in ambSndUpdate that says so.  There the argument is loaded
 * from memory into $s0 and the scaled value comes back in $s0; with a
 * separate local it lands in $a0 (334/337).  Out of line, and in
 * ambSndAddAt's copy, the parameter's first life is folded into the
 * register it arrived in, so only the second is left and $a0 is what it
 * gets -- which is why those two cannot tell the difference. */
__inline void sfxSlotStart(SfxSlot *s, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4) {
    if (arg1 != 0) {
        if (s->handle != 0) {
            sfxSlotStop(s);
        }
        s->handle = sfxPlayAtRadius(arg1, arg3, arg2, arg4, s->radius);
        arg2 = (f32)arg2 * 1.8;
        if (arg2 > 0xFF) {
            arg2 = 0xFF;
        }
        s->level = arg2;
        s->pos = arg3;
        s->sound = arg1;
        s->pitch = arg4;
        if (s->handle != 0) {
            gSfxSlotsPlaying++;
        }
    }
}

/* Stops a slot's sound, if it has one, and clears the slot.  gSfxSlotsPlaying is
 * the count of slots holding a handle, and is a bare scalar: every one of its
 * read-modify-writes in this object is the two-macro `lw SYM` / `sw SYM`
 * form.
 *
 * __inline, not static: this body exists out of line here and is also
 * open-coded inside ambSndStopAll and ambSndUpdate below, field for field.
 * The two callers
 * that sit ABOVE this definition (sfxSlotStart, and ambSndAddAt through
 * its own inlined copy of sfxSlotStart) reach it with a jal. */
__inline void sfxSlotStop(SfxSlot *s) {
    if (s->handle != 0) {
        sndStop(s->handle, 0);
        gSfxSlotsPlaying--;
    }
    s->vol = s->level;
    s->level = 0;
    s->handle = 0;
}

void sndSetPan(s32 arg0, s32 arg1);

/* Per-frame update of a positional slot: recomputes the fall-off and the
 * pan from where the listener now is, starts the sound if it has come into
 * range and stops it when it has gone out.  It is sfxPlayAt and
 * sfxPlayAtRadius in one body, chosen by whether the slot has a radius.
 *
 * One float does every job here ($f20 throughout: distance, fall-off,
 * bearing, pan).
 *
 * The out-of-range block is written in both arms; the ROM keeps the second
 * copy and jumps to it from the first, which is cross-jumping.  The
 * `max - f` and the division are written once, after the arms join.  The
 * ROM's radius arm appears to skip them (bc1fl with the sub.s in its slot,
 * straight to the div.s) but that is reorg: the conversion of gSfxRange at
 * the join is redundant on that path, so the branch is threaded past it.
 * Written inside each arm the square root is folded into the subtraction
 * and never reaches $f20 (177/186 LCS). */
void sfxSlotUpdate(SfxSlot *s) {
    Vec3f sp18;
    f32 f;

    if (s->sound == 0) {
        return;
    }
    if (s->handle == 0 && s->level == 0) {
        return;
    }
    if (s->radius != 0.0f) {
        if (vec3Dist(&gCamEye.pos, s->pos) - s->radius < 0.0f) {
            f = 0.0f;
        } else {
            f = vec3Dist(&gCamEye.pos, s->pos) - s->radius;
        }
        if ((f32)gSfxRange < f) {
            if (s->handle != 0) {
                sndStop(s->handle, 0);
                s->handle = 0;
                gSfxSlotsPlaying--;
            }
            return;
        }
    } else {
        f = vec3DistSq(&gCamEye.pos, s->pos);
        if ((f32)(gSfxRange * gSfxRange) < f) {
            if (s->handle != 0) {
                sndStop(s->handle, 0);
                s->handle = 0;
                gSfxSlotsPlaying--;
            }
            return;
        }
        f = sqrtf(f);
    }
    f = (f32)gSfxRange - f;
    f = f / (f32)gSfxRange;
    s->vol = (f32)s->level * f;
    vecXZSub(&sp18, s->pos, &gCamEye.pos);
    f = angleWrap(atan2Table(sp18.x, sp18.z));
    f = angleDist(angleWrap(gCamEye.rot.y + 1.570796327), f) * (255.0 / 3.141592654);
    if (s->handle == 0) {
        s->handle = sndStartSound(s->sound, s->vol, f, 0, -1);
        if (gSfxReverb != 0 || gCamEye.stats->unk09 != 0) {
            sndSetFxMix(s->handle, 0x1E);
        }
        gSfxSlotsPlaying++;
    } else {
        sndSetVolume(s->handle, s->vol);
    }
    sndSetPan(s->handle, f);
    sndSetPitch(s->handle, (f32)(s->pitch - 0x80) / 10.0);
    sndSetTempo(s->handle, s->pitch);
}

/* Sets the distance beyond which a positional sound is not started. */
void sfxSetRange(s32 arg0) {
    gSfxRange = arg0;
}


/* Registers a sound with no position: starts arg0 at 1.8 times volume arg1
 * (capped at 255) and pitch arg2 and links a node for it into the registry.
 *
 * The new node goes in front of the registry's first node, whose address is
 * read before the allocation (it sits in $s0 across the call).  The count
 * here is two symbolic macros, not the `la` of ambSndUnlink, from the same
 * member declaration: this function has already formed &gAmbSnds in the
 * block, cse rewrites the count's address as that register plus 0x4C, and
 * the sum folds back to a constant address.
 *
 * arg0 is an int: the ROM passes it on without the sll/sra pair, and stores
 * its low half. */
void ambSndAdd(s32 arg0, s32 arg1, s32 arg2) {
    AmbSnd *p = gAmbSnds.sentinel.prev;
    AmbSnd *n = jalloc(sizeof(AmbSnd), 1, "AmbSnd");

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
    gAmbSnds.count++;
    arg1 = (f32)arg1 * 1.8;
    if (arg1 > 0xFF) {
        arg1 = 0xFF;
    }
    n->slot.handle = sndStartSound(arg0, arg1, arg2, 0, -1);
    n->slot.pos = &D_801ED3C4;
    n->slot.baseLevel = arg1;
    n->slot.vol = arg1;
    n->slot.sound = arg0;
    gSfxSlotsPlaying++;
}


/* Registers a positional sound.  arg2 is its position, or its offset from
 * object arg7 when arg7 is non-zero; arg4/arg5 and arg6 are the repeat
 * timing (see AmbSnd) and arg9 the radius.  It starts at once unless it has
 * a random delay and no fixed period.
 *
 * arg0 and arg1 are ints and arg3 is s16, measured over the four
 * combinations for arg0 and arg3: only this one gives the ROM's $s3/$s4/$s5
 * for arg0, arg2 and arg3 (166/166; the others 60, 146 and 47).  arg1 is
 * stored to slot.level as a whole word with no extension. */
void ambSndAddAt(s32 arg0, s32 arg1, Vec3f *arg2, s16 arg3, s16 arg4,
                   s16 arg5, s16 arg6, s16 arg7, s16 arg8, f32 arg9) {
    AmbSnd *p = gAmbSnds.sentinel.prev;
    AmbSnd *n = jalloc(sizeof(AmbSnd), 1, "AmbSnd");

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
    gAmbSnds.count++;
    if (arg7 != 0) {
        n->offset = *arg2;
        n->plat = platFind(arg7);
    } else {
        n->pos = *arg2;
        n->plat = NULL;
    }
    n->slot.level = arg1;
    n->slot.sound = arg0;
    n->slot.pitch = arg3;
    if (arg6 != 0 || (arg4 == 0 && arg5 == 0)) {
        sfxSlotStart(&n->slot, arg0, arg1, &n->pos, arg3);
        if (n->slot.handle != 0 && n->slot.sound == 0x1C) {
            sndSetFxMix(n->slot.handle, 0x28);
        }
        n->timer = arg6;
    } else {
        n->timer = arg4 + randInt(arg5);
        n->slot.pos = &n->pos;
    }
    n->slot.radius = arg9;
    n->level = arg1;
    n->delay = arg4;
    n->delayRand = arg5;
    n->period = arg6;
    n->unk4A = arg8;
}

/* Silences every registered sound and detaches it from its position.  The
 * guard is in the source: without it the three clearing stores of
 * sfxSlotStop would run for every node, and the ROM skips them (beql) when
 * the node has no handle. */
void ambSndStopAll(void) {
    AmbSnd *n;

    for (n = gAmbSnds.sentinel.prev; n != &gAmbSnds.sentinel; n = n->prev) {
        if (n->slot.handle != 0) {
            sfxSlotStop(&n->slot);
        }
        n->slot.pos = &D_801ED3C4;
    }
}



/* Per-frame update of the registry.  While gWorldFrozen is set or the game is
 * paused (gGameState[0].exitFlags bit 0) it only re-applies the master level
 * gSfxVolumeNow.  Otherwise each node is either a fixed sound (position
 * &D_801ED3C4), re-levelled -- sound 0xDF also has its pitch and level
 * swept by two slow oscillators -- or a positional one, which follows its
 * object, is updated by sfxSlotUpdate and runs its repeat timer: a periodic
 * sound (period) is faded out and restarted, a one-shot (delay) is fired and
 * re-armed, and a faded-out sound with no timing left is unlinked and
 * freed.
 *
 * `n` lives on the stack because the free takes its address; `next` is read
 * first for the same reason.  The level scale is `/ 0x8000` on the product,
 * as src/game/game.c's RESCALE_SFX has it.  `n->delay != 0 ||
 * n->delayRand != 0` is the ROM's single `lw` of the two adjacent halves. */
void ambSndUpdate(void) {
    AmbSnd *n;
    AmbSnd *next;
    f32 f;
    s32 v;

    if (gWorldFrozen != 0 || (gGameState[0].exitFlags & 1)) {
        for (n = gAmbSnds.sentinel.prev; n != &gAmbSnds.sentinel; n = n->prev) {
            if (n->slot.handle != 0) {
                sndSetVolume(n->slot.handle, n->slot.vol * gSfxVolumeNow / 0x8000);
            }
        }
        return;
    }
    for (n = gAmbSnds.sentinel.prev; n != &gAmbSnds.sentinel; n = next) {
        next = n->prev;
        if (n->slot.pos == &D_801ED3C4) {
            if (n->slot.sound == 0xDF) {
                f = sineWave(50.0f, gModeFrames, 0) * 30.0f + 128.0f;
                sndSetPitch(n->slot.handle, (f - 128.0f) / 10.0);
                sndSetTempo(n->slot.handle, f);
                f = (sineWave(60.0f, gModeFrames, 0) + 1.0f) / 4.0f + 0.5;
                f = f * (f32)n->slot.baseLevel;
                v = f;
                sndSetVolume(n->slot.handle, v);
                n->slot.vol = v;
            } else if (n->slot.handle != 0) {
                sndSetVolume(n->slot.handle, n->slot.vol * gSfxVolumeNow / 0x8000);
            }
        } else {
            if (n->plat != NULL) {
                vec3RotateQuat(&n->pos, &n->offset, &n->plat->act.orient);
                n->pos.x += n->plat->act.pos.x;
                n->pos.y += n->plat->act.pos.y;
                n->pos.z += n->plat->act.pos.z;
            }
            if (n->slot.level != 0) {
                sfxSlotUpdate(&n->slot);
            }
            if (n->period != 0) {
                if (n->timer != 0) {
                    n->timer--;
                    if (n->timer != 0) {
                        continue;
                    }
                }
                if (n->slot.handle != 0) {
                    if (n->slot.sound == 0x1C) {
                        n->slot.level -= 2;
                    } else {
                        n->slot.level -= 20;
                    }
                    if (n->slot.level <= 0) {
                        sfxSlotStop(&n->slot);
                        if (n->delay != 0 || n->delayRand != 0) {
                            n->timer = n->delay + randInt(n->delayRand);
                        } else {
                            ambSndUnlink(n);
                            jfree(&n);
                        }
                    }
                } else {
                    sfxSlotStart(&n->slot, n->slot.sound, n->level, &n->pos, n->slot.pitch);
                    n->timer = n->period;
                    if (n->slot.handle != 0 && n->slot.sound == 0x1C) {
                        sndSetFxMix(n->slot.handle, 0x28);
                    }
                }
            } else if (n->delay != 0) {
                n->timer--;
                if (n->timer == 0) {
                    if (n->slot.radius != 0.0f) {
                        sfxPlayAtRadius(n->slot.sound, &n->pos, n->slot.level, n->slot.pitch, n->slot.radius);
                    } else {
                        sfxPlayAt(n->slot.sound, &n->pos, n->slot.level, n->slot.pitch);
                    }
                    n->timer = n->delay + randInt(n->delayRand);
                }
            }
        }
    }
}

/* Starts sound arg0 at volume arg1, pan arg2 (sndStartSound's volScale and
 * panScale; 0x80 is centre) and pitch arg3 (sndSetPitch((arg3 - 0x80) / 10)
 * and sndSetTempo(arg3)), and returns the player's handle.  The u8
 * parameters are the ROM's `andi 0xFF` on each; the pitch offset is divided
 * in double, by a bare 10.0.
 *
 * __inline for the same reason as sfxSlotStop: cueUpdate carries an
 * open-coded copy of this body. */
__inline s32 sfxPlay(s32 arg0, u8 arg1, u8 arg2, u8 arg3) {
    s32 h;

    h = sndStartSound(arg0, arg1, arg2, 0, -1);
    sndSetPitch(h, (f32)(arg3 - 0x80) / 10.0);
    sndSetTempo(h, arg3);
    return h;
}

/* Installs a cue table (see cueUpdate) and rewinds its counter. */
void cueTableSet(Cue *arg0) {
    gCueCount = 0;
    gCueTable = arg0;
}

/* Whether the music clock gModeFrames has reached position (arg0, arg1).  The
 * built-in table D_801EF494 counts in whole units offset by 4; any other
 * table counts 20 to the unit plus 0.8 per sub-unit.
 *
 * __inline: cueUpdate carries two open-coded copies, and they decide
 * most of the spelling, because out of line several forms give the same 41
 * words:
 *   - the result is `return 1` / `return 0`, not the value of the
 *     comparison: the ROM branches and loads 0 or 1 where an `==` used as a
 *     value would be xor/sltiu, and it loads gModeFrames once in each arm
 *     with the two compares cross-jumped into one tail;
 *   - the tick count is assigned back to arg0.  A parameter that is never
 *     assigned is substituted into an inlined body as the caller's own
 *     expression; one that is assigned gets a register and a copy.  With a
 *     separate s16 local the first loop of cueUpdate is short enough
 *     for loop.c to hoist the 0.8 into $f20, which the ROM does not do
 *     (166/185 LCS, a 0x48 frame);
 *   - the sub-unit part goes through an f32 local (cvt.s.d before the
 *     add.s).  Folded into the sum as a cast, the second copy in
 *     cueUpdate allocates $f0 and $f2 the other way round (173/185).
 *     Whether `f` is computed before or after `arg0 * 20` the ROM does not
 *     say: both orders are byte-identical here and in both copies. */
__inline s32 cueReached(s16 arg0, s16 arg1) {
    f32 f;

    if (gCueTable == D_801EF494) {
        if (gModeFrames == arg0 + 4) {
            return 1;
        }
    } else {
        arg0 = arg0 * 20;
        f = (f32)arg1 * 0.8;
        arg0 = arg0 + f;
        if (gModeFrames == arg0) {
            return 1;
        }
    }
    return 0;
}

/* Runs the installed cue table against the music clock, once a frame:
 * first stops every cue whose end has come (all of them while the game is
 * paused; a cue whose end is -1 only then), then, unless paused, starts
 * every cue whose beginning has come.  gCueCount counts the starts.
 *
 * The pan default is inside the argument list.  sfxPlay's parameters
 * are never assigned, so the inlined body takes the caller's expressions as
 * they stand: the id is loaded where the arguments are evaluated, ahead of
 * the test on the pan, and the volume only where the body uses it, after
 * it.  With the default applied in a statement before the call the id load
 * comes after the test.
 *
 * The test against -1 after a start reads the entry that was just started,
 * before the loop steps on. */
void cueUpdate(void) {
    Cue *e;

    e = gCueTable;
    if (e == NULL) {
        return;
    }
    for (; e->start >= 0; e++) {
        if (e->end != -1 || (gGameState[0].exitFlags & 1)) {
            if ((gGameState[0].exitFlags & 1) || cueReached(e->end, e->endSub)) {
                sndStop(e->handle, 0);
            }
        }
    }
    if (gGameState[0].exitFlags & 1) {
        return;
    }
    for (e = gCueTable; e->start >= 0; e++) {
        if (cueReached(e->start, e->startSub)) {
            e->handle = sfxPlay(e->sound, e->vol, 0x80,
                                      e->pitch ? e->pitch : 0x80);
            if (e->sound == 0x1C) {
                sndSetFxMix(e->handle, 0x3C);
            }
            gCueCount++;
            if (e->start == -1) {
                gCueTable = NULL;
                return;
            }
        }
    }
}
