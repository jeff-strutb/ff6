; The maps of animations that are drawn on background layers.

; @routine C1:9EC3 BattleGfxClearLayer1MapsFar
; WHAT IT DOES: Empties layer 1's animation maps, for callers in the other bank.
; HOW: A far door to the routine of this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19EC3, $C19E74)
BattleGfxClearLayer1MapsFar:
    jsr.w BattleGfxClearLayer1Maps
    rtl

; @routine C1:9EC7 BattleGfxClearLayer1Maps
; WHAT IT DOES: Empties the work RAM where layer 1's animation frames are laid out.
; HOW: 8 KB from $7F:C400 on, filled with the empty tile $2EE, four places at a time.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C19EC7, $C19E78)
BattleGfxClearLayer1Maps:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    tdc
    tax
    lda.w #$02EE
.L1:
    sta.w layer1_frame_maps,x
    sta.w layer1_frame_maps+2048,x
    sta.w layer1_frame_maps+4096,x
    sta.w layer1_frame_maps+6144,x
    inx
    inx
    cpx.w #$0800
    bne .L1
    tdc
    sep #$20
    plb
    rts

; @routine C1:9EEB BattleGfxClearLayer3Maps
; WHAT IT DOES: Empties the work RAM where layer 3's animation frames are laid out.
; HOW: 5 KB from $7F:E400 on, filled with the empty tile $1EE, four places at a time.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C19EEB, $C19E9C)
BattleGfxClearLayer3Maps:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    tdc
    tax
    lda.w #$01EE
.L1:
    sta.w layer3_frame_maps,x
    sta.w layer3_frame_maps+1280,x
    sta.w layer3_frame_maps+2560,x
    sta.w layer3_frame_maps+3840,x
    inx
    inx
    cpx.w #$0500
    bne .L1
    tdc
    sep #$20
    plb
    rts

; @routine C1:9F0F BattleGfxFaceMapsByTarget
; WHAT IT DOES: Decides whether the animation's maps are mirrored, going by the target.
; HOW: Finds the target in $0012 and goes on into the common part.
; WAITS: no.
; Entry: only the high byte of `kept` counts, 0. Exit: nothing.
    %at($C19F0F, $C19EC0)
BattleGfxFaceMapsByTarget:
    jsr.w BattleGfxWhoActs
    jsr.w BattleGfxWhoIsAimedAt
    lda.b display_scratch_2
    bra BattleGfxFaceMaps

; @routine C1:9F19 BattleGfxFaceMapsByActor
; WHAT IT DOES: Decides whether the animation's maps are mirrored, going by who acts.
; HOW: Finds the actor in $0010 and goes on into the common part.
; WAITS: no.
; Entry: only the high byte of `kept` counts, 0. Exit: nothing.
    %at($C19F19, $C19ECA)
BattleGfxFaceMapsByActor:
    jsr.w BattleGfxWhoActs
    lda.b display_scratch_1

; @routine C1:9F1E BattleGfxFaceMaps
; WHAT IT DOES: Mirrors the animation's maps when a battler looks to the right.
; HOW: Party member: $7B10 is not 0. Enemy: bit 0 of $80F3 and of $617E are alike.
; Mirrored means $10 in $0028, the second half of the column table, and the tile's
; mirror bit in $0029; else both are 0.
; WAITS: no.
; Entry: the battler, and whether bit 7 of his number is set, an enemy. Exit: nothing.
    %at($C19F1E, $C19ECF)
BattleGfxFaceMaps:
    bmi .L3
    tax
    lda.w member_facing_right,x
    beq .L2
.L1:
    lda.b #$10
    sta.b display_scratch_13
    lda.b #$40
    sta.b display_scratch_13+1
    rts
.L2:
    stz.b display_scratch_13
    stz.b display_scratch_13+1
    rts
.L3:
    and.b #$7F
    sec
    sbc.b #$04
    asl a
    tax
    lda.w enemy_facing,x
    eor.w enemy_mirror_now,x
    and.b #$01
    beq .L1
    bra .L2

