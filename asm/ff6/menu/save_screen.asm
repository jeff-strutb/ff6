; The screen with the three saved games, for saving and for loading.

; @routine C3:15A4 MenuSaveCursorData
; WHAT IT DOES: Takes in the cursor data for choosing one of the three places to save in.
; HOW: Hands their place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315A4, $C3160D)
MenuSaveCursorData:
    ldy.w #ver($15B3,$161C)
    jmp.w MenuHandLayoutHere

; @routine C3:15AA MenuSaveCursorMove
; WHAT IT DOES: Moves the cursor among the three places to save in, as the player presses.
; HOW: Works the direction buttons, then puts the cursor where it now belongs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315AA, $C31613)
MenuSaveCursorMove:
    jsr.w MenuHandMove

; @routine C3:15AD MenuSaveCursorPlace
; WHAT IT DOES: Puts the cursor beside the chosen one of the three places to save in.
; HOW: Hands the list of screen places on; the load screen's list has the same three at its end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315AD, $C31616)
MenuSaveCursorPlace:
    ldy.w #ver($15CE,$1637)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:15B8 MenuLoadCursorData
; WHAT IT DOES: Takes in the cursor data for the load screen: a new game or one of three saved ones.
; HOW: Hands their place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315B8, $C31621)
MenuLoadCursorData:
    ldy.w #ver($15C7,$1630)
    jmp.w MenuHandLayoutHere

; @routine C3:15BE MenuLoadCursorMove
; WHAT IT DOES: Moves the cursor among the load screen's four choices, as the player presses.
; HOW: Works the direction buttons, then puts the cursor where it now belongs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315BE, $C31627)
MenuLoadCursorMove:
    jsr.w MenuHandMove

; @routine C3:15C1 MenuLoadCursorPlace
; WHAT IT DOES: Puts the cursor beside the chosen one of the load screen's four choices.
; HOW: Hands the list of screen places on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315C1, $C3162A)
MenuLoadCursorPlace:
    ldy.w #ver($15CC,$1635)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:15D4 MenuSaveAskCursorData
; WHAT IT DOES: Takes in the cursor data for the question, yes or no, that follows the choice of a
; saved game.
; HOW: Hands their place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315D4, $C3163D)
MenuSaveAskCursorData:
    ldy.w #ver($15E3,$164C)
    jmp.w MenuHandLayoutHere

; @routine C3:15DA MenuSaveAskCursorMove
; WHAT IT DOES: Moves the cursor between the question's two answers, as the player presses.
; HOW: Works the direction buttons, then puts the cursor where it now belongs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315DA, $C31643)
MenuSaveAskCursorMove:
    jsr.w MenuHandMove

; @routine C3:15DD MenuSaveAskCursorPlace
; WHAT IT DOES: Puts the cursor beside the chosen one of the question's two answers.
; HOW: Hands the list of screen places on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C315DD, $C31646)
MenuSaveAskCursorPlace:
    ldy.w #ver($15E8,$1651)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:15EC MenuSaveScreenDraw
; WHAT IT DOES: Draws the screen for saving: the three games, the heading "Save" in its own window.
; HOW: Clears a tile map, draws the games, then loads the present game's window look again, since
; each game was shown in its own.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C315EC, $C31655)
MenuSaveScreenDraw:
    jsr.w MenuClearLayer2
    jsr.w MenuSavedGamesDraw
    jsr.w MenuWindowDesignSet
    ldy.w #ver($189C,$1905)
    jsr.w MenuWindowHere
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A78,$1AE1)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w MenuSaveScreenSend

