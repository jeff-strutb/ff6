; After a won battle: experience, magic points for learning, spoils and money, and the lines about them.

; @routine C2:5D57 BattleWon
; WHAT IT DOES: Gives the party what it has won and says so, line by line.
; HOW: In the arena ($3A97) that is only the prize at $0207. Else the experience of the
; fallen monsters is shared by those standing and the money added up; the magic points
; come from a table by battle, for battles below 512, and count only once the party
; learns magic (bit 3 of $3EBC). Each member who takes part ($3A74) is seen to, twice
; for experience with the relic for it; money is doubled once however many wear its
; relic. Then the levels gained, lores, a dance, the shield whose curse broke, the
; spoils and the money. With magic points of 128 and more the morph gauge gets one too
; many, since a shift's carry is added in.
; WAITS: as the lines do.
; Entry: nothing. Exit: nothing.
    %at($C25D57, $C25D3F)
BattleWon:
    php
    jsr.w BattleTurnShowEnd
    ldx.b #$06
.L1:
    stz.w panel_ailments+1,x
    dex
    dex
    bpl .L1
    ldx.b #$0B
.L2:
    stz.w message_values,x
    dex
    bpl .L2
    lda.b #$08
    jsr.w BattleDisplayCall
    jsr.w BattleEndSettle
    lda.w colosseum_match
    beq .L3
    lda.b #$01
    sta.w item_described+3
    lda.w arena_prize
    sta.w message_values
    jsr.w BattleItemDescribe
    jsr.w BattleItemTake
    lda.b #$20
    jsr.w BattleSayLine
    plp
    rts
.L3:
    rep #$10
    tdc
    ldx.w first_battle
    cpx.w #$0200
    bcs .L4
    lda.l battle_magic_points,x
.L4:
    sta.b states_held_2+1
    stz.b battle_scratch_2
    lda.w script_variables+12
    and.b #$08
    sta.b battle_scratch_2+1
    rep #$20
    ldx.w #$000A
.L5:
    lda.w fighter_states_1+8,x
    bit.w #$00C2
    beq .L7
    lda.w battle_request_flags
    bit.w #$0002
    bne .L6
    clc
    lda.w monster_experience,x
    adc.w message_values
    sta.w message_values
    bcc .L6
    inc.w message_values+2
.L6:
    clc
    lda.w monster_money,x
    adc.w message_values+9
    sta.w message_values+9
    bcc .L7
    inc.w message_values+11
.L7:
    dex
    dex
    bpl .L5
    lda.w message_values
    sta.b scaled_product
    lda.w message_values+1
    ldx.w members_able_count
    phx
    jsr.w BattleDivide
    sta.b scaled_product_part
    stx.b scaled_product+1
    lda.b scaled_product
    plx
    jsr.w BattleDivide
    sta.w message_values
    lda.b scaled_product_part
    sta.w message_values+1
    ora.w message_values
    beq .L8
    lda.w #$0027
    jsr.w BattleSayLine
.L8:
    sep #$20
    ldy.w #$0006
.L9:
    lda.w battler_bit,y
    bit.w members_able
    beq .L15
    lda.w near_death_relics,y
    and.b #$10
    beq .L10
    tsb.b battle_scratch_2
    bne .L10
    asl.w message_values+9
    rol.w message_values+10
    rol.w message_values+11
.L10:
    lda.w battler_character,y
    cmp.b #$00
    bne .L12
    lda.b battle_scratch_2+1
    beq .L12
    tsb.b battle_scratch_2
    lda.b states_held_2+1
    asl a
    adc.w morph_time
    bcc .L11
    lda.b #$FF
.L11:
    sta.w morph_time
.L12:
    ldx.w member_record,y
    jsr.w BattleExperienceGive
    lda.w near_death_relics,y
    bit.b #$08
    beq .L13
    jsr.w BattleExperienceGive
