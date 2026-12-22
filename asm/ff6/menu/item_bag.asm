; Putting things into the party's bag and taking them out, one at a time.

; @routine C3:9D5E MenuBagAdd
; WHAT IT DOES: Puts one item in the bag.
; HOW: Looks for the item; if it is there its count goes up, to 99 at most, and what is over is
; lost. Else it takes the first empty place with a count of 1. The item $FF, from an empty slot,
; is turned away only after it was compared with the first place: if that place is empty, its
; count goes up. With all 256 places in use by other items the search for an empty one runs on
; through memory.
; WAITS: no.
; Entry: the item. Exit: nothing.
    %at($C39D5E, $C3A56C)
MenuBagAdd:
    phy
    sta.b menu_scratch_byte_1
    ldy.b zero_word
.L1:
    cmp.w bag_items,y
    beq .L4
    cmp.b #$FF
    beq .L5
    iny
    cpy.w #$0100
    bne .L1
    ldy.b zero_word
.L2:
    lda.w bag_items,y
    cmp.b #$FF
    beq .L3
    iny
    bra .L2
.L3:
    lda.b #$01
    sta.w bag_counts,y
    lda.b menu_scratch_byte_1
    sta.w bag_items,y
    bra .L5
.L4:
    lda.w bag_counts,y
    cmp.b #$63
    beq .L5
    inc a
    sta.w bag_counts,y
.L5:
    ply
    rts

; @routine C3:9D97 MenuBagTake
; WHAT IT DOES: Takes one item out of the bag.
; HOW: Looks for the item and counts it down; the last one leaves the place empty. An item that
; is not there changes nothing. The item $FF finds the first empty place, whose count of 0
; becomes 255.
; WAITS: no.
; Entry: the item. Exit: nothing.
    %at($C39D97, $C3A5A5)
MenuBagTake:
    phy
    sta.b menu_scratch_byte_1
    ldy.b zero_word
.L1:
    cmp.w bag_items,y
    beq .L2
    iny
    cpy.w #$0100
    bne .L1
    ply
    rts
.L2:
    lda.w bag_counts,y
    cmp.b #$01
    beq .L3
    lda.w bag_counts,y
    dec a
    sta.w bag_counts,y
    bra .L4
.L3:
    tdc
    sta.w bag_counts,y
    lda.b #$FF
    sta.w bag_items,y
.L4:
    ply
    rts
