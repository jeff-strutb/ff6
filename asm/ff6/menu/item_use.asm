; Using an item from the bag on a member of the party.

; @routine C3:8A0E MenuItemUseDraw
; WHAT IT DOES: Draws the screen on which a member is chosen for the item.
; HOW: Wipes the maps, draws three windows, sends them, draws the party's lines and the item with its
; count, and sends those.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C38A0E, $C39198)
MenuItemUseDraw:
    jsr.w MenuClearLayer2
    ldy.w #ver($8A3B,$91C5)
    jsr.w MenuWindowHere
    ldy.w #ver($8A3F,$91C9)
    jsr.w MenuWindowHere
    ldy.w #ver($8A43,$91CD)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1Second
    ldy.w #$FFC0
    sty.b menu_layer1_across
    lda.b #$02
    tsb.b menu_mode_flags
    jsr.w MenuMembersDrawClean
    jsr.w MenuItemUseLine
    jmp.w MenuMapsSend

; @routine C3:8A47 MenuItemUseLine
; WHAT IT DOES: Writes the word "Owned", the item's name and how many of it there are.
; HOW: The name without the mark that would lead to its count: the 0 at $7E:9E98 cuts it short.
; WAITS: for the part of a line outside the picture.
; Entry: the item's place in the bag at $4B and $28. Exit: carry as the text writer leaves it.
    %at($C38A47, $C391D1)
MenuItemUseLine:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($8E41,$95B5)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rep #$20
    lda.w #ver($790B,$78CB)
    sta.l menu_built_text
    sep #$20
    tdc
    lda.b menu_hand_number
    tay
    jsr.w MenuItemName
    tdc
if !JP == 0
    sta.l menu_built_text+15
else
    sta.l menu_built_text+11
endif
    jsr.w MenuBuiltText
    bra MenuItemUseCount

; @routine C3:8A6D MenuItemUseCount
; WHAT IT DOES: Writes how many of the item there are, and its name once more.
; HOW: Two digits; the text built before is still at $7E:9E89.
; WAITS: no.
; Entry: the item's place in the bag at $28. Exit: carry as the text writer leaves it.
    %at($C38A6D, $C391F7)
MenuItemUseCount:
    lda.b #$20
    sta.b menu_text_attribute
    tdc
    lda.b menu_chosen_number
    tay
    lda.w bag_counts,y
    jsr.w MenuNumberByte
    ldx.w #$7A93
    jsr.w MenuDigitsLastTwoOfThree
    jmp.w MenuBuiltText

; @routine C3:8A84 MenuStepItemUseOpen
; WHAT IT DOES: Step $6F: opens the screen on which a member is chosen for the item.
; HOW: Sets the screen up, draws it, starts the hand's task and fades in; step $70 comes next.
; WAITS: for a vertical blank, at the end.
; Entry: nothing. Exit: the next step at $26 and $27.
    %at($C38A84, $C3920E)
MenuStepItemUseOpen:
    jsr.w MenuMemberChoiceScreen
    jsr.w MenuItemUseDraw
    jsr.w MenuHandTaskStart
    lda.b #$40
    tsb.b menu_mode_flags
    lda.b #$70
    jmp.w MenuFadeInThen

; @routine C3:8A96 MenuStepItemUse
; WHAT IT DOES: Step $70: uses the item on the member under the hand when A is pressed, and goes back to
; the bag on B.
; HOW: The Rename Card goes a way of its own.
; WAITS: for the part of a line outside the picture when A is pressed.
; Entry: nothing. Exit: the next step at $26 and $27 if there is another.
    %at($C38A96, $C39220)
MenuStepItemUse:
    jsr.w MenuAskLayer1
    jsr.w MenuAskAlsoLayer3
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuItemChosenNumber
    cmp.b #$E7
    beq MenuRenameCardUse
    jsr.w MenuItemUseTry
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq MenuItemUseNothing
    jsr.w MenuSoundHandAlways

; @routine C3:8AB5 MenuItemUseLeave
; WHAT IT DOES: Goes back from the choice of a member to the bag.
; HOW: Bits 1 and 6 of $45 go off and the screen fades out; step $77 follows.
; WAITS: no.
; Entry: nothing. Exit: the next step at $26 and $27.
    %at($C38AB5, $C3923F)
MenuItemUseLeave:
    lda.b #$42
    trb.b menu_mode_flags
    lda.b #$77
    sta.b menu_step_next
    stz.b menu_step

; @routine C3:8ABF MenuItemUseNothing
; WHAT IT DOES: Nothing: the return that two routines share.
; HOW: It returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38ABF, $C39249)
MenuItemUseNothing:
    rts

