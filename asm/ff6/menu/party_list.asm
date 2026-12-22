; The party as the menu keeps it: who is in it, where his record is, and the menu's fresh start.

; @routine C3:68FA MenuClearVariables
; WHAT IT DOES: Gives the menu's variables their starting values.
; HOW: The direct page ones, the scrolling, then the work table at $7E:A271.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C368FA, $C3706C)
MenuClearVariables:
    jsl MenuVariablesClear
    jsr.w MenuClearScroll
    jmp.w MenuDescriptionWipe

; @routine C3:6904 MenuClearScroll
; WHAT IT DOES: Puts all three layers back to the upper left corner.
; HOW: The six scroll words from $35 to $40, and the word at $41 that says how far a list has moved.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36904, $C37076)
MenuClearScroll:
    ldy.b zero_word
    sty.b menu_layer1_across
    sty.b menu_layer2_across
    sty.b menu_layer3_across
    sty.b menu_layer1_down
    sty.b menu_layer2_down
    sty.b menu_layer3_down
    sty.b menu_list_scroll_moved
    rts

; @routine C3:6915 MenuListParty
; WHAT IT DOES: Lists the members of the party in play: who stands in each of its four places, his
; flags, and the address of his record.
; HOW: Goes through the 16 characters' bytes at $1850: bit 6 says he can be had, bits 0 to 2 the
; party, bits 3 and 4 the place in it. Numbers go to $69 ($FF for nobody), flags to $75, addresses
; from a table in ROM to $6D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36915, $C37087)
MenuListParty:
    jsl MenuPartyListClear
    tdc
    tax
    txy
.L1:
    lda.w character_flags,x
    and.b #$40
    beq .L2
    lda.w character_flags,x
    and.b #$07
    cmp.w party_number
    bne .L2
    lda.w character_flags,x
    pha
    and.b #$18
    sta.b menu_scratch_byte_1
    lsr a
    lsr a
    lsr a
    tay
    pla
    sta.w menu_party_flags,y
    txa
    sta.w menu_party_members,y
.L2:
    inx
    cpx.w #$0010
    bne .L1
    ldy.b zero_word
.L3:
    tdc
    lda.w menu_party_members,y
    cmp.b #$FF
    beq .L4
    asl a
    tax
    rep #$20
    lda.l character_record_addresses,x
    pha
    tya
    asl a
    tax
    pla
    sta.b menu_member_records,x
    sep #$20
.L4:
    iny
    cpy.w #$0004
    bne .L3
    rts

; @routine C3:6989 MenuKeepPartyOrder
; WHAT IT DOES: Writes the party's order, as it is now in the menu, back into the characters' bytes.
; HOW: Each member's flags at $75, with his place as bits 3 and 4, go to his byte at $1850.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36989, $C370FB)
MenuKeepPartyOrder:
    tdc
    tax
    tay
.L1:
    lda.b menu_party_members,x
    bmi .L2
    tay
    lda.b menu_party_flags,x
    and.b #$E7
    sta.b menu_scratch_byte_1
    tdc
    txa
    asl a
    asl a
    asl a
    clc
    adc.b menu_scratch_byte_1
    sta.w character_flags,y
.L2:
    inx
    cpx.w #$0004
    bne .L1
    rts

; @routine C3:69A9 MenuRememberParty
; WHAT IT DOES: Keeps who was in the party when the menu was opened.
; HOW: The four numbers at $69 go to $7E:AA89.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C369A9, $C3711B)
MenuRememberParty:
    rep #$20
    lda.b menu_party_members
    sta.l menu_party_at_opening
    lda.b menu_party_members+2
    sta.l menu_party_at_opening+2
    sep #$20
    rts
