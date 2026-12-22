; The sprites of weapons and effects that belong to somebody in the battle, before and behind him.

; @routine C1:25DE BattleGfxDrawPiecesBehind
; WHAT IT DOES: Draws the pieces of an effect that lie behind a figure.
; HOW: Normally the figure's own records. While $62D1 is set, one animation is played on
; several targets: the list at $6142 says for each of the ten groups of records whose
; target it is, and every group for this figure is drawn. Called after the figure, for
; a later sprite is covered by an earlier one.
; WAITS: no.
; Entry: a = high byte always 0, x = the figure's first record, $7B = the figure, an
; enemy's number or a party member's with bit 7. Exit: the last value looked at.
    %at($C125DE, $C125B9)
BattleGfxDrawPiecesBehind:
    lda.w blow_list_on
    beq BattleGfxDrawGroupBehind
    tdc
    tay
.L1:
    lda.b drawn_figure
    cmp.w blow_targets,y
    bne .L2
    phy
    tya
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    jsr.w BattleGfxDrawGroupBehind
    ply
.L2:
    iny
    cpy.w #$000A
    bne .L1
    rts

; @routine C1:2605 BattleGfxDrawGroupBehind
; WHAT IT DOES: Draws those records of a group that lie behind the figure.
; HOW: Goes through as many as $7B0D says, none if that has bit 7. A count of 0 would
; mean 256. A record is drawn if it is in use and its last byte is not 0.
; WAITS: no.
; Entry: a = high byte always 0, x = first record. Exit: 0, or the count with bit 7.
    %at($C12605, $C125E0)
BattleGfxDrawGroupBehind:
    lda.w effect_records_in_turns
    beq .L1
    lda.b battle_clock
    and.b #$01
    beq .L1
    lda.b #$02
    bra .L2
.L1:
    lda.w effect_records_wanted
.L2:
    bmi .L5
    and.b #$0F
    sta.w effect_records_left
.L3:
    lda.w slot_picture_shown,x
    beq .L4
    lda.w slot_behind,x
    beq .L4
    jsr.w BattleGfxDrawPiece
    ldx.w effect_record_drawn
.L4:
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    dec.w effect_records_left
    bne .L3
.L5:
    rts

; @routine C1:263F BattleGfxDrawPiecesBefore
; WHAT IT DOES: Draws the pieces of an effect that lie before a figure.
; HOW: As BattleGfxDrawPiecesBehind, but called ahead of the figure.
; WAITS: no.
; Entry: a = high byte always 0, x = the figure's first record, $7B = the figure.
; Exit: the last value looked at.
    %at($C1263F, $C1261A)
BattleGfxDrawPiecesBefore:
    lda.w blow_list_on
    beq BattleGfxDrawGroupBefore
    tdc
    tay
.L1:
    lda.b drawn_figure
    cmp.w blow_targets,y
    bne .L2
    phy
    tya
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    tax
    tdc
    sep #$20
    jsr.w BattleGfxDrawGroupBefore
    ply
.L2:
    iny
    cpy.w #$000A
    bne .L1
    rts

; @routine C1:2666 BattleGfxDrawGroupBefore
; WHAT IT DOES: Draws those records of a group that lie before the figure.
; HOW: As BattleGfxDrawGroupBehind, for records whose last byte is 0; the two low bits
; at $6F86 hide one.
; WAITS: no.
; Entry: a = high byte always 0, x = first record. Exit: 0, or the count with bit 7.
    %at($C12666, $C12641)
BattleGfxDrawGroupBefore:
    lda.w effect_records_in_turns
    beq .L1
    lda.b battle_clock
    and.b #$01
    beq .L1
    lda.b #$02
    bra .L2
.L1:
    lda.w effect_records_wanted
.L2:
    bmi .L5
    and.b #$0F
    sta.w effect_records_left
.L3:
    lda.w slot_picture_shown,x
    beq .L4
    lda.w slot_layers,x
    and.b #$03
    bne .L4
    lda.w slot_behind,x
    bne .L4
    jsr.w BattleGfxDrawPiece
    ldx.w effect_record_drawn
.L4:
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    dec.w effect_records_left
    bne .L3
.L5:
    rts

; @routine C1:26A7 BattleGfxDrawPiece
; WHAT IT DOES: Puts one record's picture into the sprite list.
; HOW: The picture's number picks a list of sprites in work RAM, from one of two tables
; for the plain and the mirrored ones. The list has four bytes a sprite: steps across
; and down, both signed, tile and attributes, and ends with $FF. Sprites that reach the
; windows go off the screen. A slip in the original: the sign of a step across is taken from
; the compare with the end mark, so a step of 127 right gets the ninth bit of one to the left.
; WAITS: no.
; Entry: x = the record. Exit: $71 counts the sprites on, $7AFA = the record.
    %at($C126A7, $C12682)
BattleGfxDrawPiece:
    stx.w effect_record_drawn
    lda.w slot_picture_tile,x
    sta.b battle_nmi_scratch_9
    rep #$20
    lda.w slot_picture_x,x
    sta.b battle_nmi_scratch_6
    lda.w slot_picture_y,x
    sta.b battle_nmi_scratch_7
    lda.w slot_picture_mirrored,x
    sta.b battle_nmi_scratch_8
    lda.w slot_picture,x
    and.w #$00FF
    asl a
    tax
    lda.b battle_nmi_scratch_8
    and.w #$0040
    beq .L1
    lda.l effect_piece_lists_mirrored,x
    bra .L2
.L1:
    lda.l effect_piece_lists,x
.L2:
    tax
    lda.b battle_sprite_next
    and.w #$00FF
    asl a
    asl a
    tay
    tdc
    sep #$20
.L3:
    lda.w zero_word,x
    cmp.b #$FF
    beq .L12
    bpl .L4
    clc
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$01
    bra .L5
.L4:
    clc
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$00
.L5:
    and.b #$01
    beq .L6
    stx.b battle_nmi_scratch_10
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left,y
    sta.w sprite_high_bits,x
    ldx.b battle_nmi_scratch_10
.L6:
    clc
    lda.w zero_word+1,x
    bpl .L7
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$01
    jmp.w .L8
.L7:
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$00
.L8:
    and.b #$01
    beq .L9
    lda.b battle_nmi_scratch_10
    cmp.b #$E0
    bcs .L11
    jmp.w .L10
.L9:
    lda.b battle_nmi_scratch_10
    cmp.b #$97
    bcc .L11
.L10:
    lda.b #$E0
.L11:
    sta.w sprite_table+1,y
    lda.w zero_word+2,x
    clc
    adc.b battle_nmi_scratch_9
    sta.w sprite_table+2,y
    lda.w zero_word+3,x
    ora.b battle_nmi_scratch_8+1
    sta.w sprite_table+3,y
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    inc.b battle_sprite_next
    jmp.w .L3
.L12:
    rts
