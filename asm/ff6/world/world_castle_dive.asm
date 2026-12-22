; The world map's script on foot: a castle that sinks into the ground or comes up, in clouds of dust.

; @routine EE:7F7F WorldWalkScriptCastleDive
; WHAT IT DOES: Command $FD: a building, by the look of it the castle that dives into the
; desert, sinks into the ground behind six clouds of dust.
; HOW: The first frame loads the clouds from their table and sets the sprites' sizes. Each
; frame draws the castle at the height in $F2, shaken by 0 to 2 dots with the low bits of a
; sine table, one picture further for every 8 dots; draws the clouds, each with four
; pictures in turn; then sinks by an eighth of a dot. After 320 frames, 40 dots lower, bit
; 2 of $E7 is cleared, the sprites' sizes are put back and the object records cleared. The
; frame count in $EF is left at $40, where a walk or a pause would find it as its own count.
; WAITS: no; the command lasts 320 frames.
; Entry: nothing. Exit: nothing.
    %at($EE7F7F, $EE7F79)
WorldWalkScriptCastleDive:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.b world_party_state
    bit.b #$04
    bne .L2
    ldx.w #$6400
    stx.b world_next_map_flags
    lda.b #$00
    sta.b world_script_count
    rep #$20
    ldx.w #$0000
.L1:
    lda.l world_dust_clouds_start,x
    sta.w world_picture_records,x
    inx
    inx
    cpx.w #$0024
    bne .L1
    sep #$20
    lda.b world_party_state
    ora.b #$04
    sta.b world_party_state
    jsr.w WorldSpriteSizesFlight
.L2:
    lda.b world_next_map_flags+1
    sta.w world_picture_list+76
    inc.b world_script_count
    rep #$20
    lda.b world_script_count
    and.w #$00FF
    tax
    sep #$20
    lda.l world_sine_table,x
    and.b #$03
    cmp.b #$03
    bne .L3
    lda.b #$01
.L3:
    clc
    adc.b #$76
    sta.w world_picture_list+74
    lda.b world_next_map_flags+1
    sec
    sbc.b #$64
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$2E
    sta.w world_picture_list+72
    ldy.w #$0000
    ldx.w #$0000
.L4:
    lda.w world_picture_records,y
    clc
    adc.w world_picture_records+5,y
    sta.w world_picture_list+10,x
    lda.w world_picture_records+1,y
    sta.w world_picture_list+12,x
    lda.w world_picture_records+2,y
    clc
    adc.b #$33
    sta.w world_picture_list+8,x
    phx
    lda.w world_picture_records+3,y
    clc
    adc.w world_picture_records+4,y
    sta.w world_picture_records+3,y
    bcc .L5
    lda.w world_picture_records+2,y
    inc a
    and.b #$03
    sta.w world_picture_records+2,y
    lda.b world_script_count
    tax
    lda.l world_sine_table,x
    and.b #$01
    sta.w world_picture_records+5,y
.L5:
    plx
    txa
    clc
    adc.b #$08
    tax
    tya
    clc
    adc.b #$06
    tay
    cmp.b #$24
    bne .L4
    rep #$21
    lda.b world_next_map_flags
    adc.w #$0020
    sta.b world_next_map_flags
    cmp.w #$8C00
    bcc .L7
    sep #$20
    lda.b world_party_state
    and.b #$FB
    sta.b world_party_state
    jsr.w WorldSpriteSizesMap
    jsr.w WorldPicturesClear
    ldx.w #$00D0
    lda.b #$E0
.L6:
    sta.l world_sprites+1,x
    inx
    inx
    inx
    inx
    cpx.w #$012C
    bne .L6
.L7:
    plb
    jmp.w WorldWalkScriptFrameDone

; @routine EE:808A WorldWalkScriptCastleRise
; WHAT IT DOES: Command $FE: the same building comes up out of the ground.
; HOW: As WorldWalkScriptCastleDive from the bottom up, an eighth of a dot a frame, until it is
; above its resting height. At the end only the pictures of the six clouds are cleared;
; the castle's own record stays, and so do the sprites' sizes and $EF, at $39.
; WAITS: no; the command lasts 313 frames.
; Entry: nothing. Exit: nothing.
    %at($EE808A, $EE8084)
WorldWalkScriptCastleRise:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.b world_party_state
    bit.b #$04
    bne .L2
    ldx.w #$8B00
    stx.b world_next_map_flags
    lda.b #$00
    sta.b world_script_count
    rep #$20
    ldx.w #$0000
.L1:
    lda.l world_dust_clouds_start,x
    sta.w world_picture_records,x
    inx
    inx
    cpx.w #$0024
    bne .L1
    sep #$20
    lda.b world_party_state
    ora.b #$04
    sta.b world_party_state
    jsr.w WorldSpriteSizesFlight
.L2:
    lda.b world_next_map_flags+1
    sta.w world_picture_list+76
    inc.b world_script_count
    rep #$20
    lda.b world_script_count
    and.w #$00FF
    tax
    sep #$20
    lda.l world_sine_table,x
    and.b #$03
    cmp.b #$03
    bne .L3
    lda.b #$01
.L3:
    clc
    adc.b #$76
    sta.w world_picture_list+74
    lda.b world_next_map_flags+1
    sec
    sbc.b #$64
    lsr a
    lsr a
    lsr a
    clc
    adc.b #$2E
    sta.w world_picture_list+72
    ldy.w #$0000
    ldx.w #$0000
.L4:
    lda.w world_picture_records,y
    clc
    adc.w world_picture_records+5,y
    sta.w world_picture_list+10,x
    lda.w world_picture_records+1,y
    sta.w world_picture_list+12,x
    lda.w world_picture_records+2,y
    clc
    adc.b #$33
    sta.w world_picture_list+8,x
    phx
    lda.w world_picture_records+3,y
    clc
    adc.w world_picture_records+4,y
    sta.w world_picture_records+3,y
    bcc .L5
    lda.w world_picture_records+2,y
    inc a
    and.b #$03
    sta.w world_picture_records+2,y
    lda.b world_script_count
    tax
    lda.l world_sine_table,x
    and.b #$01
    sta.w world_picture_records+5,y
.L5:
    plx
    txa
    clc
    adc.b #$08
    tax
    tya
    clc
    adc.b #$06
    tay
    cmp.b #$24
    bne .L4
    rep #$20
    lda.b world_next_map_flags
    sec
    sbc.w #$0020
    sta.b world_next_map_flags
    cmp.w #$6400
    bcs .L8
    ldx.w #$0000
.L6:
    tdc
    sta.w world_picture_list+8,x
    txa
    clc
    adc.w #$0008
    tax
    cmp.w #$0030
    bne .L6
    sep #$20
    lda.b world_party_state
    and.b #$FB
    sta.b world_party_state
    ldx.w #$00D0
    lda.b #$E0
.L7:
    sta.l world_sprites+1,x
    inx
    inx
    inx
    inx
    cpx.w #$012C
    bne .L7
.L8:
    plb
    jmp.w WorldWalkScriptFrameDone
