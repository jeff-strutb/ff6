; The world map's script for a vehicle: reading commands, moving, flags, jumps, pauses and the end.

; @routine EE:7084 WorldRideScriptStep
; WHAT IT DOES: One frame of the world map's script.
; HOW: A command that goes on is done again from the number kept at $F0; otherwise the next one is
; read.
; WAITS: as the commands do that play a scene.
; Entry: the script's pointer at $EA and $ED. Exit: nothing.
    %at($EE7084, $EE707E)
WorldRideScriptStep:
    php
    sep #$20
    rep #$10
    lda.b world_party_state
    bit.b #$04
    beq WorldRideScriptNextCommand
    lda.b world_script_command
    bra WorldRideScriptDoCommand

; @routine EE:7093 WorldRideScriptNextCommand
; WHAT IT DOES: Reads the next command of the world map's script and does it.
; HOW: Keeps the command's number at $F0, moves the offset at $ED on by one and goes on into the
; jump through the table.
; WAITS: as the commands do that play a scene.
; Entry: the script's pointer at $EA and $ED. Exit: nothing.
    %at($EE7093, $EE708D)
WorldRideScriptNextCommand:
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_script_command
    iny
    sty.b world_script_place

; @routine EE:709C WorldRideScriptDoCommand
; WHAT IT DOES: Does the command whose number is given.
; HOW: Jumps through the table at EE:76FB, two bytes to a command.
; WAITS: as the commands do that play a scene.
; Entry: the command. Exit: nothing.
    %at($EE709C, $EE7096)
WorldRideScriptDoCommand:
    rep #$20
    and.w #$00FF
    asl a
    tax
    jmp.w (WorldRideScriptCommandTable,x)

; @routine EE:70A6 WorldRideScriptRest
; WHAT IT DOES: Ends the script's work for this frame.
; HOW: Only the way out: takes back the flags that the frame's step saved.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE70A6, $EE70A0)
WorldRideScriptRest:
    plp
    rts

; @routine EE:70A8 WorldRideScriptMoveVehicle
; WHAT IT DOES: Commands 00 to 7F: presses the vehicle's buttons for some frames.
; HOW: The byte after the command is the number of further frames. The command's bits become a
; button word at $60, which the script's steering reads: bit 0 both L and R, so that a turn is sharp;
; bit 1 B, slower; bit 2 A, faster; bits 3 to 6 right, left, down and up. The steering takes them up
; in the same frame.
; WAITS: no.
; Entry: the command at $F0. Exit: nothing.
    %at($EE70A8, $EE70A2)
WorldRideScriptMoveVehicle:
    sep #$20
    rep #$10
    lda.b world_party_state
    bit.b #$04
    bne .L1
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_script_count
    iny
    sty.b world_script_place
    lda.b world_party_state
    ora.b #$04
    sta.b world_party_state
.L1:
    stz.b world_scratch_5
    stz.b world_scratch_5+1
    lda.b world_script_command
    bit.b #$01
    beq .L2
    lda.b #$30
    ora.b world_scratch_5
    sta.b world_scratch_5
.L2:
    lda.b world_script_command
    bit.b #$02
    beq .L3
    lda.b #$80
    ora.b world_scratch_5+1
    sta.b world_scratch_5+1
.L3:
    lda.b world_script_command
    bit.b #$04
    beq .L4
    lda.b #$80
    ora.b world_scratch_5
    sta.b world_scratch_5
.L4:
    lda.b world_script_command
    lsr a
    lsr a
    lsr a
    and.b #$0F
    ora.b world_scratch_5+1
    sta.b world_scratch_5+1
    lda.b world_script_count
    beq .L5
    dec a
    sta.b world_script_count
    jmp.w WorldRideScriptRest
.L5:
    lda.b world_party_state
    and.b #$FB
    sta.b world_party_state
    jmp.w WorldRideScriptRest

; @routine EE:7107 WorldRideScriptJumpIfAny
; WHAT IT DOES: Commands 80 to B7: jumps if any of one to eight conditions about event flags is met.
; HOW: The low three bits of the command are the number of conditions less one. Each is a word: the
; flag's number, and in bit 15 whether it must be set or clear. The three-byte address behind them
; counts from CA:0000. The flag's bit comes from the table at EE:7CFA.
; WAITS: no.
; Entry: the command at $F0. Exit: nothing.
    %at($EE7107, $EE7101)
