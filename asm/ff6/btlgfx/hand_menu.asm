; The two hands above the item list of a battle, where weapons and shields are changed.

; @routine C1:8D95 BattleGfxHandMenu
; WHAT IT DOES: The line with a member's two hands while the hand is on it, once a frame:
; left and right go between them, right again or down back to the list; A holds or
; changes, B lets go.
; HOW: The column is kept with the item menu's. A is refused while $6286 is set for the
; member. Leaving takes the mark away and hands over to the steps that go back to the list;
; the US version sets the column to 0 with it, its list having only one, the Japanese
; version does so only when leaving to the right.
; WAITS: no.
; Entry: a's high byte goes on. Exit: whatever the last step left; nobody needs it.
    %at($C18D95, $C18D4E)
BattleGfxHandMenu:
    lda.w item_held
    beq .L1
    lda.w held_from
    sta.w hand_mark_on
.L1:
    stz.w hand_cursors
    lda.w menu_close_asked
    beq .L2
    lda.b #$13
    sta.w menu_steps
    rts
.L2:
    ldx.w menu_member
    lda.b battle_pad_repeating+1
    cmp.b #$01
    bne .L4
    inc.b sound_hand_moves_asked
    lda.w item_menu_column,x
    cmp.b #$01
    bne .L3
    stz.w item_menu_column,x
if !JP == 0
    bra .L6
else
    bra .L7
endif
.L3:
    inc.w item_menu_column,x
    bra .L8
.L4:
    cmp.b #$02
    bne .L5
    lda.w item_menu_column,x
    beq .L8
    inc.b sound_hand_moves_asked
    dec.w item_menu_column,x
    bra .L8
.L5:
    cmp.b #$04
    bne .L8
if !JP == 0
.L6:
    stz.w item_menu_column,x
endif
.L7:
    stz.w hand_mark_on
    inc.b sound_hand_moves_asked
    jmp.w BattleGfxStepCloseHands
.L8:
    lda.b battle_pad_repeating
    bpl .L10
    ldx.w menu_member
    lda.w hands_locked,x
    beq .L9
    inc.b sound_refused_asked
    bra .L10
.L9:
    lda.b #$01
    sta.w hands_changed,x
    inc.b sound_chosen_asked
    jsr.w BattleGfxHandChoose
    bcc .L10
.L10:
    lda.b battle_pad_new+1
    bpl .L11
    inc.b sound_chosen_asked
    stz.w list_shows_pairs
    jsr.w BattleGfxHandsLineAndList
    stz.w held_mark_on
    stz.w hand_mark_on
    stz.w item_held
.L11:
    ldx.w menu_member
    lda.w item_menu_column,x
    tax
    lda.l hand_menu_columns,x
    sta.w menu_hand_x
    lda.b #$B4
    sta.w menu_hand_y
    inc.w hand_cursors
    rts

; @routine C1:8E31 BattleGfxHandsLineAndList
; WHAT IT DOES: Writes the line with the two hands anew, and starts redrawing the list.
; HOW: The line goes to $7E40 in video memory.
; WAITS: no.
; Entry: nothing. Exit: a and carry as the redraw leaves them.
    %at($C18E31, $C18DE7)
BattleGfxHandsLineAndList:
    jsr.w BattleGfxDrawHandsRow
    ldx.w #$7E40
    stx.w list_row_vram
    inc.w list_row_send

; @routine C1:8E3D BattleGfxHandsRedrawList
; WHAT IT DOES: Starts redrawing the item list, with the two hands to go on after it.
; HOW: Puts the hands' step down as the next one.
; WAITS: no.
; Entry: a's high byte goes on. Exit: a and carry as the redraw leaves them.
    %at($C18E3D, $C18DF3)
BattleGfxHandsRedrawList:
    lda.b #$0C
    sta.w menu_steps+1
    jmp.w BattleGfxItemListRedraw

; @routine C1:8E45 BattleGfxHandEntryOfMember
; WHAT IT DOES: Gives where the member whose menu is open has his entry in the lists of
; what the hands hold.
; HOW: A table of four: the number times 5.
; WAITS: no.
; Entry: a's high byte, always 0, goes into it. Exit: the offset.
    %at($C18E45, $C18DFB)
BattleGfxHandEntryOfMember:
    ldx.w menu_member
    lda.l member_hands_at,x
    tax
    rts

