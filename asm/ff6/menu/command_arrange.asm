; The settings' screen that puts each member's four battle commands in another order.

; @routine C3:42C2 MenuStepArrangeOpen
; WHAT IT DOES: Step $47 of the menu loop: opens the screen that arranges the commands.
; HOW: Screen off, everything drawn, the text spacing effect, the hand laid out, placed and
; started, then the fade in with step $48 after it.
; WAITS: for a vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C342C2, $C343A3)
MenuStepArrangeOpen:
    jsr.w MenuScreenOff
    jsr.w MenuArrangeDraw
    jsr.w MenuArrangeLineSpacing
    jsr.w MenuArrangeHandLayout
    jsr.w MenuArrangeHandPlace
    jsr.w MenuHandTaskStart
    lda.b #$01
    sta.b menu_step
    lda.b #$48
    sta.b menu_step_next
    jmp.w MenuScreenOn

; @routine C3:42DF MenuStepArrangeMember
; WHAT IT DOES: Step $48 of the menu loop: a member is chosen. A on a member goes on to his
; commands, on the heading it gives all members back the commands they came with, on an empty
; place it buzzes. B or Start goes back to the settings.
; HOW: The row the hand stood in is kept at $5E, the member at $64. After the buzz B and Start
; are still looked at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C342DF, $C343C0)
MenuStepArrangeMember:
    jsr.w MenuArrangeHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    tdc
    lda.b menu_hand_number
    cmp.b #$04
    beq .L5
    tax
    lda.b menu_party_members,x
    bmi .L1
    jsr.w MenuSoundChosen
    lda.b menu_hand_row
    sta.b menu_member_row_kept
    lda.b menu_hand_number
    sta.b menu_number_kept
    jsr.w MenuArrangeCommandHandLayout
    jsr.w MenuArrangeCommandHandPlace
    lda.b #$62
    sta.b menu_step
    rts
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L2:
    lda.b menu_buttons_new+1
    bit.b #$10
    bne .L3
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L4
.L3:
    jsr.w MenuSoundHandAlways
    lda.b #$0D
    sta.b menu_step_next
    stz.b menu_step
.L4:
    rts
.L5:
    jsr.w MenuSoundChosen
    jsr.w MenuAskLayer3
    jsr.w MenuArrangeResetFirst
    jsr.w MenuArrangeResetSecond
    jsr.w MenuArrangeResetThird
    jmp.w MenuArrangeResetFourth

; @routine C3:4338 MenuStepArrangeFirst
; WHAT IT DOES: Step $62 of the menu loop: the first of two commands to change places is
; chosen. B goes back to the choice of a member.
; HOW: A keeps the command at $28, leaves a second hand there and puts the address of the
; member's record at $67.
; WAITS: no.
; Entry: the member at $64. Exit: nothing.
    %at($C34338, $C34419)
MenuStepArrangeFirst:
    jsr.w MenuArrangeCommandHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    lda.b menu_hand_number
    sta.b menu_chosen_number
    jsr.w MenuChosenHandStart
    lda.b #$63
    sta.b menu_step
    tdc
    lda.b menu_number_kept
    asl a
    tax
    ldy.b menu_member_records,x
    sty.b menu_member_record
    rts
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L2
    jsr.w MenuSoundHandAlways
    jsr.w MenuArrangeHandLayout
    lda.b menu_member_row_kept
    sta.b menu_hand_row
    jsr.w MenuArrangeHandPlace
    lda.b menu_hand_row
    sta.b menu_member_row_kept
    lda.b #$48
    sta.b menu_step
    rts
.L2:
    rts

; @routine C3:4376 MenuStepArrangeSecond
; WHAT IT DOES: Step $63 of the menu loop: the second command is chosen, and the two change
; places. B gives up the first choice.
; HOW: The commands are bytes $16 to $19 of the member's record at $67. All four members are
; drawn again after a change. Either way the second hand goes and step $62 comes back.
; WAITS: no.
; Entry: the member at $64, the first command at $28. Exit: nothing.
    %at($C34376, $C34457)
