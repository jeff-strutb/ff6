; Casting a spell from the menu: the screen where a party member, or all four, is picked, what
; the spell does, and the magic points it takes.

; @routine C3:2A65 MenuStepMagicOnMember
; WHAT IT DOES: Step $3A: opens the screen where a party member is picked for a spell.
; HOW: Sets the screen up and draws it, starts the hand, and goes on with step $3B after the
; fade in.
; WAITS: one vertical blank, to send the screen.
; Entry: nothing. Exit: nothing.
    %at($C32A65, $C32B00)
MenuStepMagicOnMember:
    lda.b #$40
    tsb.b menu_mode_flags
    jsr.w MenuMemberChoiceScreen
    jsr.w MenuCastDraw
    jsr.w MenuHandTaskStart
    lda.b #$3B
    bra MenuFadeInThen

; @routine C3:2A76 MenuMemberChoiceScreen
; WHAT IT DOES: Sets the screen up for a page that lists the four members to use something on.
; HOW: Screen dark, no vertical blank requests, the portraits' pictures and colours sent, layer
; 1's map register, line effects 6 and 7 off, and the task of the hand beside the members.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32A76, $C32B11)
MenuMemberChoiceScreen:
    jsr.w MenuScreenOff
    lda.b #$01
    tsb.b menu_mode_flags
    lda.b #$04
    tsb.b menu_table_channels
    stz.b menu_send_second_to
    stz.b menu_send_second_to+1
    jsr.w MenuClearScroll
    jsr.w MenuPartyReady
    lda.b #$03
    sta.w BG1SC
    lda.b #$C0
    trb.b menu_table_channels
    ldy.w #$0002
    sty.b menu_layer1_down
    jsr.w MenuMemberPlaces
    lda.b #$00
    ldy.w #lo16(MenuMemberHandTask)
    jsr.w MenuTaskStart
    rts

; @routine C3:2AA5 MenuFadeInThen
; WHAT IT DOES: Fades a screen in that has been drawn, and names the step that follows.
; HOW: Step 1 is the fade in.
; WAITS: one vertical blank.
; Entry: A is the step that follows. Exit: nothing.
    %at($C32AA5, $C32B40)
MenuFadeInThen:
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:2AAE MenuStepSpellOnOne
; WHAT IT DOES: Step $3B: a spell is cast on the member under the hand. L, R, left and right
; change to all four members, if the spell can be cast so; B goes back to the list of spells.
; HOW: Bit 5 of the first byte of the attack's record tells that it can go to all. The change
; ends the hand, starts four of them and keeps the row at $5F. When A is pressed, the caster's
; magic and the spell are made ready, and a spell that would do something is paid for and done;
; one that would not gives the wrong choice sound.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32AAE, $C32B49)
MenuStepSpellOnOne:
    lda.b menu_buttons_new
    bit.b #$10
    bne .L1
    lda.b menu_buttons_new
    bit.b #$20
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$01
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$02
    beq .L2
.L1:
    jsr.w MenuSoundHand
    jsr.w MenuSpellChosen
    jsr.w MenuAttackRecord
    rep #$21
    lda.w MPYL
    adc.w #$0000
    tax
    tdc
    sep #$20
    lda.l attack_records,x
    and.b #$20
    beq .L2
    lda.b menu_hand_row
    sta.b menu_row_kept
    lda.b #$06
    trb.b menu_hands_shown
    jsr.w MenuAllHandsStart
    lda.b #$3D
    sta.b menu_step
    rts
.L2:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jmp.w .L5
.L3:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L4
    jsr.w MenuSoundHandAlways
    lda.b #$3C
    sta.b menu_step_next
    stz.b menu_step
.L4:
    rts
