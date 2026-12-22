; The hand: which choice it stands on, where that is on the screen, and how the pad moves it.

; @routine C3:05FE MenuHandLayoutHere
; WHAT IT DOES: Takes a hand layout of this bank: how many columns and rows of choices there
; are and where the hand begins.
; HOW: Sets the pointer's bank and goes on with the common part.
; WAITS: no.
; Entry: Y is the layout's address in bank $C3. Exit: nothing.
    %at($C305FE, $C30681)
MenuHandLayoutHere:
    lda.b #$C3
    sta.b menu_scratch_bank_2

; @routine C3:0602 MenuHandLayout
; WHAT IT DOES: Takes a hand layout: a byte of flags, the first column and row, and the
; numbers of columns and rows.
; HOW: The flags go to $59 (bit 7: no going round sideways, bit 0: none up and down), the
; others to $4D, $4E, $53 and $54. The place in the whole list at $4F and the limits at $51
; begin at 0.
; WAITS: no.
; Entry: Y is the layout's address, its bank at $ED. Exit: nothing.
    %at($C30602, $C30685)
MenuHandLayout:
    sty.b menu_scratch_address_2
    ldy.b zero_word
    lda.b [menu_scratch_address_2],y
    sta.b menu_hand_stops
    iny
    rep #$20
    stz.b menu_hand_columns_off
    lda.b [menu_scratch_address_2],y
    sta.b menu_hand_column
    iny
    iny
    lda.b [menu_scratch_address_2],y
    sta.b menu_hand_columns
    stz.b menu_hand_list_column
    sep #$20
    rts

; @routine C3:061E MenuHandFirstMember
; WHAT IT DOES: Moves the hand down to the first party member who is there.
; HOW: Goes through the four hand places at $85, two bytes each; every one whose first byte is
; 0 moves the row at $4E on by one.
; WAITS: no.
; Entry: the row at $4E. Exit: nothing.
    %at($C3061E, $C306A1)
MenuHandFirstMember:
    tdc
    tay
.L1:
    tya
    asl a
    tax
    lda.b menu_all_hands_places,x
    bne .L2
    inc.b menu_hand_row
    iny
    cpy.w #$0004
    bne .L1
.L2:
    rts

; @routine C3:0630 MenuHandPlacesPointer
; WHAT IT DOES: Points $E7 at a list of hand places in this bank.
; HOW: Address and bank.
; WAITS: no.
; Entry: Y is the list's address. Exit: nothing.
    %at($C30630, $C306B3)
MenuHandPlacesPointer:
    sty.b menu_scratch_address_1
    lda.b #$C3
    sta.b menu_scratch_bank_1
    rts

; @routine C3:0637 MenuHandPlaceDownFirst
; WHAT IT DOES: Finds the hand's place on the screen for choices counted down the columns.
; HOW: The number at $4B is row plus rows times column.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: Y is the list of places. Exit: A as MenuHandPlace.
    %at($C30637, $C306BA)
MenuHandPlaceDownFirst:
    jsr.w MenuHandPlacesPointer
    jsr.w MenuHandNumberDownFirst
    jmp.w MenuHandPlace

; @routine C3:0640 MenuHandPlaceAcrossFirst
; WHAT IT DOES: Finds the hand's place on the screen for choices counted along the rows.
; HOW: Sets the list and goes on.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: Y is the list of places. Exit: as MenuHandPlace.
    %at($C30640, $C306C3)
MenuHandPlaceAcrossFirst:
    jsr.w MenuHandPlacesPointer

; @routine C3:0643 MenuHandPlaceAcrossAgain
; WHAT IT DOES: The same with the list of places already set at $E7.
; HOW: The number at $4B is column plus columns times row.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: nothing. Exit: as MenuHandPlace.
    %at($C30643, $C306C6)
MenuHandPlaceAcrossAgain:
    jsr.w MenuHandNumberAcrossFirst
    bra MenuHandPlace

; @routine C3:0648 MenuHandPlaceInList
; WHAT IT DOES: Finds the hand's place on the screen in a list that scrolls.
; HOW: The number at $4B comes from the place in the whole list at $4F and $50, the place on
; the screen from the column and row at $4D and $4E.
; WAITS: for the part of a line outside the picture, before each multiplication.
; Entry: Y is the list of places. Exit: carry as MenuHandPlace.
    %at($C30648, $C306CB)
MenuHandPlaceInList:
    jsr.w MenuHandPlacesPointer
    jsr.w MenuHandNumberInList
    bra MenuHandPlace

; @routine C3:0650 MenuHandNumberDownFirst
; WHAT IT DOES: Numbers the choice under the hand, counting down the columns.
; HOW: Rows times column plus row, by the picture chip's multiplier, to $4B.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C30650, $C306D3)
MenuHandNumberDownFirst:
    phb
    lda.b #$00
    pha
    plb
