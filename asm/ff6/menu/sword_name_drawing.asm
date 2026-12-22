; The Japanese version's screen for naming a sword technique: what it shows, and its hand.

if !JP
; @routine_jp C3:BF8A MenuSwordTextTiles
; WHAT IT DOES: Lays out the tiles for the text about the technique.
; HOW: Two rows of 21 tiles, upper halves of the letters above lower ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3BF8A, $C3BF8A)
MenuSwordTextTiles:
    ldx.w #$8049
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #$01B0
    sty.b menu_scratch_address_1
    ldy.w #$0186
    ldx.w #$3680
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$01F0
    sty.b menu_scratch_address_1
    ldy.w #$01C6
    ldx.w #$3681
    stx.b menu_scratch_byte_1
    jmp.w MenuTileRow
endif

if !JP
; @routine_jp C3:BFB3 MenuSwordTextDraw
; WHAT IT DOES: Draws the text about the technique and sends it to video memory.
; HOW: The texts are in bank $CF, their pointers at CF:FFAE. The text is read to $7E:9EC9, joined
; letter by letter into the strip, and the strip sent to $7400 at once. The order for it is then
; taken back.
; WAITS: no.
; Entry: $0201 is the technique. Exit: nothing.
    %at($C3BFB3, $C3BFB3)
MenuSwordTextDraw:
    ldy.w #$0280
    sty.b menu_scratch_word_2
    jsr.w MenuLetterStripClear
    ldx.w #$FFAE
    stx.b menu_scratch_address_1
    ldx.w #$FD00
    stx.b menu_scratch_address_2
    lda.b #$CF
    sta.b menu_scratch_bank_1
    lda.b #$CF
    sta.b menu_scratch_bank_2
    ldx.w #$9EC9
    stx.w WMADDL
    tdc
    lda.w menu_operand
    jsr.w MenuExplainNumber
    stz.b menu_letter_pen
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldx.b zero_word
.J1:
    lda.l menu_letter_text,x
    beq .J2
    jsr.w MenuLetterFind
    phx
    jsr.w MenuLetterJoin
    plx
    inx
    bra .J1
.J2:
    ldy.w #$7400
    sty.b menu_send_second_to
    ldy.w #$A271
    sty.b menu_send_second_from
    ldy.w #$0700
    sty.b menu_send_second_size
    jsr.w MenuSendVideoSecond
    stz.b menu_send_second_to
    stz.b menu_send_second_to+1
    rts
endif

if !JP
; @routine_jp C3:C00A MenuSwordNameTiles
; WHAT IT DOES: Lays out the tiles for the technique's name.
; HOW: Two rows of nine tiles, upper halves of the letters above lower ones.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C00A, $C3C00A)
MenuSwordNameTiles:
    ldx.w #$8049
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #$00B0
    sty.b menu_scratch_address_1
    ldy.w #$009E
    ldx.w #$3600
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$00F0
    sty.b menu_scratch_address_1
    ldy.w #$00DE
    ldx.w #$3601
    stx.b menu_scratch_byte_1
    jmp.w MenuTileRow
endif

if !JP
; @routine_jp C3:C033 MenuSwordNameDraw
; WHAT IT DOES: Draws the technique's name and asks the vertical blank to send it.
; HOW: Its six letters are joined into a clean strip, which goes to $7000. The letters are those of
; the font's third extra set.
; WAITS: no.
; Entry: $0201 is the technique. Exit: carry as the last letter leaves it.
    %at($C3C033, $C3C033)
MenuSwordNameDraw:
    ldy.w #$0120
    sty.b menu_scratch_word_2
    jsr.w MenuLetterStripClear
    stz.b menu_letter_pen
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    lda.b #$06
    sta.b menu_scratch_word_1
    jsr.w MenuSwordNameOffset
.J1:
    lda.w sword_technique_names,x
    ldy.w #$3F40
    sty.b menu_scratch_address_2
    phx
    jsr.w MenuLetterJoin
    plx
    inx
    dec.b menu_scratch_word_1
    bne .J1
    ldy.w #$7000
    sty.b menu_send_second_to
    ldy.w #$A271
    sty.b menu_send_second_from
    ldy.w #$0120
    sty.b menu_send_second_size
    lda.b #$01
    trb.b menu_mode_flags
    rts
endif

if !JP
; @routine_jp C3:C06E MenuSwordNameOffset
; WHAT IT DOES: Works out where the technique's name begins among the names.
; HOW: Six bytes each: four times the number and twice the number.
; WAITS: no.
; Entry: $0201 is the technique. Exit: A and X are the offset.
    %at($C3C06E, $C3C06E)
