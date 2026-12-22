; A menu list sliding up or down by one row. The rows lie in video memory in a ring, and a
; scroll value for every four lines, at $0102, says which row shows where. A slide gives
; each row its neighbour's value, a few dots further.

; @routine C1:5B49 BattleGfxSlideText
; WHAT IT DOES: Menu step $3E: slides the lines of a scene's text up by one line, four
; dots a frame.
; HOW: Each of 15 rows takes the value of the row after it, four dots further; the last
; gets what the first had, less $3C, which brings the freed line in from below. The kept
; cursor, if there is one, goes up too.
; WAITS: no; it is run again every frame, as often as $7BA8 says.
; Entry: nothing. Exit: 0 in A while it runs, else what the next step hands back.
    %at($C15B49, $C15B30)
BattleGfxSlideText:
    lda.w held_mark_on
    beq .L1
    lda.w list_scroll_frames
    cmp.b #$01
    beq .L1
    ldx.w held_mark_y
    dex
    dex
    dex
    dex
    stx.w held_mark_y
.L1:
    sep #$10
    tdc
    tax
    rep #$20
    lda.w #$0100
    pha
    pld
    lda.b list_slide_table,x
    sta.w list_scroll_carried
.L2:
    lda.b list_slide_table+16,x
    clc
    adc.w #$0004
    sta.b list_slide_table,x
    sta.b list_slide_table+4,x
    sta.b list_slide_table+8,x
    sta.b list_slide_table+12,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.b #$F0
    bne .L2
    lda.w list_scroll_carried
    sec
    sbc.w #$003C
    jmp.w BattleGfxSlideEnd

; @routine C1:5B91 BattleGfxSlideListUpHurry
; WHAT IT DOES: Finishes a slide towards the top of a list at once, 12 dots in one frame.
; HOW: Takes the three frames left off $7BA8. The table is worked on in blocks of three
; rows, from the last to the first: each takes the value of the block before it, less 12.
; The first gets what the last had, $30 more. The kept cursor goes down by 8.
; WAITS: no.
; Entry: nothing. Exit: what the next step hands back.
    %at($C15B91, $C15B78)
BattleGfxSlideListUpHurry:
    dec.w list_scroll_frames
    dec.w list_scroll_frames
    dec.w list_scroll_frames
    lda.w held_mark_on
    beq .L1
    rep #$20
    lda.w held_mark_y
    clc
    adc.w #$0008
    sta.w held_mark_y
.L1:
    sep #$10
    ldx.b #$90
    rep #$20
    lda.w #$0100
    pha
    pld
    lda.b list_slide_table+48,x
    sta.w list_scroll_carried
.L2:
    lda.b list_slide_table,x
    sec
    sbc.w #$000C
    sta.b list_slide_table+92,x
    sta.b list_slide_table+88,x
    sta.b list_slide_table+84,x
    sta.b list_slide_table+80,x
    sta.b list_slide_table+76,x
    sta.b list_slide_table+72,x
    sta.b list_slide_table+68,x
    sta.b list_slide_table+64,x
    sta.b list_slide_table+60,x
    sta.b list_slide_table+56,x
    sta.b list_slide_table+52,x
    sta.b list_slide_table+48,x
    txa
    sec
    sbc.w #$0030
    tax
    cpx.b #$D0
    bne .L2
    ldx.b #$00
    lda.w list_scroll_carried
    clc
    adc.w #$0030
    bra BattleGfxSlideHurryEnd

; @routine C1:5BEE BattleGfxSlideListDownHurry
; WHAT IT DOES: Finishes a slide towards the end of a list at once, 12 dots in one frame.
; HOW: Takes the three frames left off $7BA8. The table is worked on in blocks of three
; rows, from the first on: each takes the value of the block after it, 12 more. The fifth
; gets what the first had, less $30. The kept cursor goes up by 8.
; WAITS: no.
; Entry: nothing. Exit: what the next step hands back.
    %at($C15BEE, $C15BD5)
