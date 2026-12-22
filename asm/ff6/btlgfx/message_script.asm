; The text of battle messages: what is said in scenes, and the names of attacks and items
; shown at the top. A message is a string of letters and codes at the pointer $0048,
; ending with 0; bytes below $20 are codes.

; @routine C1:5DD2 BattleGfxMessageRun
; WHAT IT DOES: Writes a whole message on the screen, letters and codes in turn, and stays
; until its end.
; HOW: Takes the pointer from $88D7 to $0048, puts the pen at 0, takes the dimmed letters
; off and works through the bytes until a 0. The picture is sent once more at the end.
; WAITS: for the vertical blank, for as long as the message takes.
; Entry: the high byte of A, always 0. Exit: what the last sending hands back.
    %at($C15DD2, $C15DB9)
BattleGfxMessageRun:
    stz.w text_waited
    stz.b message_pen
    ldx.w window_text_address
    stx.b battle_text_pointer
    lda.w window_text_map_place
    sta.b window_text_upper_row
    stz.b message_dimmed
.L1:
    lda.b [battle_text_pointer]
    beq .L3
    cmp.b #$20
    bcc .L2
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    jsr.w BattleGfxNextTextByte
    bra .L1
.L2:
    jsr.w BattleGfxMessageCode
    jsr.w BattleGfxNextTextByte
    bra .L1
.L3:
    jsr.w BattleGfxMessageShow
    rts

; @routine C1:5DFF BattleGfxMessageShow
; WHAT IT DOES: Shows the message as it stands: sends its picture to video memory.
; HOW: Keeps the message pointer, the word at $004A and the pen over the sending, which
; lets the display run on. The call that waits is given 0 frames.
; WAITS: for the vertical blank, until the picture is sent.
; Entry: nothing. Exit: the pen in the low byte.
    %at($C15DFF, $C15DE6)
BattleGfxMessageShow:
    ldx.b battle_text_pointer
    phx
    ldx.b window_text_upper_row
    phx
    lda.b message_pen
    pha
    tdc
    jsr.w BattleGfxWaitFrames
    jsr.w BattleGfxMessageSendPicture
    pla
    sta.b message_pen
    plx
    stx.b window_text_upper_row
    plx
    stx.b battle_text_pointer
    rts

; @routine C1:5E19 BattleGfxMessageOneFrame
; WHAT IT DOES: Lets one frame of the display pass in the middle of a message.
; HOW: Keeps the message pointer, the word at $004A and the pen over it.
; WAITS: for the vertical blank.
; Entry: the high byte of A, given on. Exit: the pen in the low byte.
    %at($C15E19, $C15E00)
BattleGfxMessageOneFrame:
    ldx.b battle_text_pointer
    phx
    ldx.b window_text_upper_row
    phx
    lda.b message_pen
    pha
    jsr.w BattleGfxFrameStep
    pla
    sta.b message_pen
    plx
    stx.b window_text_upper_row
    plx
    stx.b battle_text_pointer
    rts

; @routine C1:5E2F BattleGfxMessagePause
; WHAT IT DOES: Pauses the message for some frames, then shows it as it stands.
; HOW: Keeps the message pointer, the word at $004A and the pen over the pause.
; WAITS: for that many vertical blanks, and until the picture is sent.
; Entry: how many frames. Exit: the pen in the low byte.
    %at($C15E2F, $C15E16)
BattleGfxMessagePause:
    sta.b display_scratch_10
    ldx.b battle_text_pointer
    phx
    ldx.b window_text_upper_row
    phx
    lda.b message_pen
    pha
    lda.b display_scratch_10
    jsr.w BattleGfxWaitFrames
    jsr.w BattleGfxMessageSendPicture
    pla
    sta.b message_pen
    plx
    stx.b window_text_upper_row
    plx
    stx.b battle_text_pointer
    rts

; @routine C1:5E4C BattleGfxMessageCode
; WHAT IT DOES: Does what one of a message's codes asks for.
; HOW: The code, doubled, picks one of 32 routines.
; WAITS: as the code does.
; Entry: the code; the high byte of A, always 0, goes into the index.
; Exit: what the code's routine hands back.
    %at($C15E4C, $C15E33)
BattleGfxMessageCode:
    asl a
    tax
    jmp.w (BattleGfxMessageCodeTable,x)

