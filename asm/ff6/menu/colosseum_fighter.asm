; The colosseum's second screen: the opponent, the prize, and who of the party fights.

; @routine C3:ADB7 MenuStepFighterOpen
; WHAT IT DOES: The menu step that opens the screen on which the colosseum's fighter is chosen.
; HOW: Readies the party's records, colours and pictures (which draws the monster too), starts the
; hand, the task of the sign between the two names and the one that shows the fighter, draws the
; screen, and sets the fade in with the choosing step after it.
; WAITS: for the vertical blank, once.
; Entry: $0205 is the item bet. Exit: nothing.
    %at($C3ADB7, $C3B724)
MenuStepFighterOpen:
    jsr.w MenuScreenOff
    stz.b menu_table_channels
    jsr.w MenuWindowDesignSet
    jsr.w MenuListParty
    lda.b #$02
    jsl MenuWindowShading
    jsr.w MenuWindowMaskStart
    jsr.w MenuLoadColosseumMatch
    lda.b #$02
    sta.b menu_hands_shown
    jsr.w MenuFighterHandData
    jsr.w MenuFighterHandPlace
    jsr.w MenuHandTaskStart
    jsr.w MenuVersusStart
    jsr.w MenuSaveAskScrollRows
    jsr.w MenuFighterDraw
    lda.b #$01
    tsb.b menu_mode_flags
    jsr.w MenuLetterColourSet
    lda.b #$01
    ldy.w #lo16(MenuFighterShowTask)
    jsr.w MenuTaskStart
    lda.b #$76
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jsr.w MenuClearScroll
    jsr.w MenuAskLayer1
    jsr.w MenuScreenOn
    jmp.w MenuAskLayer3

; @routine C3:AE07 MenuVersusStart
; WHAT IT DOES: Starts the task that shows the sign between the opponent and the fighter.
; HOW: The task is MenuVersusTask, in the first group.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AE07, $C3B774)
MenuVersusStart:
    lda.b #$01
    ldy.w #lo16(MenuVersusTask)
    jmp.w MenuTaskStart

; @routine C3:AE0F MenuStepFighter
; WHAT IT DOES: The menu step in which the colosseum's fighter is chosen.
; HOW: Moves the hand. A on a character keeps his number at $0208 and closes the menu; on an empty
; place it makes the wrong sound.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AE0F, $C3B77C)
MenuStepFighter:
    jsr.w MenuAskLayer3
    jsr.w MenuFighterHandMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L2
    jsr.w MenuFighterUnderHand
    bmi .L1
    sta.w colosseum_fighter
    jsr.w MenuSoundChosen
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    rts
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L2:
    rts

; @routine C3:AE34 MenuFighterDraw
; WHAT IT DOES: Draws the screen on which the colosseum's fighter is chosen.
; HOW: Three windows, the four members, the request to choose, the opponent's name, the item bet and
; the prize. Clears one tile of video memory at $5000 for the blanks around the monster. Then either
; the tiles of the monster or, in his place, Shadow.
; WAITS: for a horizontal blank before each item's name.
; Entry: nothing. Exit: nothing.
    %at($C3AE34, $C3B7A1)
MenuFighterDraw:
    lda.b #$01
    sta.w BG1SC
    ldy.w #ver($B33F,$BCAC)
    jsr.w MenuWindowHere
    ldy.w #ver($B343,$BCB0)
    jsr.w MenuWindowHere
    ldy.w #ver($B347,$BCB4)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer3
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuFighterFirst
    jsr.w MenuFighterSecond
    jsr.w MenuFighterThird
    jsr.w MenuFighterFourth
    ldy.w #ver($B40F,$BD7C)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuOpponentName
    jsr.w MenuBetName
    jsr.w MenuPrizeName
    jsr.w MenuSendLayer3
    ldy.w #$5000
    sty.w VMADDL
    jsr.w MenuTileEmpty
    jsr.w MenuClearLayer1
    jsr.w MenuShadowOpponent
    lda.w menu_operand
    bne .L1
    jsr.w MenuMonsterMap
    jmp.w MenuSendLayer1
.L1:
    jsr.w MenuShadowShow
    jmp.w MenuSendLayer1

; @routine C3:AE93 MenuShadowOpponent
; WHAT IT DOES: Decides whether Shadow is the opponent.
; HOW: He is if item $29 is bet and bit 7 of the event flags at $1EBD is set; then $0201 becomes 1.
; WAITS: no.
; Entry: $0205 is the item bet. Exit: nothing.
    %at($C3AE93, $C3B800)
MenuShadowOpponent:
    lda.w menu_answer
    cmp.b #$29
    bne .L1
    lda.w rare_items_held+3
    and.b #$80
    beq .L1
    lda.b #$01
    sta.w menu_operand
.L1:
    rts

