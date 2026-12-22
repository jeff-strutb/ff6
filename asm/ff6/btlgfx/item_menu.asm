; The item menu of a battle: choosing an item, moving it, and giving it to a hand.

; @routine C1:887A BattleGfxItemMenu
; WHAT IT DOES: The item menu while it is open, once a frame: moves the hand, scrolls the
; list, and answers A and B.
; HOW: The hand's column and row and the top line are kept for each member. The US list
; has one column, the Japanese one two. Going up from the first line leads to the member's
; two hands, but not while an item taken from the list is held. A holds an item, or changes
; it with the one held; A twice on one item uses it: the choice goes to $7A85 and $7A84, and
; bit 6 of its targets says whether the choice of targets begins at once, among the enemies,
; or through another step of the menus. B lets go of what is held, or closes the menu. While
; a scroll runs no button counts.
; WAITS: no.
; Entry: a and c go on to the routines called. Exit: whatever the last step left; nobody
; needs it.
    %at($C1887A, $C1882C)
BattleGfxItemMenu:
    stz.w hand_cursors
    stz.w scroll_mark_shown
    lda.w menu_close_asked
    beq .L1
    stz.w held_mark_on
    stz.w hand_mark_on
    stz.w item_held
    lda.b #$12
    sta.w menu_steps
    rts
.L1:
    ldx.w #$00A4
    stx.w list_top_line
    ldy.w menu_member
if !JP == 0
    tdc
    sta.w item_menu_column,y
else
    lda.w item_menu_column,y
endif
    sta.b battle_nmi_scratch_6
    lda.w item_menu_row,y
    sta.b battle_nmi_scratch_6+1
    lda.w item_menu_top,y
    sta.b battle_nmi_scratch_7
if !JP == 0
    stz.b battle_nmi_scratch_7+1
else
    lda.b #$01
    sta.b battle_nmi_scratch_7+1
endif
    jsr.w BattleGfxMoveListCursor
    lda.b battle_nmi_scratch_9
    beq .L6
    bmi .L2
    lda.w item_menu_top,y
if !JP == 0
    cmp.b #$FB
else
    cmp.b #$7C
endif
    beq .L7
    inc a
    sta.w item_menu_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxItemListDown
    bra .L6
.L2:
    lda.w item_menu_top,y
    bne .L5
    lda.b battle_nmi_scratch_9
    and.b #$40
    bne .L3
if !JP == 0
    tdc
else
    lda.b #$01
endif
    sta.w item_menu_column,y
.L3:
    lda.w item_held
    beq .L4
    lda.w held_from
    beq .L7
.L4:
    ldx.w #$00C8
    stx.w list_top_line
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxStepOpenHands
    rts
.L5:
    dec a
    sta.w item_menu_top,y
    inc.b sound_hand_moves_asked
    jsr.w BattleGfxItemListUp
.L6:
    lda.b battle_nmi_scratch_6
    sta.w item_menu_column,y
    lda.b battle_nmi_scratch_6+1
    sta.w item_menu_row,y
.L7:
    lda.w list_scroll_frames
    bne .L11
    lda.b battle_pad_repeating
    bpl .L9
    jsr.w BattleGfxItemChoose
    bcc .L11
    stz.w held_mark_on
    stz.w hand_mark_on
    stz.w item_held
    jsr.w BattleGfxItemUnderHand
    lda.w battle_inventory,x
    sta.w chosen_action
    lda.w battle_inventory+2,x
    sta.w targeting_flags
    stz.w item_from_hand
    stz.w target_list_behind
    and.b #$40
    bne .L8
    jmp.w BattleGfxStepOpenTargetNames
.L8:
    jmp.w BattleGfxOpenTargets
.L9:
    lda.b battle_pad_new+1
    bpl .L11
    inc.b sound_chosen_asked
    stz.w held_mark_on
    stz.w hand_mark_on
    lda.w item_held
    bne .L10
    stz.w held_mark_on
    stz.w hand_mark_on
    jmp.w BattleGfxStepCloseItems
.L10:
    stz.w item_held
    stz.w list_shows_pairs
    lda.b #$0A
    sta.w menu_steps+1
    jsr.w BattleGfxItemListRedraw
.L11:
    ldy.w menu_member
if !JP == 0
    lda.b #$FB
else
    lda.b #$7C