; @routine C1:5E91 BattleGfxMessageWaitButton
; WHAT IT DOES: Message code 7: stays until the player presses A.
; HOW: Shows the message again and again and looks at the top bit of $0004. $E9F5 counts
; the rounds; not 0, it later saves the message its closing pause.
; WAITS: for the A button.
; Entry: nothing. Exit: the buttons at $0004 in the low byte.
    %at($C15E91, $C15E78)
BattleGfxMessageWaitButton:
    inc.w text_waited
    jsr.w BattleGfxMessageShow
    lda.b battle_pad_repeating
    bpl BattleGfxMessageWaitButton
    rts

; @routine C1:5E9C BattleGfxMessagePauseFor
; WHAT IT DOES: Message code 6: pauses for as many frames as the next byte says.
; HOW: Steps the pointer on to that byte and pauses.
; WAITS: for that many vertical blanks.
; Entry: the high byte of A, always 0. Exit: the pen in the low byte.
    %at($C15E9C, $C15E83)
BattleGfxMessagePauseFor:
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]
    jmp.w BattleGfxMessagePause

; @routine C1:5EA4 BattleGfxMessagePauseSecond
; WHAT IT DOES: Message code 5: pauses for a second.
; HOW: 60 frames.
; WAITS: for 60 vertical blanks.
; Entry: the high byte of A, always 0. Exit: the pen in the low byte.
    %at($C15EA4, $C15E8B)
BattleGfxMessagePauseSecond:
    lda.b #$3C
    jmp.w BattleGfxMessagePause

; @routine C1:5EA9 BattleGfxMessageCharacterName
; WHAT IT DOES: Message code 2: writes the name of the character whose number is the next
; byte.
; HOW: Looks through the 16 records at $1600, 37 bytes each, for the number and writes up
; to six letters from the record's third byte on. Writes nothing if nobody has it.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: the last value looked at.
    %at($C15EA9, $C15E90)
BattleGfxMessageCharacterName:
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]
    sta.b display_scratch_10
    tdc
    tax
.L1:
    lda.l bank0(character_number),x
    cmp.b display_scratch_10
    beq .L2
    rep #$20
    txa
    clc
    adc.w #$0025
    tax
    tdc
    sep #$20
    cpx.w #$0250
    beq .L4
    bra .L1
.L2:
    lda.b #$06
    sta.w name_letters_left
.L3:
    lda.l bank0(character_name),x
    cmp.b #$FF
    beq .L4
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    dec.w name_letters_left
    bne .L3
.L4:
    rts

; @routine C1:5EE3 BattleGfxMessageName
; WHAT IT DOES: Message code $12: writes a name that the battle has set aside, of the kind
; the next byte says.
; HOW: 0 is a party member, 1 an item, 2 an attack, 3 a command.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the high byte of A, always 0, goes into the index.
; Exit: what writing the name hands back.
    %at($C15EE3, $C15ECA)
BattleGfxMessageName:
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]
    asl a
    tax
    jmp.w (BattleGfxMessageNameTable,x)

; @routine C1:5EFD BattleGfxMessageAttackSetAside
; WHAT IT DOES: Writes the name of the attack whose number is at $2F35.
; HOW: Loads it and goes on into the routine for attack names.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the high byte of A, always 0. Exit: what writing the name hands back.
    %at($C15EFD, $C15EE4)
BattleGfxMessageAttackSetAside:
    lda.w message_values
    jmp.w BattleGfxMessageAttackName

; @routine C1:5F03 BattleGfxMessageItemSetAside
; WHAT IT DOES: Writes the name of the item whose number is at $2F35.
; HOW: Loads it and goes on into the routine for item names.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: what writing the name hands back.
    %at($C15F03, $C15EEA)
BattleGfxMessageItemSetAside:
    lda.w message_values
    jmp.w BattleGfxMessageItemName

; @routine C1:5F09 BattleGfxMessageCommand
; WHAT IT DOES: Message code $0C: writes the name of the battle command whose number is
; the next byte.
; HOW: Steps the pointer on to it and goes on into the routine for command names.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the high byte of A, always 0. Exit: what writing the name hands back.
    %at($C15F09, $C15EF0)
BattleGfxMessageCommand:
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]
    bra BattleGfxMessageCommandName

