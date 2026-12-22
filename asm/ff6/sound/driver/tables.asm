; tables.asm: the driver's tables. The numbers and sequences are cut from the user's own
; copy of the game; the lists of routines and registers are written out.

org !AT_TransferModes

; TransferModes: the routine that takes each kind of transfer block.
TransferModes:
    dw SkipTransfer
    dw ReceiveBytes
    dw ReceiveWords
    dw ReceiveTriples
    dw SkipTransfer
    dw SkipTransfer
    dw SkipTransfer
    dw MoveBlocks

org !AT_NoteFrequencies

; NoteFrequencies: DSP pitch of the twelve semitones and of the next octave's first.
NoteFrequencies:
    incbin "NoteFrequencies.bin"

; EchoFilters: four echo filters of eight taps.
EchoFilters:
    incbin "EchoFilters.bin"

; UnusedLevels: eight bytes nothing reads.
UnusedLevels:
    incbin "UnusedLevels.bin"

; NoteLengths: the fourteen note lengths in ticks.
NoteLengths:
    incbin "NoteLengths.bin"

; SystemSounds: sequence of each system sound; 0 none.
SystemSounds:
    dw SystemSound0
    dw SystemSound1
    dw SystemSound2
    dw SystemSound3
    dw SystemSound4
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw SystemSound8
    dw SystemSound9
    dw !NOTHING
    dw !NOTHING
    dw SystemSound12
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING

; SystemSound0: sequence of system sound 0.
SystemSound0:
    incbin "SystemSound0.bin"

; SystemSound1: sequence of system sound 1.
SystemSound1:
    incbin "SystemSound1.bin"

; SystemSound2: sequence of system sound 2.
SystemSound2:
    incbin "SystemSound2.bin"

; SystemSound3: sequence of system sound 3.
SystemSound3:
    incbin "SystemSound3.bin"

; SystemSound4: sequence of system sound 4.
SystemSound4:
    incbin "SystemSound4.bin"

; SystemSound8: sequence of system sound 8.
SystemSound8:
    incbin "SystemSound8.bin"

; SystemSound9: sequence of system sound 9.
SystemSound9:
    incbin "SystemSound9.bin"

; SystemSound12: sequence of system sound 12.
SystemSound12:
    incbin "SystemSound12.bin"

; TrackCommands: the routine of each sequence command $C4 to $FF.
TrackCommands:
    dw SetTrackVolume
    dw FadeTrackVolume
    dw SetTrackPan
    dw FadeTrackPan
    dw SetSlide
    dw SetVibrato
    dw StopVibrato
    dw SetTremolo
    dw StopTremolo
    dw SetPanLoop
    dw StopPanLoop
    dw SetNoiseFrequency
    dw NoiseOn
    dw NoiseOff
    dw PitchModOn
    dw PitchModOff
    dw EchoOn
    dw EchoOff
    dw SetOctave
    dw RaiseOctave
    dw LowerOctave
    dw SetTranspose
    dw AddTranspose
    dw SetDetune
    dw SetInstrument
    dw SetAttack
    dw SetDecay
    dw SetSustainLevel
    dw SetSustainRate
    dw ResetEnvelope
    dw StartLoop
    dw EndLoop
    dw SlurOn
    dw NoCommand
    dw RollOn
    dw NoCommand
    dw SetNoteLength
    dw PlayEffectTrack1
    dw PlayEffectTrack2
    dw EndTrack
    dw EndTrack
    dw EndTrack
    dw EndTrack
    dw EndTrack
    dw SetTempo
    dw FadeTempo
    dw SetEchoVolume
    dw FadeEchoVolume
    dw SetSongVolume
    dw JumpOnPass
    dw JumpTrack
    dw FadeEchoFeedback
    dw FadeEchoFilter
    dw RaiseSongMark
    dw ClearSongMark
    dw IgnoreSongVolume
    dw JumpIfArmed
    dw EndTrack
    dw EndTrack
    dw EndTrack

; TrackCommandLengths: how many bytes follow each sequence command.
TrackCommandLengths:
    incbin "TrackCommandLengths.bin"

; SongCommands: the routine of each command $10 to $1F.
SongCommands:
    dw PlaySong
    dw PlaySongPart2
    dw NoCommand
    dw NoCommand
    dw SaveAndPlaySong
    dw SaveAndPlaySongPart2
    dw NoCommand
    dw NoCommand
    dw PlayEffect
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand

; ControlCommands: the routine of each command $80 to $8F and $F0 to $FF.
ControlCommands:
    dw SetVolumes
    dw SetVolumes
    dw SetVolumes
    dw SetEffectPan
    dw SetTempoScale
    dw SetPitchScale
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw ArmSongJump
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw StopSounds
    dw StopSounds
    dw StopSounds
    dw SetMono
    dw MuteVoices
    dw PauseSounds
    dw SetFastForward
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw SetEchoDelay
    dw WriteDspDirect
    dw ReceiveTransfer
    dw SetDriverMode

; DspShadowRegisters: the DSP registers written every timer tick; the last first.
DspShadowRegisters:
    db !DSP_KEY_ON
    db !DSP_PITCH_MOD
    db !DSP_NOISE
    db !DSP_FLAGS
    db !DSP_KEY_OFF
    db !DSP_ECHO_ON
    db !DSP_ECHO_LEFT
    db !DSP_ECHO_RIGHT
    db !DSP_ECHO_FEEDBACK
    db !DSP_ECHO_FILTER
    db !DSP_ECHO_FILTER+16
    db !DSP_ECHO_FILTER+32
    db !DSP_ECHO_FILTER+48
    db !DSP_ECHO_FILTER+64
    db !DSP_ECHO_FILTER+80
    db !DSP_ECHO_FILTER+96
    db !DSP_ECHO_FILTER+112

; DspShadowSources: the direct page byte each is written from.
DspShadowSources:
    db !zKeyOn
    db !zPitchModOn
    db !zNoiseOn
    db !zDspFlags
    db !zKeyOff
    db !zEchoOn
    db !zEchoVolume+1
    db !zEchoVolume+1
    db !zEchoFeedback+1
    db !zEchoFilter+1
    db !zEchoFilter+3
    db !zEchoFilter+5
    db !zEchoFilter+7
    db !zEchoFilter+9
    db !zEchoFilter+11
    db !zEchoFilter+13
    db !zEchoFilter+15
