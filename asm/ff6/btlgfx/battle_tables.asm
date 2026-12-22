; Tables the battle display makes once, and the picture's opening at the start.

; @routine C2:AFA3 BattleGfxBuildSpriteBitTables
; WHAT IT DOES: Makes four tables of 512 bytes that help to pack the sprites' high bits.
; HOW: For each byte of the sprite list: at $A17F the byte of the high table its sprite is
; in, at $A37F, $A57F and $A77F its bits there: the size, size and ninth bit of the place, and
; the ninth bit alone. The bits come from C2:AF97 by the sprite's number in its group of four.
; WAITS: no.
; Entry: nothing. Exit: the last byte written.
    %at($C2AFA3, $C2AF43)
BattleGfxBuildSpriteBitTables:
    tdc
    tay
    stz.b display_scratch_1
.L1:
    lda.b display_scratch_1
    lsr a
    lsr a
    sta.w sprite_high_group,y
    sta.w sprite_high_group+1,y
    sta.w sprite_high_group+2,y
    sta.w sprite_high_group+3,y
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.l sprite_large_bits,x
    sta.w sprite_high_large,y
    sta.w sprite_high_large+1,y
    sta.w sprite_high_large+2,y
    sta.w sprite_high_large+3,y
    lda.l sprite_large_left_bits,x
    sta.w sprite_high_large_left,y
    sta.w sprite_high_large_left+1,y
    sta.w sprite_high_large_left+2,y
    sta.w sprite_high_large_left+3,y
    lda.l sprite_left_bits,x
    sta.w sprite_high_left,y
    sta.w sprite_high_left+1,y
    sta.w sprite_high_left+2,y
    sta.w sprite_high_left+3,y
    inc.b display_scratch_1
    iny
    iny
    iny
    iny
    cpy.w #$0200
    bne .L1
    rtl

; @routine C2:B6F7 BattleGfxBuildScrollTables
; WHAT IT DOES: Fills in the line by line scroll tables of the battle's layers and windows as
; they are to begin with, and an empty piece of map.
; HOW: The tables of the first three layers are cleared; their lowest part, where the menus
; are, gets fixed values. Lists have rows of 8 lines in the map and of 12 on the screen, so
; the scroll goes up by 4 every 12 lines. The table at $4D51, made before, is copied three
; times for other windows and moved on by $40, $80 and $78 in the part that scrolls. The
; table at $5475 steps on only once, as its counter is not set again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B6F7, $C2B697)
BattleGfxBuildScrollTables:
    rep #$20
    tdc
    tax
    lda.w #$2000
.L1:
    sta.w column_scroll_table,x
    inx
    inx
    cpx.w #$0080
    bne .L1
    tdc
    tax
.L2:
    sta.w scroll_table_a,x
    sta.w scroll_table_b,x
    sta.w scroll_table_c,x
    inx
    inx
    cpx.w #$0380
    bne .L2
    ldx.w #$025C
    lda.w #$FFA9
    sta.b display_scratch_2
    lda.w #$FF66
    sta.b display_scratch_3
.L3:
    lda.b display_scratch_2
    sta.w scroll_table_b+2,x
    lda.b display_scratch_3
    sta.w scroll_table_c+2,x
    dec.b display_scratch_2
    dec.b display_scratch_3
    inx
    inx
    inx
    inx
    cpx.w #$0380
    bne .L3
    ldx.w #$027C
    lda.w #$0064
    sta.b display_scratch_1
    lda.w #$000C
    sta.b display_scratch_2
.L4:
    lda.b display_scratch_1
    sta.w scroll_table_c+2,x
    dec.b display_scratch_2
    bne .L5
    lda.w #$000C
    sta.b display_scratch_2
    lda.b display_scratch_1
    clc
    adc.w #$0004
    sta.b display_scratch_1
.L5:
    inx
    inx
    inx
    inx
    cpx.w #$033C
    bne .L4
    ldx.w #$025C
    lda.w #$0068
.L6:
    sta.w scroll_table_b+2,x
    inx
    inx
    inx
    inx
    cpx.w #$035C
    bne .L6
    tdc
    tax
.L7:
    lda.w scroll_table_c+604,x
    sta.w command_scroll_table,x
    sta.w side_scroll_table,x
    sta.w conditions_scroll_table,x
    inx
    inx
    cpx.w #$0100
    bne .L7
.L8:
    lda.w scroll_table_c+604,x
    sta.w side_scroll_table,x
    sta.w conditions_scroll_table,x
    inx
    inx
    cpx.w #$0120
    bne .L8
