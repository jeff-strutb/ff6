; Battle animations: moving a figure itself step by step.

; @routine C1:F489 BattleGfxAnimStepTarget
; WHAT IT DOES: Script command: moves the figure the slot is aimed at a step.
; HOW: The place the slot is bound for goes along.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F489, $C1F424)
BattleGfxAnimStepTarget:
    lda.b [anim_script_at]
    sta.b display_scratch_2
    and.b #$1F
    inc a
    sta.b display_scratch_1
    stz.b display_scratch_1+1
    lda.b #$04
    sta.w step_end_offset
    stz.w step_end_offset+1
    ldx.w animation_slot
    lda.w slot_target,x
    bra BattleGfxAnimBattlerTakesStep

; @routine C1:F4A4 BattleGfxAnimStepOwner
; WHAT IT DOES: Script command: moves the figure the slot belongs to a step.
; HOW: Takes the parameter apart into $12 and $10 and runs on.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F4A4, $C1F43F)
BattleGfxAnimStepOwner:
    lda.b [anim_script_at]
    sta.b display_scratch_2
    and.b #$1F
    inc a
    sta.b display_scratch_1
    stz.b display_scratch_1+1

; @routine C1:F4AF BattleGfxAnimOwnerTakesStep
; WHAT IT DOES: Moves the figure the slot belongs to by the step at $12.
; HOW: The place the slot starts from goes along.
; WAITS: no.
; Entry: acc: high byte 0; the direction at $12, the distance at $10. Exit: 0 and the slot.
    %at($C1F4AF, $C1F44A)
BattleGfxAnimOwnerTakesStep:
    stz.w step_end_offset
    stz.w step_end_offset+1
    ldx.w animation_slot
    lda.w slot_owner,x

; @routine C1:F4BB BattleGfxAnimBattlerTakesStep
; WHAT IT DOES: Moves a member or an enemy by the step at $12.
; HOW: The direction picks one of eight routines out of four tables: for members and for
; enemies, each for the slot's pictures as drawn and mirrored.
; WAITS: no.
; Entry: figure: his number, high byte 0; slot: the slot; enemy: whether the number has
; its top bit set. Exit: 0 and the slot.
    %at($C1F4BB, $C1F456)
BattleGfxAnimBattlerTakesStep:
    bmi .L2
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w slot_facing,x
    beq .L1
    lda.b display_scratch_2
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jsr.w (BattleGfxAnimMemberMirrorTable,x)
    ldx.w animation_slot
    rts
.L1:
    lda.b display_scratch_2
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jsr.w (BattleGfxAnimMemberStepTable,x)
    ldx.w animation_slot
    rts
.L2:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w slot_facing,x
    beq .L3
    lda.b display_scratch_2
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jsr.w (BattleGfxAnimEnemyMirrorTable,x)
    ldx.w animation_slot
    rts
.L3:
    lda.b display_scratch_2
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jsr.w (BattleGfxAnimEnemyStepTable,x)
    ldx.w animation_slot
    rts

; @routine C1:F554 BattleGfxAnimEnemyDownLeft
; WHAT IT DOES: Moves an enemy down and to the left.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F554, $C1F4EF)
BattleGfxAnimEnemyDownLeft:
    rep #$20
    lda.w enemy_left_x,y
    sec
    sbc.b display_scratch_1
    sta.w enemy_left_x,y
    lda.w enemy_top_y,y
    clc
    adc.b display_scratch_1
    sta.w enemy_top_y,y

; @routine C1:F568 BattleGfxAnimEndDownLeft
; WHAT IT DOES: Moves the slot's starting place or goal down and to the left.
; HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F568, $C1F503)
BattleGfxAnimEndDownLeft:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_x,y
    sec
    sbc.b display_scratch_1
    sta.w slot_start_x,y
    lda.w slot_start_y,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_y,y
    tdc
    sep #$20
    rts

; @routine C1:F586 BattleGfxAnimEnemyDown
; WHAT IT DOES: Moves an enemy down.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F586, $C1F521)
BattleGfxAnimEnemyDown:
    rep #$20
    lda.w enemy_top_y,y
    clc
    adc.b display_scratch_1
    sta.w enemy_top_y,y

; @routine C1:F591 BattleGfxAnimEndDown
; WHAT IT DOES: Moves the slot's starting place or goal down.
; HOW: Changes the word at $6F80, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F591, $C1F52C)
BattleGfxAnimEndDown:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_y,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_y,y
    tdc
    sep #$20
    rts

; @routine C1:F5A6 BattleGfxAnimEnemyDownRight
; WHAT IT DOES: Moves an enemy down and to the right.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F5A6, $C1F541)
BattleGfxAnimEnemyDownRight:
    rep #$20
    lda.w enemy_left_x,y
    clc
    adc.b display_scratch_1
    sta.w enemy_left_x,y
    lda.w enemy_top_y,y
    clc
    adc.b display_scratch_1
    sta.w enemy_top_y,y