; @routine C3:8AC0 MenuRenameCardUse
; WHAT IT DOES: Uses a Rename Card on the member under the hand.
; HOW: The menu closes with the answer $FE and the member's record at $0206, upon which the screen for
; names is opened. Characters from number 14 on, who are only guests, are refused.
; WAITS: no.
; Entry: the hand's place in the party at $4B. Exit: the next step at $26 and $27, or none.
    %at($C38AC0, $C3924A)
MenuRenameCardUse:
    jsr.w MenuTargetRecord
    lda.w zero_word,y
    cmp.b #$0E
    bcs .L1
    sty.w menu_next_operand
    jsr.w MenuSoundChosen
    lda.b #$FE
    sta.w menu_answer
    lda.b #$FF
    sta.b menu_step_next
    stz.b menu_step
    lda.b #$E7
    jmp.w MenuBagTake
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; @routine C3:8AE7 MenuItemUseTry
; WHAT IT DOES: Uses the item on the member under the hand if it does him any good, else refuses.
; HOW: Sound, effect, the count and the party's lines anew; when the last one is gone the screen is
; left. A refusal is a sound and a shake of the picture.
; WAITS: for the part of a line outside the picture.
; Entry: the item's place in the bag at $28, the hand's in the party at $4B. Exit: nothing.
    %at($C38AE7, $C39271)
MenuItemUseTry:
    jsr.w MenuItemChosenNumber
    jsr.w MenuTargetRecord
    jsr.w MenuItemWouldHelp
    bcc .L1
    jsr.w MenuEffectC5
    jsr.w MenuItemUseUp
    jsr.w MenuItemUseCount
    jsr.w MenuMembersRedraw
    tdc
    lda.b menu_chosen_number
    tay
    lda.w bag_counts,y
    bne .L2
    jmp.w MenuItemUseLeave
.L1:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L2:
    rts

; @routine C3:8B11 MenuItemUseUp
; WHAT IT DOES: Lets the item work on a member and takes one of it out of the bag.
; HOW: Two calls.
; WAITS: for the part of a line outside the picture.
; Entry: Y is the member's record; the item's place at $28. Exit: nothing.
    %at($C38B11, $C3929B)
MenuItemUseUp:
    jsr.w MenuItemWork
    jsr.w MenuItemChosenNumber
    jmp.w MenuBagTake

; @routine C3:8B1A MenuItemWork
; WHAT IT DOES: Lets the item work on a member: his states, then his hit and magic points.
; HOW: The states go to $F8 and $FB, the battle program's reckoning for items changes them, and they
; come back from $FC and $FF. What the points gain is worked out here.
; WAITS: for the part of a line outside the picture.
; Entry: Y is the member's record; the item's place at $28. Exit: nothing.
    %at($C38B1A, $C392A4)
MenuItemWork:
    lda.w menu_send_first_to,y
    sta.b menu_digits+1
    lda.w menu_send_first_to+1,y
    sta.b menu_digits+4
    phy
    jsr.w MenuItemChosenNumber
    ldx.w #$0002
    jsl BattleDoorMenuDamage
    ply
    lda.b menu_digits+5
    sta.w menu_send_first_to,y
    lda.b menu_scratch_byte_6
    sta.w menu_send_first_to+1,y
    jmp.w MenuItemGivePoints

; @routine C3:8B3D MenuItemWouldHelp
; WHAT IT DOES: Tells whether the item would do a member any good.
; HOW: For the fallen there is only the Fenix Down. A cure wants its own state to be there; what gives
; hit points wants some to be missing, and no state that stops healing. Items it does not know, the
; Fenix Down for the living among them, are refused.
; WAITS: no.
; Entry: Y is the member's record; the item's place at $28. Exit: carry set if it would help.
    %at($C38B3D, $C392C7)
MenuItemWouldHelp:
    lda.w menu_send_first_to,y
    and.b #$80
    bne .L1
    jsr.w MenuItemChosenNumber
    cmp.b #$FE
    beq .L8
    cmp.b #$E8
    beq .L8
    cmp.b #$E9
    beq .L8
    cmp.b #$EA
    beq .L8
    cmp.b #$EB
    beq MenuItemWouldHelpMagic
    cmp.b #$EC
    beq MenuItemWouldHelpMagic
    cmp.b #$ED
    beq MenuItemWouldHelpMagic
    cmp.b #$F1
    beq .L2
    cmp.b #$F2
    beq .L7
    cmp.b #$F3
    beq .L3
    cmp.b #$F4
    beq .L4
    cmp.b #$F5
    beq .L6
    cmp.b #$EE
    beq MenuItemWouldHelpBoth
    cmp.b #$F8
    beq .L5
    cmp.b #$F6
    beq MenuItemWouldHelpSleep
    bra MenuItemAnswerNo
