; Battle animations: what the script does to the battlers themselves.

; @routine C1:CB71 BattleGfxAnimShowTargetEnemy
; WHAT IT DOES: Script command: shows or hides the enemy the slot is aimed at.
; HOW: Bit 0 of the parameter says which; it goes to the enemy's bit in $6191. For a
; party member nothing is done and the parameter is not stepped over.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1CB71, $C1CB22)
BattleGfxAnimShowTargetEnemy:
    ldx.w animation_slot
    lda.w slot_target,x
    bpl .L2
    and.b #$0F
    sec
    sbc.b #$04
    tax
    lda.l number_bits,x
    sta.b display_scratch_1
    ldx.b anim_script_at
    inx
    stx.b anim_script_at
    lda.b [anim_script_at]
    and.b #$01
    beq .L1
    lda.w enemies_not_hidden
    ora.b display_scratch_1
    sta.w enemies_not_hidden
    bra .L2
.L1:
    lda.b display_scratch_1
    eor.b #$FF
    sta.b display_scratch_1
    lda.w enemies_not_hidden
    and.b display_scratch_1
    sta.w enemies_not_hidden
.L2:
    rts

; @routine C1:CBB3 BattleGfxAnimOwnerBehind
; WHAT IT DOES: Script command: draws the slot's owner, and whoever comes after him in
; the drawing order, behind the animation.
; HOW: Everybody gets the usual priority first.
; WAITS: no.
; Entry: nothing. Exit: the owner; nobody uses the low byte.
    %at($C1CBB3, $C1CB64)
BattleGfxAnimOwnerBehind:
    jsr.w BattleGfxFiguresOver
    ldx.w animation_slot
    lda.w slot_owner,x
    bra BattleGfxAnimSetBehind

; @routine C1:CBBE BattleGfxAnimTargetBehind
; WHAT IT DOES: Script command: draws the slot's target, and whoever comes after it in
; the drawing order, behind the animation.
; HOW: Everybody gets the usual priority first.
; WAITS: no.
; Entry: nothing. Exit: the target; nobody uses the low byte.
    %at($C1CBBE, $C1CB6F)
BattleGfxAnimTargetBehind:
    jsr.w BattleGfxFiguresOver
    ldx.w animation_slot
    lda.w slot_target,x

; @routine C1:CBC7 BattleGfxAnimSetBehind
; WHAT IT DOES: Draws a battler, and whoever comes after it in the drawing order, behind
; the animation.
; HOW: Passes it on to C1:C3F7.
; WAITS: no.
; Entry: battler: high byte 0. Exit: nothing.
    %at($C1CBC7, $C1CB78)
BattleGfxAnimSetBehind:
    jsr.w BattleGfxFiguresFromUnder
    ldx.w animation_slot
    rts

; @routine C1:CC3C BattleGfxAnimToggleOwnerStates
; WHAT IT DOES: Script command: turns states of the slot's owner over and draws him anew
; for them.
; HOW: Four parameters are flipped into the four state bytes of his record. For an enemy
; only the script is moved on.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as the drawing routine leaves it, or the enemy.
    %at($C1CC3C, $C1CBED)
BattleGfxAnimToggleOwnerStates:
    ldx.w animation_slot
    lda.w slot_owner,x
    bmi .L2
    and.b #$03
    pha
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ldy.w #$0001
.L1:
    lda.b [anim_script_at],y
    sta.w battle_clock+1,y
    iny
    cpy.w #$0005
    bne .L1
    lda.w member_roulette_barred,x
    eor.b display_scratch_1
    sta.w member_roulette_barred,x
    lda.w party_display_records+16,x
    eor.b display_scratch_1+1
    sta.w party_display_records+16,x
    lda.w party_display_records+17,x
    eor.b display_scratch_2
    sta.w party_display_records+17,x
    lda.w party_display_records+18,x
    eor.b display_scratch_2+1
    sta.w party_display_records+18,x
    pla
    sta.w status_picture_turn
    ldx.w animation_slot
    phx
    jsr.w BattleGfxShowStatusPicture
    plx
.L2:
    ldy.b anim_script_at
    iny
    iny
    iny
    iny
    sty.b anim_script_at
    rts

; @routine C1:CDC1 BattleGfxAnimToggleRow
; WHAT IT DOES: Script command: puts the party member the slot is aimed at into the other
; row and has him stand.
; HOW: Flips bit 0 of $2EC5 and zeroes $61C0. Enemies are left alone.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0, or the enemy.
    %at($C1CDC1, $C1CD72)
BattleGfxAnimToggleRow:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w member_row,y
    eor.b #$01
    sta.w member_row,y
    tdc
    sta.w member_asked_pose_row,y
.L1:
    rts