.L13:
    lda.w battler_character,y
    cmp.b #$0C
    bcs .L15
    jsr.w BattleLearnedSpellsOf
    ldx.w member_record,y
    phy
    jsr.w BattleLearnFromGear
    lda.w character_esper,x
    bmi .L14
    jsr.w BattleLearnFromEsper
.L14:
    ply
.L15:
    dey
    dey
    bpl .L9
    lda.b battle_scratch_2+1
    and.b battle_scratch_2
    beq .L16
    lda.b states_held_2+1
    beq .L16
    sta.w message_values
    stz.w message_values+1
    stz.w message_values+2
    lda.b #$35
    jsr.w BattleSayLine
.L16:
    ldy.w #$0006
.L17:
    lda.w battler_bit,y
    bit.w members_able
    beq .L18
    lda.w battler_character,y
    jsr.w BattleLearnedSpellsOf
    ldx.w member_record,y
    tya
    lsr a
    sta.w message_values+3
    lda.b #$2E
    sta.b battle_scratch_3
    jsr.w BattleLevelsGain
    lda.w battler_character,y
    cmp.b #$0C
    bcs .L18
    jsr.w BattleLearnedSpellsTell
.L18:
    dey
    dey
    bpl .L17
    sep #$10
    tdc
    sec
    ldx.b #$02
    ldy.b #$17
.L19:
    ror a
    bcc .L20
    ror a
    dex
.L20:
    bit.w lores_seen,x
    beq .L21
    pha
    ora.w lores_known,x
    sta.w lores_known,x
    tya
    adc.b #$8B
    sta.w message_values
    lda.b #$2D
    jsr.w BattleSayLine
    pla
.L21:
    dey
    bpl .L19
    lda.w dancer_slot
    bmi .L22
    ldx.w battle_ground
    lda.l ground_dance,x
    bmi .L22
    jsr.w BattleBitInTable
    tsb.w dances_known
    bne .L22
    lda.b #$40
    jsr.w BattleSayLine
.L22:
    lda.b battle_scratch_2
    lsr a
    bcc .L23
    lda.b #$2A
    jsr.w BattleSayLine
.L23:
    ldx.b #$05
.L24:
    tdc
    dec a
    sta.b battle_scratch_2,x
    stz.b states_to_clear_2,x
    dex
    bpl .L24
    ldy.b #$0A
.L25:
    lda.w fighter_states_1+8,y
    bit.b #$C2
    beq .L29
    jsr.w BattleRandomByte
    cmp.b #$20
    rep #$30
    tdc
    ror a
    adc.w monster_number,y
    asl a
    rol a
    tax
    lda.l monster_spoils,x
    sep #$30
    cmp.b #$FF
    beq .L29
    ldx.b #$05
.L26:
    cmp.b battle_scratch_2,x
    beq .L28
    xba
    lda.b battle_scratch_2,x
    inc a
    bne .L27
    xba
    sta.b battle_scratch_2,x
    bra .L28
.L27:
    xba
    dex
    bpl .L26
.L28:
    inc.b states_to_clear_2,x
.L29:
    dey
    dey
    bpl .L25
    ldx.b #$05
.L30:
    lda.b battle_scratch_2,x
    cmp.b #$FF
    beq .L32
    sta.w message_values
    jsr.w BattleItemDescribe
    lda.b states_to_clear_2,x
    sta.w message_values+3
    sta.w item_described+3
    jsr.w BattleItemTake
    lda.b #$20
    dec.b states_to_clear_2,x
    beq .L31
    inc a
.L31:
    jsr.w BattleSayLine
.L32:
    dex
    bpl .L30
    lda.w message_values+9
    ora.w message_values+10
    ora.w message_values+11
    beq .L37
    lda.w message_values+9
    sta.w message_values+3
    lda.w message_values+10
    sta.w message_values+4
    lda.w message_values+11
    sta.w message_values+5
    lda.b #$26
    jsr.w BattleSayLine
    clc
    ldx.b #$FD
.L33:
    lda.w party_money_base,x
    adc.w money_won_base,x
    sta.w party_money_base,x
    inx
    bne .L33
    ldx.b #$02
