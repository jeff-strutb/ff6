; Choosing the best equipment for a member, and taking everything off.

; @routine C3:96A8 MenuEquipTakeAllOff
; WHAT IT DOES: Takes off everything the member wears and puts it in the bag.
; HOW: The four slots at $1F of the record go to the bag one after another, then all are marked
; empty. An empty slot is given to the bag like an item, which does harm if the bag's first place
; is empty: see MenuBagAdd.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: nothing.
    %at($C396A8, $C39E97)
MenuEquipTakeAllOff:
    jsr.w MenuTakeUpChosenMember
    lda.w menu_send_second_from+2,y
    jsr.w MenuBagAdd
    lda.w menu_wait_frames,y
    jsr.w MenuBagAdd
    lda.w menu_wait_frames+1,y
    jsr.w MenuBagAdd
    lda.w menu_swap_wait,y
    jsr.w MenuBagAdd
    lda.b #$FF
    sta.w menu_send_second_from+2,y
    sta.w menu_wait_frames,y
    sta.w menu_wait_frames+1,y
    sta.w menu_swap_wait,y
    rts

; @routine C3:96D2 MenuEquipBestFor
; WHAT IT DOES: Gives a character of the party the best equipment there is, with no screen; the
; door for the field code's events.
; HOW: Takes the party in, looks for the character among its four places, and equips that place.
; WAITS: for the part of a line outside the picture, where the multiplier may be used. If the
; character is not in the party the original stops there for good in a loop.
; Entry: the character's number at $0201. Exit: nothing.
    %at($C396D2, $C39EC1)
MenuEquipBestFor:
    jsr.w MenuListParty
    tdc
    tax
    lda.w menu_operand
.L1:
    cmp.b menu_party_members,x
    beq .L3
    inx
    cpx.w #$0004
    bne .L1
.L2:
    bra .L2
.L3:
    txa
    sta.b menu_chosen_number
    jsr.w MenuGearSumsUp
    jsr.w MenuEquipBest
    rtl

; @routine C3:96F0 MenuEquipBest
; WHAT IT DOES: Gives a member the best equipment there is in the bag and on him.
; HOW: Has the figures worked out, takes everything off, then fills slot by slot with the
; strongest item that fits. With the relic that lets a weapon be held in both hands ($11D8 bit 3)
; the first hand gets the strongest weapon fit for that and the second hand stays empty. Else the
; second hand gets a shield, or another weapon with the relic for two (bit 4). Then head and body.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the member's place in the party at $28. Exit: nothing; $4B is left at 3.
    %at($C396F0, $C39EDF)
MenuEquipBest:
    jsr.w MenuGearSumsUp
    jsr.w MenuEquipTakeAllOff
    jsr.w MenuTakeUpChosenMember
    sty.b menu_scratch_word_2
    lda.w relic_effects_equipment
    and.b #$08
    beq .L1
    stz.b menu_hand_number
    jsr.w MenuListForSlot
    jsr.w MenuListWeapons
    jsr.w MenuListSort
    jsr.w MenuEquipStrongestBothHands
    ldy.b menu_scratch_word_2
    sta.w menu_send_second_from+2,y
    jsr.w MenuBagTake
    bra .L3
.L1:
    stz.b menu_hand_number
    jsr.w MenuListForSlot
    jsr.w MenuListWeapons
    jsr.w MenuListSort
    ldy.b menu_scratch_word_2
    jsr.w MenuEquipStrongest
    sta.w menu_send_second_from+2,y
    jsr.w MenuBagTake
    lda.w relic_effects_equipment
    and.b #$10
    bne .L2
    lda.b #$01
    sta.b menu_hand_number
    jsr.w MenuListForSlot
    jsr.w MenuListShields
    jsr.w MenuListSort
    ldy.b menu_scratch_word_2
    jsr.w MenuEquipStrongest
    sta.w menu_wait_frames,y
    jsr.w MenuBagTake
    bra .L3
.L2:
    lda.b #$01
    sta.b menu_hand_number
    jsr.w MenuListForSlot
    jsr.w MenuListWeapons
    jsr.w MenuListSort
    ldy.b menu_scratch_word_2
    jsr.w MenuEquipStrongest
    sta.w menu_wait_frames,y
    jsr.w MenuBagTake
    bra .L3
.L3:
    lda.b #$02
    sta.b menu_hand_number
    jsr.w MenuListForSlot
    jsr.w MenuListSort
    ldy.b menu_scratch_word_2
    jsr.w MenuEquipStrongest
    sta.w menu_wait_frames+1,y
    jsr.w MenuBagTake
    lda.b #$03
    sta.b menu_hand_number
    jsr.w MenuListForSlot
    jsr.w MenuListSort
    ldy.b menu_scratch_word_2
    jsr.w MenuEquipStrongest
    sta.w menu_swap_wait,y
    jmp.w MenuBagTake

; @routine C3:9819 MenuEquipStrongest
; WHAT IT DOES: Picks the strongest item of the list that the automatic choice may use.
; HOW: The list is sorted, so the first one will do that is not among the ten at ED:82E4, things
; with a drawback such as the Cursed Shield. Nothing bounds the search: after the list come the
; marks $FF, and with fewer than nine items those give what the bag has in its last place, mostly
; nothing, $FF.
; WAITS: no.
; Entry: the list at $9D8A, places in the bag. Exit: the item.
    %at($C39819, $C3A008)
MenuEquipStrongest:
    phy
    phb
    lda.b #$7E
    pha
    plb
    tdc
    tay
.L1:
    tdc
    tax
.L2:
    phx
    tdc
    lda.w menu_counted_list,y
    tax
    lda.w bag_items,x
    plx
    cmp.l items_not_chosen,x
    beq .L3
    inx
    cpx.w #$000A
    bne .L2
    plb
    ply
    rts
.L3:
    iny
    bra .L1

; @routine C3:983F MenuEquipStrongestBothHands
; WHAT IT DOES: Picks the strongest weapon of the list that can be held in both hands.
; HOW: Bit 6 of byte $13 of the item's record says so; the ten passed over are left out here
; too. If the list has none, the strongest of any kind is taken.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the list at $9D8A, its length at $9D89. Exit: the item, $FF for an empty list.
    %at($C3983F, $C3A02E)
MenuEquipStrongestBothHands:
    lda.l menu_list_entries
    beq .L4
    sta.b ending_ground_cosine
    stz.b ending_ground_cosine+1
    tdc
    tay
.L1:
    tdc
    tax
.L2:
    phx
    tdc
    tyx
    lda.l menu_counted_list,x
    tax
    lda.w bag_items,x
    plx
    cmp.l items_not_chosen,x
    beq .L3
    inx
    cpx.w #$000A
    bne .L2
    sta.b ending_ground_sine
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$40
    beq .L3
    lda.b ending_ground_sine
    rts
.L3:
    iny
    cpy.b ending_ground_cosine
    bne .L1
    jsr.w MenuEquipStrongest
    rts
.L4:
    lda.b #$FF
    rts
