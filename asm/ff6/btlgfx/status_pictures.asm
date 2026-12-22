; The party members' figures, poses and signs as their status changes them.

; @routine C1:2F21 BattleGfxPickStatusSign
; WHAT IT DOES: Picks the sign over a member's head: 6 asleep, 2 muddled, 4 berserk or
; raging, 1 poisoned, 3 dark, 5 mute, 0 none.
; HOW: The first one found in that order counts.
; WAITS: no.
; Entry: x = the member's record. Exit: the sign at $61CF of the record.
    %at($C12F21, $C12EFC)
BattleGfxPickStatusSign:
    phx
    lda.w party_display_records+16,x
    sta.b display_scratch_1
    bpl .L1
    lda.b #$06
    bra .L8
.L1:
    lda.b display_scratch_1
    and.b #$20
    beq .L2
    lda.b #$02
    bra .L8
.L2:
    lda.b display_scratch_1
    and.b #$10
    beq .L3
    lda.b #$04
    bra .L8
.L3:
    lda.w party_display_records+18,x
    and.b #$01
    beq .L4
    lda.b #$04
    bra .L8
.L4:
    lda.w member_roulette_barred,x
    and.b #$04
    beq .L5
    lda.b #$01
    bra .L8
.L5:
    lda.w member_roulette_barred,x
    and.b #$01
    beq .L6
    lda.b #$03
    bra .L8
.L6:
    lda.b display_scratch_1
    and.b #$08
    beq .L7
    lda.b #$05
    bra .L8
.L7:
    tdc
.L8:
    sta.w member_status_sign,x
    plx
    rts

; @routine C1:2F72 BattleGfxShowStatusPictureFar
; WHAT IT DOES: BattleGfxShowStatusPicture for calls from other banks.
; HOW: Calls it.
; WAITS: no.
; Entry: a = high byte always 0. Exit: as there.
    %at($C12F72, $C12F4D)
BattleGfxShowStatusPictureFar:
    jsr.w BattleGfxShowStatusPicture
    rtl

; @routine C1:2F76 BattleGfxShowStatusPicture
; WHAT IT DOES: Brings one party member's figure in line with his status, one member a
; call in turn: the picture of the imp or of the morphed form, the outline alone when
; he has vanished, his pose and the sign over his head.
; HOW: Nothing while an earlier change of his is under way, by $61CD. The picture is
; unpacked only when it is another than the one at $7B6C. Vanishing and coming back
; are changes that take a while: the old picture is copied aside, the new one made, and
; $61CD set to $1E; only one member may be in such a change, which $7B6A says. Last,
; the status now becomes the status shown. $61CE keeps the figure from being redrawn
; meanwhile.
; WAITS: no.
; Entry: a = high byte always 0. Exit: 0, or the countdown when it was not 0.
    %at($C12F76, $C12F51)
BattleGfxShowStatusPicture:
    lda.w status_picture_turn
    and.b #$03
    tay
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w member_change_count,x
    beq .L1
    jmp.w .L7
.L1:
    lda.b #$01
    sta.w member_picture_held,x
    lda.w battle_song_options
    and.b #$01
    bne .L3
    lda.w party_display_records+18,x
    and.b #$08
    beq .L2
    lda.w member_look_shown,y
    cmp.b #$12
    beq .L4
    lda.b #$12
    sta.w member_look_shown,y
    jsr.w BattleGfxUnpackMemberPicture
    tdc
    sta.w member_outlined,y
    bra .L4
.L2:
    lda.w member_roulette_barred,x
    and.b #$20
    beq .L3
    lda.w member_look_shown,y
    cmp.b #$0F
    beq .L4
    lda.b #$0F
    sta.w member_look_shown,y
    jsr.w BattleGfxUnpackMemberPicture
    tdc
    sta.w member_outlined,y
    bra .L4
.L3:
    lda.w member_look_shown,y
    cmp.w party_display_records,x
    beq .L4
    lda.w party_display_records,x
    sta.w member_look_shown,y
    jsr.w BattleGfxUnpackMemberPicture
    tdc
    sta.w member_outlined,y
.L4:
    lda.w battle_song_options
    and.b #$01
    bne .L5
    lda.w member_roulette_barred,x
    and.b #$10
    beq .L5
    lda.w member_outlined,y
    bne .L6
    lda.w member_change_busy
    bne .L6
    inc.w member_change_busy
    jsr.w BattleGfxKeepOldPicture
    jsr.w BattleGfxOutlinePicture
    lda.b #$01
    sta.w member_outlined,y
    lda.b #$1E
    sta.w member_change_count,x
    bra .L6
.L5:
    lda.w member_outlined,y
    beq .L6
    lda.w member_change_busy
    bne .L6
    inc.w member_change_busy
    jsr.w BattleGfxKeepOldPicture
    lda.w member_look_shown,y
    jsr.w BattleGfxUnpackMemberPicture
    tdc
    sta.w member_outlined,y
    lda.b #$1E
    sta.w member_change_count,x
.L6:
    stz.w member_picture_held,x
    jsr.w BattleGfxPickStatusPose
    jsr.w BattleGfxPickStatusSign
    rep #$20
    lda.w member_roulette_barred,x
    sta.w party_display_records+19,x
    lda.w party_display_records+17,x
    sta.w party_display_records+21,x
    tdc
    sep #$20