.L34:
    lda.l money_limit,x
    cmp.w party_money,x
    beq .L36
    bcs .L37
    ldx.b #$02
.L35:
    lda.l money_limit,x
    sta.w party_money,x
    dex
    bpl .L35
.L36:
    dex
    bpl .L34
.L37:
    plp
    rts

; @routine C2:5FCA BattleEndSay
; WHAT IT DOES: Ends the battle and says a line, as when the party is beaten.
; HOW: Sets bit 0 of $3EBC and lets the last acts be shown first.
; WAITS: as the line does.
; Entry: a the line. Exit: nothing.
    %at($C25FCA, $C25FB2)
BattleEndSay:
    pha
    lda.b #$01
    tsb.w script_variables+12
    jsr.w BattleEndSettle
    pla

; @routine C2:5FD4 BattleSayLine
; WHAT IT DOES: Shows one line of battle text.
; HOW: A single order for the display, run by its service 4. Line $FF is no line.
; WAITS: as the display does.
; Entry: a the line. Exit: the high byte of y, which is 0 with 8-bit index registers.
    %at($C25FD4, $C25FBC)
BattleSayLine:
    php
    sep #$20
    cmp.b #$FF
    beq .L1
    sta.w display_script+1
    lda.b #$02
    sta.w display_script
    lda.b #$FF
    sta.w display_script+4
    lda.b #$04
    jsr.w BattleDisplayCall
.L1:
    plp
    rts

; @routine C2:6235 BattleExperienceGive
; WHAT IT DOES: Adds the experience won to a character's.
; HOW: The sum is made at $F6, held down to 15000000 and put back.
; WAITS: no.
; Entry: x the character's offset. Exit: nothing.
    %at($C26235, $C2621D)
BattleExperienceGive:
    php
    rep #$21
    lda.w message_values
    adc.w character_experience,x
    sta.b states_to_clear_2
    sep #$20
    lda.w message_values+2
    adc.w character_experience+2,x
    sta.b states_held_1
    phx
    ldx.w #$0002
.L1:
    lda.l experience_limit,x
    cmp.b states_to_clear_2,x
    beq .L3
    bcs .L4
    ldx.w #$0002
.L2:
    lda.l experience_limit,x
    sta.b states_to_clear_2,x
    dex
    bpl .L2
.L3:
    dex
    bpl .L1
.L4:
    plx
    lda.b states_held_1
    sta.w character_experience+2,x
    rep #$20
    lda.b states_to_clear_2
    sta.w character_experience,x
    plp
    rts

; @routine C2:6279 BattleItemTake
; WHAT IT DOES: Puts the item made ready at $2E72 in the bag.
; HOW: The display code's service 5, which fits it in the item list, and service 10.
; WAITS: as the services do.
; Entry: nothing. Exit: nothing.
    %at($C26279, $C26261)
BattleItemTake:
    lda.b #$05
    jsr.w BattleDisplayCall
    lda.b #$0A
    jmp.w BattleDisplayCall

; @routine C2:62C7 BattleItemsHandBack
; WHAT IT DOES: Puts back in the bag what party members had taken out and not used.
; HOW: $3A8C says for whom, a bit each, and is cleared; the item is at $32F4, $FF for
; none.
; WAITS: as the display does.
; Entry: a its high byte is only passed on, c. Exit: a what was read last; c as it came if
; nobody had anything out, else set if the last of them had no item.
    %at($C262C7, $C262AF)
BattleItemsHandBack:
    ldx.b #$06
.L1:
    lda.w battler_bit,x
    trb.w items_to_hand_back
    beq .L2
    lda.w battler_item_held,x
    cmp.b #$FF
    beq .L2
    jsr.w BattleItemDescribe
    lda.b #$01
    sta.w item_described+3
    lda.b #$05
    jsr.w BattleDisplayCall
    lda.b #$FF
    sta.w battler_item_held,x
.L2:
    dex
    dex
    bpl .L1
    rts