BattleGfxSlideListDownHurry:
    dec.w list_scroll_frames
    dec.w list_scroll_frames
    dec.w list_scroll_frames
    lda.w held_mark_on
    beq .L1
    rep #$20
    lda.w held_mark_y
    sec
    sbc.w #$0008
    sta.w held_mark_y
.L1:
    sep #$10
    tdc
    tax
    rep #$20
    lda.w #$0100
    pha
    pld
    lda.b list_slide_table,x
    sta.w list_scroll_carried
.L2:
    lda.b list_slide_table+48,x
    clc
    adc.w #$000C
    sta.b list_slide_table,x
    sta.b list_slide_table+4,x
    sta.b list_slide_table+8,x
    sta.b list_slide_table+12,x
    sta.b list_slide_table+16,x
    sta.b list_slide_table+20,x
    sta.b list_slide_table+24,x
    sta.b list_slide_table+28,x
    sta.b list_slide_table+32,x
    sta.b list_slide_table+36,x
    sta.b list_slide_table+40,x
    sta.b list_slide_table+44,x
    txa
    clc
    adc.w #$0030
    tax
    cpx.b #$C0
    bne .L2
    lda.w list_scroll_carried
    sec
    sbc.w #$0030

; @routine C1:5C47 BattleGfxSlideHurryEnd
; WHAT IT DOES: Puts in the rows that a hurried slide has freed, shows the new table, and
; takes the menu's next step.
; HOW: Twelve entries get the same value; the four rows of the table are copied to $4D83,
; where the display takes them; then the step after this one runs in the same frame.
; WAITS: no.
; Entry: the scroll value and the offset of the rows it is for.
; Exit: what the next step hands back.
    %at($C15C47, $C15C2E)
BattleGfxSlideHurryEnd:
    sta.b list_slide_table,x
    sta.b list_slide_table+4,x
    sta.b list_slide_table+8,x
    sta.b list_slide_table+12,x
    sta.b list_slide_table+16,x
    sta.b list_slide_table+20,x
    sta.b list_slide_table+24,x
    sta.b list_slide_table+28,x
    sta.b list_slide_table+32,x
    sta.b list_slide_table+36,x
    sta.b list_slide_table+40,x
    sta.b list_slide_table+44,x
    ldx.b #$00
.L1:
    lda.b list_slide_table,x
    sta.w list_slide_shown,x
    lda.b list_slide_table+4,x
    sta.w list_slide_shown+4,x
    lda.b list_slide_table+8,x
    sta.w list_slide_shown+8,x
    lda.b list_slide_table+12,x
    sta.w list_slide_shown+12,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.b #$C0
    bne .L1
    lda.w #$0000
    pha
    pld
    sep #$20
    rep #$10
    jsr.w BattleGfxStepNext
    jmp.w BattleGfxMenuRunStep

; @routine C1:5C8E BattleGfxSlideListDown
; WHAT IT DOES: Menu step $17: the cursor has gone past the last row in the window: slides
; the list up by a row, four dots a frame.
; HOW: Each of 14 rows takes the value of the row after it, four dots further; the
; fifteenth gets what the first had, less $38. The kept cursor goes up too. With R held
; the rest of the slide is done at once after its first frame.
; WAITS: no; it is run again every frame, as often as $7BA8 says.
; Entry: nothing. Exit: 0 in A while it runs, else what the next step hands back.
    %at($C15C8E, $C15C75)
BattleGfxSlideListDown:
    lda.b battle_pad_held
    and.b #$10
    beq .L1
    lda.w list_scroll_frames
    cmp.b #$03
    bne .L1
    lda.b battle_pad_bare+1
    and.b #$0F
    sta.b battle_nmi_scratch_6
    lda.b battle_pad_repeating+1
    and.b #$F0
    ora.b battle_nmi_scratch_6
    sta.b battle_pad_repeating+1
    jmp.w BattleGfxSlideListDownHurry
.L1:
    lda.w held_mark_on
    beq .L2
    lda.w list_scroll_frames
    cmp.b #$01
    beq .L2
    ldx.w held_mark_y
    dex
    dex
    dex
    dex
    stx.w held_mark_y