; @routine C3:AEA7 MenuShadowShow
; WHAT IT DOES: Shows Shadow as the opponent: his name and his figure.
; HOW: Starts the task that draws a character's figure in state 1, sets bit 1 of the slot's $364A,
; and gives it the pictures of figure 3 at X $38, Y $68.
; WAITS: no; but see the search for his record.
; Entry: nothing. Exit: carry as the figure's routine leaves it.
    %at($C3AEA7, $C3B814)
MenuShadowShow:
    jsr.w MenuShadowName
    lda.b #$02
    tsb.b ending_names_end
    lda.b #$02
    ldy.w #lo16(MenuFigureUpperTask)
    jsr.w MenuTaskStart
    lda.b #$01
    sta.l menu_task_state,x
    lda.l menu_task_look,x
    ora.b #$02
    sta.l menu_task_look,x
    txy
    lda.b #$38
    sta.b menu_scratch_byte_2
    lda.b #$68
    sta.b menu_scratch_byte_3
    tdc
    lda.b #$03
    jsr.w MenuFigurePictures
    jsr.w MenuFigurePlace
    rts

; @routine C3:AED9 MenuShadowName
; WHAT IT DOES: Finds Shadow's record and writes his name.
; HOW: Looks through the 16 records for actor 3 and leaves the record's address at $67.
; WAITS: no; but if no record is his the original stops there for good in a loop.
; Entry: nothing. Exit: nothing.
    %at($C3AED9, $C3B846)
MenuShadowName:
    tdc
    tax
.L1:
    stx.b menu_scratch_address_1
    rep #$20
    lda.l character_record_addresses,x
    tax
    sep #$20
    lda.w zero_word,x
    cmp.b #$03
    beq .L3
    ldx.b menu_scratch_address_1
    inx
    inx
    cpx.w #$0020
    bne .L1
.L2:
    bra .L2
.L3:
    stx.b menu_member_record
    ldy.w #$7C11
    jmp.w MenuNameDraw

; @routine C3:B17D MenuFighterFirst
; WHAT IT DOES: Shows the party's first member on the colosseum's screen.
; HOW: Name and figure, the figure at X $20.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B17D, $C3BAEA)
MenuFighterFirst:
    ldy.b menu_member_records
    beq .L1
    sty.b menu_member_record
    ldy.w #$7E4F
    jsr.w MenuFighterNameAndTask
    lda.b #$20
    sta.b menu_scratch_byte_2
    lda.b #$A8
    sta.b menu_scratch_byte_3
    lda.b menu_party_members
    jsr.w MenuFighterFigure
.L1:
    rts

; @routine C3:B197 MenuFighterSecond
; WHAT IT DOES: Shows the party's second member on the colosseum's screen.
; HOW: Name and figure, the figure at X $58.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B197, $C3BB04)
MenuFighterSecond:
    ldy.b menu_member_records+2
    beq .L1
    sty.b menu_member_record
    ldy.w #$7E5D
    jsr.w MenuFighterNameAndTask
    lda.b #$58
    sta.b menu_scratch_byte_2
    lda.b #$A8
    sta.b menu_scratch_byte_3
    lda.b menu_party_members+1
    jsr.w MenuFighterFigure
.L1:
    rts

; @routine C3:B1B1 MenuFighterThird
; WHAT IT DOES: Shows the party's third member on the colosseum's screen.
; HOW: Name and figure, the figure at X $90.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B1B1, $C3BB1E)
MenuFighterThird:
    ldy.b menu_member_records+4
    beq .L1
    sty.b menu_member_record
    ldy.w #$7E6B
    jsr.w MenuFighterNameAndTask
    lda.b #$90
    sta.b menu_scratch_byte_2
    lda.b #$A8
    sta.b menu_scratch_byte_3
    lda.b menu_party_members+2
    jsr.w MenuFighterFigure
.L1:
    rts

; @routine C3:B1CB MenuFighterFourth
; WHAT IT DOES: Shows the party's fourth member on the colosseum's screen.
; HOW: Name and figure, the figure at X $C8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B1CB, $C3BB38)
MenuFighterFourth:
    ldy.b menu_member_records+6
    beq .L1
    sty.b menu_member_record
    ldy.w #$7E79
    jsr.w MenuFighterNameAndTask
    lda.b #$C8
    sta.b menu_scratch_byte_2
    lda.b #$A8
    sta.b menu_scratch_byte_3
    lda.b menu_party_members+3
    jsr.w MenuFighterFigure
.L1:
    rts

; @routine C3:B1E5 MenuFighterNameAndTask
; WHAT IT DOES: Writes a member's name and starts the task that will draw his figure.
; HOW: The task goes into the second group.
; WAITS: no.
; Entry: Y is the name's place in the tile map, $67 the member's record. Exit: A 0, Y the task's slot.
    %at($C3B1E5, $C3BB52)