.L5:
    stz.b menu_slide_speed
    jsr.w MenuCasterReady
    jsr.w MenuTargetRecord
    jsr.w MenuSpellWouldHelp
    bcc .L6
    jsr.w MenuCasterPay
    jsr.w MenuEffectC5
    jsr.w MenuTargetRecord
    lda.w menu_send_first_to,y
    sta.b menu_digits+1
    lda.w menu_send_first_to+1,y
    sta.b menu_digits+4
    jsr.w MenuSpellDo
    jmp.w MenuSpellDone
.L6:
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
    rts

; @routine C3:2B39 MenuSpellDo
; WHAT IT DOES: Does the spell to one member: hit points given back, afflictions healed.
; HOW: The battle program's own routine works the spell out: its strength comes back at $11B0,
; the afflictions at $FC and $FF. Cast on all members ($9C not 0) it gives half, rounded up. The
; hit points stop at the most the member can have. For one member the battle program then looks
; at what he wears, and the afflictions that this keeps on or off are put right.
; WAITS: no.
; Entry: Y is the member's record; what he has now at $F8 and $FB. Exit: nothing.
    %at($C32B39, $C32BD4)
MenuSpellDo:
    lda.w menu_buttons_repeating+1,y
    sta.w spell_target_hp_most
    lda.w menu_buttons_before,y
    sta.w spell_target_hp_most+1
    phy
    jsr.w MenuSpellChosen
    ldx.b zero_word
    jsl BattleDoorMenuDamage
    ply
    lda.b menu_slide_speed
    beq .L1
    rep #$21
    lda.w attack_strength
    lsr a
    bra .L2
.L1:
    rep #$21
    lda.w attack_strength
.L2:
    adc.w menu_buttons_new+1,y
    sta.w menu_buttons_new+1,y
    sep #$20
    jsr.w MenuCapHitPoints
    lda.b menu_digits+5
    sta.w menu_send_first_to,y
    lda.b menu_scratch_byte_6
    sta.w menu_send_first_to+1,y
    lda.b menu_slide_speed
    bne .L3
    tdc
    lda.b menu_hand_number
    tax
    lda.b menu_party_members,x
    jsl BattleDoorEquipmentStats
    tdc
    lda.b menu_hand_number
    asl a
    tax
    ldy.b menu_member_records,x
    sty.b menu_member_record
    lda.w worn_states_barred
    jsr.w MenuGearStatesTakeOff
    lda.w worn_states_given
    jmp.w MenuGearStatesPutOn
.L3:
    rts

; @routine C3:2B9A MenuCapHitPoints
; WHAT IT DOES: Keeps a character's hit points from going over the most he can have.
; HOW: The most at $0B of the record, with the boost of what he wears worked in and never over
; 9999, is compared with what he has at $09.
; WAITS: no.
; Entry: Y is the record. Exit: A is what he has; carry set when that is the most.
    %at($C32B9A, $C32C35)
MenuCapHitPoints:
    lda.w menu_buttons_repeating+1,y
    sta.b menu_scratch_word_2
    lda.w menu_buttons_before,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitHitPoints
    rep #$20
    lda.w menu_buttons_new+1,y
    cmp.b menu_scratch_word_2
    bcc .L1
    lda.b menu_scratch_word_2
    sta.w menu_buttons_new+1,y
    sec
.L1:
    sep #$20
    rts

; @routine C3:2BBC MenuCapMagicPoints
; WHAT IT DOES: Keeps a character's magic points from going over the most he can have.
; HOW: As MenuCapHitPoints, with the most at $0F, what he has at $0D, and 999 the end of it.
; WAITS: no.
; Entry: Y is the record. Exit: A is what he has; carry set when that is the most.
    %at($C32BBC, $C32C57)
MenuCapMagicPoints:
    lda.w menu_sprite_place+1,y
    sta.b menu_scratch_word_2
    lda.w menu_sprite_bits_place,y
    sta.b menu_scratch_word_2+1
    jsr.w MenuAddBoost
    jsr.w MenuLimitMagicPoints
    rep #$20
    lda.w menu_buttons_before+1,y
    cmp.b menu_scratch_word_2
    bcc .L1
    lda.b menu_scratch_word_2
    sta.w menu_buttons_before+1,y
    sec
