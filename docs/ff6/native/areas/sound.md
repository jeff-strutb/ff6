# Sound

Record: `src/ff6/sound/` and its `driver/`. Native: `native/ff6/src/sound/`. The synthesizer (`synth.c`), the messages
(`message.h`) and the converter (`tools/convert/sound.py`) are new.

## No native form

- `C5:0171` SoundRequestDone: hardware only: gives the caller its registers back
- `C5:0374` SoundSendSample: a transfer; the converter decodes every sample
- `C5:0640` SoundSendEffects: a transfer; the effects are always there
- `C5:06A9` SoundPortStep: a transfer
- `SPC:0648` WriteDsp: hardware only; the synthesizer has functions of its own
- `SPC:064D` ClearPorts: hardware only
- `SPC:0E38` ReceiveTransfer: a transfer
- `SPC:0E76` ReceiveTriples: a transfer
- `SPC:0EB2` ReceiveWords: a transfer
- `SPC:0EE6` ReceiveBytes: a transfer
- `SPC:0F13` SkipTransfer: a transfer
- `SPC:0F31` MoveBlocks: a transfer; it closes gaps in the sound memory
- `SPC:0F64` NextTransferWord: a transfer
- `SPC:0FA3` SetDriverMode: nothing reaches it: no request of the game holds command 0xFF
- `SPC:0FD3` NoCommand: does nothing
- `SPC:0FE8` WriteDspDirect: nothing reaches it: no request of the game holds command 0xFD
- `SPC:0FEF` WaitEchoTime: hardware only: waits while the echo's memory changes size
- `SPC:1002` SetEchoDelay: nothing reaches it but the start (no request holds command 0xFC): 80 ms, set in DriverStart
- `SPC:1015` BeginEchoDelay: as SetEchoDelay
- `SPC:1041` FinishEchoDelay: as SetEchoDelay
- `SPC:10DF` ReportLevels: nothing reaches it: only command 0xFF switches it on

## Merged

- `C5:0000` SoundDoorStart: in SoundStart
- `C5:0004` SoundDoorRequest: in SoundRequest
- `C5:0146` SoundTakeRequest: in SoundRequest
- `C5:03EA` SoundSendSong: in SoundPlaySong
- `C5:0608` SoundSongByNumber: in SoundRequest
- `SPC:05C9` ReadTrackByte: in RunTrackCommand
- `SPC:09E1` PollCommand: in sound_tick
- `SPC:0A1B` SaveAndPlaySong: in RunMessage
- `SPC:0A1E` PlaySong: in RunMessage
- `SPC:0A23` SaveAndPlaySongPart2: in RunMessage
- `SPC:0A26` PlaySongPart2: in RunMessage
- `SPC:0C54` RunControlCommand: in RunMessage
- `SPC:0CC5` FadeStep: in fade_start
- `SPC:11AF` SetTempo: in StepSongFades
- `SPC:11B8` FadeTempo: in StepSongFades
- `SPC:11D0` SetSongVolume: in StepSongFades
- `SPC:11D3` SetTrackVolume: in FadeTrackVolume
- `SPC:1205` SetEchoVolume: in StepSongFades
- `SPC:1212` FadeEchoVolume: in StepSongFades
- `SPC:1236` SetTrackPan: in FadeTrackPan
- `SPC:1271` AddTranspose: in RunTrackCommand
- `SPC:1275` SetTranspose: in RunTrackCommand
- `SPC:1279` FadeEchoFeedback: in StepSongFades
- `SPC:1456` RaiseOctave: in RunTrackCommand
- `SPC:145C` LowerOctave: in RunTrackCommand
- `SPC:1460` SetOctave: in RunTrackCommand
- `SPC:1464` EchoOn: in RunTrackCommand
- `SPC:1470` UpdateEcho: in play_step
- `SPC:147D` EchoOff: in RunTrackCommand
- `SPC:148D` NoiseOn: in RunTrackCommand
- `SPC:1499` UpdateNoise: in play_step
- `SPC:14BB` NoiseOff: in RunTrackCommand
- `SPC:14D9` PitchModOn: in RunTrackCommand
- `SPC:14E5` UpdatePitchMod: in play_step
- `SPC:14F2` PitchModOff: in RunTrackCommand
- `SPC:1538` SetAttack: in WriteEnvelope
- `SPC:1568` SetDecay: in WriteEnvelope
- `SPC:157B` SetSustainLevel: in WriteEnvelope
- `SPC:158D` SetSustainRate: in WriteEnvelope
- `SPC:15B0` IgnoreSongVolume: in RunTrackCommand
- `SPC:15CF` SlurOff: in FindNextNote
- `SPC:15F3` RollOff: in FindNextNote
- `SPC:1602` PlayEffectTrack1: in RunTrackCommand
- `SPC:1606` PlayEffectTrack2: in RunTrackCommand
- `SPC:1608` GoToEffectTrack: in RunTrackCommand
- `SPC:1616` FindEffectTrack: in PlayEffect
- `SPC:1633` PeekEffectTrack1: in FindNextNote
- `SPC:1639` PeekEffectTrack2: in FindNextNote
- `SPC:163D` PeekEffectTrack: in FindNextNote
- `SPC:164A` JumpTrack: in RunTrackCommand
- `SPC:1658` PeekJump: in FindNextNote
- `SPC:1695` PeekJumpOnPass: in FindNextNote
- `SPC:1725` PeekEndLoop: in FindNextNote
- `SPC:174B` SetNoteLength: in RunTrackCommand
- `SPC:174E` SetDetune: in RunTrackCommand
- `SPC:1752` RaiseSongMark: in RunTrackCommand
- `SPC:1755` ClearSongMark: in RunTrackCommand
- `SPC:1770` EndTrack: in RunTrackCommand

## Differences by design

- A song starts at once: the wait for its samples and its data is gone, and so is the silence it made.
- The echo is always 80 ms long and is always written.
- Samples are smoothed by a bell curve over four values, and envelopes fall evenly, not in steps. The rates, the rules for
  noise, bending and the end of a sample, and the echo's filter are the original's.
- Loops that come out differently from pass to pass are written out until they settle.
- After a request the game is answered as if the sound had carried it out already, until it has.
- The original's bugs are fixed: `docs/ff6/native/ORIGINAL_BUGS.md`. For one of them the converter corrects the data of song 72.
