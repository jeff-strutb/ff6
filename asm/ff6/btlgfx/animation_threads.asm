; Starting the threads an attack's animation is played by.

; @routine C1:B1BD BattleGfxStartScriptThreadFar
; WHAT IT DOES: Starts an animation thread on a script given by its address, for bank C2.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: X the thread, $22 its picture table, $24 the script. Exit: as C1:B1C1.
    %at($C1B1BD, $C1B16E)
BattleGfxStartScriptThreadFar:
    jsr.w BattleGfxStartScriptThread
    rtl

; @routine C1:B1C1 BattleGfxStartScriptThread
; WHAT IT DOES: Starts an animation thread on a script given by its address.
; HOW: Every target counts as struck and none as set apart; the target is $613F as it
; stands. The thread is wiped, gets its picture table and its place in the script after
; the two bytes of its head, and the common part fills in the rest.
; WAITS: no.
; Entry: X the thread, $22 its picture table, $24 the script, $26 its bank, $10 who acts.
; Exit: A's low byte is 1. $22 and $24 are as before.
    %at($C1B1C1, $C1B172)
BattleGfxStartScriptThread:
    stx.w animation_slot
    lda.b #$FF
    sta.w targets_struck
    sta.w targets_struck+1
    stz.w targets_blocked
    stz.w targets_blocked+1
    lda.w animation_target
    sta.b display_scratch_2
    stz.w thread_pause_step
    lda.b #$01
    sta.b display_scratch_6
    sta.b display_scratch_7
    ldx.b display_scratch_10
    phx
    ldx.b display_scratch_11
    phx
    jsr.w BattleGfxWipeThread
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_width,x
    lda.b display_scratch_11
    sta.b display_scratch_10
    inc a
    inc a
    ldx.w animation_slot
    sta.w slot_script_place,x
    tdc
    sep #$20
    jmp.w BattleGfxFillThread

; @routine C1:B205 BattleGfxStartExtraThread
; WHAT IT DOES: Starts one of the threads of an attack's extra animation.
; HOW: The thread stands one after the one given, six after it for screen effect $18.
; Each start waits eight steps longer than the one before, and the thread is of kind 3.
; WAITS: no.
; Entry: X the thread before it, $22 the picture table, $24 the animation's number, $613F
; the target, $10 who acts. Exit: nothing.
    %at($C1B205, $C1B1B6)
BattleGfxStartExtraThread:
    lda.w animation_screen_effect
    cmp.b #$18
    bne .L1
    rep #$20
    txa
    clc
    adc.w #$0060
    bra .L2
.L1:
    rep #$20
    txa
    clc
    adc.w #$0010
.L2:
    tax
    tdc
    sep #$20
    stx.w animation_slot
    lda.b #$FF
    sta.w targets_struck
    sta.w targets_struck+1
    lda.w animation_target
    sta.b display_scratch_2
    lda.b #$08
    sta.w thread_pause_step
    lda.b #$03
    sta.b display_scratch_6
    bra BattleGfxLookUpAnimation

; @routine C1:B23B BattleGfxStartAnimation
; WHAT IT DOES: Starts an attack's animation on one target.
; HOW: Attacks with screen effect 2 or 5 play it three times over: on the thread given,
; on the fourth and on the fifth after it. The pause between two starts comes from the
; attack's data.
; WAITS: no.
; Entry: X the thread, $22 the picture table, $24 the animation's number, $613F the
; target, $6140 who acts. Exit: A's low byte is the thread's kind, 1; the carry as the
; common part leaves it.
    %at($C1B23B, $C1B1EC)
BattleGfxStartAnimation:
    lda.w animation_target_pause
    sta.w thread_pause_step
    lda.w animation_screen_effect
    and.b #$7F
    cmp.b #$05
    bne .L1
    bra .L2
.L1:
    cmp.b #$02
    bne BattleGfxStartAnimationThread
.L2:
    phx
    phx
    jsr.w BattleGfxStartAnimationThread
    rep #$20
    pla
    clc
    adc.w #$0040
    tax
    tdc
    sep #$20
    phx
    jsr.w BattleGfxStartAnimationThread
    rep #$20
    pla
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    jsr.w BattleGfxStartAnimationThread
    plx
    stx.w animation_slot
    rts

; @routine C1:B277 BattleGfxStartAnimationThread
; WHAT IT DOES: Starts one thread of an attack's animation.
; HOW: Notes who acts in $10 and the target in $12. In a list of blows the target already
; says by bit 7 that it is an enemy; otherwise the bit is set here for numbers from 4 on.
; WAITS: no.
; Entry: X the thread, the rest as for C1:B23B. Exit: as C1:B2CD.
    %at($C1B277, $C1B228)
BattleGfxStartAnimationThread:
    stx.w animation_slot
    lda.w targets_loop_rounds
    clc
    adc.b #$08
    sta.w targets_loop_rounds
    lda.w animation_actor
    sta.b display_scratch_1
    lda.w blow_list_on
    beq .L1
    lda.w animation_target
    bra .L2
.L1:
    lda.w animation_target
    cmp.b #$04
    bcc .L2
    ora.b #$80
