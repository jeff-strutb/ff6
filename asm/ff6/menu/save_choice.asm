; Choosing a saved game, to save to or to load, and the question that follows.

; @routine C3:2540 MenuStepSaveChoose
; WHAT IT DOES: Step $14: the player picks one of the three saved games to save to. An empty one
; is saved to at once; a full one is shown and asked about first. B leaves.
; HOW: $66 is the number under the hand, from 1. The words at $91 tell which are in use. A full
; one is read in, with the game being played set aside. Step $53 fades the screen out first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32540, $C325B3)
MenuStepSaveChoose:
    lda.b menu_hand_number
    inc a
    sta.b menu_saved_place
    jsr.w MenuSavedFiguresDraw
    jsr.w MenuSaveCursorMove
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L1
    jsr.w MenuSoundHandAlways
    lda.b menu_step_save_left
    sta.b menu_step_next
    lda.b #$53
    sta.b menu_step
    rts
.L1:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    tdc
    lda.b menu_hand_number
    asl a
    tax
    ldy.b menu_saved_first_sum,x
    bne .L2
    lda.b menu_saved_place
    sta.w last_saved_place
    jsr.w MenuSoundEquip
    jsr.w MenuSaveNow
    lda.b menu_screen_value_2
    sta.b menu_step_next
    lda.b #$53
    sta.b menu_step
    rts
.L2:
    jsr.w MenuSoundChosen
    jsr.w MenuSetGameAside
    lda.b menu_hand_number
    inc a
    sta.b menu_saved_place
    jsr.w MenuReadGame
    jsr.w MenuListParty
    jsr.w MenuKeepPartyOrder
    lda.b #$15
    sta.b menu_step_next
    lda.b #$53
    sta.b menu_step
.L3:
    rts

; @routine C3:259D MenuStepSaveAsk
; WHAT IT DOES: Steps $16 and $1F: "Erasing data. Okay?" Yes saves over the old game; no, or B,
; goes back to the saved games.
; HOW: Going back brings the game that was set aside back in, with its party, and notes the
; number at $0224, where the hand is to stand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3259D, $C32610)
MenuStepSaveAsk:
    jsr.w MenuSaveAskCursorMove
    lda.b menu_buttons_new+1
    bit.b #$80
    bne .L1
    lda.b menu_buttons_new
    bit.b #$80
    beq .L4
    lda.b menu_hand_number
    bne .L2
    lda.b menu_saved_place
    sta.w last_saved_place
    jsr.w MenuSoundEquip
    jsr.w MenuSaveNow
    lda.b menu_screen_value_2
    sta.b menu_step_next
    stz.b menu_step
    rts
.L1:
    jsr.w MenuSoundHandAlways
    bra .L3
.L2:
    jsr.w MenuSoundChosen
.L3:
    jsr.w MenuTakeGameBack
    jsr.w MenuListParty
    jsr.w MenuKeepPartyOrder
    lda.b #$13
    sta.b menu_step_next
    stz.b menu_step
    lda.b menu_saved_place
    sta.w save_cursor_place
.L4:
    rts

; @routine C3:25DF MenuSaveNow
; WHAT IT DOES: Saves the game to the number at $66.
; HOW: Takes the game that was set aside back, finds its party again, counts the save at $1DC7
; and writes it out. The US version comes in at the door that masks the number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C325DF, $C32652)
MenuSaveNow:
    jsr.w MenuTakeGameBack
    jsr.w MenuListParty
    jsr.w MenuKeepPartyOrder
    rep #$20
    inc.w times_saved
    sep #$20
    lda.b menu_saved_place
if !JP == 0
    jmp.w MenuSaveGameMasked
else
    jmp.w MenuSaveGame
endif

; @routine C3:29C2 MenuStepLoadChoose
; WHAT IT DOES: Step $21: the player picks a new game or one of the three saved ones.
; HOW: Row 0 is the new game: its play time is cleared, the answer at $0205 is 0 and the menu is
; left. A saved one that is in use is read in, with its timers, and step $22 asks if it is the
; right one. An empty one gives the wrong choice sound.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C329C2, $C32A5D)
MenuStepLoadChoose:
    lda.b menu_hand_number
    sta.b menu_saved_place
    jsr.w MenuSavedFiguresDraw
    jsr.w MenuLoadCursorMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    tdc
    lda.b menu_hand_number
    beq .L3
    sta.b menu_saved_place
    dec a
    asl a
    tax
    ldy.b menu_saved_first_sum,x
    beq .L1
    jsr.w MenuSetGameAside
    jsr.w MenuSoundChosen
    lda.b menu_saved_place
    sta.w save_cursor_place
    jsr.w MenuReadGame
    jsr.w MenuListParty
    jsr.w MenuKeepPartyOrder
    jsr.w MenuTimersFromSave
    lda.b #$22
    sta.b menu_step_next
    lda.b #$53
    sta.b menu_step
    rts
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L2:
    rts
.L3:
    jsr.w MenuSoundChosen
    jsr.w MenuPlayTimeClear
    lda.b #$01
    sta.w save_cursor_place
    stz.w last_saved_place
    stz.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    lda.b #$53
    sta.b menu_step
    rts

; @routine C3:2A21 MenuPlayTimeClear
; WHAT IT DOES: Sets the play time to 0.
; HOW: Hours, minutes, seconds and frames from $021B.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32A21, $C32ABC)
MenuPlayTimeClear:
    tdc
    tay
    sty.w play_time_hours
    sty.w play_time_seconds
    rts

; @routine C3:2A2A MenuStepLoadAsk
; WHAT IT DOES: Step $23: "This data?" Yes goes on with the saved game that was read in; no, or
; B, goes back to the choice.
; HOW: Yes takes the play time from the save, notes its number at $021F and leaves the menu,
; with the answer as it was before. No brings back what was set aside.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32A2A, $C32AC5)
MenuStepLoadAsk:
    jsr.w MenuSaveAskCursorMove
    lda.b menu_buttons_new+1
    bit.b #$80
    bne .L1
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    bne .L2
    ldy.w saved_play_time
    sty.w play_time_hours
    lda.w saved_play_seconds
    sta.w play_time_seconds
    lda.b menu_saved_place
    sta.w last_saved_place
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts
.L1:
    jsr.w MenuSoundHandAlways
.L2:
    jsr.w MenuTakeGameBack
    lda.b #$20
    sta.b menu_step_next
    stz.b menu_step
.L3:
    rts