endif
    sta.b battle_nmi_scratch_6
    ldx.w #ver($0025,$004B)
    stx.b battle_nmi_scratch_2
    lda.w item_menu_top,y
    jsr.w BattleGfxPlaceListBar
    lda.w item_menu_column,y
    tax
    lda.l item_menu_columns,x
    sta.w menu_hand_x
    lda.w item_menu_row,y
    tax
    lda.l list_hand_rows,x
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:89BB BattleGfxItemUnderHand
; WHAT IT DOES: Finds the inventory entry that the hand in the item menu points at.
; HOW: Top line plus the hand's row, times 2 plus the column in the Japanese version,
; times 5. The number of the entry is left at $0040.
; WAITS: no.
; Entry: y is the member; a's high byte, always 0, goes into the number.
; Exit: x the entry's offset; a is 0; carry as the last sum left it.
    %at($C189BB, $C1896F)
BattleGfxItemUnderHand:
    phy
    lda.w item_menu_top,y
    clc
    adc.w item_menu_row,y
if !JP
    asl a
    clc
    adc.w item_menu_column,y
endif
    rep #$20
    sta.b battle_nmi_scratch_11
    asl a
    asl a
    clc
    adc.b battle_nmi_scratch_11
    tax
    tdc
    sep #$20
    ply
    rts

; @routine C1:89D2 BattleGfxHandsRefused
; WHAT IT DOES: Says whether two items may not be held in one member's two hands, and
; notes a change of hands if they may.
; HOW: An empty hand goes with everything. Otherwise it takes one weapon and one shield;
; with the byte at $2E6E set for the member, two weapons are allowed too, two shields never.
; WAITS: no.
; Entry: $7B39 and $7B3A one item and its flags, $7B3B and $7B3C the other.
; Exit: true if refused.
    %at($C189D2, $C1898B)
BattleGfxHandsRefused:
    lda.w hand_try_item
    cmp.b #$FF
    beq .L3
    lda.w hand_try_other
    cmp.b #$FF
    beq .L3
    phx
    ldx.w menu_member
    lda.w two_weapons_allowed,x
    beq .L1
    plx
    lda.w hand_try_item+1
    and.b #$08
    beq .L3
    lda.w hand_try_other+1
    and.b #$08
    beq .L3
    bra .L2
.L1:
    plx
    lda.w hand_try_item+1
    ora.w hand_try_other+1
    and.b #$18
    cmp.b #$18
    beq .L3
.L2:
    sec
    rts
.L3:
    phx
    ldx.w menu_member
    lda.b #$01
    sta.w hands_changed,x
    plx
    clc
    rts

; @routine C1:8A15 BattleGfxMenuMemberBit
; WHAT IT DOES: Puts the bit of the member whose menu is open at $002C.
; HOW: A table of four.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18A15, $C189CE)
BattleGfxMenuMemberBit:
    phx
    ldx.w menu_member
    lda.l number_bits,x
    sta.b battle_nmi_scratch_1
    plx
    rts

; @routine C1:8A21 BattleGfxItemChoose
; WHAT IT DOES: Answers A in the item menu: holds the item, changes it with the one held,
; gives it to the hand that was chosen before, or says that it is to be used.
; HOW: $7B02 tells whether something is held, $7B00 from where: 0 the list, 1 the first
; hand, 2 the second; $7B03 is its place. An item is used if it is chosen twice and bit 7
; of its flags is clear. Two places of the list change all five bytes. For a hand, the
; item has to be a weapon or a shield the member can hold and to go with the other hand;
; if not, the refusal sound is asked for in place of the other one.
; WAITS: no.
; Entry: y is the member. Exit: carry set if the item is to be used; y still the member in
; that case.
    %at($C18A21, $C189DA)
BattleGfxItemChoose:
    inc.b sound_chosen_asked
    jsr.w BattleGfxItemUnderHand
    lda.w item_held
    bne .L1
    jmp.w .L16
.L1:
    stx.w second_place
    lda.w held_from
    beq .L8
    lda.w battle_inventory,x
    cmp.b #$FF
    beq .L2
    jsr.w BattleGfxMenuMemberBit
    lda.w battle_inventory+1,x
    and.b #$18
    beq .L5
    lda.w battle_inventory+4,x
    and.b battle_nmi_scratch_1
    bne .L5
.L2:
    lda.w held_from
    cmp.b #$01
    beq .L3
    ldy.w held_place
    lda.w right_hand_items,y
    sta.w hand_try_other
    lda.w right_hand_items+1,y
    sta.w hand_try_other+1
    bra .L4
.L3:
    ldy.w held_place
    lda.w left_hand_items,y
    sta.w hand_try_other
    lda.w left_hand_items+1,y
    sta.w hand_try_other+1
.L4:
    lda.w battle_inventory,x
    sta.w hand_try_item
    lda.w battle_inventory+1,x
    sta.w hand_try_item+1
    jsr.w BattleGfxHandsRefused
    bcc .L6
