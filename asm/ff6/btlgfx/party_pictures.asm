; The party's sprite tiles: unpacking a look, and building the pose that is shown.

; @routine C1:369F BattleGfxUpdatePoses
; WHAT IT DOES: Every frame, builds the tiles of each party member whose pose has
; changed.
; HOW: $61C3 in the member's 32 bytes is the pose drawn, $61C4 the one whose tiles were
; built last. Every eighth step of $61C2 builds them whether changed or not; $61CE holds
; a member's picture as it is. Mirrored poses, from $30 on, use the plain ones' tiles.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1369F, $C1367A)
BattleGfxUpdatePoses:
    tdc
    stz.b battle_nmi_scratch_1
.L1:
    tax
    pha
    lda.w member_picture_held,x
    bne .L4
    lda.w member_step_count,x
    dec a
    and.b #$07
    beq .L2
    lda.w member_pose,x
    cmp.w member_pose_built,x
    beq .L4
.L2:
    lda.w member_pose,x
    sta.w member_pose_built,x
    cmp.b #$30
    bcc .L3
    sec
    sbc.b #$30
.L3:
    sta.b battle_nmi_scratch_6+1
    lda.w member_change_count,x
    sta.b battle_nmi_scratch_8
    stz.b battle_nmi_scratch_8+1
    lda.b battle_nmi_scratch_1
    jsr.w BattleGfxBuildPose
.L4:
    inc.b battle_nmi_scratch_1
    pla
    clc
    adc.b #$20
    cmp.b #$80
    bne .L1
    rts

; @routine C1:36DF BattleGfxBuildPose
; WHAT IT DOES: Builds the tiles of one party member's pose in the block that goes to
; video memory.
; HOW: With $3A at 0 the pose is copied whole. Otherwise the member is changing from
; one picture into another and $3A, 1 to 31, says how many of its 32 rows are still
; the other one's; the piece the border runs through picks one of four routines. If
; $202A is set for the member, the top two tiles are then replaced with the ones whose
; place in bank $7F is at $E9D2.
; WAITS: no.
; Entry: the member in the low byte of A, the pose at $37, $3A. The high byte of A,
; always 0, goes into the indexes. Exit: 0.
    %at($C136DF, $C136BA)
BattleGfxBuildPose:
    pha
    sta.b battle_nmi_scratch_9
    lda.b battle_nmi_scratch_8
    bne .L1
    jsr.w BattleGfxBuildWholePose
    bra .L2
.L1:
    lsr a
    lsr a
    lsr a
    and.b #$03
    asl a
    tax
    jsr.w (BattleGfxPoseBorderTable,x)
.L2:
    pla
    and.b #$03
    tax
    lda.w member_countdown,x
    beq .L4
    txa
    asl a
    tax
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l countdown_tiles_from,x
    tay
    lda.l member_pose_block,x
    tax
    lda.w #$0008
    sta.b battle_nmi_scratch_8
.L3:
    lda.w picture_ram,y
    sta.w picture_ram,x
    lda.w picture_ram+16,y
    sta.w picture_ram+16,x
    lda.w picture_ram+32,y
    sta.w picture_ram+32,x
    lda.w picture_ram+48,y
    sta.w picture_ram+48,x
    iny
    iny
    inx
    inx
    dec.b battle_nmi_scratch_8
    bne .L3
    tdc
    sep #$20
    plb
.L4:
    rts

; @routine C1:3744 BattleGfxBuildWholePose
; WHAT IT DOES: Copies the eight tiles of a pose into the block that goes to video
; memory.
; HOW: A pose is 256 bytes in the member's 8 KB of bank $7F, so the pose's number at $37
; is the high byte of its offset. It goes in four pieces of two tiles. While $64BA is
; set the last piece is left out.
; WAITS: no.
; Entry: $3C the member, $37 the pose; the high byte of A, always 0, goes into the
; index. Exit: 0.
    %at($C13744, $C1371F)
BattleGfxBuildWholePose:
    lda.b battle_nmi_scratch_9
    asl a
    tax
    phb
    stz.b battle_nmi_scratch_6
    rep #$20
    lda.l member_pose_block,x
    sta.b battle_nmi_scratch_7
    tay
    lda.l member_pictures_at,x
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0200
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0040
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.l party_in_armour
    and.w #$00FF
    bne .L1
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0240
    tay
    lda.w #$003F
    mvn $7F,$7F
.L1:
    tdc
    sep #$20
    plb
    rts

; @routine C1:3797 BattleGfxBuildPoseBorder4
; WHAT IT DOES: Builds the pose of a member who is changing, the border between the two
; pictures being in the lowest of the four pieces.
; HOW: The rows above the border come from the member's own tiles, the ones below it from
; the picture kept at $7F:8000 on; the words at C2:E412 are the way from one to the other.
; As $61CD counts down the member's own tiles come in from the top.
; WAITS: no.
; Entry: $3C the member, $37 the pose, $3A the rows left of the other picture; the high
; byte of A, always 0, goes into the index. Exit: 0.
    %at($C13797, $C13772)
