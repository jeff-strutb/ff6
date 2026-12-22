; A character's level, hit points and magic points in the menu, and the limits they keep to.

; @routine C3:0C6C MenuVitals
; WHAT IT DOES: Writes a character's level, hit points and most hit points, and, if he has any
; use for them, magic points and most magic points; if not, blanks their place.
; HOW: The caller's list has five words with places in the tile map: level, hit points, their
; limit, magic points, their limit. The present points are first brought down to the limit. For
; the blank a text of twelve blanks is put together at $7E:9E89, whose place is three letters
; to the left of the magic points.
; WAITS: no.
; Entry: X is the list's address in bank $C3, the character's record at $67, the attribute at
; $29. Exit: carry set; clear only if the place for magic points is below 6.
    %at($C30C6C, $C30CD7)
MenuVitals:
    stx.b menu_scratch_address_3
    lda.b #$C3
    sta.b menu_scratch_word_1
    ldx.b menu_member_record
    lda.w menu_buttons_new,x
    jsr.w MenuNumberByte
    rep #$20
    lda.b [menu_scratch_address_3]
    tax
    sep #$20
    jsr.w MenuDigitsLastTwoOfThree
    ldx.b menu_member_record
    lda.w menu_buttons_repeating+1,x
    sta.b menu_scratch_word_2
    lda.w menu_buttons_before,x
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitHitPoints
    jsr.w MenuNumberWord
    ldy.w #$0004
    jsr.w MenuVitalsNumber
    ldy.b menu_member_record
    jsr.w MenuCapHitPoints
    lda.w menu_buttons_new+1,y
    sta.b menu_scratch_word_2
    lda.w menu_buttons_repeating,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuNumberWord
    ldy.w #$0002
    jsr.w MenuVitalsNumber
    jsr.w MenuHasMagic
    bcc .L1
    ldx.b menu_member_record
    lda.w menu_sprite_place+1,x
    sta.b menu_scratch_word_2
    lda.w menu_sprite_bits_place,x
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitMagicPoints
    jsr.w MenuNumberWord
    ldy.w #$0008
    jsr.w MenuVitalsNumber
    ldy.b menu_member_record
    jsr.w MenuCapMagicPoints
    lda.w menu_buttons_before+1,y
    sta.b menu_scratch_word_2
    lda.w menu_sprite_place,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuNumberWord
    ldy.w #$0006
    jmp.w MenuVitalsNumber
.L1:
    ldx.w #$9E8B
    stx.w WMADDL
    rep #$20
    ldy.w #$0006
    lda.b [menu_scratch_address_3],y
    sec
    sbc.w #$0006
    sta.l menu_built_text
    sep #$20
    ldx.w #$000C
    lda.b #$FF
.L2:
    sta.w WMDATA
    dex
    bne .L2
    stz.w WMDATA
    ldy.w #$9E89
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    rts

; @routine C3:0D21 MenuVitalsNumber
; WHAT IT DOES: Writes four digits at one of the places in the list of MenuVitals.
; HOW: The digits are the last four of the five at $F7.
; WAITS: no.
; Entry: Y is the offset in the list whose pointer is at $EF. Exit: carry set.
    %at($C30D21, $C30D8C)
MenuVitalsNumber:
    rep #$20
    lda.b [menu_scratch_address_3],y
    tax
    sep #$20
    jmp.w MenuDigitsLastFourOfFive

; @routine C3:0D2B MenuHasMagic
; WHAT IT DOES: Tells if a character has a use for magic points.
; HOW: Yes for everyone once the party owns an esper, and always for character 12; no for the
; ones after him. For the others, yes if one of their 54 spells at $1A6E is known in full.
; WAITS: no.
; Entry: A's high byte as the caller has it, the character's record at $67. Exit: carry set for
; yes; A's high byte is 0, or as it was if an esper decided it.
    %at($C30D2B, $C30D96)
