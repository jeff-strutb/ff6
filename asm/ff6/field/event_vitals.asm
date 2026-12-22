; Event commands for a character's condition: status, hit points and magic points.

; @routine C0:AE2D EventClearStatus
; WHAT IT DOES: Event command $88: takes status ailments off a character.
; HOW: The status word is masked with the operand, whose clear bits are the ones to go.
; WAITS: no.
; Entry: acc goes to the character finder; the character in $EB, the mask in $EC.
; Exit: what the event loop hands back.
    %at($C0AE2D, $C0AD62)
EventClearStatus:
    jsr.w EventCharacterOffset
    cpy.w #$0250
    bcs .L1
    rep #$20
    lda.w character_status,y
    and.b event_parameters+1
    sta.w character_status,y
    tdc
    sep #$20
.L1:
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:AE47 EventSetStatus
; WHAT IT DOES: Event command $89: gives a character status ailments.
; HOW: The operand's bits are set in the status word.
; WAITS: no.
; Entry: acc goes to the character finder; the character in $EB, the bits in $EC.
; Exit: what the event loop hands back.
    %at($C0AE47, $C0AD7C)
EventSetStatus:
    jsr.w EventCharacterOffset
    cpy.w #$0250
    bcs .L1
    rep #$20
    lda.w character_status,y
    ora.b event_parameters+1
    sta.w character_status,y
    tdc
    sep #$20
.L1:
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:AE61 EventToggleStatus
; WHAT IT DOES: Event command $8A: turns a character's status ailments on or off.
; HOW: The operand's bits are turned over in the status word.
; WAITS: no.
; Entry: acc goes to the character finder; the character in $EB, the bits in $EC.
; Exit: what the event loop hands back.
    %at($C0AE61, $C0AD96)
EventToggleStatus:
    jsr.w EventCharacterOffset
    cpy.w #$0250
    bcs .L1
    rep #$20
    lda.w character_status,y
    eor.b event_parameters+1
    sta.w character_status,y
    tdc
    sep #$20
.L1:
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:AE7B EventChangeHitPoints
; WHAT IT DOES: Event command $8B: gives a character hit points or takes some.
; HOW: The operand's low seven bits pick an amount from a table of powers of two, 1 to
; 128; $7F fills them up. The top bit makes it a loss, which never kills: at least 1
; is left, unless there were none to begin with.
; WAITS: no.
; Entry: acc goes to the character finder; the character in $EB, the change in $EC.
; Exit: what the event loop hands back.
    %at($C0AE7B, $C0ADB0)
EventChangeHitPoints:
    jsr.w EventCharacterOffset
    cpy.w #$0250
    bcc .L1
    jmp.w .L7
.L1:
    jsr.w FieldFindMostHitPoints
    lda.b event_parameters+1
    and.b #$7F
    cmp.b #$7F
    beq .L6
    asl a
    tax
    lda.b event_parameters+1
    bmi .L3
    rep #$21
    lda.w character_hp,y
    adc.l event_hp_amounts,x
    cmp.b field_scratch_3
    bcc .L2
    lda.b field_scratch_3
.L2:
    sta.w character_hp,y
    tdc
    sep #$20
    bra .L7
.L3:
    rep #$20
    lda.w character_hp,y
    beq .L5
    sec
    sbc.l event_hp_amounts,x
    beq .L4
    bpl .L5
.L4:
    lda.w #$0001
.L5:
    sta.w character_hp,y
    tdc
    sep #$20
    bra .L7
.L6:
    rep #$20
    lda.b field_scratch_3
    sta.w character_hp,y
    tdc
    sep #$20
.L7:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:AEE8 FieldFindMostHitPoints
; WHAT IT DOES: Works out a character's most hit points with what the equipment adds.
; HOW: The top two bits of the maximum word are the bonus: 1 a quarter, 2 a half, 3 an
; eighth. The answer, 9999 at the most, is left in $1E.
; WAITS: no.
; Entry: character, the offset of its 37 bytes. Exit: always 0.
    %at($C0AEE8, $C0AE1D)
