; The Serpent Trench: what the orders in its course do. Each ends by drawing the frame.

; @routine EE:31F6 WorldTrenchOrderNone
; WHAT IT DOES: Order 0, and $C0 to $DF: nothing happens.
; HOW: Goes straight on to the drawing, with A as it came.
; WAITS: no.
; Entry: the high byte of A goes on to the drawing. Exit: nothing.
    %at($EE31F6, $EE31F0)
WorldTrenchOrderNone:
    jmp.w WorldTrenchDrawTunnel

; @routine EE:31F9 WorldTrenchOrderFork
; WHAT IT DOES: Orders 1 to $3F: at a fork in the trench, takes the other branch if the party chose it.
; HOW: If bit 0 of $E7 is set the course is moved on by as many steps of five bytes as the order's number;
; if not it simply goes on. The order is then done with. The high byte A has on the way out, that of the new
; place in the course or of the word at $E7, goes on to the drawing, which takes it for part of an index.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE31F9, $EE31F3)
WorldTrenchOrderFork:
    lda.b world_party_state
    bit.w #$0001
    beq .L1
    lda.b world_script_command
    and.w #$00FF
    sta.b world_scratch_long_1
    asl a
    asl a
    clc
    adc.b world_scratch_long_1
    adc.b world_place_x
    sta.b world_place_x
.L1:
    sep #$20
    stz.b world_script_command
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3217 WorldTrenchOrderSkip
; WHAT IT DOES: Orders $40 to $7F: goes on further along the course, past a branch that was not taken.
; HOW: The order's number less $3F is how many steps of five bytes to pass over, 1 to 64. The last sum takes
; the carry of the one before, which is 0 for these orders. The high byte of the new place goes on to the
; drawing in A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3217, $EE3211)
WorldTrenchOrderSkip:
    lda.b world_script_command
    and.w #$00FF
    sec
    sbc.w #$003F
    sta.b world_scratch_long_1
    asl a
    asl a
    clc
    adc.b world_scratch_long_1
    adc.b world_place_x
    sta.b world_place_x
    sep #$20
    stz.b world_script_command
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3232 WorldTrenchOrderTurnUp
; WHAT IT DOES: Orders $80 to $9F: sets the speed the picture turns at, towards greater angles, and a time.
; HOW: The two low bits give a speed of 1 to 4 in $29, with zero above it; the next three give the time in
; $73, 2 to 16 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3232, $EE322C)
WorldTrenchOrderTurnUp:
    tdc
    sep #$21
    lda.b world_script_command
    and.b #$03
    inc a
    sta.b world_turn_speed
    stz.b world_turn_speed+1
    lda.b world_script_command
    lsr a
    lsr a
    and.b #$07
    inc a
    asl a
    sta.b world_heading
    sep #$20
    stz.b world_script_command
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3257 WorldTrenchOrderTurnDown
; WHAT IT DOES: Orders $A0 to $BF: sets the speed the picture turns at, towards smaller angles, and a time.
; HOW: The two low bits give a speed of -1 to -4 in $29 and $2A; the next three pick the time for $73 from a
; table of eight, 2 to 90 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3257, $EE3251)
WorldTrenchOrderTurnDown:
    tdc
    sep #$21
    lda.b world_script_command
    and.b #$03
    eor.b #$FF
    sta.b world_turn_speed
    lda.b #$FF
    sta.b world_turn_speed+1
    lda.b world_script_command
    lsr a
    lsr a
    and.b #$07
    tax
    lda.l trench_turn_times,x
    sta.b world_heading
    sep #$20
    stz.b world_script_command
    jmp.w WorldTrenchDrawTunnel

; @routine EE:327A WorldTrenchOrderBattleFirst
; WHAT IT DOES: Order $E0: a battle against one of the two formations of group $29.
; HOW: The next byte of the table of random bytes decides, $C0 and over (one time in four) for the second
; formation. The formation, the trench's background and the setting 8 go to the battle's places, and bit 1
; of $11F6 asks for it. The order is not cleared from $F0.
; Original bug: the count that picks the random byte is meant to be the one at $1F6D, but it is reached with
; a 16-bit address, and the block moves that have just brought the step in leave the data bank at $7F. The
; course has no two battles in a row, so the order always runs in such a frame, and the count used and moved
; on is the byte at $7F:1F6D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE327A, $EE3274)
WorldTrenchOrderBattleFirst:
    lda.w field_random_index
    and.w #$00FF
    tax
    lda.l random_table,x
    sta.b world_scratch_7
    lda.w #$0029
    asl a
    asl a
    tax
    sep #$20
    inc.w field_random_index
    lda.b world_scratch_7
    cmp.b #$C0
    bcc .L1
    inx
    inx
