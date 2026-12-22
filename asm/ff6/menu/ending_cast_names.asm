; The names in the ending's cast scenes: the player's own, the word "as", and the full name.

; @routine C3:DF5F EndingOwnNameLoad
; WHAT IT DOES: Finds the name the player gave a character and draws it on the third layer.
; HOW: Looks through the sixteen character records for the one whose first byte is the number at
; $28 and copies the six letters that follow to $7E:9E89. If there is none, six question marks
; take their place. Then the name is centred, its map written and its letters drawn. $E7 is
; added to for each record passed over, but nothing uses it.
; WAITS: no.
; Entry: the character's number at $28. Exit: nothing.
    %at($C3DF5F, $C3EEAF)
EndingOwnNameLoad:
    ldy.b zero_word
.L1:
    sty.b menu_scratch_address_2
    rep #$20
    tya
    asl a
    tax
    lda.l character_record_addresses,x
    tay
    sep #$20
    lda.w zero_word,y
    cmp.b menu_chosen_number
    beq .L3
    rep #$21
    lda.w #$0025
    adc.b menu_scratch_address_1
    sta.b menu_scratch_address_1
    sep #$20
    ldy.b menu_scratch_address_2
    iny
    cpy.w #$0010
    bne .L1
    ldx.b zero_word
if !JP == 0
    lda.b #$BF
else
    lda.b #$CB
endif
.L2:
    sta.l menu_built_text,x
    inx
    cpx.w #$0006
    bne .L2
    bra .L5
.L3:
    ldx.b zero_word
.L4:
    lda.w record_name_letters,y
    sta.l menu_built_text,x
    iny
    inx
    cpx.w #$0006
    bne .L4
.L5:
    jsr.w EndingOwnNameCentre
    jsr.w MenuSmallNameTiles
    jsr.w MenuSmallName
    rts

; @routine C3:DFB3 EndingOwnNameCentre
; WHAT IT DOES: Sets the third layer's place across so that the name stands in the middle.
; HOW: The US version adds up the widths of the letters, up to the first empty one, and moves the
; layer right by 128 dots less half the sum. The Japanese version has letters of one width: it
; counts the empty places, moves the layer right by four dots for each, and copies the name to
; a second place on the way.
; WAITS: no.
; Entry: the name at $7E:9E89. Exit: the place at $3D.
    %at($C3DFB3, $C3EF03)
EndingOwnNameCentre:
    ldx.b zero_word
if !JP == 0
    stz.b menu_scratch_byte_1
    stz.b menu_scratch_byte_2
.L1:
    tdc
else
    txy
endif
.L2:
    lda.l menu_built_text,x
if !JP
    sta.l menu_built_text+10,x
endif
    cmp.b #$FF
if !JP == 0
    beq .L4
    phx
    sec
    sbc.b #$60
    tax
    lda.l letter_widths,x
    clc
    adc.b menu_scratch_byte_1
    sta.b menu_scratch_byte_1
    plx
else
    bne .L3
    iny
endif
.L3:
    inx
    cpx.w #$0006
if !JP == 0
    bne .L1
else
    bne .L2
endif
.L4:
    rep #$20
if !JP == 0
    lda.b menu_scratch_byte_1
    lsr a
    sta.b menu_scratch_byte_1
    lda.w #$0080
    sec
    sbc.b menu_scratch_byte_1
else
    tya
    asl a
    asl a
endif
    eor.w #$FFFF
    inc a
    sta.b menu_layer3_across
    sep #$20
    rts

; @routine C3:E022 EndingFullNameStart
; WHAT IT DOES: Starts the two words of a cast member's full name.
; HOW: Six bytes for each character in a table: for each word the address of its picture in bank
; $C2 and its place across. They are kept at $4D, $53, $4F and $54 while the tasks are started.
; A character with one name has an empty picture for the second.
; WAITS: no.
; Entry: the character's number at $28. Exit: nothing.
    %at($C3E022, $C3EF5C)
EndingFullNameStart:
    tdc
    lda.b menu_chosen_number
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.b menu_chosen_number
    asl a
    clc
    adc.b menu_scratch_byte_1
    tax
    rep #$20
    lda.l ending_full_names,x
    sta.b menu_hand_column
    sep #$20
    lda.l ending_full_names+2,x
    sta.b menu_hand_columns
    rep #$20
    lda.l ending_full_names+3,x
    sta.b menu_hand_list_column
    sep #$20
    lda.l ending_full_names+5,x
    sta.b menu_hand_rows
    jsr.w EndingFullNameTaskStart
    rep #$20
    lda.b menu_hand_column
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b menu_hand_columns
    sta.l menu_task_across,x
    lda.b #$D0
    sta.l menu_task_down,x
    jsr.w EndingFullNameTaskStart
    rep #$20
    lda.b menu_hand_list_column
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b menu_hand_rows
    sta.l menu_task_across,x
    lda.b #$D0
    sta.l menu_task_down,x
    rts

; @routine C3:E08F EndingFullNameTaskStart
; WHAT IT DOES: Starts the task for one word of a full name.
; HOW: A task in group 1.
; WAITS: no.
; Entry: nothing. Exit: X is the task's slot.
    %at($C3E08F, $C3EFC9)
EndingFullNameTaskStart:
    lda.b #$01
    ldy.w #lo16(EndingFullNameTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:E098 EndingOneTitleStart
; WHAT IT DOES: Starts a single title that rises as the full names do, for the scene without a
; cast member that has one.
; HOW: Its picture is in bank $CF; 104 dots across.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E098, $C3EFD2)
EndingOneTitleStart:
    jsr.w EndingFullNameTaskStart
    rep #$20
    lda.w #ver($F8AB,$F85B)
    sta.l menu_task_animation,x
    sep #$20
    lda.b #$CF
    sta.l menu_task_animation_bank,x
    lda.b #$68
    sta.l menu_task_across,x
    lda.b #$D0
    sta.l menu_task_down,x
    rts

; @routine C3:E897 EndingWordAsStart
; WHAT IT DOES: Starts the small word "as" below the player's own name.
; HOW: A drifting picture in group 3 with no speed set here, for 600 frames, at 121 across and
; 192 down, in the second sprite palette.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3E897, $C3F7D1)
EndingWordAsStart:
    lda.b #$03
    ldy.w #lo16(EndingDriftTimedTask)
    jsr.w MenuTaskStart
    rep #$20
    lda.w #ver($8E38,$8E28)
    sta.l menu_task_animation,x
    lda.w #$0258
    sta.l menu_task_counter,x
    sep #$20
    lda.b #$C2
    sta.l menu_task_animation_bank,x
    lda.b #$79
    sta.l menu_task_across,x
    lda.b #$C0
    sta.l menu_task_down,x
    rts
