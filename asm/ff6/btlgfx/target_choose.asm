; Choosing whom a command is for: buttons, the cursor that goes round by itself, the order.

; @routine C1:6D53 BattleGfxCommandRecord
; WHAT IT DOES: Finds the command record to fill next.
; HOW: The low two bits of the count at $7B80, times eight.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into the offset. Exit: y, the record's offset from
; $2BAE; c, always clear.
    %at($C16D53, $C16CF7)
BattleGfxCommandRecord:
    lda.w command_records_filled
    and.b #$03
    asl a
    asl a
    asl a
    tay
    rts

; @routine C1:6D6D BattleGfxCanChooseGroup
; WHAT IT DOES: Tells whether a group's side has anybody who can be chosen.
; HOW: Odd groups ask the four masks of the party, even ones the mask of the enemies.
; WAITS: no.
; Entry: the group. Exit: a, the group within 0 to 3; c, set if somebody is there.
    %at($C16D6D, $C16D11)
BattleGfxCanChooseGroup:
    and.b #$03
    pha
    tax
    and.b #$01
    beq .L1
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    bra .L2
.L1:
    lda.b enemies_seen
.L2:
    beq .L3
    pla
    sec
    rts
.L3:
    pla
    clc
    rts

; @routine C1:6D8D BattleGfxStepChooseTarget
; WHAT IT DOES: The menu's step while a target is being chosen, once a frame: moves the
; cursor, takes the choice or gives it up.
; HOW: When the menu closes, or nothing that is chosen is there any more, the choice is
; given up. A command that needs no choice is taken at once. For one whose cursor goes
; round by itself the first "yes" only slows it down, for 8 to 15 slow steps; it then rests
; for 32 frames on where it stopped and is taken. $94 and $96 ask for the sounds of moving
; and choosing. With $7AE8 set, two targets are wanted: after the first the step stays in
; the menu with $7AE9 set.
; WAITS: no.
; Entry: a, high byte (0 in use) goes into indexes; c, passes through. Exit: a, the last value
; worked with; c, the carry of the last compare, sum or call.
    %at($C16D8D, $C16D31)
BattleGfxStepChooseTarget:
    lda.w menu_close_asked
    beq .L1
    jmp.w .L24
.L1:
    lda.w targeting_flags
    and.b #$10
    beq .L2
    jmp.w .L21
.L2:
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.w target_members
    bne .L3
    lda.b enemies_seen
    and.w target_enemies
    bne .L3
    jmp.w .L24
.L3:
    lda.w targeting_flags
    sta.b battle_nmi_scratch_6
    bpl .L4
    lda.w roulette_resting
    beq .L5
    dec.w roulette_count
    bne .L9
    jmp.w .L21
.L4:
    jmp.w .L10
.L5:
    lda.w roulette_slowing
    beq .L6
    lda.b battle_clock
    and.b #$07
    bne .L9
    dec.w roulette_count
    bne .L7
    lda.b #$01
    sta.w roulette_resting
    lda.b #$20
    sta.w roulette_count
    lda.b #$01
    sta.w several_targets_chosen
    jmp.w .L25
.L6:
    lda.b battle_clock
    and.b #$03
    bne .L9
.L7:
    inc.b sound_hand_moves_asked
    inc.w roulette_figure
    lda.w roulette_figure
    and.b #$08
    beq .L8
    lda.w roulette_figure
    and.b #$07
    tax
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.l number_bits,x
    beq .L7
    sta.w target_members
    stz.w target_enemies
    jmp.w .L20
.L8:
    lda.w roulette_figure
    and.b #$07
    tax
    lda.l number_bits,x
    and.b enemies_seen
    beq .L7
    sta.w target_enemies
    stz.w target_members
.L9:
    jmp.w .L20
.L10:
    lda.b battle_nmi_scratch_6
    and.b #$0D
    cmp.b #$08
    bne .L12
    lda.b battle_pad_repeating+1
    and.b #$03
    beq .L12
    inc.b sound_hand_moves_asked
    lda.b battle_pad_repeating+1
    and.b #$02
    bne .L11
    lda.w target_group
    and.b #$02
    bne .L12
    lda.w target_group
    inc a
    inc a
    jsr.w BattleGfxCanChooseGroup
    bcc .L12
    sta.w target_group
    bra .L13
.L11:
    lda.w target_group
    and.b #$02
    beq .L12
    lda.w target_group
    dec a
    dec a
    jsr.w BattleGfxCanChooseGroup
    bcc .L12
    sta.w target_group
    bra .L13
.L12:
    lda.b battle_nmi_scratch_6
    and.b #$01
    beq .L20
    lda.b battle_pad_repeating
    and.b #$30
    beq .L15
    cmp.b #$30
    beq .L15
    inc.b sound_hand_moves_asked
    lda.b battle_nmi_scratch_6
    and.b #$20
    beq .L15
.L13:
    lda.w target_group
    and.b #$01
    beq .L14
    lda.w target_group
    tax
    lda.w members_in_battle
    and.w members_targetable_a
    and.w members_targetable_b
    and.w members_targetable_c
    and.w column_masks,x
    sta.w target_members
    lda.b #$01
    sta.w several_targets_chosen
    jmp.w .L20
.L14:
    lda.w target_group
    tax
    lda.b enemies_seen
    and.w column_masks,x
    sta.w target_enemies
    lda.b #$01
    sta.w several_targets_chosen
    jmp.w .L20
.L15:
    lda.b battle_pad_repeating+1
    and.b #$0F
    beq .L16
    inc.b sound_hand_moves_asked
