; Getting an animation ready: its record, its pictures, its maps and its colours.

; @routine C1:9C9B BattleGfxClearAnimationThreads
; WHAT IT DOES: Clears the records of all running animation scripts.
; HOW: Four tables of $550 bytes, 85 records of 16 bytes in each.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C19C9B, $C19C4C)
BattleGfxClearAnimationThreads:
    tdc
    tax
.L1:
    sta.w slot_kind,x
    sta.w slot_start_x,x
    sta.w slot_offset_x,x
    sta.w slot_picture_shown,x
    inx
    cpx.w #$0550
    bne .L1
    rts

; @routine C1:9CB0 BattleGfxOpenAnimation
; WHAT IT DOES: Gets the animation of a spell, skill or item ready to run: reads its
; record, sends the tiles, builds the maps and sprite lists, loads the colours.
; HOW: The records are 14 bytes at D0:7FB2, copied to $6273: a word each for sprites,
; layer 1 and layer 3 ($FFFF for unused), three palette numbers, the sound, the setup
; routine, one more sprite animation whose tiles are sent elsewhere, and the speed.
; $001E is added to the place in the table, so that callers reach the records past the
; first 256. With $60AE not 0 no tiles are sent. The layer 1 animations $225, $3C, $216
; and $3B look the target's way instead of the actor's and take their tiles from $200 on.
; WAITS: yes, frame by frame while tiles go to video memory.
; Entry: the record number. Exit: nothing.
    %at($C19CB0, $C19C61)
BattleGfxOpenAnimation:
    sta.w animation_record_number
    xba
    lda.b #$0E
    jsr.w BattleGfxStartMultiply
    rep #$20
    lda.l RDMPYL
    clc
    adc.b display_scratch_8
    tax
    tdc
    tay
    sep #$20
.L1:
    lda.l animation_records,x
    sta.w animation_sprites,y
    inx
    iny
    cpy.w #$000E
    bne .L1
    lda.w animation_sound
    sta.w animation_own_sound
    jsr.w BattleGfxClearAnimationThreads
    ldx.w animation_sprites
    cpx.w #$FFFF
    beq .L3
    jsr.w BattleGfxReadAnimationHeader
    ldx.w frame_size
    stx.w sprite_frame_size
    ldx.w frames_and_tiles
    lda.w animation_tiles_kept
    bne .L2
    jsr.w BattleGfxSendSpriteTiles
.L2:
    jsr.w BattleGfxListOwnFrames
.L3:
    jsr.w BattleGfxCloseMessageLine
    ldx.w animation_layer1
    cpx.w #$FFFF
    beq .L8
    jsr.w BattleGfxReadAnimationHeader
    ldx.w frame_size
    stx.w layer1_frame_size
    ldx.w frames_and_tiles
    lda.w animation_tiles_kept
    bne .L4
    jsr.w BattleGfxSendLayer1Tiles
.L4:
    ldx.w animation_layer1
    cpx.w #$0225
    beq .L5
    cpx.w #$003C
    beq .L5
    cpx.w #$0216
    beq .L5
    cpx.w #$003B
    bne .L6
.L5:
    jsr.w BattleGfxFaceMapsByTarget
    lda.b #$2E
    bra .L7
.L6:
    jsr.w BattleGfxFaceMapsByActor
    lda.b #$2C
.L7:
    jsr.w BattleGfxMakeLayer1Maps
    jsr.w BattleGfxFindLayer1Middle
.L8:
    ldx.w animation_layer3
    cpx.w #$FFFF
    beq .L10
    jsr.w BattleGfxReadAnimationHeader
    ldx.w frame_size
    stx.w layer3_frame_size
    ldx.w frames_and_tiles
    lda.w animation_tiles_kept
    bne .L9
    jsr.w BattleGfxSendLayer3Tiles
.L9:
    jsr.w BattleGfxMakeLayer3Maps
    jsr.w BattleGfxFindLayer3Middle
.L10:
    ldx.w animation_extra
    cpx.w #$FFFF
    beq .L11
    jsr.w BattleGfxReadAnimationHeader
    ldx.w frame_size
    stx.w actor_frame_size
.L11:
    jsr.w BattleGfxListSpellFrames
    lda.w animation_sprite_colours
    jsr.w BattleGfxLoadSpriteAnimationColours
    tdc
    lda.w animation_layer1_colours
    sta.w layer1_animation_palette
    lda.w animation_layer3_colours
    jsr.w BattleGfxLoadLayer3AnimationColours
    jsr.w BattleGfxListBlockers
    rts

; @routine C1:9D92 BattleGfxOpenWeaponAnimation
; WHAT IT DOES: Gets the animation of an attack with a weapon ready to run.
; HOW: The records are 8 bytes, copied to $626B; $618A chooses between two tables of
; them. The first two bytes are the weapon's own sprites, one for each hand: which is
; taken goes by the hand in the top bit of $7AF4 and the side the actor looks to. Byte 3
; is the burst on layer 1; from the second table, numbers of $60 and more mean $200
; higher. Byte 2 is the sprite palette, byte 4 the layer's.
; WAITS: yes, frame by frame while tiles go to video memory.
; Entry: record number; the actor in $0010. Exit: nothing.
    %at($C19D92, $C19D43)
