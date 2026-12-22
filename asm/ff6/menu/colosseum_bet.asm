; The colosseum's first screen: which item is bet.

; @routine C3:ACAA MenuStepBetOpen
; WHAT IT DOES: The menu step that opens the colosseum's list of items to bet.
; HOW: The item bet last time, still at $0205, goes back into the bag first. Then the list is readied
; and drawn as the item screen's is, and the choosing step comes next.
; WAITS: for the vertical blank, twice.
; Entry: $0205 is the item to give back, or $FF. Exit: nothing.
    %at($C3ACAA, $C3B619)
MenuStepBetOpen:
    stz.w menu_operand
    lda.w menu_answer
    jsr.w MenuBagAdd
    jsr.w MenuItemListReady
    jsr.w MenuItemListPlace
    jsr.w MenuBetDraw
    tdc
    jsl MenuWindowShading
    jsr.w MenuItemListTasks
    jsr.w MenuLetterColourSet
    lda.b #$01
    tsb.b menu_mode_flags
    jsr.w MenuWaitVblank
    lda.b #$72
    sta.b menu_step_next
    lda.b #$02
    sta.b menu_hands_shown
    jsr.w MenuHandTaskStart
    jmp.w MenuScreenOn

; @routine C3:ACDC MenuStepBet
; WHAT IT DOES: The menu step in which the item to bet is chosen.
; HOW: Nothing more is done in a frame in which the list turns a page. A on an item keeps it at $0205
; and goes on to the choice of the fighter; on an empty line it only makes the wrong sound. B leaves
; with $FF at $0205.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3ACDC, $C3B64B)
MenuStepBet:
    lda.b #$10
    trb.b menu_mode_flags
    stz.b menu_list_kind
    jsr.w MenuAskLayer1
    jsr.w MenuListTurnPage
    bcs .L3
    jsr.w MenuItemListMove
    jsr.w MenuItemDescribe
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    tdc
    lda.b menu_hand_number
    tax
    lda.w bag_items,x
    cmp.b #$FF
    beq .L1
    sta.w menu_answer
    jsr.w MenuSoundChosen
    lda.b #$75
    sta.b menu_step_next
    stz.b menu_step
    rts
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L2:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
    jsr.w MenuSoundHandAlways
    lda.b #$FF
    sta.w menu_answer
    sta.b menu_step_next
    stz.b menu_step
.L3:
    rts

; @routine C3:AD27 MenuBetDraw
; WHAT IT DOES: Draws the screen of the item to bet: four windows, the title, the question, the list
; and the text about the item.
; HOW: Windows on the second layer, texts on the first and third, each sent to video memory when it
; is ready.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AD27, $C3B696)
MenuBetDraw:
    lda.b #$01
    sta.w BG1SC
    ldy.w #ver($AD8E,$B6FD)
    jsr.w MenuWindowHere
    ldy.w #ver($AD8A,$B6F9)
    jsr.w MenuWindowHere
    ldy.w #ver($AD92,$B701)
    jsr.w MenuWindowHere
    ldy.w #ver($AD96,$B705)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer3Second
    jsr.w MenuClearLayer3Third
    jsr.w MenuClearLayer3Fourth
    jsr.w MenuBetTitle
    jsr.w MenuBetQuestion
    jsr.w MenuOwnedLettersSend
    jsr.w MenuSendLayer3
    jsr.w MenuSendLayer3Third
    jsr.w MenuClearLayer1Second
    jsr.w MenuItemRowsAnew
    jsr.w MenuItemDescribe
    jsr.w MenuSendLayer1
    jmp.w MenuSendLayer1Second

; @routine C3:AD6E MenuBetTitle
; WHAT IT DOES: Writes the colosseum's name at the top.
; HOW: Clears the tile map the text goes into, then writes in blue; white is set again after.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AD6E, $C3B6DD)
MenuBetTitle:
    jsr.w MenuClearLayer3
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($AD9A,$B709)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    lda.b #$20
    sta.b menu_text_attribute
    rts

; @routine C3:AD80 MenuBetQuestion
; WHAT IT DOES: Writes the request to choose an item.
; HOW: Lays out the tiles for the item's text first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AD80, $C3B6EF)
MenuBetQuestion:
    jsr.w MenuItemDescriptionTiles
    ldy.w #ver($ADA6,$B711)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts
