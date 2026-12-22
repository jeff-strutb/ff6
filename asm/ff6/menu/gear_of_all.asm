; The screen that shows what every member of the party wears, all four at once.

; @routine C3:8EED MenuGearOfAllDraw
; WHAT IT DOES: Draws the screen with the gear of all members.
; HOW: One window over the whole screen, then the members one by one, then the maps are sent.
; WAITS: for the part of a line outside the picture; the screen is off.
; Entry: nothing. Exit: carry as the last member leaves it.
    %at($C38EED, $C39662)
MenuGearOfAllDraw:
    lda.b #$02
    sta.w BG1SC
    jsr.w MenuClearLayer2
    ldy.w #ver($902E,$97D7)
    jsr.w MenuWindowHere
    jsr.w MenuSendLayer2
    jsr.w MenuClearLayer1
    jsr.w MenuClearLayer1Second
    jsr.w MenuGearOfFirst
    jsr.w MenuGearOfSecond
    jsr.w MenuGearOfThird
    jsr.w MenuGearOfFourth
    jsr.w MenuSendLayer1
    jsr.w MenuSendLayer1Second
    jsr.w MenuClearLayer3
    jmp.w MenuSendLayer3

; @routine C3:8F1C MenuGearOfFirst
; WHAT IT DOES: Writes the first member's name and what he wears, if there is one.
; HOW: The top bit of his number at $69 says that the place is empty.
; WAITS: for the part of a line outside the picture.
; Entry: carry. Exit: carry set, or as it was if the place is empty.
    %at($C38F1C, $C39691)
MenuGearOfFirst:
    lda.b menu_party_members
    bmi .L1
if !JP
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$A9F8
    ldy.w #$000C
    jsr.w MenuTextListTall
endif
    ldx.b menu_member_records
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($390D,$38CD)
    jsr.w MenuNameDraw
    stz.b menu_chosen_number
    lda.b #$04
    jsr.w MenuGearOfMember
.L1:
    rts

; @routine C3:8F36 MenuGearOfSecond
; WHAT IT DOES: Writes the second member's name and what he wears, if there is one.
; HOW: As for the first, eight lines lower.
; WAITS: for the part of a line outside the picture.
; Entry: carry. Exit: carry set, or as it was if the place is empty.
    %at($C38F36, $C396B8)
MenuGearOfSecond:
    lda.b menu_party_members+1
    bmi .L1
if !JP
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$AA04
    ldy.w #$000C
    jsr.w MenuTextListTall
endif
    ldx.b menu_member_records+2
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($3B0D,$3ACD)
    jsr.w MenuNameDraw
    lda.b #$01
    sta.b menu_chosen_number
    lda.b #$0C
    jsr.w MenuGearOfMember
.L1:
    rts

; @routine C3:8F52 MenuGearOfThird
; WHAT IT DOES: Writes the third member's name and what he wears, if there is one.
; HOW: As for the first, sixteen lines lower.
; WAITS: for the part of a line outside the picture.
; Entry: carry. Exit: carry set, or as it was if the place is empty.
    %at($C38F52, $C396E1)
MenuGearOfThird:
    lda.b menu_party_members+2
    bmi .L1
if !JP
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$AA10
    ldy.w #$000C
    jsr.w MenuTextListTall
endif
    ldx.b menu_member_records+4
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($3D0D,$3CCD)
    jsr.w MenuNameDraw
    lda.b #$02
    sta.b menu_chosen_number
    lda.b #$14
    jsr.w MenuGearOfMember
.L1:
    rts

; @routine C3:8F6E MenuGearOfFourth
; WHAT IT DOES: Writes the fourth member's name and what he wears, if there is one.
; HOW: As for the first, 24 lines lower.
; WAITS: for the part of a line outside the picture.
; Entry: carry. Exit: carry set, or as it was if the place is empty.
    %at($C38F6E, $C3970A)
MenuGearOfFourth:
    lda.b menu_party_members+3
    bmi .L1
if !JP
    lda.b #$24
    sta.b menu_text_attribute
    ldx.w #$AA1C
    ldy.w #$000C
    jsr.w MenuTextListTall
endif
    ldx.b menu_member_records+6
    stx.b menu_member_record
    lda.b #$20
    sta.b menu_text_attribute
    ldy.w #ver($3F0D,$3ECD)
    jsr.w MenuNameDraw
    lda.b #$03
    sta.b menu_chosen_number
    lda.b #$1C
    jsr.w MenuGearOfMember
.L1:
    rts

; @routine C3:8F8A MenuGearOfMember
; WHAT IT DOES: Writes the names of the six things a member wears, in two columns.
; HOW: Columns and lines come from two tables. An empty hand is left blank unless both are empty, when
; each gets the name of number 255.
; WAITS: for the part of a line outside the picture.
; Entry: A is the line of his name; his record at $67, his place in the party at $28. Exit: carry set,
; from the count of the last one.
    %at($C38F8A, $C39733)
MenuGearOfMember:
    sta.b menu_scratch_byte_3
    stz.b menu_scratch_byte_1
    ldy.b menu_member_record
    tdc
    tax
.L1:
    phx
    phy
    phy
    phx
    stz.b menu_scratch_entry
    lda.l menu_worn_columns,x
    sta.b menu_scratch_byte_5
    lda.l menu_worn_lines,x
    clc
    adc.b menu_scratch_byte_3
    ldx.b menu_scratch_byte_5
    jsr.w MenuMapPlace
    rep #$20
    txa
    sta.l menu_built_text
    sep #$20
    plx
    cpx.w #$0002
    bcs .L2
    jsr.w MenuGearHandsEmpty
    bra .L3
.L2:
    stz.b menu_scratch_byte_1
.L3:
    ply
    tdc
    lda.w menu_send_second_from+2,y
    jsr.w MenuBuildGearName
    jsr.w MenuBuiltText
    ply
    iny
    plx
    inx
    cpx.w #$0006
    bne .L1
    rts

; @routine C3:8FE1 MenuBuildGearName
; WHAT IT DOES: Puts the name of something worn, or blanks, together as text to be written.
; HOW: Goes behind the place word at $7E:9E89, with a 0 at the end. If $E0 is not 0 even number 255,
; nothing at all, gets its name from the table.
; WAITS: for the part of a line outside the picture.
; Entry: A is the item, $E0 whether both hands are empty; carry. Exit: carry as it was if $E0 is not 0,
; else set for nothing worn and clear for an item.
    %at($C38FE1, $C3978A)
MenuBuildGearName:
    pha
    ldx.w #$9E8B
    stx.w WMADDL
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    tdc
    lda.b menu_scratch_byte_1
    beq .L2
    pla
    bra .L3
.L2:
    pla
    cmp.b #$FF
    beq .L5
.L3:
    sta.w M7A
    stz.w M7A
if !JP == 0
    lda.b #$0D
else
    lda.b #$09
endif
    sta.w M7B
    sta.w M7B
    ldx.w MPYL
    ldy.w #ver($000D,$0009)
.L4:
    lda.l item_names,x
    sta.w WMDATA
    inx
    dey
    bne .L4
    stz.w WMDATA
    rts
.L5:
    ldy.w #ver($000D,$0009)
    lda.b #$FF
.L6:
    sta.w WMDATA
    dey
    bne .L6
    stz.w WMDATA
    rts
