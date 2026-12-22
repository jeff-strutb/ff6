; The panels of the four party members: portrait, name, level, hit and magic points, and what
; ails them; and the writing of names.

; @routine C3:32EB MenuPanelFirstEmpty
; WHAT IT DOES: The first place in the party is empty: its portrait is started and hidden.
; HOW: The portrait's task goes below the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C332EB, $C33386)
MenuPanelFirstEmpty:
    jsr.w MenuPortraitFirst
    jmp.w MenuPortraitHide

; @routine C3:32F1 MenuPanelFirst
; WHAT IT DOES: Draws the first party member's panel.
; HOW: The character's number at $69 has its top bit set for an empty place. Labels, ailments,
; strokes, name and numbers, then the portrait.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C332F1, $C3338C)
MenuPanelFirst:
    lda.b menu_party_members
    bmi MenuPanelFirstEmpty
    ldx.b menu_member_records
    stx.b menu_member_record
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($3741,$3809)
    ldy.w #$0006
    jsr.w MenuTextList
    ldy.w #ver($3927,$38E7)
    ldx.w #$1578
    stz.b menu_ailment_state
    jsr.w MenuAilmentsDraw
    ldx.w #ver($3731,$37F9)
    stx.b menu_scratch_word_1
    ldy.w #$0004
    sty.b menu_scratch_address_3
    jsr.w MenuTextList
    ldy.w #ver($3919,$38D9)
    jsr.w MenuNameDraw
    ldx.w #ver($332D,$33C8)
    jsr.w MenuVitals
    jmp.w MenuPortraitFirst

; @routine C3:3337 MenuPanelSecondEmpty
; WHAT IT DOES: The second place in the party is empty: its portrait is started and hidden.
; HOW: As MenuPanelFirstEmpty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33337, $C333D2)
MenuPanelSecondEmpty:
    jsr.w MenuPortraitSecond
    jmp.w MenuPortraitHide

; @routine C3:333D MenuPanelSecond
; WHAT IT DOES: Draws the second party member's panel.
; HOW: As MenuPanelFirst, from $6A and $6F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3333D, $C333D8)
MenuPanelSecond:
    lda.b menu_party_members+1
    bmi MenuPanelSecondEmpty
    ldx.b menu_member_records+2
    stx.b menu_member_record
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($3747,$380F)
    ldy.w #$0006
    jsr.w MenuTextList
    ldy.w #ver($3AA7,$3A67)
    ldx.w #$4578
    stz.b menu_ailment_state
    jsr.w MenuAilmentsDraw
    ldx.w #ver($3735,$37FD)
    stx.b menu_scratch_word_1
    ldy.w #$0004
    sty.b menu_scratch_address_3
    jsr.w MenuTextList
    ldy.w #ver($3A99,$3A59)
    jsr.w MenuNameDraw
    ldx.w #ver($3379,$3414)
    jsr.w MenuVitals
    jmp.w MenuPortraitSecond

; @routine C3:3383 MenuPanelThirdEmpty
; WHAT IT DOES: The third place in the party is empty: its portrait is started and hidden.
; HOW: As MenuPanelFirstEmpty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33383, $C3341E)
MenuPanelThirdEmpty:
    jsr.w MenuPortraitThird
    jmp.w MenuPortraitHide

; @routine C3:3389 MenuPanelThird
; WHAT IT DOES: Draws the third party member's panel.
; HOW: As MenuPanelFirst, from $6B and $71.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33389, $C33424)
MenuPanelThird:
    lda.b menu_party_members+2
    bmi MenuPanelThirdEmpty
    ldx.b menu_member_records+4
    stx.b menu_member_record
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($374D,$3815)
    ldy.w #$0006
    jsr.w MenuTextList
    ldy.w #ver($3C27,$3BE7)
    ldx.w #$7578
    stz.b menu_ailment_state
    jsr.w MenuAilmentsDraw
    ldx.w #ver($3739,$3801)
    stx.b menu_scratch_word_1
    ldy.w #$0004
    sty.b menu_scratch_address_3
    jsr.w MenuTextList
    ldy.w #ver($3C19,$3BD9)
    jsr.w MenuNameDraw
    ldx.w #ver($33C5,$3460)
    jsr.w MenuVitals
    jmp.w MenuPortraitThird

; @routine C3:33CF MenuPanelFourthEmpty
; WHAT IT DOES: The fourth place in the party is empty: its portrait is started and hidden.
; HOW: As MenuPanelFirstEmpty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C333CF, $C3346A)
MenuPanelFourthEmpty:
    jsr.w MenuPortraitFourth
    jmp.w MenuPortraitHide

; @routine C3:33D5 MenuPanelFourth
; WHAT IT DOES: Draws the fourth party member's panel.
; HOW: As MenuPanelFirst, from $6C and $73.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C333D5, $C33470)
MenuPanelFourth:
    lda.b menu_party_members+3
    bmi MenuPanelFourthEmpty
    ldx.b menu_member_records+6
    stx.b menu_member_record
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #ver($3753,$381B)
    ldy.w #$0006
    jsr.w MenuTextList
    ldy.w #ver($3DA7,$3D67)
    ldx.w #$A578
    stz.b menu_ailment_state
    jsr.w MenuAilmentsDraw
    ldx.w #ver($373D,$3805)
    stx.b menu_scratch_word_1
    ldy.w #$0004
    sty.b menu_scratch_address_3
    jsr.w MenuTextList
    ldy.w #ver($3D99,$3D59)
    jsr.w MenuNameDraw
    ldx.w #ver($3411,$34AC)
    jsr.w MenuVitals
    jmp.w MenuPortraitFourth