.L5:
    inc.b sound_refused_asked
    stz.b sound_chosen_asked
    jmp.w .L15
.L6:
    lda.w held_from
    cmp.b #$01
    beq .L7
    jmp.w .L25
.L7:
    jmp.w .L17
.L8:
    cpx.w held_place
    bne .L11
    stz.w held_mark_on
    stz.w hand_mark_on
    lda.w battle_inventory,x
    cmp.b #$FF
    beq .L9
    lda.w battle_inventory+1,x
    bpl .L10
.L9:
    inc.b sound_refused_asked
    stz.b sound_chosen_asked
    stz.w list_shows_pairs
    stz.w item_held
    stz.w held_mark_on
    stz.w hand_mark_on
    clc
    rts
.L10:
    lda.w battle_inventory+1,x
    stz.w list_shows_pairs
    sec
    rts
.L11:
    phy
    tdc
    tay
.L12:
    lda.w battle_inventory,x
    sta.w moved_entry,y
    inx
    iny
    cpy.w #$0005
    bne .L12
    ldy.w second_place
    ldx.w held_place
    lda.b #$05
    sta.b battle_nmi_scratch_11
.L13:
    lda.w battle_inventory,x
    sta.w battle_inventory,y
    inx
    iny
    dec.b battle_nmi_scratch_11
    bne .L13
    tdc
    tax
    ldy.w held_place
.L14:
    lda.w moved_entry,x
    sta.w battle_inventory,y
    inx
    iny
    cpx.w #$0005
    bne .L14
    stz.w item_held
    ply
.L15:
    stz.w list_shows_pairs
    lda.b #$0A
    sta.w menu_steps+1
    jsr.w BattleGfxItemListRedraw
    stz.w held_from
    stz.w item_held
    stz.w held_mark_on
    stz.w hand_mark_on
    clc
    rts
.L16:
    stz.w held_from
    stx.w held_place
    inc.w item_held
    lda.w item_menu_column,y
    tax
    lda.l item_menu_columns,x
    clc
    adc.b #$03
    sta.w held_mark_x
    lda.w item_menu_row,y
    tax
    lda.l list_hand_rows,x
    tax
    stx.w held_mark_y
    lda.b #$01
    sta.w held_mark_on
    clc
    rts
.L17:
    phy
    tdc
    tax
    ldy.w held_place
.L18:
    lda.w right_hand_items,y
    sta.w moved_entry,x
    inx
    iny
    cpx.w #$0005
    bne .L18
    ldx.w second_place
    ldy.w held_place
    lda.w right_hand_items,y
    cmp.w battle_inventory,x
    bne .L19
    lda.b #$FF
    sta.w right_hand_items,y
    lda.b #$80
    sta.w right_hand_items+1,y
    tdc
    sta.w right_hand_items+2,y
    sta.w right_hand_items+3,y
    sta.w right_hand_items+4,y
    jmp.w .L23
.L19:
    lda.w battle_inventory,x
    sta.w right_hand_items,y
    lda.w battle_inventory+1,x
    sta.w right_hand_items+1,y
    lda.w battle_inventory+2,x
    sta.w right_hand_items+2,y
    lda.w battle_inventory+4,x
    sta.w right_hand_items+4,y
    lda.b #$01
    sta.w right_hand_items+3,y
    lda.w battle_inventory+3,x
    cmp.b #$02
    bcc .L20
    dec.w battle_inventory+3,x
    bra .L21
.L20:
    lda.b #$FF
    sta.w battle_inventory,x
    lda.b #$80
    sta.w battle_inventory+1,x
    stz.w battle_inventory+2,x
    stz.w battle_inventory+3,x
    stz.w battle_inventory+4,x
.L21:
    lda.w moved_entry
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxFindItem
    bcc .L23
    jsr.w BattleGfxFindEmptyItemPlace
    bcs .L24
    tdc
    tay
.L22:
    lda.w moved_entry,y
    sta.w battle_inventory,x
    inx
    iny
    cpy.w #$0005
    bne .L22
    bra .L24
.L23:
    lda.w battle_inventory+3,x
    cmp.b #$63
    bcs .L24
    inc.w battle_inventory+3,x
.L24:
    stz.w list_shows_pairs
    lda.b #$0A
    sta.w menu_steps+1
    jsr.w BattleGfxItemListRedraw
    stz.w held_mark_on
    stz.w hand_mark_on
    stz.w item_held
    ply
    clc
    rts
.L25:
    phy
    tdc
    tax
    ldy.w held_place
