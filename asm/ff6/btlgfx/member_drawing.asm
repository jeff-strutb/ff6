; Drawing one party member: figure, number, reflection, trail and the second picture of Image.

; @routine C1:297C BattleGfxDrawMember
; WHAT IT DOES: Draws one party member with his damage number, the sign over his head,
; his figure, reflection, trail and shadow; or in magitek armour.
; HOW: Nothing is drawn for a member who is not there or whose status hides him. $64BA
; says that the party rides in magitek armour, which has a drawing of its own and
; neither sign nor trail. $619C has a bit for each member who is reflected. While
; $62BD is set only the number is drawn, and its value is handed back in place of the
; member's, so that the caller may take it for the member whose turn Image has.
; WAITS: no.
; Entry: a = the member, with bit 7. Exit: the same.
    %at($C1297C, $C12957)
BattleGfxDrawMember:
    pha
    and.b #$03
    tax
    phx
    lda.l number_bits,x
    sta.b battle_nmi_scratch_1
    plx
    lda.w members_in_battle
    and.w members_targetable_a
    and.b battle_nmi_scratch_1
    bne .L2
.L1:
    jmp.w .L6
.L2:
    lda.l member_record_offset,x
    tax
    lda.w party_display_records,x
    cmp.b #$FF
    beq .L1
    lda.w party_display_records+18,x
    and.b #$20
    bne .L6
    pla
    jsr.w BattleGfxDrawNumber
    sta.b battle_nmi_scratch_6
    lda.w figure_transfers_off
    bne .L5
    lda.b battle_nmi_scratch_6
    pha
    lda.w party_in_armour
    bne .L4
    pla
    jsr.w BattleGfxPutMemberExtra
    jsr.w BattleGfxPutMemberSprites
    pha
    and.b #$03
    sta.b battle_nmi_scratch_6
    jsr.w BattleGfxBitOfNumber
    and.w members_reflected
    beq .L3
    lda.b battle_nmi_scratch_6
    and.b #$03
    tax
    lda.l member_record_offset,x
    tax
    rep #$20
    lda.w member_y,x
    pha
    clc
    adc.w #$0018
    sta.w member_y,x
    lda.w member_priority,x
    pha
    phx
    tdc
    sep #$20
    lda.w member_priority,x
    and.b #$CF
    ora.b #$A0
    sta.w member_priority,x
    lda.b battle_nmi_scratch_6
    jsr.w BattleGfxPutMemberSprites
    rep #$20
    plx
    pla
    sta.w member_priority,x
    pla
    sta.w member_y,x
    tdc
    sep #$20
.L3:
    pla
    jsr.w BattleGfxPickMemberPiece
    jsr.w BattleGfxDrawTrail
    jmp.w BattleGfxDrawMemberFoot
.L4:
    pla
    pha
    jsr.w BattleGfxPutMemberSprites
    jsr.w BattleGfxPickMemberPiece
    jsr.w BattleGfxDrawArmour
    pla
.L5:
    rts
.L6:
    pla
    rts

; @routine C1:2A24 BattleGfxPickMemberPiece
; WHAT IT DOES: Notes where in bank $7F the extra piece of a member's figure comes from,
; which depends on the way he faces.
; HOW: Bit 4 of $E9DA is the flip of the figure drawn last; it picks the first or the
; second four entries at C2:BF43. The address goes to $E9D2, for the routine that
; copies the piece.
; WAITS: no.
; Entry: a = the member. Exit: A unchanged.
    %at($C12A24, $C129FF)
BattleGfxPickMemberPiece:
    pha
    and.b #$03
    asl a
    tay
    tax
    lda.w member_drawn_layout
    lsr a
    and.b #$08
    sta.b battle_nmi_scratch_6
    txa
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.l countdown_places,x
    sta.w countdown_tiles_from,y
    lda.l countdown_places+1,x
    sta.w countdown_tiles_from+1,y
    pla
    rts

; @routine C1:2A47 BattleGfxDrawTrail
; WHAT IT DOES: Draws the images a moving member leaves behind him.
; HOW: Eight past places of his figure, two sprites each, are kept at $62D6, the newest
; first. Every so many frames, by the mask at $62D5, they move on by one and the
; two sprites just drawn go in front. Each frame shows four of the eight, the odd ones
; and the even ones in turn.
; WAITS: no.
; Entry: a = the member; $62D3 = the one with the trail, $62D4 not 0 while it is on.
; Exit: A's low byte unchanged.
    %at($C12A47, $C12A22)
BattleGfxDrawTrail:
    pha
    and.b #$03
    cmp.w trail_member
    bne .L1
    lda.w trail_on
    bne .L2
.L1:
    pla
    rts
.L2:
    lda.b battle_clock
    and.w trail_frame_mask
    bne .L4
    ldx.w #$0038
    rep #$20
.L3:
    lda.w menu_kind+2,x
    sta.w trail_sprites,x
    lda.w one_striker,x
    sta.w trail_sprites+2,x
    lda.w drawing_order_held,x
    sta.w trail_sprites+4,x
    lda.w trail_on,x
    sta.w trail_sprites+6,x
    txa
    sec
    sbc.w #$0008
    tax
    bne .L3
    lda.b battle_sprite_next
    and.w #$00FF
    dec a
    dec a
    asl a
    asl a
    tax
    lda.w sprite_table,x
    sta.w trail_sprites
    lda.w sprite_table+2,x
    sta.w trail_sprites+2
    lda.w sprite_table+4,x
    sta.w trail_sprites+4
    lda.w sprite_table+6,x
    sta.w trail_sprites+6