MenuSwordNameOffset:
    tdc
    lda.w menu_operand
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.w menu_operand
    asl a
    clc
    adc.b menu_scratch_byte_1
    tax
    rts
endif

if !JP
; @routine_jp C3:C07F MenuSwordNameHandData
; WHAT IT DOES: Gives the hand the layout of the name's six places.
; HOW: Points at the five bytes in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C07F, $C3C07F)
MenuSwordNameHandData:
    ldy.w #$C08E
    jmp.w MenuHandLayoutHere
endif

if !JP
; @routine_jp C3:C085 MenuSwordNameHandMove
; WHAT IT DOES: Moves the hand along the name by the buttons and puts it in its place.
; HOW: The move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C085, $C3C085)
MenuSwordNameHandMove:
    jsr.w MenuHandMove
endif

if !JP
; @routine_jp C3:C088 MenuSwordNameHandPlace
; WHAT IT DOES: Puts the hand on its place in the name.
; HOW: Points at the six places in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C088, $C3C088)
MenuSwordNameHandPlace:
    ldy.w #$C093
    jmp.w MenuHandPlaceAcrossFirst
endif

if !JP
; @routine_jp C3:C09F MenuSwordLetterHandData
; WHAT IT DOES: Gives the hand the layout of the letters: seven across, eight down.
; HOW: Points at the five bytes in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C09F, $C3C09F)
MenuSwordLetterHandData:
    ldy.w #$C0AE
    jmp.w MenuHandLayoutHere
endif

if !JP
; @routine_jp C3:C0A5 MenuSwordLetterHandMove
; WHAT IT DOES: Moves the hand among the letters by the buttons and puts it in its place.
; HOW: The move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C0A5, $C3C0A5)
MenuSwordLetterHandMove:
    jsr.w MenuHandMove
endif

if !JP
; @routine_jp C3:C0A8 MenuSwordLetterHandPlace
; WHAT IT DOES: Puts the hand beside its letter.
; HOW: Points at the 56 places in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C0A8, $C3C0A8)
MenuSwordLetterHandPlace:
    ldy.w #$C0B3
    jmp.w MenuHandPlaceAcrossFirst
endif

if !JP
; @routine_jp C3:C123 MenuSwordNameScreenDraw
; WHAT IT DOES: Draws the whole naming screen.
; HOW: Three windows; the heading and the technique's number on the first layer; on the third the
; letters, both halves, 16 rows of seven from a table of places and first tiles, then the text and
; the name.
; WAITS: no.
; Entry: $0201 is the technique. Exit: nothing.
    %at($C3C123, $C3C123)
MenuSwordNameScreenDraw:
    ldy.w #$C238
    jsr.w MenuWindowHere
    ldy.w #$C23C
    jsr.w MenuWindowHere
    ldy.w #$C240
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuSwordGaugeDraw
    jsr.w MenuSwordNumberDraw
    jsr.w MenuSendLayer1
    jsr.w MenuClearLayer3
    jsr.w MenuClearLayer3Second
    lda.b #$20
    sta.b menu_text_attribute
    ldx.w #$7849
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldx.b zero_word
.J1:
    rep #$20
    lda.l technique_letter_rows,x
    tay
    inx
    inx
    lda.l technique_letter_rows,x
    inx
    inx
    phx
    tax
    jsr.w MenuSwordLetterRow
    plx
    cpx.w #$0040
    bne .J1
    sep #$20
    jsr.w MenuSwordLettersSend
    jsr.w MenuSwordTextTiles
    jsr.w MenuSwordTextDraw
    jsr.w MenuSwordNameTiles
    jsr.w MenuSwordNameDraw
    jmp.w MenuSendLayer3
endif

if !JP
; @routine_jp C3:C1CA MenuSwordNumberDraw
; WHAT IT DOES: Writes the heading and the technique's number, 1 to 8.
; HOW: The number is a text of one digit built at $F7: its place, the digit, and a 0.
; WAITS: no.
; Entry: $0201 is the technique. Exit: nothing.
    %at($C3C1CA, $C3C1CA)
MenuSwordNumberDraw:
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #$C251
    jsr.w MenuFrameTilesOrText
    tdc
    lda.w menu_operand
    inc a
    clc
    adc.b #$53
    sta.b menu_digits+2
    stz.b menu_digits+3
    ldx.w #$38DD
    stx.b menu_digits
    ldy.w #$00F7
    sty.b menu_scratch_address_1
    lda.b #$00
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    rts
endif

