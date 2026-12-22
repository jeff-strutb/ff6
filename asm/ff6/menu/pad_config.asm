; The settings' screen that says which controller each party member obeys.

; @routine C3:46AD MenuStepPadsOpen
; WHAT IT DOES: Steps $49 to $4B of the menu loop. US: opens the screen with each member's
; controller. Japanese, at step $49 alone: opens the screen where the buttons get their work.
; HOW: Screen off, everything drawn, the line by line effect, the hand laid out, placed and
; started, then the fade in with the screen's own step after it.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C346AD, $C3478E)
MenuStepPadsOpen:
    jsr.w MenuScreenOff
if !JP == 0
    jsr.w MenuPadsDraw
else
    jsr.w MenuButtonsDraw
endif
if !JP == 0
    jsr.w MenuPadsMaskOn
else
    jsr.w MenuButtonsLineSpacing
endif
if !JP == 0
    jsr.w MenuPadHandLayout
else
    jsr.w MenuButtonsHandLayout
endif
if !JP == 0
    jsr.w MenuPadHandPlace
else
    jsr.w MenuButtonsHandPlace
endif
    jsr.w MenuHandTaskStart
    lda.b #$01
    sta.b menu_step
if !JP == 0
    lda.b #$4C
    sta.b menu_step_next
    jmp.w MenuScreenOn
else
    lda.b #$4A
    sta.b menu_step_next
    jmp.w MenuScreenOn
endif

if !JP
; @routine_jp C3:47E2 MenuStepPadsOpenOwn
; WHAT IT DOES: Step $4B of the menu loop: opens the screen with each member's controller.
; HOW: As the US version's step $49.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C347E2, $C347E2)
MenuStepPadsOpenOwn:
    jsr.w MenuScreenOff
    jsr.w MenuPadsDraw
    jsr.w MenuPadsMaskOn
    jsr.w MenuPadHandLayout
    jsr.w MenuPadHandPlace
    jsr.w MenuHandTaskStart
    lda.b #$01
    sta.b menu_step
    lda.b #$4C
    sta.b menu_step_next
    jmp.w MenuScreenOn
endif

; @routine C3:46CA MenuStepPads
; WHAT IT DOES: Step $4C of the menu loop: left and right give the member under the hand the
; first or the second controller, B or Start goes back to the settings.
; HOW: The text map is described for the vertical blank first, then the hand moves.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C346CA, $C347FF)
MenuStepPads:
    jsr.w MenuAskLayer3
    jsr.w MenuPadHandMove
    lda.b menu_buttons_new+1
    bit.b #$10
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
.L1:
    jsr.w MenuSoundHandAlways
    lda.b #$0D
    sta.b menu_step_next
    stz.b menu_step
    rts
.L2:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L3
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L4
.L3:
    bra MenuPadsChange
.L4:
    rts

; @routine C3:46F5 MenuPadsDraw
; WHAT IT DOES: Draws the controller screen: its window, the heading and the four members.
; HOW: The frames and the text map are sent at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C346F5, $C3482A)
MenuPadsDraw:
    ldy.w #ver($48F3,$4A28)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #ver($4AFB,$4FBA)
    jsr.w MenuTextHere
    jsr.w MenuPadsLineFirst
    jsr.w MenuPadsLineSecond
    jsr.w MenuPadsLineThird
    jsr.w MenuPadsLineFourth
    jmp.w MenuSendLayer3

; @routine C3:4717 MenuPadsChange
; WHAT IT DOES: Left or right was pressed: changes the controller of the member under the hand.
; HOW: Nothing for an empty place; else the hand's sound and a jump table of the four members.
; WAITS: no.
; Entry: the member at $4B. Exit: nothing.
    %at($C34717, $C3484C)
MenuPadsChange:
    tdc
    lda.b menu_hand_number
    tax
    lda.b menu_party_members,x
    bmi .L1
    jsr.w MenuSoundHand
    lda.b menu_hand_number
    asl a
    tax
    jmp.w (MenuPadsChangeTable,x)
.L1:
    rts

; @routine C3:4732 MenuPadsChangeFirst
; WHAT IT DOES: Gives the first member the other controller and draws his line again.
; HOW: Bit 0 of $1D4F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34732, $C34867)
MenuPadsChangeFirst:
    lda.w second_pad_members
    and.b #$01
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b #$01
    ora.w second_pad_members
    sta.w second_pad_members
    bra MenuPadsLineFirst
.L1:
    lda.w second_pad_members
    and.b #$FE
    sta.w second_pad_members
    bra MenuPadsLineFirst

; @routine C3:4751 MenuPadsChangeSecond
; WHAT IT DOES: Gives the second member the other controller and draws his line again.
; HOW: Bit 1 of $1D4F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34751, $C34886)
MenuPadsChangeSecond:
    lda.w second_pad_members
    and.b #$02
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b #$02
    ora.w second_pad_members
    sta.w second_pad_members
    jmp.w MenuPadsLineSecond
