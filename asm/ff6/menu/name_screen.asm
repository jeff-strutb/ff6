; What the screen for naming a character shows: windows, letters, name, portrait and line effects.

; @routine C3:66D8 MenuNamePortraitStart
; WHAT IT DOES: Starts the portrait of the character being named, in the upper left corner.
; HOW: The portrait task in group 3 with the first member's picture, 16 dots across and down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C366D8, $C36DFC)
MenuNamePortraitStart:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #ver($0B8C,$0BF7)
    sta.w menu_task_animation,x
    lda.w #$0010
    sta.w menu_task_across,x
    lda.w #$0010
    sta.w menu_task_down,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    plb
    rts

; @routine C3:6705 MenuNameScreenDraw
; WHAT IT DOES: Draws the screen for naming a character and sends it to video memory.
; HOW: Four windows on layer 2 in the US version, three in the Japanese one; the table of letters
; on layer 1, 7 rows, or 16 and 4 on the next screen; the name; in the US version a line that asks
; for it. The screens of layer 1 are sent three times, overlapping.
; WAITS: no; the screen is off.
; Entry: the character's record at $67. Exit: nothing.
    %at($C36705, $C36E29)
MenuNameScreenDraw:
    jsr.w MenuClearLayer2
    ldy.w #ver($6765,$6E8C)
    jsr.w MenuWindowHere
    ldy.w #ver($6769,$6E90)
    jsr.w MenuWindowHere
    ldy.w #ver($676D,$6E94)
    jsr.w MenuWindowHere
if !JP == 0
    ldy.w #$6761
    jsr.w MenuWindowHere
endif
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuClearLayer1Third
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($395B,$385B)
    ldy.w #$E8C8
    sty.b menu_scratch_address_1
    lda.b #$D8
    sta.b menu_scratch_bank_1
if !JP == 0
    lda.b #$07
else
    lda.b #$10
endif
    sta.b menu_scratch_entry
    jsr.w MenuNameLettersDraw
if !JP
    ldx.w #$485B
    ldy.w #$E968
    sty.b menu_scratch_address_1
    lda.b #$D8
    sta.b menu_scratch_bank_1
    lda.b #$04
    sta.b menu_scratch_entry
else
    jsr.w MenuNameWrite
endif
if !JP
    jsr.w MenuNameLettersDraw
else
    ldy.w #$68E3
    jsr.w MenuTextHere
endif
if !JP
    jsr.w MenuNameWrite
endif
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer1Second
    jsr.w MenuSendLayer1Third
    jsr.w MenuClearLayer3
    jmp.w MenuSendLayer3

; @routine C3:675B MenuNameWrite
; WHAT IT DOES: Writes the name as it stands on the naming screen.
; HOW: The common writer of names, at its place.
; WAITS: no.
; Entry: carry as the caller has it, the character's record at $67. Exit: carry as the text writer
; leaves it.
    %at($C3675B, $C36E86)
MenuNameWrite:
    ldy.w #ver($4229,$40E9)
    jmp.w MenuNameDraw

; @routine C3:67BF MenuNameLettersDraw
; WHAT IT DOES: Draws the table of letters: rows of ten, with a gap after the fifth.
; HOW: Two tiles to a letter, as in the Japanese text writer: codes from $53 have a blank above;
; $49 to $52 are drawn as the kana $17 further on with the mark $52, $20 to $48 as the kana $40
; further on with the mark $51; below $20 the mark stays as it was. The US version's letters are all
; of the first kind.
; WAITS: no.
; Entry: X is the place in the map in bank $7E, the letters at $E7, the rows at $E5, the attribute at
; $29. Exit: the carry of the last sum of places, which is clear.
    %at($C367BF, $C36EE6)
MenuNameLettersDraw:
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.b zero_word
.L1:
    lda.b #$0A
    sta.b menu_scratch_row
    ldx.b zero_word
.L2:
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_byte_1
    phy
    cmp.b #$53
    bcc .L3
    lda.b #$FF
    sta.b menu_scratch_byte_2
    bra .L5
.L3:
    cmp.b #$49
    bcc .L4
    lda.b #$52
    sta.b menu_scratch_byte_2
    lda.b menu_scratch_byte_1
    clc
    adc.b #$17
    sta.b menu_scratch_byte_1
    bra .L5
.L4:
    cmp.b #$20
    bcc .L5
    lda.b #$51
    sta.b menu_scratch_byte_2
    lda.b menu_scratch_byte_1
    clc
    adc.b #$40
    sta.b menu_scratch_byte_1
.L5:
    txy
    lda.b menu_scratch_byte_2
    sta.b [menu_scratch_address_2],y
    iny
    lda.b menu_text_attribute
    sta.b [menu_scratch_address_2],y
    rep #$20
    txa
    clc
    adc.w #$0040
    tay
    sep #$20
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    iny
    lda.b menu_text_attribute
    sta.b [menu_scratch_address_2],y
    inx
    inx
    inx
    inx
    ply
    iny
    lda.b menu_scratch_row
    cmp.b #$06
    bne .L6
    inx
    inx
.L6:
    dec.b menu_scratch_row
    bne .L2
    rep #$20
    lda.b menu_scratch_address_2
    clc
    adc.w #$0080
    sta.b menu_scratch_address_2
    sep #$20
    dec.b menu_scratch_entry
    bne .L1
    rts

; @routine C3:683C MenuNameLineEffects
; WHAT IT DOES: Sets up the scrolling of layer 1 on the naming screen, line by line.
; HOW: Channel 5 gives the scroll down from a list copied to $7E:9BC9, so that the Japanese version
; can change it to turn pages; channel 6 gives the scroll across from a list in ROM. Bits 5 and 6 of
; $43 ask for both.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3683C, $C36F63)
MenuNameLineEffects:
    ldx.b zero_word
.L1:
    lda.l name_table_scroll_start,x
    sta.l menu_line_scroll_table,x
    inx
    cpx.w #$000D
    bne .L1
    lda.b #$02
    sta.w DMAP5
    lda.b #$0E
    sta.w BBAD5
    ldy.w #$9BC9
    sty.w A1T5L
    lda.b #$7E
    sta.w A1B5
    lda.b #$7E
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    lda.b #$02
    sta.w DMAP6
    lda.b #$0D
    sta.w BBAD6
    ldy.w #ver($6889,$6FB0)
    sty.w A1T6L
    lda.b #$C3
    sta.w A1B6
    lda.b #$C3
    sta.w DASB6
    lda.b #$40
    tsb.b menu_table_channels
    rts
