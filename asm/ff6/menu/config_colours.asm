; The colour bars of the settings: taking a colour apart, changing it, putting it to use.

; @routine C3:3F3C MenuConfigChangeRed
; WHAT IT DOES: Changes the red part of the colour under the bars.
; HOW: Takes the colour apart, changes the part at $E2 by one, puts the colour together again
; and sets it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33F3C, $C3405C)
MenuConfigChangeRed:
    jsr.w MenuColourTakeApart
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b menu_scratch_byte_3
    cmp.b #$1F
    beq .L2
    inc.b menu_scratch_byte_3
    bra .L2
.L1:
    lda.b menu_scratch_byte_3
    beq .L2
    dec.b menu_scratch_byte_3
.L2:
    jsr.w MenuColourPutTogether
    jmp.w MenuConfigSetColour

; @routine C3:3F5B MenuConfigChangeGreen
; WHAT IT DOES: Changes the green part of the colour under the bars.
; HOW: The same with the part at $E1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33F5B, $C3407B)
MenuConfigChangeGreen:
    jsr.w MenuColourTakeApart
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b menu_scratch_byte_2
    cmp.b #$1F
    beq .L2
    inc.b menu_scratch_byte_2
    bra .L2
.L1:
    lda.b menu_scratch_byte_2
    beq .L2
    dec.b menu_scratch_byte_2
.L2:
    jsr.w MenuColourPutTogether
    jmp.w MenuConfigSetColour

; @routine C3:3F7A MenuConfigChangeBlue
; WHAT IT DOES: Changes the blue part of the colour under the bars.
; HOW: The same with the part at $E0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33F7A, $C3409A)
MenuConfigChangeBlue:
    jsr.w MenuColourTakeApart
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b menu_scratch_byte_1
    cmp.b #$1F
    beq .L2
    inc.b menu_scratch_byte_1
    bra .L2
.L1:
    lda.b menu_scratch_byte_1
    beq .L2
    dec.b menu_scratch_byte_1
.L2:
    jsr.w MenuColourPutTogether
    jmp.w MenuConfigSetColour

; @routine C3:3F99 MenuLetterColourSet
; WHAT IT DOES: Gives the menu's letters the colour the player has chosen.
; HOW: The word at $1D55 goes to three places in the copy of colour memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33F99, $C340B9)
MenuLetterColourSet:
    rep #$20
    lda.w text_colour_chosen
    sta.l menu_colours+6
    sta.l menu_colours+42
    sta.l menu_colours+46
    sep #$20
    rts

; @routine C3:3FAD MenuWindowColoursRefresh
; WHAT IT DOES: Copies a window design's seven colours into palette 7 of the colour copy.
; HOW: 14 bytes by words from $1D57.
; WAITS: no.
; Entry: Y the design's offset in the table of colours. Exit: nothing.
    %at($C33FAD, $C340CD)
MenuWindowColoursRefresh:
    ldx.b zero_word
    rep #$20
.L1:
    lda.w window_colours_own,y
    sta.l menu_colours+226,x
    iny
    iny
    inx
    inx
    cpx.w #$000E
    bne .L1
    sep #$20
    rts

; @routine C3:3FC4 MenuConfigSetColour
; WHAT IT DOES: Puts the changed colour among the player's settings and on the screen.
; HOW: With a window colour chosen, 1 to 7 in bits 3 to 5 of $1D54, it goes to that place of
; the design's row at $1D57 and the row is copied to the palettes; else it is the letters' colour.
; WAITS: no.
; Entry: the colour at $9A. Exit: nothing.
    %at($C33FC4, $C340E4)
MenuConfigSetColour:
    tdc
    lda.w config_display
    and.b #$0F
    sta.w WRMPYA
    lda.b #$0E
    sta.w WRMPYB
    lda.w config_other
    and.b #$38
    beq .L1
    lsr a
    lsr a
    clc
    adc.w RDMPYL
    tax
    lda.b config_colour_mixed
    sta.w text_colour_chosen,x
    lda.b config_colour_mixed+1
    sta.w text_colour_chosen+1,x
    ldy.w RDMPYL
    jsr.w MenuWindowColoursRefresh
    bra .L2
.L1:
    ldy.b config_colour_mixed
    sty.w text_colour_chosen
    jsr.w MenuLetterColourSet
.L2:
    jmp.w MenuConfigShowColour

; @routine C3:41C3 MenuConfigShowColour
; WHAT IT DOES: Draws the three bars for the colour that is chosen for change.
; HOW: Finds the colour, the letters' at $1D55 or one of the window design's, and keeps it at
; $9A. It is taken apart again before each bar, since the number writer uses $E0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C341C3, $C342A4)
MenuConfigShowColour:
    jsr.w MenuConfigColourBarFrames
    tdc
    lda.w config_display
    and.b #$0F
    sta.w WRMPYA
    lda.b #$0E
    sta.w WRMPYB
    lda.w config_other
    and.b #$38
    beq .L1
    lsr a
    lsr a
    clc
    adc.w RDMPYL
    tax
    ldy.w text_colour_chosen,x
    bra .L2