; @routine C3:1608 MenuLoadScreenDraw
; WHAT IT DOES: Draws the screen for loading: the three games and the choice of a new game in the
; heading's window.
; HOW: No game is there yet that could name a window look, so $1D4E is cleared for the first
; style and the windows get the colours the game comes with. The later masking of
; $1D4E changes nothing, as it is 0 by then.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C31608, $C31671)
MenuLoadScreenDraw:
    jsr.w MenuClearLayer2
    stz.w config_display
    jsr.w MenuWindowColoursFromRom
    jsr.w MenuWindowDesignSet
    ldy.w #ver($189C,$1905)
    jsr.w MenuWindowHere
    lda.w config_display
    and.b #$70
    sta.w config_display
    jsr.w MenuSavedGamesDraw
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A7F,$1AE7)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jmp.w MenuSaveScreenSend

; @routine C3:1632 MenuSavedGamesDraw
; WHAT IT DOES: Draws the three saved games, each in a window with its own look: the first member's name,
; level and hit points, the play time, and the party's figures. A place without a
; good game says that it is empty.
; HOW: The present game is set aside, for each saved one is read into its place and its party
; looked up there. The sums stay at $91, $93 and $95 for the screen's other routines, 0 for an
; empty place. In the end the present game is taken back and the windows are drawn.
; WAITS: no; the screen is off.
; Entry: Y as the caller has it. Exit: the carry of the last window routine.
    %at($C31632, $C3169B)
MenuSavedGamesDraw:
    jsr.w MenuLoadSecondSpriteColours
    lda.b #$20
    trb.b menu_table_channels
    ldy.w #$0002
    sty.b menu_layer1_down
    ldy.w text_colour_chosen
    sty.b menu_scratch_address_1
    ldy.w #$7FFF
    sty.w text_colour_chosen
    jsr.w MenuLetterColourSet
    ldy.b menu_scratch_address_1
    sty.w text_colour_chosen
    lda.b #$01
    jsl MenuWindowShading
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Third
    jsr.w MenuSetGameAside
    lda.b #$01
    sta.b menu_saved_place
    jsr.w MenuReadGame
    jsr.w MenuListParty
    jsr.w MenuSumGame
    jsr.w MenuCheckGameSum
    sty.b menu_saved_first_sum
    beq .L1
    jsr.w MenuSavedFiguresFirst
    jsr.w MenuSavedGameFirst
    jsr.w MenuWindowColoursSaveOne
    bra .L2
.L1:
    jsr.w MenuTakeGameBack
    jsr.w MenuSavedFiguresFirst
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A24,$1A8D)
    jsr.w MenuTextHere
    jsr.w MenuWindowColoursSaveOne
.L2:
    lda.b #$02
    sta.b menu_saved_place
    jsr.w MenuReadGame
    jsr.w MenuListParty
    jsr.w MenuSumGame
    jsr.w MenuCheckGameSum
    sty.b menu_saved_second_sum
    beq .L3
    jsr.w MenuSavedFiguresSecond
    jsr.w MenuSavedGameSecond
    jsr.w MenuWindowColoursSaveTwo
    bra .L4
.L3:
    jsr.w MenuTakeGameBack
    jsr.w MenuSavedFiguresSecond
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A2C,$1A95)
    jsr.w MenuTextHere
    jsr.w MenuWindowColoursSaveTwo
.L4:
    lda.b #$03
    sta.b menu_saved_place
    jsr.w MenuReadGame
    jsr.w MenuListParty
    jsr.w MenuSumGame
    jsr.w MenuCheckGameSum
    sty.b menu_saved_third_sum
    beq .L5
    jsr.w MenuSavedFiguresThird
    jsr.w MenuSavedGameThird
    jsr.w MenuWindowColoursSaveThree
    bra .L6
.L5:
    jsr.w MenuTakeGameBack
    jsr.w MenuSavedFiguresThird
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A34,$1A9D)
    jsr.w MenuTextHere
    jsr.w MenuWindowColoursSaveThree
