#ifndef SEQUENCER_H
#define SEQUENCER_H

/* lib/audiodrv/src/sequencer.c (IDO): the sound player. It plays songs and sound
 * effects as byte streams on its own tracks, one synthesizer voice each, and
 * hands out a handle per song or sound, which the controls below take.
 *
 * This header is what sequencer.c defines; the game's files include it.
 * audioinit.c keeps its own view of sndInit's configuration (AudioConfig;
 * owner ruling: no casts to unify it with SndConfig), so sndInit's prototype
 * is guarded by LOCAL_PROTOTYPE_sndInit. */

#include "common.h"

struct SndConfig;
struct SeqBank;
struct SeqSong;

/* The `mask` of sndSetMasterVolume, sndStopAll and sndCountPlaying. */
#define SND_MASK_SOUNDS 1
#define SND_MASK_MUSIC  2
/* sndStartSound's `prio`: the sound's own priority (config.soundPrios). */
#define SND_PRIO_DEFAULT (-1)

#ifndef LOCAL_PROTOTYPE_sndInit
s32 sndInit(struct SndConfig *c);
#endif
void sndSetMasterVolume(s32 mask, s32 vol);
s32 sndStartSound(s32 id, s32 vol, s32 pan, s32 any, s32 prio);
void sndStopAll(s32 mask, s32 time);
s32 sndCountPlaying(s32 mask);
s32 sndStop(s32 id, s32 time);
s32 sndIsPlaying(s32 id);
s32 sndSetVolume(s32 id, s32 value);
s32 sndSetPan(s32 id, s32 value);
s32 sndSetPitch(s32 id, f32 value);
s32 sndSetTempo(s32 id, s32 value);
s32 sndSetFxMix(s32 id, s32 value);
void sndLoadBank(struct SeqBank *bank, u8 *table);
s32 sndPlaySongBank(struct SeqBank *bank, struct SeqSong *song);
/* The rest of the player's interface, which nothing in the game calls (a
 * library header declares its API: driver's ruling, 2026-12-10). */
s32 sndPlaySoundBank(struct SeqBank *bank, s32 sound);
s32 sndStartSoundBank(struct SeqBank *bank, s32 sound, s32 vol, s32 pan, s32 any, s32 prio);
struct SeqBank *sndGetBank(s32 id);
s32 sndPause(s32 id);
s32 sndSetSongFx(s32 on);

/* sndInit's config.flags; bit 0: the sample data is in RAM already, so the
 * audio manager's DMA callback returns its address instead of reading the
 * ROM. */
extern s32 gSndFlags;

#endif /* SEQUENCER_H */
