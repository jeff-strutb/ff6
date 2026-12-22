; The world map's script for a party on foot: walking the party, straight and aslant, and its speed.

; @routine EE:7932 WorldWalkScriptWalk
; WHAT IT DOES: Commands $80 to $9F: walks the party one to eight tiles up, right, down
; or left.
; HOW: The command's low two bits are the direction, the next three the number of tiles
; less one. The first time $EF is loaded with the number and bit 2 of $E7 keeps the
; command going; each time a tile's walk is begun, and after the last one bit 2 is
; cleared. The movement itself is done by the caller of the script.
; WAITS: no; the command lasts until all tiles are begun.
; Entry: nothing. Exit: nothing.
    %at($EE7932, $EE792C)
WorldWalkScriptWalk:
    sep #$20
    lda.b world_script_count
    bne .L1
    lda.b world_script_command
    lsr a
    lsr a
    and.b #$07
    inc a
    sta.b world_script_count
    lda.b world_party_state
    ora.b #$04
    sta.b world_party_state
.L1:
    lda.b world_script_command
    and.b #$03
    beq .L2
    cmp.b #$03
    beq .L3
    cmp.b #$01
    beq .L4
    lda.b world_walk_speed
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    stz.b world_party_speed_x
    stz.b world_party_speed_x+1
    lda.b #$02
    sta.b world_party_facing
    ldx.w #$0000
    ldy.w #$0001
    bra .L5
.L2:
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_y
    lda.b #$FF
    sta.b world_party_speed_y+1
    stz.b world_party_speed_x
    stz.b world_party_speed_x+1
    lda.b #$00
    sta.b world_party_facing
    ldx.w #$0000
    ldy.w #$FFFF
    bra .L5
.L3:
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_x
    lda.b #$FF
    sta.b world_party_speed_x+1
    stz.b world_party_speed_y
    stz.b world_party_speed_y+1
    lda.b #$03
    sta.b world_party_facing
    ldx.w #$FFFF
    ldy.w #$0000
    bra .L5
.L4:
    lda.b world_walk_speed
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    stz.b world_party_speed_y
    stz.b world_party_speed_y+1
    lda.b #$01
    sta.b world_party_facing
    ldx.w #$0001
    ldy.w #$0000
.L5:
    rep #$20
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L6
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L6:
    sep #$20
    dec.b world_script_count
    bne .L7
    lda.b world_party_state
    and.b #$FB
    sta.b world_party_state
