; The start of a battle: which party members are shown, where they stand, and the song.

; @routine C2:BD43 BattleGfxSetUpParty
; WHAT IT DOES: Works out at the start of a battle who of the party is shown and where, and
; starts the battle's song.
; HOW: $6246 is emptied to $FFFF. When bit 7 of $2F49 is set, record $2F4A at D0:FD00 gives
; background, enemies seen, song and members. Unless bit 7 of $2F4B is set the song starts:
; the record's, or the one that bits 3 to 5 of $2F4B pick at C2:BF3B, $FF for none. $2EC7
; becomes 1 for each member who has a place of his own. A member with the number $2F is not
; shown. Until here $6192 has a bit for each member who is out of sight; it is turned round
; at the end. Last come a sound order $82 and two settings of the player's: bit 6 of $1D4F,
; and for each member his bit there if bit 7 of $1D54 is set.
; WAITS: for the sound program.
; Entry: nothing. Exit: nothing.
    %at($C2BD43, $C2BCE5)
BattleGfxSetUpParty:
    lda.b #$FF
    sta.w battle_song_asked
    stz.w members_turned_round
    stz.w members_seen
    rep #$20
    tdc
    tax
    lda.w #$FFFF
.L1:
    sta.w member_places_given,x
    inx
    inx
    cpx.w #$0010
    bne .L1
    tdc
    sep #$20
    lda.w battle_options
    bpl .L3
    lda.w party_record_number
    sta.b display_scratch_10
    lda.b #$18
    sta.b display_scratch_11
    jsl BattleGfxMultiplyBytesFar
    ldx.b display_scratch_12
    lda.l party_battle_records+1,x
    cmp.b #$FF
    beq .L2
    sta.w battle_background_shown
    stz.w battle_background_shown+1
.L2:
    lda.l party_battle_records+2,x
    sta.w btlgfx_enemies_seen
    lda.l party_battle_records+3,x
    sta.w battle_song_asked
    jsr.w BattleGfxPlacePartyByRecord
.L3:
    lda.w battle_song_options
    bmi .L6
    inc.w sound_command_busy
    lda.b #$10
    sta.w sound_command
    lda.b #$FF
    sta.w sound_operand_2
    lda.w battle_song_asked
    cmp.b #$FF
    bne .L4
    lda.w battle_song_options
    and.b #$38
    lsr a
    lsr a
    lsr a
    tax
    lda.l battle_songs,x
    cmp.b #$FF
    beq .L5
.L4:
    sta.w sound_operand_1
    lda.w battle_request_flags
    and.b #$08
    bne .L5
    jsl SoundDoorRequest
.L5:
    stz.w sound_command_busy
.L6:
    tdc
    tax
    tay
    rep #$20
.L7:
    stz.w member_has_own_place,x
    lda.w member_places_given,y
    cmp.w #$FFFF
    beq .L8
    inc.w member_has_own_place,x
.L8:
    tya
    clc
    adc.w #$0004
    tay
    txa
    clc
    adc.w #$0020
    tax
    cpx.w #$0080
    bne .L7
    tdc
    sep #$20
    lda.b #$01
    sta.b display_scratch_1
    tdc
    tax
.L9:
    lda.w member_character,x
    cmp.b #$2F
    bne .L10
    lda.w members_seen
    ora.b display_scratch_1
    sta.w members_seen
.L10:
    asl.b display_scratch_1
    txa
    clc
    adc.b #$20
    tax
    cmp.b #$80
    bne .L9
    lda.w members_seen
    eor.b #$FF
    sta.w members_seen
    inc.w sound_command_busy
    lda.b #$82
    sta.w sound_command
    tdc
    sta.w sound_operand_1
    dec a
    sta.w sound_operand_2
    lda.w battle_request_flags
    and.b #$08
    bne .L11
    jsl SoundDoorRequest
