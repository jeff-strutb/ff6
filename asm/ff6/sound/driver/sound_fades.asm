; sound_fades.asm: the volumes, the pan and the tempo and pitch ratios the
; S-CPU sets, at once or as a fade.
;
; Each is a word in 1/256 with a step and a time. The two bytes of a command
; are the time and the target; time 0 sets the target at once.

org !AT_SetVolumes

; @routine SPC:0C6A SetVolumes
; WHAT IT DOES: Commands $80 to $82: sets or fades the volume of the music and the
; effects together, of the music, or of the effects.
; HOW: The command itself counts the volumes to do: $80 is made $81 and runs to $83,
; two rounds; $81 and $82 run one, $82 from the effects' words on. A fade of the music
; to 0 is noted in zSoundFlags, so the S-CPU can follow it in port 3; the carry that
; says so is cleared by a CLRC that hides in the operand of a MOV.
; WAITS: no.
; Entry: zCommand, zParam1 the time, zParam2 the volume. Exit: nothing kept.
SetVolumes:
    mov.b a,!zCommand
    cmp a,#$82
    bcs .not_silence
    mov.b y,!zParam2
    bne .not_silence
    setc
    db !MOV_Y_IMMEDIATE
    ; (hidden in the operand above)
.not_silence:
    clrc
    mov1 !zSoundFlags.3,c
    mov x,#$00
    bbc !zCommand.0,.not_music
    inc a
    bra .rounds
.not_music:
    bbc !zCommand.1,.both
    inc a
    mov x,#$02
    bra .rounds
.both:
    inc.b !zCommand
    clrc
    adc a,#$03
.rounds:
    mov.b !zTemp,a
.next_volume:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zMusicVolumeFadeTime+x,a
    bne .fade
    mov.b !zMusicVolume+1+x,y
    mov.b !zMusicVolume+x,a
    mov.b !zMusicVolumeStep+1+x,a
    mov.b !zMusicVolumeStep+x,a
    bra .round_done
.fade:
    mov a,y
    setc
    sbc.b a,!zMusicVolume+1+x
    beq .set
    push x
    call FadeStep
    pop x
    mov.b !zMusicVolumeStep+x,a
    mov.b !zMusicVolumeStep+1+x,y
    mov a,#$00
    mov.b !zMusicVolume+x,a
.round_done:
    inc.b !zCommand
    cmp !zCommand,!zTemp
    beq .done
    inc x
    inc x
    bra .next_volume
.done:
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:0CC5 FadeStep
; WHAT IT DOES: Works out what a fade has to add each tick to cover its way in its
; time. Every fade of the driver uses it.
; HOW: The distance divided by zParam1, eight bits before and eight behind the point,
; negated for a way down.
; WAITS: no.
; Entry: A the distance as a subtraction leaves it, C set when the way is up; zParam1
; the time, not 0. Exit: YA the step, also in zMath.
FadeStep:
    push p
    bcs .up
    eor a,#$FF
    inc a
.up:
    mov.b x,!zParam1
    mov y,#$00
    div ya,x
    mov.b !zMath+1,a
    mov a,#$00
    div ya,x
    mov.b !zMath,a
    pop p
    bcs .done
    eor !zMath,#$FF
    eor !zMath+1,#$FF
    incw !zMath
.done:
    movw ya,!zMath
    ret

; @routine SPC:0CE5 SetEffectPan
; WHAT IT DOES: Command $83: sets or fades where the effects stand between left and
; right, for an effect that follows something on the screen.
; HOW: At once with time 0 or when it is there already, else by FadeStep.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the pan. Exit: nothing kept.
SetEffectPan:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zEffectPanFadeTime,a
    bne .fade
    mov.b !zEffectPan+1,y
    mov.b !zEffectPan,a
    mov.b !zEffectPanStep+1,a
    mov.b !zEffectPanStep,a
    bra .done
.fade:
    mov a,y
    setc
    sbc.b a,!zEffectPan+1
    beq .set
    call FadeStep
    movw !zEffectPanStep,ya
    mov !zEffectPan,#$00
