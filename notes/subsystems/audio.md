# Audio

Names and their evidence: notes/names/audio.tsv.

## Layers

| file | what | prefix |
|---|---|---|
| audioinit.c | audioInit: loads the banks, fills gAudioConfig, sndInit; romRead | |
| sound.c | the game's sound layer: positional sounds, the "AmbSnd" registry, songs, cue tables | sfx, ambSnd, music, cue |
| sfxdata.c | data: the sound effects' event streams (gSfxStreams) and priorities (gSfxPrios) | |
| sequencer.c (IDO) | the sequencer / sound player: tracks, voices, event handlers, the request ring | snd, sndOp |
| audiomgr.c (IDO) | the audio manager: the SDK sample audiomgr.c function for function | am |
| synth.c (IDO) | alInit/alSynNew/alSynAllocFX/alFxNew copies and switchable effect settings | syn, fx |
| copy.c | libaudio's alCopy | |

The sequencer is not libaudio's alSeqp/alCSPlayer: it drives alSyn* voices
directly from its own byte streams. libaudio below it is the SDK's
(src/libaudio).

## Headers (refactor step 2)

include/sequencer.h (the sequencer's API, SND_MASK_*, SND_PRIO_DEFAULT,
gSndFlags), include/synth.h (synInit, fxSelect, FX_* settings),
include/audiomgr.h (AMConfig, amCreateAudioMgr, gAudioGlobals), include/sound.h.
The IDO files include them; the game's files still declare the sequencer's
functions themselves (some as void). Matching notes: notes/matching/.

## Main records

- **SeqTrack** (gSndTracks[gSndNumTracks], 24, one ALVoice each in
  gSndVoices): a playing stream. pc (NULL = free), time/nextTime/tempo (the
  clock, ticks << 8), handle (what sndStop and friends match), sound (the
  sound number; 0 for a music track), prio, bank; the side streams volStream
  (chanVol with run lengths) and bendStream (bend - 64, times bendScale); the
  note (instrument, notePitch, duration, velocity, noteStart/noteAge), its
  envelope (envPhase 1 attack .. 4 release, envLevel, the levels, times and
  slopes; releaseAt/releaseBefore), portamento, vibrato, trill, pan sweep,
  transpose, fine tune and detune, drum map, the loop stack (depth,
  retPtr/retCount and the saved stream state), the external scales
  volScale/panScale/tempoScale/fxMix, and what was last sent to the
  synthesizer (lastVol, lastPan, lastPitch, lastFxSend).
- **SeqSong** (a song file in RAM): numTracks, the per-track event,
  volume and bend streams, the 7-byte envelopes, the drum maps; offsets
  relocated in place the first time it plays.
- **SeqBank**: waves (ALWaveTable), per-wave keys and tunes; relocated once
  (flag 0x80000000) by sndBankInit against the ROM address of its samples.
- **SndConfig** (audioinit.c's AudioConfig, gAudioConfig): what
  audioInit hands sndInit (24 tracks, gSched, gAudioThreadPri 0x8C, a 300000
  byte heap at gAudioHeap, the sound bank, gSfxStreams/gSfxPrios, 22050 Hz,
  3 frames per field, 40 DMA buffers of 0x600).
- **AmbSnd** ("AmbSnd", jalloc'd), in gAmbSnds (AmbSndList): an SfxSlot
  (handle, level, vol, baseLevel, pitch, sound, pos, radius) plus a
  position or a platform and offset, and repeat timing (delay, delayRand,
  timer, period, level).
- **Cue**: a sound to start and stop at frame-counter positions; two
  built-in tables (D_801EF494, D_801EF894), one running (gCueTable).

## Event bytes

A stream byte below 0x80 is a note (0x60 = rest), followed by a velocity
byte when noteVelocity is on and a duration (1 or 2 bytes) unless
fixedDuration is set. A byte 0x80 + n runs handler n of gSndOps (43):
0x80 end, 0x81 instrument, 0x82/83 portamento, 0x84 envelope, 0x85 tempo,
0x86/87 release point, 0x88..8A vibrato, 0x8B/8C durations, 0x8D/8E
transpose, 0x8F fine tune, 0x90 envelope from the song's table, 0x91..94
envelope/voice restart, 0x95/96 loop, 0x97/98 trill, 0x99..9B velocity,
0x9C pan, 0x9D/0xA0 skips, 0x9E/9F drum map, 0xA1 jump, 0xA2 effect send,
0xA3..A5 random transpose/volume/pan, 0xA6 volume, 0xA7 play a sound, 0xA8
bend range, 0xA9 pan sweep, 0xAA effect setting. Every sound stream in
sfxdata.c ends with 0x80.

## Life cycle

mainproc -> audioInit: the music bank (ROM 0xB04D58A0..) into
gAudioBankData (gMusicBank.bank), the sound bank (0xB04DA9A0..0xB04E3EE0)
behind it (gSfxBank); sndInit: heap, tracks, voices, the request ring,
amCreateAudioMgr (synInit -> synNew with the big-room effect; the manager
thread, id 3, priority 0x8C), alSynAddPlayer(gSndPlayer, sndTick); then
sndLoadBank(gMusicBank) against the samples at 0xB04E3EE0.

## Per frame

- The audio manager thread (amMain) is a scheduler client: on every
  retraceMsg (every third retrace) amHandleFrameMsg builds a frame
  (alAudioFrame) and sends the task to schedGetAudioTaskQ; schedAudioThread
  runs it ("MUSIC"), yielding a running gfx task. alAudioFrame calls the
  players, i.e. sndTick, once per field: the request ring, then every track.
- levelUpdate's first call is ambSndUpdate (the registry: follows
  platforms, re-levels and re-pans from the camera record D_8028F8E0,
  restarts periodic sounds, frees finished ones). cueUpdate runs the cue
  table (called from game.c).
- Game code starts sounds with sfxPlay (sound, volume, pan, pitch),
  sfxPlayAt/sfxPlayAtRadius (falloff to gSfxRange from the camera record,
  pan by bearing), or the slots; music with musicPlay(1..60), which loads the
  song behind the sound bank and plays it with gMusicBank.
- Requests that must be atomic with the player (hold/release a handle,
  change the effect setting) go through the ring: sndPause/sndResume/
  sndPostFx -> sndMsgPost; sndTick drains it.

## Left unnamed

D_801EF494/D_801EF894 (the two cue tables; which scene each belongs to is
flow's to say), D_80290414 (four unreferenced bytes), AmbSnd.unk4A (stored,
never read), SndConfig.unk2C, the ROM-address symbols of the songs and banks.
(amHandleDoneMsg's static is `firstTime` since refactor step 2, the
sample's name; sfxdata.c's streams are `sSfxStreamNNN` by sound number.)

## Requests and notes for others

- world: AmbSnd (was NodeP) and SfxSlot's members are now named; world's
  files (platform.c, landload.c, puzzle.c, worldobj.c, ...)
  were updated by the type-aware renamer.
- flow: D_801E765A is the master sound level ambSndUpdate scales by
  (vol * D_801E765A / 0x8000) and game.c hands to sndSetMasterVolume;
  D_801EF484 is gSfxReverb (game.c sets it per level).
- core (mine): D_80200168 is a thread schedEventThread stops on pre-NMI; not
  identified.
- alCopy: func_801CB2D0 (src/libaudio/copy.c) renamed to libaudio's name, which
  changes the declaration in src/libaudio/synthInternals.h and the call in
  src/libaudio/load.c (code only; their comments keep the old name). If the
  owner rules that SDK files must not change even in code, revert that row.