.L6:
    jsr.w MenuTakeGameBack
    jsr.w MenuWindowDesignSaveOne
    ldy.w #ver($18A0,$1909)
    jsr.w MenuWindowHere
    jsr.w MenuWindowDesignSaveTwo
    ldy.w #ver($18A4,$190D)
    jsr.w MenuWindowHere
    jsr.w MenuWindowDesignSaveThree
    ldy.w #ver($18A8,$1911)
    jsr.w MenuWindowHere
    ldy.w #$1C00
if !JP == 0
    jmp.w MenuFrameTilesOrText
else
    jmp.w MenuFrameTiles
endif

; @routine C3:171D MenuSavedGameFirst
; WHAT IT DOES: Writes what the first saved game's window says.
; HOW: The play time, then the first member, then the word "Time" in the label colour.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3171D, $C31786)
MenuSavedGameFirst:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A51,$1ABA)
    jsr.w MenuTextHere
    lda.w saved_play_time
    jsr.w MenuNumberByte
    ldx.w #$7B0D
    jsr.w MenuDigitsLastTwoOfThree
    lda.w saved_play_time+1
    jsr.w MenuNumberByteZeros
    ldx.w #$7B13
    jsr.w MenuDigitsLastTwoOfThree
    jsr.w MenuSavedGameFirstMember
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($1A3C,$1AA5)
    jsr.w MenuTextHere
    rts

; @routine C3:174D MenuSavedGameFirstMember
; WHAT IT DOES: Writes name, level and hit points of the first member in the first saved game.
; HOW: Finds the first place in the party that is taken, writes the label and the stroke between the two
; hit point numbers, and hands the four tile map places on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3174D, $C317B6)
MenuSavedGameFirstMember:
    tdc
    tax
.L1:
    lda.b menu_party_members,x
    bmi .L2
    jsr.w MenuTakeUpMember
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($1A5D,$1AC6)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A6C,$1AD5)
    jsr.w MenuTextHere
    ldy.w #ver($3A4F,$3A0F)
    phy
    ldx.w #$7AFD
    phx
    ldx.w #$7AF3
    phx
    ldx.w #$7A81
    phx
    bra MenuSavedGameMember
.L2:
    inx
    bra .L1

; @routine C3:177F MenuSavedGameMember
; WHAT IT DOES: Writes a member's level, hit points, most hit points and name.
; HOW: His record is at $67. The hit points are first cut down to what he can have; the most he can
; have counts what his equipment adds and stays below 10000.
; WAITS: no.
; Entry: the tile map places for level, hit points, most hit points and name; the original's
; callers left them on the stack. Exit: nothing.
    %at($C3177F, $C317E8)
MenuSavedGameMember:
    ldx.b menu_member_record
    lda.w menu_buttons_new,x
    jsr.w MenuNumberByte
    plx
    jsr.w MenuDigitsLastTwoOfThree
    ldy.b menu_member_record
    jsr.w MenuCapHitPoints
    lda.w menu_buttons_new+1,y
    sta.b menu_scratch_word_2
    lda.w menu_buttons_repeating,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuNumberWord
    plx
    jsr.w MenuDigitsLastFourOfFive
    ldx.b menu_member_record
    lda.w menu_buttons_repeating+1,x
    sta.b menu_scratch_word_2
    lda.w menu_buttons_before,x
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitHitPoints
    jsr.w MenuNumberWord
    plx
    jsr.w MenuDigitsLastFourOfFive
    ply
    jmp.w MenuNameDraw

; @routine C3:17BE MenuTakeUpMember
; WHAT IT DOES: Takes up a party member's record as the one to work on.
; HOW: Copies his entry of the pointers at $6D to $67.
; WAITS: no.
; Entry: his place in the party. Exit: nothing.
    %at($C317BE, $C31827)
MenuTakeUpMember:
    rep #$20
    txa
    asl a
    tax
    lda.b menu_member_records,x
    sta.b menu_member_record
    sep #$20
    rts

