; Where the party stands on the battlefield, and setting it out when a battle begins.

; @routine C1:3A23 BattleGfxPlaceParty
; WHAT IT DOES: Turns each party member's place across the ground into a place on the
; screen, if it has changed.
; HOW: $61C9 in the member's 32 bytes is the place, $61CB the one last seen, $61B9 the
; line he stands on, $61B7 the result.
; WAITS: no.
; Entry: A, only handed on. Exit: 0 if anybody was moved, else A as it came.
    %at($C13A23, $C139FE)
BattleGfxPlaceParty:
    ldx.w member_ground_x
    cpx.w member_ground_x_shown
    beq .L1
    stx.w member_ground_x_shown
    stx.b battle_nmi_scratch_6
    lda.w member_y
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxGroundToScreen
    stx.w member_x
.L1:
    ldx.w member_1_ground_x
    cpx.w member_1_ground_x_shown
    beq .L2
    stx.w member_1_ground_x_shown
    stx.b battle_nmi_scratch_6
    lda.w member_1_y
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxGroundToScreen
    stx.w member_1_x
.L2:
    ldx.w member_2_ground_x
if !JP == 0
    cpx.w member_2_ground_x_shown
else
    cpx.w jp_member_2_ground_x_shown
endif
    beq .L3
if !JP == 0
    stx.w member_2_ground_x_shown
else
    stx.w jp_member_2_ground_x_shown
endif
    stx.b battle_nmi_scratch_6
    lda.w member_2_y
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxGroundToScreen
    stx.w member_2_x
.L3:
    ldx.w member_3_ground_x
    cpx.w member_3_ground_x_shown
    beq .L4
    stx.w member_3_ground_x_shown
    stx.b battle_nmi_scratch_6
    lda.w member_3_y
    sta.b battle_nmi_scratch_1
    jsr.w BattleGfxGroundToScreen
    stx.w member_3_x
.L4:
    rts

; @routine C1:3A84 BattleGfxGroundToScreen
; WHAT IT DOES: Where on the screen a place on the ground is: the nearer the line is to
; the bottom of the screen, the farther apart things stand.
; HOW: The place is measured from $100, the middle. That way times the line plus 104,
; over 256, is added to $78, the middle for a sprite. The multiplier takes only plain
; numbers, so one to the left is turned over before and after.
; WAITS: no.
; Entry: $36 the place, 9 bits; $2C the line. Exit: A 0; X the place on the screen.
    %at($C13A84, $C13A5F)
BattleGfxGroundToScreen:
    stz.b battle_nmi_scratch_1+1
    lda.b battle_nmi_scratch_1
    clc
    adc.b #$68
    sta.b battle_nmi_scratch_1
    rep #$20
    lda.b battle_nmi_scratch_6
    and.w #$01FF
    sec
    sbc.w #$0100
    sta.b battle_nmi_scratch_2
    lda.b battle_nmi_scratch_2
    bpl .L1
    eor.w #$FFFF
    sta.b battle_nmi_scratch_2
    jsr.w BattleGfxMultiplyWordByByte
    lda.b battle_nmi_scratch_3+1
    eor.w #$FFFF
    bra .L2
.L1:
    jsr.w BattleGfxMultiplyWordByByte
    lda.b battle_nmi_scratch_3+1
.L2:
    clc
    adc.w #$0078
    tax
    tdc
    sep #$20
    rts

if !JP == 0
; @routine C1:3ABB BattleGfxSetOutPartyLines
; WHAT IT DOES: Puts the party members on their lines, facing the right way, then goes on
; to the rest of setting out the party.
; HOW: The tables at C2:CF03 and C2:E43E have a row for each of the four kinds of
; formation, $201F, and one more for battle background $2C, which reads past the end of
; the second table. The Japanese version does the same in the middle of
; BattleGfxSetOutParty.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the indexes. Exit: $80.
    %at($C13ABB, $C13ABB)