.L2:
    sta.b display_scratch_2
    lda.b #$01
    sta.b display_scratch_6

; @routine C1:B2A1 BattleGfxLookUpAnimation
; WHAT IT DOES: Wipes the thread at $7AF6 and points it at an animation by its number.
; HOW: The scripts stand in bank $D0, their addresses in the table at $D1:EAD8. The
; thread gets its picture table and its place in the script after the two bytes of its
; head; the common part fills in the rest.
; WAITS: no.
; Entry: $22 the picture table, $24 the animation's number, $10 who acts, $12 the target,
; $1A the thread's kind, $1C its pause, $60A9 what the next one waits longer. Exit: as
; C1:B2CD; $22 and $24 are as before.
    %at($C1B2A1, $C1B252)
BattleGfxLookUpAnimation:
    lda.b #$D0
    sta.b display_scratch_12
    ldx.b display_scratch_10
    phx
    ldx.b display_scratch_11
    phx
    jsr.w BattleGfxWipeThread
    ldx.w animation_slot
    rep #$20
    lda.b display_scratch_10
    sta.w slot_width,x
    lda.b display_scratch_11
    asl a
    tax
    lda.l animation_scripts,x
    sta.b display_scratch_10
    inc a
    inc a
    ldx.w animation_slot
    sta.w slot_script_place,x
    tdc
    sep #$20

; @routine C1:B2CD BattleGfxFillThread
; WHAT IT DOES: Fills in a new animation thread: its speed, its pause, who acts and at
; whom, where it plays, which way it faces, and how large the target is.
; HOW: The upper half of the script's first byte is the speed. The place on the target
; and the place at the actor are worked out by two routines that answer in $14 and $16.
; The picture is turned round when the actor faces the other way: a member's facing is at
; $7B10, an enemy's comes from $80F3 and $617E. A member counts as two tiles wide and
; three high, an enemy's size is in $812F. The kind is written last and starts the thread.
; WAITS: no.
; Entry: X the thread, A's high byte is handed on, $22 the script, $26 its bank. The last
; two parameters are what $24 and $22 are to be set back to. Exit: A's low byte is the
; thread's kind. The carry: for a member bit 2 of the facing, for an enemy set only when
; its number is below 4.
    %at($C1B2CD, $C1B27E)
BattleGfxFillThread:
    lda.w targets_struck
    and.b #$01
    sta.w slot_target_struck,x
    lda.b #$06
    sta.w slot_picture_attributes,x
    lda.b display_scratch_12
    sta.b display_scratch_11
    sta.w slot_script_place+2,x
    lda.b [display_scratch_10]
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.w slot_speed,x
    lda.b display_scratch_7
    sta.w slot_countdown,x
    lda.b display_scratch_7
    clc
    adc.w thread_pause_step
    sta.b display_scratch_7
    stz.w slot_copy_number,x
    lda.b #$40
    sta.w slot_first_tile,x
    lda.b display_scratch_1
    sta.w slot_owner,x
    lda.b display_scratch_2
    sta.w slot_target,x
    jsr.w BattleGfxPlaceAtStruck
    rep #$20
    lda.b display_scratch_3
    sta.w slot_end_x,x
    sta.w slot_x,x
    lda.b display_scratch_4
    sta.w slot_end_y,x
    sta.w slot_y,x
    tdc
    sep #$20
    jsr.w BattleGfxPlaceAtStriker
    rep #$20
    lda.b display_scratch_3
    sta.w slot_start_x,x
    lda.b display_scratch_4
    sta.w slot_start_y,x
    tdc
    sep #$20
    lda.b #$30
    sta.w slot_layers,x
    phx
    jsr.w BattleGfxWhoActs
    plx
    lda.b display_scratch_1
    bpl .L1
    and.b #$0F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_facing,y
    eor.w enemy_mirror_now,y
    eor.b #$01
    bra .L2
.L1:
    tay
    lda.w member_facing_right,y
.L2:
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    and.b #$40
    sta.w slot_facing,x
    lda.b display_scratch_2
    bmi .L3
    lda.b #$02
    sta.w slot_target_size,x
    lda.b #$03
    sta.w slot_target_size+1,x
    bra .L4
.L3:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    lda.w enemy_size_tiles,y
    sta.w slot_target_size,x
    lda.w enemy_size_tiles+1,y
    sta.w slot_target_size+1,x
.L4:
    lda.b #$01
    sta.w slot_picture_frames,x
    lda.b display_scratch_6
    sta.w slot_kind,x
    plx
    stx.b display_scratch_11
    plx
    stx.b display_scratch_10
    rts

; @routine C1:B396 BattleGfxWipeThread
; WHAT IT DOES: Clears everything a thread has.
; HOW: Its 16 bytes in each of the four tables.
; WAITS: no.
; Entry: $7AF6 the thread. Exit: nothing.
    %at($C1B396, $C1B347)
BattleGfxWipeThread:
    ldx.w animation_slot
    ldy.w #$0010
.L1:
    stz.w slot_kind,x
    stz.w slot_start_x,x
    stz.w slot_offset_x,x
    stz.w slot_picture_shown,x
    inx
    dey
    bne .L1
    rts
