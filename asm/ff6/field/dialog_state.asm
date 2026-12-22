; The message window's state: cleared for a new map, a message chosen, and its frame by frame round.

; @routine C0:7F64 DialogReset
; WHAT IT DOES: Puts the message window's state to its start for a new map.
; HOW: Clears the waits, the answers and the text place (CD:0000), sets the right edge to
; $E0, clears $80 bytes of letters at $7E:9003 through the work RAM port, then prepares
; the letters' place in video memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07F64, $C07F64)
DialogReset:
    stz.w dialog_state
    stz.b dialog_send_ready
    stz.b dialog_clear_step
    stz.b dialog_key_wait
    stz.b dialog_script
    stz.b dialog_script+1
    lda.b #$CD
    sta.b dialog_script+2
    stz.w answer_key_held
    stz.w dialog_answer
    stz.w choice_count
    stz.w choice_cursor_ready
    stz.b dialog_message
    stz.b dialog_message+1
    lda.b #$80
    sta.b dialog_expand_at
    ldx.b zero_word
    stx.b dialog_cell
    stx.b dialog_send_cell
    stx.w dialog_pause
    stx.w dialog_wait_limit
    ldx.w #$0700
    stx.b dialog_unused_word
    lda.b #$04
    sta.b dialog_pen
    stz.b dialog_word_width
    lda.b #$E0
    sta.b dialog_right_edge
    ldx.w #$9003
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$0080
.L1:
    stz.w WMDATA
    dex
    bne .L1
    jsr.w FieldDialogClearStrip
    jsr.w FieldDialogClearVram
    rts

; @routine C0:7FBF DialogOpenMessage
; WHAT IT DOES: Finds the text of the message whose number is at $D0 and starts it.
; HOW: A table of words at CC:E602 has each message's offset. The word before it, at
; CC:E600, is the first message that lies in bank CE; those under it are in CD. The text
; place goes to $C9, and $0568 is set to 1 to have the window's round begin.
; WAITS: no.
; Entry: nothing. Exit: A is 1.
    %at($C07FBF, $C07FBF)
DialogOpenMessage:
    lda.b #$CD
    sta.b dialog_script+2
    rep #$20
    lda.b dialog_message
    asl a
    tax
    lda.l message_offsets,x
    sta.b dialog_script
    lda.b dialog_message
    cmp.l message_second_bank_first
    bcc .L1
    tdc
    sep #$20
    inc.b dialog_script+2
.L1:
    tdc
    sep #$20
    lda.b #$01
    sta.w dialog_state
    rts

; @routine C0:814C DialogUpdate
; WHAT IT DOES: The message window's part of each frame: the text's colour, the map name's
; time, the text's waits, the choice of an answer, and the next letter.
; HOW: The text colour from $1D55 goes into both copies of the colours. When the
; map name's count at $0567 runs out its window is closed. With a text under way ($0568),
; a plain wait at $0569 holds everything. A wait at $056B with its top bit set runs down
; to $8000 and then drops the wait for a key. While $D3 is set the text waits for the A
; button: first until it is up, then until it is down; with two or more answers the
; direction buttons move the hand meanwhile. When none of that holds the next letter is
; drawn, or, if the top bit of $0568 says that the text is over, that is noted at $BA.
; WAITS: no; every wait is a count or a look at the buttons, once a frame.
; Entry: nothing. Exit: A; after a letter in the US version it is 0 here, and only the
; high byte, which is 0 in the original too, matters to anybody.
    %at($C0814C, $C0806C)
DialogUpdate:
    rep #$20
    lda.b zero_word
    sta.l background_colours_kept+4
    sta.l background_colours+4
    lda.w text_colour_chosen
    sta.l background_colours_kept+2
    sta.l background_colours+2
    sta.l background_colours_kept+6
    sta.l background_colours+6
    tdc
    sep #$20
    lda.w map_name_clock
    beq .L1
    dec.w map_name_clock
    bne .L1
    jsr.w MapNameCloseWindow
.L1:
    lda.w dialog_state
    bne .L2
    rts
.L2:
    ldx.w dialog_pause
    beq .L3
    dex
    stx.w dialog_pause
    rts
.L3:
    ldx.w dialog_wait_limit
    beq .L5
    rep #$20
    txa
    and.w #$7FFF
    tax
    tdc
    sep #$20
    cpx.b zero_word
    bne .L4
    stz.w dialog_wait_limit+1
    stz.b dialog_key_wait
    stz.w choice_count
    bra .L5
.L4:
    ldx.w dialog_wait_limit
    dex
    stx.w dialog_wait_limit
.L5:
    lda.b dialog_key_wait
    bne .L6
    jmp.w .L12
.L6:
    lda.w choice_count
    cmp.b #$02
    bcc .L10
    lda.w dialog_answer
    asl a
    tax
    rep #$20
    lda.w choice_cells,x
    sta.b dialog_send_cell
    tdc
    sep #$20
    lda.b pad_high
    and.b #$0F
    bne .L7
    stz.w answer_key_held
    bra .L9
.L7:
    lda.w answer_key_held
    bne .L10
    lda.b pad_high
    and.b #$0A
    beq .L8
    lda.w dialog_answer
    dec a
    bmi .L9
    sta.w dialog_answer
    lda.b #$01
    sta.w answer_key_held
    bra .L9
.L8:
    lda.b pad_high
    and.b #$05
    beq .L9
    lda.w dialog_answer
    inc a
    cmp.w choice_count
    beq .L9
    sta.w dialog_answer
    lda.b #$01
    sta.w answer_key_held
.L9:
    jsr.w FieldChoiceMakeCursor
    lda.w dialog_answer
    asl a
    tax
    rep #$20
    lda.w choice_cells,x
    sta.w choice_cursor_cell
    tdc
    sep #$20
    inc.w choice_cursor_ready
.L10:
    lda.b dialog_key_wait
    cmp.b #$01
    beq .L11
    lda.b pad_pressed_low
    bmi .L13
    dec.b dialog_key_wait
    bra .L13
.L11:
    lda.b pad_pressed_low
    bpl .L13
    dec.b dialog_key_wait
    stz.w choice_count
    stz.w dialog_wait_limit+1
    bra .L13
.L12:
    lda.b dialog_clear_step
    beq .L14
    dec.b dialog_clear_step
.L13:
    rts
.L14:
    lda.w dialog_state
if !JP == 0
    bpl FieldDialogWrapAndStep
else
    bpl FieldDialogStep
endif
    sta.b dialog_window_state
    stz.w dialog_state
    rts
