#ifndef SEQUENCER_H
#define SEQUENCER_H

/* src/audio/sequencer.c (IDO): the sound player. It plays songs and sound
 * effects as byte streams on its own tracks, one synthesizer voice each, and
 * hands out a handle per song or sound, which the controls below take.
 *
 * The game's files (sound.c, game.c, ...) still declare the functions they
 * call themselves, some with other return types (void for s32); this header
 * is what sequencer.c defines. */

#include "common.h"

struct SndConfig;
struct SeqBank;
struct SeqSong;

/* The `mask` of sndSetMasterVolume, sndStopAll and sndCountPlaying. */
#define SND_MASK_SOUNDS 1
#define SND_MASK_MUSIC  2
/* sndStartSound's `prio`: the sound's own priority (config.soundPrios). */
#define SND_PRIO_DEFAULT (-1)

s32 sndInit(struct SndConfig *c);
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

/* sndInit's config.flags; bit 0: the sample data is in RAM already, so the
 * audio manager's DMA callback returns its address instead of reading the
 * ROM. */
extern s32 gSndFlags;

#endif /* SEQUENCER_H */
