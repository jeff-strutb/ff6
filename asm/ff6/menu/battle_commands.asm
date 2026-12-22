; The battle commands on the status screen: their names, and the list from which the one who
; imitates everybody may choose.

; @routine C3:5DC1 MenuCommandChoiceDraw
; WHAT IT DOES: Builds and draws the list of commands that Gogo may take: every command of every
; character the player has met, once each, if it is one that can be lent.
; HOW: The four commands of each of 16 characters go to $7E:9E09, $FF for those not met yet. Later
; copies of a command become $FF; the search for them also looks at the byte behind the list. Those
; whose flags at CF:FE00 have bit 0 set go to $7E:9D8A, behind an $FF for "none", their number to
; $7E:9D89; $12, the imitator's own, is left out. The window, and the one that shows its left edge
; on the other screen, are made as high as the list, three tiles to two names. Names are two lines
; apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35DC1, $C3641E)
MenuCommandChoiceDraw:
    ldx.w #$9E09
    stx.w WMADDL
    tdc
    tax
.L1:
    phx
    rep #$20
    txa
    asl a
    tax
    lda.w event_roster_first
    and.l character_bits,x
    beq .L2
    rep #$20
    lda.l character_record_addresses,x
    tax
    sep #$20
    lda.w menu_send_first_from,x
    sta.w WMDATA
    lda.w menu_send_first_from+1,x
    sta.w WMDATA
    lda.w menu_send_first_from+2,x
    sta.w WMDATA
    lda.w menu_send_second_size,x
    sta.w WMDATA
    bra .L3
.L2:
    sep #$20
    lda.b #$FF
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
.L3:
    plx
    inx
    cpx.w #$0010
    bne .L1
    tdc
    tax
.L4:
    phx
    lda.l menu_second_list,x
.L5:
    cmp.l menu_second_list+1,x
    bne .L6
    pha
    lda.b #$FF
    sta.l menu_second_list+1,x
    pla
.L6:
    inx
    cpx.w #$0040
    bne .L5
    plx
    inx
    cpx.w #$0040
    bne .L4
    ldx.w #$9D8A
    stx.w WMADDL
    lda.b #$FF
    sta.w WMDATA
    tdc
    tax
    tay
.L7:
    tdc
    phx
    lda.l menu_second_list,x
    bmi .L8
    cmp.b #$12
    beq .L8
    sta.b menu_scratch_byte_1
    asl a
    tax
    lda.l command_data,x
    and.b #$01
    beq .L8
    lda.b menu_scratch_byte_1
    sta.w WMDATA
    iny
.L8:
    plx
    inx
    cpx.w #$0040
    bne .L7
    iny
    tya
    sta.l menu_list_entries
    ldx.w #$AA8D
    stx.w WMADDL
    tdc
    tax
.L9:
    lda.l command_choice_windows,x
    sta.w WMDATA
    inx
    cpx.w #$0008
    bne .L9
    tya
    sta.b menu_scratch_byte_3
    clc
    adc.b menu_scratch_byte_3
    adc.b menu_scratch_byte_3
    and.b #$FE
    beq .L10
    inc a
    inc a
.L10:
    lsr a
    sta.l menu_work_list+3
    sta.l menu_work_list+7
    ldy.w #$AA8D
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jsr.w MenuWindow
    ldy.w #$AA91
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jsr.w MenuWindow
    lda.l menu_list_entries
    sta.b menu_scratch_entry
    stz.b menu_scratch_row
    tdc
    tax
    ldy.w #ver($80C9,$808B)
.L11:
    phx
    phy
    lda.l menu_counted_list,x
    jsr.w MenuCommandNameAt
    ply
    rep #$20
    tya
    clc
    adc.w #$0080
    tay
    sep #$20
    plx
    inx
    cpx.b menu_scratch_entry
    bne .L11
    jmp.w MenuCommandChoicePatch

; @routine C3:5ED7 MenuCommandNameAt
; WHAT IT DOES: Writes a command's name at a place in a tile map, or blanks for $FF.
; HOW: The place goes in front of the text at $7E:9E89. The carry handed on is of no account, as
; the text always has letters.
; WAITS: no.
; Entry: A is the command, Y the place. Exit: nothing.
    %at($C35ED7, $C36534)
MenuCommandNameAt:
    pha
    jsr.w MenuTextBegin
    pla
    bmi MenuCommandNameBlank
    jmp.w MenuCommandName

; @routine C3:5EE1 MenuCommandNameOfSlot
; WHAT IT DOES: Writes the name of the command a character has in one of his four slots, as his
; relics change it, or blanks if he cannot use it.
; HOW: Asks MenuCommandInSlot. The place in the map has been set with the text already.
; WAITS: no.
; Entry: A's high byte as the caller has it, 0; Y is the character's record plus the slot. Exit: as
; MenuCommandNameEnd.
    %at($C35EE1, $C3653E)