BattleGfxSetOutPartyLines:
    lda.w battle_background_shown
    cmp.b #$2C
    bne .L1
    lda.b #$04
    bra .L2
.L1:
    lda.w battle_formation_kind
.L2:
    asl a
    asl a
    tax
    lda.l member_lines,x
    tay
    sty.w member_y
    lda.l member_lines+1,x
    tay
    sty.w member_1_y
    lda.l member_lines+2,x
    tay
    sty.w member_2_y
    lda.l member_lines+3,x
    tay
    sty.w member_3_y
    lda.l formation_flips,x
    sta.w member_flips
    lda.l formation_flips+1,x
    sta.w member_1_flips
    lda.l formation_flips+2,x
    sta.w member_2_flips
    lda.l formation_flips+3,x
    sta.w member_3_flips
endif

; @routine C1:3B08 BattleGfxSetOutParty
; WHAT IT DOES: Sets out the party for a battle: looks, places, palettes and poses.
; HOW: Each member has 32 bytes from $61B7 on. The kind of formation, $201F, picks the
; places across from C2:CF17 and the back row's step from C2:CEE3. The remembered place
; at $61CB is made one off, so that the first pass works out the screen place. In
; formations $23E and $23F the first member stands on line $68. $6246 has a place and a
; line for each member that take the tables' place where the first is not $FFFF. The
; members get sprite palettes 4 to 7 and pose row 6, and the frame counter starts
; again.
; WAITS: no.
; Entry: nothing. Exit: $80.
    %at($C13B08, $C13A96)
BattleGfxSetOutParty:
    jsl BattleGfxBuildSpriteBitTables
    stz.b display_scratch_1
    lda.w party_display_records
    sta.w member_look_shown
    ldx.w #$0000
    jsr.w BattleGfxLoadLook
    lda.b #$01
    sta.b display_scratch_1
    lda.w party_display_records+32
    sta.w member_look_shown+1
    ldx.w #$2000
    jsr.w BattleGfxLoadLook
    lda.b #$02
    sta.b display_scratch_1
    lda.w party_display_records+64
    sta.w member_look_shown+2
    ldx.w #$4000
    jsr.w BattleGfxLoadLook
    lda.b #$03
    sta.b display_scratch_1
    lda.w party_display_records+96
    sta.w member_look_shown+3
    ldx.w #$6000
    jsr.w BattleGfxLoadLook
    lda.b #$D0
    sta.b display_scratch_8
    lda.w battle_formation_kind
    asl a
    asl a
    tax
    lda.l formation_sides,x
    sta.w member_facing_right
    lda.l formation_sides+1,x
    sta.w member_facing_right+1
    lda.l formation_sides+2,x
    sta.w member_facing_right+2
    lda.l formation_sides+3,x
    sta.w member_facing_right+3
    lda.w battle_formation_kind
    asl a
    asl a
    asl a
    tax
    rep #$20
    lda.l member_ground_places,x
    sta.w member_ground_x
    inc a
    sta.w member_ground_x_shown
    lda.w member_row
    and.w #$00FF
    beq .L1
    sep #$20
    lda.b #$01
    sta.w member_row
    rep #$20
    lda.w member_ground_x
    clc
    adc.l back_row_steps,x
    sta.w member_ground_x
.L1:
    lda.l member_ground_places+2,x
    sta.w member_1_ground_x
    inc a
    sta.w member_1_ground_x_shown
    lda.w party_display_records+55
    and.w #$00FF
    beq .L2
    sep #$20
    lda.b #$01
    sta.w party_display_records+55
    rep #$20
    lda.w member_1_ground_x
    clc
    adc.l back_row_steps+2,x
    sta.w member_1_ground_x
.L2:
    lda.l member_ground_places+4,x
    sta.w member_2_ground_x
    inc a
if !JP == 0
    sta.w member_2_ground_x_shown
else
    sta.w jp_member_2_ground_x_shown