.L7:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:79D5 WorldWalkScriptStepUpRight
; WHAT IT DOES: Command $A0: one step aslant, a tile up and a tile right.
; HOW: The same speed both ways; the party faces up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE79D5, $EE79CF)
WorldWalkScriptStepUpRight:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    eor.b #$FF
    inc a
    sta.b world_party_speed_y
    lda.b #$FF
    sta.b world_party_speed_y+1
    lda.b #$00
    sta.b world_party_facing
    rep #$20
    ldx.w #$0001
    ldy.w #$FFFF
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7A04 WorldWalkScriptStepDownRight
; WHAT IT DOES: Command $A1: one step aslant, a tile down and a tile right.
; HOW: The same speed both ways; the party faces down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7A04, $EE79FE)
WorldWalkScriptStepDownRight:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    lda.b #$02
    sta.b world_party_facing
    rep #$20
    ldx.w #$0001
    ldy.w #$0001
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7A2E WorldWalkScriptStepDownLeft
; WHAT IT DOES: Command $A2: one step aslant, a tile down and a tile left.
; HOW: The same speed both ways; the party faces down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7A2E, $EE7A28)
WorldWalkScriptStepDownLeft:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    eor.b #$FF
    inc a
    sta.b world_party_speed_x
    lda.b #$FF
    sta.b world_party_speed_x+1
    lda.b #$02
    sta.b world_party_facing
    rep #$20
    ldx.w #$FFFF
    ldy.w #$0001
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7A5D WorldWalkScriptStepUpLeft
; WHAT IT DOES: Command $A3: one step aslant, a tile up and a tile left.
; HOW: The same speed both ways; the party faces up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7A5D, $EE7A57)
WorldWalkScriptStepUpLeft:
    sep #$20
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_x
    sta.b world_party_speed_y
    lda.b #$FF
    sta.b world_party_speed_x+1
    sta.b world_party_speed_y+1
    lda.b #$00
    sta.b world_party_facing
    rep #$20
    ldx.w #$FFFF
    ldy.w #$FFFF
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7A8C WorldWalkScriptStepUpUpRight
; WHAT IT DOES: Command $A4: one steep step, two tiles up and one right.
; HOW: Twice the speed upward; the party faces up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7A8C, $EE7A86)
WorldWalkScriptStepUpUpRight:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    asl a
    eor.b #$FF
    inc a
    sta.b world_party_speed_y
    lda.b #$FF
    sta.b world_party_speed_y+1
    lda.b #$00
    sta.b world_party_facing
    rep #$20
    ldx.w #$0001
    ldy.w #$FFFE
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7ABC WorldWalkScriptStepUpRightRight
; WHAT IT DOES: Command $A5: one flat step, a tile up and two right.
; HOW: Twice the speed to the right; the party faces right.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7ABC, $EE7AB6)
WorldWalkScriptStepUpRightRight:
    sep #$20
    lda.b world_walk_speed
    asl a
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_y
    lda.b #$FF
    sta.b world_party_speed_y+1
    lda.b #$01
    sta.b world_party_facing
    rep #$20
    ldx.w #$0002
    ldy.w #$FFFF
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7AEE WorldWalkScriptStepDownRightRight
; WHAT IT DOES: Command $A6: one flat step, a tile down and two right.
; HOW: Twice the speed to the right; the party faces right.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7AEE, $EE7AE8)
WorldWalkScriptStepDownRightRight:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    asl a
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    lda.b #$01
    sta.b world_party_facing
    rep #$20
    ldx.w #$0002
    ldy.w #$0001
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7B19 WorldWalkScriptStepDownDownRight
; WHAT IT DOES: Command $A7: one steep step, two tiles down and one right.
; HOW: Twice the speed downward; the party faces down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7B19, $EE7B13)
WorldWalkScriptStepDownDownRight:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_x
    stz.b world_party_speed_x+1
    asl a
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    lda.b #$02
    sta.b world_party_facing
    rep #$20
    ldx.w #$0001
    ldy.w #$0002
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7B44 WorldWalkScriptStepDownDownLeft
; WHAT IT DOES: Command $A8: one steep step, two tiles down and one left.
; HOW: Twice the speed downward; the party faces down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7B44, $EE7B3E)
WorldWalkScriptStepDownDownLeft:
    sep #$20
    lda.b world_walk_speed
    asl a
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_x
    lda.b #$FF
    sta.b world_party_speed_x+1
    lda.b #$02
    sta.b world_party_facing
    rep #$20
    ldx.w #$FFFF
    ldy.w #$0002
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7B76 WorldWalkScriptStepDownLeftLeft
; WHAT IT DOES: Command $A9: one flat step, a tile down and two left.
; HOW: Twice the speed to the left; the party faces left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7B76, $EE7B70)
WorldWalkScriptStepDownLeftLeft:
    sep #$20
    lda.b world_walk_speed
    sta.b world_party_speed_y
    stz.b world_party_speed_y+1
    asl a
    eor.b #$FF
    inc a
    sta.b world_party_speed_x
    lda.b #$FF
    sta.b world_party_speed_x+1
    lda.b #$03
    sta.b world_party_facing
    rep #$20
    ldx.w #$FFFE
    ldy.w #$0001
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7BA6 WorldWalkScriptStepUpLeftLeft
; WHAT IT DOES: Command $AA: one flat step, a tile up and two left.
; HOW: Twice the speed to the left; the party faces left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7BA6, $EE7BA0)
WorldWalkScriptStepUpLeftLeft:
    sep #$20
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_y
    asl a
    sta.b world_party_speed_x
    lda.b #$FF
    sta.b world_party_speed_x+1
    sta.b world_party_speed_y+1
    lda.b #$03
    sta.b world_party_facing
    rep #$20
    ldx.w #$FFFE
    ldy.w #$FFFF
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7BD6 WorldWalkScriptStepUpUpLeft
; WHAT IT DOES: Command $AB: one steep step, two tiles up and one left.
; HOW: Twice the speed upward; the party faces up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7BD6, $EE7BD0)
WorldWalkScriptStepUpUpLeft:
    sep #$20
    lda.b world_walk_speed
    eor.b #$FF
    inc a
    sta.b world_party_speed_x
    asl a
    sta.b world_party_speed_y
    lda.b #$FF
    sta.b world_party_speed_x+1
    sta.b world_party_speed_y+1
    lda.b #$00
    sta.b world_party_facing
    rep #$20
    ldx.w #$FFFF
    ldy.w #$FFFE
    jsr.w WorldTileNearParty
    bit.w #$0020
    bne .L1
    lda.b world_party_state
    and.w #$FFEF
    sta.b world_party_state
.L1:
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7D02 WorldWalkScriptSpeedSlowest
; WHAT IT DOES: Command $C0: the party walks at a 64th of a tile a frame.
; HOW: Speed 4 in $F3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D02, $EE7CFC)
WorldWalkScriptSpeedSlowest:
    sep #$20
    lda.b #$04
    sta.b world_walk_speed
    jmp.w WorldWalkScriptNext

; @routine EE:7D0B WorldWalkScriptSpeedSlow
; WHAT IT DOES: Command $C1: the party walks at a 32nd of a tile a frame.
; HOW: Speed 8 in $F3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D0B, $EE7D05)
WorldWalkScriptSpeedSlow:
    sep #$20
    lda.b #$08
    sta.b world_walk_speed
    jmp.w WorldWalkScriptNext

; @routine EE:7D14 WorldWalkScriptSpeedMiddle
; WHAT IT DOES: Command $C2: the party walks at a 16th of a tile a frame.
; HOW: Speed $10 in $F3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D14, $EE7D0E)
WorldWalkScriptSpeedMiddle:
    sep #$20
    lda.b #$10
    sta.b world_walk_speed
    jmp.w WorldWalkScriptNext

; @routine EE:7D1D WorldWalkScriptSpeedFast
; WHAT IT DOES: Command $C3: the party walks at an eighth of a tile a frame.
; HOW: Speed $20 in $F3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D1D, $EE7D17)
WorldWalkScriptSpeedFast:
    sep #$20
    lda.b #$20
    sta.b world_walk_speed
    jmp.w WorldWalkScriptNext

; @routine EE:7D26 WorldWalkScriptSpeedFastest
; WHAT IT DOES: Command $C4: the party walks at a quarter of a tile a frame.
; HOW: Speed $40 in $F3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D26, $EE7D20)
WorldWalkScriptSpeedFastest:
    sep #$20
    lda.b #$40
    sta.b world_walk_speed
    jmp.w WorldWalkScriptNext
