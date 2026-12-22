; Battle animation scripts: loops.

; @routine C1:F7CF BattleGfxAnimLoopStart
; WHAT IT DOES: Script command: begins a loop.
; HOW: The parameter is how many times to go back.
; WAITS: no.
; Entry: nothing. Exit: the number and the slot.
    %at($C1F7CF, $C1F76A)
BattleGfxAnimLoopStart:
    ldx.w animation_slot
    rep #$20
    lda.b anim_script_at
    sta.w slot_loop_place,x
    tdc
    sep #$20
    lda.b [anim_script_at]
    sta.w slot_loop_rounds,x
    rts

; @routine C1:F7E2 BattleGfxAnimLoopStartByTargets
; WHAT IT DOES: Script command: begins a loop as long as the start of the attack's
; animations on all its targets takes.
; HOW: Goes back as many times as $6084 says: 1, and 8 more for each target's animation
; started. The count at $6F8C starts at 0.
; WAITS: no.
; Entry: nothing. Exit: the number and the slot.
    %at($C1F7E2, $C1F77D)
BattleGfxAnimLoopStartByTargets:
    ldx.w animation_slot
    rep #$20
    lda.b anim_script_at
    sta.w slot_loop_place,x
    tdc
    sep #$20
    lda.w targets_loop_rounds
    sta.w slot_loop_rounds,x
    stz.w slot_picture_added,x
    rts

; @routine C1:F7F9 BattleGfxAnimPictureLoopStart
; WHAT IT DOES: Script command: begins a loop whose rounds move the pictures on.
; HOW: The parameter is how many times to go back; the count at $6F8C starts at 0.
; WAITS: no.
; Entry: nothing. Exit: the number and the slot.
    %at($C1F7F9, $C1F794)
BattleGfxAnimPictureLoopStart:
    ldx.w animation_slot
    rep #$20
    lda.b anim_script_at
    sta.w slot_loop_place,x
    tdc
    sep #$20
    lda.b [anim_script_at]
    sta.w slot_loop_rounds,x
    stz.w slot_picture_added,x
    rts

; @routine C1:F80F BattleGfxAnimLoopWhileOthersRun
; WHAT IT DOES: Script command: goes back to the loop's start while any slot of the
; figures still runs.
; HOW: Looks at $6A2E of the 80 slots of the figures and of the first layer slot. The
; number of rounds does not count.
; WAITS: no; the loop is the script's own.
; Entry: nothing. Exit: 0 and the slot.
    %at($C1F80F, $C1F7AA)
BattleGfxAnimLoopWhileOthersRun:
    tdc
    tax
    stz.b display_scratch_10
.L1:
    lda.b display_scratch_10
    ora.w slot_kind,x
    sta.b display_scratch_10
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    cpx.w #$0510
    bne .L1
    ldx.w animation_slot
    lda.b display_scratch_10
    beq .L2
    rep #$20
    lda.w slot_loop_place,x
    sta.b anim_script_at
    tdc
    sep #$20
    rts
.L2:
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts

; @routine C1:F842 BattleGfxAnimLoopEnd
; WHAT IT DOES: Script command: ends a loop.
; HOW: Goes back while $6F8B is not 0, and takes one from it.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F842, $C1F7DD)
BattleGfxAnimLoopEnd:
    ldx.w animation_slot
    lda.w slot_loop_rounds,x
    beq .L1
    rep #$20
    lda.w slot_loop_place,x
    sta.b anim_script_at
    tdc
    sep #$20
    dec.w slot_loop_rounds,x
    rts
.L1:
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    rts

; @routine C1:F85E BattleGfxAnimPictureLoopEnd
; WHAT IT DOES: Script command: ends a loop whose rounds move the pictures on.
; HOW: Goes back while $6F8B is not 0, takes one from it and adds one to $6F8C, which goes
; back to 0 at the end.
; WAITS: no.
; Entry: acc: high byte 0. Exit: 0 and the slot.
    %at($C1F85E, $C1F7F9)
BattleGfxAnimPictureLoopEnd:
    ldx.w animation_slot
    lda.w slot_loop_rounds,x
    beq .L1
    rep #$20
    lda.w slot_loop_place,x
    sta.b anim_script_at
    tdc
    sep #$20
    dec.w slot_loop_rounds,x
    inc.w slot_picture_added,x
    rts
.L1:
    ldy.b anim_script_at
    dey
    sty.b anim_script_at
    stz.w slot_picture_added,x
    rts

; @routine C1:FBBB BattleGfxAnimCyclePictures
; WHAT IT DOES: Script command: moves the slot's pictures on by one every few frames, round
; and round.
; HOW: Two parameters: the frames between two steps; then, in the low half, the number
; at which $6F8C starts again and, in the upper half, from where. $6F8D counts the frames.
; WAITS: no.
; Entry: nothing. Exit: the slot.
    %at($C1FBBB, $C1FB56)
BattleGfxAnimCyclePictures:
    ldx.w animation_slot
    dec.w slot_picture_frames,x
    bne .L1
    lda.b [anim_script_at]
    sta.w slot_picture_frames,x
    ldy.w #$0001
    lda.b [anim_script_at],y
    and.b #$0F
    sta.b display_scratch_10
    inc.w slot_picture_added,x
    lda.w slot_picture_added,x
    cmp.b display_scratch_10
    bne .L1
    lda.b [anim_script_at],y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w slot_picture_added,x
.L1:
    ldy.b anim_script_at
    iny
    sty.b anim_script_at
    rts
