; Where an animation begins and where it ends: a place at the figure that strikes and one
; at the figure that is struck.

; @routine C1:C435 BattleGfxFarBesideEnemy
; WHAT IT DOES: Works out a place well beside an enemy: 32 dots past its edge.
; HOW: Its middle, and half its width, four dots for each tile, with 32 more, to the side
; the member who strikes comes from. Returns with A still 16 bits wide, which its callers
; make up for by setting the width themselves.
; WAITS: no.
; Entry: the enemy's number times 2. Exit: the place at $14 and $16.
    %at($C1C435, $C1C3E6)
BattleGfxFarBesideEnemy:
    ply
    lda.w enemy_size_tiles,y
    asl a
    asl a
    sta.b display_scratch_3
    stz.b display_scratch_3+1
    rep #$20
    lda.b display_scratch_3
    clc
    adc.w #$0020
    sta.b display_scratch_3
    tdc
    sep #$20
    phx
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.w member_facing_right,x
    and.b #$01
    bne .L1
    rep #$20
    lda.w enemy_middle_x,y
    clc
    adc.b display_scratch_3
    sta.b display_scratch_3
    lda.w enemy_feet_y,y
    sta.b display_scratch_4
    tdc
    plx
    rts
.L1:
    rep #$20
    lda.w enemy_middle_x,y
    sec
    sbc.b display_scratch_3
    sta.b display_scratch_3
    lda.w enemy_feet_y,y
    sta.b display_scratch_4
    tdc
    plx
    rts

; @routine C1:C47D BattleGfxPickRise
; WHAT IT DOES: Picks how much higher than usual animations are placed at a member.
; HOW: 12 dots up while $64BA is not 0, none otherwise; the word goes to $18.
; WAITS: no.
; Entry: the high byte of A, always 0. Exit: nothing.
    %at($C1C47D, $C1C42E)
BattleGfxPickRise:
    lda.w party_in_armour
    beq .L1
    ldy.w #$FFF4
    bra .L2
.L1:
    tay
.L2:
    sty.b display_scratch_5
    rts

; @routine C1:C48B BattleGfxPlaceAtStruck
; WHAT IT DOES: Works out the animation's place at the figure that is struck.
; HOW: Sets $14 to 1 for that end and hands over the figure at $12.
; WAITS: no.
; Entry: the high byte of A, always 0, and the animation's slot. Exit: the place at $14
; and $16.
    %at($C1C48B, $C1C43C)
BattleGfxPlaceAtStruck:
    jsr.w BattleGfxPickRise
    lda.b #$01
    sta.b display_scratch_3
    lda.b display_scratch_2
    bra BattleGfxPlaceAtFigure

; @routine C1:C496 BattleGfxPlaceAtStriker
; WHAT IT DOES: Works out the animation's place at the figure that strikes.
; HOW: Sets $14 to 0 for that end and hands over the figure at $10.
; WAITS: no.
; Entry: the high byte of A, always 0, and the animation's slot. Exit: the place at $14
; and $16.
    %at($C1C496, $C1C447)
BattleGfxPlaceAtStriker:
    jsr.w BattleGfxPickRise
    stz.b display_scratch_3
    lda.b display_scratch_1

; @routine C1:C49D BattleGfxPlaceAtFigure
; WHAT IT DOES: Works out where at a figure an animation's picture belongs.
; HOW: The top three bits of the script's second byte pick the way. At a member: his
; feet less the picture's height, his middle, his middle less 8 dots each way, 24 dots
; beside him at the struck end (kept between 0 and 252 across), or a place kept from
; before. At an enemy: its feet less the picture's height, its middle, its upper edge, 16
; or 32 dots past its edge, or the kept place. The sides follow the way the member who
; strikes looks. A member's places are raised by the word at $18, an enemy's are not. The
; ways to the side of an enemy return with A still 16 bits wide, as its callers allow
; for.
; WAITS: no.
; Entry: the figure, the animation's slot, and whether bit 7 of the figure is set, for an
; enemy; $14 is 0 for the end that strikes; the script's pointer at $22. Exit: the place
; at $14 and $16.
    %at($C1C49D, $C1C44E)
BattleGfxPlaceAtFigure:
    sta.w figure_place_scratch
    bpl .L1
    jmp.w .L17
.L1:
    asl a
    tay
    phy
    ldy.w #$0001
    lda.b [display_scratch_10],y
    and.b #$E0
    beq .L10
    cmp.b #$20
    beq .L9
    cmp.b #$40
    beq .L4
    cmp.b #$E0
    beq .L2
    cmp.b #$80
    beq .L12
    cmp.b #$C0
    beq .L12
    cmp.b #$A0
    bne .L3
    lda.b display_scratch_3
    beq .L5
    rep #$20
    lda.w layer3_middle_x
    sta.b display_scratch_3
    lda.w layer3_middle_y
    sta.b display_scratch_4
    tdc
    sep #$20
    ply
    rts
.L2:
    jmp.w .L16
.L3:
    bra .L5
.L4:
    lda.b #$10
    sta.b display_scratch_4
    stz.b display_scratch_4+1
    bra .L11
.L5:
    stz.w figure_place_scratch
    stz.w figure_place_scratch+1
.L6:
    ply
    rep #$20
    lda.w member_middle_x,y
    clc
    adc.w figure_place_scratch
    bpl .L7
    tdc
    bra .L8
.L7:
    cmp.w #$00FC
    bcc .L8
    lda.w #$00FC
.L8:
    sta.b display_scratch_3
    lda.w member_feet_y,y
    clc
    adc.b display_scratch_5
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
.L9:
    bra .L15
.L10:
    lda.w slot_height,x
    asl a
    asl a
    asl a
    sta.b display_scratch_4
    stz.b display_scratch_4+1
.L11:
    ply
    rep #$20
    lda.w member_middle_x,y
    sta.b display_scratch_3
    lda.w member_feet_y,y
    clc
    adc.w #$0008
    sec
    sbc.b display_scratch_4
    clc
    adc.b display_scratch_5
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
.L12:
    phx
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.w member_facing_right,x
    and.b #$01
    beq .L13
    ldx.w #$FFE8
    bra .L14
.L13:
    ldx.w #$0018
.L14:
    stx.w figure_place_scratch
    plx
    lda.b display_scratch_3
    beq .L5
    bra .L6
.L15:
    ply
    rep #$20
    lda.w member_middle_x,y
    sta.b display_scratch_3
    lda.w member_middle_y,y
    clc
    adc.b display_scratch_5
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
.L16:
    ply
    rep #$20
    lda.w member_middle_x,y
    sec
    sbc.w #$0008
    sta.b display_scratch_3
    lda.w member_middle_y,y
    clc
    adc.b display_scratch_5
    sec
    sbc.w #$0008
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
.L17:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tay
    phy
    ldy.w #$0001
    lda.b [display_scratch_10],y
    and.b #$E0
    beq .L20
    cmp.b #$20
    beq .L19
    cmp.b #$40
    beq .L18
    cmp.b #$80
    beq .L22
    cmp.b #$C0
    beq .L21
    cmp.b #$A0
    bne .L19
    rep #$20
    lda.w layer3_middle_x
    sta.b display_scratch_3
    lda.w layer3_middle_y
    sta.b display_scratch_4
    tdc
    sep #$20
    ply
    rts
.L18:
    jmp.w .L24
.L19:
    jmp.w .L26
.L20:
    jmp.w .L25
.L21:
    jmp.w BattleGfxFarBesideEnemy
.L22:
    ply
    lda.w enemy_size_tiles,y
    asl a
    asl a
    clc
    adc.b #$10
    sta.b display_scratch_3
    stz.b display_scratch_3+1
    phx
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.w member_facing_right,x
    and.b #$01
    bne .L23
    rep #$20
    lda.w enemy_middle_x,y
    clc
    adc.b display_scratch_3
    sta.b display_scratch_3
    lda.w enemy_feet_y,y
    sta.b display_scratch_4
    tdc
    plx
    rts
.L23:
    rep #$20
    lda.w enemy_middle_x,y
    sec
    sbc.b display_scratch_3
    sta.b display_scratch_3
    lda.w enemy_feet_y,y
    sta.b display_scratch_4
    tdc
    plx
    rts
.L24:
    ply
    rep #$20
    lda.w enemy_middle_x,y
    sta.b display_scratch_3
    lda.w enemy_top_y,y
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
.L25:
    lda.w slot_height,x
    asl a
    asl a
    asl a
    sta.b display_scratch_4
    stz.b display_scratch_4+1
    ply
    rep #$20
    lda.w enemy_middle_x,y
    sta.b display_scratch_3
    lda.w enemy_feet_y,y
    clc
    adc.w #$0008
    sec
    sbc.b display_scratch_4
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
.L26:
    ply
    rep #$20
    lda.w enemy_middle_x,y
    sta.b display_scratch_3
    lda.w enemy_middle_y,y
    sta.b display_scratch_4
    tdc
    sep #$20
    rts
