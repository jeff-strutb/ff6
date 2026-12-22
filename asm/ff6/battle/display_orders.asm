; What the battle's logic hands the battle's picture: acts, damage numbers and calls.

; @routine C2:57C2 BattleActRecordFill
; WHAT IT DOES: Fills in who acts on whom in the record of the act to be shown.
; HOW: The record is at $A0. In its flags bit 7 says that a monster acts, bit 6 that
; nobody of the party is a target, bit 4 that bit 4 of $B0 was clear (it is always
; cleared here), and bit 1 that $3A70 and $3A8E are both set, for a blow among several.
; $A1 is the user, $A2 and $A4 the targets. Bit 1 of $BA is set when the act goes from
; one side to the other.
; WAITS: no.
; Entry: x the user. Exit: nothing.
    %at($C257C2, $C257AA)
BattleActRecordFill:
    php
    sep #$30
    stz.b act_record_flags
    txa
    lsr a
    sta.b act_record_actor
    cmp.b #$04
    bcc .L1
    ror.b act_record_flags
.L1:
    lda.b act_targets+1
    sta.b act_record_aimed+1
    sta.b act_record_hit+1
    lda.b act_targets
    sta.b act_record_aimed
    sta.b act_record_hit
    bne .L2
    lda.b #$40
    tsb.b act_record_flags
.L2:
    lda.b act_record_flags
    asl a
    bcc .L3
    eor.b #$80
.L3:
    bpl .L4
    lda.b #$02
    tsb.b act_aim_bits
.L4:
    lda.b #$10
    trb.b battle_start_marks
    bne .L5
    tsb.b act_record_flags
.L5:
    lda.w strikes_left
    beq .L6
    lda.w jump_goes_on
    beq .L6
    lda.b #$02
    tsb.b act_record_flags
    lda.b #$60
    tsb.b act_aim_bits
.L6:
    plp
    rts

; @routine C2:629B BattleOrderAddKind
; WHAT IT DOES: Puts a display order in the list, given its first byte.
; HOW: The other three bytes are at $3A29 already.
; WAITS: no.
; Entry: a the order's first byte. Exit: nothing.
    %at($C2629B, $C26283)
BattleOrderAddKind:
    sta.w display_order

; @routine C2:629E BattleOrderAdd
; WHAT IT DOES: Puts the display order at $3A28 at the end of the list.
; HOW: The list is at $2D6E and $3A72 is its length in bytes, which wraps at 256.
; WAITS: no.
; Entry: nothing. Exit: the high byte of a is the order's last byte. The low byte is as
; the caller had it, and since it is not given here it comes back 0.
    %at($C2629E, $C26286)
BattleOrderAdd:
    pha
    phx
    php
    rep #$20
    sep #$10
    ldx.w display_orders_end
    lda.w display_order
    sta.w display_script,x
    lda.w display_order+2
    sta.w display_script+2,x
    inx
    inx
    inx
    inx
    stx.w display_orders_end
    plp
    plx
    pla
    rts

; @routine C2:62BF BattleOrderAddWord
; WHAT IT DOES: Puts a display order in the list, given its first two bytes.
; HOW: Sets the accumulator to 16 bits for the call. The last two bytes are at $3A2A.
; WAITS: no.
; Entry: a the order's first two bytes. Exit: the same.
    %at($C262BF, $C262A7)
BattleOrderAddWord:
    php
    rep #$20
    jsr.w BattleOrderAddKind
    plp
    rts

; @routine C2:62EF BattleDamageTakeAndShow
; WHAT IT DOES: Lets every battler take the damage or healing that waits for him, and
; orders the numbers to be shown.
; HOW: The words at $33D0 are damage and those at $33E4 healing, $FFFF for none. Each
; battler with either is worked through; damage done to the one in $3A82 comes off
; $3A36, which stops at 0. Healing gets its top bit set; where there is no damage it is
; shown in its place, else after it as a second set of numbers. A battler in the mask at
; $3A5A shows a miss ($4000). Four numbers or fewer go as single orders, more as one
; order. In the end all the words are $FFFF.
; WAITS: no.
; Entry: the user of the act, for the routine that takes the damage. Exit: nothing.
    %at($C262EF, $C262D7)
BattleDamageTakeAndShow:
    phx
    phy
    stz.b battle_scratch_2
    stz.b battle_scratch_3
    ldy.b #$12
.L1:
    lda.w damage_waiting,y
    cmp.w healing_waiting,y
    bne .L2
    inc a
    beq .L5
.L2:
    lda.w battler_bit,y
    trb.w targets_missed
    jsr.w BattleApplyDamage
    cpy.w golem_shields
    bne .L4
    lda.w damage_waiting,y
    inc a
    beq .L4
    sec
    lda.w golem_hit_points
    sbc.w damage_waiting,y
    bcs .L3
    tdc
.L3:
    sta.w golem_hit_points
.L4:
    lda.w healing_waiting,y
    inc a
    beq .L5
    dec a
    ora.w #$8000
    sta.w healing_waiting,y
    inc.b battle_scratch_3
    lda.w damage_waiting,y
    inc a
    bne .L5
    dec.b battle_scratch_3
    lda.w healing_waiting,y
    sta.w damage_waiting,y
    tdc
    dec a
    sta.w healing_waiting,y