MenuHasMagic:
    lda.w espers_owned
    ora.w espers_owned+1
    ora.w espers_owned+2
    ora.w espers_owned+3
    bne .L3
    ldx.b menu_member_record
    tdc
    lda.w zero_word,x
    cmp.b #$0C
    beq .L3
    bcs .L2
    sta.w WRMPYA
    lda.b #$36
    sta.w WRMPYB
    nop
    nop
    nop
    ldy.w #$0036
    ldx.w RDMPYL
.L1:
    lda.w spells_known,x
    cmp.b #$FF
    beq .L3
    inx
    dey
    bne .L1
.L2:
    clc
    rts
.L3:
    sec
    rts

; @routine C3:0D65 MenuAddBoost
; WHAT IT DOES: Adds to a limit of hit or magic points the share that equipment gives.
; HOW: The number is the low 14 bits; the top two choose the share by a jump table: 0 none, 1 a
; quarter, 2 a half, 3 an eighth.
; WAITS: no.
; Entry: the word at $F3. Exit: the sum at $F3.
    %at($C30D65, $C30DD0)
MenuAddBoost:
    rep #$20
    lda.b menu_scratch_word_2
    and.w #$3FFF
    sta.b menu_scratch_address_1
    lda.b menu_scratch_word_2
    and.w #$C000
    clc
    rol a
    rol a
    rol a
    rol a
    tax
    lda.b menu_scratch_address_1
    jmp.w (MenuBoostTable,x)

; @routine C3:0D86 MenuBoostNone
; WHAT IT DOES: Adds nothing to the number.
; HOW: Goes on through the halvings with 0.
; WAITS: no.
; Entry: the number at $E7. Exit: the sum at $F3.
    %at($C30D86, $C30DF1)
MenuBoostNone:
    tdc

; @routine C3:0D87 MenuBoostEighth
; WHAT IT DOES: Adds an eighth of the number.
; HOW: The first of three halvings.
; WAITS: no.
; Entry: A is the number, which is also at $E7. Exit: the sum at $F3.
    %at($C30D87, $C30DF2)
MenuBoostEighth:
    lsr a

; @routine C3:0D88 MenuBoostQuarter
; WHAT IT DOES: Adds a quarter of the number.
; HOW: The first of two halvings.
; WAITS: no.
; Entry: A is the number, which is also at $E7. Exit: the sum at $F3.
    %at($C30D88, $C30DF3)
MenuBoostQuarter:
    lsr a

; @routine C3:0D89 MenuBoostHalf
; WHAT IT DOES: Adds half of the number.
; HOW: One halving, then the sum.
; WAITS: no.
; Entry: A is the number, or what earlier halvings left of it; the number is at $E7. Exit: the
; sum at $F3.
    %at($C30D89, $C30DF4)
MenuBoostHalf:
    lsr a
    clc
    adc.b menu_scratch_address_1
    sta.b menu_scratch_word_2
    sep #$20
    rts

; @routine C3:0D92 MenuLimitHitPoints
; WHAT IT DOES: Keeps the number at $F3 to 9999.
; HOW: Unsigned compare.
; WAITS: no.
; Entry: the number at $F3. Exit: the same place.
    %at($C30D92, $C30DFD)
MenuLimitHitPoints:
    ldx.b menu_scratch_word_2
    cpx.w #$2710
    bcc .L1
    ldx.w #$270F
    stx.b menu_scratch_word_2
.L1:
    rts

; @routine C3:0D9F MenuLimitMagicPoints
; WHAT IT DOES: Keeps the number at $F3 to 999.
; HOW: Unsigned compare.
; WAITS: no.
; Entry: the number at $F3. Exit: the same place.
    %at($C30D9F, $C30E0A)
MenuLimitMagicPoints:
    ldx.b menu_scratch_word_2
    cpx.w #$03E8
    bcc .L1
    ldx.w #$03E7
    stx.b menu_scratch_word_2
.L1:
    rts

; The jump table of MenuAddBoost.
    %at($C30D7E, $C30DE9)
MenuBoostTable:
    dw lo16(MenuBoostNone)
    dw lo16(MenuBoostQuarter)
    dw lo16(MenuBoostHalf)
    dw lo16(MenuBoostEighth)
