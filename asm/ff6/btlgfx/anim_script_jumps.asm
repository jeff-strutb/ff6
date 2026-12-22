; Battle animations: scripts that call a part of their own, or go on by a count.

; @routine C1:DC79 BattleGfxAnimJumpBySlotCount
; WHAT IT DOES: Script command: jumps to one of several places by the slot's own count.
; HOW: A list of addresses follows; $6A36 picks the entry.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1DC79, $C1DC14)
BattleGfxAnimJumpBySlotCount:
    ldx.w animation_slot
    lda.w slot_copy_number,x
    rep #$20
    asl a
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:E51C BattleGfxAnimSkipUnlessInPlace
; WHAT IT DOES: Script command: goes over a stretch of the script unless the slot's owner is
; a party member who stands in his place.
; HOW: $61AE is 0 for a member who has not stepped out. The parameter is the stretch's
; length. For enemies it is always gone over.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1E51C, $C1E4B7)
BattleGfxAnimSkipUnlessInPlace:
    ldx.w animation_slot
    lda.w slot_owner,x
    bmi .L1
    tay
    lda.w member_stepped_out,y
    beq .L2
.L1:
    lda.b [anim_script_at]
    rep #$20
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    tdc
    sep #$20
.L2:
    rts

; @routine C1:E90E BattleGfxAnimJumpByBlow
; WHAT IT DOES: Script command: jumps to one of several places, each time to the next.
; HOW: A list of addresses follows; the count at $60AE picks the entry and goes up by one.
; It lasts from one of the attack's blows to the next, so each blow plays another part.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1E90E, $C1E8A9)
BattleGfxAnimJumpByBlow:
    ldx.w animation_slot
    lda.w animation_tiles_kept
    rep #$20
    asl a
    sta.b display_scratch_10
    lda.b anim_script_at
    clc
    adc.b display_scratch_10
    sta.b anim_script_at
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    inc.w animation_tiles_kept
    rts

; @routine C1:EA89 BattleGfxAnimReturn
; WHAT IT DOES: Script command: ends a part of the script that was called, and goes on after
; the call.
; HOW: $64EC has the call's first parameter byte; the loop steps over the second.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EA89, $C1EA24)
BattleGfxAnimReturn:
    ldx.w animation_slot
    rep #$20
    lda.w slot_return_place,x
    inc a
    sta.b anim_script_at
    tdc
    sep #$20
    rts

; @routine C1:EA98 BattleGfxAnimCall
; WHAT IT DOES: Script command: plays another part of the script and comes back.
; HOW: The part's address follows. Where the script stands is kept at $64EC, one place to a
; slot, so a part that was called cannot call another.
; WAITS: no.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1EA98, $C1EA33)
BattleGfxAnimCall:
    ldx.w animation_slot
    rep #$20
    lda.b anim_script_at
    sta.w slot_return_place,x
    lda.b [anim_script_at]
    dec a
    sta.b anim_script_at
    tdc
    sep #$20
    rts
