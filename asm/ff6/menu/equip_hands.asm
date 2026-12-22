; What the two hands may hold together, and how the screen marks the hands.

; @routine C3:9975 MenuEquipHandNames
; WHAT IT DOES: Writes the names of the two hand slots, and shows by the colour of the empty hand's
; name that it helps to hold the weapon of the other.
; HOW: Only with the relic for holding a weapon in both hands, and only if one hand is empty;
; else both names are plain.
; WAITS: for the part of a line outside the picture, if a weapon has to be looked up.
; Entry: the member's place in the party at $28, the relics' effects at $11D8. Exit: nothing.
    %at($C39975, $C3A164)
MenuEquipHandNames:
    lda.w relic_effects_equipment
    and.b #$08
    beq MenuEquipHandNamesPlain
    jsr.w MenuTakeUpChosenMember
    lda.w menu_send_second_from+2,y
    cmp.b #$FF
    beq MenuEquipHandNamesFirstEmpty
    lda.w menu_wait_frames,y
    cmp.b #$FF
    beq MenuEquipHandNamesSecondEmpty
    bra MenuEquipHandNamesPlain

; @routine C3:998F MenuEquipHandNamesPlain
; WHAT IT DOES: Writes the names of both hand slots in the plain colour.
; HOW: Sets the text's look and writes one after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3998F, $C3A17E)
MenuEquipHandNamesPlain:
    lda.b #$2C
    sta.b menu_text_attribute
    jsr.w MenuTextFirstHand
    bra MenuTextSecondHand

; @routine C3:9998 MenuTextFirstHand
; WHAT IT DOES: Writes the name of the first hand's slot, "R-hand".
; HOW: A text of this bank, with the look at $29.
; WAITS: no.
; Entry: the text's look at $29. Exit: nothing.
    %at($C39998, $C3A187)
MenuTextFirstHand:
    ldy.w #ver($A2BA,$AAC8)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:999F MenuTextSecondHand
; WHAT IT DOES: Writes the name of the second hand's slot, "L-hand".
; HOW: A text of this bank, with the look at $29.
; WAITS: no.
; Entry: the text's look at $29. Exit: nothing.
    %at($C3999F, $C3A18E)
MenuTextSecondHand:
    ldy.w #ver($A2C3,$AACE)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:99A6 MenuEquipHandNamesFirstEmpty
; WHAT IT DOES: The first hand is empty: writes its name in the other colour if the second holds a
; weapon fit for both hands.
; HOW: Looks the weapon up; if there is none or it is not fit, both names are plain.
; WAITS: for the part of a line outside the picture, if a weapon has to be looked up.
; Entry: Y is the member's record. Exit: nothing.
    %at($C399A6, $C3A195)
MenuEquipHandNamesFirstEmpty:
    lda.w menu_wait_frames,y
    cmp.b #$FF
    bne .L1
    bra MenuEquipHandNamesPlain
.L1:
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$40
    beq MenuEquipHandNamesPlain
    lda.b #$24
    sta.b menu_text_attribute
    jsr.w MenuTextFirstHand
    lda.b #$2C
    sta.b menu_text_attribute
    bra MenuTextSecondHand

; @routine C3:99CA MenuEquipHandNamesSecondEmpty
; WHAT IT DOES: The second hand is empty: writes its name in the other colour if the first holds a
; weapon fit for both hands.
; HOW: Looks the weapon up; if it is not fit, both names are plain.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: Y is the member's record; its first hand is not empty. Exit: nothing.
    %at($C399CA, $C3A1B9)
MenuEquipHandNamesSecondEmpty:
    lda.w menu_send_second_from+2,y
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$40
    beq MenuEquipHandNamesPlain
    lda.b #$2C
    sta.b menu_text_attribute
    jsr.w MenuTextFirstHand
    lda.b #$24
    sta.b menu_text_attribute
    bra MenuTextSecondHand

; @routine C3:99E8 MenuEquipNoteHands
; WHAT IT DOES: Notes for the attack figure how the member uses his hands.
; HOW: $CD becomes 1 with the relic for two weapons, else 0. $A1 becomes 1 if one weapon is held
; in both hands: the relic for it, one hand empty, and a weapon in the other that is fit; else 0.
; WAITS: for the part of a line outside the picture, if a weapon has to be looked up.
; Entry: Y is the member's record, the relics' effects at $11D8. Exit: nothing; the original's
; carry is clear when $A1 is 1, which nobody uses.
    %at($C399E8, $C3A1D7)