; @routine C1:8E4E BattleGfxHandChoose
; WHAT IT DOES: Answers A on one of the two hands: holds what is in it, or changes it with
; what is held.
; HOW: With nothing held, it notes the hand and its place, raises the mark, and puts the
; other hand's item and flags at $890D for the list, which then shows what goes with it.
; With an item of the list held, the item goes into the hand. With the other hand held, the
; two change. The same hand twice lets go.
; WAITS: no.
; Entry: a's high byte goes on. Exit: carry set if the same hand was chosen twice and has
; something that can be used in battle.
    %at($C18E4E, $C18E04)
BattleGfxHandChoose:
    jsr.w BattleGfxHandEntryOfMember
    ldy.w menu_member
    lda.w item_held
    bne .L1
    jmp.w .L13
.L1:
    stx.w second_place
    lda.w held_from
    bne .L2
    jmp.w .L10
.L2:
    lda.w item_menu_column,y
    inc a
    cmp.w held_from
    beq .L6
    tdc
    tay
.L3:
    lda.w right_hand_items,x
    sta.w moved_entry,y
    inx
    iny
    cpy.w #$0005
    bne .L3
    sty.b battle_nmi_scratch_11
    ldx.w second_place
.L4:
    lda.w left_hand_items,x
    sta.w right_hand_items,x
    inx
    dec.b battle_nmi_scratch_11
    bne .L4
    ldx.w second_place
    tdc
    tay
.L5:
    lda.w moved_entry,y
    sta.w left_hand_items,x
    inx
    iny
    cpy.w #$0005
    bne .L5
    stz.w list_shows_pairs
    jsr.w BattleGfxDrawHandsRow
    ldx.w #$7E40
    stx.w list_row_vram
    inc.w list_row_send
    stz.w item_held
    stz.w held_mark_on
    stz.w hand_mark_on
    jsr.w BattleGfxHandsRedrawList
    ldx.w menu_member
    lda.b #$01
    sta.w hands_changed,x
    clc
    rts
.L6:
    stz.w item_held
    stz.w held_mark_on
    stz.w hand_mark_on
    stz.w list_shows_pairs
    lda.w item_menu_column,y
    beq .L7
    lda.w left_hand_items,x
    cmp.b #$FF
    beq .L9
    lda.w left_hand_items+1,x
    bpl .L8
    bra .L9
.L7:
    lda.w right_hand_items,x
    cmp.b #$FF
    beq .L9
    lda.w right_hand_items+1,x
    bmi .L9
.L8:
    jsr.w BattleGfxHandsRedrawList
    sec
    rts
.L9:
    jsr.w BattleGfxHandsRedrawList
    clc
    rts
.L10:
    lda.w item_menu_column,y
    beq .L11
    jsr.w BattleGfxItemToSecondHand
    bra .L12
.L11:
    jsr.w BattleGfxItemToFirstHand
.L12:
    stz.w list_shows_pairs
    jsr.w BattleGfxDrawHandsRow
    ldx.w #$7E40
    stx.w list_row_vram
    inc.w list_row_send
    stz.w item_held
    stz.w held_mark_on
    stz.w hand_mark_on
    jsr.w BattleGfxHandsRedrawList
    clc
    rts
.L13:
    lda.b #$01
    sta.w list_shows_pairs
    lda.w item_menu_column,y
    bne .L14
    lda.w left_hand_items,x
    sta.w list_pair_item
    lda.w left_hand_items+1,x
    sta.w hand_swap_other_flags
    bra .L15
.L14:
    lda.w right_hand_items,x
    sta.w list_pair_item
    lda.w right_hand_items+1,x
    sta.w hand_swap_other_flags
.L15:
    lda.w item_menu_column,y
    inc a
    sta.w held_from
    inc.w item_held
    stx.w held_place
    lda.w item_menu_column,y
    tax
    lda.l hand_menu_columns,x
    clc
    adc.b #$03
    sta.w hand_mark_x
    lda.b #$B4
    sta.w hand_mark_y
    lda.b #$01
    sta.w hand_mark_on
    jsr.w BattleGfxHandsRedrawList
    clc
    rts

; @routine C1:9119 BattleGfxMenuStep41
; WHAT IT DOES: Step $41 of the battle menus: puts step $40 down and starts the choice of
; targets.
; HOW: The choice comes back to the step that stands at $7BC2.
; WAITS: no.
; Entry: a's high byte and c go on to the choice. Exit: as the choice leaves it.
    %at($C19119, $C190CF)
BattleGfxMenuStep41:
    lda.b #$40
    sta.w menu_steps
    jmp.w BattleGfxOpenTargets
