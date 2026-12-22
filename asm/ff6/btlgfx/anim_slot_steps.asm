; Battle animations: moving a slot's pictures step by step.

; @routine C1:F276 BattleGfxAnimStepIfNearHand
; WHAT IT DOES: Script command: moves the slot a step if its owner is a party member whose
; side and striking hand are alike.
; HOW: Compares bit 0 of $7B10 with that of $6F88; the step is the parameter.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 after a step, else what was looked at; the slot.
    %at($C1F276, $C1F211)
BattleGfxAnimStepIfNearHand:
    ldx.w animation_slot
    lda.w slot_owner,x
    bmi .L1
    tay
    lda.w member_facing_right,y
    eor.w slot_hand,x
    and.b #$01
    bne .L1
    jmp.w BattleGfxAnimStep
.L1:
    rts

; @routine C1:F2B5 BattleGfxAnimStepIfTargetUsual
; WHAT IT DOES: Script command: moves the slot a step if its target is a party member who
; stands on side 0.
; HOW: Bit 0 of $7B10; the step is the parameter.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 after a step, else what was looked at; the slot.
    %at($C1F2B5, $C1F250)
BattleGfxAnimStepIfTargetUsual:
    ldx.w animation_slot
    lda.w slot_target,x
    bmi .L1
    tay
    lda.w member_facing_right,y
    and.b #$01
    bne .L1
    jmp.w BattleGfxAnimStep
.L1:
    rts

; @routine C1:F38A BattleGfxAnimStep
; WHAT IT DOES: Script command: moves the slot's pictures a step.
; HOW: Takes the parameter apart into $12 and $10 and runs on.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F38A, $C1F325)
BattleGfxAnimStep:
    lda.b [anim_script_at]
    sta.b display_scratch_2
    and.b #$1F
    inc a
    sta.b display_scratch_1
    stz.b display_scratch_1+1

; @routine C1:F395 BattleGfxAnimTakeStep
; WHAT IT DOES: Moves the slot's pictures by the step at $12, as they are mirrored.
; HOW: The direction picks one of eight routines, from the table for mirrored pictures if
; $6F87 is not 0.
; WAITS: no.
; Entry: acc: high byte 0; the direction at $12, the distance at $10. Exit: 0 and the slot.
    %at($C1F395, $C1F330)
BattleGfxAnimTakeStep:
    ldx.w animation_slot
    lda.w slot_facing,x
    beq .L1
    lda.b display_scratch_2
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jmp.w (BattleGfxAnimStepMirrorTable,x)
.L1:
    lda.b display_scratch_2
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jmp.w (BattleGfxAnimStepTable,x)

; @routine C1:F3D5 BattleGfxAnimStepDownLeft
; WHAT IT DOES: Moves the slot's pictures down and to the left.
; HOW: Changes the place at $6A3A and $6A3C by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F3D5, $C1F370)
BattleGfxAnimStepDownLeft:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    sec
    sbc.b display_scratch_1
    sta.w slot_x,x
    lda.w slot_y,x
    clc
    adc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:F3F0 BattleGfxAnimStepDown
; WHAT IT DOES: Moves the slot's pictures down.
; HOW: Changes the place at $6A3C by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F3F0, $C1F38B)
BattleGfxAnimStepDown:
    ldx.w animation_slot
    rep #$20
    lda.w slot_y,x
    clc
    adc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:F402 BattleGfxAnimStepDownRight
; WHAT IT DOES: Moves the slot's pictures down and to the right.
; HOW: Changes the place at $6A3A and $6A3C by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F402, $C1F39D)
BattleGfxAnimStepDownRight:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    clc
    adc.b display_scratch_1
    sta.w slot_x,x
    lda.w slot_y,x
    clc
    adc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:F41D BattleGfxAnimStepLeft
; WHAT IT DOES: Moves the slot's pictures to the left.
; HOW: Changes the place at $6A3A by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F41D, $C1F3B8)
BattleGfxAnimStepLeft:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    sec
    sbc.b display_scratch_1
    sta.w slot_x,x
    tdc
    sep #$20
    rts