; @routine C3:341B MenuPortraitHide
; WHAT IT DOES: Hides a portrait.
; HOW: Puts its task at height $D8, below the picture.
; WAITS: no.
; Entry: X is the task. Exit: nothing.
    %at($C3341B, $C334B6)
MenuPortraitHide:
    rep #$20
    lda.w #$00D8
    sta.l menu_task_down,x
    sep #$20
    rts

; @routine C3:3427 MenuAilmentsDraw
; WHAT IT DOES: Shows what ails a character: the word for a dead one, else a small picture for
; each ailment. Where nothing ails him the Japanese version writes the title of his calling.
; HOW: Seven ailments are put side by side in one byte from the top: floating (from $15), stone,
; imp, unseen, then poison, zombie and darkness from the three low bits of $14. Each that is
; set starts a task at the place in $E7, which moves on by ten dots; $F1 counts through the
; pictures.
; WAITS: no.
; Entry: X is the place for pictures, across in the low byte, down in the high one; Y the place
; for the word in the map; the record at $67; the tasks' first state at $48. Exit: nothing.
    %at($C33427, $C334C2)
MenuAilmentsDraw:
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
    lda.b menu_ailment_state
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
    rts
.L3:
    lda.b #$20
    sta.b menu_text_attribute
if !JP == 0
    jmp.w MenuCallingDrawNothing
else
    jmp.w MenuCallingDrawOf
endif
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

; @routine C3:34CF MenuNameDraw
; WHAT IT DOES: Writes a character's name.
; HOW: Begins the text with its place, then copies the letters.
; WAITS: no.
; Entry: Y is the place in the map, the record at $67; carry as the caller has it. Exit: as the
; writing of the text leaves them.
    %at($C334CF, $C3356A)
MenuNameDraw:
    jsr.w MenuTextBegin

; @routine C3:34D2 MenuNameDrawOf
; WHAT IT DOES: Writes the name in a record, once the text has been begun.
; HOW: Six letters from byte 2 of the record and a zero through the work RAM port.
; WAITS: no.
; Entry: Y is the record; carry as the caller has it. Exit: as the writing of the text leaves
; them.
    %at($C334D2, $C3356D)
MenuNameDrawOf:
    ldx.w #$0006
.L1:
    lda.w record_name_letters,y
    sta.w WMDATA
    iny
    dex
    bne .L1
    stz.w WMDATA
    jmp.w MenuBuiltText

if !JP
; @routine_jp C3:3580 MenuCallingDraw
; WHAT IT DOES: Writes the title of a character's calling, at a place in the map.
; HOW: Begins the text with its place, then copies the letters.
; WAITS: no.
; Entry: Y is the place in the map; the record at $67. Exit: nothing.
    %at($C33580, $C33580)
MenuCallingDraw:
    jsr.w MenuTextBegin
endif

if !JP
; @routine_jp C3:3583 MenuCallingDrawOf
; WHAT IT DOES: Writes the title of a character's calling, once the text has been begun.
; HOW: Seven letters a title from the table at CF:3B40, by the character's number, then a blank
; and a zero through the work RAM port.
; WAITS: no.
; Entry: Y is the record. Exit: nothing.
    %at($C33583, $C33583)
MenuCallingDrawOf:
    lda.w zero_word,y
    sta.w WRMPYA
    lda.b #$07
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldx.w RDMPYL
    ldy.w #$0007
.J1:
    lda.l character_titles,x
    sta.w WMDATA
    inx
    dey
    bne .J1
    lda.b #$FF
    sta.w WMDATA
    stz.w WMDATA
    jmp.w MenuBuiltText
endif

if !JP == 0
; @routine C3:34E5 MenuCallingDrawNothing
; WHAT IT DOES: Nothing: the US version left out the titles the Japanese one writes here.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C334E5, $C334E5)
MenuCallingDrawNothing:
    rts
endif

; @routine C3:34E6 MenuEsperNameDraw
; WHAT IT DOES: Writes the name of the esper a character has, or blanks.
; HOW: Byte $1E of the record is the esper, $FF for none; eight letters to a name in the table
; at E6:F6E1, and a zero, go through the work RAM port.
; WAITS: no.
; Entry: Y is the place in the map; the record at $67. Exit: carry as the writing leaves it.
    %at($C334E6, $C335AE)
MenuEsperNameDraw:
    jsr.w MenuTextBegin
    lda.w menu_send_second_from+1,y
    cmp.b #$FF
    beq .L2
    asl a
    asl a
    asl a
    tax
    ldy.w #$0008
.L1:
    lda.l esper_names,x
    sta.w WMDATA
    inx
    dey
    bne .L1
    stz.w WMDATA
    jmp.w MenuBuiltText
.L2:
    ldy.w #$0008
    lda.b #$FF
.L3:
    sta.w WMDATA
    dey
    bne .L3
    stz.w WMDATA
    jmp.w MenuBuiltText

; @routine C3:3519 MenuTextBegin
; WHAT IT DOES: Begins a text in work RAM: its place in the map comes first.
; HOW: Points the work RAM port at $9E89 and writes the two bytes; the letters follow through
; the same port.
; WAITS: no.
; Entry: Y is the place in the map. Exit: A's high byte is 0; Y is the record at $67.
    %at($C33519, $C335E1)
MenuTextBegin:
    ldx.w #$9E89
    stx.w WMADDL
    rep #$20
    tya
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    tdc
    ldy.b menu_member_record
    rts