MenuFighterNameAndTask:
    jsr.w MenuNameDraw
    lda.b #$02
    ldy.w #lo16(MenuFigureUpperTask)
    jsr.w MenuTaskStart
    txy
    tdc
    rts

; @routine C3:B1F3 MenuFighterFigure
; WHAT IT DOES: Gives a task the pictures and the place of a character's figure.
; HOW: The figure is the one named by the second byte of his record, or an imp if he is one.
; WAITS: no.
; Entry: A is the character, Y the task's slot, $E1 and $E2 the place. Exit: nothing.
    %at($C3B1F3, $C3BB60)
MenuFighterFigure:
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    tax
    sep #$20
    lda.w menu_send_first_to,x
    and.b #$20
    beq .L1
    tdc
    lda.b #$0F
    bra .L2
.L1:
    tdc
    lda.w zero_word+1,x
.L2:
    jsr.w MenuFigurePictures

; @routine C3:B211 MenuFigurePlace
; WHAT IT DOES: Puts a task's figure in its place.
; HOW: Sets the bank of its pictures and its X and Y, whose high bytes become 0. The original comes
; here with the data bank on work RAM and sets it back to 0.
; WAITS: no.
; Entry: Y is the task's slot, $E1 is X and $E2 is Y. Exit: nothing.
    %at($C3B211, $C3BB7E)
MenuFigurePlace:
    lda.b #$D8
    sta.w menu_task_animation_bank,y
    lda.b menu_scratch_byte_2
    sta.w menu_task_across,y
    lda.b menu_scratch_byte_3
    sta.w menu_task_down,y
    tdc
    sta.w menu_task_across+1,y
    sta.w menu_task_down+1,y
    lda.b #$00
    pha
    plb
    rts

; @routine C3:B22C MenuColosseumMatch
; WHAT IT DOES: Looks up what betting an item leads to: the monster, the prize, and whether the prize
; is kept secret.
; HOW: Four bytes for each item in ROM, the second of which is not used here.
; WAITS: no.
; Entry: $0205 is the item. Exit: $0206, $0207 and $0209.
    %at($C3B22C, $C3BB99)
MenuColosseumMatch:
    tdc
    lda.w menu_answer
    rep #$20
    asl a
    asl a
    tax
    sep #$20
    lda.l colosseum_matches,x
    sta.w menu_next_operand
    lda.l colosseum_matches+2,x
    sta.w colosseum_prize
    lda.l colosseum_matches+3,x
    sta.w colosseum_prize_secret
    rts

; @routine C3:B24D MenuBetName
; WHAT IT DOES: Writes the name of the item bet.
; HOW: At the right, by the shared writer of names.
; WAITS: for a horizontal blank.
; Entry: nothing. Exit: nothing.
    %at($C3B24D, $C3BBBA)
MenuBetName:
    lda.w menu_answer
    ldx.w #ver($792B,$78EF)
    bra MenuColosseumItemName

; @routine C3:B255 MenuPrizeName
; WHAT IT DOES: Writes the name of the prize, or question marks if it is secret.
; HOW: $0209 says which; the name goes to the left.
; WAITS: for a horizontal blank.
; Entry: nothing. Exit: nothing.
    %at($C3B255, $C3BBC2)
MenuPrizeName:
    lda.w colosseum_prize_secret
    beq .L1
    jmp.w MenuPrizeSecret
.L1:
    lda.w colosseum_prize
    ldx.w #ver($790D,$78D1)

; @routine C3:B263 MenuColosseumItemName
; WHAT IT DOES: Writes an item's name on the colosseum's screen.
; HOW: Builds the text at $7E:9E89: the place, the name, and a 0 at $9E98 that ends it; then draws it.
; WAITS: for a horizontal blank, as the name's address comes from the screen's multiplier.
; Entry: A is the item, X the place in the tile map. Exit: nothing.
    %at($C3B263, $C3BBD0)
MenuColosseumItemName:
    pha
    ldy.w #$9E8B
    sty.w WMADDL
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    pla
    jsr.w MenuItemNameLetters
    tdc
if !JP == 0
    sta.l menu_built_text+15
else
    sta.l menu_built_text+11
endif
    jmp.w MenuBuiltText

; @routine C3:B286 MenuPrizeSecret
; WHAT IT DOES: Writes question marks in place of the prize's name.
; HOW: A text in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B286, $C3BBF3)
MenuPrizeSecret:
    ldy.w #ver($B427,$BD8E)
    jsr.w MenuTextHere
    rts

; @routine C3:B28D MenuOpponentName
; WHAT IT DOES: Writes the monster's name.
; HOW: Puts its place before the text at $7E:9E89, chooses the monsters' list of names, takes the
; name of the monster at $0206 and draws it.
; WAITS: for a horizontal blank, inside the taking of the name.
; Entry: nothing. Exit: nothing.
    %at($C3B28D, $C3BBFA)
