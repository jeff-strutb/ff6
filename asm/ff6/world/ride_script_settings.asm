; The world map's script for a vehicle: commands that set a value, a switch, the fade or the small map.

; @routine EE:71FB WorldRideScriptHold
; WHAT IT DOES: Command C0: says which parts of the view the frame's work leaves alone.
; HOW: The byte goes to $1E. Its bits, as the frame's work reads them: 0 the pad, 1 the heading, 2 the
; horizon's shift, 3 the tilt to the side, 4 the horizon's height, 6 the altitude; bit 5 turns the
; ground by the heading at $75.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE71FB, $EE71F5)
WorldRideScriptHold:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_flight_off
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:7209 WorldRideScriptSetHeading
; WHAT IT DOES: Command C1: sets the heading.
; HOW: Two bytes, a number of degrees, go to $73.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7209, $EE7203)
WorldRideScriptSetHeading:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_heading
    iny
    lda.b [world_script_pointer],y
    sta.b world_heading+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:721C WorldRideScriptSetGroundHeading
; WHAT IT DOES: Command C2: sets the ground's own heading.
; HOW: Two bytes, a number of degrees, go to $75, which counts while bit 5 of $1E is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE721C, $EE7216)
WorldRideScriptSetGroundHeading:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_ground_heading
    iny
    lda.b [world_script_pointer],y
    sta.b world_ground_heading+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:722F WorldRideScriptSetTilt
; WHAT IT DOES: Command C3: sets how far the view tilts to the side.
; HOW: Two bytes go to $83, which each frame works out anew from the turning speed unless bit 3 of $1E
; is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE722F, $EE7229)
WorldRideScriptSetTilt:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_lean
    iny
    lda.b [world_script_pointer],y
    sta.b world_lean+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:7242 WorldRideScriptSetHorizon
; WHAT IT DOES: Command C4: sets the height of the horizon.
; HOW: Two bytes go to $85, whose low byte each frame works out anew from the climb unless bit 4 of
; $1E is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7242, $EE723C)
WorldRideScriptSetHorizon:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_ground_lines_level
    iny
    lda.b [world_script_pointer],y
    sta.b world_ground_lines_level+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:7255 WorldRideScriptSetAltitude
; WHAT IT DOES: Command C5: sets the altitude.
; HOW: Two bytes go to $2F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7255, $EE724F)
WorldRideScriptSetAltitude:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_height
    iny
    lda.b [world_script_pointer],y
    sta.b world_height+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:7268 WorldRideScriptSetSpeed
; WHAT IT DOES: Command C6: sets the flying speed.
; HOW: Two bytes go to $26.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7268, $EE7262)
WorldRideScriptSetSpeed:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_speed
    iny
    lda.b [world_script_pointer],y
    sta.b world_speed+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:727B WorldRideScriptMoveAirship
; WHAT IT DOES: Command C7: puts the airship at another place of the world map.
; HOW: Two bytes, across and down, go to $1F62 and $1F63.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE727B, $EE7275)
WorldRideScriptMoveAirship:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.l bank0(world_airship_place)
    iny
    lda.b [world_script_pointer],y
    sta.l bank0(world_airship_place)+1
    iny
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:732F WorldRideScriptShowVehicle
; WHAT IT DOES: Command D0: shows the vehicle.
; HOW: Clears bit 5 of $E7; while it is set the vehicle and its shadow are drawn below the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE732F, $EE7329)
WorldRideScriptShowVehicle:
    sep #$20
    lda.b world_party_state
    and.b #$DF
    sta.b world_party_state
    jmp.w WorldRideScriptNextCommand

; @routine EE:733A WorldRideScriptHideVehicle
; WHAT IT DOES: Command D1: hides the vehicle.
; HOW: Sets bit 5 of $E7, by which the vehicle and its shadow are drawn below the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE733A, $EE7334)
WorldRideScriptHideVehicle:
    sep #$20
    lda.b world_party_state
    ora.b #$20
    sta.b world_party_state
    jmp.w WorldRideScriptNextCommand