.L11:
    stz.w sound_command_busy
    lda.l bank0(second_pad_members)
    and.b #$40
    sta.w config_1d4f_bit6
    lda.l bank0(config_other)
    bpl .L13
    lda.l bank0(second_pad_members)
    sta.b display_scratch_1
    tdc
    tax
.L12:
    lda.b display_scratch_1
    and.b #$01
    sta.w member_menu_sound,x
    lsr.b display_scratch_1
    inx
    cpx.w #$0004
    bne .L12
    bra .L14
.L13:
    tdc
    tax
    stx.w member_menu_sound
    stx.w member_menu_sound+2
.L14:
    rtl

; @routine C2:BE6E BattleGfxPlacePartyByRecord
; WHAT IT DOES: Places the party's members as a battle's record says, and notes who is
; turned round and who is out of sight.
; HOW: The four entries are for characters, looked for by number at $2EC6, and end at a
; number of $FF. With bit 7 of the record's first byte they are for the four places of the
; party in order. Bit 6 of the number makes the member the one turned round ($2F47, the last
; one wins), bit 7 puts him out of sight ($6192). A line from $80 on leaves a 1 in the high
; byte of A; in the second way the next member's place across, and in both ways the
; caller's choice of a song, would go wrong by it.
; WAITS: no.
; Entry: a, of which only the high byte is handed on; x, the record's offset. Exit: A as it
; is left; the high byte matters.
    %at($C2BE6E, $C2BE10)
BattleGfxPlacePartyByRecord:
    phx
    lda.l party_battle_records,x
    bmi .L8
    lda.b #$04
    sta.b display_scratch_1
.L1:
    lda.l party_battle_records+4,x
    cmp.b #$FF
    beq .L7
    and.b #$3F
    sta.b display_scratch_2
    stz.b display_scratch_3
    tdc
    tay
    lda.b #$01
    sta.b display_scratch_5
.L2:
    lda.w member_character,y
    cmp.b display_scratch_2
    bne .L5
    lda.l party_battle_records+4,x
    and.b #$40
    beq .L3
    lda.b display_scratch_5
    sta.w members_turned_round
.L3:
    lda.l party_battle_records+4,x
    bpl .L4
    lda.b display_scratch_5
    ora.w members_seen
    sta.w members_seen
.L4:
    lda.b display_scratch_3
    asl a
    asl a
    tay
    lda.l party_battle_records+7,x
    cmp.b #$FF
    beq .L6
    rep #$20
    asl a
    sta.w member_places_given,y
    lda.l party_battle_records+8,x
    and.w #$00FF
    asl a
    sta.w member_places_given+2,y
    sep #$20
    bra .L6
.L5:
    asl.b display_scratch_5
    inc.b display_scratch_3
    tya
    clc
    adc.b #$20
    tay
    cmp.b #$80
    bne .L2
.L6:
    inx
    inx
    inx
    inx
    inx
    dec.b display_scratch_1
    bne .L1
.L7:
    plx
    rts
.L8:
    tdc
    tay
    lda.b #$01
    sta.b display_scratch_1
.L9:
    lda.l party_battle_records+4,x
    cmp.b #$FF
    beq .L11
    and.b #$40
    beq .L10
    lda.b display_scratch_1
    sta.w members_turned_round
.L10:
    lda.l party_battle_records+4,x
    bpl .L11
    lda.b display_scratch_1
    ora.w members_seen
    sta.w members_seen
.L11:
    lda.l party_battle_records+7,x
    cmp.b #$FF
    beq .L12
    rep #$20
    asl a
    sta.w member_places_given,y
    lda.l party_battle_records+8,x
    and.w #$00FF
    asl a
    sta.w member_places_given+2,y
    sep #$20
.L12:
    asl.b display_scratch_1
    iny
    iny
    iny
    iny
    inx
    inx
    inx
    inx
    inx
    cpy.w #$0010
    bne .L9
    plx
    rts
