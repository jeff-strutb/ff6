; effects.asm: game effects, which take up to two of the upper four voices
; from the music, and system sounds, which take one more.

org !AT_PlayEffect

; @routine SPC:0B3D PlayEffect
; WHAT IT DOES: Command $18: plays a game effect on one or two voices of its own, in
; place of the effect that played before.
; HOW: The effect's two track addresses are at EffectTracks. The second goes to the
; highest voice the last effect had, or, when none plays, to the highest voice no
; system sound has; the search looks at voices 7 and 6 and else settles for 5. The
; first goes to the next voice down. Each starts with volume $41, middle pan, octave 3,
; instrument 4, its fades off and a wait of two ticks. The voices are keyed off, those
; of the last effect stopped, and the effect's pan is the second parameter. An address
; of 0 leaves its track out; its skip steps the table index back through a DEC Y that
; hides in the operand of a MOV.
; WAITS: no.
; Entry: zParam1 the effect, zParam2 its pan. Exit: nothing kept. Ignored while paused.
PlayEffect:
    movw ya,!zPausedMusic
    beq .not_paused
    ret
.not_paused:
    mov !zPointer,!zParam1
    mov !zPointer+1,#$00
    asl.b !zPointer
    rol.b !zPointer+1
    asl.b !zPointer
    rol.b !zPointer+1
    mov a,#$00
    mov y,#!EffectTracks>>8
    addw ya,!zPointer
    movw !zPointer,ya
    mov x,#$1E
    mov !zVoiceBit,#$80
    mov.b a,!zEffectVoices
    bne .search
    mov.b a,!zSystemVoices
    eor a,#$F0
.search:
    mov.b !zTemp2,a
.look_at_voice:
    mov.b a,!zTemp2
    and.b a,!zVoiceBit
    bne .found
    lsr.b !zVoiceBit
    dec x
    dec x
    bbc !zVoiceBit.5,.look_at_voice
.found:
    mov y,#$03
    mov !zTemp2,#$00
    ; the effect's two tracks; the second first
.next_address:
    mov a,(!zPointer)+y
    beq .no_track
    mov.b !zTrackPos+1+x,a
    dec y
    mov a,(!zPointer)+y
    mov.b !zTrackPos+x,a
    or !zTemp2,!zVoiceBit
    call ResetTrack
    inc.b !zTrackWait+x
    mov a,#$41
    mov.w !vVolume+1+x,a
    mov a,#$80
    mov.w !vPan+1+x,a
    mov a,#$03
    mov.w !vOctave+x,a
    mov a,#$00
    mov.w !vVolumeFadeTime+x,a
    mov.w !vPanFadeTime+x,a
    push y
    call StopTrack
    mov a,#$04
    call SetInstrument
    pop y
    dec x
    dec x
    lsr.b !zVoiceBit
    db !MOV_A_IMMEDIATE
    ; (hidden in the operand above)
.no_track:
    dec y
    dec y
    bpl .next_address
    mov.b a,!zEffectVoices
    or.b a,!zTemp2
    tclr !zKeyOn,a
    tclr !zEffectHold,a
    tclr !zEffectSlur,a
    tclr !zEffectRoll,a
    tset !zKeyOff,a
    mov !zParam,!zEffectVoices
    mov x,#$1E
    mov !zVoiceBit,#$80
    ; the voices of the effect before
.stop_old:
    asl.b !zParam
    bcc .kept
    call StopTrack
.kept:
    dec x
    dec x
    lsr.b !zVoiceBit
    bbc !zVoiceBit.3,.stop_old
    mov.b a,!zTemp2
    mov.b !zEffectVoices,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    mov.b a,!zParam2
    mov.b !zEffectPan+1,a
    ret

; @routine SPC:0BF1 PlaySystemSound
; WHAT IT DOES: Commands $20 to $2F: plays one of the driver's own short sounds, at
; full volume in the middle whatever the volumes are set to.
; HOW: Its sequence comes from SystemSounds, 0 for none. It takes the highest of the
; upper four voices that is free, or, when none is, the highest that another system
; sound has. If effects held all four, the search would run on to voice 3 with the
; track of voice 4, an original bug that cannot happen, since an effect has two voices
; at the most. The voice is keyed off and all switches on it cleared.
; WAITS: no.
; Entry: X the command. Exit: nothing kept. Ignored while paused.
PlaySystemSound:
    movw ya,!zPausedMusic
    bne .done
    mov a,x
    and a,#$0F
    asl a
    mov y,a
    mov x,#$20
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    and a,#$F0
    mov !zVoiceBit,#$80
    cmp a,#$F0
    beq .next_system
.next_free:
    dec x
    dec x
    asl a
    bcc .found
    lsr.b !zVoiceBit
    bbc !zVoiceBit.3,.next_free
    bra .found
    ; none free: another system sound's voice
.next_system:
    dec x
    dec x
    mov.b a,!zSystemVoices
    and.b a,!zVoiceBit
    bne .found
    lsr.b !zVoiceBit
    bbc !zVoiceBit.3,.next_system
.found:
    mov.w a,SystemSounds+1+y
    beq .done
    mov.b !zTrackPos+1+x,a
    mov.w a,SystemSounds+y
    mov.b !zTrackPos+x,a
    call ResetTrack
    inc.b !zTrackWait+x
    call StopTrack
    mov.b a,!zVoiceBit
    tclr !zEffectHold,a
    tclr !zEffectSlur,a
    tclr !zEffectRoll,a
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    or !zSystemVoices,!zVoiceBit
.done:
    ret
