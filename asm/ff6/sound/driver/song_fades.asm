; song_fades.asm: what a song sets for itself as a whole: tempo, volume and the
; echo, at once or as fades that run in music ticks.

org !AT_StepSongFades

; @routine SPC:0395 StepSongFades
; WHAT IT DOES: One music tick of the song's fades: tempo, echo volume, echo feedback,
; echo filter.
; HOW: Each with ticks left adds its step. The filter's eight taps share one count.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StepSongFades:
    mov.b a,!zTempoFadeTime
    beq .echo_volume
    dec.b !zTempoFadeTime
    movw ya,!zTempoStep
    addw ya,!zTempo
    movw !zTempo,ya
.echo_volume:
    mov.b a,!zEchoVolumeFadeTime
    beq .echo_feedback
    dec.b !zEchoVolumeFadeTime
    movw ya,!zEchoVolumeStep
    addw ya,!zEchoVolume
    movw !zEchoVolume,ya
.echo_feedback:
    mov.b a,!zEchoFeedbackFadeTime
    beq .echo_filter
    dec.b !zEchoFeedbackFadeTime
    movw ya,!zEchoFeedbackStep
    addw ya,!zEchoFeedback
    movw !zEchoFeedback,ya
.echo_filter:
    mov.b a,!zEchoFilterFadeTime
    beq .done
    dec.b !zEchoFilterFadeTime
    mov x,#$10
.next_tap:
    mov.w a,!vEchoFilterStep-1+x
    mov y,a
    mov.w a,!vEchoFilterStep-2+x
    movw !zTemp,ya
    mov.b a,!zEchoFilter-2+x
    mov.b y,!zEchoFilter-1+x
    addw ya,!zTemp
    mov.b !zEchoFilter-2+x,a
    mov.b !zEchoFilter-1+x,y
    dec x
    dec x
    bne .next_tap
.done:
    ret

org !AT_SetTempo

; @routine SPC:11AF SetTempo
; WHAT IT DOES: Sequence command $F0: sets the song's tempo.
; HOW: The high byte; a fade under way ends.
; WAITS: no.
; Entry: A the tempo. Exit: X kept.
SetTempo:
    mov.b !zTempo+1,a
    mov a,#$00
    mov.b !zTempo,a
.no_fade:
    mov.b !zTempoFadeTime,a
    ret

; @routine SPC:11B8 FadeTempo
; WHAT IT DOES: Sequence command $F1: fades the tempo to a new one.
; HOW: FadeStep's step over the ticks given. With 0 ticks SetTempo; when it is already
; the tempo, the fade is dropped.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: X kept.
FadeTempo:
    mov.b !zTempoFadeTime,a
    mov.b !zParam1,a
    call ReadTrackByte
    mov.b y,!zParam1
    beq SetTempo
    setc
    sbc.b a,!zTempo+1
    beq SetTempo_no_fade
    call FadeStep
    mov.b x,!zTrack
    movw !zTempoStep,ya
    ret

; @routine SPC:11D0 SetSongVolume
; WHAT IT DOES: Sequence command $F4: sets the volume of the whole song.
; HOW: WriteVoiceVolume scales the music voices by it, but for those that ignore it. It
; is heard from each voice's next change on.
; WAITS: no.
; Entry: A the volume. Exit: X kept.
SetSongVolume:
    mov.b !zSongVolume,a
    ret

org !AT_SetEchoVolume

; @routine SPC:1205 SetEchoVolume
; WHAT IT DOES: Sequence command $F2: sets the volume of the echo.
; HOW: Half the byte, its sign kept: the DSP's volume is signed. A fade under way ends.
; WAITS: no.
; Entry: A the volume, also in zParam. Exit: X kept.
SetEchoVolume:
    mov1 c,!zParam.7
    ror a
    mov.b !zEchoVolume+1,a
    mov a,#$00
    mov.b !zEchoVolume,a