; @routine C1:F5BA BattleGfxAnimEndDownRight
; WHAT IT DOES: Moves the slot's starting place or goal down and to the right.
; HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F5BA, $C1F555)
BattleGfxAnimEndDownRight:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_x,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_x,y
    lda.w slot_start_y,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_y,y
    tdc
    sep #$20
    rts

; @routine C1:F5D8 BattleGfxAnimEnemyLeft
; WHAT IT DOES: Moves an enemy to the left.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F5D8, $C1F573)
BattleGfxAnimEnemyLeft:
    rep #$20
    lda.w enemy_left_x,y
    sec
    sbc.b display_scratch_1
    sta.w enemy_left_x,y

; @routine C1:F5E3 BattleGfxAnimEndLeft
; WHAT IT DOES: Moves the slot's starting place or goal to the left.
; HOW: Changes the word at $6F7E, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F5E3, $C1F57E)
BattleGfxAnimEndLeft:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_x,y
    sec
    sbc.b display_scratch_1
    sta.w slot_start_x,y
    tdc
    sep #$20
    rts

; @routine C1:F5F8 BattleGfxAnimEnemyRight
; WHAT IT DOES: Moves an enemy to the right.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F5F8, $C1F593)
BattleGfxAnimEnemyRight:
    rep #$20
    lda.w enemy_left_x,y
    clc
    adc.b display_scratch_1
    sta.w enemy_left_x,y

; @routine C1:F603 BattleGfxAnimEndRight
; WHAT IT DOES: Moves the slot's starting place or goal to the right.
; HOW: Changes the word at $6F7E, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F603, $C1F59E)
BattleGfxAnimEndRight:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_x,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_x,y
    tdc
    sep #$20
    rts

; @routine C1:F618 BattleGfxAnimEnemyUpLeft
; WHAT IT DOES: Moves an enemy up and to the left.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F618, $C1F5B3)
BattleGfxAnimEnemyUpLeft:
    rep #$20
    lda.w enemy_left_x,y
    sec
    sbc.b display_scratch_1
    sta.w enemy_left_x,y
    lda.w enemy_top_y,y
    sec
    sbc.b display_scratch_1
    sta.w enemy_top_y,y

; @routine C1:F62C BattleGfxAnimEndUpLeft
; WHAT IT DOES: Moves the slot's starting place or goal up and to the left.
; HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F62C, $C1F5C7)
BattleGfxAnimEndUpLeft:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_x,y
    sec
    sbc.b display_scratch_1
    sta.w slot_start_x,y
    lda.w slot_start_y,y
    sec
    sbc.b display_scratch_1
    sta.w slot_start_y,y
    tdc
    sep #$20
    rts

; @routine C1:F64A BattleGfxAnimEnemyUp
; WHAT IT DOES: Moves an enemy up.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F64A, $C1F5E5)
BattleGfxAnimEnemyUp:
    rep #$20
    lda.w enemy_top_y,y
    sec
    sbc.b display_scratch_1
    sta.w enemy_top_y,y

; @routine C1:F655 BattleGfxAnimEndUp
; WHAT IT DOES: Moves the slot's starting place or goal up.
; HOW: Changes the word at $6F80, or four bytes on, by the word at $10.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F655, $C1F5F0)
BattleGfxAnimEndUp:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_y,y
    sec
    sbc.b display_scratch_1
    sta.w slot_start_y,y
    tdc
    sep #$20
    rts

; @routine C1:F66A BattleGfxAnimEnemyUpRight
; WHAT IT DOES: Moves an enemy up and to the right.
; HOW: Changes his place by the word at $10 and runs on to the slot's.
; WAITS: no.
; Entry: enemy: twice his number; the distance at $10. Exit: 0.
    %at($C1F66A, $C1F605)
BattleGfxAnimEnemyUpRight:
    rep #$20
    lda.w enemy_left_x,y
    clc
    adc.b display_scratch_1
    sta.w enemy_left_x,y
    lda.w enemy_top_y,y
    sec
    sbc.b display_scratch_1
    sta.w enemy_top_y,y

; @routine C1:F67E BattleGfxAnimEndUpRight
; WHAT IT DOES: Should move the slot's starting place or goal up and to the right, but
; moves it down and to the right.
; HOW: Changes the words at $6F7E and $6F80, or four bytes on, by the word at $10. An
; original bug: the second is added where the figure's own place is lessened, so the
; slot's place parts from the figure by twice the distance.
; WAITS: no.
; Entry: the distance at $10, 0 or 4 at $64DC. Exit: 0.
    %at($C1F67E, $C1F619)