.L2:
    sep #$10
    tdc
    tax
    rep #$20
    lda.w #$0100
    pha
    pld
    lda.b list_slide_table,x
    sta.w list_scroll_carried
.L3:
    lda.b list_slide_table+16,x
    clc
    adc.w #$0004
    sta.b list_slide_table,x
    sta.b list_slide_table+4,x
    sta.b list_slide_table+8,x
    sta.b list_slide_table+12,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.b #$E0
    bne .L3
    lda.w list_scroll_carried
    sec
    sbc.w #$0038
    jmp.w BattleGfxSlideEnd

; @routine C1:5CF4 BattleGfxSlideListUp
; WHAT IT DOES: Menu step $18: the cursor has gone past the first row in the window: slides
; the list down by a row, four dots a frame.
; HOW: From the end of the table back, each of 14 rows takes the value of the row before
; it, less 4; the first gets what the last had, $38 more. The kept cursor goes down too.
; With R held the rest of the slide is done at once after its first frame.
; WAITS: no; it is run again every frame, as often as $7BA8 says.
; Entry: nothing. Exit: 0 in A while it runs, else what the next step hands back.
    %at($C15CF4, $C15CDB)
BattleGfxSlideListUp:
    lda.b battle_pad_held
    and.b #$10
    beq .L1
    lda.w list_scroll_frames
    cmp.b #$03
    bne .L1
    lda.b battle_pad_bare+1
    and.b #$0F
    sta.b battle_nmi_scratch_6
    lda.b battle_pad_repeating+1
    and.b #$F0
    ora.b battle_nmi_scratch_6
    sta.b battle_pad_repeating+1
    jmp.w BattleGfxSlideListUpHurry
.L1:
    lda.w held_mark_on
    beq .L2
    lda.w list_scroll_frames
    cmp.b #$01
    beq .L2
    ldx.w held_mark_y
    inx
    inx
    inx
    inx
    stx.w held_mark_y
.L2:
    sep #$10
    ldx.b #$DC
    rep #$20
    lda.w #$0100
    pha
    pld
    lda.b list_slide_table+4,x
    sta.w list_scroll_carried
.L3:
    lda.b list_slide_table,x
    sec
    sbc.w #$0004
    sta.b list_slide_table+16,x
    sta.b list_slide_table+12,x
    sta.b list_slide_table+8,x
    sta.b list_slide_table+4,x
    txa
    sec
    sbc.w #$0010
    tax
    cpx.b #$FC
    bne .L3
    ldx.b #$00
    lda.w list_scroll_carried
    clc
    adc.w #$0038

; @routine C1:5D59 BattleGfxSlideEnd
; WHAT IT DOES: Puts in the row that a slide has freed and shows the new table. After the
; slide's last frame it takes the menu's next step.
; HOW: Four entries get the same value; the four rows of the table are copied to $4D83,
; where the display takes them. $7BA8 counts the frames; the step after this one runs in
; the same frame.
; WAITS: no.
; Entry: the scroll value and the offset of the row it is for.
; Exit: 0 in A and carry set while the slide goes on, else what the next step hands back.
    %at($C15D59, $C15D40)
BattleGfxSlideEnd:
    sta.b list_slide_table+12,x
    sta.b list_slide_table+8,x
    sta.b list_slide_table+4,x
    sta.b list_slide_table,x
    ldx.b #$00
.L1:
    lda.b list_slide_table,x
    sta.w list_slide_shown,x
    lda.b list_slide_table+4,x
    sta.w list_slide_shown+4,x
    lda.b list_slide_table+8,x
    sta.w list_slide_shown+8,x
    lda.b list_slide_table+12,x
    sta.w list_slide_shown+12,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.b #$C0
    bne .L1
    lda.w #$0000
    pha
    pld
    sep #$20
    rep #$10
    dec.w list_scroll_frames
    bne .L2
    jsr.w BattleGfxStepNext
    jmp.w BattleGfxMenuRunStep
.L2:
    rts