endif
    lda.w party_display_records+87
    and.w #$00FF
    beq .L3
    sep #$20
    lda.b #$01
    sta.w party_display_records+87
    rep #$20
    lda.w member_2_ground_x
    clc
    adc.l back_row_steps+4,x
    sta.w member_2_ground_x
.L3:
    lda.l member_ground_places+6,x
    sta.w member_3_ground_x
    inc a
    sta.w member_3_ground_x_shown
    lda.w party_display_records+119
    and.w #$00FF
    beq .L4
    sep #$20
    lda.b #$01
    sta.w party_display_records+119
    rep #$20
    lda.w member_3_ground_x
    clc
    adc.l back_row_steps+6,x
    sta.w member_3_ground_x
.L4:
    stz.w member_shift_y_b+1
    stz.w member_1_shift_y_b+1
    stz.w member_2_shift_y_b+1
    stz.w member_3_shift_y_b+1
    tdc
    sep #$20
if !JP
    lda.w battle_background_shown
    cmp.b #$2C
    bne .J1
    lda.b #$04
    bra .J2
.J1:
    lda.w battle_formation_kind
.J2:
    asl a
    asl a
    tax
    lda.l member_lines,x
    tay
    sty.w member_y
    lda.l member_lines+1,x
    tay
    sty.w member_1_y
    lda.l member_lines+2,x
    tay
    sty.w member_2_y
    lda.l member_lines+3,x
    tay
    sty.w member_3_y
    lda.l formation_flips,x
    sta.w member_flips
    lda.l formation_flips+1,x
    sta.w member_1_flips
    lda.l formation_flips+2,x
    sta.w member_2_flips
    lda.l formation_flips+3,x
    sta.w member_3_flips
endif
    ldx.w battle_formation
    cpx.w #$023E
    beq .L5
    cpx.w #$023F
    bne .L6
.L5:
    ldy.w #$0068
    sty.w member_y
.L6:
    tdc
    tax
    tay
    rep #$20
.L7:
    lda.w member_places_given,x
    cmp.w #$FFFF
    beq .L8
    clc
    adc.w #$0080
    sta.w member_ground_x,y
    lda.w member_places_given+2,x
    sta.w member_y,y
.L8:
    inx
    inx
    inx
    inx
    tya
    clc
    adc.w #$0020
    tay
    cpy.w #$0080
    bne .L7
    tdc
    sep #$20
    lda.b #$08
    sta.w member_palette
    lda.b #$0A
    sta.w member_1_palette
    lda.b #$0C
    sta.w member_2_palette
    lda.b #$0E
    sta.w member_3_palette
    lda.b #$30
    sta.w member_priority
    sta.w member_1_priority
    sta.w member_2_priority
    sta.w member_3_priority
    lda.b #$06
    sta.w member_usual_pose_row
    sta.w member_1_usual_pose_row
    sta.w member_2_usual_pose_row
    sta.w member_3_usual_pose_row
    ldx.b zero_word
    stx.w member_asked_pose_row
    stx.w member_1_asked_pose_row
    stx.w member_2_asked_pose_row
    stx.w member_3_asked_pose_row
    tdc
    sta.w battle_frame_count

; @routine C1:3CA5 BattleGfxStaggerSteps
; WHAT IT DOES: Starts the four members' step counters two apart, so that they do not
; move in time with each other, and goes on to look for an empty place in the party.
; HOW: $61C2 in each member's 32 bytes.
; WAITS: no.
; Entry: the first counter's value. Exit: $80.
    %at($C13CA5, $C13C80)
BattleGfxStaggerSteps:
    sta.w member_step_count
    inc a
    inc a
    sta.w member_1_step_count
    inc a
    inc a
    sta.w member_2_step_count
    inc a
    inc a
    sta.w member_3_step_count
    tdc
    tax
    tay

