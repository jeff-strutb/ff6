; Drawing the main menu and the question about a saved game: windows, words, the members, play
; time, steps and money.

; @routine C3:30F5 MenuMainDraw
; WHAT IT DOES: Draws the whole main menu.
; HOW: Text colour, four maps cleared, the windows, then the members and figures all such
; screens share, the play time and the list of choices, and sends the maps.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C330F5, $C33190)
MenuMainDraw:
    jsr.w MenuLetterColourSet
    jsr.w MenuClearLayer2
    jsr.w MenuClearLayer2Second
    jsr.w MenuClearLayer1Second
    jsr.w MenuClearLayer3Second
    ldy.w #ver($31CF,$326A)
    jsr.w MenuWindowHere
    ldy.w #ver($31D3,$326E)
    jsr.w MenuWindowHere
    ldy.w #ver($31C7,$3262)
    jsr.w MenuWindowHere
    ldy.w #ver($31BB,$3256)
    jsr.w MenuWindowHere
    jsr.w MenuMembersAndFigures
    jsr.w MenuClockDraw
    jsr.w MenuMainWords
    jmp.w MenuMapsSend

; @routine C3:3128 MenuSaveAskDraw
; WHAT IT DOES: Draws a saved game that is about to be saved over, with the question if its data
; may be erased.
; HOW: The members, time, steps and money are those of the saved game, which has been read in.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33128, $C331C3)
MenuSaveAskDraw:
    jsr.w MenuLetterColourSet
    jsr.w MenuSendPortraits
    jsr.w MenuPartyPortraitColours
    jsr.w MenuSavedGameWindowStyle
    ldy.w #ver($31C7,$3262)
    jsr.w MenuWindowHere
    ldy.w #ver($31CB,$3266)
    jsr.w MenuWindowHere
    jsr.w MenuMembersAndFigures
    jsr.w MenuTimeDraw
    jsr.w MenuSaveAskWords
    jmp.w MenuMapsSend

; @routine C3:314C MenuLoadAskDraw
; WHAT IT DOES: Draws a saved game that is about to be loaded, with the question if it is the
; right one.
; HOW: As MenuSaveAskDraw, with the other question.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3314C, $C331E7)
MenuLoadAskDraw:
    jsr.w MenuLetterColourSet
    jsr.w MenuSendPortraits
    jsr.w MenuPartyPortraitColours
    jsr.w MenuSavedGameWindowStyle
    ldy.w #ver($31C7,$3262)
    jsr.w MenuWindowHere
    ldy.w #ver($31CB,$3266)
    jsr.w MenuWindowHere
    jsr.w MenuMembersAndFigures
    jsr.w MenuTimeDraw
    jsr.w MenuLoadAskWords
    jmp.w MenuMapsSend

; @routine C3:3170 MenuMembersAndFigures
; WHAT IT DOES: Draws what the main menu and the question about a saved game share: the windows
; for time, steps and money, the four members, and the figures.
; HOW: Has the window's pictures sent by D4:CA1D, and sends layer 2 before the members are drawn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33170, $C3320B)
MenuMembersAndFigures:
    tdc
    jsl MenuWindowShading
    ldy.w #ver($31BF,$325A)
    jsr.w MenuWindowHere
    ldy.w #ver($31C3,$325E)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuMembersDrawClean
    jmp.w MenuFiguresDraw

; @routine C3:318A MenuMembersDrawClean
; WHAT IT DOES: Clears the maps for texts and draws the four members.
; HOW: The first map of layer 1 and two of layer 3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3318A, $C33225)
MenuMembersDrawClean:
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Third

; @routine C3:3193 MenuMembersDraw
; WHAT IT DOES: Draws the panels of the four party members.
; HOW: One after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33193, $C3322E)
MenuMembersDraw:
    jsr.w MenuPanelFirst
    jsr.w MenuPanelSecond
    jsr.w MenuPanelThird
    jmp.w MenuPanelFourth

; @routine C3:319F MenuMapsSend
; WHAT IT DOES: Sends the maps of layers 1 and 3 to video memory at once.
; HOW: Three transfers; the screen must be out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3319F, $C3323A)
MenuMapsSend:
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer3
    jmp.w MenuSendLayer3Third

; @routine C3:31A8 MenuSavedGameWindowStyle
; WHAT IT DOES: Takes up the window style and colours of the saved game that is asked about.
; HOW: A routine for each of the three, by the number at $66.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C331A8, $C33243)
MenuSavedGameWindowStyle:
    lda.b menu_saved_place
    cmp.b #$01
    beq .L1
    cmp.b #$02
    beq .L2
    jmp.w MenuWindowDesignSaveThree
.L1:
    jmp.w MenuWindowDesignSaveOne
.L2:
    jmp.w MenuWindowDesignSaveTwo

; @routine C3:31D7 MenuSaveAskWords
; WHAT IT DOES: Writes "Erasing data. Okay?" with Yes and No.
; HOW: Five texts in white.
; WAITS: no.
; Entry: nothing. Exit: carry as the writing leaves it.
    %at($C331D7, $C33272)
MenuSaveAskWords:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($3765,$382D)
    ldy.w #$000A
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    rts