MenuStepArrangeSecond:
    jsr.w MenuArrangeCommandHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    tdc
    lda.b menu_hand_number
    rep #$21
    adc.b menu_member_record
    tay
    phy
    sep #$20
    lda.w menu_send_first_from,y
    sta.b menu_scratch_byte_1
    tdc
    lda.b menu_chosen_number
    rep #$21
    adc.b menu_member_record
    tay
    sep #$20
    lda.w menu_send_first_from,y
    sta.b menu_scratch_byte_2
    lda.b menu_scratch_byte_1
    sta.w menu_send_first_from,y
    ply
    lda.b menu_scratch_byte_2
    sta.w menu_send_first_from,y
    jsr.w MenuArrangeDrawFirst
    jsr.w MenuArrangeDrawSecond
    jsr.w MenuArrangeDrawThird
    jsr.w MenuArrangeDrawFourth
    jsr.w MenuAskLayer3
    bra .L2
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
    jsr.w MenuSoundHandAlways
.L2:
    lda.b #$05
    trb.b menu_hands_shown
    lda.b #$62
    sta.b menu_step
    rts
.L3:
    rts

; @routine C3:43D0 MenuArrangeResetFirst
; WHAT IT DOES: Gives the first member back the commands he came with and draws them.
; HOW: Resets by the member's place, then goes on into the drawing.
; WAITS: no.
; Entry: carry. Exit: carry as the drawing leaves it.
    %at($C343D0, $C344B1)
MenuArrangeResetFirst:
    ldx.b zero_word
    jsr.w MenuArrangeResetCommands
    jmp.w MenuArrangeDrawFirst

; @routine C3:43D8 MenuArrangeResetSecond
; WHAT IT DOES: The same for the second member.
; HOW: As for the first.
; WAITS: no.
; Entry: carry. Exit: carry as the drawing leaves it.
    %at($C343D8, $C344B9)
MenuArrangeResetSecond:
    ldx.w #$0002
    jsr.w MenuArrangeResetCommands
    jmp.w MenuArrangeDrawSecond

; @routine C3:43E1 MenuArrangeResetThird
; WHAT IT DOES: The same for the third member.
; HOW: As for the first.
; WAITS: no.
; Entry: carry. Exit: carry as the drawing leaves it.
    %at($C343E1, $C344C2)
MenuArrangeResetThird:
    ldx.w #$0004
    jsr.w MenuArrangeResetCommands
    jmp.w MenuArrangeDrawThird

; @routine C3:43EA MenuArrangeResetFourth
; WHAT IT DOES: The same for the fourth member.
; HOW: As for the first; nobody looks at the carry any more.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C343EA, $C344CB)
MenuArrangeResetFourth:
    ldx.w #$0006
    jsr.w MenuArrangeResetCommands
    jmp.w MenuArrangeDrawFourth

; @routine C3:43F3 MenuArrangeResetCommands
; WHAT IT DOES: Gives one member back the four commands he came into the game with. An empty
; place is passed over, and so is Gogo, whose commands are the player's choice.
; HOW: The table of the characters' beginnings at ED:7CA0 has 22 bytes to a character, the
; commands from the third on. The machine multiplies.
; WAITS: no.
; Entry: X twice the member's place in the party; carry. Exit: carry set for characters from
; Gogo on, as it was with nobody there.
    %at($C343F3, $C344D4)
MenuArrangeResetCommands:
    ldy.b menu_member_records,x
    beq .L1
    tdc
    lda.w zero_word,y
    cmp.b #$0C
    beq .L2
    sta.w WRMPYA
    lda.b #$16
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.l character_starting_data+2,x
    sta.w menu_send_first_from,y
    lda.l character_starting_data+3,x
    sta.w menu_send_first_from+1,y
    lda.l character_starting_data+4,x
    sta.w menu_send_first_from+2,y
    lda.l character_starting_data+5,x
    sta.w menu_send_second_size,y
.L1:
    rts
.L2:
    rts