MenuCommandNameOfSlot:
    jsr.w MenuCommandInSlot
    bmi MenuCommandNameBlank

; @routine C3:5EE6 MenuCommandName
; WHAT IT DOES: Writes a command's name in the colour that says if it can be used.
; HOW: Names are 7 letters in the US version, 6 in the Japanese one; the offset is summed up in 8
; bits, with A's high byte on top.
; WAITS: no.
; Entry: A is the command, its high byte 0; the text's place is set. Exit: as MenuCommandNameEnd.
    %at($C35EE6, $C36543)
MenuCommandName:
    jsr.w MenuCommandColour
if !JP == 0
    sta.b menu_scratch_byte_3
endif
    pha
    asl a
    asl a
    sta.b menu_scratch_byte_1
    pla
    asl a
    clc
    adc.b menu_scratch_byte_1
if !JP == 0
    adc.b menu_scratch_byte_3
endif
    tax
    ldy.w #ver($0007,$0006)
.L1:
    lda.l command_names,x
    sta.w WMDATA
    inx
    dey
    bne .L1

; @routine C3:5F06 MenuCommandNameEnd
; WHAT IT DOES: Ends the text of a command's name and writes it into the map.
; HOW: A 0 behind the letters, then the writer for the text at $7E:9E89.
; WAITS: no.
; Entry: carry as the caller has it. Exit: carry as the text writer leaves it.
    %at($C35F06, $C3655F)
MenuCommandNameEnd:
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:5F0C MenuCommandNameBlank
; WHAT IT DOES: Writes blanks where a command's name would be.
; HOW: As many as a name has letters.
; WAITS: no.
; Entry: carry as the caller has it. Exit: as MenuCommandNameEnd.
    %at($C35F0C, $C36565)
MenuCommandNameBlank:
    lda.b #$FF
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
if !JP == 0
    sta.w WMDATA
endif
    bra MenuCommandNameEnd

; @routine C3:5F25 MenuCommandColour
; WHAT IT DOES: Picks the colour for a command's name: grey for the two that need a certain weapon
; when neither hand holds one.
; HOW: The hands' flags at $11DA and $11DB: bit 7 for command $0B, bit 1 for command $07.
; WAITS: no.
; Entry: A is the command. Exit: the attribute at $29.
    %at($C35F25, $C3657B)
MenuCommandColour:
    pha
    cmp.b #$0B
    beq .L3
    cmp.b #$07
    beq .L4
.L1:
    lda.b #$20
    sta.b menu_text_attribute
    pla
    rts
.L2:
    lda.b #$24
    sta.b menu_text_attribute
    pla
    rts
.L3:
    lda.w worn_weapon_effects
    ora.w worn_weapon_effects+1
    bpl .L2
    bra .L1
.L4:
    lda.w worn_weapon_effects
    ora.w worn_weapon_effects+1
    bit.b #$02
    beq .L2
    bra .L1

; @routine C3:5F50 MenuCommandChoicePatch
; WHAT IT DOES: Gives a patch of nine by six window tiles on the second screen of layer 2 the
; attribute $3D, which puts them in front.
; HOW: Writes every second byte of six lines of the map from $7E:61CA on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C35F50, $C365A6)
MenuCommandChoicePatch:
    ldx.w #$61CA
    stx.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldx.w #$0006
.L1:
    tdc
    tay
    lda.b #$3D
.L2:
    sta.b [menu_scratch_address_1],y
    iny
    iny
    cpy.w #$0012
    bne .L2
    rep #$20
    lda.b menu_scratch_address_1
    clc
    adc.w #$0040
    sta.b menu_scratch_address_1
    sep #$20
    dex
    bne .L1
    rts

; @routine C3:6102 MenuStatusCommands
; WHAT IT DOES: Writes the names of a character's four commands on the status screen.
; HOW: One under the other, two lines apart.
; WAITS: no.
; Entry: the character's record at $67. Exit: nothing.
    %at($C36102, $C36758)
MenuStatusCommands:
    ldy.w #ver($7BF1,$7BB1)
    jsr.w MenuTextBegin
    jsr.w MenuCommandNameOfSlot
    ldy.w #ver($7C71,$7C31)
    jsr.w MenuTextBegin
    iny
    jsr.w MenuCommandNameOfSlot
    ldy.w #ver($7CF1,$7CB1)
    jsr.w MenuTextBegin
    iny
    iny
    jsr.w MenuCommandNameOfSlot
    ldy.w #ver($7D71,$7D31)
    jsr.w MenuTextBegin
    iny
    iny
    iny
    jmp.w MenuCommandNameOfSlot

