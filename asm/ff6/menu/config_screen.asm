; The settings screen: drawing its two pages, going from one to the other, its arrow.

; @routine C3:389E MenuConfigDraw
; WHAT IT DOES: Draws both pages of the settings: windows, headings, every choice as it is set,
; the colour bars, and starts the arrow that shows there is another page.
; HOW: Clears the maps, draws the frames and sends them, writes the texts by palette, has each
; setting drawn by its own routine and sends the two text maps. The hand is laid out for the
; first page. The Japanese version has one setting more, the button layout.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3389E, $C3396F)
MenuConfigDraw:
    lda.b #$02
    sta.w BG1SC
    ldy.w #$FFFB
    sty.b menu_layer3_down
    jsr.w MenuClearLayer2
    ldy.w #ver($39E2,$3AB6)
    jsr.w MenuWindowHere
    ldy.w #ver($39E6,$3ABA)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuConfigBarColours
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($49A1,$4E8F)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($4993,$4E81)
    ldy.w #$000E
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($4903,$4DF5)
    ldy.w #$0004
    jsr.w MenuTextList
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($4907,$4DF9)
    ldy.w #$0004
    jsr.w MenuTextList
    jsr.w MenuConfigShowBattleMode
    jsr.w MenuConfigShowBattleSpeed
if !JP
    jsr.w MenuConfigShowMessageSpeed
else
    jsr.w MenuConfigShowMessageSpeed
endif
if !JP
    jsr.w MenuConfigShowCommandSet
else
    jsr.w MenuConfigShowCommandSet
endif
if !JP
    jsr.w MenuConfigShowGauge
else
    jsr.w MenuConfigShowGauge
endif
if !JP
    jsr.w MenuConfigShowSound
else
    jsr.w MenuConfigShowSound
endif
if !JP
    jsr.w MenuConfigShowCursor
else
    jsr.w MenuConfigShowCursor
endif
if !JP
    jsr.w MenuConfigShowReequip
else
    jsr.w MenuConfigShowReequip
endif
if !JP
    jsr.w MenuConfigShowButtons
endif
    jsr.w MenuConfigShowPads
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($4A1C,$4EF4)
    ldy.w #$0006
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    jsr.w MenuConfigColourBarFrames
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($4A28,$4F00)
    ldy.w #$000C
    jsr.w MenuTextList
    jsr.w MenuConfigShowMagicOrder
    jsr.w MenuConfigShowDesign
    jsr.w MenuConfigShowColourChoice
    jsr.w MenuConfigShowColour
    jsr.w MenuConfigShowPageOne
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer3
    lda.b #$01
    ldy.w #lo16(MenuConfigArrowTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:3950 MenuConfigColourBarFrames
; WHAT IT DOES: Draws the frames of the three colour bars, empty.
; HOW: A list of three texts in the bars' own palette.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33950, $C33A24)
MenuConfigColourBarFrames:
    lda.b #$30
    sta.b menu_text_attribute
    ldx.w #ver($4A22,$4EFA)
    ldy.w #$0006
    jsr.w MenuTextList
    rts

; @routine C3:395E MenuConfigBarColours
; WHAT IT DOES: Puts the 16 colours of the settings screen's bars into colour memory, from
; colour 64 on, and into the copy in work RAM.
; HOW: Each word goes to the copy and then to the colour port, low byte first.
; WAITS: no; the screen is dark.
; Entry: nothing. Exit: nothing.
    %at($C3395E, $C33A32)
MenuConfigBarColours:
    ldx.b zero_word
    lda.b #$40
    sta.w CGADD
.L1:
    rep #$20
    lda.l config_bar_colours,x
    sta.l colosseum_arena_colours,x
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    inx
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C3:3980 MenuConfigArrowTask
; WHAT IT DOES: Task of the arrow that points to the other page of the settings.
; HOW: Jump table by the task's state: set up, then go on.
; WAITS: no.
; Entry: A twice the state. Exit: carry set, the task goes on.
    %at($C33980, $C33A54)
MenuConfigArrowTask:
    tax
    jmp.w (MenuConfigArrowStateTable,x)

; @routine C3:3988 MenuConfigArrowStart
; WHAT IT DOES: First round of the arrow's task: gives the arrow its place in the middle and
; begins its pictures, which know themselves if they are drawn at the bottom or at the top.
; HOW: Picture list, place and bank go into the task's row; the state goes up by one and the
; same round goes on with the second state's work. The list's address leaves its high byte in
; A, so on page two the index of that work would be wrong; the task always starts on page one.
; WAITS: no.
; Entry: the task at $2D. Exit: carry set, the task goes on.
    %at($C33988, $C33A5C)