.L9:
    lda.w scroll_table_c+604,x
    sta.w conditions_scroll_table,x
    inx
    inx
    cpx.w #$0140
    bne .L9
    tdc
    tax
.L10:
    lda.w scroll_table_c+638,x
    clc
    adc.w #$0040
    sta.w command_scroll_table+34,x
    clc
    adc.w #$0040
    sta.w side_scroll_table+34,x
    sec
    sbc.w #$0008
    sta.w conditions_scroll_table+34,x
    inx
    inx
    inx
    inx
    cpx.w #$00C0
    bne .L10
    tdc
    tax
.L11:
    lda.w scroll_table_c+606,x
    sec
    sbc.w #$0008
    sta.w conditions_scroll_table+2,x
    lda.w list_slide_shown+176,x
    sec
    sbc.w #$0008
    sta.w conditions_scroll_table+226,x
    inx
    inx
    inx
    inx
    cpx.w #$0020
    bne .L11
    tdc
    tax
.L12:
    stz.w cost_scroll_table,x
    lda.w #$013C
    sta.w cost_scroll_table+2,x
    inx
    inx
    inx
    inx
    cpx.w #$00A0
    bne .L12
    tdc
    tax
    lda.w #$0018
    sta.b display_scratch_2
    lda.w #$00DC
    sta.b display_scratch_1
.L13:
    lda.w #$0100
    sta.w hands_scroll_table,x
    lda.b display_scratch_1
    sta.w hands_scroll_table+2,x
    dec.b display_scratch_2
    bne .L14
    lda.b display_scratch_1
    clc
    adc.w #$0004
    sta.b display_scratch_1
.L14:
    inx
    inx
    inx
    inx
    cpx.w #$00C0
    bne .L13
    tdc
    tax
    lda.w #$0060
    sta.b display_scratch_1
    lda.w #$0014
    sta.b display_scratch_2
.L15:
    lda.w #$0100
    sta.w list_scroll_table,x
    lda.b display_scratch_1
    sta.w list_scroll_table+2,x
    dec.b display_scratch_2
    bne .L16
    lda.w #$000C
    sta.b display_scratch_2
    lda.b display_scratch_1
    clc
    adc.w #$0004
    sta.b display_scratch_1
.L16:
    inx
    inx
    inx
    inx
    cpx.w #$00E0
    bne .L15
    tdc
.L17:
    sta.w list_scroll_table,x
    sta.w list_scroll_table+2,x
    inx
    inx
    cpx.w #$0100
    bne .L17
    tdc
    tax
    lda.w #$0060
    sta.b display_scratch_1
    lda.w #$000C
    sta.b display_scratch_2
.L18:
    lda.w #$0100
    sta.w list_scroll_start,x
    lda.b display_scratch_1
    sta.w list_scroll_start+2,x
    dec.b display_scratch_2
    bne .L19
    lda.w #$000C
    sta.b display_scratch_2
    lda.b display_scratch_1
    clc
    adc.w #$0004
    sta.b display_scratch_1
.L19:
    inx
    inx
    inx
    inx
    cpx.w #$00F0
    bne .L18
    tdc
    sep #$20
    rtl

; @routine C2:B8A4 BattleGfxOpenPictureStep
; WHAT IT DOES: A frame's step of the picture opening at the start of a battle: the light
; grows from the middle line up and down.
; HOW: While $E9F6 is set. The brightness goes up by one to 15. From line $E9F7 of the upper
; table at $EA31 upward, and from line $E9F8 of the lower at $EACB downward, the values from
; $E0 to $FF are written, each to two lines; then both edges move on by two. When the upper
; one reaches 0 the opening is over.
; WAITS: no.
; Entry: the carry, handed back if there is nothing to do.
; Exit: the carry of the last compare: true if the last value was $FF.
    %at($C2B8A4, $C2B844)
BattleGfxOpenPictureStep:
    lda.w opening_effect_on
    beq .L4
    lda.w battle_brightness
    and.b #$0F
    cmp.b #$0F
    beq .L1
    inc a
    sta.w battle_brightness
.L1:
    sep #$10
    lda.w opening_upper_edge
    asl a
    tay
    lda.w opening_lower_edge
    asl a
    tax
    lda.b #$E0
.L2:
    sta.w blitz_wanted+19,y
    sta.w opening_light_lines+1,y
    sta.w opening_light_lines+153,x
    sta.w opening_light_lines+155,x
    cmp.b #$FF
    beq .L3
    inc a
.L3:
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    bne .L2
    inc.w opening_lower_edge
    inc.w opening_lower_edge
    dec.w opening_upper_edge
    dec.w opening_upper_edge
    bne .L4
    stz.w opening_effect_on
.L4:
    rep #$10
    rtl
