; Putting the party and the enemies into the sprite list, 16 and 32 dot sprites at a time.

; @routine C1:33A0 BattleGfxPutMemberExtra
; WHAT IT DOES: Draws the one extra 16 dot sprite that can go with a party member, if
; he has one now.
; HOW: $61CF in the member's 32 bytes is its number, 0 for none. The four bytes at
; C2:E3DA are its place against the member, its tile and its attributes; poses $14 and
; $44 use a second set of seven. A mirrored member moves it across by the words at
; C2:E3CA. It gets the next place in the sprite list, $71.
; WAITS: no.
; Entry: the member in bits 0 and 1 of A; the high byte, always 0, goes into the
; indexes. Exit: A as it came, its high byte 0 if something was drawn.
    %at($C133A0, $C1337B)
BattleGfxPutMemberExtra:
    pha
    and.b #$03
    tax
    stz.b battle_nmi_scratch_12
    lda.l member_record_offset,x
    tax
    lda.w member_status_sign,x
    bne .L1
    pla
    rts
.L1:
    stz.b battle_nmi_scratch_8
    lda.w member_pose,x
    cmp.b #$30
    bcc .L2
    lda.b #$40
    sta.b battle_nmi_scratch_8
.L2:
    lda.w member_pose,x
    cmp.b #$14
    beq .L3
    cmp.b #$44
    beq .L3
    stz.b battle_nmi_scratch_9
    jmp.w .L4
.L3:
    lda.b #$1C
    sta.b battle_nmi_scratch_9
.L4:
    stz.b battle_nmi_scratch_4
    lda.w member_flips,x
    and.b #$C0
    eor.b battle_nmi_scratch_8
    ora.w member_priority,x
    sta.b battle_nmi_scratch_12+1
    and.b #$40
    beq .L5
    lda.w member_status_sign,x
    sta.b battle_nmi_scratch_4
.L5:
    jsr.w BattleGfxFloatOffset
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
    adc.w member_shift_y_b,x
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_7
    phx
    lda.b battle_nmi_scratch_4
    and.w #$00FF
    asl a
    tax
    lda.l extra_sprite_mirror_shift,x
    clc
    adc.b battle_nmi_scratch_6
    sta.b battle_nmi_scratch_6
    plx
    tdc
    sep #$20
    lda.w member_status_sign,x
    dec a
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_9
    tax
    clc
    lda.l extra_sprite_layouts,x
    bpl .L6
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$01
    jmp.w .L7
.L6:
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$00
.L7:
    and.b #$01
    beq .L8
    stx.b battle_nmi_scratch_9
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left,y
    sta.w sprite_high_bits,x
    ldx.b battle_nmi_scratch_9
.L8:
    clc
    lda.l extra_sprite_layouts+1,x
    bpl .L9
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$01
    bra .L10
.L9:
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$00
.L10:
    and.b #$01
    beq .L11
    lda.b battle_nmi_scratch_10
    cmp.b #$E0
    bcs .L13
    jmp.w .L12
.L11:
    lda.b battle_nmi_scratch_10
    cmp.b #$97
    bcc .L13
.L12:
    lda.b #$97
.L13:
    sta.w sprite_table+1,y
    rep #$20
    lda.l extra_sprite_layouts+2,x
    ora.b battle_nmi_scratch_12
    sta.w sprite_table+2,y
    tdc
    sep #$20
    inc.b battle_sprite_next
    pla
    rts

; @routine C1:34A2 BattleGfxFloatOffset
; WHAT IT DOES: How far above his place a party member is drawn: a member with the
; float status bobs 5 to 8 dots up.
; HOW: Bit 7 of the fourth status byte is float; the eight heights at C2:E3A2 go by
; his step counter $61C2. Not while $61D1 is set or a pose is forced on him ($61C1).
; While $64BA is set everybody is 12 dots up instead.
; WAITS: no.
; Entry: X the member's offset, 32 bytes each; the high byte of A, always 0, goes into
; the index. Exit: the signed offset at $38.
    %at($C134A2, $C1347D)
