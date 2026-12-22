; Words of the ending's credits, built as sprite pictures and floated up the screen by tasks.

; @routine C3:DB9A EndingWordsLastGroup
; WHAT IT DOES: Puts the last of its caller's groups of credit words on the screen.
; HOW: Hands the group's list in bank $C2 to the common routine: five lines, seven in the
; Japanese version, four bytes each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3DB9A, $C3EAEA)
EndingWordsLastGroup:
    ldy.w #ver($0014,$001C)
    ldx.w #ver($9C30,$9C14)
    lda.b #$C2
    jmp.w EndingWordsShowGroup

; @routine C3:DBA5 EndingWordsShowGroup
; WHAT IT DOES: Starts one task for each line of a group of credit words.
; HOW: An entry of the list is a word with the picture's address in bank $7E and two bytes with
; its place across and down, which go through $60.
; WAITS: no.
; Entry: A is the list's bank, X its address, Y how many bytes it has. Exit: nothing.
    %at($C3DBA5, $C3EAF5)
EndingWordsShowGroup:
    sty.b menu_digits+3
    stx.b menu_digits
    sta.b menu_digits+2
    ldy.b zero_word
.L1:
    rep #$20
    lda.b [menu_digits],y
    tax
    iny
    iny
    lda.b [menu_digits],y
    sta.b menu_portrait_slots
    sep #$20
    phy
    txy
    jsr.w EndingWordsStartLine
    ply
    iny
    iny
    cpy.b menu_digits+3
    bne .L1
    sec
    rts

; @routine C3:DBC8 EndingWordsBuildSmall
; WHAT IT DOES: Builds the pictures of a list of credit words in small letters.
; HOW: An entry of the list is two words: where the text is in bank $C2, and where its picture
; goes in bank $7E.
; WAITS: no.
; Entry: the list's address at $4A, its length in bytes at $4D. Exit: nothing.
    %at($C3DBC8, $C3EB18)
EndingWordsBuildSmall:
    ldy.b zero_word
.L1:
    jsr.w EndingWordsLookSmall
    rep #$20
    lda.b [menu_list_first_row],y
    tax
    iny
    iny
    lda.b [menu_list_first_row],y
    sta.b menu_scratch_address_1
    iny
    iny
    phy
    ldy.b menu_scratch_address_1
    sep #$20
    jsr.w EndingWordBuildSmall
    ply
    cpy.b menu_hand_column
    bne .L1
    rts

; @routine C3:DBE8 EndingWordsBuildLarge
; WHAT IT DOES: Builds the pictures of a list of credit words in large letters.
; HOW: The same list as for small letters, with the other routines.
; WAITS: no.
; Entry: the list's address at $4A, its length in bytes at $4D. Exit: nothing.
    %at($C3DBE8, $C3EB38)
EndingWordsBuildLarge:
    ldy.b zero_word
.L1:
    jsr.w EndingWordsLookLarge
    rep #$20
    lda.b [menu_list_first_row],y
    tax
    iny
    iny
    lda.b [menu_list_first_row],y
    sta.b menu_scratch_address_1
    iny
    iny
    phy
    ldy.b menu_scratch_address_1
    sep #$20
    jsr.w EndingWordBuildLarge
    ply
    cpy.b menu_hand_column
    bne .L1
    rts

; @routine C3:DC08 EndingWordsLookSmall
; WHAT IT DOES: Sets the look of small credit letters.
; HOW: $0B00 is added to each letter's number: tiles from $100 on, palette 5.
; WAITS: no.
; Entry: nothing. Exit: the look at $F1.
    %at($C3DC08, $C3EB58)
EndingWordsLookSmall:
    ldx.w #$0B00
    stx.b menu_scratch_word_1
    rts

; @routine C3:DC0E EndingWordsLookLarge
; WHAT IT DOES: Sets the look of large credit letters.
; HOW: $0900 is added to each letter's number: tiles from $100 on, palette 4.
; WAITS: no.
; Entry: nothing. Exit: the look at $F1.
    %at($C3DC0E, $C3EB5E)
EndingWordsLookLarge:
    ldx.w #$0900
    stx.b menu_scratch_word_1
    rts