; @routine C1:5F10 BattleGfxMessageCommandSetAside
; WHAT IT DOES: Writes the name of the battle command whose number is at $2F35.
; HOW: Loads it and goes on into the routine for command names.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the high byte of A, always 0. Exit: what writing the name hands back.
    %at($C15F10, $C15EF7)
BattleGfxMessageCommandSetAside:
    lda.w message_values

; @routine C1:5F13 BattleGfxMessageCommandName
; WHAT IT DOES: Writes the name of a battle command.
; HOW: Names of seven letters (six in the Japanese version) at D8:CEA0. $FF is no command.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the command. Exit: the last value looked at.
    %at($C15F13, $C15EFA)
BattleGfxMessageCommandName:
    cmp.b #$FF
    bne .L1
    rts
.L1:
    xba
if !JP == 0
    lda.b #$07
else
    lda.b #$06
endif
    sta.w name_letters_left
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L2:
    lda.l command_names,x
    cmp.b #$FF
    beq .L3
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    dec.w name_letters_left
    bne .L2
.L3:
    rts

; @routine C1:5F3D BattleGfxMessageMemberName
; WHAT IT DOES: Writes the name of the party member whose place, 0 to 3, is at $2F38.
; HOW: Four pointers at C1:5EF5 to the members' records; the name is one byte on.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the high byte of A, always 0, goes into the index. Exit: the last value looked at.
    %at($C15F3D, $C15F24)
BattleGfxMessageMemberName:
    lda.w message_values+3
    asl a
    tax
    rep #$20
    lda.l member_record_places,x
    tax
    tdc
    sep #$20
    lda.b #$06
    sta.w name_letters_left
.L1:
    lda.w zero_word+1,x
    cmp.b #$FF
    beq .L2
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    dec.w name_letters_left
    bne .L1
.L2:
    rts

; @routine C1:5F62 BattleGfxMessageNumberFourth
; WHAT IT DOES: Message code $14: writes the 24-bit number at $2F3E.
; HOW: Loads it and goes on into the routine for numbers.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: what the last digit hands back.
    %at($C15F62, $C15F49)
BattleGfxMessageNumberFourth:
    ldx.w message_values+9
    lda.w message_values+11
    bra BattleGfxMessageNumber

; @routine C1:5F6A BattleGfxMessageNumberThird
; WHAT IT DOES: Message code $13: writes the 24-bit number at $2F3B.
; HOW: Loads it and goes on into the routine for numbers.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: what the last digit hands back.
    %at($C15F6A, $C15F51)
BattleGfxMessageNumberThird:
    ldx.w message_values+6
    lda.w message_values+8
    bra BattleGfxMessageNumber

; @routine C1:5F72 BattleGfxMessageNumberFirst
; WHAT IT DOES: Message code $10: writes the 24-bit number at $2F35.
; HOW: Loads it and goes on into the routine for numbers.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: what the last digit hands back.
    %at($C15F72, $C15F59)
BattleGfxMessageNumberFirst:
    ldx.w message_values
    lda.w message_values+2
    bra BattleGfxMessageNumber

; @routine C1:5F7A BattleGfxMessageNumberSecond
; WHAT IT DOES: Message code $11: writes the 24-bit number at $2F38.
; HOW: Loads it and goes on into the routine for numbers.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: what the last digit hands back.
    %at($C15F7A, $C15F61)
BattleGfxMessageNumberSecond:
    ldx.w message_values+3
    lda.w message_values+5

; @routine C1:5F80 BattleGfxMessageNumber
; WHAT IT DOES: Writes a number of up to eight digits without the noughts in front.
; HOW: Has it turned into eight digits at $0069, each already a letter, then passes over
; the noughts; the last digit is always written.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the number, its top byte and its low word. Exit: what the last digit hands back.
    %at($C15F80, $C15F67)
BattleGfxMessageNumber:
    stx.b display_scratch_1
    sta.b display_scratch_2
if !JP == 0
    lda.b #$B4
else
    lda.b #$53
endif
    sta.b number_zero_tile
    jsr.w BattleGfxLongNumberDigits
    tdc
    tax
.L1:
    lda.b number_digit_tiles,x
if !JP == 0
    cmp.b #$B4
else
    cmp.b #$53
endif
    bne .L2
    inx
    cpx.w #$0007
    bne .L1
.L2:
    lda.b number_digit_tiles,x
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    cpx.w #$0008
    bne .L2
    rts