.L1:
    sep #$20
    rts

; @routine C3:2BDE MenuSpellDone
; WHAT IT DOES: After a spell: draws the members anew, and goes back to the list of spells when
; the caster has too few magic points left for another.
; HOW: Works out the caster and the spell's price again; all hands but the main menu's go.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32BDE, $C32C79)
MenuSpellDone:
    jsr.w MenuMembersRedraw
    jsr.w MenuCasterGear
    jsr.w MenuCasterRecord
    jsr.w MenuSpellChosen
    jsr.w MenuAttackCost
    stx.b menu_scratch_address_1
    ldx.w menu_buttons_before+1,y
    cpx.b menu_scratch_address_1
    bcs .L1
    lda.b #$02
    sta.b menu_hands_shown
    lda.b #$3C
    sta.b menu_step_next
    stz.b menu_step
.L1:
    rts

; @routine C3:2C01 MenuMembersRedraw
; WHAT IT DOES: Draws the four members anew after something was used on them.
; HOW: Ends the portraits, clears the map, draws the panels, and has the colours and the picture
; of the portrait at $4B sent again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32C01, $C32C9C)
MenuMembersRedraw:
    lda.b menu_hand_number
    sta.b menu_slide_speed
    jsr.w MenuPortraitsEnd
    jsr.w MenuClearLayer1
    jsr.w MenuMembersDraw
    jsr.w MenuPartyPortraitColours
    jmp.w MenuAskMemberPortrait

; @routine C3:2C14 MenuSpellWouldHelp
; WHAT IT DOES: Tells if the spell would do anything to a member.
; HOW: A dead one can only be brought back by Life and Life 2, which do nothing to the living. Cures
; need lost hit points and somebody who is neither stone nor a zombie; Antdot needs poison,
; Remedy poison, darkness or stone, Dispel floating or being unseen, Float somebody who does not
; float yet. Imp always works, and no other spell does.
; WAITS: no.
; Entry: Y is the member's record. Exit: carry set when it would help.
    %at($C32C14, $C32CAF)
MenuSpellWouldHelp:
    lda.w menu_send_first_to,y
    and.b #$80
    bne .L1
    jsr.w MenuSpellChosen
    cmp.b #$2D
    beq .L6
    cmp.b #$2E
    beq .L6
    cmp.b #$2F
    beq .L6
    cmp.b #$32
    beq .L5
    cmp.b #$33
    beq .L4
    cmp.b #$22
    beq .L2
    cmp.b #$23
    beq .L8
    cmp.b #$2C
    beq .L3
    bra .L7
.L1:
    jsr.w MenuSpellChosen
    cmp.b #$30
    beq .L8
    cmp.b #$31
    beq .L8
    bra .L7
.L2:
    lda.w menu_send_first_to+1,y
    and.b #$80
    bne .L7
    bra .L8
.L3:
    lda.w menu_send_first_to,y
    and.b #$7F
    ora.w menu_send_first_to+1,y
    and.b #$90
    beq .L7
    bra .L8
.L4:
    lda.w menu_send_first_to,y
    and.b #$45
    beq .L7
    bra .L8
.L5:
    lda.w menu_send_first_to,y
    and.b #$04
    beq .L7
    bra .L8
.L6:
    lda.w menu_send_first_to,y
    and.b #$C2
    bne .L7
    jsr.w MenuCapHitPoints
    bcc .L8
.L7:
    clc
    rts
.L8:
    sec
    rts

; @routine C3:2C86 MenuSpellOnAll
; WHAT IT DOES: Casts the spell on all members it would help. The magic points are taken once;
; when it would help nobody, it gives the wrong choice sound.
; HOW: $9C is 1, which halves what is given back; $AF counts whether the price has been paid.
; The members are drawn anew either way, by which $9C becomes the row of the hand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32C86, $C32D21)
MenuSpellOnAll:
    stz.b menu_shared_flag_1
    lda.b #$01
    sta.b menu_slide_speed
    jsr.w MenuCasterReady
    tdc