.done:
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:0D09 SetTempoScale
; WHAT IT DOES: Command $84: speeds the music up or slows it down, at once or bit by
; bit.
; HOW: As SetEffectPan, but the way is measured with the top bit turned round, from $80
; (half) through 0 (as written) to $7F (nearly double). It marks the pitches as
; changed, which they are not.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
SetTempoScale:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zTempoScaleFadeTime,a
    bne .fade
    mov.b !zTempoScale+1,y
    mov.b !zTempoScale,a
    mov.b !zTempoScaleStep+1,a
    mov.b !zTempoScaleStep,a
    bra .done
.fade:
    mov !zParam,!zTempoScale+1
    eor !zParam,#$80
    mov a,y
    eor a,#$80
    setc
    sbc.b a,!zParam
    beq .set
    call FadeStep
    movw !zTempoScaleStep,ya
    mov !zTempoScale,#$00
.done:
    mov !zPitchChanged,#$FF
    ret

; @routine SPC:0D35 SetPitchScale
; WHAT IT DOES: Command $85: raises or lowers the pitch of all the music, at once or
; bit by bit.
; HOW: As SetTempoScale.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
SetPitchScale:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zPitchScaleFadeTime,a
    bne .fade
    mov.b !zPitchScale+1,y
    mov.b !zPitchScale,a
    mov.b !zPitchScaleStep+1,a
    mov.b !zPitchScaleStep,a
    bra .done
.fade:
    mov !zParam,!zPitchScale+1
    eor !zParam,#$80
    mov a,y
    eor a,#$80
    setc
    sbc.b a,!zParam
    beq .set
    call FadeStep
    movw !zPitchScaleStep,ya
    mov !zPitchScale,#$00
.done:
    mov !zPitchChanged,#$FF
    ret

org !AT_StepSoundFades

; @routine SPC:1138 StepSoundFades
; WHAT IT DOES: One step of every fade the S-CPU has started.
; HOW: Each with time left adds its step, and marks its voices when the high byte
; changes: the music's voices or the effects'. Once an effect volume fade has ended at
; 0 the effects are stopped as by command $F2 and the volume set back to $FF for the
; next one. The tempo ratio needs no mark.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StepSoundFades:
    mov.b a,!zMusicVolumeFadeTime
    beq .effect_volume
    dec.b !zMusicVolumeFadeTime
    movw ya,!zMusicVolumeStep
    addw ya,!zMusicVolume
    cmp.b y,!zMusicVolume+1
    movw !zMusicVolume,ya
    beq .effect_volume
    or !zVolumeChanged,!zMusicVoices
.effect_volume:
    mov.b a,!zEffectVolumeFadeTime
    beq .effect_pan
    movw ya,!zEffectVolumeStep
    addw ya,!zEffectVolume
    cmp.b y,!zEffectVolume+1
    movw !zEffectVolume,ya
    beq .count_effect_volume
    or !zVolumeChanged,!zEffectVoices
.count_effect_volume:
    dec.b !zEffectVolumeFadeTime
    bne .effect_pan
    mov a,y
    bne .effect_pan
    mov !zEffectVolume+1,#$FF
    mov !zCommand,#$F2
    call StopSounds
.effect_pan:
    mov.b a,!zEffectPanFadeTime
    beq .tempo_scale
    dec.b !zEffectPanFadeTime
    movw ya,!zEffectPanStep
    addw ya,!zEffectPan
    cmp.b y,!zEffectPan+1
    movw !zEffectPan,ya
    beq .tempo_scale
    or !zVolumeChanged,!zEffectVoices
.tempo_scale:
    mov.b a,!zTempoScaleFadeTime
    beq .pitch_scale
    dec.b !zTempoScaleFadeTime
    movw ya,!zTempoScaleStep
    addw ya,!zTempoScale
    movw !zTempoScale,ya
.pitch_scale:
    mov.b a,!zPitchScaleFadeTime
    beq .done
    dec.b !zPitchScaleFadeTime
    movw ya,!zPitchScaleStep
    addw ya,!zPitchScale
    cmp.b y,!zPitchScale+1
    movw !zPitchScale,ya
    beq .done
    or !zPitchChanged,!zMusicVoices
.done:
    ret
