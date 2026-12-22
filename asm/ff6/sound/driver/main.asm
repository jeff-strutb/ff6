; main.asm: the driver's start, its endless loop, and the clocks that turn
; timer ticks into music and effect ticks.

org !AT_DriverStart

; @routine SPC:0200 DriverStart
; WHAT IT DOES: Starts the sound driver once the S-CPU has uploaded it: clears its
; memory, silences the DSP, starts the timers, and goes to work.
; HOW: Zero page $00 to $EF to 0, and no song playing or kept (zSavedSong and zSong
; together count down from 0 to $FFFF). Main and echo volumes, pitch modulation, noise
; and echo switches to 0, the sample directory to its page, every voice's gain to a
; fixed $A0 (the envelopes do the work). Timer 0 runs at 4.875 ms, timer 1 at 16 ms for
; the echo delay. The echo buffer is set to delay 5 before the main volume goes up to
; $3F. Falls into MainLoop.
; WAITS: for the echo buffer to turn over (SetEchoDelay).
; Entry: from the console's boot program after the upload. Exit: never.
DriverStart:
    clrp
    di
    mov x,#$FF
    mov sp,x
    mov a,#$00
    mov x,a
.clear_page:
    mov (x+),a
    cmp x,#$F0
    bne .clear_page
    decw !zSavedSong
    mov a,#$00
    mov y,#!DSP_MAIN_LEFT
    call WriteDsp
    mov y,#!DSP_MAIN_RIGHT
    call WriteDsp
    mov y,#!DSP_ECHO_LEFT
    call WriteDsp
    mov y,#!DSP_ECHO_RIGHT
    call WriteDsp
    mov y,#!DSP_PITCH_MOD
    call WriteDsp
    mov y,#!DSP_NOISE
    call WriteDsp
    mov y,#!DSP_ECHO_ON
    call WriteDsp
    mov y,#!DSP_DIRECTORY
    mov a,#!SampleDirectory>>8
    call WriteDsp
    mov y,#$07
    mov x,#$A0
    ; every voice's envelope is an ADSR; its gain is fixed
.next_gain:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_gain
    mov !CONTROL,#$30
    mov !TIMER0,#$27
    mov !TIMER1,#$80
    mov !TIMER2,#$05
    mov !CONTROL,#$07
    mov !zParam1,#$05
    call SetEchoDelay
    mov a,#$3F
    mov y,#!DSP_MAIN_LEFT
    call WriteDsp
    mov y,#!DSP_MAIN_RIGHT
    call WriteDsp
    dec.b !zKeyOff
    mov !zFadeDivider,#$07
    dec.b !zEffectVolume+1

; @routine SPC:0272 MainLoop
; WHAT IT DOES: The driver's endless loop: takes the S-CPU's commands at once, and on
; every timer tick writes the DSP, answers the S-CPU, moves the sequences on and works
; out what the voices should sound like next.
; HOW: PollCommand until timer 0 has ticked. Then the shadow registers go to the DSP
; (key on, pitch modulation, noise, flags, key off; and with them echo switches,
; volumes, feedback and filter unless a mode bit holds the echo) and the key masks are
; cleared. Port 1 answers with the song's mark, port 2 with the armed jump, port 3 with
; the voices the song plays, or, while the music fades to silence, with the steps left;
; in report mode ReportLevels answers instead. While paused nothing else happens.
; Otherwise every seventh tick steps the S-CPU's fades, TickTracks runs the sequences,
; and UpdateVoice each music voice that sounds and is not taken by an effect, then each
; effect voice. The changed marks are dropped at the end, also for voices nobody worked
; out. The choice for port 3 hides a two-byte instruction in the operand of another,
; whose stray read of $ADEB does nothing.
; WAITS: for timer 0.
; Entry: jumped to with the stack empty, also by a command that starts the song or
; pauses. Exit: never.
MainLoop:
    call PollCommand
    mov.b y,!COUNTER0
    beq MainLoop
    bbs !zSoundFlags.2,.keys_only
    bbc !zModeFlags.6,.all_registers
.keys_only:
    mov y,#$05
    bra .next_register
.all_registers:
    mov y,#$11
    ; the last pair of the two tables first
.next_register:
    mov.w a,DspShadowRegisters-1+y
    mov.b !DSP_ADDRESS,a
    mov.w a,DspShadowSources-1+y
    mov x,a
    mov a,(x)
    mov.b !DSP_DATA,a
    dbnz y,.next_register
    mov.b !zKeyOff,y
    mov.b !zKeyOn,y
    bbs !zModeFlags.7,.report
    bbs !zSoundFlags.3,.show_fade
    mov.b y,!zMusicVoices
    db !MOV_A_FROM_MEMORY
    ; the music fades to silence: the steps left (hidden in the operand above)