.L1:
    pha
    asl a
    tax
    ldy.b menu_member_records,x
    beq .L2
    jsr.w MenuSpellWouldHelp
    bcc .L2
    lda.w menu_send_first_to,y
    sta.b menu_digits+1
    lda.w menu_send_first_to+1,y
    sta.b menu_digits+4
    jsr.w MenuSpellDo
    jsr.w MenuCasterReady
    lda.b menu_shared_flag_1
    bne .L2
    jsr.w MenuEffectC5
    jsr.w MenuCasterPay
    inc.b menu_shared_flag_1
.L2:
    tdc
    pla
    inc a
    cmp.b #$04
    bne .L1
    lda.b menu_shared_flag_1
    bne .L3
    jsr.w MenuSoundWrong
    jsr.w MenuFlickerStart
.L3:
    jmp.w MenuSpellDone

; @routine C3:2CCC MenuCasterReady
; WHAT IT DOES: Gives the battle program's routine what it needs to know of the caster.
; HOW: His magic power goes from $11A0 to $11AE, his level to $11AF.
; WAITS: no.
; Entry: the caster at $28. Exit: A's high byte is 0, the low one his level.
    %at($C32CCC, $C32D67)
MenuCasterReady:
    jsr.w MenuCasterGear
    lda.w worn_magic_power
    sta.w attack_stat
    jsr.w MenuCasterRecord
    lda.w menu_buttons_new,y
    sta.w attack_level
    rts

; @routine C3:2CDF MenuCasterGear
; WHAT IT DOES: Has the battle program work out the caster's figures with all he wears.
; HOW: The character's number is in the list at $69.
; WAITS: no.
; Entry: the caster at $28. Exit: nothing.
    %at($C32CDF, $C32D7A)
MenuCasterGear:
    tdc
    lda.b menu_chosen_number
    tax
    lda.b menu_party_members,x
    jsl BattleDoorEquipmentStats
    rts

; @routine C3:2CEA MenuCasterPay
; WHAT IT DOES: Takes the spell's price off the caster's magic points.
; HOW: The price comes from the spell's record, with what he wears worked in.
; WAITS: no.
; Entry: the caster at $28, the spell's place in the list at $99. Exit: A is the magic points left.
    %at($C32CEA, $C32D85)
MenuCasterPay:
    jsr.w MenuSpellChosen
    jsr.w MenuAttackCost
    stx.b menu_scratch_address_1
    jsr.w MenuCasterRecord
    rep #$20
    lda.w menu_buttons_before+1,y
    sec
    sbc.b menu_scratch_address_1
    sta.w menu_buttons_before+1,y
    sep #$20
    rts

; @routine C3:2D03 MenuCasterRecord
; WHAT IT DOES: Finds the record of the caster.
; HOW: The word list at $6D, by the member at $28.
; WAITS: no.
; Entry: nothing. Exit: A is twice the member, Y the record.
    %at($C32D03, $C32D9E)
MenuCasterRecord:
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    ldy.b menu_member_records,x
    rts

; @routine C3:2D0B MenuTargetRecord
; WHAT IT DOES: Finds the record of the member under the hand.
; HOW: The word list at $6D, by the member at $4B.
; WAITS: no.
; Entry: nothing. Exit: Y is the record.
    %at($C32D0B, $C32DA6)
MenuTargetRecord:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    ldy.b menu_member_records,x
    rts

; @routine C3:2D13 MenuSpellChosen
; WHAT IT DOES: Tells which spell was picked.
; HOW: The list at $9D89, by the place kept at $99.
; WAITS: no.
; Entry: nothing. Exit: A is the spell, its high byte 0.
    %at($C32D13, $C32DAE)
MenuSpellChosen:
    tdc
    lda.b menu_screen_value_1
    tax
    lda.l menu_list_entries,x
    rts

