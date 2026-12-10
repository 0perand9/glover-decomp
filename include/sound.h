#ifndef SOUND_H
#define SOUND_H

/*
 * src/game/sound.c (audio): game-side sound: songs, "AmbSnd", effects at
 * positions; "Error, so song specified"
 */

#include "types.h"
#include "maths.h"

/* ---- sound -------------------------------------------------------------- */

/* One playing (or playable) positional sound, 0x1C bytes. sound.c,
 * the sound layer, owns it (sfxSlotStart starts one, sfxSlotStop and
 * sfxSlotUpdate stop and update it) and its functions name every member:
 * the handle the player returned, the level the slot is asking for (unk04)
 * and the level last handed to the player (vol), the sound id, the position
 * the sound is attenuated from, and a per-slot range. Four more files had it
 * with the same names at the same offsets and the rest as padding.
 * NOT RECONCILED: bullet.c's `Sub`, which sfxSlotStart also takes,
 * has an s32 at +0x14 that it multiplies by 3 where this has a pointer;
 * that file keeps its own type. */
struct SfxSlot {
    /* 0x00 */ s32    handle;       /* 8011AB30, 8011C7F0, 80165340, 801779C0, 801B7B40 */
    /* 0x04 */ s32    level;        /* 8011AB30, 80165340, 801779C0, 801B7B40 */
    /* 0x08 */ s32    vol;          /* 8011C7F0, 801779C0 */
    /* 0x0C */ s32    baseLevel;        /* 801779C0 */
    /* 0x10 */ s16    pitch;        /* 8011AB30, 80165340, 801779C0, 801B7B40 */
    /* 0x12 */ s16    sound;        /* 801779C0, 801B7B40 */
    /* 0x14 */ Vec3f *pos;        /* 801779C0 */
    /* 0x18 */ f32    radius;        /* 801779C0 */
}; /* 0x1C */

/* gMusicBank, the audio bank audioInit (audioinit.c) loads from ROM
 * and sound.c hands to sndPlaySongBank. One member, because the ROM
 * builds `la $s2, 0x80290418` and reaches 0($s2) for a store and two loads
 * (audioInit), the shape cc1 gives only to a member of an aggregate; as a
 * bare pointer that function is 16/100. Its .bss slot is 8 bytes; what the
 * other word is, nothing matched shows. */
struct PtrBank {
    /* 0x00 */ void *bank;      /* 801326F0, 801779C0 */
};

/* AmbSnd: one definition for 3 files (801779C0, 8018E660, 801B7B40). The text is src/game/sound.c's. */
struct AmbSnd {
    /* 0x00 */ struct AmbSnd *prev;
    /* 0x04 */ struct AmbSnd *next;
    /* 0x08 */ SfxSlot slot;
    /* 0x24 */ Vec3f offset;
    /* 0x30 */ Vec3f pos;
    /* 0x3C */ Plat *plat;
    /* 0x40 */ s16  delay;
    /* 0x42 */ s16  delayRand;
    /* 0x44 */ s16  timer;
    /* 0x46 */ s16  period;
    /* 0x48 */ s16  level;
    /* 0x4A */ s16  unk4A;
}; /* 0x4C */

/* Song: one definition for 2 files (801779C0, 801B4010). The text is src/game/sound.c's. */
struct Song {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 handle;
};

/* AmbSndList: one definition for 2 files (801779C0, 8018E660). The text is src/game/sound.c's. */
struct AmbSndList {
    /* 0x00 */ AmbSnd sentinel;
    /* 0x4C */ s32   count;
};

void ambSndInit(void);
void musicPlay(u8 song);
s32 sfxPlayAt(s16 sound, Vec3f *pos, s16 vol, s16 pitch);
void sfxSlotStart(SfxSlot *s, s16 sound, s16 vol, Vec3f *pos, s16 pitch);
void sfxSlotStop(SfxSlot *s);
void sfxSlotUpdate(SfxSlot *s);
void ambSndAdd(s32 sound, s32 vol, s32 pan);
void ambSndAddAt(s32 sound, s32 vol, Vec3f *pos, s16 pitch, s16 delay, s16 delayRand, s16 period, s16 platId, s16 arg8, f32 radius);
void ambSndStopAll(void);
void ambSndUpdate(void);
s32 sfxPlay(s32 sound, u8 vol, u8 pan, u8 pitch);
void cueUpdate(void);
void sfxSetRange(s32 range); /* nothing calls it */

extern s32 gSfxRange;
extern s32 gSfxReverb;

/* sound.c's .bss, in its order: the sound list (worldobj.c and
 * game.c walk its sentinel), the music data, an unreferenced word,
 * the bank, the song, a word. */
extern AmbSndList gAmbSnds;
extern u8 *gSfxBank;
extern u8 D_80290414[4];

/* (audioinit.c, sound.c) */
extern PtrBank gMusicBank;

extern Song gMusic;
extern s32 gMusicSong;

#endif /* SOUND_H */