MenuEquipNoteHands:
    stz.b menu_two_weapons
    lda.w relic_effects_equipment
    and.b #$10
    beq .L1
    inc.b menu_two_weapons
.L1:
    stz.b menu_one_weapon_both_hands
    lda.w relic_effects_equipment
    and.b #$08
    beq .L2
    lda.w menu_send_second_from+2,y
    cmp.b #$FF
    beq .L3
    lda.w menu_wait_frames,y
    cmp.b #$FF
    beq .L5
    bra .L2
.L2:
    sec
    rts
.L3:
    lda.w menu_wait_frames,y
    cmp.b #$FF
    bne .L4
    bra .L2
.L4:
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$40
    beq .L2
    clc
    lda.b #$01
    sta.b menu_one_weapon_both_hands
    rts
.L5:
    lda.w menu_send_second_from+2,y
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data+19,x
    and.b #$40
    beq .L2
    clc
    lda.b #$01
    sta.b menu_one_weapon_both_hands
    rts

; @routine C3:9A42 MenuEquipMayTakeChosen
; WHAT IT DOES: Tells whether the item under the hand may go in the chosen slot.
; HOW: Finds the slot and asks with the number of the choice at $4B.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: the slot's number at $5F. Exit: Y is the slot's address less $1F, carry set if it may.
    %at($C39A42, $C3A231)
MenuEquipMayTakeChosen:
    jsr.w MenuEquipSlotPlace
    tdc
    lda.b menu_hand_number
    bra MenuEquipMayTake

; @routine C3:9A4A MenuEquipSlotPlace
; WHAT IT DOES: Finds the chosen slot in the member's record.
; HOW: The record's address plus the slot's number at $5F, added to the low byte alone.
; WAITS: no.
; Entry: the member's place in the party at $28. Exit: Y, to which $1F is still to be added.
    %at($C39A4A, $C3A239)
MenuEquipSlotPlace:
    jsr.w MenuTakeUpChosenMember
    rep #$21
    tya
    sep #$20
    adc.b menu_row_kept
    tay
    rts

; @routine C3:9A56 MenuEquipMayTake
; WHAT IT DOES: Tells whether an item of the list may go in the chosen slot, by what the other hand
; holds.
; HOW: For head and body always. For a hand: if the other is empty, yes. If the other holds a
; weapon and the relic for two weapons is worn, yes. Else the two must not be of the same kind,
; two weapons or two shields.
; WAITS: for the part of a line outside the picture, where the multiplier may be used.
; Entry: A is the item's number in the list, its high byte 0; Y the slot's address less $1F; the
; slot's number at $5F. Exit: true if it may.
    %at($C39A56, $C3A245)
MenuEquipMayTake:
    phy
    tax
    lda.l menu_counted_list,x
    tax
    lda.w bag_items,x
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    sta.b menu_scratch_word_3+1
    ply
    lda.b menu_row_kept
    cmp.b #$02
    bcs .L6
    cmp.b #$01
    beq .L3
    lda.w menu_wait_frames,y
    cmp.b #$FF
    beq .L1
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$03
    beq .L2
    lda.w relic_effects_equipment
    and.b #$10
    beq .L2
.L1:
    sec
    rts
.L2:
    lda.l item_data,x
    and.b #$07
    cmp.b menu_scratch_word_3+1
    beq .L7
    sec
    rts
.L3:
    lda.w menu_send_second_from+1,y
    cmp.b #$FF
    beq .L4
    jsr.w MenuItemRecordOffset
    ldx.w MPYL
    lda.l item_data,x
    and.b #$07
    cmp.b #$03
    beq .L5
    lda.w relic_effects_equipment
    and.b #$10
    beq .L5
.L4:
    sec
    rts
.L5:
    lda.l item_data,x
    and.b #$07
    cmp.b menu_scratch_word_3+1
    beq .L7
.L6:
    sec
    rts
.L7:
    clc
    rts