; @routine C3:442C MenuArrangeDraw
; WHAT IT DOES: Draws the screen that arranges the commands: nine windows, the heading and the
; four members with their commands.
; HOW: Clears the maps, draws and sends the frames, writes the texts and sends both text maps.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3442C, $C3450D)
MenuArrangeDraw:
    jsr.w MenuClearLayer2
    ldy.w #ver($4490,$4571)
    jsr.w MenuWindowHere
    ldy.w #ver($4494,$4575)
    jsr.w MenuWindowHere
    ldy.w #ver($4498,$4579)
    jsr.w MenuWindowHere
    ldy.w #ver($449C,$457D)
    jsr.w MenuWindowHere
    ldy.w #ver($44A0,$4581)
    jsr.w MenuWindowHere
    ldy.w #ver($44A4,$4585)
    jsr.w MenuWindowHere
    ldy.w #ver($44A8,$4589)
    jsr.w MenuWindowHere
    ldy.w #ver($44AC,$458D)
    jsr.w MenuWindowHere
    ldy.w #ver($44B0,$4591)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #ver($4AF1,$4FB3)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuArrangeDrawFirst
    jsr.w MenuArrangeDrawSecond
    jsr.w MenuArrangeDrawThird
    jsr.w MenuArrangeDrawFourth
    jsr.w MenuSendLayer1
    jmp.w MenuSendLayer3

; @routine C3:44B4 MenuArrangeDrawFirst
; WHAT IT DOES: Draws the first member with his four commands, if there is one.
; HOW: Has the battle code work out what his equipment does, since relics change some
; commands, then writes the name and the commands of the record at $6D.
; WAITS: no.
; Entry: carry. Exit: carry as the last command leaves it, as it was with nobody there.
    %at($C344B4, $C34595)
MenuArrangeDrawFirst:
    lda.b menu_party_members
    bmi .L1
    jsl BattleDoorEquipmentStats
    ldx.b menu_member_records
    stx.b menu_member_record
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #ver($798F,$794F)
    jsr.w MenuNameDraw
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($7A0F,$79CF)
if !JP == 0
    jsr.w MenuCallingDrawNothing
else
    jsr.w MenuCallingDraw
endif
if !JP == 0
    ldy.w #$79AD
else
    ldy.w #$796D
endif
    jsr.w MenuArrangeCommandTop
    ldy.w #ver($7A23,$79E3)
    jsr.w MenuArrangeCommandLeft
    ldy.w #ver($7A37,$79F7)
    jsr.w MenuArrangeCommandRight
    ldy.w #ver($7AAD,$7A6D)
    jsr.w MenuArrangeCommandBottom
.L1:
    rts

; @routine C3:44ED MenuArrangeDrawSecond
; WHAT IT DOES: Draws the second member with his four commands, if there is one.
; HOW: As the first, with the record at $6F.
; WAITS: no.
; Entry: carry. Exit: as for the first.
    %at($C344ED, $C345CE)
MenuArrangeDrawSecond:
    lda.b menu_party_members+1
    bmi .L1
    jsl BattleDoorEquipmentStats
    ldx.b menu_member_records+2
    stx.b menu_member_record
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #ver($7B4F,$7B0F)
    jsr.w MenuNameDraw
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($7BCF,$7B8F)
if !JP == 0
    jsr.w MenuCallingDrawNothing
else
    jsr.w MenuCallingDraw
endif
if !JP == 0
    ldy.w #$7B6D
else
    ldy.w #$7B2D
endif
    jsr.w MenuArrangeCommandTop
    ldy.w #ver($7BE3,$7BA3)
    jsr.w MenuArrangeCommandLeft
    ldy.w #ver($7BF7,$7BB7)
    jsr.w MenuArrangeCommandRight
    ldy.w #ver($7C6D,$7C2D)
    jsr.w MenuArrangeCommandBottom
.L1:
    rts

; @routine C3:4526 MenuArrangeDrawThird
; WHAT IT DOES: Draws the third member with his four commands, if there is one.
; HOW: As the first, with the record at $71.
; WAITS: no.
; Entry: carry. Exit: as for the first.
    %at($C34526, $C34607)
MenuArrangeDrawThird:
    lda.b menu_party_members+2
    bmi .L1
    jsl BattleDoorEquipmentStats
    ldx.b menu_member_records+4
    stx.b menu_member_record
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #ver($7D0F,$7CCF)
    jsr.w MenuNameDraw
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($7D8F,$7D4F)
if !JP == 0
    jsr.w MenuCallingDrawNothing
else
    jsr.w MenuCallingDraw
endif
if !JP == 0
    ldy.w #$7D2D