; @routine C1:5FA5 BattleGfxMessageBlanks
; WHAT IT DOES: Writes some blanks.
; HOW: Letter $FF, once for each.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: how many, 0 meaning 256. Exit: 0 in the low byte.
    %at($C15FA5, $C15F8C)
BattleGfxMessageBlanks:
    pha
    lda.b #$FF
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    pla
    dec a
    bne BattleGfxMessageBlanks
    rts

; @routine C1:5FB0 BattleGfxMessageAttack
; WHAT IT DOES: Message code $0F: writes the name of the attack whose number is the next
; byte.
; HOW: Steps the pointer on to it and goes on into the routine for attack names.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the high byte of A, always 0. Exit: what writing the name hands back.
    %at($C15FB0, $C15F97)
BattleGfxMessageAttack:
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]

; @routine C1:5FB5 BattleGfxMessageAttackName
; WHAT IT DOES: Writes the name of an attack: a spell, an esper, or (in the US version)
; any other.
; HOW: Three tables. Below $36 are the spells, whose first letter, the little picture of
; their kind, is left out; from $36 on the espers, eight letters each; from $51 on names
; of ten letters. The Japanese version has no third table here. $FF is no attack.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the attack. Exit: the last value looked at.
    %at($C15FB5, $C15F9C)
BattleGfxMessageAttackName:
    cmp.b #$FF
    bne .L1
    rts
.L1:
    cmp.b #$36
    bcc .L7
if !JP == 0
    cmp.b #$51
    bcc .L4
    sec
    sbc.b #$51
    xba
    lda.b #$0A
    sta.b display_scratch_1
    sta.w name_letters_left
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L2:
    lda.l attack_names,x
    cmp.b #$FF
    beq .L3
    jsr.w BattleGfxMessagePutLetter
    inx
    dec.w name_letters_left
    bne .L2
.L3:
    rts
endif
.L4:
    sec
    sbc.b #$36
    xba
    lda.b #$08
    sta.b display_scratch_1
    sta.w name_letters_left
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
.L5:
    lda.l esper_names,x
    cmp.b #$FF
    beq .L6
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    dec.w name_letters_left
    bne .L5
.L6:
    rts
.L7:
    xba
if !JP == 0
    lda.b #$07
else
    lda.b #$05
endif
    sta.b display_scratch_1
    sta.w name_letters_left
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
    dec.w name_letters_left
.L8:
    lda.l spell_names+1,x
    cmp.b #$FF
    beq .L9
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    dec.w name_letters_left
    bne .L8
.L9:
    rts

; @routine C1:6040 BattleGfxMessageItem
; WHAT IT DOES: Message code $0E: writes the name of the item whose number is the next
; byte.
; HOW: Steps the pointer on to it and goes on into the routine for item names.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: nothing. Exit: what writing the name hands back.
    %at($C16040, $C15FF9)
BattleGfxMessageItem:
    jsr.w BattleGfxNextTextByte
    lda.b [battle_text_pointer]

; @routine C1:6045 BattleGfxMessageItemName
; WHAT IT DOES: Writes the name of an item.
; HOW: Names of 13 letters (nine in the Japanese version) at D2:B300, whose first, the
; little picture of the item's kind, is left out. For $FF, no item, it writes blanks.
; WAITS: for the vertical blank, where letters are shown one by one.
; Entry: the item. Exit: the last value looked at.
    %at($C16045, $C15FFE)
BattleGfxMessageItemName:
    cmp.b #$FF
    bne .L1
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    jmp.w BattleGfxMessageBlanks
.L1:
    xba
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    sta.b display_scratch_1
    sta.w name_letters_left
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    tax
    tdc
    sep #$20
    dec.w name_letters_left
.L2:
    lda.l item_names+1,x
    cmp.b #$FF
    beq .L3
if !JP == 0
    jsr.w BattleGfxMessagePutLetter
else
    jsr.w BattleGfxMessageFindLetter
endif
    inx
    dec.w name_letters_left
    bne .L2
.L3:
    rts

; @routine C1:6078 BattleGfxMessageDim
; WHAT IT DOES: Message code 4: changes between bright and dimmed letters.
; HOW: Turns the lowest bit of $004B round.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C16078, $C16031)
BattleGfxMessageDim:
    lda.b message_dimmed
    eor.b #$01
    sta.b message_dimmed
    rts