.L5:
    lda.w battler_bit,y
    bit.w targets_missed
    beq .L6
    lda.w #$4000
    sta.w damage_waiting,y
.L6:
    lda.w damage_waiting,y
    inc a
    beq .L7
    inc.b battle_scratch_2
.L7:
    dey
    dey
    bpl .L1
    ldy.b battle_scratch_2
    cpy.b #$05
    jsr.w BattleOrderFewNumbers
    jsr.w BattleOrderManyNumbers
    lda.b battle_scratch_3
    beq .L10
    ldx.b #$12
    ldy.b #$00
.L8:
    lda.w healing_waiting,x
    sta.w damage_waiting,x
    inc a
    beq .L9
    iny
.L9:
    dex
    dex
    bpl .L8
    cpy.b #$05
    jsr.w BattleOrderFewNumbers
    jsr.w BattleOrderManyNumbers
.L10:
    tdc
    dec a
    ldx.b #$12
.L11:
    sta.w healing_waiting,x
    sta.w damage_waiting,x
    dex
    dex
    bpl .L11
    ply
    plx
    rts

; @routine C2:6398 BattleOrderFewNumbers
; WHAT IT DOES: Orders the damage numbers one by one, when there are few.
; HOW: Order $0B with the battler's place, and the number behind it.
; WAITS: no.
; Entry: c set if there are five or more, which does nothing here. Exit: the same.
    %at($C26398, $C26380)
BattleOrderFewNumbers:
    bcs .L3
    ldx.b #$12
.L1:
    lda.w damage_waiting,x
    inc a
    beq .L2
    dec a
    sta.w display_order+2
    txa
    lsr a
    xba
    ora.w #$000B
    jsr.w BattleOrderAddKind
.L2:
    dex
    dex
    bpl .L1
.L3:
    rts

; @routine C2:63B4 BattleOrderManyNumbers
; WHAT IT DOES: Orders all the damage numbers at once, when there are many.
; HOW: Order 3, then the ten words from $33D0 are copied to the next set of 20 bytes at
; $2BCE; $3A34 counts the sets.
; WAITS: no.
; Entry: c clear if there are four or fewer, which does nothing here. Exit: nothing.
    %at($C263B4, $C2639C)
BattleOrderManyNumbers:
    bcc .L1
    php
    sep #$20
    lda.b #$03
    jsr.w BattleOrderAddKind
    lda.w number_set_count
    inc.w number_set_count
    xba
    lda.b #$14
    jsr.w BattleMultiplyBytes
    rep #$31
    adc.w #$2BCE
    tay
    ldx.w #$33D0
    lda.w #$0013
    mvn $7E,$7E
    plp
.L1:
    rts

; @routine C2:63DB BattleActRecordAdd
; WHAT IT DOES: Puts the act record at $A0 at the end of the records to be shown.
; HOW: 16 bytes to $2C6E plus $3A32, which goes up by 16 and wraps at 256.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C263DB, $C263C3)
BattleActRecordAdd:
    phx
    phy
    php
    sep #$20
    tdc
    lda.w act_records_end
    pha
    rep #$31
    adc.w #$2C6E
    tay
    ldx.w #$00A0
    lda.w #$000F
    mvn $7E,$7E
    sep #$30
    pla
    adc.b #$10
    sta.w act_records_end
    plp
    ply
    plx
    rts

; @routine C2:6400 BattleActRecordClear
; WHAT IT DOES: Empties the act record.
; HOW: The 16 bytes from $A0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26400, $C263E8)
BattleActRecordClear:
    phx
    php
    rep #$20
    ldx.b #$06
.L1:
    stz.b act_record_flags,x
    stz.b act_record_covered,x
    dex
    dex
    bpl .L1
    plp
    plx
    rts

; @routine C2:6411 BattleDisplayCall
; WHAT IT DOES: Has the display code of bank C1 do one of its services.
; HOW: Goes through the door at C1:0000 with 16-bit index registers. Service 2 is left
; out while bit 7 of $B1 is set.
; WAITS: as the service does.
; Entry: a the service. Exit: a what the service hands back.
    %at($C26411, $C263F9)
BattleDisplayCall:
    phx
    phy
    php
    sep #$20
    rep #$11
    pha
    tdc
    pla
    cmp.b #$02
    bne .L1
    lda.b battle_marks
    bmi .L2
    lda.b #$02
.L1:
    jsl BattleGfxRequest
.L2:
    plp
    ply
    plx
    rts

; @routine C2:642D BattleActOrderShow
; WHAT IT DOES: Orders display act $14 for the targets, with the act's number.
; HOW: The targets from $B8 are the order's last two bytes, $B6 its second.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2642D, $C26415)
BattleActOrderShow:
    rep #$20
    lda.b act_targets
    sta.w display_order+2
    sep #$20
    lda.b act_shown_number
    xba
    lda.b #$14
    jmp.w BattleOrderAddWord