WorldRideScriptJumpIfAny:
    sep #$20
    lda.b world_script_command
    and.b #$07
    inc a
    sta.b world_scratch_1
    ldy.b world_script_place
    rep #$20
    lda.b world_script_command
    and.w #$0007
    inc a
    asl a
    clc
    adc.b world_script_place
    sta.b world_script_place
.L1:
    rep #$20
    lda.b [world_script_pointer],y
    iny
    iny
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    and.w #$7FFF
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b world_scratch_2+1
    bmi .L2
    lda.w event_flags,x
    and.b world_scratch_3
    beq .L4
    bra .L3
.L2:
    lda.w event_flags,x
    and.b world_scratch_3
    bne .L4
.L3:
    dec.b world_scratch_1
    bne .L1
    ldy.b world_script_place
    iny
    iny
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand
.L4:
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    clc
    adc.b #$00
    sta.b world_scratch_long_1
    iny
    lda.b [world_script_pointer],y
    adc.b #$00
    sta.b world_scratch_long_1+1
    iny
    lda.b [world_script_pointer],y
    adc.b #$CA
    sta.b world_script_pointer+2
    ldy.b world_scratch_long_1
    sty.b world_script_pointer
    stz.b world_script_place
    stz.b world_script_place+1
    jmp.w WorldRideScriptNextCommand

; @routine EE:7181 WorldRideScriptJumpIfAll
; WHAT IT DOES: Commands B8 to BF: jumps if all of one to eight conditions about event flags are met.
; HOW: Laid out like the commands that jump on any condition; the first one that is not met ends the
; search and the script goes on behind the address.
; WAITS: no.
; Entry: the command at $F0. Exit: nothing.
    %at($EE7181, $EE717B)
WorldRideScriptJumpIfAll:
    sep #$20
    lda.b world_script_command
    and.b #$07
    inc a
    sta.b world_scratch_1
    ldy.b world_script_place
    rep #$20
    lda.b world_script_command
    and.w #$0007
    inc a
    asl a
    clc
    adc.b world_script_place
    sta.b world_script_place
.L1:
    rep #$20
    lda.b [world_script_pointer],y
    iny
    iny
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    and.w #$7FFF
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b world_scratch_2+1
    bmi .L2
    lda.w event_flags,x
    and.b world_scratch_3
    bne .L4
    bra .L3
.L2:
    lda.w event_flags,x
    and.b world_scratch_3
    beq .L4
.L3:
    dec.b world_scratch_1
    bne .L1
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    clc
    adc.b #$00
    sta.b world_scratch_long_1
    iny
    lda.b [world_script_pointer],y
    adc.b #$00
    sta.b world_scratch_long_1+1
    iny
    lda.b [world_script_pointer],y
    adc.b #$CA
    sta.b world_script_pointer+2
    ldy.b world_scratch_long_1
    sty.b world_script_pointer
    stz.b world_script_place
    stz.b world_script_place+1
    jmp.w WorldRideScriptNextCommand
.L4:
    ldy.b world_script_place
    iny
    iny
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:7292 WorldRideScriptFlagSet
; WHAT IT DOES: Command C8: sets an event flag.
; HOW: The word after the command is the flag's number; the bit comes from the table at EE:7CFA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7292, $EE728C)
WorldRideScriptFlagSet:
    rep #$30
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    iny
    iny
    sty.b world_script_place
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.w event_flags,x
    ora.b world_scratch_3
    sta.w event_flags,x
    jmp.w WorldRideScriptNextCommand

; @routine EE:72BB WorldRideScriptFlagClear
; WHAT IT DOES: Command C9: clears an event flag.
; HOW: As the command that sets one, with the bit turned round at $5C first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE72BB, $EE72B5)
WorldRideScriptFlagClear:
    rep #$30
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    iny
    iny
    sty.b world_script_place
    sta.b world_scratch_2
    and.w #$0007
    tax
    lda.l world_bit_masks,x
    sta.b world_scratch_3
    lda.b world_scratch_2
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b world_scratch_3
    eor.b #$FF
    sta.b world_scratch_3
    lda.w event_flags,x
    and.b world_scratch_3
    sta.w event_flags,x
    jmp.w WorldRideScriptNextCommand

