; The settings screen with its two pages, and the windows' colours as the game comes with them.

; @routine C3:22C5 MenuStepSettings
; WHAT IT DOES: Menu step $0E: the settings screen.
; HOW: $4A is the page, 0 or 1. Down on the first page's last row and up on the second one's first
; slide the pages. Otherwise the cursor moves, B fades out to the main menu, left and right
; change the setting, and A does what the row's entry in its page's table of routines says.
; L and R go to the other page. The test for the last row does not look at the page; the second
; one has too few rows for it to matter.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C322C5, $C32325)
MenuStepSettings:
    jsr.w MenuAskLayer1Both
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L1
    lda.b menu_hand_row
if !JP == 0
    cmp.b #$08
else
    cmp.b #$09
endif
    bne .L1
    lda.b #$50
    sta.b menu_step
    lda.b #$11
    sta.b menu_wait_frames
    jsr.w MenuSoundHand
    rts
.L1:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L2
    lda.b menu_hand_row
    bne .L2
    lda.b menu_list_first_row
    beq .L2
    lda.b #$51
    sta.b menu_step
    lda.b #$11
    sta.b menu_wait_frames
    jsr.w MenuSoundHand
    rts
.L2:
    lda.b menu_list_first_row
    beq .L3
    jsr.w MenuConfigTwoHandMove
    bra .L4
.L3:
    jsr.w MenuConfigHandMove
.L4:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L5
    jsr.w MenuSoundHandAlways
    lda.b #$04
    sta.b menu_step_next
    stz.b menu_step
    rts
.L5:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L6
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L7
.L6:
    jmp.w MenuConfigChange
.L7:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L8
    jmp.w .L9
.L8:
    jmp.w MenuSettingsOtherPage
.L9:
    lda.b menu_hand_row
    sta.b menu_row_kept
    lda.b menu_list_first_row
    bne MenuSettingsSecondPageAct
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuSettingsFirstPageActTable,x)

; @routine C3:2341 MenuSettingNoAction
; WHAT IT DOES: What A does on the settings that left and right alone can change: nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32341, $C323A1)
MenuSettingNoAction:
    rts

; @routine C3:2342 MenuSettingsSecondPageAct
; WHAT IT DOES: Does what A means on the row the cursor is at, on the second page.
; HOW: Jumps by the page's table of routines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32342, $C323A2)
MenuSettingsSecondPageAct:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuSettingsSecondPageActTable,x)

; @routine C3:2368 MenuSettingCommands
; WHAT IT DOES: A on the setting for the battle commands: opens the screen that puts them on the buttons.
; HOW: Only with bit 7 of $1D4D set, the setting's second choice. Step $47 follows the fade.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32368, $C323CA)
MenuSettingCommands:
    lda.w config_battle
    bit.b #$80
    beq MenuSettingNoAction
    jsr.w MenuSoundChosen
    lda.b #$47
    sta.b menu_step_next
    stz.b menu_step
    rts

; @routine C3:2379 MenuSettingController
; WHAT IT DOES: A on the ninth row of the first page. In the US version that is the setting for one pad or
; two, and A opens the screen that gives each character a pad. In the Japanese version it is
; another setting for the pad, and A opens its screen.
; HOW: Only if the setting's second choice is on: bit 7 of $1D54 and step $4B in the US version, bit 6
; and step $49 in the Japanese.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32379, $C323DB)
MenuSettingController:
    lda.w config_other
if !JP == 0
    bpl MenuSettingNoAction
    jsr.w MenuSoundChosen
    lda.b #$4B
    sta.b menu_step_next
    stz.b menu_step
    rts
else
    bit.b #$40
    beq MenuSettingNoAction
    jsr.w MenuSoundChosen
    lda.b #$49
    sta.b menu_step_next
    stz.b menu_step
    rts
endif