.L1:
    jsr.w MenuItemChosenNumber
    cmp.b #$F0
    beq MenuItemAnswerYes
    bra MenuItemAnswerNo
.L2:
    lda.w menu_send_first_to,y
    and.b #$02
    beq MenuItemAnswerNo
    bra MenuItemAnswerYes
.L3:
    lda.w menu_send_first_to,y
    and.b #$01
    beq MenuItemAnswerNo
    bra MenuItemAnswerYes
.L4:
    lda.w menu_send_first_to,y
    and.b #$40
    beq MenuItemAnswerNo
    bra MenuItemAnswerYes
.L5:
    lda.w menu_send_first_to,y
    and.b #$20
    beq MenuItemAnswerNo
    bra MenuItemAnswerYes
.L6:
    lda.w menu_send_first_to,y
    and.b #$65
    beq MenuItemAnswerNo
    bra MenuItemAnswerYes
.L7:
    lda.w menu_send_first_to,y
    and.b #$04
    beq MenuItemAnswerNo
    bra MenuItemAnswerYes
.L8:
    lda.w menu_send_first_to,y
    and.b #$C2
    bne MenuItemAnswerNo
    jsr.w MenuCapHitPoints
    bcc MenuItemAnswerYes

; @routine C3:8BD0 MenuItemAnswerNo
; WHAT IT DOES: The answer that the item would not help.
; HOW: Carry clear.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C38BD0, $C3935A)
MenuItemAnswerNo:
    clc
    rts

; @routine C3:8BD2 MenuItemWouldHelpSleep
; WHAT IT DOES: The question for a Sleeping Bag.
; HOW: A jump.
; WAITS: no.
; Entry: Y is the member's record. Exit: as the next routine.
    %at($C38BD2, $C3935C)
MenuItemWouldHelpSleep:
    jmp.w MenuItemWouldHelpRest

; @routine C3:8BD5 MenuItemWouldHelpMagic
; WHAT IT DOES: The question for what gives magic points.
; HOW: Not for those who cannot be healed; else some must be missing.
; WAITS: no.
; Entry: Y is the member's record. Exit: carry set if it would help.
    %at($C38BD5, $C3935F)
MenuItemWouldHelpMagic:
    lda.w menu_send_first_to,y
    and.b #$C2
    bne MenuItemAnswerNo
    jsr.w MenuCapMagicPoints
    bcc MenuItemAnswerYes
    bra MenuItemAnswerNo

; @routine C3:8BE3 MenuItemAnswerYes
; WHAT IT DOES: The answer that the item would help.
; HOW: Carry set.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C38BE3, $C3936D)
MenuItemAnswerYes:
    sec
    rts

; @routine C3:8BE5 MenuItemWouldHelpBoth
; WHAT IT DOES: The question for what gives hit points and magic points.
; HOW: Not for those who cannot be healed; else some of either must be missing.
; WAITS: no.
; Entry: Y is the member's record. Exit: carry set if it would help.
    %at($C38BE5, $C3936F)
MenuItemWouldHelpBoth:
    lda.w menu_send_first_to,y
    and.b #$C2
    bne MenuItemAnswerNo
    jsr.w MenuCapHitPoints
    bcc MenuItemAnswerYes
    jsr.w MenuCapMagicPoints
    bcc MenuItemAnswerYes
    bra MenuItemAnswerNo

; @routine C3:8BF8 MenuItemWouldHelpAnyone
; WHAT IT DOES: Asks for each of the four members whether hit or magic points could be given to him,
; and stops at the first. Nothing calls it.
; HOW: The records' addresses are at $6D; the place of the one asked about is kept at $ED. It may once
; have been the Megalixir's question. The answer is in the carry, which no one takes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38BF8, $C39382)
MenuItemWouldHelpAnyone:
    tdc
    tax
.L1:
    stx.b menu_scratch_bank_2
    ldy.w menu_member_records,x
    beq .L2
    jsr.w MenuItemWouldHelpBoth
    bcs MenuItemAnswerYes
.L2:
    ldx.b menu_scratch_bank_2
    inx
    inx
    cpx.w #$0008
    bne .L1
    bra MenuItemAnswerNo

; @routine C3:8C11 MenuItemWouldHelpRest
; WHAT IT DOES: The question for a night's rest: any state it takes away, or points missing.
; HOW: Every bit of the first byte of states but bit 3, and bit 7 of the second one.
; WAITS: no.
; Entry: Y is the member's record. Exit: carry set if it would help.
    %at($C38C11, $C3939B)
MenuItemWouldHelpRest:
    lda.w menu_send_first_to,y
    and.b #$F7
    bne MenuItemAnswerYes
    lda.w menu_send_first_to+1,y
    and.b #$80
    bne MenuItemAnswerYes
    jsr.w MenuCapHitPoints
    bcc MenuItemAnswerYes
    jsr.w MenuCapMagicPoints
    bcc MenuItemAnswerYes
    bra MenuItemAnswerNo

