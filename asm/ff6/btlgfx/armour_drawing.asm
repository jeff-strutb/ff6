; The magitek armour under a party member.

; @routine C1:31EC BattleGfxAskArmourTiles
; WHAT IT DOES: Asks the frame interrupt for the tiles of the armour of one member, in
; the turn of four frames.
; HOW: The way of moving at $64CC and the step of the walk pick one of five pictures at
; C2:CF5F. Four pieces are asked for, $80 bytes apart in pairs that are $200 apart,
; with their four places in video memory from C2:CF37.
; WAITS: no.
; Entry: a = the member. Exit: 0, or the member whose turn it is if it is another.
    %at($C131EC, $C131C7)
BattleGfxAskArmourTiles:
    and.b #$03
    sta.b battle_nmi_scratch_6
    lda.b battle_clock
    and.b #$03
    cmp.b battle_nmi_scratch_6
    bne .L3
    tax
    tay
    lda.w battle_held
    beq .L1
    lda.b battle_clock
    lsr a
    lsr a
    lsr a
    bra .L2
.L1:
    lda.b battle_clock
    lsr a
    lsr a
.L2:
    and.b #$03
    sta.b battle_nmi_scratch_6
    lda.w armour_walk,x
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.l armour_steps,x
    asl a
    asl a
    tax
    rep #$20
    lda.l armour_pictures,x
    sta.w picture_parts_from
    clc
    adc.w #$0080
    sta.w picture_parts_from+4
    clc
    adc.w #$0180
    sta.w picture_parts_from+2
    clc
    adc.w #$0080
    sta.w picture_parts_from+6
    lda.b battle_clock
    and.w #$0003
    asl a
    asl a
    asl a
    tax
    lda.l armour_tiles_vram,x
    sta.w picture_parts_vram
    lda.l armour_tiles_vram+2,x
    sta.w picture_parts_vram+2
    lda.l armour_tiles_vram+4,x
    sta.w picture_parts_vram+4
    lda.l armour_tiles_vram+6,x
    sta.w picture_parts_vram+6
    tdc
    sep #$20
    inc.w picture_parts_asked
.L3:
    rts

; @routine C1:3268 BattleGfxStepArmour
; WHAT IT DOES: Works out whether the rider sits a dot lower at this step of the armour's
; walk.
; HOW: In the member's turn of four frames alone: every picture but the first moves him
; down by one.
; WAITS: no.
; Entry: a = high byte always 0, $32 = the member. Exit: 0 or 1 at $64D0 for him.
    %at($C13268, $C13243)
BattleGfxStepArmour:
    phx
    lda.b battle_clock
    and.b #$03
    cmp.b battle_nmi_scratch_4
    bne .L3
    tax
    tay
    lda.b battle_clock
    lsr a
    lsr a
    sta.b battle_nmi_scratch_6
    lda.w battle_held
    beq .L1
    lsr.b battle_nmi_scratch_6
.L1:
    lda.b battle_nmi_scratch_6
    and.b #$03
    sta.b battle_nmi_scratch_6
    lda.w armour_walk,x
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.l armour_steps,x
    beq .L2
    lda.b #$01
.L2:
    sta.w armour_dip,y
.L3:
    plx
    rts

; @routine C1:329C BattleGfxDrawArmour
; WHAT IT DOES: Draws the magitek armour behind the member whose figure was drawn last.
; HOW: The two sprites of the rider go down by a dot at some steps. The armour is one
; sprite of the large size: beside the ninth bit across, its size bit is set in the
; list's high table. Its place, nine dots left and four up from the member's, its tile
; and attributes are at C2:CF83, four bytes a member; the flips and the place among the
; layers are the member's own, turned round for poses from $30 on. Goes on to ask for
; its tiles.
; WAITS: no.
; Entry: a = the member. Exit: as BattleGfxAskArmourTiles.
    %at($C1329C, $C13277)
BattleGfxDrawArmour:
    pha
    and.b #$03
    sta.b battle_nmi_scratch_4
    tax
    jsr.w BattleGfxStepArmour
    lda.w armour_dip,x
    sta.b battle_nmi_scratch_9
    lda.l member_record_offset,x
    tax
    stz.b battle_nmi_scratch_8
    lda.w member_pose,x
    cmp.b #$30
    bcc .L1
    lda.b #$40
    sta.b battle_nmi_scratch_8
.L1:
    lda.w member_flips,x
    and.b #$C0
    eor.b battle_nmi_scratch_8
    ora.w member_priority,x
    and.b #$F1
    ora.w spare_sprite_palette
    sta.b battle_nmi_scratch_12+1
    stz.b battle_nmi_scratch_12
    lda.b battle_sprite_next
    dec a
    dec a
    rep #$20
    asl a
    asl a
    tay
    tdc
    sep #$20
    lda.w sprite_table+1,y
    clc
    adc.b battle_nmi_scratch_9
    sta.w sprite_table+1,y
    lda.w sprite_table+5,y
    clc
    adc.b battle_nmi_scratch_9
    sta.w sprite_table+5,y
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
    adc.w member_leap_y,x
    clc
    adc.w member_shift_y_b,x
    sta.b battle_nmi_scratch_7
    tdc
    sep #$20
    lda.b battle_nmi_scratch_4
    asl a
    asl a
    tax
    clc
    lda.l armour_sprites,x
    bpl .L2
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$01
    jmp.w .L3
.L2:
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$00
.L3:
    and.b #$01
    beq .L4
    stx.b battle_nmi_scratch_9
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_large_left,y
    sta.w sprite_high_bits,x
    ldx.b battle_nmi_scratch_9
    bra .L5
.L4:
    stx.b battle_nmi_scratch_9
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_large,y
    sta.w sprite_high_bits,x
    ldx.b battle_nmi_scratch_9
.L5:
    clc
    lda.l armour_sprites+1,x
    bpl .L6
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$01
    bra .L7
.L6:
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$00
.L7:
    and.b #$01
    beq .L8
    lda.b battle_nmi_scratch_10
    cmp.b #$E0
    bcs .L10
    jmp.w .L9
.L8:
    lda.b battle_nmi_scratch_10
    cmp.b #$97
    bcc .L10
.L9:
    lda.b #$97
.L10:
    sta.w sprite_table+1,y
    rep #$20
    lda.l armour_sprites+2,x
    ora.b battle_nmi_scratch_12
    sta.w sprite_table+2,y
    tdc
    sep #$20
    inc.b battle_sprite_next
    pla
    jsr.w BattleGfxAskArmourTiles
    rts