; @routine C1:CDDC BattleGfxAnimWalkToRow
; WHAT IT DOES: Script command: a step of the party member the slot is aimed at toward
; the row he changes to.
; HOW: The step, two pixels one way or the other, is in a table for each kind of
; formation and member, C2:A86F while bit 0 of $2EC5 is clear and C2:A87F while it is
; set. $61C0 at 4 has him walk. Enemies are left alone.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0, or the enemy.
    %at($C1CDDC, $C1CD8D)
BattleGfxAnimWalkToRow:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L4
    and.b #$03
    sta.b display_scratch_1
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    stz.b display_scratch_1+1
    lda.w battle_formation_kind
    asl a
    asl a
    clc
    adc.b display_scratch_1
    tax
    lda.w member_row,y
    eor.b #$01
    and.b #$01
    beq .L1
    lda.l row_steps_back,x
    bra .L2
.L1:
    lda.l row_steps_front,x
.L2:
    sta.b display_scratch_1
    bpl .L3
    dec.b display_scratch_1+1
.L3:
    lda.b #$04
    sta.w member_asked_pose_row,y
    rep #$20
    lda.w member_ground_x,y
    clc
    adc.b display_scratch_1
    sta.w member_ground_x,y
    tdc
    sep #$20
.L4:
    rts

; @routine C1:CE5F BattleGfxAnimMirrorBattlers
; WHAT IT DOES: Script command: has the slot's owner and target drawn a second time below
; themselves, or ends that.
; HOW: The parameter 0 sets their bits in $619C and $619D, anything else clears both
; bytes.
; WAITS: no.
; Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: nothing.
    %at($C1CE5F, $C1CE10)
BattleGfxAnimMirrorBattlers:
    lda.b [anim_script_at],y
    beq .L1
    stz.w members_reflected
    stz.w enemies_reflected
    bra .L2
.L1:
    ldx.w animation_slot
    lda.w slot_owner,x
    jsr.w BattleGfxAnimMirrorBattler
    ldx.w animation_slot
    lda.w slot_target,x
    jsr.w BattleGfxAnimMirrorBattler
.L2:
    jmp.w BattleGfxAnimSkipOne

; @routine C1:CE80 BattleGfxAnimMirrorBattler
; WHAT IT DOES: Marks one battler to be drawn a second time.
; HOW: Its bit alone goes to $619C for the party, to $619D for the enemies, so the second
; of two on one side takes the first one's place.
; WAITS: no.
; Entry: battler: high byte 0; enemy: whether its top bit is set. Exit: nothing.
    %at($C1CE80, $C1CE31)
BattleGfxAnimMirrorBattler:
    bmi .L1
    and.b #$03
    jsr.w BattleGfxBitOfNumber
    sta.w members_reflected
    rts
.L1:
    and.b #$7F
    sec
    sbc.b #$04
    jsr.w BattleGfxBitOfNumber
    sta.w enemies_reflected
    rts

; @routine C1:CF67 BattleGfxAnimClearPartyTurns
; WHAT IT DOES: Script command: zeroes the party's four bytes at $61AE.
; HOW: Four stores.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CF67, $C1CF18)
BattleGfxAnimClearPartyTurns:
    stz.w member_stepped_out
    stz.w member_stepped_out+1
    stz.w member_stepped_out+2
    stz.w member_stepped_out+3
    rts

; @routine C1:CF8A BattleGfxAnimRemoveTargetEnemy
; WHAT IT DOES: Script command: takes the enemy the slot is aimed at off the screen.
; HOW: Clears its bit in $E9E6, one of the masks an enemy is drawn by. A party member is
; left alone.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1CF8A, $C1CF3B)
BattleGfxAnimRemoveTargetEnemy:
    ldx.w animation_slot
    lda.w slot_target,x
    bpl .L1
    and.b #$7F
    sec
    sbc.b #$04
    jsr.w BattleGfxBitOfNumber
    eor.b #$FF
    sta.b display_scratch_10
    lda.w enemies_not_vanished
    and.b display_scratch_10
    sta.w enemies_not_vanished
.L1:
    rts

; @routine C1:D187 BattleGfxAnimRestoreTargetColours
; WHAT IT DOES: Script command: gives the slot's target its own palette back.
; HOW: Copies the sprite attributes kept at $616E when the animation began: four for the
; party, then the enemies'.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D187, $C1D138)
BattleGfxAnimRestoreTargetColours:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    tax
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w battler_palettes_kept,x
    sta.w member_palette,y
    bra .L2
.L1:
    and.b #$0F
    tax
    sec
    sbc.b #$04
    asl a
    tay
    lda.w battler_palettes_kept,x
    sta.w enemy_sprite_flags,y
.L2:
    rts

