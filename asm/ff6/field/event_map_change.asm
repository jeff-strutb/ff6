; Event commands that take the party to another map.

; @routine C0:AB47 EventChangeMapWithFade
; WHAT IT DOES: Event command $6A: fades the screen out and goes to another map.
; HOW: Saves where the characters stand, starts the fade, holds the script until it is
; over, and asks for the map as command $6B does.
; WAITS: no; the script is held, not the program.
; Entry: the map word, the place and the options after the command. Exit: the script is
; left until the next pass.
    %at($C0AB47, $C0AA7C)
EventChangeMapWithFade:
    jsr.w ObjectSavePlaces
    jsr.w FieldFadeOut
    lda.b event_wait_for
    ora.b #$40
    sta.b event_wait_for
    bra EventRequestMap

; @routine C0:AB55 EventChangeMap
; WHAT IT DOES: Event command $6B: goes to another map at once.
; HOW: Saves where the characters stand and stops any fade, so that the main loop does
; not hold the change back.
; WAITS: no.
; Entry: the map word, the place and the options after the command. Exit: the script is
; left until the next pass.
    %at($C0AB55, $C0AA8A)
EventChangeMap:
    jsr.w ObjectSavePlaces
    stz.b field_fade_step

; @routine C0:AB5A EventRequestMap
; WHAT IT DOES: Notes the map to go to, where on it the party stands, and how it is shown.
; HOW: The word after the command has the map in its low nine bits. Bit 9 also makes this
; map and place the ones to come back to later. Map $1FF goes back there, one step
; out of the door and turned round, map $1FE goes back to the very tile. Maps 0 to 2 are
; the worlds: the place goes to $1F60, and the script's next command is noted at $11FD so that
; the script can go on there. For the rest the place goes to $1FC0, bits 12 and 13 of the
; word are the way the leader faces and bit 11 asks for the map's name to be shown.
; WAITS: no.
; Entry: $EB the map word, $ED across, $EE down, $EF options. Exit: the script is left
; until the next pass.
    %at($C0AB5A, $C0AA8F)
EventRequestMap:
    lda.b #$01
    sta.b map_wanted
    lda.b event_parameters+4
    sta.w map_open_flags
    rep #$20
    lda.b event_parameters
    and.w #$0200
    beq .L1
    lda.b event_parameters
    and.w #$01FF
    sta.w parent_map
    lda.b event_parameters+2
    sta.w parent_map_place
.L1:
    lda.b event_parameters
    sta.w map_next
    and.w #$01FF
    cmp.w #$01FF
    beq .L5
    cmp.w #$01FE
    beq .L6
    tax
    tdc
    sep #$20
    cpx.w #$0003
    bcs .L3
    ldx.b event_parameters+2
    stx.w world_party_place
.L2:
    rep #$21
    lda.b event_pointer
    adc.w #$0006
    sta.w map_change_event
    sep #$20
    lda.b event_pointer+2
    adc.b #$00
    sta.w map_change_event+2
    tdc
    bra .L9
.L3:
    lda.b event_parameters+2
    sta.w arrival_tile_x
    lda.b event_parameters+3
    sta.w arrival_tile_y
.L4:
    lda.b event_parameters+1
    and.b #$30
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w arrival_facing
    lda.b event_parameters+1
    and.b #$08
    sta.w map_name_wanted
    bra .L9
.L5:
    jsr.w MapStepFromParentPlace
    bra .L7
.L6:
    tdc
    sep #$20
    lda.w parent_map_facing
    sta.w return_facing
.L7:
    rep #$20
    lda.b event_parameters
    and.w #$FE00
    ora.w parent_map
    sta.w map_next
    and.w #$01FF
    cmp.w #$0003
    bcs .L8
    lda.w parent_map_place
    sta.w world_party_place
    tdc
    sep #$20
    bra .L2
.L8:
    lda.w parent_map_place
    sta.w arrival_tile_x
    tdc
    sep #$20
    bra .L4
.L9:
    lda.b #$06
    jmp.w EventPassCommand
