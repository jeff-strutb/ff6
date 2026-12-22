; What every step of the party does by itself: poison, healing, flags and the step count.

; @routine C0:4A3F FieldStepPoisonAndHeal
; WHAT IT DOES: The hit points a step costs or gives. A member of the walking
; party who wears relic $E5 in either relic place gains a quarter of the stat
; at $161C, up to the full hit points. A poisoned one loses a thirty second
; of the full hit points, but never the last one, and the screen flashes.
; HOW: Goes through the 16 characters, 37 bytes each, and takes those who are
; in use and in the party that walks. FieldFindMostHitPoints leaves the full hit points
; with their bonus at $1E. The four words at $1E are saved and put back. The
; flash is started once for each poisoned member, which is the same as once.
; WAITS: no.
; Entry: nothing. Exit: A 0.
    %at($C04A3F, $C04A3F)
FieldStepPoisonAndHeal:
    php
    tdc
    sep #$20
    rep #$10
    ldx.b field_scratch_3
    phx
    ldx.b field_scratch_4
    phx
    ldx.b field_scratch_5
    phx
    ldx.b field_scratch_6
    phx
    ldx.b zero_word
    txy
.L1:
    lda.w character_flags,x
    and.b #$40
    beq .L7
    lda.w character_flags,x
    and.b #$07
    cmp.w party_number
    bne .L7
    lda.w character_status,y
    and.b #$C2
    bne .L4
    lda.w character_relic_1,y
    cmp.b #$E5
    beq .L2
    lda.w character_relic_2,y
    cmp.b #$E5
    bne .L4
.L2:
    jsr.w FieldFindMostHitPoints
    lda.w character_step_healing_stat,y
    lsr a
    lsr a
    rep #$21
    adc.w character_hp,y
    cmp.b field_scratch_3
    bcc .L3
    lda.b field_scratch_3
.L3:
    sta.w character_hp,y
    tdc
    sep #$20
.L4:
    lda.w character_status,y
    and.b #$04
    beq .L7
    lda.b #$0F
    sta.w mosaic_speed
    rep #$20
    lda.w #$0F00
    sta.w mosaic_count
    tdc
    sep #$20
    jsr.w FieldFindMostHitPoints
    rep #$20
    lda.b field_scratch_3
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_3
    lda.w character_hp,y
    sec
    sbc.b field_scratch_3
    beq .L5
    bcs .L6
.L5:
    lda.w #$0001
.L6:
    sta.w character_hp,y
    tdc
    sep #$20
.L7:
    rep #$21
    tya
    adc.w #$0025
    tay
    tdc
    sep #$20
    inx
    cpx.w #$0010
    beq .L8
    jmp.w .L1
.L8:
    plx
    stx.b field_scratch_6
    plx
    stx.b field_scratch_5
    plx
    stx.b field_scratch_4
    plx
    stx.b field_scratch_3
    plp
    rtl

; @routine C0:4AEC FieldStepClearPartyFlags
; WHAT IT DOES: Clears the four event flags that belong to the party that walks.
; HOW: Party 1 has the high half of $1ED8, party 2 the low half of $1ED9 and
; party 3 the high half of $1ED9. Each flag is cleared by itself, lowest bit
; first. Any other party number clears nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04AEC, $C04AEC)
FieldStepClearPartyFlags:
    lda.w party_number
    cmp.b #$01
    bne .L1
    lda.w event_flags+88
    and.b #$EF
    sta.w event_flags+88
    lda.w event_flags+88
    and.b #$DF
    sta.w event_flags+88
    lda.w event_flags+88
    and.b #$BF
    sta.w event_flags+88
    lda.w event_flags+88
    and.b #$7F
    sta.w event_flags+88
    bra .L3
.L1:
    cmp.b #$02
    bne .L2
    lda.w event_flags+89
    and.b #$FE
    sta.w event_flags+89
    lda.w event_flags+89
    and.b #$FD
    sta.w event_flags+89
    lda.w event_flags+89
    and.b #$FB
    sta.w event_flags+89
    lda.w event_flags+89
    and.b #$F7
    sta.w event_flags+89
    bra .L3
.L2:
    cmp.b #$03
    bne .L3
    lda.w event_flags+89
    and.b #$EF
    sta.w event_flags+89
    lda.w event_flags+89
    and.b #$DF
    sta.w event_flags+89
    lda.w event_flags+89
    and.b #$BF
    sta.w event_flags+89
    lda.w event_flags+89
    and.b #$7F
    sta.w event_flags+89
.L3:
    rts

; @routine C0:4B60 FieldStepCount
; WHAT IT DOES: Counts a step, up to 9,999,999.
; HOW: Adds one to the 24-bit count at $1866 unless it is $98967F already.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04B60, $C04B60)
FieldStepCount:
    lda.w party_steps
    cmp.b #$7F
    bne .L1
    lda.w party_steps+1
    cmp.b #$96
    bne .L1
    lda.w party_steps+2
    cmp.b #$98
    beq .L2
.L1:
    inc.w party_steps
    bne .L2
    inc.w party_steps+1
    bne .L2
    inc.w party_steps+2
.L2:
    rts