; @routine C1:D1AD BattleGfxAnimRecolourTarget
; WHAT IT DOES: Script command: draws the slot's target in the fourth sprite palette, the
; animation's.
; HOW: Puts 3 into the palette bits of its sprite attributes.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D1AD, $C1D15E)
BattleGfxAnimRecolourTarget:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    tax
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w member_palette,y
    and.b #$F1
    ora.b #$06
    sta.w member_palette,y
    bra .L2
.L1:
    and.b #$0F
    tax
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_sprite_flags,y
    and.b #$F1
    ora.b #$06
    sta.w enemy_sprite_flags,y
.L2:
    rts

; @routine C1:D264 BattleGfxAnimEnemyColoursDown
; WHAT IT DOES: Script command: draws the six enemies with palettes five lower.
; HOW: Takes 5 from the palette bits of their sprite attributes.
; WAITS: no.
; Entry: nothing. Exit: the last enemy's attributes.
    %at($C1D264, $C1D215)
BattleGfxAnimEnemyColoursDown:
    tdc
    tax
.L1:
    lda.w enemy_sprite_flags,x
    sec
    sbc.b #$0A
    sta.w enemy_sprite_flags,x
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:D277 BattleGfxAnimEnemyColoursUp
; WHAT IT DOES: Script command: draws the six enemies with palettes five higher.
; HOW: Adds 5 to the palette bits of their sprite attributes.
; WAITS: no.
; Entry: nothing. Exit: the last enemy's attributes.
    %at($C1D277, $C1D228)
BattleGfxAnimEnemyColoursUp:
    tdc
    tax
.L1:
    lda.w enemy_sprite_flags,x
    clc
    adc.b #$0A
    sta.w enemy_sprite_flags,x
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts

; @routine C1:D459 BattleGfxAnimSetPartyPriority
; WHAT IT DOES: Script command: sets how far in front the party's four figures are drawn.
; HOW: The parameter takes the place of the two priority bits; it holds them where the
; attributes have them.
; WAITS: no.
; Entry: arg: 1, the parameter's place. Exit: nothing.
    %at($C1D459, $C1D40A)
BattleGfxAnimSetPartyPriority:
    lda.b [anim_script_at],y
    sta.b display_scratch_1
    lda.w member_priority
    and.b #$CF
    ora.b display_scratch_1
    sta.w member_priority
    lda.w member_1_priority
    and.b #$CF
    ora.b display_scratch_1
    sta.w member_1_priority
    lda.w member_2_priority
    and.b #$CF
    ora.b display_scratch_1
    sta.w member_2_priority
    lda.w member_3_priority
    and.b #$CF
    ora.b display_scratch_1
    sta.w member_3_priority
    jmp.w BattleGfxAnimSkipOne

; @routine C1:D6BA BattleGfxAnimSetTargetVanished
; WHAT IT DOES: Script command: sets bit 4 of the first state byte of the party member
; the slot is aimed at, and draws him anew.
; HOW: The drawing routine shows the figure's other form for that bit. Enemies are left
; alone.
; WAITS: no.
; Entry: acc: high byte 0. Exit: A as the drawing routine leaves it, or the enemy.
    %at($C1D6BA, $C1D66B)
BattleGfxAnimSetTargetVanished:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    and.b #$03
    sta.b display_scratch_1
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_roulette_barred,x
    ora.b #$10
    sta.w member_roulette_barred,x
    lda.b display_scratch_1
    sta.w status_picture_turn
    ldx.w animation_slot
    phx
    jsr.w BattleGfxShowStatusPicture
    plx
.L1:
    rts

; @routine C1:D6E2 BattleGfxAnimToggleImp
; WHAT IT DOES: Script command: turns the slot's target into an imp, or back.
; HOW: Party: bit 5 of the first state byte is flipped and the figure drawn anew.
; Enemies: the flag at $62C2 is flipped, all enemies' pictures are built again and sent
; to video memory.
; WAITS: as long as the pictures take to send.
; Entry: acc: high byte 0. Exit: A as the drawing or sending routine leaves it.
    %at($C1D6E2, $C1D693)
BattleGfxAnimToggleImp:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    and.b #$03
    sta.b display_scratch_1
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_roulette_barred,x
    eor.b #$20
    sta.w member_roulette_barred,x
    lda.b display_scratch_1
    sta.w status_picture_turn
    ldx.w animation_slot
    phx
    jsr.w BattleGfxShowStatusPicture
    plx
    rts
.L1:
    and.b #$7F
    sec
    sbc.b #$04
    tay
    lda.w enemy_changed,y
    eor.b #$01
    sta.w enemy_changed,y
    ldx.w animation_slot
    phx
    jsr.w BattleGfxDrawFormation
    jsr.w BattleGfxSendFormation
    plx
    rts