BattleGfxFloatOffset:
    stz.b battle_nmi_scratch_7
    stz.b battle_nmi_scratch_7+1
    lda.w party_in_armour
    beq .L1
    phx
    ldx.w #$FFF4
    stx.b battle_nmi_scratch_7
    plx
    rts
.L1:
    lda.w party_display_records+22,x
    bpl .L2
    lda.w member_float_held,x
    bne .L2
    lda.w member_forced_pose,x
    bne .L2
    phx
    lda.w member_step_count,x
    and.b #$38
    lsr a
    lsr a
    lsr a
    tax
    lda.b #$FF
    sta.b battle_nmi_scratch_7+1
    lda.l float_heights,x
    sta.b battle_nmi_scratch_7
    plx
.L2:
    rts

; @routine C1:34D8 BattleGfxPutMemberSprites
; WHAT IT DOES: Draws a party member: picks the pose he is in now and puts its two 16 dot
; sprites into the sprite list.
; HOW: Each member has 32 bytes from $61B7 on. The pose is $61C1 if that is set, else one
; of four steps from the row $61C0, or $61BF if that is 0, in the table at C2:C6A9; $61C2
; counts the steps, at double speed while $61D0 is set. Row 3 is running away. Poses from
; $30 on are the ones from 0 on mirrored, and pose 0, lying down, has its sprites side by
; side instead of one above the other. The layouts at C2:CEA3 are two times four bytes
; for each of four mirrorings and both kinds. Poses 7 and $27 stand a dot
; higher. $7B69 is set for the image status: the member is drawn a second time 8 dots
; behind or before himself without his step going on. Sprites in the menu's part of the
; screen are moved to line $97.
; WAITS: no.
; Entry: the member in bits 0 and 1 of A; the high byte, always 0, goes into the
; indexes; $71 the next place in the sprite list. Exit: A's low byte, the high one 0.
    %at($C134D8, $C134B3)
BattleGfxPutMemberSprites:
    pha
    and.b #$03
    tay
    tax
    lda.l number_bits,x
    sta.b battle_nmi_scratch_6
    lda.l member_sprite_tile,x
    sta.b battle_nmi_scratch_11
    lda.l member_record_offset,x
    tax
    lda.w image_pass
    beq .L1
    dec.w member_step_count,x
.L1:
    stz.b battle_nmi_scratch_13
    stz.b battle_nmi_scratch_13+1
    lda.w member_palette,x
    ora.w member_priority,x
    sta.b battle_nmi_scratch_12
    lda.w running_forbidden
    bne .L3
    lda.w battle_background_shown
    cmp.b #$21
    beq .L2
    lda.w party_runs
    beq .L3
.L2:
    lda.w member_blockers,y
    bne .L3
    lda.w member_has_acted,y
    bne .L3
    lda.w members_turned_round
    and.b battle_nmi_scratch_6
    bne .L3
    lda.w party_display_records+19,x
    and.b #$C2
    bne .L3
    lda.w party_display_records+20,x
    and.b #$80
    bne .L3
    lda.w party_display_records+21,x
    and.b #$10
    bne .L3
    lda.w party_display_records+22,x
    and.b #$08
    bne .L3
    lda.b #$0C
    sta.b battle_nmi_scratch_6
    bra .L5
.L3:
    lda.w member_forced_pose,x
    bne .L10
    lda.w member_asked_pose_row,x
    bne .L4
    lda.w member_usual_pose_row,x
.L4:
    asl a
    asl a
    sta.b battle_nmi_scratch_6
    lda.w member_fast_steps,x
    beq .L6
.L5:
    lda.w member_step_count,x
    bra .L7
.L6:
    lda.w member_step_count,x
    lsr a
.L7:
    lsr a
    lsr a
    sta.b battle_nmi_scratch_7
    lda.w party_in_armour
    beq .L8
    lda.w battle_held
    beq .L8
    lsr.b battle_nmi_scratch_7
