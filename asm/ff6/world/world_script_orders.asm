; The world map's script for a party on foot: leaving for another map, the fades, the small map, pauses.

; @routine EE:7D2F WorldWalkScriptMoveAirship
; WHAT IT DOES: Commands $C5 to $C7: puts the airship at another place of the world map.
; HOW: Two bytes, across and down, go to $1F62 and $1F63.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7D2F, $EE7D29)
WorldWalkScriptMoveAirship:
    sep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.l bank0(world_airship_place)
    iny
    lda.b [world_script_pointer],y
    sta.l bank0(world_airship_place)+1
    iny
    sty.b world_script_place
    jmp.w WorldWalkScriptNext

; @routine EE:7DF4 WorldWalkScriptLoadMap
; WHAT IT DOES: Command $D2: leaves the world map for the map named in the script.
; HOW: Five bytes: the map with its flags (to $F4), the place on it (to $1C) and how to
; open it (to $F1, read as a word, of which the high byte is already the next command's).
; With bit 9 of the map's word the present map, place and facing are kept as the ones to
; come back to. $19 goes from 0 to $FFFF, which ends the main loop, and the script's
; pointer is moved on by what has been read. The offset in $ED is not cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7DF4, $EE7DEE)
WorldWalkScriptLoadMap:
    rep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_map_number
    bit.w #$0200
    beq .L1
    lda.l bank0(map_number_with_flags)
    and.w #$01FF
    sta.l bank0(parent_map)
    sep #$20
    lda.b world_party_place_x+1
    sta.l bank0(parent_map_place)
    lda.b world_party_place_y+1
    sta.l bank0(parent_map_place)+1
    lda.b world_party_facing
    sta.l bank0(parent_map_facing)
    rep #$20
.L1:
    iny
    iny
    lda.b [world_script_pointer],y
    sta.b world_next_map_place
    iny
    iny
    lda.b [world_script_pointer],y
    sta.b world_next_map_flags
    iny
    sty.b world_script_place
    dec.w world_leave_asked
    sep #$20
    lda.b world_script_pointer
    clc
    adc.b world_script_place
    sta.b world_script_pointer
    lda.b world_script_pointer+1
    adc.b world_script_place+1
    sta.b world_script_pointer+1
    lda.b world_script_pointer+2
    adc.b #$00
    sta.b world_script_pointer+2
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7E4C WorldWalkScriptLoadMapDark
; WHAT IT DOES: Command $D3: as WorldWalkScriptLoadMap, but the new map stays dark until its
; script fades it in.
; HOW: The same with bit 6 set in the way of opening the map.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7E4C, $EE7E46)
WorldWalkScriptLoadMapDark:
    rep #$20
    ldy.b world_script_place
    lda.b [world_script_pointer],y
    sta.b world_map_number
    bit.w #$0200
    beq .L1
    lda.l bank0(map_number_with_flags)
    and.w #$01FF
    sta.l bank0(parent_map)
    sep #$20
    lda.b world_party_place_x+1
    sta.l bank0(parent_map_place)
    lda.b world_party_place_y+1
    sta.l bank0(parent_map_place)+1
    lda.b world_party_facing
    sta.l bank0(parent_map_facing)
    rep #$20
.L1:
    iny
    iny
    lda.b [world_script_pointer],y
    sta.b world_next_map_place
    iny
    iny
    lda.b [world_script_pointer],y
    ora.w #$0040
    sta.b world_next_map_flags
    iny
    sty.b world_script_place
    dec.w world_leave_asked
    sep #$20
    lda.b world_script_pointer
    clc
    adc.b world_script_place
    sta.b world_script_pointer
    lda.b world_script_pointer+1
    adc.b world_script_place+1
    sta.b world_script_pointer+1
    lda.b world_script_pointer+2
    adc.b #$00
    sta.b world_script_pointer+2
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7F0E WorldWalkScriptFadeIn
; WHAT IT DOES: Commands $D6 to $D8: has the screen fade in.
; HOW: The brightness to reach, $22, becomes 15; the frame's work moves toward it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7F0E, $EE7F08)
WorldWalkScriptFadeIn:
    sep #$20
    lda.b #$0F
    sta.b world_brightness_wanted
    jmp.w WorldWalkScriptNext

; @routine EE:7F17 WorldWalkScriptFadeOut
; WHAT IT DOES: Command $D9: has the screen fade out.
; HOW: The brightness to reach, $22, becomes 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7F17, $EE7F11)
WorldWalkScriptFadeOut:
    sep #$20
    stz.b world_brightness_wanted
    jmp.w WorldWalkScriptNext

; @routine EE:7F1E WorldWalkScriptHideSmallMap
; WHAT IT DOES: Commands $DA to $DD: takes the small map in the corner away.
; HOW: Sets bit 0 of $11F6 and moves the map's sprites and the two marks on it off the
; screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7F1E, $EE7F18)
WorldWalkScriptHideSmallMap:
    sep #$20
    lda.l bank0(world_flags)
    ora.b #$01
    sta.l bank0(world_flags)
    jsr.w WorldSmallMapHide
    jsr.w WorldSmallMapMarksHide
    jmp.w WorldWalkScriptNext

; @routine EE:7F33 WorldWalkScriptShowSmallMap
; WHAT IT DOES: Commands $DE and $DF: brings the small map in the corner back.
; HOW: Clears bit 0 of $11F6 and lays the map's sprites out again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7F33, $EE7F2D)
WorldWalkScriptShowSmallMap:
    sep #$20
    lda.l bank0(world_flags)
    and.b #$FE
    sta.l bank0(world_flags)
    jsr.w WorldSmallMapShow
    jmp.w WorldWalkScriptNext

; @routine EE:7F45 WorldWalkScriptPause
; WHAT IT DOES: Command $E0: lets the script rest.
; HOW: The byte after the command is the number of rounds, in $EF. The first round lasts
; 15 frames, the frame of the command included, the others 4 each. Bit 2 of $E7 keeps
; the command going until they are over. A count of 0 does not work: the next frame finds
; no count and takes the script's next byte for it.
; WAITS: no; the command lasts for the frames counted.
; Entry: nothing. Exit: nothing.
    %at($EE7F45, $EE7F3F)
WorldWalkScriptPause:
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
    jmp.w WorldWalkScriptFrameDone
.L3:
    lda.b world_party_state
    and.b #$FB
    sta.b world_party_state
    jmp.w WorldWalkScriptFrameDone

; @routine EE:7F76 WorldWalkScriptChangeRider
; WHAT IT DOES: Commands $E1 to $FC: has the party drawn by drawing routine 5, which uses
; the pictures from number $37 on, two for each facing.
; HOW: Puts the routine's number in $CA, the first of the four places for what is drawn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7F76, $EE7F70)
WorldWalkScriptChangeRider:
    sep #$20
    lda.b #$05
    sta.b world_picture_routines
    jmp.w WorldWalkScriptNext