.L1:
    lda.l HVBJOY
    and.b #$40
    beq .L1
    lda.b menu_hand_rows
    sta.w M7A
    stz.w M7A
    lda.b menu_hand_column
    sta.w M7B
    sta.w M7B
    lda.w MPYL
    clc
    adc.b menu_hand_row
    sta.b menu_hand_number
    plb
    rts

; @routine C3:0677 MenuHandNumberAcrossFirst
; WHAT IT DOES: Numbers the choice under the hand, counting along the rows.
; HOW: Columns times row plus column, by the picture chip's multiplier, to $4B.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C30677, $C306FA)
MenuHandNumberAcrossFirst:
    phb
    lda.b #$00
    pha
    plb
.L1:
    lda.l HVBJOY
    and.b #$40
    beq .L1
    lda.b menu_hand_columns
    sta.w M7A
    stz.w M7A
    lda.b menu_hand_row
    sta.w M7B
    sta.w M7B
    lda.w MPYL
    clc
    adc.b menu_hand_column
    sta.b menu_hand_number
    plb
    rts

; @routine C3:069E MenuHandNumberInList
; WHAT IT DOES: Numbers the choice under the hand in the whole of a list that scrolls.
; HOW: Columns times the list's row plus the list's column, to $4B.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C3069E, $C30721)
MenuHandNumberInList:
    phb
    lda.b #$00
    pha
    plb
.L1:
    lda.l HVBJOY
    and.b #$40
    beq .L1
    lda.b menu_hand_columns
    sta.w M7A
    stz.w M7A
    lda.b menu_hand_list_row
    sta.w M7B
    sta.w M7B
    lda.w MPYL
    clc
    adc.b menu_hand_list_column
    sta.b menu_hand_number
    plb
    rts

; @routine C3:06C5 MenuHandPlace
; WHAT IT DOES: Finds where on the screen the hand goes: X at $55, Y at $57.
; HOW: The list at $E7 has two bytes for each choice, row by row. Columns times row plus column
; gives the entry. A column past the last one is replaced by the last minus $51, which then
; also stands for the number of columns in the product; a row past the last one by the last
; minus $52.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: A's high byte is the zero byte at $00, its low byte the Y place; carry is
; the top bit of the entry's number.
    %at($C306C5, $C30748)
MenuHandPlace:
    phb
    lda.b #$00
    pha
    plb
    lda.b menu_hand_columns
    dec a
    cmp.b menu_hand_column
    bcs .L1
    lda.b menu_hand_columns
    dec a
    sec
    sbc.b menu_hand_columns_off
    sta.b menu_scratch_byte_1
    sta.b menu_scratch_byte_3
    bra .L2
.L1:
    lda.b menu_hand_columns
    sta.b menu_scratch_byte_1
    lda.b menu_hand_column
    sta.b menu_scratch_byte_3
.L2:
    lda.b menu_hand_rows
    dec a
    cmp.b menu_hand_row
    bcs .L3
    lda.b menu_hand_rows
    dec a
    sec
    sbc.b menu_hand_rows_off
    sta.b menu_scratch_byte_2
    bra .L4
.L3:
    lda.b menu_hand_row
    sta.b menu_scratch_byte_2
.L4:
    lda.l HVBJOY
    and.b #$40
    beq .L4
    lda.b menu_scratch_byte_1
    sta.w M7A
    stz.w M7A
    lda.b menu_scratch_byte_2
    sta.w M7B
    sta.w M7B
    lda.w MPYL
    clc
    adc.b menu_scratch_byte_3
    asl a
    xba
    lda.b zero_word
    xba
    tay
    lda.b [menu_scratch_address_1],y
    sta.b menu_hand_place_x
    stz.b menu_hand_place_x+1
    iny
    lda.b [menu_scratch_address_1],y
    sta.b menu_hand_place_y
    stz.b menu_hand_place_y+1
    plb
    rts

; @routine C3:072D MenuHandMove
; WHAT IT DOES: Moves the hand by the pad's direction, with its sound.
; HOW: Looks at up, down, left and right in that order and takes the first; at the edge the
; hand goes round to the other side unless the layout's flags at $59 say no.
; WAITS: no.
; Entry: buttons at $0B, with repeats. Exit: nothing.
    %at($C3072D, $C307B0)
MenuHandMove:
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L2
    lda.b menu_hand_row
    bne .L1
    lda.b menu_hand_stops
    and.b #$01
    bne .L8
    lda.b menu_hand_rows
    dec a
    sta.b menu_hand_row
    jsr.w MenuSoundHand
    jmp.w .L8