.L8:
    lda.b battle_nmi_scratch_7
    and.b #$03
    clc
    adc.b battle_nmi_scratch_6
    txy
    tax
    lda.l member_pose_rows,x
    sta.b battle_nmi_scratch_6
    and.b #$1F
    cmp.b #$07
    bne .L9
    ldx.b battle_nmi_scratch_13
    dex
    stx.b battle_nmi_scratch_13
.L9:
    tyx
    lda.b battle_nmi_scratch_6
.L10:
    sta.w member_pose,x
    sta.b battle_nmi_scratch_6
    stz.b battle_nmi_scratch_7
    cmp.b #$30
    bcc .L11
    sec
    sbc.b #$30
    sta.b battle_nmi_scratch_6
    lda.b #$40
    sta.b battle_nmi_scratch_7
.L11:
    stz.b battle_nmi_scratch_8
    lda.b battle_nmi_scratch_6
    bne .L12
    lda.b #$08
    sta.b battle_nmi_scratch_8
.L12:
    lda.w member_flips,x
    and.b #$C0
    eor.b battle_nmi_scratch_7
    ora.b battle_nmi_scratch_12
    sta.b battle_nmi_scratch_12
    and.b #$C0
    lsr a
    lsr a
    ora.b battle_nmi_scratch_8
    sta.b battle_nmi_scratch_8
    sta.w member_drawn_layout
    stz.b battle_nmi_scratch_6
    stz.b battle_nmi_scratch_6+1
    lda.w image_pass
    beq .L15
    lda.b battle_nmi_scratch_12
    and.b #$40
    beq .L13
    ldy.w #$FFF8
    bra .L14
.L13:
    ldy.w #$0008
.L14:
    sty.b battle_nmi_scratch_6
.L15:
    jsr.w BattleGfxFloatOffset
    inc.w member_step_count,x
    lda.b battle_sprite_next
    rep #$20
    asl a
    asl a
    tay
    lda.w member_x,x
    clc
    adc.w member_shift_x_b,x
    clc
    adc.w member_leap_x,x
    clc
    adc.b battle_nmi_scratch_6
    sta.b battle_nmi_scratch_6
    lda.w member_y,x
    clc
    adc.w member_leap_y,x
    adc.w member_shift_y_b,x
    adc.b battle_nmi_scratch_7
    adc.b battle_nmi_scratch_13
    sta.b battle_nmi_scratch_7
    tdc
    sep #$20
    lda.b battle_nmi_scratch_8
    tax
    lda.b #$02
    sta.b battle_nmi_scratch_11+1
.L16:
    clc
    lda.l member_layouts,x
    bpl .L17
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$01
    jmp.w .L18
.L17:
    adc.b battle_nmi_scratch_6
    sta.w sprite_table,y
    lda.b battle_nmi_scratch_6+1
    adc.b #$00
.L18:
    and.b #$01
    beq .L19
    stx.b battle_nmi_scratch_9
    lda.w sprite_high_group,y
    tax
    lda.w sprite_high_bits,x
    ora.w sprite_high_left,y
    sta.w sprite_high_bits,x
    ldx.b battle_nmi_scratch_9
.L19:
    iny
    inx
    clc
    lda.l member_layouts,x
    bpl .L20
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$01
    jmp.w .L21
.L20:
    adc.b battle_nmi_scratch_7
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_7+1
    adc.b #$00
.L21:
    and.b #$01
    beq .L22
    lda.b battle_nmi_scratch_10
    cmp.b #$E0
    bcs .L24
    jmp.w .L23
.L22:
    lda.b battle_nmi_scratch_10
    cmp.b #$97
    bcc .L24
.L23:
    lda.b #$97
.L24:
    sta.w sprite_table,y
    iny
    inx
    lda.l member_layouts,x
    clc
    adc.b battle_nmi_scratch_11
    sta.w sprite_table,y
    iny
    inx
    lda.l member_layouts,x
    ora.b battle_nmi_scratch_12
    sta.w sprite_table,y
    iny
    inx
    inc.b battle_sprite_next
    dec.b battle_nmi_scratch_11+1
    beq .L25
    jmp.w .L16
.L25:
    pla
    rts

