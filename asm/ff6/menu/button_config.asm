; The Japanese version's screen where the player says which button does what.

if !JP
; @routine_jp C3:47AB MenuStepButtons
; WHAT IT DOES: Step $4A of the menu loop: left and right change the button of the line under
; the hand. Start puts the layout in force and goes back to the settings, but only when every
; one of the six buttons has some work; if not, it buzzes.
; HOW: The check looks for the numbers 1 to 6 among the seven lines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C347AB, $C347AB)
MenuStepButtons:
    jsr.w MenuAskLayer3
    jsr.w MenuButtonsHandMove
    lda.b menu_buttons_new+1
    bit.b #$10
    beq .J1
    jsr.w MenuButtonsCheck
    sta.b menu_scratch_byte_1
    bne .J4
    jsr.w MenuSoundChosen
    jsr.w MenuPadsOwnLayout
    lda.b #$0D
    sta.b menu_step_next
    stz.b menu_step
    rts
.J1:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .J2
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .J3
.J2:
    jmp.w MenuButtonsChange
.J3:
    rts
.J4:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts
endif

if !JP
; @routine_jp C3:4A2C MenuButtonsDraw
; WHAT IT DOES: Draws the button screen: two windows, the heading and names of the lines, and
; the seven lines of choices.
; HOW: Clears the maps, draws and sends the frames, writes the texts and sends both text maps.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34A2C, $C34A2C)
MenuButtonsDraw:
    ldy.w #$4A7C
    jsr.w MenuWindowHere
    ldy.w #$4A80
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #$5021
    ldy.w #$0010
    jsr.w MenuTextListTall
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #$5031
    ldy.w #$000E
    jsr.w MenuTextList
    jsr.w MenuButtonsLineFirst
    jsr.w MenuButtonsLineSecond
    jsr.w MenuButtonsLineThird
    jsr.w MenuButtonsDrawFourth
    jsr.w MenuButtonsDrawFifth
    jsr.w MenuButtonsDrawSixth
    jsr.w MenuButtonsDrawSeventh
    jsr.w MenuSendLayer1
    jmp.w MenuSendLayer3
endif

if !JP
; @routine_jp C3:4A84 MenuButtonsLineSpacing
; WHAT IT DOES: Sets up the line by line effect that spreads the text lines of this screen.
; HOW: Transfer channel 5 writes the third layer's scroll down from the table at C3:4AA3; the
; channel's bit is added to those the vertical blank switches on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34A84, $C34A84)
MenuButtonsLineSpacing:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #$4AA3
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts
endif

if !JP
; @routine_jp C3:4AF6 MenuButtonsLineFirst
; WHAT IT DOES: Draws the first line of buttons, with the chosen one lit.
; HOW: All six choices, then the text for the number in the upper half of $1D50 over them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34AF6, $C34AF6)
MenuButtonsLineFirst:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$503F
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout
    and.b #$F0
    lsr a
    lsr a
    lsr a
    tax
    rep #$20
    lda.l button_1_texts,x
    sta.b menu_scratch_address_1
    sep #$20
endif

if !JP
; @routine_jp C3:4B17 MenuButtonsDrawChosen
; WHAT IT DOES: Draws the chosen button of a line in white.
; HOW: Gives the text pointer its bank and goes on into the text writer.
; WAITS: no.
; Entry: the text's address at $E7; carry. Exit: carry as the text writer leaves it.
    %at($C34B17, $C34B17)
MenuButtonsDrawChosen:
    lda.b #$C3
    sta.b menu_scratch_bank_1
    lda.b #$20
    sta.b menu_text_attribute
    jmp.w MenuTextTall
endif

if !JP
; @routine_jp C3:4B22 MenuButtonsLineSecond
; WHAT IT DOES: Draws the second line of buttons, with the chosen one lit.
; HOW: As the first, with the lower half of $1D50.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34B22, $C34B22)
MenuButtonsLineSecond:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$504B
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l button_2_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    jmp.w MenuButtonsDrawChosen
endif

if !JP
; @routine_jp C3:4B44 MenuButtonsLineThird
; WHAT IT DOES: Draws the third line of buttons, with the chosen one lit.
; HOW: As the first, with the upper half of $1D51.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34B44, $C34B44)
MenuButtonsLineThird:
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$5057
    ldy.w #$000C
    jsr.w MenuTextListTall
    tdc
    lda.w config_button_layout+1
    and.b #$F0
    lsr a
    lsr a
    lsr a
    tax
    rep #$20
    lda.l button_3_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    jmp.w MenuButtonsDrawChosen
endif
