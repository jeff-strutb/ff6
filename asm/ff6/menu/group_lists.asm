; The lists behind the group screen: who is in no group, who is in which, and who may not be moved.

; @routine C3:7613 MenuGroupsRebuild
; WHAT IT DOES: After an exchange: makes the lists of the groups and all figures anew.
; HOW: The places of those in no group are left as they are, so that nobody moves up.
; WAITS: for the part of a line outside the picture.
; Entry: the characters' flags at $1850. Exit: nothing.
    %at($C37613, $C37DA7)
MenuGroupsRebuild:
    lda.b #$FF
    ldx.b zero_word
.L1:
    sta.l group_members,x
    inx
    cpx.w #$0090
    bne .L1
    jsr.w MenuGroupsGather
    jsr.w MenuFiguresGroups
    jmp.w MenuFiguresUpper

; @routine C3:762A MenuGroupsBuild
; WHAT IT DOES: Makes the lists for the group screen from the characters' flags, and the figures.
; HOW: With bit 7 of $0201 set, everyone is first taken out of his group and place. Then those
; who can be had and are in no group fill the first list.
; WAITS: for the part of a line outside the picture.
; Entry: the characters' flags at $1850. Exit: nothing.
    %at($C3762A, $C37DBE)
MenuGroupsBuild:
    lda.b #$FF
    ldx.b zero_word
.L1:
    sta.l menu_list_entries,x
    inx
    cpx.w #$00A0
    bne .L1
    ldx.w #$9D89
    stx.w WMADDL
    lda.w menu_operand
    bmi .L5
.L2:
    ldx.b zero_word
.L3:
    lda.w character_flags,x
    and.b #$40
    beq .L4
    lda.w character_flags,x
    and.b #$07
    bne .L4
    txa
    sta.w WMDATA
.L4:
    inx
    cpx.w #$0010
    bne .L3
    lda.b #$FF
    sta.w WMDATA
    jmp.w MenuGroupsBuildRest
.L5:
    ldx.b zero_word
.L6:
    lda.w character_flags,x
    and.b #$F8
    sta.w character_flags,x
    inx
    cpx.w #$0010
    bne .L6
    bra .L2

; @routine C3:7677 MenuGroupsBuildRest
; WHAT IT DOES: Makes the groups' lists, all figures, and the list of who may not be moved.
; HOW: The parts one after the other.
; WAITS: for the part of a line outside the picture.
; Entry: the list of those in no group. Exit: nothing.
    %at($C37677, $C37E0B)
MenuGroupsBuildRest:
    jsr.w MenuGroupsGather
    jsr.w MenuFiguresGroups
    jsr.w MenuFiguresUpper
    jmp.w MenuGroupsLocked

; @routine C3:76EA MenuGroupsGather
; WHAT IT DOES: Gathers who is in each group and builds the groups' part of the lists.
; HOW: For each group, counted at $E0 with those left at $E6, its characters go to a list of
; sixteen bytes whose place is at $E7.
; WAITS: no.
; Entry: number of groups at $0201, 1 or more. Exit: nothing.
    %at($C376EA, $C37E7E)
MenuGroupsGather:
    ldx.w #$9DB9
    stx.b menu_scratch_address_1
    lda.w menu_operand
    and.b #$07
    sta.b menu_scratch_row
    lda.b #$01
    sta.b menu_scratch_byte_1
.L1:
    ldx.b menu_scratch_address_1
    stx.w WMADDL
    ldx.b zero_word
.L2:
    lda.w character_flags,x
    and.b #$40
    beq .L3
    lda.w character_flags,x
    and.b #$07
    cmp.b menu_scratch_byte_1
    bne .L3
    txa
    sta.w WMDATA
.L3:
    inx
    cpx.w #$0010
    bne .L2
    lda.b #$FF
    sta.w WMDATA
    rep #$20
    lda.b menu_scratch_address_1
    clc
    adc.w #$0010
    sta.b menu_scratch_address_1
    sep #$20
    inc.b menu_scratch_byte_1
    dec.b menu_scratch_row
    bne .L1
    jsr.w MenuGroupsArrange
    jmp.w MenuGroupsNumberPlaces

; @routine C3:7738 MenuGroupsArrange
; WHAT IT DOES: Puts each group's members in the order of their places and appends the groups to the
; list that the hand moves in.
; HOW: The table at C3:77E6 has for each group where the ordered members go and which entry the
; gathered ones begin at. With three groups or more the places of all seven possible ones are
; copied; those not in use hold nobody.
; WAITS: no.
; Entry: the gathered lists. Exit: nothing.
    %at($C37738, $C37ECC)
MenuGroupsArrange:
    lda.w menu_operand
    and.b #$07
    sta.b menu_scratch_row
    ldx.b zero_word
.L1:
    lda.b #$7E
    sta.b menu_scratch_bank_1
    rep #$20
    lda.l group_order_table,x
    sta.b menu_scratch_address_1
    lda.l group_order_table+2,x
    phx
    tax
    sep #$20
    jsr.w MenuGroupOrder
    plx
    inx
    inx
    inx
    inx
    dec.b menu_scratch_row
    bne .L1
    ldx.w #$9D99
    stx.w WMADDL
    lda.w menu_operand
    and.b #$7F
    cmp.b #$01
    beq MenuGroupsAppendOne
    cmp.b #$02
    beq MenuGroupsAppendTwo
    jsr.w MenuGroupsAppendTwo
    ldx.b zero_word
.L2:
    lda.l group_gathered+40,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L2
    ldx.b zero_word