.L4:
    rep #$20
    lda.b battle_sprite_next
    and.w #$00FF
    asl a
    asl a
    tax
    lda.b battle_clock
    and.w #$0001
    beq .L5
    ldy.w #$0008
    bra .L6
.L5:
    tay
.L6:
    lda.w trail_sprites,y
    sta.w sprite_table,x
    lda.w trail_sprites+2,y
    sta.w sprite_table+2,x
    lda.w trail_sprites+4,y
    sta.w sprite_table+4,x
    lda.w trail_sprites+6,y
    sta.w sprite_table+6,x
    lda.w trail_sprites+16,y
    sta.w sprite_table+8,x
    lda.w trail_sprites+18,y
    sta.w sprite_table+10,x
    lda.w trail_sprites+20,y
    sta.w sprite_table+12,x
    lda.w trail_sprites+22,y
    sta.w sprite_table+14,x
    lda.w trail_sprites+32,y
    sta.w sprite_table+16,x
    lda.w trail_sprites+34,y
    sta.w sprite_table+18,x
    lda.w trail_sprites+36,y
    sta.w sprite_table+20,x
    lda.w trail_sprites+38,y
    sta.w sprite_table+22,x
    lda.w trail_sprites+48,y
    sta.w sprite_table+24,x
    lda.w trail_sprites+50,y
    sta.w sprite_table+26,x
    lda.w trail_sprites+52,y
    sta.w sprite_table+28,x
    lda.w trail_sprites+54,y
    sta.w sprite_table+30,x
    tdc
    sep #$20
    lda.b battle_sprite_next
    clc
    adc.b #$08
    sta.b battle_sprite_next
    pla
    rts

; @routine C1:2D8F BattleGfxDrawImage
; WHAT IT DOES: Draws the second picture of a member who has the Image status.
; HOW: $7B68 names the one member looked at this frame. $7B69 tells the drawing of the
; figure that this is the second one, which it puts eight dots to the side.
; WAITS: no.
; Entry: a = low byte to keep. Exit: A's low byte unchanged.
    %at($C12D8F, $C12D6A)
BattleGfxDrawImage:
    pha
    lda.w image_turn
    tax
    phx
    lda.l number_bits,x
    sta.b battle_nmi_scratch_1
    plx
    lda.w members_in_battle
    and.w members_targetable_a
    and.b battle_nmi_scratch_1
    beq .L1
    lda.l member_record_offset,x
    tax
    lda.w party_display_records,x
    cmp.b #$FF
    beq .L1
    lda.w party_display_records+18,x
    and.b #$20
    bne .L1
    lda.w party_display_records+20,x
    and.b #$04
    beq .L1
    lda.b #$01
    sta.w image_pass
    lda.w image_turn
    jsr.w BattleGfxPutMemberSprites
    stz.w image_pass
.L1:
    pla
    rts

; @routine C1:3172 BattleGfxDrawMemberFoot
; WHAT IT DOES: Draws one more sprite sixteen lines below a member's upper edge and
; behind him: the same tile for everybody, by its place most likely his shadow.
; HOW: Tile $2C with the member's own flip and place among the layers. The step of 16
; is added first and its carry, there only when the member is just above the screen, goes
; into the next sum. The offset at $61D2, which the figure in armour adds, is left out.
; Below line $97 it is held at $97, under the windows.
; WAITS: no.
; Entry: a = the member. Exit: A's low byte unchanged.
    %at($C13172, $C1314D)
BattleGfxDrawMemberFoot:
    pha
    and.b #$03
    tax
    lda.l member_record_offset,x
    tax
    stz.b battle_nmi_scratch_12
    lda.w member_priority,x
    sta.b battle_nmi_scratch_12+1
    lda.b battle_sprite_next
    rep #$20
    asl a
    asl a
    tay
    lda.w member_x,x
    clc
    adc.w member_leap_x,x
    clc
    adc.w member_shift_x_b,x
    sta.b battle_nmi_scratch_6
    lda.w member_y,x
    clc
    adc.w #$0010
    adc.w member_leap_y,x
    sta.b battle_nmi_scratch_7
    lda.b battle_nmi_scratch_12
    ora.w #$0C2C
    sta.b battle_nmi_scratch_12
    tdc
    sep #$20
    lda.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    and.b #$01
    beq .L1
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left,y
    sta.w sprite_high_bits,x
.L1:
    lda.b battle_nmi_scratch_7+1
    and.b #$01
    beq .L2
    lda.b battle_nmi_scratch_7
    cmp.b #$E0
    bcs .L4
    jmp.w .L3
.L2:
    lda.b battle_nmi_scratch_7
    cmp.b #$97
    bcc .L4
.L3:
    lda.b #$97
.L4:
    sta.w sprite_table+1,y
    rep #$20
    lda.b battle_nmi_scratch_12
    sta.w sprite_table+2,y
    tdc
    sep #$20
    inc.b battle_sprite_next
    pla
    rts