; @routine C3:2D1C MenuStepMagicBack
; WHAT IT DOES: Step $3C: opens the list of spells again after a spell was cast or given up.
; HOW: Draws the skills screen, starts its hand and the list's arrow, and puts the hand and the
; list's first row back from $8E and $90. Step $1A follows the fade in.
; WAITS: vertical blanks, to send the screen.
; Entry: nothing. Exit: nothing.
    %at($C32D1C, $C32DB7)
MenuStepMagicBack:
    jsr.w MenuScreenOff
    jsr.w MenuWindowMaskStop
    lda.b #$42
    trb.b menu_mode_flags
    stz.b menu_list_first_row
    stz.b menu_list_map_row
    jsr.w MenuSkillsLineTables
    jsr.w MenuSkillsDraw
    jsr.w MenuHandTaskStart
    jsr.w MenuMagicScrollBar
    jsr.w MenuMagicHandLayout
    lda.b menu_list_place_kept
    sta.b menu_hand_column
    ldy.b menu_list_place_kept
    sty.b menu_hand_list_column
    lda.b menu_list_first_row_kept
    sta.b menu_list_first_row
    lda.b menu_list_first_row
    sta.b menu_scratch_byte_1
    lda.b menu_hand_list_row
    sec
    sbc.b menu_scratch_byte_1
    sta.b menu_hand_row
    jsr.w MenuMagicHandPlace
if !JP == 0
    jsr.w MenuMagicListTwoColumns
else
    jsr.w MenuMagicListThreeColumns
endif
    jsr.w MenuMagicCostNow
    jsr.w MenuSendLayer3
    jsr.w MenuWaitVblank
    ldy.b zero_word
    sty.b menu_layer1_across
    jsr.w MenuDescriptionReady
    lda.b #$10
    tsb.b menu_mode_flags
    jsr.w MenuAskLayer1
    lda.b #$1A
    sta.b menu_step_next
    lda.b #$01
    sta.b menu_step
    jmp.w MenuScreenOn

; @routine C3:2D78 MenuStepSpellOnAll
; WHAT IT DOES: Step $3D: a spell is cast on all four members. L, R, left and right go back to
; one; B goes back to the list of spells.
; HOW: Four hands stand beside the members meanwhile; going back ends them and starts the one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32D78, $C32E13)
MenuStepSpellOnAll:
    lda.b menu_buttons_new
    bit.b #$10
    bne .L1
    lda.b menu_buttons_new
    bit.b #$20
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$01
    bne .L1
    lda.b menu_buttons_new+1
    bit.b #$02
    beq .L2
.L1:
    jsr.w MenuSoundHand
    jsr.w MenuAllHandsToOne
    lda.b #$3B
    sta.b menu_step
    rts
.L2:
    lda.b menu_buttons_new
    bit.b #$80
    beq .L3
    jmp.w MenuSpellOnAll
.L3:
    lda.b menu_buttons_new+1
    bit.b #$80
    beq .L4
    jsr.w MenuSoundHandAlways
    jsr.w MenuAllHandsToOne
    lda.b #$3C
    sta.b menu_step_next
    stz.b menu_step
.L4:
    rts

; @routine C3:2DB7 MenuAllHandsToOne
; WHAT IT DOES: Changes from four hands beside the members to one.
; HOW: Starts the hand and the task that places it, runs all tasks once, puts the row back from
; $5F, and ends the four by clearing bit 3 of $46.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C32DB7, $C32E52)
MenuAllHandsToOne:
    jsr.w MenuMemberPlaces
    jsr.w MenuHandTaskStart
    lda.b #$00
    ldy.w #lo16(MenuMemberHandTask)
    jsr.w MenuTaskStart
    jsr.w MenuTasksRun
    lda.b menu_row_kept
    sta.b menu_hand_row
    lda.b #$08
    trb.b menu_hands_shown
    rts