; @routine C3:DC14 EndingWordsStartLine
; WHAT IT DOES: Starts the task that shows one line of credit words.
; HOW: A task in group 0 with its picture in bank $7E and 420 frames to live. $AF is cleared: the
; colours of the group have not begun to fade.
; WAITS: no.
; Entry: Y is the picture's address; the place across is at $60 and down at $61. Exit: nothing.
    %at($C3DC14, $C3EB64)
EndingWordsStartLine:
    sty.b menu_scratch_word_1
    stz.b menu_shared_flag_1
    lda.b #$00
    ldy.w #lo16(EndingWordsTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.b menu_scratch_word_1
    sta.l menu_task_animation,x
    lda.w #$01A4
    sta.l menu_task_counter,x
    sep #$20
    lda.b #$7E
    sta.l menu_task_animation_bank,x
    lda.b menu_portrait_slots
    sta.l menu_task_across,x
    lda.b menu_portrait_slots+1
    sta.l menu_task_down,x
    rts

; @routine C3:DC44 EndingWordsTask
; WHAT IT DOES: Task: one line of credit words.
; HOW: Jump table of two states.
; WAITS: no.
; Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
    %at($C3DC44, $C3EB94)
EndingWordsTask:
    tax
    jmp.w (EndingWordsStateTable,x)

; @routine C3:DC4C EndingWordsLineBegin
; WHAT IT DOES: First state of a line: it starts 32 dots lower and rises half a dot a frame.
; HOW: The first line of a group to come here sets $AF and starts the fade from black, with one
; of two pairs of palettes picked by $B4. Then it goes on as the second state does.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C3DC4C, $C3EB9C)
EndingWordsLineBegin:
    ldx.b menu_task_slot
    inc.w menu_task_state,x
    lda.w menu_task_down,x
    clc
    adc.b #$20
    sta.w menu_task_down,x
    rep #$20
    lda.w #$FF80
    sta.w menu_task_speed_down,x
    stz.w menu_task_speed_across,x
    sep #$20
    jsr.w MenuPicturesBegin
    lda.b menu_shared_flag_1
    bne EndingWordsLineRun
    phb
    lda.b #$00
    pha
    plb
    lda.b menu_shared_flag_2
    bne .L1
    jsr.w EndingLettersFadeIn
    bra .L2
.L1:
    jsr.w EndingLettersFadeInOther
.L2:
    lda.b #$01
    sta.b menu_shared_flag_1
    plb

; @routine C3:DC84 EndingWordsLineRun
; WHAT IT DOES: Second state of a line: it rises for 64 frames, stands, fades and ends.
; HOW: The frames left are at $3349. At $164 the speed becomes 0. At $80 the first line of the
; group finds $AF set, clears it and starts the fade to black for all. At 0 the task ends.
; WAITS: no.
; Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
    %at($C3DC84, $C3EBD4)
EndingWordsLineRun:
    ldx.b menu_task_slot
    ldy.w menu_task_counter,x
    beq .L3
    cpy.w #$0164
    bne .L1
    stz.w menu_task_speed_down,x
    stz.w menu_task_bar_step,x
.L1:
    cpy.w #$0080
    beq .L4
.L2:
    jsr.w EndingDriftStep
    ldx.b menu_task_slot
    rep #$20
    dec.w menu_task_counter,x
    sep #$20
    sec
    rts
.L3:
    clc
    rts
.L4:
    lda.b menu_shared_flag_1
    beq .L2
    stz.b menu_shared_flag_1
    phb
    lda.b #$00
    pha
    plb
    jsr.w EndingLettersFadeOut
    plb
    bra .L2

; @routine C3:DCBC EndingWordBuildSmall
; WHAT IT DOES: Builds the picture of one credit word in small letters.
; HOW: Head and count of the picture first, then letter after letter, 8 dots apart.
; WAITS: no.
; Entry: X is the text in bank $C2, Y where the picture goes in bank $7E; the look at $F1. Exit: nothing.
    %at($C3DCBC, $C3EC0C)
EndingWordBuildSmall:
    jsr.w EndingWordBegin
    jsr.w EndingWordWriteCount
.L1:
    jsr.w EndingWordAddLetter
    bcc .L2
    lda.b menu_scratch_byte_1
    clc
    adc.b #$08
    sta.b menu_scratch_byte_1
    bra .L1