; @routine C1:F42F BattleGfxAnimStepRight
; WHAT IT DOES: Moves the slot's pictures to the right.
; HOW: Changes the place at $6A3A by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F42F, $C1F3CA)
BattleGfxAnimStepRight:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    clc
    adc.b display_scratch_1
    sta.w slot_x,x
    tdc
    sep #$20
    rts

; @routine C1:F441 BattleGfxAnimStepUpLeft
; WHAT IT DOES: Moves the slot's pictures up and to the left.
; HOW: Changes the place at $6A3A and $6A3C by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F441, $C1F3DC)
BattleGfxAnimStepUpLeft:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    sec
    sbc.b display_scratch_1
    sta.w slot_x,x
    lda.w slot_y,x
    sec
    sbc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:F45C BattleGfxAnimStepUp
; WHAT IT DOES: Moves the slot's pictures up.
; HOW: Changes the place at $6A3C by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F45C, $C1F3F7)
BattleGfxAnimStepUp:
    ldx.w animation_slot
    rep #$20
    lda.w slot_y,x
    sec
    sbc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:F46E BattleGfxAnimStepUpRight
; WHAT IT DOES: Moves the slot's pictures up and to the right.
; HOW: Changes the place at $6A3A and $6A3C by the word at $10.
; WAITS: no.
; Entry: the distance at $10. Exit: 0 and the slot.
    %at($C1F46E, $C1F409)
BattleGfxAnimStepUpRight:
    ldx.w animation_slot
    rep #$20
    lda.w slot_x,x
    clc
    adc.b display_scratch_1
    sta.w slot_x,x
    lda.w slot_y,x
    sec
    sbc.b display_scratch_1
    sta.w slot_y,x
    tdc
    sep #$20
    rts

; @routine C1:F8B0 BattleGfxAnimPlaceOnStart
; WHAT IT DOES: Script command: puts the slot's pictures back on the place they started from.
; HOW: Copies $6F7E and $6F80 to $6A3A and $6A3C. No parameter, so the pointer goes back
; one.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1F8B0, $C1F84B)
BattleGfxAnimPlaceOnStart:
    rep #$20
    ldx.w animation_slot
    lda.w slot_start_x,x
    sta.w slot_x,x
    lda.w slot_start_y,x
    sta.w slot_y,x
    dec.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:F8C7 BattleGfxAnimStartAsOwner
; WHAT IT DOES: Script command: gives the slot the starting place of its owner's first
; slot, and puts its pictures there.
; HOW: A list at C2:CE8B has the first slot of each figure. No parameter, so the pointer
; goes back one.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F8C7, $C1F862)
BattleGfxAnimStartAsOwner:
    ldx.w animation_slot
    lda.w slot_owner,x
    and.b #$7F
    asl a
    tax
    rep #$20
    lda.l battler_slots,x
    tay
    ldx.w animation_slot
    lda.w slot_start_x,y
    sta.w slot_start_x,x
    sta.w slot_x,x
    lda.w slot_start_y,y
    sta.w slot_start_y,x
    sta.w slot_y,x
    dec.b anim_script_at
    tdc
    sep #$20
    rts

; The jump table of BattleGfxAnimTakeStep.
    %at($C1F3B5, $C1F350)
BattleGfxAnimStepTable:
    dw lo16(BattleGfxAnimStepDownLeft)
    dw lo16(BattleGfxAnimStepDown)
    dw lo16(BattleGfxAnimStepDownRight)
    dw lo16(BattleGfxAnimStepLeft)
    dw lo16(BattleGfxAnimStepRight)
    dw lo16(BattleGfxAnimStepUpLeft)
    dw lo16(BattleGfxAnimStepUp)
    dw lo16(BattleGfxAnimStepUpRight)

; The jump table of BattleGfxAnimTakeStep.
    %at($C1F3C5, $C1F360)
BattleGfxAnimStepMirrorTable:
    dw lo16(BattleGfxAnimStepDownRight)
    dw lo16(BattleGfxAnimStepDown)
    dw lo16(BattleGfxAnimStepDownLeft)
    dw lo16(BattleGfxAnimStepRight)
    dw lo16(BattleGfxAnimStepLeft)
    dw lo16(BattleGfxAnimStepUpRight)
    dw lo16(BattleGfxAnimStepUp)
    dw lo16(BattleGfxAnimStepUpLeft)