MenuConfigArrowStart:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($39CB,$3A9F)
    sta.w menu_task_animation,x
    lda.w #$0078
    sta.w menu_task_across,x
    lda.w #$0018
    sta.w menu_task_down,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin

; @routine C3:39AB MenuConfigArrowGoOn
; WHAT IT DOES: Shows the blinking arrow: at the bottom on the first page, at the top on the second.
; HOW: Picks one of two picture lists by the page at $4A and has it drawn.
; WAITS: no.
; Entry: A, whose high byte is 0 when the task's own table came here; the task at $2D.
; Exit: carry set, the task goes on.
    %at($C339AB, $C33A7F)
MenuConfigArrowGoOn:
    ldy.b menu_task_slot
    lda.b menu_list_first_row
    beq .L1
    lda.b #$02
    bra .L2
.L1:
    tdc
.L2:
    tax
    rep #$20
    lda.l config_arrow_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts

; @routine C3:39EA MenuConfigShowPageTwo
; WHAT IT DOES: Shows the second page of the settings, with the hand laid out for it.
; HOW: The text layer is scrolled down by one page.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C339EA, $C33ABE)
MenuConfigShowPageTwo:
    ldy.w #$00FB
    sty.b menu_layer1_down
    jsr.w MenuConfigTwoHandLayout
    jmp.w MenuConfigTwoHandPlace

; @routine C3:39F5 MenuConfigShowPageOne
; WHAT IT DOES: Shows the first page of the settings, with the hand laid out for it.
; HOW: The text layer is scrolled to its top.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C339F5, $C33AC9)
MenuConfigShowPageOne:
    ldy.w #$FFFB
    sty.b menu_layer1_down
    jsr.w MenuConfigHandLayout
    jmp.w MenuConfigHandPlace

; @routine C3:3A00 MenuStepConfigScrollDown
; WHAT IT DOES: Step $50 of the menu loop: scrolls from the first page of the settings to the second.
; HOW: 16 dots a frame while the time at $20 runs; then the page is shown at its exact place and
; the settings step comes next. On the second page already, only the step is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33A00, $C33AD4)
MenuStepConfigScrollDown:
    lda.b menu_wait_frames
    beq .L1
    lda.b menu_list_first_row
    bne .L2
    rep #$20
    lda.b menu_layer1_down
    clc
    adc.w #$0010
    sta.b menu_layer1_down
    sep #$20
    rts
.L1:
    lda.b #$01
    sta.b menu_list_first_row
    jsr.w MenuConfigShowPageTwo
.L2:
    lda.b #$0E
    sta.b menu_step
    rts

; @routine C3:3A21 MenuStepConfigScrollUp
; WHAT IT DOES: Step $51 of the menu loop: scrolls from the second page of the settings back to
; the first, where the hand comes to stand at the last row.
; HOW: 16 dots a frame while the time at $20 runs; then the page is shown at its exact place.
; On the first page already, only the step is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33A21, $C33AF5)
MenuStepConfigScrollUp:
    lda.b menu_wait_frames
    beq .L1
    lda.b menu_list_first_row
    beq .L2
    rep #$20
    lda.b menu_layer1_down
    sec
    sbc.w #$0010
    sta.b menu_layer1_down
    sep #$20
    rts
.L1:
    stz.b menu_list_first_row
    ldy.w #$FFFB
    sty.b menu_layer1_down
    jsr.w MenuConfigHandLayout
if !JP == 0
    lda.b #$08
else
    lda.b #$09
endif
    sta.b menu_hand_row
    jsr.w MenuConfigHandPlace
.L2:
    lda.b #$0E
    sta.b menu_step
    rts

; @routine C3:3A4C MenuConfigMaskOn
; WHAT IT DOES: Sets up the line by line effect that keeps the settings from being seen outside
; of their window while they scroll.
; HOW: Transfer channel 5 writes the left and right edge of the second mask window from the
; table at C3:3A7A; the channel's bit is added to those the vertical blank switches on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33A4C, $C33B20)
MenuConfigMaskOn:
    lda.b #$01
    sta.w DMAP5
    lda.b #$28
    sta.w BBAD5
    ldy.w #ver($3A7A,$3B4E)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:3A6B MenuConfigMaskOff
; WHAT IT DOES: Takes that effect away and gives the second mask window its usual edges.
; HOW: Drops channel 5 from the channels to switch on; the edges are 8 and 247.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33A6B, $C33B3F)
MenuConfigMaskOff:
    lda.b #$20
    trb.b menu_table_channels
    lda.b #$08
    sta.w WH2
    lda.b #$F7
    sta.w WH3
    rts

; The jump table of MenuConfigArrowTask.
    %at($C33984, $C33A58)
MenuConfigArrowStateTable:
    dw lo16(MenuConfigArrowStart)
    dw lo16(MenuConfigArrowGoOn)