.L1:
    lda.w second_pad_members
    and.b #$FD
    sta.w second_pad_members
    jmp.w MenuPadsLineSecond

; @routine C3:4772 MenuPadsChangeThird
; WHAT IT DOES: Gives the third member the other controller and draws his line again.
; HOW: Bit 2 of $1D4F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34772, $C348A7)
MenuPadsChangeThird:
    lda.w second_pad_members
    and.b #$04
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b #$04
    ora.w second_pad_members
    sta.w second_pad_members
    jmp.w MenuPadsLineThird
.L1:
    lda.w second_pad_members
    and.b #$FB
    sta.w second_pad_members
    jmp.w MenuPadsLineThird

; @routine C3:4793 MenuPadsChangeFourth
; WHAT IT DOES: Gives the fourth member the other controller and draws his line again.
; HOW: Bit 3 of $1D4F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34793, $C348C8)
MenuPadsChangeFourth:
    lda.w second_pad_members
    and.b #$08
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L1
    lda.b #$08
    ora.w second_pad_members
    sta.w second_pad_members
    jmp.w MenuPadsLineFourth
.L1:
    lda.w second_pad_members
    and.b #$F7
    sta.w second_pad_members
    jmp.w MenuPadsLineFourth

; @routine C3:47B4 MenuPadsLineFirst
; WHAT IT DOES: Draws the first member's name and the two controllers, his own in white.
; HOW: Nothing for an empty place. Bit 0 of $1D4F is set for the second controller.
; WAITS: no.
; Entry: carry. Exit: carry as the name leaves it, as it was with nobody there.
    %at($C347B4, $C348E9)
MenuPadsLineFirst:
    lda.b menu_party_members
    bmi MenuPadsFirstEnd
    ldx.b menu_member_records
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #$7BCF
    jsr.w MenuNameDraw
    lda.w second_pad_members
    and.b #$01
    beq .L1
    lda.b #$24
    jsr.w MenuPadsFirstTextOne
    lda.b #$20
    bra MenuPadsFirstTextTwo
.L1:
    lda.b #$20
    jsr.w MenuPadsFirstTextOne
    lda.b #$24
    bra MenuPadsFirstTextTwo

; @routine C3:47DF MenuPadsFirstTextOne
; WHAT IT DOES: Writes the first controller's name in the first member's line.
; HOW: The text at C3:4B08.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C347DF, $C34914)
MenuPadsFirstTextOne:
    sta.b menu_text_attribute
    ldy.w #ver($4B08,$4FC9)
    jsr.w MenuTextHere
    rts

; @routine C3:47E8 MenuPadsFirstTextTwo
; WHAT IT DOES: Writes the second controller's name in the first member's line.
; HOW: The text at C3:4B11.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C347E8, $C3491D)
MenuPadsFirstTextTwo:
    sta.b menu_text_attribute
    ldy.w #ver($4B11,$4FD4)
    jsr.w MenuTextHere

; @routine C3:47F0 MenuPadsFirstEnd
; WHAT IT DOES: Nothing: the shared return of the first member's line.
; HOW: A return alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C347F0, $C34925)
MenuPadsFirstEnd:
    rts

; @routine C3:47F1 MenuPadsLineSecond
; WHAT IT DOES: Draws the second member's name and the two controllers, his own in white.
; HOW: As the first, with bit 1 of $1D4F.
; WAITS: no.
; Entry: carry. Exit: as for the first.
    %at($C347F1, $C34926)
MenuPadsLineSecond:
    lda.b menu_party_members+1
    bmi MenuPadsSecondEnd
    ldx.b menu_member_records+2
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #$7C4F
    jsr.w MenuNameDraw
    lda.w second_pad_members
    and.b #$02
    beq .L1
    lda.b #$24
    jsr.w MenuPadsSecondTextOne
    lda.b #$20
    bra MenuPadsSecondTextTwo
.L1:
    lda.b #$20
    jsr.w MenuPadsSecondTextOne
    lda.b #$24
    bra MenuPadsSecondTextTwo

; @routine C3:481C MenuPadsSecondTextOne
; WHAT IT DOES: Writes the first controller's name in the second member's line.
; HOW: The text at C3:4B1A.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C3481C, $C34951)
MenuPadsSecondTextOne:
    sta.b menu_text_attribute
    ldy.w #ver($4B1A,$4FDF)
    jsr.w MenuTextHere
    rts

; @routine C3:4825 MenuPadsSecondTextTwo
; WHAT IT DOES: Writes the second controller's name in the second member's line.
; HOW: The text at C3:4B23.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C34825, $C3495A)
MenuPadsSecondTextTwo:
    sta.b menu_text_attribute
    ldy.w #ver($4B23,$4FEA)
    jsr.w MenuTextHere