if !JP
; @routine_jp C3:C1F2 MenuSwordGaugeDraw
; WHAT IT DOES: Draws the gauge of the sword techniques, filled as far as the one that is named.
; HOW: The empty gauge is a text in this bank. As many filled pieces as the technique's number, 0 for
; the first, are written over it from a second text built at $7E:9E89.
; WAITS: no.
; Entry: $0201 is the technique. Exit: nothing.
    %at($C3C1F2, $C3C1F2)
MenuSwordGaugeDraw:
    lda.b #$30
    sta.b menu_text_attribute
    ldy.w #$C244
    jsr.w MenuTextHere
    tdc
    lda.w menu_operand
    beq .J2
    tay
    rep #$20
    lda.w #$3911
    sta.l menu_built_text
    sep #$20
    ldx.w #$9E8B
    stx.w WMADDL
    ldx.b zero_word
.J1:
    lda.l technique_gauge_pieces,x
    sta.w WMDATA
    inx
    dey
    bne .J1
    stz.w WMDATA
    ldy.w #$9E89
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    jsr.w MenuText
.J2:
    rts
endif

if !JP
; @routine_jp C3:C25A MenuSwordLetterRow
; WHAT IT DOES: Lays out the tiles for one row of seven letters.
; HOW: Each letter has four tiles of its own and is four tiles of the map from the next.
; WAITS: no.
; Entry: X is the first tile, Y the place in the map at $EB. Exit: nothing.
    %at($C3C25A, $C3C25A)
MenuSwordLetterRow:
    sep #$20
    lda.b #$07
    sta.b menu_scratch_byte_3
.J1:
    rep #$20
    phy
    phx
    jsr.w MenuSwordLetterTiles
    plx
    txa
    clc
    adc.w #$0004
    tax
    ply
    tya
    clc
    adc.w #$0008
    tay
    sep #$20
    dec.b menu_scratch_byte_3
    bne .J1
    rts
endif

if !JP
; @routine_jp C3:C27C MenuSwordLetterTiles
; WHAT IT DOES: Lays out the four tiles of one letter.
; HOW: The tiles run down the left side and then the right, so the upper row is the first and the
; third, the lower the second and the fourth.
; WAITS: no.
; Entry: X is the first tile, Y the place in the map at $EB. Exit: nothing.
    %at($C3C27C, $C3C27C)
MenuSwordLetterTiles:
    stx.b menu_scratch_byte_1
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_byte_1
    inc.b menu_scratch_byte_1
    iny
    iny
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    dec.b menu_scratch_byte_1
    dey
    dey
    tya
    clc
    adc.w #$0040
    tay
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    iny
    iny
    inc.b menu_scratch_byte_1
    inc.b menu_scratch_byte_1
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    rts
endif

if !JP
; @routine_jp C3:C2A5 MenuSwordLettersSend
; WHAT IT DOES: Draws all 112 letters that can be chosen into video memory.
; HOW: One after the other in a clean strip, each sent at once, $20 words further on from $6000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C2A5, $C3C2A5)
MenuSwordLettersSend:
    stz.b menu_scratch_byte_5
    ldy.w #$6000
    sty.b menu_scratch_word_1
.J1:
    jsr.w MenuSwordLetterDraw
    ldy.b menu_scratch_word_1
    jsr.w MenuSmallTextSendNow
    rep #$20
    lda.b menu_scratch_word_1
    clc
    adc.w #$0020
    sta.b menu_scratch_word_1
    sep #$20
    inc.b menu_scratch_byte_5
    lda.b menu_scratch_byte_5
    cmp.b #$70
    bne .J1
    stz.b menu_send_second_to
    stz.b menu_send_second_to+1
    rts
endif

if !JP
; @routine_jp C3:C2DE MenuSwordLetterDraw
; WHAT IT DOES: Draws one of the letters that can be chosen into a clean strip.
; HOW: Sets the strip's size, two columns of tiles, and runs on into the drawing.
; WAITS: no.
; Entry: $E4 is the letter, 0 to 111. Exit: nothing.
    %at($C3C2DE, $C3C2DE)
MenuSwordLetterDraw:
    ldy.w #$0040
    sty.b menu_scratch_word_2
endif

if !JP
; @routine_jp C3:C2F9 MenuSwordPlaceMark
; WHAT IT DOES: Leaves a second hand on the place of the name that is being changed.
; HOW: Starts its task, in the second group, where the hand is.
; WAITS: no.
; Entry: $55 and $57 are the hand's place. Exit: nothing.
    %at($C3C2F9, $C3C2F9)
MenuSwordPlaceMark:
    lda.b #$02
    ldy.w #lo16(MenuSwordPlaceMarkTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.b menu_hand_place_x
    sta.l menu_task_across,x
    lda.b menu_hand_place_y
    sta.l menu_task_down,x
    sep #$20
    rts