; @routine EE:7402 WorldRideScriptFadeIn
; WHAT IT DOES: Commands D4 to D8: lets the picture come up from the dark.
; HOW: The brightness wanted becomes 15; the frame's work goes there step by step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7402, $EE73FC)
WorldRideScriptFadeIn:
    sep #$20
    lda.b #$0F
    sta.b world_brightness_wanted
    jmp.w WorldRideScriptNextCommand

; @routine EE:740B WorldRideScriptFadeOut
; WHAT IT DOES: Command D9: lets the picture go dark.
; HOW: The brightness wanted becomes 0; the frame's work goes there step by step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE740B, $EE7405)
WorldRideScriptFadeOut:
    sep #$20
    stz.b world_brightness_wanted
    jmp.w WorldRideScriptNextCommand

; @routine EE:7412 WorldRideScriptArrowsShow
; WHAT IT DOES: Command DA: shows the blinking arrow with which the player picks left or right.
; HOW: Sets bit 1 of $E8, the arrow, and bit 2, the pad's left and right change it; the choice is bit
; 7 of $1EB6. The arrow's picture counter at $B660 starts at 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7412, $EE740C)
WorldRideScriptArrowsShow:
    sep #$20
    lda.b world_request_flags
    ora.b #$06
    sta.b world_request_flags
    lda.b #$00
    sta.l world_picture_records
    jmp.w WorldRideScriptNextCommand

; @routine EE:7423 WorldRideScriptArrowsFix
; WHAT IT DOES: Command DB: ends the choice between left and right; the arrow stays.
; HOW: Clears bit 2 of $E8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7423, $EE741D)
WorldRideScriptArrowsFix:
    sep #$20
    lda.b world_request_flags
    and.b #$FB
    sta.b world_request_flags
    jmp.w WorldRideScriptNextCommand

; @routine EE:742E WorldRideScriptArrowsHide
; WHAT IT DOES: Command DC: takes the arrow of the choice away.
; HOW: Clears bit 1 of $E8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE742E, $EE7428)
WorldRideScriptArrowsHide:
    sep #$20
    lda.b world_request_flags
    and.b #$FD
    sta.b world_request_flags
    jmp.w WorldRideScriptNextCommand

; @routine EE:7439 WorldRideScriptHideSmallMap
; WHAT IT DOES: Command DD: puts the small map away.
; HOW: Sets bit 0 of $11F6 and moves the map's sprites and its two marks off the screen. The script
; rests until the next frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7439, $EE7433)
WorldRideScriptHideSmallMap:
    sep #$20
    lda.l bank0(world_flags)
    ora.b #$01
    sta.l bank0(world_flags)
    jsr.w WorldSmallMapHide
    jsr.w WorldSmallMapMarksHide
    jmp.w WorldRideScriptRest

; @routine EE:744E WorldRideScriptSetPair
; WHAT IT DOES: Command DE: sets the two bytes at $7B and $7D.
; HOW: Two bytes of the script, one for each. What reads them does not show here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE744E, $EE7448)
WorldRideScriptSetPair:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    iny
    sta.b world_centre_screen_x
    lda.b [world_script_pointer],y
    iny
    sta.b world_centre_screen_y
    sty.b world_script_place
    jmp.w WorldRideScriptNextCommand

; @routine EE:7461 WorldRideScriptShowSmallMap
; WHAT IT DOES: Command DF: brings the small map back.
; HOW: Clears bit 0 of $11F6 and sets the map's sixteen sprites up again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7461, $EE745B)
WorldRideScriptShowSmallMap:
    sep #$20
    lda.l bank0(world_flags)
    and.b #$FE
    sta.l bank0(world_flags)
    jsr.w WorldSmallMapShow
    jmp.w WorldRideScriptNextCommand