; @routine EE:7473 WorldRideScriptWait
; WHAT IT DOES: Command E0: rests for a while.
; HOW: The byte after the command counts long steps: the first lasts 15 frames, each further one 4.
; $F1 counts the frames of a step, $EF the steps. A length of 0 cannot be told from a command that
; has not begun: the next frame takes the byte after it for the length.
; WAITS: no; it is taken up again in each frame.
; Entry: nothing. Exit: nothing.
    %at($EE7473, $EE746D)
WorldRideScriptWait:
    sep #$20
    lda.b world_script_count
    bne .L1
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_script_count
    iny
    sty.b world_script_place
    lda.b #$0F
    sta.b world_next_map_flags
    lda.b world_party_state
    ora.b #$04
    sta.b world_party_state
.L1:
    dec.b world_next_map_flags
    bne .L2
    dec.b world_script_count
    beq .L3
    lda.b #$04
    sta.b world_next_map_flags
.L2:
    jmp.w WorldRideScriptRest
.L3:
    lda.b world_party_state
    and.b #$FB
    sta.b world_party_state
    jmp.w WorldRideScriptRest

; @routine EE:75C8 WorldRideScriptEnd
; WHAT IT DOES: Command FF: ends the script and gives the player the vehicle back.
; HOW: Clears the two low bits of $E7, by which the frame's work knows that a script runs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE75C8, $EE75C2)
WorldRideScriptEnd:
    sep #$20
    lda.b world_party_state
    and.b #$FC
    sta.b world_party_state
    jmp.w WorldRideScriptRest

; The jump table of WorldRideScriptDoCommand.
    %at($EE76FB, $EE76F5)
WorldRideScriptCommandTable:
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptMoveVehicle)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAny)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptJumpIfAll)
    dw lo16(WorldRideScriptHold)
    dw lo16(WorldRideScriptSetHeading)
    dw lo16(WorldRideScriptSetGroundHeading)
    dw lo16(WorldRideScriptSetTilt)
    dw lo16(WorldRideScriptSetHorizon)
    dw lo16(WorldRideScriptSetAltitude)
    dw lo16(WorldRideScriptSetSpeed)
    dw lo16(WorldRideScriptMoveAirship)
    dw lo16(WorldRideScriptFlagSet)
    dw lo16(WorldRideScriptFlagClear)
    dw lo16(WorldRideScriptBattle)
    dw lo16(WorldRideScriptBattle)
    dw lo16(WorldRideScriptBattle)
    dw lo16(WorldRideScriptBattle)
    dw lo16(WorldRideScriptBattle)
    dw lo16(WorldRideScriptBattle)
    dw lo16(WorldRideScriptShowVehicle)
    dw lo16(WorldRideScriptHideVehicle)
    dw lo16(WorldRideScriptLoadMap)
    dw lo16(WorldRideScriptLoadMapDark)
    dw lo16(WorldRideScriptFadeIn)
    dw lo16(WorldRideScriptFadeIn)
    dw lo16(WorldRideScriptFadeIn)
    dw lo16(WorldRideScriptFadeIn)
    dw lo16(WorldRideScriptFadeIn)
    dw lo16(WorldRideScriptFadeOut)
    dw lo16(WorldRideScriptArrowsShow)
    dw lo16(WorldRideScriptArrowsFix)
    dw lo16(WorldRideScriptArrowsHide)
    dw lo16(WorldRideScriptHideSmallMap)
    dw lo16(WorldRideScriptSetPair)
    dw lo16(WorldRideScriptShowSmallMap)
    dw lo16(WorldRideScriptWait)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptFarFlight)
    dw lo16(WorldRideScriptBeamOther)
    dw lo16(WorldRideScriptLoadSprites)
    dw lo16(WorldRideScriptBeam)
    dw lo16(WorldRideScriptSplitPalette)
    dw lo16(WorldRideScriptLoneFlyer)
    dw lo16(WorldRideScriptTwoBlasts)
    dw lo16(WorldRideScriptRayAndBlasts)
    dw lo16(WorldRideScriptFlightCrosses)
    dw lo16(WorldRideScriptBreakup)
    dw lo16(WorldRideScriptShakenFlight)
    dw lo16(WorldRideScriptOtherVehicle)
    dw lo16(WorldRideScriptSwingingBeams)
    dw lo16(WorldRideScriptEnd)