else
    ldy.w #$7CED
endif
    jsr.w MenuArrangeCommandTop
    ldy.w #ver($7DA3,$7D63)
    jsr.w MenuArrangeCommandLeft
    ldy.w #ver($7DB7,$7D77)
    jsr.w MenuArrangeCommandRight
    ldy.w #ver($7E2D,$7DED)
    jsr.w MenuArrangeCommandBottom
.L1:
    rts

; @routine C3:455F MenuArrangeDrawFourth
; WHAT IT DOES: Draws the fourth member with his four commands, if there is one.
; HOW: As the first, with the record at $73.
; WAITS: no.
; Entry: carry. Exit: as for the first.
    %at($C3455F, $C34640)
MenuArrangeDrawFourth:
    lda.b menu_party_members+3
    bmi .L1
    jsl BattleDoorEquipmentStats
    ldx.b menu_member_records+6
    stx.b menu_member_record
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #ver($7ECF,$7E8F)
    jsr.w MenuNameDraw
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($7F4F,$7F0F)
if !JP == 0
    jsr.w MenuCallingDrawNothing
else
    jsr.w MenuCallingDraw
endif
if !JP == 0
    ldy.w #$7EED
else
    ldy.w #$7EAD
endif
    jsr.w MenuArrangeCommandTop
    ldy.w #ver($7F63,$7F23)
    jsr.w MenuArrangeCommandLeft
    ldy.w #ver($7F77,$7F37)
    jsr.w MenuArrangeCommandRight
    ldy.w #ver($7FED,$7FAD)
    jsr.w MenuArrangeCommandBottom
.L1:
    rts

; @routine C3:4598 MenuArrangeCommandTop
; WHAT IT DOES: Writes a member's first command, at the top of the cross.
; HOW: The place word starts a text at $7E:9E89; the command's name follows it.
; WAITS: no.
; Entry: Y the place in the tile map; the member's record at $67. Exit: nothing.
    %at($C34598, $C34679)
MenuArrangeCommandTop:
    jsr.w MenuTextBegin
    jmp.w MenuCommandNameOfSlot

; @routine C3:459E MenuArrangeCommandLeft
; WHAT IT DOES: Writes a member's second command, at the left of the cross.
; HOW: The same with the record's address one further on.
; WAITS: no.
; Entry: Y the place in the tile map; the member's record at $67. Exit: nothing.
    %at($C3459E, $C3467F)
MenuArrangeCommandLeft:
    jsr.w MenuTextBegin
    iny
    jmp.w MenuCommandNameOfSlot

; @routine C3:45A5 MenuArrangeCommandRight
; WHAT IT DOES: Writes a member's third command, at the right of the cross.
; HOW: The same with the record's address two further on.
; WAITS: no.
; Entry: Y the place in the tile map; the member's record at $67. Exit: nothing.
    %at($C345A5, $C34686)
MenuArrangeCommandRight:
    jsr.w MenuTextBegin
    iny
    iny
    jmp.w MenuCommandNameOfSlot

; @routine C3:45AD MenuArrangeCommandBottom
; WHAT IT DOES: Writes a member's fourth command, at the bottom of the cross.
; HOW: The same with the record's address three further on.
; WAITS: no.
; Entry: Y the place in the tile map; the member's record at $67. Exit: carry as the name
; writer leaves it.
    %at($C345AD, $C3468E)
MenuArrangeCommandBottom:
    jsr.w MenuTextBegin
    iny
    iny
    iny
    jmp.w MenuCommandNameOfSlot

; @routine C3:466F MenuArrangeLineSpacing
; WHAT IT DOES: Sets up the line by line effect that spreads the text lines of this screen.
; HOW: Transfer channel 5 writes the third layer's scroll down from the table at C3:468E; the
; channel's bit is added to those the vertical blank switches on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3466F, $C34750)
MenuArrangeLineSpacing:
    lda.b #$02
    sta.w DMAP5
    lda.b #$12
    sta.w BBAD5
    ldy.w #ver($468E,$476F)
    sty.w A1T5L
    lda.b #$C3
    sta.w A1B5
    lda.b #$C3
    sta.w DASB5
    lda.b #$20
    tsb.b menu_table_channels
    rts