.L26:
    lda.w left_hand_items,y
    sta.w moved_entry,x
    inx
    iny
    cpx.w #$0005
    bne .L26
    ldx.w second_place
    ldy.w held_place
    lda.w left_hand_items,y
    cmp.w battle_inventory,x
    bne .L27
    lda.b #$FF
    sta.w left_hand_items,y
    lda.b #$80
    sta.w left_hand_items+1,y
    tdc
    sta.w left_hand_items+2,y
    sta.w left_hand_items+3,y
    sta.w left_hand_items+4,y
    jmp.w .L31
.L27:
    lda.w battle_inventory,x
    sta.w left_hand_items,y
    lda.w battle_inventory+1,x
    sta.w left_hand_items+1,y
    lda.w battle_inventory+2,x
    sta.w left_hand_items+2,y
    lda.w battle_inventory+4,x
    sta.w left_hand_items+4,y
    lda.b #$01
    sta.w left_hand_items+3,y
    lda.w battle_inventory+3,x
    cmp.b #$02
    bcc .L28
    dec.w battle_inventory+3,x
    bra .L29
.L28:
    lda.b #$FF
    sta.w battle_inventory,x
    lda.b #$80
    sta.w battle_inventory+1,x
    stz.w battle_inventory+2,x
    stz.w battle_inventory+3,x
    stz.w battle_inventory+4,x
.L29:
    lda.w moved_entry
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxFindItem
    bcc .L31
    jsr.w BattleGfxFindEmptyItemPlace
    bcs .L32
    tdc
    tay
.L30:
    lda.w moved_entry,y
    sta.w battle_inventory,x
    inx
    iny
    cpy.w #$0005
    bne .L30
    bra .L32
.L31:
    lda.w battle_inventory+3,x
    cmp.b #$63
    bcs .L32
    inc.w battle_inventory+3,x
.L32:
    stz.w list_shows_pairs
    lda.b #$0A
    sta.w menu_steps+1
    jsr.w BattleGfxItemListRedraw
    stz.w held_mark_on
    stz.w hand_mark_on
    stz.w item_held
    ply
    clc
    rts

; @routine C1:8CB4 BattleGfxFindItem
; WHAT IT DOES: Looks an item up in the battle inventory.
; HOW: Goes through the 256 entries. No item, $FF, is never found.
; WAITS: no.
; Entry: $0040 the item. Exit: carry clear if found, with x its offset; a is the item.
    %at($C18CB4, $C18C6D)
BattleGfxFindItem:
    tdc
    tax
    lda.b battle_nmi_scratch_11
    cmp.b #$FF
    beq .L2
.L1:
    cmp.w battle_inventory,x
    beq .L3
    inx
    inx
    inx
    inx
    inx
    cpx.w #$0500
    bne .L1
.L2:
    sec
    rts
.L3:
    clc
    rts

; @routine C1:8CCF BattleGfxFindEmptyItemPlace
; WHAT IT DOES: Looks for the first empty place in the battle inventory.
; HOW: Goes through the 256 entries for one whose item is $FF.
; WAITS: no.
; Entry: nothing. Exit: carry clear if there is one, with x its offset; a is $FF.
    %at($C18CCF, $C18C88)
BattleGfxFindEmptyItemPlace:
    tdc
    tax
    lda.b #$FF
.L1:
    cmp.w battle_inventory,x
    beq .L2
    inx
    inx
    inx
    inx
    inx
    cpx.w #$0500
    bne .L1
    sec
    rts
.L2:
    clc
    rts

; @routine C1:8F73 BattleGfxItemToFirstHand
; WHAT IT DOES: Puts the item held from the list into the member's first hand, and what the
; hand had back into the inventory.
; HOW: Does nothing if the hand has the same item, if the member cannot hold it, or if it
; does not go with the other hand. What comes back joins its own kind, 99 at most, or gets
; an empty place. Original bug: if there is no empty place it is written past the end of
; the list.
; WAITS: no.
; Entry: $7B03 the item's place, $7B05 the member's hand entry. Exit: nothing.
    %at($C18F73, $C18F29)
BattleGfxItemToFirstHand:
    ldx.w held_place
    ldy.w second_place
    lda.w right_hand_items,y
    cmp.w battle_inventory,x
    bne .L2
.L1:
    rts
.L2:
    lda.w battle_inventory,x
    cmp.b #$FF
    beq .L3
    jsr.w BattleGfxMenuMemberBit
    lda.w battle_inventory+1,x
    and.b #$18
    beq .L1
    lda.w battle_inventory+4,x
    and.b battle_nmi_scratch_1
    bne .L1