MenuOpponentName:
    rep #$20
    lda.w #ver($7C4F,$7C11)
    sta.l menu_built_text
    sep #$20
    jsr.w MenuMonsterNames
    tdc
    lda.w menu_next_operand
    jsr.w MenuBuildName
    jmp.w MenuBuiltText

; @routine C3:B2A5 MenuFighterShowTask
; WHAT IT DOES: The task that shows the character under the hand, name and figure, opposite the
; monster.
; HOW: Each frame it writes the name and starts a task in state 1 for the figure, at X $B8, Y $68; on
; an empty place it writes blanks. The task never ends itself.
; WAITS: no.
; Entry: $4B is the hand's place. Exit: true, which keeps the task.
    %at($C3B2A5, $C3BC12)
MenuFighterShowTask:
    phb
    lda.b #$00
    pha
    plb
    tdc
    lda.b menu_hand_number
    asl a
    tax
    ldy.b menu_member_records,x
    beq .L1
    sty.b menu_member_record
    ldy.w #ver($7C75,$7C35)
    jsr.w MenuNameDraw
    lda.b #$02
    tsb.b ending_names_end
    lda.b #$02
    ldy.w #lo16(MenuFigureGroupTask)
    jsr.w MenuTaskStart
    lda.b #$01
    sta.l menu_task_state,x
    txy
    tdc
    lda.b #$B8
    sta.b menu_scratch_byte_2
    lda.b #$68
    sta.b menu_scratch_byte_3
    jsr.w MenuFighterUnderHand
    jsr.w MenuFighterFigure
    bra .L2
.L1:
    jsr.w MenuFighterNoName
.L2:
    plb
    sec
    rts

; @routine C3:B2E5 MenuFighterNoName
; WHAT IT DOES: Writes blanks where the fighter's name stands.
; HOW: A text in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B2E5, $C3BC52)
MenuFighterNoName:
    ldy.w #ver($B406,$BD73)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:B2EC MenuFighterUnderHand
; WHAT IT DOES: Reads the number of the character under the hand.
; HOW: From the four at $69; an empty place holds $FF.
; WAITS: no.
; Entry: $4B is the hand's place. Exit: A is the character, negative if there is none.
    %at($C3B2EC, $C3BC59)
MenuFighterUnderHand:
    tdc
    lda.b menu_hand_number
    tax
    lda.b menu_party_members,x
    rts

; @routine C3:B2F3 MenuVersusTask
; WHAT IT DOES: The task that shows the sign between the opponent and the fighter.
; HOW: Two states: begin, then draw.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3B2F3, $C3BC60)
MenuVersusTask:
    tax
    jmp.w (MenuVersusStateTable,x)

; @routine C3:B2FB MenuVersusBegin
; WHAT IT DOES: Sets the sign's pictures and place, and draws it for the first time.
; HOW: The list of pictures is in bank $D8; the place is X $70, Y $60. Moves on to state 1.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true: the task goes on.
    %at($C3B2FB, $C3BC68)
MenuVersusBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #ver($EC87,$ED11)
    sta.w menu_task_animation,x
    lda.w #$0070
    sta.w menu_task_across,x
    lda.w #$0060
    sta.w menu_task_down,x
    sep #$20
    inc.w menu_task_state,x
    lda.b #$D8
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin

; @routine C3:B31E MenuVersusDraw
; WHAT IT DOES: Draws the sign between the opponent and the fighter.
; HOW: The shared drawing of a task.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true: the task goes on.
    %at($C3B31E, $C3BC8B)
MenuVersusDraw:
    jsr.w MenuTaskDraw
    sec
    rts

; @routine C3:B323 MenuFighterHandData
; WHAT IT DOES: Gives the hand the layout of the fighter screen: four places in a row.
; HOW: Points at the five bytes in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B323, $C3BC90)
MenuFighterHandData:
    ldy.w #ver($B332,$BC9F)
    jmp.w MenuHandLayoutHere

; @routine C3:B329 MenuFighterHandMove
; WHAT IT DOES: Moves the hand on the fighter screen by the buttons and puts it in its place.
; HOW: The move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B329, $C3BC96)
MenuFighterHandMove:
    jsr.w MenuHandMove

; @routine C3:B32C MenuFighterHandPlace
; WHAT IT DOES: Puts the hand beside the member it is on.
; HOW: Points at the four places in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3B32C, $C3BC99)
MenuFighterHandPlace:
    ldy.w #ver($B337,$BCA4)
    jmp.w MenuHandPlaceAcrossFirst

; The jump table of MenuVersusTask.
    %at($C3B2F7, $C3BC64)
MenuVersusStateTable:
    dw lo16(MenuVersusBegin)
    dw lo16(MenuVersusDraw)