if !JP
; @routine_jp C3:23EC MenuSettingTwoPads
; WHAT IT DOES: A on the setting for one pad or two: opens the screen that gives each character a pad.
; HOW: Only with two pads chosen, bit 7 of $1D54. Step $4B follows the fade.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C323EC, $C323EC)
MenuSettingTwoPads:
    lda.w config_other
    bpl MenuSettingNoAction
    jsr.w MenuSoundChosen
    lda.b #$4B
    sta.b menu_step_next
    stz.b menu_step
    rts
endif

; @routine C3:2388 MenuSettingColourReset
; WHAT IT DOES: A on the colour rows of the second page: puts the chosen colours back to those the game
; comes with.
; HOW: Bits 3 to 5 of $1D54 say what is being coloured: 0 the text, which goes back to white, else
; the window, whose whole palette is loaded and shown. Then the colour bars are drawn anew.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32388, $C323FB)
MenuSettingColourReset:
    jsr.w MenuSoundChosen
    lda.w config_other
    and.b #$38
    beq .L1
    jsr.w MenuWindowColoursReset
    jsr.w MenuWindowDesignSet
    jmp.w MenuConfigShowColour
.L1:
    ldy.w #$7FFF
    sty.w text_colour_chosen
    jsr.w MenuLetterColourSet
    jmp.w MenuConfigShowColour

; @routine C3:23A7 MenuWindowColoursReset
; WHAT IT DOES: Puts the colours of the window style in use back to those the game comes with.
; HOW: Seven colours, 14 bytes, go from the ROM's palettes, 32 bytes apart, to the player's own at $1D57,
; 14 bytes apart, and through the work RAM port to the colours at $7E:312B that are shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C323A7, $C3241A)
MenuWindowColoursReset:
    tdc
    lda.w config_display
    and.b #$0F
    rep #$20
    tay
    stz.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
.L1:
    dey
    bmi .L2
    lda.w #$000E
    clc
    adc.b menu_scratch_address_2
    sta.b menu_scratch_address_2
    lda.w #$0020
    clc
    adc.b menu_scratch_bank_2
    sta.b menu_scratch_bank_2
    bra .L1
.L2:
    ldx.w #$312B
    stx.w WMADDL
    lda.b menu_scratch_address_2
    tay
    lda.b menu_scratch_bank_2
    tax
    sep #$20
    lda.b #$0E
    sta.b menu_scratch_bank_1
.L3:
    lda.l starting_window_colours,x
    sta.w window_colours_own,y
    sta.w WMDATA
    inx
    iny
    dec.b menu_scratch_bank_1
    bne .L3
    rts

; @routine C3:23EC MenuSettingsOtherPage
; WHAT IT DOES: On the settings screen, goes to the other page with L or R.
; HOW: The page at $4A changes between 0 and 1, the cursor goes to the first row, and the layer jumps to
; the page without sliding.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C323EC, $C3245F)
MenuSettingsOtherPage:
    lda.b menu_buttons_new
    bit.b #$10
    bne .L1
    bit.b #$20
    beq .L3
.L1:
    jsr.w MenuSoundHand
    stz.b menu_row_kept
    lda.b menu_list_first_row
    bne .L2
    lda.b #$01
    sta.b menu_list_first_row
    jmp.w MenuConfigShowPageTwo
.L2:
    stz.b menu_list_first_row
    jsr.w MenuConfigShowPageOne
.L3:
    rts

; The jump table of MenuStepSettings.
    %at($C3234A, $C323AA)
MenuSettingsFirstPageActTable:
if !JP
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingCommands)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingController)
    dw lo16(MenuSettingTwoPads)
else
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingCommands)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingController)
endif

; The jump table of MenuSettingsSecondPageAct.
    %at($C3235C, $C323BE)
MenuSettingsSecondPageActTable:
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingNoAction)
    dw lo16(MenuSettingColourReset)
    dw lo16(MenuSettingColourReset)
    dw lo16(MenuSettingColourReset)
    dw lo16(MenuSettingColourReset)