.L1:
    lda.l event_battle_groups,x
    sta.l bank0(battle_formation)
    lda.l event_battle_groups+1,x
    sta.l bank0(battle_formation)+1
    lda.b #$2C
    sta.l bank0(battle_background)
    tdc
    sta.l bank0(battle_background)+1
    lda.b #$08
    sta.l bank0(battle_request_flags)
    lda.l bank0(world_flags)
    ora.b #$02
    sta.l bank0(world_flags)
    jmp.w WorldTrenchDrawTunnel

; @routine EE:32C8 WorldTrenchOrderBattleSecond
; WHAT IT DOES: Order $E1: a battle against one of the two formations of group $90.
; HOW: The same as order $E0 with another group.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE32C8, $EE32C2)
WorldTrenchOrderBattleSecond:
    lda.w field_random_index
    and.w #$00FF
    tax
    lda.l random_table,x
    sta.b world_scratch_7
    lda.w #$0090
    asl a
    asl a
    tax
    sep #$20
    inc.w field_random_index
    lda.b world_scratch_7
    cmp.b #$C0
    bcc .L1
    inx
    inx
.L1:
    lda.l event_battle_groups,x
    sta.l bank0(battle_formation)
    lda.l event_battle_groups+1,x
    sta.l bank0(battle_formation)+1
    lda.b #$2C
    sta.l bank0(battle_background)
    tdc
    sta.l bank0(battle_background)+1
    lda.b #$08
    sta.l bank0(battle_request_flags)
    lda.l bank0(world_flags)
    ora.b #$02
    sta.l bank0(world_flags)
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3316 WorldTrenchOrderBattleSet
; WHAT IT DOES: Order $E2: the battle against the first formation of group $49, with no chance in it.
; HOW: As the orders before it, but nothing is drawn from the random table and the setting in $11E4 is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE3316, $EE3310)
WorldTrenchOrderBattleSet:
    lda.w #$0049
    asl a
    asl a
    tax
    sep #$20
    lda.l event_battle_groups,x
    sta.l bank0(battle_formation)
    lda.l event_battle_groups+1,x
    sta.l bank0(battle_formation)+1
    lda.b #$2C
    sta.l bank0(battle_background)
    tdc
    sta.l bank0(battle_background)+1
    sta.l bank0(battle_request_flags)
    lda.l bank0(world_flags)
    ora.b #$02
    sta.l bank0(world_flags)
    jmp.w WorldTrenchDrawTunnel

; @routine EE:334A WorldTrenchOrderSpareFirst
; WHAT IT DOES: Order $F0: nothing happens.
; HOW: Goes straight on to the drawing. The order's number doubled is still in A, so its high byte is 1.
; WAITS: no.
; Entry: the high byte of A goes on to the drawing. Exit: nothing.
    %at($EE334A, $EE3344)
WorldTrenchOrderSpareFirst:
    jmp.w WorldTrenchDrawTunnel

; @routine EE:334D WorldTrenchOrderSpareSecond
; WHAT IT DOES: Order $F1: nothing happens.
; HOW: Goes straight on to the drawing.
; WAITS: no.
; Entry: the high byte of A goes on to the drawing. Exit: nothing.
    %at($EE334D, $EE3347)
WorldTrenchOrderSpareSecond:
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3350 WorldTrenchOrderSpareThird
; WHAT IT DOES: Order $F2: nothing happens.
; HOW: Goes straight on to the drawing.
; WAITS: no.
; Entry: the high byte of A goes on to the drawing. Exit: nothing.
    %at($EE3350, $EE334A)
WorldTrenchOrderSpareThird:
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3353 WorldTrenchOrderSpareFourth
; WHAT IT DOES: Order $F3: nothing happens.
; HOW: Goes straight on to the drawing.
; WAITS: no.
; Entry: the high byte of A goes on to the drawing. Exit: nothing.
    %at($EE3353, $EE334D)
WorldTrenchOrderSpareFourth:
    jmp.w WorldTrenchDrawTunnel

; @routine EE:3356 WorldTrenchOrderEnd
; WHAT IT DOES: Order $FF: the trench is behind the party.
; HOW: Sets the brightness to fade to to zero and counts up $19; the trench's loop leaves once $19 is not
; zero and the screen has gone dark.
; WAITS: no.
; Entry: the high byte of A goes on to the drawing. Exit: nothing.
    %at($EE3356, $EE3350)
WorldTrenchOrderEnd:
    sep #$20
    stz.b world_script_command
    stz.b world_brightness_wanted
    rep #$20
    inc.b world_leave_asked
    jmp.w WorldTrenchDrawTunnel