BattleGfxBuildPoseBorder4:
    lda.b battle_nmi_scratch_9
    asl a
    tax
    phb
    stz.b battle_nmi_scratch_6
    rep #$20
    lda.l member_other_picture_way,x
    sta.b battle_nmi_scratch_9
    lda.l member_pose_block,x
    sta.b battle_nmi_scratch_7
    tay
    lda.l member_pictures_at,x
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0200
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0040
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0240
    tay
    jsr.w BattleGfxCopyBorderPiece
    tdc
    sep #$20
    plb
    rts

; @routine C1:37E4 BattleGfxBuildPoseBorder3
; WHAT IT DOES: The same with the border in the third piece.
; HOW: The lowest piece is all the other picture's.
; WAITS: no.
; Entry: as for BattleGfxBuildPoseBorder4. Exit: the same.
    %at($C137E4, $C137BF)
BattleGfxBuildPoseBorder3:
    lda.b battle_nmi_scratch_9
    asl a
    tax
    phb
    stz.b battle_nmi_scratch_6
    rep #$20
    lda.l member_other_picture_way,x
    sta.b battle_nmi_scratch_9
    lda.l member_pose_block,x
    sta.b battle_nmi_scratch_7
    tay
    lda.l member_pictures_at,x
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0200
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0040
    tay
    jsr.w BattleGfxCopyBorderPiece
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0240
    tay
    lda.w #$003F
    mvn $7F,$7F
    tdc
    sep #$20
    plb
    rts

; @routine C1:3831 BattleGfxBuildPoseBorder2
; WHAT IT DOES: The same with the border in the second piece.
; HOW: The lower two pieces are all the other picture's.
; WAITS: no.
; Entry: as for BattleGfxBuildPoseBorder4. Exit: the same.
    %at($C13831, $C1380C)
BattleGfxBuildPoseBorder2:
    lda.b battle_nmi_scratch_9
    asl a
    tax
    phb
    stz.b battle_nmi_scratch_6
    rep #$20
    lda.l member_other_picture_way,x
    sta.b battle_nmi_scratch_9
    lda.l member_pose_block,x
    sta.b battle_nmi_scratch_7
    tay
    lda.l member_pictures_at,x
    clc
    adc.b battle_nmi_scratch_6
    tax
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0200
    tay
    jsr.w BattleGfxCopyBorderPiece
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0040
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0240
    tay
    lda.w #$003F
    mvn $7F,$7F
    tdc
    sep #$20
    plb
    rts

; @routine C1:387E BattleGfxBuildPoseBorder1
; WHAT IT DOES: The same with the border in the top piece.
; HOW: The lower three pieces are all the other picture's.
; WAITS: no.
; Entry: as for BattleGfxBuildPoseBorder4. Exit: the same.
    %at($C1387E, $C13859)
BattleGfxBuildPoseBorder1:
    lda.b battle_nmi_scratch_9
    asl a
    tax
    phb
    lda.b #$7F
    pha
    plb
    stz.b battle_nmi_scratch_6
    rep #$20
    lda.l member_other_picture_way,x
    sta.b battle_nmi_scratch_9
    lda.l member_pose_block,x
    sta.b battle_nmi_scratch_7
    tay
    lda.l member_pictures_at,x
    clc
    adc.b battle_nmi_scratch_6
    tax
    jsr.w BattleGfxCopyBorderPiece
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0200
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0040
    tay
    lda.w #$003F
    mvn $7F,$7F
    lda.b battle_nmi_scratch_7
    clc
    adc.w #$0240
    tay
    lda.w #$003F
    mvn $7F,$7F
    tdc
    sep #$20
    plb
    rts

; @routine C1:38CF BattleGfxCopyBorderPiece
; WHAT IT DOES: Copies two tiles whose upper rows come from one picture and whose lower
; ones from another.
; HOW: The low three bits of $3A are the number of rows from the second picture, which
; lies $3C bytes on from the first.
; WAITS: no.
; Entry: X the tiles in the first picture, Y where they go, both in bank $7F.
; Exit: the second picture's next piece.
    %at($C138CF, $C138AA)
BattleGfxCopyBorderPiece:
    phx
    lda.b battle_nmi_scratch_8
    and.w #$0007
    sta.b battle_nmi_scratch_8
    lda.w #$0008
    sec
    sbc.b battle_nmi_scratch_8
    sta.b battle_nmi_scratch_10
.L1:
    lda.w picture_ram,x
    sta.w picture_ram,y
    lda.w picture_ram+16,x
    sta.w picture_ram+16,y
    lda.w picture_ram+32,x
    sta.w picture_ram+32,y
    lda.w picture_ram+48,x
    sta.w picture_ram+48,y
    inx
    inx
    iny
    iny
    dec.b battle_nmi_scratch_10
    bne .L1
    lda.b battle_nmi_scratch_8
    beq .L3
    txa
    clc
    adc.b battle_nmi_scratch_9
    tax
