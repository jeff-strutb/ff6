; The battle's menu windows opening and closing: scroll tables and the steps of the motion.

; @routine C1:46A2 BattleGfxCopyMenuScroll
; WHAT IT DOES: Puts the scroll of the list windows' lines at its starting values.
; HOW: Takes one word of every line from the prepared table at $4307 and puts it into the
; working copy at $0102, which the scrolling of the lists changes, and into the table at
; $51F7, 48 lines. The working copy gets 12 lines more. $7AFD, which row of the ring of
; list rows comes next, becomes 4.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C146A2, $C1465D)
BattleGfxCopyMenuScroll:
    lda.b #$04
    sta.w list_ring_row
    sep #$10
    rep #$20
    phd
    lda.w #$0100
    pha
    pld
    ldx.b #$00
.L1:
    lda.w list_scroll_start+2,x
    sta.b list_slide_table,x
    sta.w list_scroll_table+34,x
    inx
    inx
    inx
    inx
    cpx.b #$C0
    bne .L1
.L2:
    lda.w list_scroll_start+2,x
    sta.b list_slide_table,x
    inx
    inx
    inx
    inx
    cpx.b #$F0
    bne .L2
    pld
    tdc
    sep #$20
    rep #$10
    rts

; @routine C1:4F74 BattleGfxStartOpening
; WHAT IT DOES: Sets a window opening once its drawn map has been sent.
; HOW: Asks for the map's transfer, which holds the motion back until it is over.
; WAITS: no.
; Entry: nothing. Exit: nothing; the low byte of A is left 1.
    %at($C14F74, $C14F5B)
BattleGfxStartOpening:
    inc.w window_send_asked

; @routine C1:4F77 BattleGfxStartOpeningNow
; WHAT IT DOES: Sets a window opening.
; HOW: Makes the present window command the one that waits for the motion's end and then
; lets the party window go on; motion at single speed; starts scroll and outline.
; WAITS: no.
; Entry: nothing. Exit: nothing; the low byte of A is left 1.
    %at($C14F77, $C14F5E)
BattleGfxStartOpeningNow:
    lda.b #$01
    sta.w menu_jobs
    stz.w window_motion_fast
    inc.w window_outline_moving
    inc.w window_scroll_moving
    rts

; @routine C1:4F89 BattleGfxStartClosing
; WHAT IT DOES: Sets a window closing.
; HOW: As C1:4F77, but the command after it only waits for the motion's end.
; WAITS: no.
; Entry: nothing. Exit: nothing; the low byte of A is left 2.
    %at($C14F89, $C14F70)
BattleGfxStartClosing:
    lda.b #$02
    sta.w menu_jobs
    stz.w window_motion_fast
    inc.w window_outline_moving
    inc.w window_scroll_moving
    rts

; @routine C1:4FD0 BattleGfxSetMenuScroll
; WHAT IT DOES: Scrolls the whole menu area of the first layer to one place.
; HOW: Writes across and down into the last 48 lines of the first layer's table at $43F5.
; WAITS: no.
; Entry: X across, Y down. Exit: 0.
    %at($C14FD0, $C14FB7)
BattleGfxSetMenuScroll:
    rep #$20
    stx.b display_scratch_10
    sty.b display_scratch_11
    ldx.w #$028C
.L1:
    lda.b display_scratch_10
    sta.w scroll_table_a,x
    lda.b display_scratch_11
    sta.w scroll_table_a+2,x
    inx
    inx
    inx
    inx
    cpx.w #$034C
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:5009 BattleGfxResetMenuScroll
; WHAT IT DOES: Starts the scroll tables of the dialogue window at one place.
; HOW: As C1:46A2, with $60 for every line instead of what is there, and the working copy
; filled for 64 lines.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C15009, $C14FF0)
BattleGfxResetMenuScroll:
    lda.b #$04
    sta.w list_ring_row
    sep #$10
    rep #$20
    phd
    lda.w #$0100
    pha
    pld
    ldx.b #$00
    lda.w #$0060
.L1:
    sta.b list_slide_table,x
    sta.w list_scroll_table+34,x
    inx
    inx
    inx
    inx
    cpx.b #$C0
    bne .L1