; @routine C3:8C2B MenuItemChosenNumber
; WHAT IT DOES: Tells which item is being used.
; HOW: Looks in the bag at the place kept at $28.
; WAITS: no.
; Entry: nothing. Exit: A is the item.
    %at($C38C2B, $C393B5)
MenuItemChosenNumber:
    tdc
    lda.b menu_chosen_number
    tax
    lda.w bag_items,x
    rts

; @routine C3:8C33 MenuItemGivePoints
; WHAT IT DOES: Gives a member the hit and magic points that the item is worth.
; HOW: The item's flags say which of the two. The amount is a number of points, or so many sixteenths of
; the most he can have, counting what his equipment adds. The routine that keeps points below their
; limit cuts off what is too much.
; WAITS: for the part of a line outside the picture.
; Entry: Y is the member's record; the item's place at $28. Exit: nothing.
    %at($C38C33, $C393BD)
MenuItemGivePoints:
    phy
    jsr.w MenuItemChosenNumber
    jsr.w MenuItemRecordOffset
    ply
    ldx.w MPYL
    stx.b menu_relic_first_before
    jsr.w MenuItemStrength
    lda.l item_data+19,x
    bmi .L3
    and.b #$08
    beq .L1
    rep #$21
    lda.b item_used_sixteenths
    adc.w menu_buttons_new+1,y
    sta.w menu_buttons_new+1,y
    sep #$20
    jsr.w MenuCapHitPoints
.L1:
    ldx.b menu_relic_first_before
    lda.l item_data+19,x
    and.b #$10
    beq .L2
    rep #$21
    lda.b item_used_sixteenths
    adc.w menu_buttons_before+1,y
    sta.w menu_buttons_before+1,y
    sep #$20
    jsr.w MenuCapMagicPoints
.L2:
    rts
.L3:
    lda.l item_data+19,x
    and.b #$08
    beq .L4
    lda.w menu_buttons_repeating+1,y
    sta.b menu_scratch_word_2
    lda.w menu_buttons_before,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitHitPoints
    jsr.w MenuItemShare
    rep #$21
    lda.b menu_scratch_bank_1
    adc.w menu_buttons_new+1,y
    sta.w menu_buttons_new+1,y
    sep #$20
    jsr.w MenuCapHitPoints
.L4:
    ldx.b menu_relic_first_before
    lda.l item_data+19,x
    and.b #$10
    beq .L5
    lda.w menu_sprite_place+1,y
    sta.b menu_scratch_word_2
    lda.w menu_sprite_bits_place,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitMagicPoints
    jsr.w MenuItemShare
    rep #$21
    lda.b menu_scratch_bank_1
    adc.w menu_buttons_before+1,y
    sta.w menu_buttons_before+1,y
    sep #$20
    jsr.w MenuCapMagicPoints
.L5:
    rts

; @routine C3:8CCD MenuItemStrength
; WHAT IT DOES: Takes out how much the item gives.
; HOW: Byte 20 of its record, as a word at $B2.
; WAITS: no.
; Entry: X is the offset of the item's record. Exit: nothing.
    %at($C38CCD, $C39457)
MenuItemStrength:
    lda.l item_data+20,x
    sta.b item_used_sixteenths
    stz.b item_used_sixteenths+1
    rts

; @routine C3:8CD6 MenuItemShare
; WHAT IT DOES: Works out so many sixteenths of a number.
; HOW: The picture chip's multiplier gives 24 bits, which are shifted down four times. It takes both
; numbers as signed; neither ever gets that large.
; WAITS: for the part of a line outside the picture.
; Entry: the number at $F3, the sixteenths at $B2. Exit: the share at $E9.
    %at($C38CD6, $C39460)
MenuItemShare:
    lda.w HVBJOY
    and.b #$40
    beq MenuItemShare
    lda.b menu_scratch_word_2
    sta.w M7A
    lda.b menu_scratch_word_2+1
    sta.w M7A
    lda.b item_used_sixteenths
    sta.w M7B
    sta.w M7B
    lda.w MPYH
    sta.b menu_scratch_address_2
    stz.b menu_scratch_address_2+1
    rep #$20
    lda.w MPYL
    sta.b menu_scratch_bank_1
    lsr.b menu_scratch_address_2
    ror.b menu_scratch_bank_1
    lsr.b menu_scratch_address_2
    ror.b menu_scratch_bank_1
    lsr.b menu_scratch_address_2
    ror.b menu_scratch_bank_1
    lsr.b menu_scratch_address_2
    ror.b menu_scratch_bank_1
    sep #$20
    rts