.L7:
    inc.w status_picture_turn
    rts

; @routine C1:304D BattleGfxKeepOldPicture
; WHAT IT DOES: Copies a member's 8 KB of pictures aside to $7F:8000, for the change from
; the old to the new.
; HOW: A block move inside bank $7F.
; WAITS: no.
; Entry: a = high byte always 0. Exit: 0.
    %at($C1304D, $C13028)
BattleGfxKeepOldPicture:
    phy
    phx
    lda.w status_picture_turn
    and.b #$03
    asl a
    tax
    phb
    rep #$20
    lda.l member_pictures_at,x
    tax
    ldy.w #$8000
    lda.w #$1FFF
    mvn $7F,$7F
    tdc
    sep #$20
    plb
    plx
    ply
    rts

; @routine C1:306E BattleGfxPickStatusPose
; WHAT IT DOES: Picks the pose a member stands in when he does nothing.
; HOW: The first of these found counts: wounded, asleep, muddled, casting, poisoned,
; near fatal. Otherwise the pose at $61BB of his record, or 6 if that is 0.
; WAITS: no.
; Entry: x = the member's record. Exit: the pose at $61BF of the record.
    %at($C1306E, $C13049)
BattleGfxPickStatusPose:
    phx
    rep #$20
    lda.w member_roulette_barred,x
    sta.b display_scratch_1
    lda.w party_display_records+17,x
    sta.b display_scratch_2
    tdc
    sep #$20
    lda.b display_scratch_1
    bpl .L1
    lda.b #$01
    bra .L7
.L1:
    lda.b display_scratch_1+1
    bpl .L2
    lda.b #$0A
    bra .L7
.L2:
    and.b #$20
    beq .L3
    lda.b #$25
    bra .L7
.L3:
    lda.b display_scratch_2+1
    and.b #$10
    beq .L4
    lda.b #$09
    bra .L7
.L4:
    lda.b display_scratch_1
    and.b #$04
    beq .L5
    lda.b #$0A
    bra .L7
.L5:
    lda.b display_scratch_1+1
    and.b #$02
    beq .L6
    lda.b #$0A
    bra .L7
.L6:
    lda.w member_act_pose,x
    bne .L7
    lda.b #$06
.L7:
    sta.w member_usual_pose_row,x
    plx
    rts

; @routine C1:30C0 BattleGfxOutlineKeptPicture
; WHAT IT DOES: Leaves only the outline of the pictures kept at $7F:8000. Nothing calls it.
; HOW: What BattleGfxOutlinePicture does, at a fixed place.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C130C0, $C1309B)
BattleGfxOutlineKeptPicture:
    phy
    phx
    phb
    lda.b #$7F
    pha
    plb
    ldx.w #$8000
    ldy.w #$0100
.L1:
    lda.b #$08
    sta.b display_scratch_4
.L2:
    lda.w picture_ram+1,x
    ora.w picture_ram+16,x
    ora.w picture_ram+17,x
    eor.b #$FF
    and.w picture_ram,x
    sta.w picture_ram,x
    stz.w picture_ram+1,x
    stz.w picture_ram+16,x
    stz.w picture_ram+17,x
    inx
    inx
    dec.b display_scratch_4
    bne .L2
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    dey
    bne .L1
    plb
    plx
    ply
    rts

; @routine C1:3103 BattleGfxOutlinePicture
; WHAT IT DOES: Leaves only the outline of a member's pictures, for one who has vanished.
; HOW: Goes through his 256 tiles, eight lines each, with a counter at $16.
; WAITS: no.
; Entry: a = high byte always 0. Exit: nothing.
    %at($C13103, $C130DE)
BattleGfxOutlinePicture:
    phy
    phx
    lda.w status_picture_turn
    and.b #$03
    asl a
    tax
    rep #$20
    lda.l member_pictures_at,x
    tax
    tdc
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldy.w #$0100
.L1:
    lda.b #$08
    sta.b display_scratch_4
.L2:
    lda.w picture_ram+1,x
    ora.w picture_ram+16,x
    ora.w picture_ram+17,x
    eor.b #$FF
    and.w picture_ram,x
    sta.w picture_ram,x
    stz.w picture_ram+1,x
    stz.w picture_ram+16,x
    stz.w picture_ram+17,x
    inx
    inx
    dec.b display_scratch_4
    bne .L2
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    dey
    bne .L1
    plb
    plx
    ply
    rts

; @routine C1:3154 BattleGfxUnpackMemberPicture
; WHAT IT DOES: Unpacks a character's pictures to the place of the member whose turn it is.
; HOW: Hands number, member and place to the unpacker.
; WAITS: no.
; Entry: a = number of the picture, y = the member. Exit: nothing.
    %at($C13154, $C1312F)
BattleGfxUnpackMemberPicture:
    phy
    phx
    pha
    tya
    sta.b display_scratch_1
    lda.w status_picture_turn
    and.b #$03
    asl a
    tax
    rep #$20
    lda.l member_pictures_at,x
    tax
    tdc
    sep #$20
    pla
    jsr.w BattleGfxLoadLook
    plx
    ply
    rts
