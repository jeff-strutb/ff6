; Screen effects that bring in a picture of their own: colours for the espers' pictures,
; the clean start for mode 7, and the packed pictures of three attacks.

; @routine C2:EB35 BattleGfxEffectHBomb
; WHAT IT DOES: Effect $75, for H-Bomb: the third packed picture in mode 7, and the
; animation three times on each target.
; HOW: The picture first, then two copies of the slots, three frames apart.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2EB35, $C2EAF7)
BattleGfxEffectHBomb:
    jsr.w BattleGfxClearForPlane
    ldx.w #ver($BE3F,$BE0F)
    ldy.w #$0800
    jsr.w BattleGfxShowPlanePicture
    lda.b #$03
    sta.b display_scratch_12
    lda.b #$02
    jsr.w BattleGfxCopyTargetSlots
    lda.b #$03
    jmp.w BattleGfxSetEffectRecords

; @routine C2:EC61 BattleGfxShowPlanePicture
; WHAT IT DOES: Puts one of the three packed mode 7 pictures into video memory.
; HOW: Unpacks all three pictures' tiles from D8:D000 and turns 63 of the wanted ones into
; mode 7's form, then unpacks the maps from D8:DAF2 and spreads the wanted one, 32 by 32
; tiles, over the even bytes of a map 128 wide at $7F:C400. The $2000 bytes from there on
; go to the start of video memory. Of the main screen only layer 2 and the sprites stay.
; $E9F0, the scale of the spinning picture, starts at $FF; $E9EE keeps the animation
; slots from being settled; two effect records are drawn for each figure.
; WAITS: for the frames the transfer takes.
; Entry: where the unpacked tiles are, and the map's offset. Exit: nothing.
    %at($C2EC61, $C2EC23)
BattleGfxShowPlanePicture:
    phx
    phy
    lda.b #$D8
    sta.b unpack_source+2
    ldx.w #$D000
    stx.b unpack_source
    lda.b #$7E
    sta.b unpack_target+2
    ldx.w #ver($AE3F,$AE0F)
    stx.b unpack_target
    jsl BattleGfxUnpack
    ply
    plx
    phy
    stz.w plane_spin_scale
    dec.w plane_spin_scale
    lda.w battle_main_layers
    and.b #$12
    sta.w battle_main_layers
    lda.b #$3F
    sta.b display_scratch_3
    lda.b #$7E
    jsl BattleGfxTilesForMode7
    phx
    phy
    lda.b #$D8
    sta.b unpack_source+2
    ldx.w #$DAF2
    stx.b unpack_source
    lda.b #$7E
    sta.b unpack_target+2
    ldx.w #ver($AE3F,$AE0F)
    stx.b unpack_target
    jsl BattleGfxUnpack
    ply
    plx
    plx
    phb
    lda.b #$7F
    pha
    plb
    ldy.w #$C400
    sty.b display_scratch_1
    lda.b #$20
    sta.b display_scratch_2
.L1:
    tdc
    tay
.L2:
    lda.l tile_work_buffer,x
    sta.b (display_scratch_1),y
    inx
    iny
    iny
    cpy.w #$0040
    bne .L2
    rep #$20
    lda.b display_scratch_1
    clc
    adc.w #$0100
    sta.b display_scratch_1
    tdc
    sep #$20
    dec.b display_scratch_2
    bne .L1
    plb
    ldx.w #$2000
    stx.b display_scratch_1
    ldx.w #$C400
    ldy.w #$0000
    lda.b #$7F
    jsl BattleGfxSendInPiecesFar
    inc.w effect_slots_settled
    jmp.w BattleGfxTwoEffectRecords

; @routine C2:ECF6 BattleGfxEffectSouthernCross
; WHAT IT DOES: Effect $63, for S. Cross: the second packed picture in mode 7, and twelve
; pictures that start one after the other.
; HOW: The third of the loose slots is copied into the first two slots of six figures.
; Each of the twelve waits six frames more than the one before, and the first of each pair
; gets its number raised by one.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2ECF6, $C2ECB8)
BattleGfxEffectSouthernCross:
    jsr.w BattleGfxClearForPlane
    ldx.w #ver($B63F,$B60F)
    ldy.w #$0000
    jsr.w BattleGfxShowPlanePicture
    rep #$20
    tdc
    tax
.L1:
    tdc
    tay
.L2:
    lda.w slot_82_kind,y
    sta.w slot_kind,x
    sta.w slot_1_kind,x
    lda.w slot_82_start_x,y
    sta.w slot_start_x,x
    sta.w slot_1_start_x,x
    lda.w slot_82_offset_x,y
    sta.w slot_offset_x,x
    sta.w slot_1_offset_x,x
    inx
    inx
    iny
    iny
    cpy.w #$0010
    bne .L2
    txa
    clc
    adc.w #$0070
    tax
    cpx.w #$0300
    bne .L1
    tdc
    sep #$20
    tdc
    tax
    stz.b display_scratch_1
