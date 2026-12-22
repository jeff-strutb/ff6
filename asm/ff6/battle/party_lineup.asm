; Who fights for the party, and in which of the four places.

; @routine C2:2F2F BattleLineUpParty
; WHAT IT DOES: Puts the party in its four places and brings in each member's name, picture and row.
; HOW: Four sources. In the later tiers of the last battle ($3EE0 is 0) those still standing stay and the
; order at $0205 fills up. In the arena (battles from $23E) the one fighter is at $0208. Else it is the
; party that walks the map. Last, a battle may bring its own people (top bit of $2F49), who replace or
; join the party, may have a picture and a monster's script of their own, and are marked in $B8. A number
; with the top bit is not there yet, one with bit 6 fights for the other side ($3A40). Characters are
; looked up by number among the 16 records of 37 bytes at $1600. The character bit in $3A20 is only made
; for the first fourteen; for the rest two letters of the name land there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22F2F, $C22F2A)
BattleLineUpParty:
    php
    rep #$10
    stz.b states_to_set_1
    stz.b act_targets
    lda.w not_last_battle
    bne .L5
    ldx.w #$0000
.L1:
    lda.b #$FF
    sta.w place_record,x
    cmp.w battler_character,x
    bne .L4
    ldy.w #$0000
.L2:
    lda.w menu_answer,y
    cmp.b #$FF
    beq .L3
    xba
    lda.b #$FF
    sta.w menu_answer,y
    lda.b #$25
    jsr.w BattleMultiplyBytes
    tay
    lda.w character_number,y
    sta.w battler_character,x
    bra .L4
.L3:
    iny
    cpy.w #$000C
    bcc .L2
.L4:
    inx
    inx
    cpx.w #$0008
    bcc .L1
    bra .L11
.L5:
    ldx.w first_battle
    cpx.w #$023E
    bcc .L6
    lda.w colosseum_fighter
    sta.w battler_character
    lda.b #$01
    tsb.b act_targets
    dec.w colosseum_match
    bra .L11
.L6:
    ldy.w #$000F
.L7:
    lda.w character_flags,y
    sta.b states_to_set_2
    and.b #$07
    cmp.w party_number
    bne .L8
    phy
    inc.b states_to_set_1
    tdc
    lda.b states_to_set_2
    and.b #$18
    lsr a
    lsr a
    tax
    jsr.w BattleFindCharacterRecord
    sta.w battler_character,x
    ply
.L8:
    dey
    bpl .L7
    lda.w battler_joined_marks
    bit.b #$08
    bne .L9
    lda.w formation_record+7
    inc a
    bne .L9
    lda.b states_to_set_1
    cmp.b #$04
    bcc .L10
.L9:
    lda.b #$01
    trb.w battle_request_flags
.L10:
    lda.b #$01
    bit.w battle_request_flags
    beq .L11
    lda.b #$0A
    sta.w battle_guest_record
    lda.b #$80
    tsb.w battle_options
.L11:
    lda.w battle_options
    bpl .L19
    lda.w battle_guest_record
    xba
    lda.b #$18
    jsr.w BattleMultiplyBytes
    tax
    lda.l party_battle_records,x
    bpl .L13
    ldy.w #$0006
.L12:
    lda.b #$FF
    sta.w battler_character,y
    dey
    dey
    bpl .L12
.L13:
    ldy.w #$0004
.L14:
    phy
    lda.l party_battle_records+4,x
    cmp.b #$FF
    beq .L18
    and.b #$3F
    ldy.w #$0006
.L15:
    cmp.w battler_character,y
    beq .L17
    dey
    dey
    bpl .L15
.L16:
    iny
    iny
    lda.w battler_character,y
    inc a
    beq .L17
    cpy.w #$0006
    bcc .L16
    bra .L18
.L17:
    lda.w battler_bit,y
    tsb.b act_targets
    rep #$20
    lda.l party_battle_records+4,x
    sta.w battler_character,y
    sep #$20
    lda.b #$01
    xba
    lda.l party_battle_records+6,x
    cmp.b #$FF
    beq .L18
    jsr.w BattleFindMonsterScripts
.L18:
    ply
    inx
    inx
    inx
    inx
    inx
    dey
    bne .L14
.L19:
    ldx.w #$0006
.L20:
    lda.w battler_character,x
    cmp.b #$FF
    beq .L28
    asl a
    bcs .L21
    inc.w fighter_marks,x
.L21:
    asl a
    bcc .L22
    pha
    lda.w battler_bit,x
    tsb.w party_as_enemies
    pla
.L22:
    lsr a
    lsr a
    sta.w battler_character,x
    ldy.w #$000F
.L23:
    phy
    pha
    lda.w character_flags,y
    and.b #$20
    sta.b states_to_set_2
    jsr.w BattleFindCharacterRecord
    cmp.b 1,s
    bne .L27
    phx
    pha
    lda.b states_to_set_2
    sta.w fighter_marks_2,x
    lda.w place_record,x
    pha
    lda.b 6,s
    sta.w place_record,x
    tdc
    txa
    asl a
    asl a
    asl a
    asl a
    tax
    pla
    cmp.b #$FF
    bne .L24
    lda.w character_sprite,y
.L24:
    sta.w party_display_records,x
    tdc
    pla
    sta.w party_display_records+24,x
    cmp.b #$0E
    rep #$20
    pha
    lda.w character_name,y
    sta.w party_display_records+1,x
    lda.w character_name+2,y
    sta.w party_display_records+3,x
    lda.w character_name+4,y
    sta.w party_display_records+5,x
    plx
    bcs .L26
    tdc
    sec
.L25:
    rol a
    dex
    bpl .L25
.L26:
    plx
    sta.w member_character_bit,x
    tya
    sta.w member_record,x
    sep #$20
.L27:
    pla
    ply
    dey
    bpl .L23
.L28:
    dex
    dex
    bmi .L29
    jmp.w .L20
.L29:
    plp
    rts

; @routine C2:30DC BattleFindCharacterRecord
; WHAT IT DOES: Finds a character's saved record and says who is in it.
; HOW: Its number times 37.
; WAITS: no.
; Entry: the record's number, 0 to 15. Exit: the character's number, and the offset from $1600 in Y.
    %at($C230DC, $C230D7)
BattleFindCharacterRecord:
    tya
    xba
    lda.b #$25
    jsr.w BattleMultiplyBytes
    tay
    lda.w character_number,y
    rts