.L2:
    lda.w picture_ram,x
    sta.w picture_ram,y
    lda.w picture_ram+16,x
    sta.w picture_ram+16,y
    lda.w picture_ram+32,x
    sta.w picture_ram+32,y
    lda.w picture_ram+48,x
    sta.w picture_ram+48,y
    inx
    inx
    iny
    iny
    dec.b battle_nmi_scratch_8
    bne .L2
.L3:
    pla
    clc
    adc.b battle_nmi_scratch_9
    clc
    adc.w #$0040
    tax
    rts

; @routine C1:3D40 BattleGfxLoadLook
; WHAT IT DOES: Loads the tiles and the colours of one look for a party member.
; HOW: The looks' tiles start at the 24-bit pointers at C2:CE43. The 256 words at C2:C745
; are the offsets of the 8 tiles of each of 32 poses, $FFFF for an empty one. The lower
; two tiles of poses 3 and $10 are the only ones needed mirrored, so they are turned
; about here. The table at C2:CE2B gives the look its colours, 12 for each set at
; ED:6300; character 1 in look $0E gets set 0 instead while bit 3 of $1EA0 is set. Last,
; the member's $61C4 is changed so that his pose is built anew.
; WAITS: no.
; Entry: the look in the low byte of A, $FF for nobody; the high byte, always 0, goes
; into the indexes; X where in bank $7F the tiles go; $10 the member.
; Exit: A as it came for nobody, else the last byte of colour.
    %at($C13D40, $C13D1B)
BattleGfxLoadLook:
    cmp.b #$FF
    bne .L1
    rts
.L1:
    sta.b display_scratch_3
    stx.b display_scratch_7
    tax
    lda.b display_scratch_1
    pha
    pha
    phx
    ldx.b display_scratch_7
    stx.b display_scratch_6
    lda.b display_scratch_3
    asl a
    clc
    adc.b display_scratch_3
    tax
    lda.b #$C2
    sta.b display_scratch_4
    phb
    lda.b #$7F
    pha
    plb
    lda.l look_tiles+2,x
    sta.b display_scratch_2
    rep #$20
    lda.l look_tiles,x
    sta.b display_scratch_1
    lda.w #ver($C745,$C6E7)
    sta.b display_scratch_3
    ldx.b display_scratch_6
    lda.w #$0100
    sta.b display_scratch_6
.L2:
    lda.w #$0010
    sta.b display_scratch_5
    lda.b [display_scratch_3]
    cmp.w #$FFFF
    bne .L4
    tdc
.L3:
    sta.w picture_ram,x
    inx
    inx
    dec.b display_scratch_5
    bne .L3
    bra .L6
.L4:
    tay
.L5:
    lda.b [display_scratch_1],y
    sta.w picture_ram,x
    inx
    inx
    iny
    iny
    dec.b display_scratch_5
    bne .L5
.L6:
    inc.b display_scratch_3
    inc.b display_scratch_3
    dec.b display_scratch_6
    bne .L2
    tdc
    sep #$20
    ldx.b display_scratch_7
    lda.b #$40
    sta.b display_scratch_2
.L7:
    lda.w picture_ram+960,x
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    lda.b display_scratch_1
    sta.w picture_ram+960,x
    lda.w picture_ram+4288,x
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    asl a
    ror.b display_scratch_1
    lda.b display_scratch_1
    sta.w picture_ram+4288,x
    inx
    dec.b display_scratch_2
    bne .L7
    plb
    plx
    pla
    asl a
    asl a
    asl a
    asl a
    asl a
    phx
    tax
    lda.w party_display_records,x
    cmp.b #$0E
    bne .L8
    lda.w member_character,x
    cmp.b #$01
    bne .L8
    lda.w event_flags+32
    and.b #$08
    beq .L8
    plx
    tdc
    bra .L9
.L8:
    plx
    lda.l look_colour_set,x
.L9:
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    tdc
    sep #$20
    pla
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    phy
    lda.b #$18
    sta.b display_scratch_1
.L10:
    lda.l look_colours,x
    sta.w member_colours_plain,y
    inx
    iny
    dec.b display_scratch_1
    bne .L10
    plx
    inc.w member_pose_built,x
    rts

; @routine C1:3E4A BattleGfxLoadSharedSpriteColours
; WHAT IT DOES: Loads the last four colours of the party's four sprite palettes, which
; are not the members' own.
; HOW: Eight bytes for each from C2:C689 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C13E4A, $C13E25)
BattleGfxLoadSharedSpriteColours:
    tdc
    tax
.L1:
    lda.l party_shared_colours,x
    sta.w member_palettes+24,x
    lda.l party_shared_colours+8,x
    sta.w member_palettes+56,x
    lda.l party_shared_colours+16,x
    sta.w member_palettes+88,x
    lda.l party_shared_colours+24,x
    sta.w member_palettes+120,x
    inx
    cpx.w #$0008
    bne .L1
    rts

; The jump table of BattleGfxBuildPose.
    %at($C1373C, $C13717)
BattleGfxPoseBorderTable:
    dw lo16(BattleGfxBuildPoseBorder4)
    dw lo16(BattleGfxBuildPoseBorder3)
    dw lo16(BattleGfxBuildPoseBorder2)
    dw lo16(BattleGfxBuildPoseBorder1)