.L3:
    lda.b display_scratch_1
    clc
    adc.b #$06
    sta.w slot_countdown,x
    clc
    adc.b #$06
    sta.w slot_1_countdown,x
    sta.b display_scratch_1
    inc.w slot_copy_number,x
    rep #$20
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    cpx.w #$0300
    bne .L3
    rts

; @routine C2:ED62 BattleGfxEffectOvercast
; WHAT IT DOES: Effect $64, for Overcast: the first packed picture in mode 7.
; HOW: Clears the maps, then shows it.
; WAITS: for the frames the picture takes.
; Entry: nothing. Exit: nothing.
    %at($C2ED62, $C2ED24)
BattleGfxEffectOvercast:
    jsr.w BattleGfxClearForPlane
    ldx.w #ver($AE3F,$AE0F)
    ldy.w #$0400
    jmp.w BattleGfxShowPlanePicture

; @routine C2:EDAC BattleGfxEffectQuasar
; WHAT IT DOES: Effect $5F, for Quasar: layer 1's animation three times, in two colours,
; added together with layer 3 to what is behind.
; HOW: In two blocks of the maps at $7F:C400, eight tiles in each of five rows get palette
; 4. The third loose slot is copied twice; the three wait 8, 16 and 24 frames.
; WAITS: for line 160.
; Entry: nothing. Exit: nothing.
    %at($C2EDAC, $C2ED6E)
BattleGfxEffectQuasar:
    tdc
    tax
.L1:
    lda.b #$08
    sta.b display_scratch_1
.L2:
    lda.l layer1_frame_maps+17,x
    and.b #$E3
    ora.b #$10
    sta.l layer1_frame_maps+17,x
    lda.l layer1_frame_maps+161,x
    and.b #$E3
    ora.b #$10
    sta.l layer1_frame_maps+161,x
    inx
    inx
    dec.b display_scratch_1
    bne .L2
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    cpx.w #$00A0
    bne .L1
    jsr.w BattleGfxCopyLooseSlot
    lda.b #$08
    sta.w slot_82_countdown
    lda.b #$10
    sta.w slot_83_countdown
    lda.b #$18
    sta.w slot_84_countdown
    jmp.w BattleGfxBlend13With2Sprites

; @routine C2:F02D BattleGfxClearForPlane
; WHAT IT DOES: Makes the layers' maps empty and mode 7 straight, before a picture is
; shown in mode 7.
; HOW: The first $800 bytes of four maps in bank $7F get empty tile $3F. Layer 1 goes off
; the main screen. The matrix is set to no turn and full size, its middle to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F02D, $C2EFEF)
BattleGfxClearForPlane:
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
    rep #$20
    lda.w #$003F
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
    lda.w battle_main_layers
    and.b #$FE
    sta.w battle_main_layers
    ldx.w #$0100
    stx.w mode7_values
    stx.w mode7_values+6
    tdc
    tax
    stx.w mode7_values+2
    stx.w mode7_values+4
    stx.w mode7_values+8
    stx.w mode7_values+10
    rts

; @routine C2:FA77 BattleGfxPictureColoursLow
; WHAT IT DOES: Loads the colours of an esper's picture that lies at the start of video
; memory.
; HOW: 32 bytes from the enemies' colours at D2:7820, to the palette at $7E60 and its copy.
; WAITS: no.
; Entry: $6169 the offset of the colours. Exit: nothing.
    %at($C2FA77, $C2FA32)
BattleGfxPictureColoursLow:
    ldx.w picture_colours
    tdc
    tay
.L1:
    lda.l enemy_palette_colours,x
    sta.w layer_palettes,y
    sta.w layer_palettes_copy,y
    inx
    iny
    cpy.w #$0020
    bne .L1
    rts

; @routine C2:FA8E BattleGfxPictureColoursHigh
; WHAT IT DOES: Loads the colours of an esper's picture that lies from $2400 of video
; memory on.
; HOW: As C2:FA77, to the palette at $7F60 and its copy.
; WAITS: no.
; Entry: $6169 the offset of the colours. Exit: nothing.
    %at($C2FA8E, $C2FA49)
BattleGfxPictureColoursHigh:
    ldx.w picture_colours
    tdc
    tay
.L1:
    lda.l enemy_palette_colours,x
    sta.w animation_palette_half_a,y
    sta.w battle_colours_kept+352,y
    inx
    iny
    cpy.w #$0020
    bne .L1
    rts