.L2:
    sta.b list_slide_table,x
    inx
    inx
    inx
    inx
    cpx.b #$00
    bne .L2
    pld
    tdc
    sep #$20
    rep #$10
    rts

; @routine C1:50F8 BattleGfxPlanScrollMotion
; WHAT IT DOES: Plans how the scroll table changes, line by line, while a window opens or
; closes.
; HOW: C2:DE32 gives the window's first line in the table and its height in steps, C2:DEA2
; the scroll it gets. A step is four lines at each of two places: opening they start in
; the middle and move apart, closing they start at both ends and meet.
; WAITS: no.
; Entry: A the motion's number, its high byte 0; $0010 not 0 for closing.
; Exit: 0; $7BD2 to $7BDC filled.
    %at($C150F8, $C150DF)
BattleGfxPlanScrollMotion:
    asl a
    asl a
    tax
    lda.b display_scratch_1
    beq .L1
    rep #$20
    lda.l scroll_motion_values,x
    sta.w window_scroll_x
    lda.l scroll_motion_values+2,x
    sta.w window_scroll_y
    lda.l scroll_motion_lines+2,x
    sta.w window_scroll_steps
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.l scroll_motion_lines,x
    sec
    sbc.w #$0010
    sta.w window_scroll_up_at
    lda.l scroll_motion_lines,x
    sta.w window_scroll_down_at
    bra .L2
.L1:
    rep #$20
    lda.l scroll_motion_values,x
    sta.w window_scroll_x
    lda.l scroll_motion_values+2,x
    sta.w window_scroll_y
    lda.l scroll_motion_lines+2,x
    sta.w window_scroll_steps
    dec a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.l scroll_motion_lines,x
    sta.w window_scroll_up_at
    clc
    adc.w #$0010
    sta.w window_scroll_down_at
.L2:
    stz.w window_scroll_table
    tdc
    sep #$20
    rts

; @routine C1:5162 BattleGfxPlanOutlineMotion
; WHAT IT DOES: Plans how the window's outline is copied into the live table, piece by
; piece, while a window opens or closes.
; HOW: C2:DDDA gives where the outline comes from, where it goes and its height in steps
; of 32 bytes. Each step moves 16 bytes at two places: opening from the middle outward,
; closing from the ends inward. The last step is left out of the count, because the whole
; outline is copied at the end; $7BE7, $7BE9 and $7BEC are for that and for keeping what
; was there.
; WAITS: no.
; Entry: A the outline's number, its high byte 0; $0010 not 0 for closing.
; Exit: the number of steps; $7BDE to $7BEE filled.
    %at($C15162, $C15149)
BattleGfxPlanOutlineMotion:
    asl a
    asl a
    asl a
    tax
    stz.w outline_kept
    lda.b display_scratch_1
    beq .L1
    rep #$20
    lda.l outline_motions,x
    clc
    adc.w #$0010
    sta.w outline_down_from
    lda.l outline_motions+2,x
    clc
    adc.w #$0010
    sta.w outline_down_to
    lda.l outline_motions+4,x
    asl a
    asl a
    asl a
    asl a
    asl a
    pha
    clc
    adc.l outline_motions,x
    sec
    sbc.w #$0020
    sta.w outline_up_from
    pla
    clc
    adc.l outline_motions+2,x
    sec
    sbc.w #$0020
    sta.w outline_up_to
    bra .L2
.L1:
    rep #$20
    lda.l outline_motions+4,x
    dec a
    asl a
    asl a
    asl a
    asl a
    pha
    clc
    adc.l outline_motions,x
    sta.w outline_up_from
    clc
    adc.w #$0010
    sta.w outline_down_from
    pla
    clc
    adc.l outline_motions+2,x
    sta.w outline_up_to
    clc
    adc.w #$0010
    sta.w outline_down_to
.L2:
    lda.l outline_motions,x
    clc
    adc.w #$0010
    sta.w outline_kept_to
    lda.l outline_motions+2,x
    clc
    adc.w #$0010
    sta.w outline_kept_from
    lda.l outline_motions+4,x
    dec a
    asl a
    asl a
    asl a
    asl a
    asl a
    dec a
    sta.w outline_kept_size
    tdc
    sep #$20
    lda.l outline_motions+4,x
    dec a
    sta.w outline_steps
    stz.w outline_wait_step
    rts