.L1:
    dec.b menu_hand_row
    jsr.w MenuSoundHand
    jmp.w .L8
.L2:
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L4
    lda.b menu_hand_rows
    dec a
    cmp.b menu_hand_row
    bne .L3
    lda.b menu_hand_stops
    and.b #$01
    bne .L8
    stz.b menu_hand_row
    jsr.w MenuSoundHand
    jmp.w .L8
.L3:
    inc.b menu_hand_row
    jsr.w MenuSoundHand
    jmp.w .L8
.L4:
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L6
    lda.b menu_hand_column
    bne .L5
    lda.b menu_hand_stops
    bmi .L8
    lda.b menu_hand_columns
    dec a
    sta.b menu_hand_column
    jsr.w MenuSoundHand
    bra .L8
.L5:
    dec.b menu_hand_column
    jsr.w MenuSoundHand
    bra .L8
.L6:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L8
    lda.b menu_hand_columns
    dec a
    cmp.b menu_hand_column
    bne .L7
    lda.b menu_hand_stops
    bmi .L8
    stz.b menu_hand_column
    jsr.w MenuSoundHand
    bra .L8
.L7:
    inc.b menu_hand_column
    jsr.w MenuSoundHand
.L8:
    rts

; @routine C3:0DAC MenuHandRecallShared
; WHAT IT DOES: Puts the hand back where it was left in the list that all members share.
; HOW: Column and row in the whole list from $022F, the first row shown from $0231.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30DAC, $C30E17)
MenuHandRecallShared:
    ldy.w item_cursor_kept
    sty.b menu_hand_list_column
    lda.b menu_hand_list_column
    sta.b menu_hand_column
    lda.w item_top_kept
    bra MenuHandRowOnScreen

; @routine C3:0DBA MenuHandSwapMembers
; WHAT IT DOES: When two party members change places, their remembered hand places do too.
; HOW: Swaps the two members' words at $0236 and at $023E, and their bytes at $0246.
; WAITS: no.
; Entry: the members at $4B and $28. Exit: nothing.
    %at($C30DBA, $C30E25)
MenuHandSwapMembers:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    lda.b menu_chosen_number
    asl a
    tay
    rep #$20
    lda.w menu_member_hand_place,x
    sta.b menu_scratch_address_1
    lda.w menu_member_hand_place,y
    sta.w menu_member_hand_place,x
    lda.b menu_scratch_address_1
    sta.w menu_member_hand_place,y
    lda.w menu_member_list_place,x
    sta.b menu_scratch_address_1
    lda.w menu_member_list_place,y
    sta.w menu_member_list_place,x
    lda.b menu_scratch_address_1
    sta.w menu_member_list_place,y
    sep #$20
    tdc
    lda.b menu_hand_number
    tax
    lda.b menu_chosen_number
    tay
    lda.w menu_member_list_first_row,x
    sta.b menu_scratch_byte_1
    lda.w menu_member_list_first_row,y
    sta.w menu_member_list_first_row,x
    lda.b menu_scratch_byte_1
    sta.w menu_member_list_first_row,y
    rts

; @routine C3:0DFF MenuHandRecallMember
; WHAT IT DOES: Puts the hand back where one member left it on a screen without scrolling.
; HOW: The member's word at $0236 goes to the column and row at $4D.
; WAITS: no.
; Entry: the member at $28. Exit: nothing.
    %at($C30DFF, $C30E6A)
MenuHandRecallMember:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.w menu_member_hand_place,x
    sty.b menu_hand_column
    rts

; @routine C3:0E0A MenuHandRecallMemberList
; WHAT IT DOES: Puts the hand back where one member left it in a list that scrolls.
; HOW: The member's word at $023E is the place in the whole list, his byte at $0246 the first
; row shown.
; WAITS: no.
; Entry: the member at $28. Exit: nothing.
    %at($C30E0A, $C30E75)
MenuHandRecallMemberList:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.w menu_member_list_place,x
    sty.b menu_hand_list_column
    lda.b menu_hand_list_column
    sta.b menu_hand_column
    lda.b menu_chosen_number
    tax
    lda.w menu_member_list_first_row,x

; @routine C3:0E1E MenuHandRowOnScreen
; WHAT IT DOES: Works out the hand's row on the screen from its row in the whole list.
; HOW: $4E is $50 minus the first row shown, which goes to $4A.
; WAITS: no.
; Entry: A is the first row shown. Exit: nothing.
    %at($C30E1E, $C30E89)
MenuHandRowOnScreen:
    sta.b menu_list_first_row
    lda.b menu_hand_list_row
    sec
    sbc.b menu_list_first_row
    sta.b menu_hand_row
    rts