; @routine C3:612C MenuCommandInSlot
; WHAT IT DOES: Tells which command a slot really offers: none if the character cannot use it yet,
; another if a relic changes it.
; HOW: Magic needs a spell or an esper, Morph bit 2 of $1DD1, Leap bit 2 of $11E4, Dance a dance at
; $1D4C. Bits 6 to 2 of the relic flags at $11D6 change five commands in turn: the old ones are at
; C3:6198, the new ones at C3:619D.
; WAITS: no.
; Entry: A's high byte as the caller has it; Y is the character's record plus the slot. Exit: A's
; low byte is the command, $FF for none; its top bit; carry clear only for Magic that cannot be used.
    %at($C3612C, $C36782)
MenuCommandInSlot:
    lda.w menu_send_first_from,y
    cmp.b #$02
    bne .L2
    phy
    jsr.w MenuHasMagic
    bcs .L1
    ply
    lda.b #$FF
    rts
.L1:
    ply
.L2:
    lda.w menu_send_first_from,y
    cmp.b #$03
    bne .L3
    lda.w morph_learnt_flag
    bit.b #$04
    bne .L3
    lda.b #$FF
    rts
.L3:
    lda.w menu_send_first_from,y
    cmp.b #$11
    bne .L4
    lda.w battle_request_flags
    bit.b #$04
    bne .L4
    lda.b #$FF
    rts
.L4:
    lda.w menu_send_first_from,y
    cmp.b #$13
    bne .L5
    lda.w dances_known
    bne .L5
    lda.b #$FF
    rts
.L5:
    lda.w menu_send_first_from,y
    sta.b menu_scratch_byte_1
    tdc
    tax
    lda.w relic_effects_commands
    and.b #$7C
    asl a
.L6:
    asl a
    bcc .L7
    pha
    lda.l relic_changed_commands,x
    cmp.b menu_scratch_byte_1
    beq .L8
    pla
.L7:
    inx
    cpx.w #$0005
    bne .L6
    lda.b menu_scratch_byte_1
    rts
.L8:
    pla
    lda.l relic_new_commands,x
    rts

; @routine C3:63A7 MenuStepCommandChoice
; WHAT IT DOES: Menu step $6A: the hand is in the list of commands Gogo may take. A gives the one
; under the hand to the chosen slot, B leaves things as they are; both close the list.
; HOW: The slot's number is at $64. To close, the layer slides away by 12 dots a frame for six
; frames (step $65), then step $0C goes on with the hand on the slot it came from.
; WAITS: for the part of a line outside the picture, before each multiplication for the hand.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C363A7, $C369F0)
MenuStepCommandChoice:
    jsr.w MenuCommandChoiceMove
    lda.b menu_buttons_new
    bit.b #$80
    beq .L1
    jsr.w MenuSoundChosen
    stz.w shop_worn
    tdc
    lda.b menu_hand_number
    tax
    lda.l menu_counted_list,x
    sta.b menu_scratch_byte_1
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    rep #$20
    tya
    clc
    adc.b menu_number_kept
    tay
    sep #$20
    lda.b menu_scratch_byte_1
    sta.w menu_send_first_from,y
    jsr.w MenuStatusCommands
    bra .L2
.L1:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L3
    jsr.w MenuSoundHandAlways
.L2:
    lda.b #$01
    trb.b menu_hands_shown
    lda.b #$06
    sta.b menu_wait_frames
    ldy.w #$FFF4
    sty.b menu_slide_speed
    lda.b #$0C
    sta.b menu_step_next
    lda.b #$65
    sta.b menu_step
    jsr.w MenuGogoHandLayout
    lda.b menu_member_row_kept
    sta.b menu_hand_row
    jsr.w MenuGogoHandPlace
.L3:
    rts

; @routine C3:6403 MenuCommandChoiceHand
; WHAT IT DOES: Sets up the hand for the list of commands Gogo may take.
; HOW: A layout in ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36403, $C36A4C)
MenuCommandChoiceHand:
    ldy.w #ver($6412,$6A5B)
    jmp.w MenuHandLayoutHere

; @routine C3:6409 MenuCommandChoiceMove
; WHAT IT DOES: Moves the hand in the list of commands by the buttons.
; HOW: The common mover, then the placing.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: nothing. Exit: nothing.
    %at($C36409, $C36A52)
MenuCommandChoiceMove:
    jsr.w MenuHandMove

; @routine C3:640C MenuCommandChoicePlace
; WHAT IT DOES: Finds the hand's place on the screen in the list of commands.
; HOW: A list of places in ROM.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: nothing. Exit: nothing.
    %at($C3640C, $C36A55)
MenuCommandChoicePlace:
    ldy.w #ver($6417,$6A60)
    jmp.w MenuHandPlaceAcrossFirst