FieldFindMostHitPoints:
    phx
    rep #$20
    lda.w character_hp_most,y
    and.w #$3FFF
    sta.b field_scratch_3
    lsr a
    sta.b field_scratch_4
    lsr a
    sta.b field_scratch_5
    lsr a
    sta.b field_scratch_6
    tdc
    sep #$20
    lda.w character_hp_most+1,y
    and.b #$C0
    beq .L3
    cmp.b #$40
    beq .L2
    cmp.b #$80
    beq .L1
    rep #$21
    lda.b field_scratch_3
    adc.b field_scratch_6
    sta.b field_scratch_3
    tdc
    sep #$20
    bra .L3
.L1:
    rep #$21
    lda.b field_scratch_3
    adc.b field_scratch_4
    sta.b field_scratch_3
    tdc
    sep #$20
    bra .L3
.L2:
    rep #$21
    lda.b field_scratch_3
    adc.b field_scratch_5
    sta.b field_scratch_3
    tdc
    sep #$20
.L3:
    ldx.w #$270F
    cpx.b field_scratch_3
    bcs .L4
    stx.b field_scratch_3
.L4:
    plx
    rts

; @routine C0:AF3E EventChangeMagicPoints
; WHAT IT DOES: Event command $8C: gives a character magic points or takes some.
; HOW: As the command for hit points, but may leave none, and the table of amounts holds
; nothing but zeroes: only $7F, which fills them up, does anything. With the bonus of an
; eighth the finder hands back a high byte that is not zero, and the amount is then read
; from that many times 256 bytes past the table (an original bug).
; WAITS: no.
; Entry: acc goes to the character finder; the character in $EB, the change in $EC.
; Exit: what the event loop hands back.
    %at($C0AF3E, $C0AE73)
EventChangeMagicPoints:
    jsr.w EventCharacterOffset
    cpy.w #$0250
    bcc .L1
    jmp.w .L6
.L1:
    jsr.w FieldFindMostMagicPoints
    lda.b event_parameters+1
    and.b #$7F
    cmp.b #$7F
    beq .L5
    asl a
    tax
    lda.b event_parameters+1
    bmi .L3
    rep #$21
    lda.w character_mp,y
    adc.l event_mp_amounts,x
    cmp.b field_scratch_3
    bcc .L2
    lda.b field_scratch_3
.L2:
    sta.w character_mp,y
    tdc
    sep #$20
    bra .L6
.L3:
    rep #$20
    lda.w character_mp,y
    sec
    sbc.l event_mp_amounts,x
    bpl .L4
    tdc
.L4:
    sta.w character_mp,y
    tdc
    sep #$20
    bra .L6
.L5:
    rep #$20
    lda.b field_scratch_3
    sta.w character_mp,y
    tdc
    sep #$20
.L6:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:AFA3 FieldFindMostMagicPoints
; WHAT IT DOES: Works out a character's most magic points with what the equipment adds.
; HOW: As for hit points, with 999 as the most there can be. The path for the bonus of an
; eighth forgets to clear the accumulator, so it hands back the sum it worked out.
; WAITS: no.
; Entry: character, the offset of its 37 bytes.
; Exit: 0, or with the bonus of an eighth the sum before its cap; the answer is in $1E.
    %at($C0AFA3, $C0AED8)
FieldFindMostMagicPoints:
    phx
    rep #$20
    lda.w character_mp_most,y
    and.w #$3FFF
    sta.b field_scratch_3
    lsr a
    sta.b field_scratch_4
    lsr a
    sta.b field_scratch_5
    lsr a
    sta.b field_scratch_6
    tdc
    sep #$20
    lda.w character_mp_most+1,y
    and.b #$C0
    beq .L3
    cmp.b #$40
    beq .L2
    cmp.b #$80
    beq .L1
    rep #$21
    lda.b field_scratch_3
    adc.b field_scratch_6
    sta.b field_scratch_3
    sep #$20
    bra .L3
.L1:
    rep #$21
    lda.b field_scratch_3
    adc.b field_scratch_4
    sta.b field_scratch_3
    tdc
    sep #$20
    bra .L3
.L2:
    rep #$21
    lda.b field_scratch_3
    adc.b field_scratch_5
    sta.b field_scratch_3
    tdc
    sep #$20
.L3:
    ldx.w #$03E7
    cpx.b field_scratch_3
    bcs .L4
    stx.b field_scratch_3
.L4:
    plx
    rts