; @routine C3:482D MenuPadsSecondEnd
; WHAT IT DOES: Nothing: the shared return of the second member's line.
; HOW: A return alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3482D, $C34962)
MenuPadsSecondEnd:
    rts

; @routine C3:482E MenuPadsLineThird
; WHAT IT DOES: Draws the third member's name and the two controllers, his own in white.
; HOW: As the first, with bit 2 of $1D4F.
; WAITS: no.
; Entry: carry. Exit: as for the first.
    %at($C3482E, $C34963)
MenuPadsLineThird:
    lda.b menu_party_members+2
    bmi MenuPadsThirdEnd
    ldx.b menu_member_records+4
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #$7CCF
    jsr.w MenuNameDraw
    lda.w second_pad_members
    and.b #$04
    beq .L1
    lda.b #$24
    jsr.w MenuPadsThirdTextOne
    lda.b #$20
    bra MenuPadsThirdTextTwo
.L1:
    lda.b #$20
    jsr.w MenuPadsThirdTextOne
    lda.b #$24
    bra MenuPadsThirdTextTwo

; @routine C3:4859 MenuPadsThirdTextOne
; WHAT IT DOES: Writes the first controller's name in the third member's line.
; HOW: The text at C3:4B2C.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C34859, $C3498E)
MenuPadsThirdTextOne:
    sta.b menu_text_attribute
    ldy.w #ver($4B2C,$4FF5)
    jsr.w MenuTextHere
    rts

; @routine C3:4862 MenuPadsThirdTextTwo
; WHAT IT DOES: Writes the second controller's name in the third member's line.
; HOW: The text at C3:4B35.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C34862, $C34997)
MenuPadsThirdTextTwo:
    sta.b menu_text_attribute
    ldy.w #ver($4B35,$5000)
    jsr.w MenuTextHere

; @routine C3:486A MenuPadsThirdEnd
; WHAT IT DOES: Nothing: the shared return of the third member's line.
; HOW: A return alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3486A, $C3499F)
MenuPadsThirdEnd:
    rts

; @routine C3:486B MenuPadsLineFourth
; WHAT IT DOES: Draws the fourth member's name and the two controllers, his own in white.
; HOW: As the first, with bit 3 of $1D4F.
; WAITS: no.
; Entry: carry. Exit: as for the first.
    %at($C3486B, $C349A0)
MenuPadsLineFourth:
    lda.b menu_party_members+3
    bmi MenuPadsFourthEnd
    ldx.b menu_member_records+6
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #$7D4F
    jsr.w MenuNameDraw
    lda.w second_pad_members
    and.b #$08
    beq .L1
    lda.b #$24
    jsr.w MenuPadsFourthTextOne
    lda.b #$20
    bra MenuPadsFourthTextTwo
.L1:
    lda.b #$20
    jsr.w MenuPadsFourthTextOne
    lda.b #$24
    bra MenuPadsFourthTextTwo

; @routine C3:4896 MenuPadsFourthTextOne
; WHAT IT DOES: Writes the first controller's name in the fourth member's line.
; HOW: The text at C3:4B3E.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C34896, $C349CB)
MenuPadsFourthTextOne:
    sta.b menu_text_attribute
    ldy.w #ver($4B3E,$500B)
    jsr.w MenuTextHere
    rts

; @routine C3:489F MenuPadsFourthTextTwo
; WHAT IT DOES: Writes the second controller's name in the fourth member's line.
; HOW: The text at C3:4B47.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C3489F, $C349D4)
MenuPadsFourthTextTwo:
    sta.b menu_text_attribute
    ldy.w #ver($4B47,$5016)
    jsr.w MenuTextHere

; @routine C3:48A7 MenuPadsFourthEnd
; WHAT IT DOES: Nothing: the shared return of the fourth member's line.
; HOW: A return alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C348A7, $C349DC)
MenuPadsFourthEnd:
    rts

; @routine C3:48A8 MenuPadsMaskOn
; WHAT IT DOES: Sets up the line by line effect that opens and closes the second mask window
; down the controller screen.
; HOW: Transfer channel 5 writes the left and right edge of the second mask window from the
; table at C3:48C7; the channel's bit is added to those the vertical blank switches on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C348A8, $C349DD)
MenuPadsMaskOn:
    lda.b #$01
    sta.w DMAP5
    lda.b #$28
    sta.w BBAD5
    ldy.w #ver($48C7,$49FC)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts

; The jump table of MenuPadsChange.
    %at($C3472A, $C3485F)
MenuPadsChangeTable:
    dw lo16(MenuPadsChangeFirst)
    dw lo16(MenuPadsChangeSecond)
    dw lo16(MenuPadsChangeThird)
    dw lo16(MenuPadsChangeFourth)
