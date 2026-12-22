; Sending the game's effects again after a long song, and the step that every transfer is made of.

; @routine C5:0640 SoundSendEffects
; WHAT IT DOES: Sends the sequences of the game's effects to the sound program once more, after a song
; that was so long that it was loaded over them.
; HOW: Command $FE makes the sound program ready to receive; then one block to $2C00, two bytes a
; step, from C5:205E with its length in front, and the end mark in ports 0 and 1. Clears the note
; at $13F3 that the effects are gone.
; WAITS: for the sound program after every step, without a limit; at the end at most $400 looks.
; Entry: nothing. Exit: nothing.
    %at($C50640, $C50640)
SoundSendEffects:
    sep #$20
    lda.b #$FE
.L1:
    sta.w APUIO0
    cmp.w APUIO0
    bne .L1
    inc a
    and.b #$7F
    xba
    ldx.w #$2C00
    stx.w APUIO2
    lda.b #$02
    sta.w APUIO1
    xba
    sta.w APUIO0
.L2:
    cmp.w APUIO0
    bne .L2
    inc a
    and.b #$7F
    sta.b sound_port_count
    lda.l sound_effects_length
    sta.b sound_length_scratch
    lda.l sound_effects_length+1
    sta.b sound_length_scratch+1
    ldx.w #$0000
.L3:
    lda.l sound_effects_data,x
    sta.w APUIO2
    lda.l sound_effects_data+1,x
    sta.w APUIO3
    inx
    inx
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    cpx.b sound_length_scratch
    bne .L3
    lda.b #$F0
    ldx.w #$0400
    sta.w APUIO1
    sta.w APUIO0
.L4:
    cmp.w APUIO0
    beq .L5
    dex
    bne .L4
.L5:
    stz.b sound_effects_gone
    rts

; @routine C5:06A9 SoundPortStep
; WHAT IT DOES: One step of a transfer: tells the sound program that the other ports are filled, and waits
; until it has taken them.
; HOW: Puts the count in port 0 and waits for it to come back. The next count stays below $80, so
; that it is never taken for the end mark $F0; the first one after that mark is $71.
; WAITS: for the sound program's answer, without a limit.
; Entry: A the count. Exit: A the count for the next step.
    %at($C506A9, $C506A9)
SoundPortStep:
    php
    sep #$20
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
    inc a
    and.b #$7F
    plp
    rts
