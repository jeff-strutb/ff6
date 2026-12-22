; The battle's sprite list.

; @routine C1:07A3 BattleGfxClearSprites
; WHAT IT DOES: Takes the sprites of the last frame off the screen before the next ones
; are drawn.
; HOW: Places them at line $E0. The hundred and seven sprites from $0320 on are written
; as eight runs side by side and three more; the last nine of the list are not touched.
; Their high bits, 27 bytes from $0501, are zeroed, all but the bit that makes the
; last sprite of the 28th byte a large one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C107A3, $C1078B)
BattleGfxClearSprites:
    sep #$10
    tdc
    tax
.L1:
    sta.w sprite_high_bits+1,x
    inx
    cpx.b #$1B
    bne .L1
    lda.b #$80
    sta.w sprite_high_bits+28
    rep #$20
    tdc
    tax
    lda.w #$E0E0
.L2:
    sta.w sprite_table+32,x
    sta.w sprite_table+84,x
    sta.w sprite_table+136,x
    sta.w sprite_table+188,x
    sta.w sprite_table+240,x
    sta.w sprite_table+292,x
    sta.w sprite_table+344,x
    sta.w sprite_table+396,x
    inx
    inx
    inx
    inx
    cpx.b #$34
    bne .L2
    sta.w sprite_table+448
    sta.w sprite_table+452
    sta.w sprite_table+456
    tdc
    sep #$20
    rep #$10
    rts