; @routine C1:3932 BattleGfxPutEnemySprites
; WHAT IT DOES: Puts the 32 dot sprites an enemy is made of into the sprite list.
; HOW: $88B9 is how many the enemy $88D2 has. Of the ready made lists, one for each
; mirroring, bits 0 and 1 of $80F3 against $617E pick one, through the pointers at
; C2:C464, which hold the mirroring's attribute bits too. Every sprite is four bytes:
; place across and down against the enemy, tile, attributes. The sprite's high bits come
; from $A37F, large, or $A57F, large and past the left edge. A count of 0 would run 256
; times. Sprites in the menu's part of the screen are moved to line $97.
; WAITS: no.
; Entry: $88D2 the enemy, 0 to 5; $60 the next place in the sprite list; the high byte
; of A, always 0, goes into the indexes. Exit: 0.
    %at($C13932, $C1390D)
BattleGfxPutEnemySprites:
    lda.w enemy_drawn
    tay
    asl a
    tax
    stx.b battle_nmi_scratch_2
    lda.w enemy_sprite_count,y
    sta.b battle_nmi_scratch_1
    lda.w enemy_sprite_flags,x
    ora.w enemy_layer,x
    and.w enemy_sprite_flags_mask,x
    sta.b battle_nmi_scratch_9+1
    stz.b battle_nmi_scratch_9
    lda.b #$C2
    sta.b battle_nmi_scratch_7
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    and.b #$03
    asl a
    asl a
    tax
    rep #$20
    lda.b battle_nmi_scratch_9
    eor.l enemy_mirror_lists,x
    sta.b battle_nmi_scratch_9
    lda.l enemy_mirror_lists+2,x
    sta.b battle_nmi_scratch_6
    ldy.b battle_nmi_scratch_2
    tyx
    lda.b [battle_nmi_scratch_6],y
    tay
    lda.w enemy_left_x,x
    sta.b battle_nmi_scratch_7
    lda.w enemy_top_y,x
    sta.b battle_nmi_scratch_8
    lda.b enemy_sprite_next
    and.w #$00FF
    asl a
    asl a
    tax
    tdc
    sep #$20
.L1:
    clc
    lda.w zero_word,y
    bpl .L2
    adc.b battle_nmi_scratch_7
    sta.w sprite_table,x
    lda.b battle_nmi_scratch_7+1
    adc.b #$01
    and.b #$01
    bne .L4
    jmp.w .L3
.L2:
    adc.b battle_nmi_scratch_7
    sta.w sprite_table,x
    lda.b battle_nmi_scratch_7+1
    adc.b #$00
    and.b #$01
    bne .L4
.L3:
    sty.b battle_nmi_scratch_13
    lda.w sprite_high_group,x
    tay
    lda.w sprite_high_bits,y
    ora.w sprite_high_large,x
    sta.w sprite_high_bits,y
    ldy.b battle_nmi_scratch_13
    jmp.w .L5
.L4:
    sty.b battle_nmi_scratch_13
    lda.w sprite_high_group,x
    tay
    lda.w sprite_high_bits,y
    ora.w sprite_high_large_left,x
    sta.w sprite_high_bits,y
    ldy.b battle_nmi_scratch_13
.L5:
    iny
    inx
    lda.w zero_word,y
    bpl .L6
    clc
    adc.b battle_nmi_scratch_8
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_8+1
    adc.b #$01
    and.b #$01
    beq .L8
    jmp.w .L7
.L6:
    clc
    adc.b battle_nmi_scratch_8
    sta.b battle_nmi_scratch_10
    lda.b battle_nmi_scratch_8+1
    adc.b #$00
    and.b #$01
    beq .L8
.L7:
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
    sta.w sprite_table,x
    iny
    inx
    rep #$20
    lda.w zero_word,y
    ora.b battle_nmi_scratch_9
    sta.w sprite_table,x
    tdc
    sep #$20
    iny
    iny
    inx
    inx
    inc.b enemy_sprite_next
    dec.b battle_nmi_scratch_1
    beq .L11
    jmp.w .L1
.L11:
    rts