; @routine C3:31E5 MenuLoadAskWords
; WHAT IT DOES: Writes "This data?" with Yes and No.
; HOW: Four texts in white.
; WAITS: no.
; Entry: nothing. Exit: carry as the writing leaves it.
    %at($C331E5, $C33280)
MenuLoadAskWords:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($375D,$3825)
    ldy.w #$0008
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    rts

; @routine C3:31F3 MenuMainWords
; WHAT IT DOES: Writes the seven choices of the main menu.
; HOW: Six in white; Save in white too where saving is allowed (bit 7 of $0201), in grey where
; it is not.
; WAITS: no.
; Entry: nothing. Exit: carry as the writing leaves it.
    %at($C331F3, $C3328E)
MenuMainWords:
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($3729,$37F1)
    ldy.w #$0008
    jsr.w MenuTextList
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #ver($3759,$3821)
    ldy.w #$0004
if !JP == 0
    jsr.w MenuTextList
else
    jsr.w MenuTextListTall
endif
    lda.w menu_operand
    bpl .L1
    lda.b #$20
    bra .L2
.L1:
    lda.b #$24
.L2:
    sta.b menu_text_attribute
    ldy.w #ver($37FD,$38BF)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:3221 MenuFiguresDraw
; WHAT IT DOES: Writes the words for play time, steps and money, and the number of steps and the
; money.
; HOW: The colon of the time in white, the words in their own colour; the money is first kept
; from going over the limit. The time itself is written by others.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33221, $C332BC)
MenuFiguresDraw:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($380B,$38CC)
    jsr.w MenuTextHere
    lda.b #$2C
    sta.b menu_text_attribute
    ldx.w #ver($3723,$37EB)
    ldy.w #$0006
    jsr.w MenuTextList
    ldy.w #ver($3817,$38D6)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    jsr.w MenuMoneyLimit
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w party_steps
    sty.b menu_scratch_word_1
    lda.w party_steps+2
    sta.b menu_scratch_word_2
    jsr.w MenuNumberLong
    ldx.w #$7DF7
    jsr.w MenuDigitsLastSevenOfEight
    ldy.w party_money
    sty.b menu_scratch_word_1
    lda.w party_money+2
    sta.b menu_scratch_word_2
    jsr.w MenuNumberLong
    ldx.w #$7EB7
    jsr.w MenuDigitsLastSevenOfEight
    rts

; @routine C3:326C MenuClockDraw
; WHAT IT DOES: Writes the clock of the main menu: the play time, or what is left of an event's
; timer while one is shown.
; HOW: Bit 4 of $1188 shows the timer. Its frames are divided by 60 twice, which gives minutes
; and, as what is left over, seconds. Either pair of numbers goes to $1863 and $1864, the play
; time with its seconds in $1865.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3326C, $C33307)
MenuClockDraw:
    lda.w timer_1_flags
    bit.b #$10
    beq .L1
    ldy.w timer_1_frames
    jsr.w MenuDivideBySixty
    jsr.w MenuDivideBySixty
    lda.b menu_scratch_address_1
    sta.w saved_play_time
    lda.w RDMPYL
    sta.w saved_play_time+1
    bra MenuTimeDraw
.L1:
    ldy.w play_time_hours
    sty.w saved_play_time
    lda.w play_time_seconds
    sta.w saved_play_seconds

; @routine C3:3295 MenuTimeDraw
; WHAT IT DOES: Writes the play time at $1863: hours and minutes.
; HOW: Two digits each in white; the hours lose their leading zero, the minutes keep it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33295, $C33330)
MenuTimeDraw:
    lda.b #$20
    sta.b menu_text_attribute
    lda.w saved_play_time
    jsr.w MenuNumberByte
    ldx.w #$7CFB
    jsr.w MenuDigitsLastTwoOfThree
    lda.w saved_play_time+1
    jsr.w MenuNumberByteZeros
    ldx.w #$7D01
    jsr.w MenuDigitsLastTwoOfThree
    rts

; @routine C3:32B2 MenuDivideBySixty
; WHAT IT DOES: Divides by 60.
; HOW: The hardware's division; the original lets the time it takes go by. What is left over
; stays in the hardware's register at $4216.
; WAITS: no.
; Entry: Y is the number. Exit: Y is the quotient, also at $E7.
    %at($C332B2, $C3334D)
MenuDivideBySixty:
    sty.w WRDIVL
    lda.b #$3C
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    sty.b menu_scratch_address_1
    rts

; @routine C3:32CE MenuMoneyLimit
; WHAT IT DOES: Keeps the party's money from going over 9999999.
; HOW: Compares all three bytes at $1860.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C332CE, $C33369)
MenuMoneyLimit:
    lda.b #$7F
    cmp.w party_money
    lda.b #$96
    sbc.w party_money+1
    lda.b #$98
    sbc.w party_money+2
    bcs .L1
    ldy.w #$967F
    sty.w party_money
    lda.b #$98
    sta.w party_money+2
.L1:
    rts

; @routine C3:3548 MenuClockFrame
; WHAT IT DOES: Keeps the main menu's clock going: asks for its map to be sent and writes it.
; HOW: Layer 3's first map is sent at the next vertical blank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33548, $C33610)
MenuClockFrame:
    jsr.w MenuAskLayer3
    jmp.w MenuClockDraw