BattleGfxAnimEndUpRight:
    lda.w animation_slot
    clc
    adc.w step_end_offset
    tay
    lda.w slot_start_x,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_x,y
    lda.w slot_start_y,y
    clc
    adc.b display_scratch_1
    sta.w slot_start_y,y
    tdc
    sep #$20
    rts

; @routine C1:F69C BattleGfxAnimMemberDownLeft
; WHAT IT DOES: Moves a party member down and to the left.
; HOW: Changes his shifts by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F69C, $C1F637)
BattleGfxAnimMemberDownLeft:
    rep #$20
    lda.w member_shift_x_b,y
    sec
    sbc.b display_scratch_1
    sta.w member_shift_x_b,y
    lda.w member_leap_y,y
    clc
    adc.b display_scratch_1
    sta.w member_leap_y,y
    jmp.w BattleGfxAnimEndDownLeft

; @routine C1:F6B3 BattleGfxAnimMemberDown
; WHAT IT DOES: Moves a party member down.
; HOW: Changes his shift by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F6B3, $C1F64E)
BattleGfxAnimMemberDown:
    rep #$20
    lda.w member_leap_y,y
    clc
    adc.b display_scratch_1
    sta.w member_leap_y,y
    jmp.w BattleGfxAnimEndDown

; @routine C1:F6C1 BattleGfxAnimMemberDownRight
; WHAT IT DOES: Moves a party member down and to the right.
; HOW: Changes his shifts by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F6C1, $C1F65C)
BattleGfxAnimMemberDownRight:
    rep #$20
    lda.w member_shift_x_b,y
    clc
    adc.b display_scratch_1
    sta.w member_shift_x_b,y
    lda.w member_leap_y,y
    clc
    adc.b display_scratch_1
    sta.w member_leap_y,y
    jmp.w BattleGfxAnimEndDownRight

; @routine C1:F6D8 BattleGfxAnimMemberLeft
; WHAT IT DOES: Moves a party member to the left.
; HOW: Changes his shift by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F6D8, $C1F673)
BattleGfxAnimMemberLeft:
    rep #$20
    lda.w member_shift_x_b,y
    sec
    sbc.b display_scratch_1
    sta.w member_shift_x_b,y
    jmp.w BattleGfxAnimEndLeft

; @routine C1:F6E6 BattleGfxAnimMemberRight
; WHAT IT DOES: Moves a party member to the right.
; HOW: Changes his shift by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F6E6, $C1F681)
BattleGfxAnimMemberRight:
    rep #$20
    lda.w member_shift_x_b,y
    clc
    adc.b display_scratch_1
    sta.w member_shift_x_b,y
    jmp.w BattleGfxAnimEndRight

; @routine C1:F6F4 BattleGfxAnimMemberUpLeft
; WHAT IT DOES: Moves a party member up and to the left.
; HOW: Changes his shifts by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F6F4, $C1F68F)
BattleGfxAnimMemberUpLeft:
    rep #$20
    lda.w member_shift_x_b,y
    sec
    sbc.b display_scratch_1
    sta.w member_shift_x_b,y
    lda.w member_leap_y,y
    sec
    sbc.b display_scratch_1
    sta.w member_leap_y,y
    jmp.w BattleGfxAnimEndUpLeft

; @routine C1:F70B BattleGfxAnimMemberUp
; WHAT IT DOES: Moves a party member up.
; HOW: Changes his shift by the word at $10, then the slot's place.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F70B, $C1F6A6)
BattleGfxAnimMemberUp:
    rep #$20
    lda.w member_leap_y,y
    sec
    sbc.b display_scratch_1
    sta.w member_leap_y,y
    jmp.w BattleGfxAnimEndUp

; @routine C1:F719 BattleGfxAnimMemberUpRight
; WHAT IT DOES: Moves a party member up and to the right.
; HOW: Changes his shifts by the word at $10, then the slot's place, which goes down
; instead of up.
; WAITS: no.
; Entry: record: offset of his record; the distance at $10. Exit: 0.
    %at($C1F719, $C1F6B4)
BattleGfxAnimMemberUpRight:
    rep #$20
    lda.w member_shift_x_b,y
    clc
    adc.b display_scratch_1
    sta.w member_shift_x_b,y
    lda.w member_leap_y,y
    sec
    sbc.b display_scratch_1
    sta.w member_leap_y,y
    jmp.w BattleGfxAnimEndUpRight

; @routine C1:F730 BattleGfxAnimHopForward
; WHAT IT DOES: Script command: one of the eight steps of the hop by which a party member
; comes forward for his action.
; HOW: Only for a member whose count at $61AE is 1. Each step goes 3 to the left and, by
; two tables of eight, up 3, 3, 2, 1, 0 and down 2, 3, 4. A slot whose number has any of
; bits 4 to 6 moves only its own pictures; the figure's first slot moves him as well. In
; magitek armour there is no hop, only 1 to the left each time.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 after a step, else what was looked at; the slot.
    %at($C1F730, $C1F6CB)