endif

if !JP
; @routine_jp C3:C312 MenuSwordPlaceMarkTask
; WHAT IT DOES: The task that shows the second hand on the name.
; HOW: Two states: begin, then draw.
; WAITS: no.
; Entry: A is twice the state. Exit: false ends the task, true keeps it.
    %at($C3C312, $C3C312)
MenuSwordPlaceMarkTask:
    tax
    jmp.w (MenuSwordPlaceMarkStateTable,x)
endif

if !JP
; @routine_jp C3:C31A MenuSwordPlaceMarkBegin
; WHAT IT DOES: Sets the second hand's pictures and draws it for the first time.
; HOW: Sets bit 0 of $46, which keeps it alive; its list of pictures is at C3:C34E. Moves on to state 1.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: false ends the task, true keeps it.
    %at($C3C31A, $C3C31A)
MenuSwordPlaceMarkBegin:
    ldx.b menu_task_slot
    lda.b #$01
    tsb.b menu_hands_shown
    rep #$20
    lda.w #$C34E
    sta.w menu_task_animation,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    jsr.w MenuPicturesBegin
    inc.w menu_task_state,x
endif

if !JP
; @routine_jp C3:C335 MenuSwordPlaceMarkDraw
; WHAT IT DOES: Draws the second hand while bit 0 of $46 is set.
; HOW: When the bit is clear nothing is drawn and the task ends.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: false ends the task, true keeps it.
    %at($C3C335, $C3C335)
MenuSwordPlaceMarkDraw:
    lda.b menu_hands_shown
    bit.b #$01
    beq .J1
    ldx.b menu_task_slot
    jsr.w MenuTaskDraw
    sec
    rts
.J1:
    clc
    rts
endif

if !JP
; @routine_jp C3:C357 MenuSwordHalfMarkTask
; WHAT IT DOES: The task of the blinking mark that shows which half of the letters is there.
; HOW: Two states: begin, then draw.
; WAITS: no.
; Entry: A is twice the state. Exit: true: the task goes on.
    %at($C3C357, $C3C357)
MenuSwordHalfMarkTask:
    tax
    jmp.w (MenuSwordHalfMarkStateTable,x)
endif

if !JP
; @routine_jp C3:C35F MenuSwordHalfMarkBegin
; WHAT IT DOES: Sets the mark's pictures and place, and draws it for the first time.
; HOW: It stands at 120 across and 72 down. Moves on to the second state.
; WAITS: no.
; Entry: $2D is the task's slot. Exit: true: the task goes on.
    %at($C3C35F, $C3C35F)
MenuSwordHalfMarkBegin:
    ldx.b menu_task_slot
    rep #$20
    lda.w #$C3A3
    sta.w menu_task_animation,x
    lda.w #$0078
    sta.w menu_task_across,x
    lda.w #$0048
    sta.w menu_task_down,x
    sep #$20
    lda.b #$C3
    sta.w menu_task_animation_bank,x
    inc.w menu_task_state,x
    jsr.w MenuPicturesBegin
endif

if !JP
; @routine_jp C3:C382 MenuSwordHalfMarkDraw
; WHAT IT DOES: Draws the blinking mark that shows which half of the letters is there.
; HOW: One of two lists of pictures, by whether the half's first letter at $4A is 0. For the second half
; only the low byte of the index is set, so that A's high byte is part of it; it is 0 as long as the
; callers leave it so.
; WAITS: no.
; Entry: $2D is the task's slot; A's high byte. Exit: true: the task goes on.
    %at($C3C382, $C3C382)
MenuSwordHalfMarkDraw:
    ldx.b menu_task_slot
    lda.b menu_list_first_row
    beq .J1
    lda.b #$02
    bra .J2
.J1:
    tdc
.J2:
    txy
    tax
    rep #$20
    lda.l technique_page_mark_lists,x
    sta.w menu_task_animation,y
    sep #$20
    jsr.w MenuTaskDraw
    sec
    rts
endif

; The jump table of MenuSwordHalfMarkTask.
if !JP
    %at($C3C35B, $C3C35B)
MenuSwordHalfMarkStateTable:
    dw lo16(MenuSwordHalfMarkBegin)
    dw lo16(MenuSwordHalfMarkDraw)
endif

; The jump table of MenuSwordPlaceMarkTask.
if !JP
    %at($C3C316, $C3C316)
MenuSwordPlaceMarkStateTable:
    dw lo16(MenuSwordPlaceMarkBegin)
    dw lo16(MenuSwordPlaceMarkDraw)
endif