.no_fade:
    mov.b !zEchoVolumeFadeTime,a
    ret

; @routine SPC:1212 FadeEchoVolume
; WHAT IT DOES: Sequence command $F3: fades the echo's volume to a new one.
; HOW: As FadeTempo, on signed values.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: X kept.
FadeEchoVolume:
    mov.b !zEchoVolumeFadeTime,a
    mov.b !zParam1,a
    call ReadTrackByte
    mov.b y,!zParam1
    beq SetEchoVolume
    mov1 c,!zParam.7
    ror a
    eor a,#$80
    not1 !zEchoVolume+1.7
    setc
    sbc.b a,!zEchoVolume+1
    not1 !zEchoVolume+1.7
    beq SetEchoVolume_no_fade
    call FadeStep
    mov.b x,!zTrack
    movw !zEchoVolumeStep,ya
    ret

org !AT_FadeEchoFeedback

; @routine SPC:1279 FadeEchoFeedback
; WHAT IT DOES: Sequence command $F7: sets how much of the echo comes back into it, at
; once or as a fade.
; HOW: 0 ticks sets it. The value goes to the DSP as it is, signed.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: X kept.
FadeEchoFeedback:
    mov.b !zEchoFeedbackFadeTime,a
    mov.b !zParam1,a
    call ReadTrackByte
    mov.b y,!zParam1
    beq .at_once
    eor a,#$80
    not1 !zEchoFeedback+1.7
    setc
    sbc.b a,!zEchoFeedback+1
    not1 !zEchoFeedback+1.7
    call FadeStep
    mov.b x,!zTrack
    movw !zEchoFeedbackStep,ya
    bra .done
.at_once:
    mov.b !zEchoFeedback+1,a
.done:
    ret

; @routine SPC:129B FadeEchoFilter
; WHAT IT DOES: Sequence command $F8: chooses one of the four echo filters, at once or
; as a fade from the one before.
; HOW: EchoFilters holds eight taps each. 0 ticks sets the taps' high bytes; else each
; tap gets its own step, with its fraction cleared.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: X kept.
FadeEchoFilter:
    mov.b !zEchoFilterFadeTime,a
    mov.b !zParam1,a
    call ReadTrackByte
    and a,#$03
    inc a
    asl a
    asl a
    asl a
    mov y,a
    mov x,#$10
    mov.b a,!zParam1
    beq .next_tap_at_once
.next_tap:
    mov a,#$00
    mov.b !zEchoFilter-2+x,a
    mov.b a,!zEchoFilter-1+x
    eor a,#$80
    mov.b !zTemp,a
    mov.w a,EchoFilters-1+y
    eor a,#$80
    setc
    sbc.b a,!zTemp
    push y
    push x
    call FadeStep
    pop x
    mov.w !vEchoFilterStep-2+x,a
    mov a,y
    mov.w !vEchoFilterStep-1+x,a
    pop y
    dec y
    dec x
    dec x
    bne .next_tap
    bra .done
.next_tap_at_once:
    mov.w a,EchoFilters-1+y
    mov.b !zEchoFilter-1+x,a
    dec y
    dec x
    dec x
    bne .next_tap_at_once
.done:
    mov.b x,!zTrack
    ret

org !AT_RaiseSongMark

; @routine SPC:1752 RaiseSongMark
; WHAT IT DOES: Sequence command $F9: tells the game that the song has reached a place.
; HOW: Counts zSongMark up, which MainLoop shows the S-CPU in port 1.
; WAITS: no.
; Entry: nothing. Exit: A, X and Y kept.
RaiseSongMark:
    inc.b !zSongMark
    ret

; @routine SPC:1755 ClearSongMark
; WHAT IT DOES: Sequence command $FA: sets the mark for the game back to 0.
; HOW: Zero to zSongMark.
; WAITS: no.
; Entry: nothing. Exit: A, X and Y kept.
ClearSongMark:
    mov !zSongMark,#$00
    ret
