; The battle clock: how long everyone still waits, the gauges, and Terra's time in her other form.

; @routine C2:111B BattleClockTick
; WHAT IT DOES: Moves the battle's time on by one step: everyone's waits and gauges.
; HOW: The chosen commands are looked at first. Time stands still while a character
; whose menu is open stops it (2F41 with 3A8F). It also runs only when the frame counter
; is neither the one of the last step nor the next one, so a step takes two frames at
; least. The 16-bit count of steps goes up, then every battler in play is gone through
; from the last to the first: the wait before a chosen act, and the gauge if it has not
; run full.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2111B, $C21113)
BattleClockTick:
    php
    sep #$30
    jsr.w BattleCommandsFromMenus
    lda.w battle_menu_open
    and.w clock_stops_for_menu
    bne .L8
    lda.w clock_frame
    ldx.b #$02
.L1:
    cmp.b battle_clock
    beq .L9
    inc a
    dex
    bne .L1
    inc.w clock_steps
    bne .L2
    inc.w clock_steps+1
.L2:
    jsr.w BattleClockServeOne
    ldx.b #$12
.L3:
    cpx.w morphed_battler
    bne .L4
    jsr.w BattleMorphRunDown
.L4:
    lda.w fighter_marks,x
    lsr a
    bcc .L7
    cpx.w monster_gone_inside
    beq .L7
    bit.b #$3A
    bne .L7
    bit.b #$04
    beq .L6
    lda.w party_running
    beq .L5
    lda.w fighter_states_1,x
    bit.b #$02
    bne .L5
    lda.w battler_bit,x
    beq .L5
    bit.w battlers_off_ground
    bne .L5
    bit.w party_as_enemies
    beq .L6
.L5:
    jsr.w BattleClockCountWait
.L6:
    lda.w fighter_gauge,x
    beq .L7
    jsr.w BattleClockFillGauge
.L7:
    dex
    dex
    bpl .L3
    jsr.w BattlePanelGauges
.L8:
    lda.b battle_clock
    sta.w clock_frame
.L9:
    tdc
    plp
    rtl

; @routine C2:1193 BattleClockCountWait
; WHAT IT DOES: Counts the wait between choosing a command and carrying it out.
; HOW: Half the battler's speed is added to its 16-bit count at 3AB4. When the count
; overflows, or its high byte reaches the wait set at 322C, the wait is over: 322C is
; emptied, the battler goes into the line of those to act, and its flag $20 is set.
; WAITS: no.
; Entry: slot, the battler. Exit: nothing.
    %at($C21193, $C2118B)
BattleClockCountWait:
    rep #$20
    lda.w gauge_step,x
    lsr a
    clc
    adc.w act_wait_count,x
    sta.w act_wait_count,x
    sep #$20
    bcs .L1
    xba
    cmp.w act_wait,x
    bcc BattleClockNothing
.L1:
    lda.b #$FF
    sta.w act_wait,x
    jsr.w BattleQueueTurn
    lda.b #$20

; @routine C2:11B4 BattleClockSetFlags
; WHAT IT DOES: Sets flags in how a battler stands with the clock.
; HOW: Or into 3AA0.
; WAITS: no.
; Entry: flags to set; slot, the battler. Exit: all its flags as they are now.
    %at($C211B4, $C211AC)
BattleClockSetFlags:
    ora.w fighter_marks,x
    sta.w fighter_marks,x

; @routine C2:11BA BattleClockNothing
; WHAT IT DOES: Nothing: the return that the clock's routines share.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C211BA, $C211B2)
BattleClockNothing:
    rts

; @routine C2:11BB BattleClockFillGauge
; WHAT IT DOES: Fills a battler's time gauge by one step and, when it is full, makes the battler ready.
; HOW: The speed is added to the 16-bit gauge at 3218. On overflow a character is also
; looked at for running away. The gauge and the wait are emptied. One whose flag $08 was
; already set, or who has a choice waiting (flag $02), gets flag $80 and, if a character,
; its command window; any other goes into the line of those who choose by themselves.
; WAITS: no.
; Entry: slot, the battler. Exit: nothing.
    %at($C211BB, $C211B3)
BattleClockFillGauge:
    rep #$21
    lda.w battler_gauge,x
    adc.w gauge_step,x
    sta.w battler_gauge,x
    sep #$20
    bcc BattleClockNothing
    cpx.b #$08
    bcs .L1
    jsr.w BattleRunIfReady
.L1:
    stz.w fighter_gauge,x
    stz.w turn_wait,x
    lda.b #$FF
    sta.w act_wait,x
    lda.b #$08
    bit.w fighter_marks,x
    bne .L2
    jsr.w BattleClockSetFlags
    bit.b #$02
    beq BattleClockQueueChooser
.L2:
    lda.b #$80
    jsr.w BattleClockSetFlags

; @routine C2:11EF BattleClockOpenWindow
; WHAT IT DOES: Asks the display for the command window of a character whose gauge is full.
; HOW: A monster goes into the line of those who choose by themselves instead. Nothing
; happens when bit 7 of 3205 is clear or bit 7 of B1 set. Otherwise flag $04 is set and
; display request 2 goes out with the character's number at $10, its top bit telling of
; one more state of the character: bit 0 of 3E4D in the US version, bit 4 of 3EF9 (another
; battler controlled) in the Japanese one.
; WAITS: as the display request does.
; Entry: slot, the battler. Exit: nothing.
    %at($C211EF, $C211E7)
BattleClockOpenWindow:
    cpx.b #$08
    bcs BattleClockQueueChooser
    lda.w battler_turn_bits,x
    bpl BattleClockNothing
    lda.b battle_marks
    bmi BattleClockNothing
    lda.b #$04
    jsr.w BattleClockSetFlags
if !JP == 0
    lda.w battler_lasting_marks,x
else
    lda.w fighter_states_2+1,x
endif
if !JP == 0
    lsr a
else
    asl a
    asl a
    asl a
    asl a
endif
    txa
    ror a
    sta.b display_call_member
    lda.b #$02
    jmp.w BattleDisplayCall

; @routine C2:120E BattleClockQueueChooser
; WHAT IT DOES: Puts a battler into the line of those whose command the game chooses.
; HOW: Goes on to the routine that does it.
; WAITS: no.
; Entry: slot, the battler. Exit: nothing.
    %at($C2120E, $C21209)
BattleClockQueueChooser:
    jmp.w BattleQueueGetReady

; @routine C2:1211 BattleMorphRunDown
; WHAT IT DOES: Runs down the time Terra can stay in her other form, and changes her back at its end.
; HOW: The cost per step at 3F32 comes off the 16-bit rest at 3F30. When it runs out the
; rest is made nothing, the routine at C2:0B36 settles what is left, nobody is morphed any
; more, and command 4 (Revert) is put in line for her. The high byte is what her gauge shows.
; WAITS: no.
; Entry: slot, the one who is morphed. Exit: nothing.
    %at($C21211, $C2120C)
BattleMorphRunDown:
    rep #$20
    sec
    lda.w battle_morph_time
    sbc.w morph_time_step
    sta.w battle_morph_time
    sep #$20
    bcs .L1
    stz.w battle_morph_time+1
    jsr.w BattleMorphSupplyPay
    lda.b #$FF
    sta.w morphed_battler
    lda.b #$04
    sta.w action_to_queue
    jsr.w BattleActAnswer
.L1:
    lda.w battle_morph_time+1
    sta.w member_morph_left,x
    rts
