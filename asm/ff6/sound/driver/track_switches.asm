; track_switches.asm: the sequence commands that switch something on or off for
; a track's voice: echo, noise, pitch modulation, slur, roll.
;
; Music and effects each have a mask. What the DSP gets is the music's, less
; the voices effects have taken, and the effects'.

org !AT_EchoOn

; @routine SPC:1464 EchoOn
; WHAT IT DOES: Sequence command $D4: gives a track echo.
; HOW: Its voice goes into its mask; falls into UpdateEcho.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EchoOn:
    cmp x,#$10
    bcs .effect
    or !zMusicEcho,!zVoiceBit
    bra UpdateEcho
.effect:
    or !zEffectEcho,!zVoiceBit

; @routine SPC:1470 UpdateEcho
; WHAT IT DOES: Works out which voices have echo.
; HOW: The music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zEchoOn.
UpdateEcho:
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    eor a,#$FF
    and.b a,!zMusicEcho
    or.b a,!zEffectEcho
    mov.b !zEchoOn,a
    ret

; @routine SPC:147D EchoOff
; WHAT IT DOES: Sequence command $D5: takes a track's echo away.
; HOW: Its voice leaves its mask; then UpdateEcho.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EchoOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicEcho,a
    bra UpdateEcho
.effect:
    tclr !zEffectEcho,a
    bra UpdateEcho

; @routine SPC:148D NoiseOn
; WHAT IT DOES: Sequence command $D0: makes a track play noise instead of its sample.
; HOW: Its voice goes into its mask; falls into UpdateNoise.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
NoiseOn:
    cmp x,#$10
    bcs .effect
    or !zMusicNoise,!zVoiceBit
    bra UpdateNoise
.effect:
    or !zEffectNoise,!zVoiceBit

; @routine SPC:1499 UpdateNoise
; WHAT IT DOES: Works out which voices play noise, and how high it is.
; HOW: The DSP has one noise frequency: the effects' while one of them plays noise,
; else the song's. Voice 0 is dropped from the effects' mask, which none of them can
; be.
; WAITS: no.
; Entry: nothing. Exit: X kept, zNoiseOn, zDspFlags.
UpdateNoise:
    mov !zTemp,!zEffectNoise
    clr1 !zTemp.0
    mov.b a,!zDspFlags
    and a,#$E0
    mov.b y,!zEffectNoise
    bne .music_frequency
    or.b a,!zMusicNoiseClock
    bra .store_flags
.music_frequency:
    or.b a,!zEffectNoiseClock
.store_flags:
    mov.b !zDspFlags,a
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    eor a,#$FF
    and.b a,!zMusicNoise
    or.b a,!zTemp
    mov.b !zNoiseOn,a
    ret

; @routine SPC:14BB NoiseOff
; WHAT IT DOES: Sequence command $D1: makes a track play its sample again.
; HOW: Its voice leaves its mask; then UpdateNoise.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
NoiseOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicNoise,a
    bra UpdateNoise
.effect:
    tclr !zEffectNoise,a
    bra UpdateNoise

; @routine SPC:14CB SetNoiseFrequency
; WHAT IT DOES: Sequence command $CF: sets how high the noise is.
; HOW: One frequency for the song and one for the effects; then UpdateNoise.
; WAITS: no.
; Entry: X the track, A the frequency, 0 to 31. Exit: X kept.
SetNoiseFrequency:
    and a,#$1F
    cmp x,#$10
    bcs .effect
    mov.b !zMusicNoiseClock,a
    bra UpdateNoise
.effect:
    mov.b !zEffectNoiseClock,a
    bra UpdateNoise

; @routine SPC:14D9 PitchModOn
; WHAT IT DOES: Sequence command $D2: lets the voice below a track bend its pitch.
; HOW: Its voice goes into its mask; falls into UpdatePitchMod.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
PitchModOn:
    cmp x,#$10
    bcs .effect
    or !zMusicPitchMod,!zVoiceBit
    bra UpdatePitchMod
.effect:
    or !zEffectPitchMod,!zVoiceBit

; @routine SPC:14E5 UpdatePitchMod
; WHAT IT DOES: Works out which voices have pitch modulation.
; HOW: The music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zPitchModOn.
UpdatePitchMod:
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    eor a,#$FF
    and.b a,!zMusicPitchMod
    or.b a,!zEffectPitchMod
    mov.b !zPitchModOn,a
    ret

; @routine SPC:14F2 PitchModOff
; WHAT IT DOES: Sequence command $D3: ends a track's pitch modulation.
; HOW: Its voice leaves its mask; then UpdatePitchMod.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
PitchModOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicPitchMod,a
    bra UpdatePitchMod
.effect:
    tclr !zEffectPitchMod,a
    bra UpdatePitchMod

org !AT_IgnoreSongVolume

; @routine SPC:15B0 IgnoreSongVolume
; WHAT IT DOES: Sequence command $FB: keeps a track at its own volume when the song's
; changes.
; HOW: A mask WriteVoiceVolume looks at; the next instrument change takes it back.
; WAITS: no.
; Entry: zVoiceBit the voice. Exit: A, X and Y kept.
IgnoreSongVolume:
    or !zFullVolume,!zVoiceBit
    ret

; @routine SPC:15B4 SlurOn
; WHAT IT DOES: Sequence command $E4: starts a slur: the notes run into each other and
; only the first is struck.
; HOW: The voice goes into the slur mask, its first note not yet had, and out of the
; roll mask.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
SlurOn:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tset !zMusicSlur,a
    tclr !zMusicSlurred,a
    tclr !zMusicRoll,a
    bra .done
.effect:
    tset !zEffectSlur,a
    tclr !zEffectSlurred,a
    tclr !zEffectRoll,a
.done:
    ret

; @routine SPC:15CF SlurOff
; WHAT IT DOES: Ends a slur. FindNextNote does this when it sees sequence command $E5
; or an instrument change ahead, so that the slur's last note is let go.
; HOW: The voice leaves the slur mask.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
SlurOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicSlur,a
    bra .done
.effect:
    tclr !zEffectSlur,a
.done:
    ret

; @routine SPC:15DE RollOn
; WHAT IT DOES: Sequence command $E6: starts a roll: every note is struck while the one
; before still sounds.
; HOW: The voice goes into the roll mask and out of the slur mask.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
RollOn:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tset !zMusicRoll,a
    tclr !zMusicSlur,a
    bra .done
.effect:
    tset !zEffectRoll,a
    tclr !zEffectSlur,a
.done:
    ret

; @routine SPC:15F3 RollOff
; WHAT IT DOES: Ends a roll, as SlurOff does a slur, for sequence command $E7.
; HOW: The voice leaves the roll mask.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
RollOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicRoll,a
    bra .done
.effect:
    tclr !zEffectRoll,a
.done:
    ret
