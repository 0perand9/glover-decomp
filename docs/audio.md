# Audio

Glover does not use libaudio's sequence players. It has its own **sequencer**
that drives libaudio's synthesizer voices directly from its own byte streams,
one format for music and sound effects alike. Above it is a game-side layer
of positional and ambient sounds, and below it the SDK's audio manager shape
and libaudio's synthesizer.

Main sources: [`../src/audio/sequencer.c`](../src/audio/sequencer.c) (the
sequencer), [`../src/audio/audiomgr.c`](../src/audio/audiomgr.c) (the audio
manager), [`../src/audio/synth.c`](../src/audio/synth.c) (synthesizer and
effect set-up), [`../src/game/audioinit.c`](../src/game/audioinit.c) (bank
loading), [`../src/game/sound.c`](../src/game/sound.c) (the game's sound
layer), [`../src/game/sfxdata.c`](../src/game/sfxdata.c) (the sound effects'
streams), [`../src/libaudio/`](../src/libaudio/) (the SDK library). Notes:
[`../notes/subsystems/audio.md`](../notes/subsystems/audio.md),
[`../notes/IDO_AUDIO.md`](../notes/IDO_AUDIO.md),
[`../notes/history/LIBAUDIO.md`](../notes/history/LIBAUDIO.md).

The three files in `lib/audiodrv/src/` were compiled with SGI's IDO 7.1, not the
SN compiler the rest of the game used
([`../notes/IDO_AUDIO.md`](../notes/IDO_AUDIO.md)).

## Layers

```
game code ── sfxPlay / sfxPlayAt / musicPlay / ambSnd* ──  sound.c
                         │
                         ▼
             sndPlaySound / sndPlaySong / sndStop ...    sequencer.c (IDO)
             24 tracks, one ALVoice each; sndTick per field
                         │  alSynAddPlayer(gSndPlayer, sndTick)
                         ▼
             libaudio synthesizer (alSyn*), effects        src/libaudio, synth.c
                         │  alAudioFrame
                         ▼
             audio manager thread (amMain)                 audiomgr.c (IDO)
                         │  audio task (aspMain microcode)
                         ▼
             scheduler audio thread → RSP → AI DMA          sched.c
```

## Start-up

`audioInit` ([audioinit.c](../src/game/audioinit.c)), called from `mainproc`:

1. Loads the **music bank** (the instruments' wave table, ROM 0x4D58A0..) and
   the **sound-effect bank** (0x4DA9A0..0x4E3EE0) into the audio heap with
   `romRead`.
2. Fills `gAudioConfig` (`SndConfig`) and calls `sndInit`: 24 tracks, the
   scheduler, thread priority 0x8C, a 300,000-byte heap (`gAudioHeap`), the
   sound bank, the effect streams and priorities (`gSfxStreams`,
   `gSfxPrios` from [sfxdata.c](../src/game/sfxdata.c)), **22050 Hz**,
   3 frames per field, 40 DMA buffers of 0x600 bytes.
3. `sndInit` ([sequencer.c](../src/audio/sequencer.c)) sets up the heap,
   tracks, voices and request ring, creates the audio manager
   (`amCreateAudioMgr`, [audiomgr.c](../src/audio/audiomgr.c)). The manager
   creates the synthesizer with the "big room" reverb (`synInit` → `synNew`,
   [synth.c](../src/audio/synth.c)) and its thread. `sndInit` then
   registers `sndTick` as a synthesizer player.
4. `sndLoadBank(gMusicBank)` relocates the music bank against the samples'
   ROM address (`sndBankInit`, once: flag 0x80000000).

The sample data stays in ROM and is streamed through the DMA buffers
(`amDma`). The banks are `N64 PtrTablesV2` / `N64 WaveTables` files with
VADPCM samples ([assets.md](assets.md)).

## Per frame

- The **audio manager** thread (`amMain`) is a scheduler client. On every
  audio message (every third retrace) `amHandleFrameMsg` builds an audio
  frame with `alAudioFrame` and sends the task to the scheduler's audio
  queue. `schedAudioThread` runs it (profiler "MUSIC"), pausing any running
  graphics task. This follows the SDK sample audio manager function for
  function.
- `alAudioFrame` calls the players, so **`sndTick` runs once per field**. It
  drains the request ring, then steps every track (`sndStepTrack`) and
  updates envelopes, pan sweeps, vibrato, trills, pitch and volume.
- On the game side, `levelUpdate` begins with `ambSndUpdate`
  ([sound.c](../src/game/sound.c)), which updates the ambient registry
  (below). `cueUpdate` runs the cue table during the intro and outro.

Requests that must not race with `sndTick` (pause or resume a handle,
change the effect setting) go through a ring (`sndPause`, `sndResume`,
`sndPostFx` → `sndMsgPost`), which `sndTick` drains.

## The sequencer

### Tracks

`gSndTracks[24]` (`SeqTrack`), each with one `ALVoice` in `gSndVoices`. A
track has a stream pointer `pc` (NULL means free), a clock (`time`,
`nextTime`, `tempo`; ticks are scaled by 256), a `handle` that the stop,
volume and pitch calls match, the sound number (0 for a music track), a
priority, a bank, side streams for volume (`volStream`) and pitch bend
(`bendStream`), the note state (instrument, pitch, duration, velocity), an
ADSR-style envelope (`envPhase` 1 attack .. 4 release), portamento, vibrato,
trill, pan sweep, transpose, fine tune, detune, a drum map, a loop stack, and
external scales (`volScale`, `panScale`, `tempoScale`, `fxMix`).

A **song** (`SeqSong`) is a header with `numTracks` and, per track, an event
stream, a volume stream and a bend stream, plus a table of 7-byte envelopes
and the drum maps. The offsets are relocated in place the first time it
plays. A **sound effect** is a single event stream from
[sfxdata.c](../src/game/sfxdata.c), started by number.

API, all in [sequencer.c](../src/audio/sequencer.c): `sndPlaySong`,
`sndPlaySongBank`, `sndPlaySound`, `sndPlaySoundBank`, `sndStartSound`,
`sndStop(handle, fade)`, `sndStopAll`, `sndIsPlaying`, `sndCountPlaying`,
`sndSetVolume`, `sndSetPan`, `sndSetPitch`, `sndSetTempo`, `sndSetFxMix`,
`sndSetMasterVolume(channel, level)` (channel 1 sound effects, 2 music),
`sndSetSongFx`.

### The event stream

`sndStepTrack` reads a track's stream:

- **A byte below 0x80 is a note** (0x60 is a rest). A velocity byte follows
  when velocity mode is on (op 0x99), and then a duration unless a fixed
  duration is in force (op 0x8B). A duration below 0x80 is one byte.
  Otherwise it is two bytes: `((b0 & 0x7F) << 8) | b1`.
- **A byte 0x80 + n runs handler n of `gSndOps`** (43 handlers), which reads
  its operands and returns the new stream position. Several commands may
  come before a note.

| byte | handler | what |
|---|---|---|
| 0x80 | `sndOpEnd` | end of the stream (every sound effect ends with it) |
| 0x81 | `sndOpInstrument` | select an instrument (wave) |
| 0x82 / 0x83 | `sndOpPortamento` / `sndOpPortamentoOff` | glide between notes |
| 0x84 | `sndOpEnvelope` | an envelope given inline |
| 0x85 | `sndOpTempo` | tempo |
| 0x86 / 0x87 | `sndOpReleaseAt` / `sndOpReleaseBefore` | where in the note the release starts |
| 0x88 / 0x89 / 0x8A | `sndOpVibrato` / `sndOpVibratoNeg` / `sndOpVibratoOff` | vibrato |
| 0x8B / 0x8C | `sndOpFixedDuration` / `sndOpExplicitDuration` | a fixed duration for following notes / the next note gives its own |
| 0x8D / 0x8E | `sndOpTranspose` / `sndOpTransposeOff` | transpose |
| 0x8F | `sndOpFineTune` | fine tune |
| 0x90 | `sndOpEnvelopeIndex` | an envelope from the song's table |
| 0x91 / 0x92 | `sndOpEnvRestartOff` / `On` | whether each note restarts the envelope |
| 0x93 / 0x94 | `sndOpVoiceRestartOff` / `On` | whether each note restarts the voice |
| 0x95 / 0x96 | `sndOpLoopStart` / `sndOpLoopEnd` | a counted loop |
| 0x97 / 0x98 | `sndOpTrill` / `sndOpTrillOff` | trill |
| 0x99 / 0x9A / 0x9B | `sndOpVelocityOn` / `Off` / `sndOpVelocity` | per-note velocity bytes on/off; a default velocity |
| 0x9C | `sndOpPan` | pan |
| 0x9D | `sndOpSkip2` | skips two bytes |
| 0x9E / 0x9F | `sndOpDrumMap` / `sndOpDrumMapOff` | map notes to drum sounds |
| 0xA0 | `sndOpSkip1` | skips one byte |
| 0xA1 | `sndOpJump` | jump within the stream |
| 0xA2 | `sndOpFxSend` | reverb send level |
| 0xA3 / 0xA4 / 0xA5 | `sndOpRandTranspose` / `RandVolume` / `RandPan` | randomised transpose, volume, pan |
| 0xA6 | `sndOpVolume` | volume |
| 0xA7 | `sndOpPlaySound` | start another sound |
| 0xA8 | `sndOpBendRange` | pitch-bend range |
| 0xA9 | `sndOpPanSweep` | pan sweep |
| 0xAA | `sndOpFx` | change the reverb setting |

The volume side stream holds channel volumes with run lengths. The bend side
stream holds bend values (minus 64, times the bend range). The sequencer's
songs are not standard MIDI, and the asset tools extract them as raw files
([assets.md](assets.md)).

### Effects

[synth.c](../src/audio/synth.c) holds IDO-compiled copies of `alInit`,
`alSynNew`, `alSynAllocFX` and `alFxNew` and a set of switchable reverb
settings (`fxSelect`, `fxLoadParams`, `fxSetDefault`). `gSfxReverb` is set
per level by `stNewLevel` ([game.c](../src/game/game.c)) for levels 8, 9,
0x18, 0x1D and 0x2A.

## The game's sound layer

[sound.c](../src/game/sound.c):

| function | job |
|---|---|
| `sfxPlay(sound, volume, pan, pitch)` | a one-shot sound |
| `sfxPlayAt(sound, pos, volume, pitch)` | positional: volume falls off with distance from the listener to `gSfxRange` (the level's `sfxRange`), pan by bearing |
| `sfxPlayAtRadius` | the same with an explicit radius |
| `sfxSlotStart`, `sfxSlotStop`, `sfxSlotUpdate` | an `SfxSlot`: a looping sound owned by an object (moving platforms, vents, buzzers, the ball's roll) that follows its position |
| `ambSndAdd`, `ambSndAddAt` | an ambient sound (`AmbSnd`, "AmbSnd"), global or at a position or on a platform, optionally repeating with a random delay. From the level script (opcodes 0xBD, 0xBE) and puzzle action 39 |
| `ambSndUpdate` | each frame: ambient sounds follow their platforms, are re-levelled and re-panned from the camera, periodic ones restart, finished ones are freed. Volume is scaled by the master level `gSfxVolumeNow` |
| `musicPlay(song)` | stops the current song and waits for it to stop, loads song 1..60 from ROM into the space behind the sound bank, and plays it with the music bank (`sndPlaySongBank`) at volume 0x50. Song 0 is silence. Playing the current song again does nothing |
| `cueTableSet`, `cueUpdate` | a **cue table**: sounds to start and stop at given frames. `loadLevel` sets one table for the INTRO and one for the OUTRO |

Each level's song is `gLevels[level].song` ([game.c](../src/game/game.c)).
The bonus levels share song 58 and the PRESENT level uses 59. The exit and
warp sequences play `world * 4 + 0x1E` or `world * 4 + 0x20 + (0 or 1)`
(`levelTransition`, `levelExitObjUpdate`). Time trial plays song 0x19. The
60 song files are `songs/song_NN.bin` in the asset dump.

**Volume settings.** The options screen's music and sound sliders
(`gMusicVolume`, `gSfxVolume`, 0..160, [frontend.md](frontend.md)) are kept
in the save slot. The game eases the live levels (`gMusicVolumeNow`,
`gSfxVolumeNow`) toward them and hands them to `sndSetMasterVolume`
(`sfxApplyVolume` and `pauseMenuUpdate` in [game.c](../src/game/game.c)).

## Open questions

- Which scene each cue table (`D_801EF494`, `D_801EF894`) holds beyond
  "INTRO" and "OUTRO" as `loadLevel` assigns them, and what the cues are.
- `AmbSnd.unk4A` (stored, never read), `SndConfig.unk2C`.
- `D_80200168`, a thread `schedEventThread` stops on reset, is not identified.
- The in-game names of the sound effects and songs. The ROM has none.