; @routine C1:6089 BattleGfxMessageNewLine
; WHAT IT DOES: Message code 1: begins a new line.
; HOW: The pen goes back to 0. A message of one line ($E9C3 without its top bit) rolls the
; old line out upward over 16 frames. In a scene's text four lines take turns in video
; memory: the letters are cleared and $E9BF gets the next line's place, from four
; addresses at C1:607F. The first two times the line is free anyway; from the third on
; menu step $3E slides the whole text up, four frames long.
; WAITS: for the vertical blank, 16 times, or until the slide is done.
; Entry: nothing. Exit: the last value looked at.
    %at($C16089, $C16042)
BattleGfxMessageNewLine:
    stz.b message_pen
    lda.w message_kind
    bpl .L5
    jsr.w BattleGfxMessageClearPicture
    lda.w message_line_next
    cmp.b #$04
    bne .L1
    stz.w message_line_next
.L1:
    lda.w message_line_next
    and.b #$03
    asl a
    tax
    rep #$20
    lda.l message_line_places,x
    sta.w text_page_vram
    tdc
    sep #$20
    inc.w message_line_next
    jsr.w BattleGfxMessageShow
    lda.w message_lines_full
    cmp.b #$02
    bne .L3
    lda.b #$04
    sta.w list_scroll_frames
    lda.b #$3E
    sta.w menu_steps
.L2:
    lda.w menu_steps
    beq .L4
    jsr.w BattleGfxMessageOneFrame
    bra .L2
.L3:
    inc.w message_lines_full
.L4:
    rts
.L5:
    lda.b #$10
.L6:
    pha
    tdc
    tax
    rep #$20
    lda.w #$0020
    sta.b display_scratch_11
.L7:
    lda.w #$000F
    sta.b display_scratch_10
.L8:
    lda.w message_picture+2,x
    sta.w message_picture,x
    inx
    inx
    dec.b display_scratch_10
    bne .L8
    stz.w message_picture,x
    inx
    inx
    dec.b display_scratch_11
    bne .L7
    tdc
    sep #$20
    jsr.w BattleGfxMessageShow
    pla
    dec a
    bne .L6
    rts

; The jump table of BattleGfxMessageCode.
    %at($C15E51, $C15E38)
BattleGfxMessageCodeTable:
if !JP
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageNewLine)
    dw lo16(BattleGfxMessageCharacterName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageDim)
    dw lo16(BattleGfxMessagePauseSecond)
    dw lo16(BattleGfxMessagePauseFor)
    dw lo16(BattleGfxMessageWaitButton)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageCommand)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageItem)
    dw lo16(BattleGfxMessageAttack)
    dw lo16(BattleGfxMessageNumberFirst)
    dw lo16(BattleGfxMessageNumberSecond)
    dw lo16(BattleGfxMessageName)
    dw lo16(BattleGfxMessageNumberThird)
    dw lo16(BattleGfxMessageNumberFourth)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageKanjiPageOne)
    dw lo16(BattleGfxMessageKanjiPageTwo)
    dw lo16(BattleGfxMessageKanjiPageThree)
    dw lo16(BattleGfxMessageKanjiPageFour)
else
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageNewLine)
    dw lo16(BattleGfxMessageCharacterName)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageDim)
    dw lo16(BattleGfxMessagePauseSecond)
    dw lo16(BattleGfxMessagePauseFor)
    dw lo16(BattleGfxMessageWaitButton)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageCommand)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessageItem)
    dw lo16(BattleGfxMessageAttack)
    dw lo16(BattleGfxMessageNumberFirst)
    dw lo16(BattleGfxMessageNumberSecond)
    dw lo16(BattleGfxMessageName)
    dw lo16(BattleGfxMessageNumberThird)
    dw lo16(BattleGfxMessageNumberFourth)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxTextCodeNothing)
    dw lo16(BattleGfxMessagePutLetter)
    dw lo16(BattleGfxMessagePutLetter)
    dw lo16(BattleGfxMessagePutLetter)
    dw lo16(BattleGfxMessagePutLetter)
endif

; The jump table of BattleGfxMessageName.
    %at($C15EED, $C15ED4)
BattleGfxMessageNameTable:
    dw lo16(BattleGfxMessageMemberName)
    dw lo16(BattleGfxMessageItemSetAside)
    dw lo16(BattleGfxMessageAttackSetAside)
    dw lo16(BattleGfxMessageCommandSetAside)