.L3:
    lda.l espers_by_number+4,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L3
    ldx.b zero_word
.L4:
    lda.l shop_party,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L4
    ldx.b zero_word
.L5:
    lda.l menu_second_list+8,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L5
    ldx.b zero_word
.L6:
    lda.l menu_second_list+24,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L6
    rts

; @routine C3:77C3 MenuGroupsAppendTwo
; WHAT IT DOES: Appends the first and the second group to the list.
; HOW: The first by the next routine, then four bytes from $7E:9DD1.
; WAITS: no.
; Entry: the work RAM port stands at the end of the list. Exit: nothing.
    %at($C377C3, $C37F57)
MenuGroupsAppendTwo:
    jsr.w MenuGroupsAppendOne
    ldx.b zero_word
.L1:
    lda.l group_gathered+24,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C3:77D6 MenuGroupsAppendOne
; WHAT IT DOES: Appends the first group to the list.
; HOW: Four bytes from $7E:9DC1.
; WAITS: no.
; Entry: the work RAM port stands at the end of the list. Exit: nothing.
    %at($C377D6, $C37F6A)
MenuGroupsAppendOne:
    ldx.b zero_word
.L1:
    lda.l group_gathered+8,x
    sta.w WMDATA
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C3:7802 MenuGroupsNumberPlaces
; WHAT IT DOES: Writes which group each place of the list belongs to.
; HOW: Sixteen times 0 for those in no group, then four times each number, through the work RAM
; port. Three groups or more get all numbers up to 7.
; WAITS: no.
; Entry: number of groups at $0201. Exit: nothing.
    %at($C37802, $C37F96)
MenuGroupsNumberPlaces:
    ldx.w #$9E51
    stx.w WMADDL
    lda.b #$10
.L1:
    stz.w WMDATA
    dec a
    bne .L1
    lda.w menu_operand
    and.b #$07
    cmp.b #$01
    beq MenuGroupsNumberOne
    cmp.b #$02
    beq MenuGroupsNumberTwo
    jsr.w MenuGroupsNumberTwo
    lda.b #$03
    jsr.w MenuGroupsNumberFour
    lda.b #$04
    jsr.w MenuGroupsNumberFour
    lda.b #$05
    jsr.w MenuGroupsNumberFour
    lda.b #$06
    jsr.w MenuGroupsNumberFour
    lda.b #$07
    jmp.w MenuGroupsNumberFour

; @routine C3:7839 MenuGroupsNumberOne
; WHAT IT DOES: Writes the number of the first group for its four places.
; HOW: By the common routine.
; WAITS: no.
; Entry: the work RAM port stands where it goes. Exit: nothing.
    %at($C37839, $C37FCD)
MenuGroupsNumberOne:
    lda.b #$01
    jmp.w MenuGroupsNumberFour

; @routine C3:783E MenuGroupsNumberTwo
; WHAT IT DOES: Writes the numbers of the first and the second group for their places.
; HOW: By the common routine.
; WAITS: no.
; Entry: the work RAM port stands where they go. Exit: nothing.
    %at($C3783E, $C37FD2)
MenuGroupsNumberTwo:
    jsr.w MenuGroupsNumberOne
    lda.b #$02
    jmp.w MenuGroupsNumberFour

; @routine C3:7846 MenuGroupsNumberFour
; WHAT IT DOES: Writes one byte four times through the work RAM port.
; HOW: Four stores.
; WAITS: no.
; Entry: A is the byte. Exit: nothing.
    %at($C37846, $C37FDA)
MenuGroupsNumberFour:
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    rts

; @routine C3:790C MenuGroupsLocked
; WHAT IT DOES: Notes for each of the 44 places whether the one who stands there may not be moved.
; HOW: The word at $0202 has a bit for each character; the table at C3:7C0F gives his bit. $FF
; for locked, 0 for free or nobody.
; WAITS: no.
; Entry: the list at $7E:9D89. Exit: nothing; the marks are at $7E:AC8D.
    %at($C3790C, $C380A0)
MenuGroupsLocked:
    ldx.w #$AC8D
    stx.w WMADDL
    tdc
    tax
.L1:
    phx
    tdc
    lda.l menu_list_entries,x
    bmi .L2
    rep #$20
    asl a
    tax
    lda.l party_character_bits,x
    sta.b menu_scratch_address_1
    lda.w menu_operand_second
    and.b menu_scratch_address_1
    sep #$20
    beq .L2
    lda.b #$FF
    bra .L3
.L2:
    tdc
.L3:
    sta.w WMDATA
    plx
    inx
    cpx.w #$002C
    bne .L1
    rts

; @routine C3:7B25 MenuGroupOrder
; WHAT IT DOES: Puts the members of one group in the order of their places in it.
; HOW: Walks a gathered list to its end; bits 3 and 4 of each character's flags say which of the
; four places behind the pointer at $E7 he goes to. Three entries of the table of menu steps hold
; this address too, and no step seen here asks for them.
; WAITS: no.
; Entry: X is the entry, counted from $7E:9D89, that the list begins at. Exit: nothing.
    %at($C37B25, $C382AC)
MenuGroupOrder:
    tdc
    lda.l menu_list_entries,x
    sta.b menu_scratch_byte_2
    bmi .L1
    phx
    tax
    lda.w character_flags,x
    and.b #$18
    lsr a
    lsr a
    lsr a
    tay
    lda.b menu_scratch_byte_2
    sta.b [menu_scratch_address_1],y
    plx
    inx
    bra MenuGroupOrder
.L1:
    rts