.L2:
    rts

; @routine C3:DCD1 EndingWordBuildLarge
; WHAT IT DOES: Builds the picture of one credit word in large letters.
; HOW: As for small letters, but bit 7 of the place across marks each sprite as a large one.
; WAITS: no.
; Entry: X is the text in bank $C2, Y where the picture goes in bank $7E; the look at $F1. Exit: nothing.
    %at($C3DCD1, $C3EC21)
EndingWordBuildLarge:
    jsr.w EndingWordBegin
    jsr.w EndingWordWriteCount
.L1:
    tdc
    lda.b [menu_scratch_address_1]
    beq .L2
    sta.b menu_scratch_byte_4
    lda.b menu_scratch_byte_1
    ora.b #$80
    sta.b [menu_scratch_address_2],y
    iny
    tdc
    sta.b [menu_scratch_address_2],y
    iny
    tdc
    lda.b menu_scratch_byte_4
    rep #$21
    adc.b menu_scratch_word_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_address_1
    iny
    iny
    sep #$20
    lda.b menu_scratch_byte_1
    clc
    adc.b #$08
    sta.b menu_scratch_byte_1
    bra .L1
.L2:
    rts

; @routine C3:DD02 EndingWordAddLetter
; WHAT IT DOES: Adds one small letter of a credit word to the picture.
; HOW: Four bytes: across from $E0, down 0, and the letter's number with the look added.
; WAITS: no.
; Entry: Y is the place in the picture; the text at $E7, the picture at $EB, the look at $F1. Exit: C
; true and Y four further on; or at the text's end C false and Y as it was.
    %at($C3DD02, $C3EC52)
EndingWordAddLetter:
    tdc
    lda.b [menu_scratch_address_1]
    beq .L1
    sta.b menu_scratch_byte_4
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    iny
    tdc
    sta.b [menu_scratch_address_2],y
    iny
    tdc
    lda.b menu_scratch_byte_4
    rep #$21
    adc.b menu_scratch_word_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_address_1
    iny
    iny
    sep #$20
    sec
    rts
.L1:
    clc
    rts

; @routine C3:DD25 EndingWordWriteCount
; WHAT IT DOES: Writes how many sprites a word's picture has and puts its places to 0.
; HOW: The count is the picture's first byte. $E0, across, and the word at $EF are cleared.
; WAITS: no.
; Entry: A is the count; the picture at $EB. Exit: Y is the place of the first sprite, 1.
    %at($C3DD25, $C3EC75)
EndingWordWriteCount:
    ldy.b zero_word
    sta.b [menu_scratch_address_2],y
    iny
    stz.b menu_scratch_byte_1
    stz.b menu_scratch_address_3
    stz.b menu_scratch_address_3+1
    rts

; @routine C3:DD31 EndingWordBegin
; WHAT IT DOES: Writes the head of a word's picture and counts the word's letters.
; HOW: The head is a list of pictures with a single step: the address of the picture, which
; follows right after, and $FE, which holds it for good. The pointer at $EB is moved past it; its
; last step is 8 bits wide, so the head must not end at a page's end.
; WAITS: no.
; Entry: X is the text in bank $C2, ended by 0; Y the place for the picture in bank $7E. Exit: A is the
; number of letters; the text's pointer at $E7, the picture's at $EB.
    %at($C3DD31, $C3EC81)
EndingWordBegin:
    stx.b menu_scratch_address_1
    lda.b #$C2
    sta.b menu_scratch_bank_1
    sty.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    rep #$21
    lda.b menu_scratch_address_2
    adc.w #$0003
    sta.b [menu_scratch_address_2]
    inc.b menu_scratch_address_2
    inc.b menu_scratch_address_2
    sep #$20
    lda.b #$FE
    sta.b [menu_scratch_address_2]
    inc.b menu_scratch_address_2
    ldy.b zero_word
    tyx
.L1:
    lda.b [menu_scratch_address_1],y
    iny
    cmp.b #$00
    beq .L2
    inx
    bra .L1
.L2:
    txa
    rts

; The jump table of EndingWordsTask.
    %at($C3DC48, $C3EB98)
EndingWordsStateTable:
    dw lo16(EndingWordsLineBegin)
    dw lo16(EndingWordsLineRun)