.show_fade:
    mov.b y,!zMusicVolumeFadeTime
    mov.b a,!zJumpArmed
    movw !PORT2,ya
    mov.b y,!zSongMark
    mov a,#$00
    movw !PORT0,ya
    bra .answered
.report:
    call ReportLevels
    ; nothing more while paused
.answered:
    movw ya,!zPausedMusic
    bne .tick_done
    dec.b !zFadeDivider
    bne .fades_done
    mov !zFadeDivider,#$07
    call StepSoundFades
.fades_done:
    call TickTracks
    mov x,#$00
    mov !zVoiceBit,#$01
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    eor a,#$FF
    and.b a,!zMusicVoices
    and.b a,!zMusicStarted
    mov.b !zVoiceQueue,a
    bra .take_music_voice
    ; music voices that sound and that no effect has
.update_music_voice:
    mov.b !zTrack,x
    call UpdateVoice
.next_music_voice:
    inc x
    inc x
    asl.b !zVoiceBit
.take_music_voice:
    lsr.b !zVoiceQueue
    bcs .update_music_voice
    bne .next_music_voice
    mov x,#$1E
    mov !zVoiceBit,#$80
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    mov.b !zVoiceQueue,a
    bra .take_effect_voice
    ; then every effect voice from the top down
.update_effect_voice:
    mov.b !zTrack,x
    call UpdateVoice
.next_effect_voice:
    dec x
    dec x
    lsr.b !zVoiceBit
.take_effect_voice:
    asl.b !zVoiceQueue
    bcs .update_effect_voice
    bne .next_effect_voice
.tick_done:
    mov a,#$00
    mov y,a
    movw !zVolumeChanged,ya
    jmp MainLoop

; @routine SPC:0308 TickTracks
; WHAT IT DOES: Turns one timer tick into music and effect ticks: the song runs at its
; own tempo, the effects at a fixed one.
; HOW: The song's tempo, scaled by the S-CPU's ratio, is added to zMusicClock and a
; carry is a music tick. A ratio below $80 speeds up by twice the ratio's part of the
; tempo, held at $FF; $80 and up slows down to the ratio's part, at least 1; 0 leaves
; the tempo alone. Fast forward ticks every time. A music tick runs every music track,
; then the song's fades, then looks for a command. Then $78 is added to zEffectClock
; the same way for tracks 12 to 15, the only ones the effects use. A tick counts the
; track's wait down: at 0 StepTrack reads on; at 2 the note is keyed off, unless held
; for a tie, slur or roll or, for the music, taken by an effect. The table of the two
; hold masks is indexed through an INC Y that hides in the operand of a MOV.
; WAITS: no.
; Entry: nothing. Exit: true when a command in between restarted MainLoop.
TickTracks:
    bbs !zModeFlags.5,.music_tick
    mov.b a,!zTempo+1
    mov.b y,!zTempoScale+1
    beq .add_tempo
    mul ya
    mov a,y
    bbs !zTempoScale+1.7,.slower
    asl a
    clrc
    adc.b a,!zTempo+1
    bcc .add_tempo
    mov a,#$FF
    bra .add_tempo
    ; half speed and below: at least 1
.slower:
    bne .add_tempo
    inc a
.add_tempo:
    clrc
    adc.b a,!zMusicClock
    mov.b !zMusicClock,a
    bcc .effect_clock
.music_tick:
    mov x,#$00
    mov !zVoiceBit,#$01
    mov !zVoiceQueue,!zMusicVoices
    bra .take_track
    ; one track's tick
.tick_track:
    mov.b !zTrack,x
    dec.b !zTrackWait+x
    bne .still_waiting
    call StepTrack
    bra .step_fades
.still_waiting:
    mov y,#$00
    cmp x,#$10
    bcs .look_at_hold
    db !MOV_A_IMMEDIATE
    ; Y picks the mask of music or effects (the INC Y is hidden in the operand above)
.look_at_hold:
    inc y
    mov a,#$02
    cbne !zTrackWait+x,.step_fades
    mov.w a,!zMusicHold+y
    and.b a,!zVoiceBit
    bne .step_fades
    mov a,y
    bne .key_off
    mov.b a,!zVoiceBit
    tclr !zMusicStarted,a
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    and.b a,!zVoiceBit
    bne .step_fades
.key_off:
    or !zKeyOff,!zVoiceBit
.step_fades:
    call StepTrackFades
.next_track:
    inc x
    inc x
    asl.b !zVoiceBit
.take_track:
    lsr.b !zVoiceQueue
    bcs .tick_track
    bne .next_track
    cmp x,#$18
    bcs .done
    call StepSongFades
    call PollCommand
    ; effect ticks at a tempo of their own
.effect_clock:
    mov a,#$78
    clrc
    adc.b a,!zEffectClock
    mov.b !zEffectClock,a
    bcc .done
    mov x,#$18
    mov !zVoiceBit,#$10
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    xcn a
    mov.b !zVoiceQueue,a
    bra .take_track
.done:
    ret