BattleGfxOpenWeaponAnimation:
    sta.w animation_record_number
    rep #$20
    asl a
    asl a
    asl a
    tax
    tdc
    tay
    tdc
    sep #$20
    lda.w second_weapon_records
    beq .L2
.L1:
    lda.l weapon_animations_second,x
    sta.w weapon_animation,y
    inx
    iny
    cpy.w #$0008
    bne .L1
    bra .L3
.L2:
    lda.l weapon_animations,x
    sta.w weapon_animation,y
    inx
    iny
    cpy.w #$0008
    bne .L2
.L3:
    lda.b display_scratch_1
    and.b #$03
    tax
    lda.w strike_hand
    asl a
    rol a
    and.b #$01
    eor.w member_facing_right,x
    and.b #$01
    tax
    lda.w weapon_animation,x
    tax
    jsr.w BattleGfxReadAnimationHeader
    ldy.w frame_size
    sty.w weapon_frame_size
    ldx.w frames_and_tiles
    jsr.w BattleGfxSendWeaponTiles
    jsr.w BattleGfxListOwnFrames
    lda.w second_weapon_records
    beq .L4
    lda.w weapon_hit_script
    cmp.b #$60
    bcc .L4
    rep #$20
    clc
    adc.w #$0200
    tax
    tdc
    sep #$20
    bra .L5
.L4:
    lda.w weapon_hit_script
    tax
.L5:
    jsr.w BattleGfxReadAnimationHeader
    ldy.w frame_size
    sty.w burst_frame_size
    sty.w layer1_frame_size
    ldx.w frames_and_tiles
    jsr.w BattleGfxSendLayer1Tiles
    jsr.w BattleGfxFaceMapsByActor
    lda.b #$2C
    jsr.w BattleGfxMakeLayer1Maps
    jsr.w BattleGfxFindLayer1Middle
    lda.w weapon_animation+2
    jsr.w BattleGfxLoadSpriteAnimationColours
    lda.w weapon_animation+4
    sta.w layer1_animation_palette
    jsr.w BattleGfxListWeaponFrames
    jsr.w BattleGfxListBlockers
    rts

; @routine C1:9E37 BattleGfxFindLayer1Middle
; WHAT IT DOES: Works out which point of layer 1's animation frames belongs on the target.
; HOW: Half the frame's size: it is in tiles of 16 dots, so 8 dots for each. In a mirrored
; map ($0028 not 0) the frame ends at the map's right edge, and the distance is taken from
; there.
; WAITS: no.
; Entry: the high byte of `kept` is 0. Exit: 0.
    %at($C19E37, $C19DE8)
BattleGfxFindLayer1Middle:
    lda.b display_scratch_13
    beq .L1
    lda.w layer1_frame_size
    rep #$20
    asl a
    asl a
    asl a
    sta.w layer1_middle_x
    lda.w #$0100
    sec
    sbc.w layer1_middle_x
    sta.w layer1_middle_x
    lda.w layer1_frame_size+1
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w layer1_middle_y
    tdc
    sep #$20
    jmp.w .L2
.L1:
    lda.w layer1_frame_size
    rep #$20
    asl a
    asl a
    asl a
    sta.w layer1_middle_x
    lda.w layer1_frame_size+1
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w layer1_middle_y
    tdc
    sep #$20
.L2:
    rts

; @routine C1:9E7D BattleGfxFindLayer3Middle
; WHAT IT DOES: The same for layer 3's animation frames.
; HOW: As for layer 1, with $7B33 for the size, to $7B22 and $7B24.
; WAITS: no.
; Entry: the high byte of `kept` is 0. Exit: nothing.
    %at($C19E7D, $C19E2E)
BattleGfxFindLayer3Middle:
    lda.b display_scratch_13
    beq .L1
    lda.w layer3_frame_size
    rep #$20
    asl a
    asl a
    asl a
    sta.w layer3_middle_x
    lda.w #$0100
    sec
    sbc.w layer3_middle_x
    sta.w layer3_middle_x
    lda.w layer3_frame_size+1
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w layer3_middle_y
    tdc
    sep #$20
    jmp.w .L2
.L1:
    lda.w layer3_frame_size
    rep #$20
    asl a
    asl a
    asl a
    sta.w layer3_middle_x
    lda.w layer3_frame_size+1
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w layer3_middle_y
    tdc
    sep #$20
.L2:
    rts

; @routine C1:A76E BattleGfxListBlockers
; WHAT IT DOES: Gathers in $6082 which party members have something in front of them
; that an animation has to show.
; HOW: Bytes $0A to $0D of the scene's data, one for each member: a bit is set when his
; is not 0. None is set while $62C0 is on. $6083, the enemies' half, is always 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A76E, $C1A71F)
BattleGfxListBlockers:
    phy
    stz.b display_scratch_1
    ldy.w #$000A
    lda.w animation_on_actor
    beq .L1
    tdc
    bra .L3
.L1:
    lda.b (display_action_pointer),y
    beq .L2
    lda.b display_scratch_1
    ora.b #$10
    sta.b display_scratch_1
.L2:
    lsr.b display_scratch_1
    iny
    cpy.w #$000E
    bne .L1
    lda.b display_scratch_1
.L3:
    sta.w targets_blocked
    stz.w targets_blocked+1
    ply
    rts