.L16:
    lda.b battle_pad_repeating+1
    cmp.b #$08
    bne .L17
    jsr.w BattleGfxTargetUp
    jmp.w .L20
.L17:
    cmp.b #$04
    bne .L18
    jsr.w BattleGfxTargetDown
    jmp.w .L20
.L18:
    cmp.b #$02
    bne .L19
    jsr.w BattleGfxTargetLeft
    jmp.w .L20
.L19:
    cmp.b #$01
    bne .L20
    jsr.w BattleGfxTargetRight
    jmp.w .L20
.L20:
    lda.b battle_pad_repeating
    bpl .L23
    inc.b sound_chosen_asked
    lda.w targeting_flags
    bpl .L21
    lda.w roulette_slowing
    bne .L23
    inc.w roulette_slowing
    jsr.w BattleGfxRandom
    and.b #$07
    clc
    adc.b #$08
    sta.w roulette_count
    bra .L23
.L21:
    jsr.w BattleGfxStoreCommand
    stz.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.w step_after_targets
    sta.w menu_steps
    lda.w two_targets_wanted
    beq .L22
    lda.w first_target_taken
    bne .L22
    inc.w first_target_taken
    rts
.L22:
    inc.w menu_close_asked
    inc.w command_records_filled
    rts
.L23:
    lda.b battle_pad_new+1
    bpl .L25
    lda.w roulette_slowing
    bne .L25
    inc.b sound_chosen_asked
.L24:
    stz.w target_members
    stz.w target_enemies
    stz.w several_targets_chosen
    lda.w step_after_targets
    sta.w menu_steps
    stz.w first_target_taken
.L25:
    rts

; @routine C1:7093 BattleGfxStoreCommand
; WHAT IT DOES: Puts the finished choice into the command record, and takes a used or thrown
; item out of the battle's bag.
; HOW: The second of two targets has its own three bytes in the record. The member's number
; goes in last, and not yet when a second target is still to come. For commands 1 (item)
; and 8 (throw) one is taken away: out of the member's hand if $7A1E says that the item is
; from there, from the left or right one by bit 0 of $894B, else from the bag at $2686, 256
; entries of five bytes.
; WAITS: no.
; Entry: a, high byte passes through. Exit: a, the last value worked with; c, set if an item
; was counted down, was not found, or by the compare with command 1.
    %at($C17093, $C17037)
BattleGfxStoreCommand:
    jsr.w BattleGfxCommandRecord
    lda.w first_target_taken
    beq .L4
    lda.w chosen_action
    sta.w command_records+5,y
    lda.w members_turned_round
    beq .L2
    lda.w target_enemies
    and.b #$20
    beq .L1
    lda.w members_turned_round
.L1:
    ora.w target_members
    sta.w command_records+6,y
    lda.w target_enemies
    and.b #$1F
    bra .L3
.L2:
    lda.w target_members
    sta.w command_records+6,y
    lda.w target_enemies
.L3:
    sta.w command_records+7,y
    lda.w menu_member
    sta.w command_records,y
    rts
.L4:
    lda.w chosen_action
    sta.w command_records+2,y
    lda.w members_turned_round
    beq .L6
    lda.w target_enemies
    and.b #$20
    beq .L5
    lda.w members_turned_round
.L5:
    ora.w target_members
    sta.w command_records+3,y
    lda.w target_enemies
    and.b #$1F
    bra .L7
.L6:
    lda.w target_members
    sta.w command_records+3,y
    lda.w target_enemies
.L7:
    sta.w command_records+4,y
    lda.w two_targets_wanted
    bne .L8
    lda.w menu_member
    sta.w command_records,y
.L8:
    lda.w command_records+1,y
    cmp.b #$08
    beq .L9
    cmp.b #$01
    bne .L10
.L9:
    lda.w item_from_hand
    beq .L14
    jsr.w BattleGfxHandEntryOfMember
    ldy.w menu_member
    lda.w item_menu_column,y
    and.b #$01
    beq .L12
    lda.w left_hand_items+3,x
    cmp.b #$02
    bcc .L11
    dec.w left_hand_items+3,x
.L10:
    rts
.L11:
    lda.b #$FF
    sta.w left_hand_items,x
    lda.b #$80
    sta.w left_hand_items+1,x
    stz.w left_hand_items+2,x
    stz.w left_hand_items+3,x
    stz.w left_hand_items+4,x
    rts
.L12:
    lda.w right_hand_items+3,x
    cmp.b #$02
    bcc .L13
    dec.w right_hand_items+3,x
    rts
.L13:
    lda.b #$FF
    sta.w right_hand_items,x
    lda.b #$80
    sta.w right_hand_items+1,x
    stz.w right_hand_items+2,x
    stz.w right_hand_items+3,x
    stz.w right_hand_items+4,x
    rts
.L14:
    tdc
    tax
    lda.w command_records+2,y
.L15:
    cmp.w battle_inventory,x
    beq .L16
    inx
    inx
    inx
    inx
    inx
    cpx.w #$0500
    bne .L15
    rts
.L16:
    lda.w battle_inventory+3,x
    cmp.b #$02
    bcc .L17
    dec.w battle_inventory+3,x
    rts
.L17:
    lda.b #$FF
    sta.w battle_inventory,x
    lda.b #$80
    sta.w battle_inventory+1,x
    stz.w battle_inventory+2,x
    stz.w battle_inventory+3,x
    stz.w battle_inventory+4,x
    rts