; @routine C1:D79A BattleGfxAnimKeepEnemyPlace
; WHAT IT DOES: Script command: begins the leap of an enemy that owns the slot, by keeping
; the place it starts from.
; HOW: Its left and upper edge go to the slot's $64E8 and $64EA, and its leap at $80AB and
; $80B7 is zeroed. For a party member nothing is done.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0, or the party member.
    %at($C1D79A, $C1D74B)
BattleGfxAnimKeepEnemyPlace:
    ldx.w animation_slot
    lda.w slot_owner,x
    bpl .L1
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    rep #$20
    lda.w enemy_left_x,y
    sta.w slot_wave_angle,x
    lda.w enemy_top_y,y
    sta.w slot_leap_start_y,x
    tdc
    sta.w enemy_leap_down,y
    sta.w enemy_leap_across,y
    sep #$20
.L1:
    rts

; @routine C1:D876 BattleGfxAnimSortByLine
; WHAT IT DOES: Script command: draws the battlers that stand above the slot's picture
; behind it, the others in front.
; HOW: Everybody is put in front; then whoever has his feet no lower than 70 lines below
; the slot's picture is put behind. $24 holds that line.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C1D876, $C1D827)
BattleGfxAnimSortByLine:
    lda.b #$30
    sta.w member_priority
    sta.w member_1_priority
    sta.w member_2_priority
    sta.w member_3_priority
    lda.b #$31
    sta.w enemy_layer
    sta.w enemy_sprite_flags+3
    sta.w enemy_sprite_flags+5
    sta.w enemy_sprite_flags+7
    sta.w enemy_sprite_flags+9
    sta.w enemy_sprite_flags+11
    ldx.w animation_slot
    rep #$20
    lda.w slot_y,x
    clc
    adc.w slot_offset_y,x
    clc
    adc.w #$0046
    sta.b display_scratch_11
    tdc
    tax
    tay
.L1:
    lda.b display_scratch_11
    cmp.w member_feet_y,y
    bcc .L2
    sep #$20
    lda.b #$20
    sta.w member_priority,x
    tdc
    rep #$20
.L2:
    txa
    clc
    adc.w #$0020
    tax
    iny
    iny
    cpy.w #$0008
    bne .L1
    tdc
    tay
.L3:
    lda.b display_scratch_11
    cmp.w enemy_feet_y,y
    bcc .L4
    sep #$20
    lda.b #$21
    sta.w enemy_layer,y
    rep #$20
.L4:
    iny
    iny
    cpy.w #$000C
    bne .L3
    tdc
    sep #$20
    rts

; @routine C1:D97E BattleGfxAnimKeepOwnerFacing
; WHAT IT DOES: Script command: keeps the way the slot's owner stands, for C1:D992 to put
; back.
; HOW: His $61BE goes to $60B2 and his $7B10 to $60B1. For slots of party members.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D97E, $C1D92F)
BattleGfxAnimKeepOwnerFacing:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.w member_flips,y
    sta.w kept_owner_facing
    lda.w slot_owner,x
    tay
    lda.w member_facing_right,y
    sta.w kept_owner_mirrored
    rts

; @routine C1:D992 BattleGfxAnimRestoreOwnerFacing
; WHAT IT DOES: Script command: has the slot's owner stand as he did when C1:D97E was
; done.
; HOW: $60B2 goes to his $61BE and $60B1 to his $7B10.
; WAITS: no.
; Entry: acc: high byte 0. Exit: nothing.
    %at($C1D992, $C1D943)
BattleGfxAnimRestoreOwnerFacing:
    jsr.w BattleGfxAnimFindOwnerRecord
    lda.w kept_owner_facing
    sta.w member_flips,y
    lda.w slot_owner,x
    tay
    lda.w kept_owner_mirrored
    sta.w member_facing_right,y
    rts

; @routine C1:DAF6 BattleGfxAnimSetGlow
; WHAT IT DOES: Script command: chooses the row of pictures that plays around a party
; member.
; HOW: The first parameter goes to his byte at $64CC. The third says who: from $80 on it
; is himself, by its low two bits; else the second says the slot's owner for 0 and the
; target for anything else, and enemies are left out.
; WAITS: no.
; Entry: acc: high byte 0. Exit: the slot.
    %at($C1DAF6, $C1DAA7)
BattleGfxAnimSetGlow:
    ldx.w animation_slot
    ldy.w #$0002
    lda.b [anim_script_at],y
    bmi .L2
    dey
    lda.b [anim_script_at],y
    beq .L1
    lda.w slot_target,x
    bmi .L3
    bra .L2
.L1:
    lda.w slot_owner,x
    bmi .L3
.L2:
    and.b #$03
    tay
    lda.b [anim_script_at]
    sta.w armour_walk,y
.L3:
    ldy.b anim_script_at
    iny
    iny
    sty.b anim_script_at
    rts