.L3:
    lda.w left_hand_items,y
    sta.w hand_try_other
    lda.w left_hand_items+1,y
    sta.w hand_try_other+1
    lda.w battle_inventory,x
    sta.w hand_try_item
    lda.w battle_inventory+1,x
    sta.w hand_try_item+1
    jsr.w BattleGfxHandsRefused
    bcs .L1
    ldx.w held_place
    ldy.w second_place
    tdc
    tax
    ldy.w second_place
.L4:
    lda.w right_hand_items,y
    sta.w moved_entry,x
    inx
    iny
    cpx.w #$0005
    bne .L4
    ldx.w held_place
    ldy.w second_place
    lda.w battle_inventory,x
    sta.w right_hand_items,y
    lda.w battle_inventory+1,x
    sta.w right_hand_items+1,y
    lda.w battle_inventory+2,x
    sta.w right_hand_items+2,y
    lda.w battle_inventory+4,x
    sta.w right_hand_items+4,y
    lda.b #$01
    sta.w right_hand_items+3,y
    lda.w battle_inventory+3,x
    cmp.b #$02
    bcc .L5
    dec.w battle_inventory+3,x
    bra .L6
.L5:
    lda.b #$FF
    sta.w battle_inventory,x
    lda.b #$80
    sta.w battle_inventory+1,x
    stz.w battle_inventory+2,x
    stz.w battle_inventory+3,x
    stz.w battle_inventory+4,x
.L6:
    lda.w moved_entry
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxFindItem
    bcc .L8
    jsr.w BattleGfxFindEmptyItemPlace
    tdc
    tay
.L7:
    lda.w moved_entry,y
    sta.w battle_inventory,x
    inx
    iny
    cpy.w #$0005
    bne .L7
    bra .L9
.L8:
    lda.w battle_inventory+3,x
    cmp.b #$63
    bcs .L9
    inc.w battle_inventory+3,x
.L9:
    rts

; @routine C1:903A BattleGfxItemToSecondHand
; WHAT IT DOES: The same for the second hand.
; HOW: As for the first, with the two hands changed over.
; WAITS: no.
; Entry: $7B03 the item's place, $7B05 the member's hand entry. Exit: nothing.
    %at($C1903A, $C18FF0)
BattleGfxItemToSecondHand:
    ldx.w held_place
    ldy.w second_place
    lda.w left_hand_items,y
    cmp.w battle_inventory,x
    bne .L2
.L1:
    rts
.L2:
    lda.w battle_inventory,x
    cmp.b #$FF
    beq .L3
    jsr.w BattleGfxMenuMemberBit
    lda.w battle_inventory+1,x
    and.b #$18
    beq .L1
    lda.w battle_inventory+4,x
    and.b battle_nmi_scratch_1
    bne .L1
.L3:
    lda.w right_hand_items,y
    sta.w hand_try_other
    lda.w right_hand_items+1,y
    sta.w hand_try_other+1
    lda.w battle_inventory,x
    sta.w hand_try_item
    lda.w battle_inventory+1,x
    sta.w hand_try_item+1
    jsr.w BattleGfxHandsRefused
    bcs .L1
    ldx.w held_place
    ldy.w second_place
    tdc
    tax
    ldy.w second_place
.L4:
    lda.w left_hand_items,y
    sta.w moved_entry,x
    inx
    iny
    cpx.w #$0005
    bne .L4
    ldx.w held_place
    ldy.w second_place
    lda.w battle_inventory,x
    sta.w left_hand_items,y
    lda.w battle_inventory+1,x
    sta.w left_hand_items+1,y
    lda.w battle_inventory+2,x
    sta.w left_hand_items+2,y
    lda.w battle_inventory+4,x
    sta.w left_hand_items+4,y
    lda.b #$01
    sta.w left_hand_items+3,y
    lda.w battle_inventory+3,x
    cmp.b #$02
    bcc .L5
    dec.w battle_inventory+3,x
    bra .L6
.L5:
    lda.b #$FF
    sta.w battle_inventory,x
    lda.b #$80
    sta.w battle_inventory+1,x
    stz.w battle_inventory+2,x
    stz.w battle_inventory+3,x
    stz.w battle_inventory+4,x
.L6:
    lda.w moved_entry
    sta.b battle_nmi_scratch_11
    jsr.w BattleGfxFindItem
    bcc .L8
    jsr.w BattleGfxFindEmptyItemPlace
    tdc
    tay
.L7:
    lda.w moved_entry,y
    sta.w battle_inventory,x
    inx
    iny
    cpy.w #$0005
    bne .L7
    bra .L9
.L8:
    lda.w battle_inventory+3,x
    cmp.b #$63
    bcs .L9
    inc.w battle_inventory+3,x
.L9:
    rts