; @routine C3:17CA MenuSavedGameSecond
; WHAT IT DOES: Writes what the second saved game's window says.
; HOW: As for the first, with places of its own.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C317CA, $C31833)
MenuSavedGameSecond:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A55,$1ABE)
    jsr.w MenuTextHere
    lda.w saved_play_time
    jsr.w MenuNumberByte
    ldx.w #$7CCD
    jsr.w MenuDigitsLastTwoOfThree
    lda.w saved_play_time+1
    jsr.w MenuNumberByteZeros
    ldx.w #$7CD3
    jsr.w MenuDigitsLastTwoOfThree
    jsr.w MenuSavedGameSecondMember
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($1A43,$1AAC)
    jsr.w MenuTextHere
    rts

; @routine C3:17FA MenuSavedGameSecondMember
; WHAT IT DOES: Writes name, level and hit points of the first member in the second saved game.
; HOW: As for the first game, with places of its own.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C317FA, $C31863)
MenuSavedGameSecondMember:
    tdc
    tax
.L1:
    lda.b menu_party_members,x
    bmi .L2
    jsr.w MenuTakeUpMember
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($1A62,$1ACB)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A70,$1AD9)
    jsr.w MenuTextHere
    ldy.w #ver($3C0F,$3BCF)
    phy
    ldx.w #$7CBD
    phx
    ldx.w #$7CB3
    phx
    ldx.w #$7C41
    phx
    jmp.w MenuSavedGameMember
.L2:
    inx
    bra .L1

; @routine C3:182D MenuSavedGameThird
; WHAT IT DOES: Writes what the third saved game's window says.
; HOW: As for the first, with places of its own.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3182D, $C31896)
MenuSavedGameThird:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A59,$1AC2)
    jsr.w MenuTextHere
    lda.w saved_play_time
    jsr.w MenuNumberByte
    ldx.w #$7E8D
    jsr.w MenuDigitsLastTwoOfThree
    lda.w saved_play_time+1
    jsr.w MenuNumberByteZeros
    ldx.w #$7E93
    jsr.w MenuDigitsLastTwoOfThree
    jsr.w MenuSavedGameThirdMember
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($1A4A,$1AB3)
    jsr.w MenuTextHere
    rts

; @routine C3:185D MenuSavedGameThirdMember
; WHAT IT DOES: Writes name, level and hit points of the first member in the third saved game.
; HOW: As for the first game, with places of its own.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3185D, $C318C6)
MenuSavedGameThirdMember:
    tdc
    tax
.L1:
    lda.b menu_party_members,x
    bmi .L2
    jsr.w MenuTakeUpMember
    lda.b #$2C
    sta.b menu_text_attribute
    ldy.w #ver($1A67,$1AD0)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($1A74,$1ADD)
    jsr.w MenuTextHere
    ldy.w #ver($3DCF,$3D8F)
    phy
    ldx.w #$7E7D
    phx
    ldx.w #$7E73
    phx
    ldx.w #$7E01
    phx
    jmp.w MenuSavedGameMember
.L2:
    inx
    bra .L1

; @routine C3:1890 MenuSaveScreenSend
; WHAT IT DOES: Sends the finished screen's tile maps to video memory.
; HOW: Four transfers, one after the other.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C31890, $C318F9)
MenuSaveScreenSend:
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer2
    jsr.w MenuSendLayer3
    jmp.w MenuSendLayer3Third

; @routine C3:18D1 MenuSaveAskScrollRows
; WHAT IT DOES: Sets up table channel 5 to shift the third layer's rows up and down the screen, for the
; question after the choice of a saved game.
; HOW: The channel writes one register twice (BG3VOFS) from a table in ROM whose entries hold the
; values themselves; bit 5 of $43 turns it on with the next frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C318D1, $C3193A)
MenuSaveAskScrollRows:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($18F0,$1959)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; @routine C3:1903 MenuSavedFiguresDraw
; WHAT IT DOES: Shows the figures of the three saved parties for one frame, those of the chosen game in their
; own colours and the others grey.
; HOW: Twelve places, four to a game; $AA71 says which figure stands there, with bit 7 for none.
; Each gets a task, MenuSavedFigureTask, that draws it once and ends, so this runs every frame. $66 is the
; chosen game, 0 for none, and picks one of four lists of palettes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31903, $C3196C)
MenuSavedFiguresDraw:
    ldx.b zero_word