BattleGfxAnimHopForward:
    ldx.w animation_slot
    lda.w slot_owner,x
    bmi .L1
    tay
    lda.w member_stepped_out,y
    cmp.b #$01
    beq .L2
    ldx.w animation_slot
.L1:
    rts
.L2:
    lda.w animation_slot
    and.b #$70
    beq .L4
    lda.w party_in_armour
    beq .L3
    ldy.w #$0001
    sty.b display_scratch_1
    lda.b #$60
    sta.b display_scratch_2
    jmp.w BattleGfxAnimTakeStep
.L3:
    lda.b [anim_script_at]
    tax
    lda.l hop_distances,x
    sta.b display_scratch_1
    stz.b display_scratch_1+1
    lda.l hop_directions,x
    sta.b display_scratch_2
    jsr.w BattleGfxAnimTakeStep
    ldy.w #$0003
    sty.b display_scratch_1
    lda.b #$60
    sta.b display_scratch_2
    jmp.w BattleGfxAnimTakeStep
.L4:
    lda.w party_in_armour
    beq .L5
    ldy.w #$0001
    sty.b display_scratch_1
    lda.b #$60
    sta.b display_scratch_2
    jsr.w BattleGfxAnimOwnerTakesStep
    jmp.w BattleGfxAnimTakeStep
.L5:
    lda.b [anim_script_at]
    tax
    lda.l hop_distances,x
    sta.b display_scratch_1
    stz.b display_scratch_1+1
    lda.l hop_directions,x
    sta.b display_scratch_2
    jsr.w BattleGfxAnimOwnerTakesStep
    jsr.w BattleGfxAnimTakeStep
    ldy.w #$0003
    sty.b display_scratch_1
    lda.b #$60
    sta.b display_scratch_2
    jsr.w BattleGfxAnimOwnerTakesStep
    jmp.w BattleGfxAnimTakeStep

; The jump table of BattleGfxAnimBattlerTakesStep.
    %at($C1F514, $C1F4AF)
BattleGfxAnimMemberStepTable:
    dw lo16(BattleGfxAnimMemberDownLeft)
    dw lo16(BattleGfxAnimMemberDown)
    dw lo16(BattleGfxAnimMemberDownRight)
    dw lo16(BattleGfxAnimMemberLeft)
    dw lo16(BattleGfxAnimMemberRight)
    dw lo16(BattleGfxAnimMemberUpLeft)
    dw lo16(BattleGfxAnimMemberUp)
    dw lo16(BattleGfxAnimMemberUpRight)

; The jump table of BattleGfxAnimBattlerTakesStep.
    %at($C1F524, $C1F4BF)
BattleGfxAnimMemberMirrorTable:
    dw lo16(BattleGfxAnimMemberDownRight)
    dw lo16(BattleGfxAnimMemberDown)
    dw lo16(BattleGfxAnimMemberDownLeft)
    dw lo16(BattleGfxAnimMemberRight)
    dw lo16(BattleGfxAnimMemberLeft)
    dw lo16(BattleGfxAnimMemberUpRight)
    dw lo16(BattleGfxAnimMemberUp)
    dw lo16(BattleGfxAnimMemberUpLeft)

; The jump table of BattleGfxAnimBattlerTakesStep.
    %at($C1F534, $C1F4CF)
BattleGfxAnimEnemyStepTable:
    dw lo16(BattleGfxAnimEnemyDownLeft)
    dw lo16(BattleGfxAnimEnemyDown)
    dw lo16(BattleGfxAnimEnemyDownRight)
    dw lo16(BattleGfxAnimEnemyLeft)
    dw lo16(BattleGfxAnimEnemyRight)
    dw lo16(BattleGfxAnimEnemyUpLeft)
    dw lo16(BattleGfxAnimEnemyUp)
    dw lo16(BattleGfxAnimEnemyUpRight)

; The jump table of BattleGfxAnimBattlerTakesStep.
    %at($C1F544, $C1F4DF)
BattleGfxAnimEnemyMirrorTable:
    dw lo16(BattleGfxAnimEnemyDownRight)
    dw lo16(BattleGfxAnimEnemyDown)
    dw lo16(BattleGfxAnimEnemyDownLeft)
    dw lo16(BattleGfxAnimEnemyRight)
    dw lo16(BattleGfxAnimEnemyLeft)
    dw lo16(BattleGfxAnimEnemyUpRight)
    dw lo16(BattleGfxAnimEnemyUp)
    dw lo16(BattleGfxAnimEnemyUpLeft)