; @routine C1:3CBA BattleGfxFindEmptyPlace
; WHAT IT DOES: Looks for the first of the party's four places that nobody has.
; HOW: $2EAE is $FF for nobody. The loop's end is in BattleGfxFindEmptyPlaceNext, which
; comes back here.
; WAITS: no.
; Entry: X the offset of the place looked at, 32 bytes each; Y its number; the high byte
; of A, always 0, goes into the next offset. Exit: $80.
    %at($C13CBA, $C13C95)
BattleGfxFindEmptyPlace:
    lda.w party_display_records,x
    cmp.b #$FF
    beq BattleGfxUseSparePalette
    iny
    txa
    clc
    adc.b #$20
    tax
    cpx.w #$0080

; @routine C1:3CCA BattleGfxFindEmptyPlaceNext
; WHAT IT DOES: The end of the loop that looks for an empty place: goes round again, or
; takes place 0 if all four are filled.
; HOW: A branch back, or on.
; WAITS: no.
; Entry: A, X and Y for the next round; Z set after the last place. Exit: $80.
    %at($C13CCA, $C13CA5)
BattleGfxFindEmptyPlaceNext:
    bne BattleGfxFindEmptyPlace
    tdc
    tay

; @routine C1:3CCE BattleGfxUseSparePalette
; WHAT IT DOES: Notes the sprite palette of the party's empty place as free for other
; things, and turns round the members who face the other way.
; HOW: $64D4 gets the palette as attribute bits, from C2:E45E. While $64BA is set the 12
; colours at C2:CFD4 go into that palette, both copies. Then a bit of $2F47 for each
; member turns over his mirroring at $61BE and his side at $7B10.
; WAITS: no.
; Entry: Y the empty place, 0 to 3; the high byte of A, always 0, goes into the index.
; Exit: $80.
    %at($C13CCE, $C13CA9)
BattleGfxUseSparePalette:
    tyx
    lda.l member_sprite_palettes,x
    sta.w spare_sprite_palette
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.w party_in_armour
    beq .L2
    lda.b #$18
    sta.b display_scratch_1
    tdc
    tax
.L1:
    lda.l spare_palette_colours,x
    sta.w member_colours_plain,y
    sta.w member_palettes,y
    inx
    iny
    dec.b display_scratch_1
    bne .L1
.L2:
    lda.w members_turned_round
    sta.b display_scratch_1
    tdc
    tax
    tay
.L3:
    lsr.b display_scratch_1
    bcc .L4
    lda.w member_facing_right,x
    eor.b #$01
    sta.w member_facing_right,x
    lda.w member_flips,y
    eor.b #$40
    sta.w member_flips,y
.L4:
    tya
    clc
    adc.b #$20
    tay
    inx
    cpx.w #$0004
    bne .L3
    rts

; @routine C1:3D20 BattleGfxRedoPartySetOut
; WHAT IT DOES: Sets out the party again.
; HOW: A call and nothing else.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into indexes. Exit: nothing.
    %at($C13D20, $C13CFB)
BattleGfxRedoPartySetOut:
if !JP == 0
    jsr.w BattleGfxSetOutPartyLines
else
    jsr.w BattleGfxSetOutParty
endif
    rts

; @routine C1:3D24 BattleGfxStartParty
; WHAT IT DOES: Sets out the party when the battle display starts, and brings all four
; members' colours and status pictures up to date at once.
; HOW: The two routines for that do one member a call and are meant for the frame
; interrupt, so they are called four times here with the frame counters at $98 and $0E
; moved on by hand, the first beginning one back.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into indexes. Exit: nothing.
    %at($C13D24, $C13CFF)
BattleGfxStartParty:
if !JP == 0
    jsr.w BattleGfxSetOutPartyLines
else
    jsr.w BattleGfxSetOutParty
endif
    jsr.w BattleGfxPlaceParty
    lda.b #$04
    dec.w battle_frame_count
.L1:
    pha
    jsr.w BattleGfxShowStatusColours
    jsr.w BattleGfxShowStatusPicture
    inc.w battle_frame_count
    inc.b battle_clock
    pla
    dec a
    bne .L1
    rts