.L1:
    lda.l menu_saved_figures,x
    bmi .L6
    phx
    phx
    lda.b #$03
    ldy.w #lo16(MenuSavedFigureTask)
    jsr.w MenuTaskStart
    txy
    plx
    phb
    lda.b #$7E
    pha
    plb
    lda.b menu_saved_place
    beq .L2
    cmp.b #$01
    beq .L4
    cmp.b #$02
    beq .L3
    lda.l saved_figure_palettes_third,x
    sta.w menu_task_palette,y
    bra .L5
.L2:
    lda.l saved_figure_palettes_none,x
    sta.w menu_task_palette,y
    bra .L5
.L3:
    lda.l saved_figure_palettes_second,x
    sta.w menu_task_palette,y
    bra .L5
.L4:
    lda.l saved_figure_palettes_first,x
    sta.w menu_task_palette,y
.L5:
    lda.b #$D8
    sta.w menu_task_animation_bank,y
    tdc
    sta.w menu_task_across+1,y
    sta.w menu_task_down+1,y
    lda.l saved_figure_across,x
    sta.w menu_task_across,y
    lda.l saved_figure_down,x
    sta.w menu_task_down,y
    lda.l menu_saved_figures,x
    rep #$20
    asl a
    tax
    lda.l figure_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    plb
    plx
.L6:
    inx
    cpx.w #$000C
    bne .L1
    sec
    rts

; @routine C3:19C7 MenuSavedFigureTask
; WHAT IT DOES: Task: draws one figure of a saved party for a single frame.
; HOW: Takes the first picture of its list, draws it where MenuSavedFiguresDraw put it, and is over.
; WAITS: no.
; Entry: the task at $2D. Exit: false, which ends the task.
    %at($C319C7, $C31A30)
MenuSavedFigureTask:
    ldx.b menu_task_slot
    jsr.w MenuPicturesBegin
    jsr.w MenuTaskDraw
    clc
    rts

; @routine C3:19FB MenuStepSavedFadeOut
; WHAT IT DOES: Menu step $53: begins to fade the screen of saved games out.
; HOW: Starts the fading task, 8 frames of it, and goes on to the step that waits for its end.
; The figures are drawn on meanwhile.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C319FB, $C31A64)
MenuStepSavedFadeOut:
    jsr.w MenuFadeOutStart
    ldy.w #$0008
    sty.b menu_wait_frames
    lda.b #$54
    sta.b menu_step
    jmp.w MenuSavedFiguresDraw

; @routine C3:1A0A MenuStepSavedFadeIn
; WHAT IT DOES: Menu step $52: begins to fade the screen of saved games in.
; HOW: As the fade out, with the other task.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C31A0A, $C31A73)
MenuStepSavedFadeIn:
    jsr.w MenuFadeInStart
    ldy.w #$0008
    sty.b menu_wait_frames
    lda.b #$54
    sta.b menu_step
    jmp.w MenuSavedFiguresDraw

; @routine C3:1A19 MenuStepSavedFadeWait
; WHAT IT DOES: Menu step $54: waits for the fade of the screen of saved games to end.
; HOW: When $20 has run down, the step that $27 names comes next. The figures are drawn all the while.
; WAITS: no; it is called once a frame.
; Entry: nothing. Exit: nothing.
    %at($C31A19, $C31A82)
MenuStepSavedFadeWait:
    ldy.b menu_wait_frames
    bne .L1
    lda.b menu_step_next
    sta.b menu_step
.L1:
    jmp.w MenuSavedFiguresDraw