; @routine C1:9F47 BattleGfxMakeLayer3Maps
; WHAT IT DOES: Lays out all frames of layer 3's animation as maps.
; HOW: Finds the way they look, empties the maps, and hands the common part the place
; $7F:E400 and the flags for palette 4 in front.
; WAITS: no.
; Entry: the animation's header in $7AEA; the high byte of `kept` is 0. Exit: 0.
    %at($C19F47, $C19EF8)
BattleGfxMakeLayer3Maps:
    jsr.w BattleGfxFaceMapsByActor
    jsr.w BattleGfxClearLayer3Maps
    lda.b #$D1
    sta.b display_scratch_2
    lda.b #$7F
    sta.b display_scratch_4
    lda.b #$30
    sta.b display_scratch_14
    ldx.w #$E400
    bra BattleGfxLayOutFrames

; @routine C1:9F5E BattleGfxMakeLayer1Maps
; WHAT IT DOES: Lays out all frames of layer 1's animation as maps.
; HOW: Empties the maps and hands the common part the place $7F:C400. Which way they
; look was decided before.
; WAITS: no.
; Entry: map flags for every tile; the animation's header in $7AEA. Exit: 0.
    %at($C19F5E, $C19F0F)
BattleGfxMakeLayer1Maps:
    pha
    jsr.w BattleGfxClearLayer1Maps
    lda.b #$D1
    sta.b display_scratch_2
    lda.b #$7F
    sta.b display_scratch_4
    pla
    sta.b display_scratch_14
    ldx.w #$C400

; @routine C1:9F70 BattleGfxLayOutFrames
; WHAT IT DOES: Turns an animation's frames from their packed list into maps of 16 by 16
; tiles of 16 dots, $200 bytes each.
; HOW: A frame's list goes from its pointer in D4:DF3C to the next frame's. It holds two
; bytes a tile, in bank $D1: column and row, then the number (its low three bits are the
; column in the tile sheet, the next three the row) with the two mirror bits on top. Two
; $FF bytes end a frame early. The column goes through a table whose second half runs
; backwards, for mirrored maps.
; WAITS: no.
; Entry: where in bank $7F the maps go; $7AEA the header, $0028 and $0029 the mirroring,
; $002A flags for every tile. Exit: 0.
    %at($C19F70, $C19F21)
BattleGfxLayOutFrames:
    stx.b display_scratch_3
    lda.w frames_and_tiles
    and.b #$3F
    sta.w frames_and_tiles
.L1:
    rep #$20
    lda.w first_frame
    asl a
    tax
    lda.l frame_pointers,x
    sta.b display_scratch_1
    lda.l frame_pointers+2,x
    sta.b display_scratch_6
    tdc
    sep #$20
    tay
.L2:
    ldx.b display_scratch_1
    cpx.b display_scratch_6
    beq .L5
    lda.b [display_scratch_1]
    cmp.b #$FF
    beq .L4
.L3:
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b display_scratch_13
    tax
    lda.l frame_columns,x
    sta.b display_scratch_10
    stz.b display_scratch_10+1
    lda.b [display_scratch_1]
    and.b #$0F
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b display_scratch_10
    tay
    inc.b display_scratch_1
    tdc
    sep #$20
    lda.b [display_scratch_1]
    and.b #$07
    asl a
    sta.b display_scratch_11
    lda.b [display_scratch_1]
    and.b #$38
    asl a
    asl a
    clc
    adc.b display_scratch_11
    sta.b [display_scratch_3],y
    iny
    lda.b [display_scratch_1]
    and.b #$C0
    eor.b display_scratch_13+1
    ora.b display_scratch_14
    sta.b [display_scratch_3],y
    ldx.b display_scratch_1
    inx
    stx.b display_scratch_1
    jmp.w .L2
.L4:
    phy
    ldy.w #$0001
    lda.b [display_scratch_1],y
    ply
    cmp.b #$FF
    beq .L5
    lda.b #$FF
    bra .L3
.L5:
    rep #$20
    lda.b display_scratch_3
    clc
    adc.w #$0200
    sta.b display_scratch_3
    inc.w first_frame
    tdc
    sep #$20
    dec.w frames_and_tiles
    beq .L6
    jmp.w .L1
.L6:
    rts
