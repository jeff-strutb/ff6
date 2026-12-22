; The party members' colours as their status changes them.

; @routine C1:2DD0 BattleGfxShowStatusColours
; WHAT IT DOES: Sets one party member's colours for this frame by his status, one member a
; frame in turn.
; HOW: Starts from the plain colours. While a change of his figure is under way, which
; $61CD counts down by two, the outline glows in that colour and nothing else counts; at
; 0 the next change may start. Petrify and freeze each have a set of fixed colours.
; Poison, zombie and berserk change two skin colours, the first of them alone. Failing
; those the outline glows for the first of reflect, safe, shell, stop, haste and slow.
; WAITS: no.
; Entry: a = high byte always 0. Exit: the last value used, not looked at.
    %at($C12DD0, $C12DAB)
BattleGfxShowStatusColours:
    lda.w battle_frame_count
    inc a
    and.b #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    phy
    ldx.w #$0018
.L1:
    lda.w member_colours_plain,y
    sta.w member_palettes,y
    iny
    dex
    bne .L1
    ply
    lda.w member_change_count,y
    beq .L3
    dec a
    dec a
    sta.w member_change_count,y
    bne .L2
    stz.w member_change_busy
.L2:
    lda.b #$05
    jsr.w BattleGfxGlowForChange
    jmp.w .L16
.L3:
    rep #$20
    lda.w party_display_records+19,y
    sta.b battle_nmi_scratch_6
    lda.w party_display_records+21,y
    sta.b battle_nmi_scratch_7
    tdc
    sep #$20
    lda.b battle_nmi_scratch_6
    and.b #$40
    beq .L5
    tdc
    tax
.L4:
    lda.l petrify_colours,x
if !JP == 0
    sta.w member_palettes+2,y
else
    sta.w jp_member_palettes+2,y
endif
    iny
    inx
    cpx.w #$0016
    bne .L4
    jmp.w .L16
.L5:
    lda.b battle_nmi_scratch_7+1
    and.b #$02
    beq .L7
    tdc
    tax
    phy
.L6:
    lda.l freeze_colours,x
if !JP == 0
    sta.w member_palettes+2,y
else
    sta.w jp_member_palettes+2,y
endif
    iny
    inx
    cpx.w #$0016
    bne .L6
    ply
.L7:
    lda.b battle_nmi_scratch_6
    and.b #$04
    beq .L8
    tdc
    jsr.w BattleGfxShowSkinColours
    bra .L16
.L8:
    lda.b battle_nmi_scratch_6
    and.b #$02
    beq .L9
    lda.b #$01
    jsr.w BattleGfxShowSkinColours
    bra .L16
.L9:
    lda.b battle_nmi_scratch_6+1
    and.b #$10
    beq .L10
    lda.b #$02
    jsr.w BattleGfxShowSkinColours
    bra .L16
.L10:
    lda.b battle_nmi_scratch_7
    bpl .L11
    tdc
    jsr.w BattleGfxGlowForStatus
    bra .L16
.L11:
    and.b #$40
    beq .L12
    lda.b #$01
    jsr.w BattleGfxGlowForStatus
    bra .L16
.L12:
    lda.b battle_nmi_scratch_7
    and.b #$20
    beq .L13
    lda.b #$02
    jsr.w BattleGfxGlowForStatus
    bra .L16
.L13:
    lda.b battle_nmi_scratch_7
    and.b #$10
    beq .L14
    lda.b #$07
    jsr.w BattleGfxGlowForStatus
    bra .L16
.L14:
    lda.b battle_nmi_scratch_7
    and.b #$08
    beq .L15
    lda.b #$03
    jsr.w BattleGfxGlowForStatus
    bra .L16
.L15:
    lda.b battle_nmi_scratch_7
    and.b #$04
    beq .L16
    lda.b #$04
    jsr.w BattleGfxGlowForStatus
    bra .L16
.L16:
    rts

; @routine C1:2EB2 BattleGfxGlowForChange
; WHAT IT DOES: Makes a member's outline glow while his figure changes.
; HOW: The countdown of the change is the clock of the glow, four times as fast. Runs on
; into BattleGfxGlow.
; WAITS: no.
; Entry: a = which colour, y = the member's offset. Exit: 0.
    %at($C12EB2, $C12E8D)
BattleGfxGlowForChange:
    pha
    lda.w member_change_count,y
    asl a
    asl a
    clc
    adc.b #$40
    sta.b battle_nmi_scratch_1
    pla
    bra BattleGfxGlow

; @routine C1:2EC0 BattleGfxGlowForStatus
; WHAT IT DOES: Makes a member's outline glow for a status.
; HOW: The frame counter is the clock. Runs on into BattleGfxGlow.
; WAITS: no.
; Entry: a = which colour, y = the member's offset. Exit: 0.
    %at($C12EC0, $C12E9B)
BattleGfxGlowForStatus:
    pha
    lda.b battle_clock
    sta.b battle_nmi_scratch_1
    pla

; @routine C1:2EC6 BattleGfxGlow
; WHAT IT DOES: Sets the outline colour of a member to a hue that swells and fades.
; HOW: The clock's bits 2 to 5 give the depth, 0 to 30, and bit 6 whether it goes up or
; down. The two low bits, added in from C2:E3AA, set the four members apart, whose
; turns come one a frame. Then the depth is taken off all three parts of the hue at
; C2:E3BA, none below 0.
; WAITS: no.
; Entry: a = which colour, y = the member's offset, $2C = the clock. Exit: 0.
    %at($C12EC6, $C12EA1)
BattleGfxGlow:
    pha
    lda.b battle_nmi_scratch_1
    and.b #$03
    tax
    lda.l glow_member_step,x
    clc
    adc.b battle_nmi_scratch_1
    sta.b battle_nmi_scratch_6
    and.b #$40
    beq .L1
    lda.b battle_nmi_scratch_6
    and.b #$3C
    lsr a
    sta.b battle_nmi_scratch_1
    lda.b #$1F
    sec
    sbc.b battle_nmi_scratch_1
    sta.b battle_nmi_scratch_1
    stz.b battle_nmi_scratch_1+1
    bra .L2
.L1:
    lda.b battle_nmi_scratch_6
    and.b #$3C
    lsr a
    sta.b battle_nmi_scratch_1
    stz.b battle_nmi_scratch_1+1
.L2:
    pla
    asl a
    tax
    rep #$20
    jsr.w BattleGfxSpreadAmount
    lda.l glow_colours,x
    jsr.w BattleGfxDarkenColour
if !JP == 0
    sta.w member_palettes+2,y
else
    sta.w jp_member_palettes+2,y
endif
    tdc
    sep #$20
    rts

; @routine C1:2F0A BattleGfxShowSkinColours
; WHAT IT DOES: Sets the two skin colours of a member for a status.
; HOW: Pairs of colours at C2:E3AE: poison, zombie, berserk.
; WAITS: no.
; Entry: a = which pair, y = the member's offset. Exit: 0.
    %at($C12F0A, $C12EE5)
BattleGfxShowSkinColours:
    asl a
    asl a
    tax
    rep #$20
    lda.l status_skin_colours,x
    sta.w member_palettes+12,y
    lda.l status_skin_colours+2,x
if !JP == 0
    sta.w member_palettes+14,y
else
    sta.w jp_member_palettes+14,y
endif
    tdc
    sep #$20
    rts
