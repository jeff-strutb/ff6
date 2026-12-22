; What is drawn with sprites on the status screen: the portrait and the signs of what ails someone.

; @routine C3:61A2 MenuStatusPortraitChange
; WHAT IT DOES: Sends the portrait on the status screen away and starts the one of the member now
; chosen.
; HOW: The old task ends itself when it finds $FF in its byte at $35C9.
; WAITS: no.
; Entry: the old portrait's task at $60, the member's place in the party at $28. Exit: nothing.
    %at($C361A2, $C367F8)
MenuStatusPortraitChange:
    tdc
    lda.b menu_portrait_slots
    tax
    lda.b #$FF
    sta.l menu_task_own,x

; @routine C3:61AC MenuStatusPortraitStart
; WHAT IT DOES: Starts the portrait of the chosen member, set further right if he fights in the back.
; HOW: A task, then its place and picture.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C361AC, $C36802)
MenuStatusPortraitStart:
    jsr.w MenuStatusPortraitTask
    jmp.w MenuStatusPortraitPlace

; @routine C3:61B2 MenuEquipPortraitStart
; WHAT IT DOES: Starts the portrait of the chosen member at a fixed place on the right.
; HOW: 200 dots across, 48 down, whatever his row is.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C361B2, $C36808)
MenuEquipPortraitStart:
    jsr.w MenuStatusPortraitTask
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$00C8
    sta.w menu_task_across,x
    sep #$20
    tdc
    lda.b menu_chosen_number
    tay
if !JP == 0
    jsr.w MenuPortraitPicture
else
    jsr.w MenuStatusPortraitPicture
endif
if !JP == 0
    rep #$20
    lda.w #$0030
    sta.w menu_task_down,x
    sep #$20
    jsr.w MenuPicturesBegin
endif
    plb
    rts

; @routine C3:61DA MenuStatusPortraitTask
; WHAT IT DOES: Starts a portrait's task and remembers it at $60.
; HOW: Group 3.
; WAITS: no.
; Entry: nothing. Exit: X is the task.
    %at($C361DA, $C36823)
MenuStatusPortraitTask:
    lda.b #$03
    ldy.w #lo16(MenuPortraitTask)
    jsr.w MenuTaskStart
    txa
    sta.b menu_portrait_slots
    rts

; @routine C3:61E6 MenuStatusPortraitPlace
; WHAT IT DOES: Gives a portrait's task the place and picture of the chosen member.
; HOW: Place across by his row, then the picture.
; WAITS: no.
; Entry: X is the task, the member's place in the party at $28. Exit: nothing.
    %at($C361E6, $C3682F)
MenuStatusPortraitPlace:
    phb
    lda.b #$7E
    pha
    plb
    tdc
    lda.b menu_chosen_number
    tay
    jsr.w MenuPortraitRowPlace
    tdc
    lda.b menu_chosen_number
    tay
    jsr.w MenuStatusPortraitPicture
    plb
    rts

; @routine C3:61FB MenuStatusPortraitPicture
; WHAT IT DOES: Gives a portrait's task its picture and its place down.
; HOW: 56 dots down in the US version, 48 in the Japanese one.
; WAITS: no.
; Entry: A's high byte 0, X the task, Y the member. Exit: carry clear.
    %at($C361FB, $C36844)
MenuStatusPortraitPicture:
    jsr.w MenuPortraitPicture
    rep #$20
    lda.w #ver($0038,$0030)
    sta.w menu_task_down,x
    sep #$20
    jmp.w MenuPicturesBegin

; @routine C3:625B MenuStatusAilments
; WHAT IT DOES: Shows beside a character's name what ails him: a sign for each lasting state, or a
; word instead if he has fallen.
; HOW: Seven bits are put together at $E1: float from record + $15, then petrify, imp, vanish and,
; moved up by one, bits 2 to 0 of record + $14. Each one that is set starts a task with its picture
; from D8:EC25, 10 dots right of the last. The place of the word is blanked.
; WAITS: no.
; Entry: the character's record at $67. Exit: nothing.
    %at($C3625B, $C368A4)
MenuStatusAilments:
    ldy.w #ver($399D,$38DD)
    ldx.w #ver($2050,$1050)
    stx.b menu_scratch_address_1
    jsr.w MenuTextBegin
    lda.w menu_send_first_to,y
    bmi .L4
    and.b #$70
    sta.b menu_scratch_byte_2
    lda.w menu_send_first_to,y
    and.b #$07
    asl a
    sta.b menu_scratch_byte_3
    lda.w menu_send_first_to+1,y
    and.b #$80
    ora.b menu_scratch_byte_2
    ora.b menu_scratch_byte_3
    sta.b menu_scratch_byte_2
    beq .L3
    stz.b menu_scratch_word_1
    stz.b menu_scratch_word_1+1
    ldx.w #$0007
.L1:
    phx
    asl a
    bcc .L2
    pha
    lda.b #$03
    ldy.w #lo16(MenuFigureGroupTask)
    jsr.w MenuTaskStart
    lda.b #$01
    sta.l menu_task_look,x
    tdc
    sta.l menu_task_state,x
    txy
    ldx.b menu_scratch_word_1
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.l ailment_pictures,x
    sta.w menu_task_animation,y
    sep #$20
    lda.b menu_scratch_address_1
    sta.w menu_task_across,y
    lda.b menu_scratch_address_1+1
    sta.w menu_task_down,y
    tdc
    sta.w menu_task_across+1,y
    sta.w menu_task_down+1,y
    lda.b #$D8
    sta.w menu_task_animation_bank,y
    plb
    clc
    lda.b #$0A
    adc.b menu_scratch_address_1
    sta.b menu_scratch_address_1
    pla
.L2:
    inc.b menu_scratch_word_1
    inc.b menu_scratch_word_1
    plx
    dex
    bne .L1
    lda.b #$20
    sta.b menu_text_attribute
.L3:
    jsr.w MenuStatusWordBlank
    jmp.w MenuBuiltText
.L4:
    ldx.w #$9E8B
    stx.w WMADDL
    ldx.b zero_word
.L5:
    lda.l text_dead,x
    sta.w WMDATA
    inx
    cpx.w #$0008
    bne .L5
    stz.w WMDATA
    lda.b #$28
    sta.b menu_text_attribute
    jmp.w MenuBuiltText

; @routine C3:6306 MenuStatusWordBlank
; WHAT IT DOES: Puts eight blanks into the text at $7E:9E8B, where the word for a fallen character
; would stand.
; HOW: Through the work RAM port; the text's place is set already.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C36306, $C3694F)
MenuStatusWordBlank:
    ldx.w #$9E8B
    stx.w WMADDL
    ldx.b zero_word
    lda.b #$FF
.L1:
    sta.w WMDATA
    inx
    cpx.w #$0008
    bne .L1
    stz.w WMDATA
    rts

; @routine C3:638E MenuLookPortraitPlace
; WHAT IT DOES: Puts the portrait of a character who is not in the party where his row has it.
; HOW: Bit 5 of his byte at $1850 is the back row: 26 dots across instead of 14.
; WAITS: no.
; Entry: X is the task, Y the character. Exit: nothing.
    %at($C3638E, $C369D7)
MenuLookPortraitPlace:
    lda.w character_flags,y
    bit.b #$20
    beq .L1
    rep #$20
    lda.w #$001A
    bra .L2
.L1:
    rep #$20
    lda.w #$000E
.L2:
    sta.w menu_task_across,x
    sep #$20
    rts