.L1:
    ldy.w text_colour_chosen
.L2:
    sty.b config_colour_mixed
    jsr.w MenuColourTakeApart
    jsr.w MenuConfigBarBlue
    jsr.w MenuColourTakeApart
    jsr.w MenuConfigBarGreen
    jsr.w MenuColourTakeApart
    jmp.w MenuConfigBarRed

; @routine C3:41FE MenuColourTakeApart
; WHAT IT DOES: Takes a colour apart: red to $E2, green to $E1, blue to $E0, each 0 to 31.
; HOW: Works on a copy at $E7.
; WAITS: no.
; Entry: the colour at $9A. Exit: nothing.
    %at($C341FE, $C342DF)
MenuColourTakeApart:
    ldy.b config_colour_mixed
    sty.b menu_scratch_address_1
    lda.b menu_scratch_address_1
    and.b #$1F
    sta.b menu_scratch_byte_3
    lda.b menu_scratch_address_1+1
    and.b #$7C
    lsr a
    lsr a
    sta.b menu_scratch_byte_1
    rep #$20
    lda.b menu_scratch_address_1
    and.w #$03E0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b menu_scratch_byte_2
    rts

; @routine C3:4221 MenuColourPutTogether
; WHAT IT DOES: Makes a colour of its parts.
; HOW: Blue and red are put into the word at $E7, green is moved up five bits and joined to it.
; WAITS: no.
; Entry: red at $E2, green at $E1, blue at $E0. Exit: the colour at $9A.
    %at($C34221, $C34302)
MenuColourPutTogether:
    lda.b menu_scratch_byte_1
    asl a
    asl a
    sta.b menu_scratch_address_1+1
    lda.b menu_scratch_byte_3
    sta.b menu_scratch_address_1
    tdc
    lda.b menu_scratch_byte_2
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b menu_scratch_address_1
    sta.w config_colour_mixed
    sep #$20
    rts

; @routine C3:423D MenuConfigBarRed
; WHAT IT DOES: Draws the bar and number of the red part.
; HOW: The bar's place in the tile map becomes the place word of a text; the rest is common.
; WAITS: no.
; Entry: the part at $E2. Exit: nothing.
    %at($C3423D, $C3431E)
MenuConfigBarRed:
    rep #$20
    lda.w #$452F
    sta.l menu_built_text
    sep #$20
    lda.b menu_scratch_byte_3
    ldx.w #$4529
    jmp.w MenuConfigBar

; @routine C3:4250 MenuConfigBarGreen
; WHAT IT DOES: Draws the bar and number of the green part.
; HOW: The same, two lines further down.
; WAITS: no.
; Entry: the part at $E1. Exit: nothing.
    %at($C34250, $C34331)
MenuConfigBarGreen:
    rep #$20
    lda.w #$45AF
    sta.l menu_built_text
    sep #$20
    lda.b menu_scratch_byte_2
    ldx.w #$45A9
    jmp.w MenuConfigBar

; @routine C3:4263 MenuConfigBarBlue
; WHAT IT DOES: Draws the bar and number of the blue part.
; HOW: The same, four lines further down.
; WAITS: no.
; Entry: the part at $E0. Exit: nothing.
    %at($C34263, $C34344)
MenuConfigBarBlue:
    rep #$20
    lda.w #$462F
    sta.l menu_built_text
    sep #$20
    lda.b menu_scratch_byte_1
    ldx.w #$4629
    jmp.w MenuConfigBar

; @routine C3:4276 MenuConfigBar
; WHAT IT DOES: Draws one colour bar and its number.
; HOW: The number is written first. Then the bar is built as a text at $7E:9E8B through the
; work RAM port: a full tile for every four, one tile of a table for what is left over, and
; the end; it is written over the empty frame in the bars' palette.
; WAITS: no.
; Entry: A the value, 0 to 31; X the number's place in the tile map; the bar's
; place at $7E:9E89. Exit: nothing.
    %at($C34276, $C34357)
MenuConfigBar:
    pha
    pha
    phx
    jsr.w MenuNumberByte
    plx
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuDigitsLastTwoOfThree
    ldx.w #$9E8B
    stx.w WMADDL
    pla
    xba
    lda.b zero_word
    xba
    lsr a
    lsr a
    tax
    beq .L2
if !JP == 0
.L1:
    lda.b #$F8
else
.J1:
    lda.b #$18
endif
    sta.w WMDATA
    dex
if !JP == 0
    bne .L1
else
    bne .J1
endif
.L2:
    pla
    and.b #$03
    tax
    lda.l config_bar_ends,x
    sta.w WMDATA
    stz.w WMDATA
    lda.b #$30
    sta.b menu_text_attribute
    jmp.w .L3
.L3:
    ldy.w #$9E89
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    rts
