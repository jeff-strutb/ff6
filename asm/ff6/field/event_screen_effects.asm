; Event commands for fades, flashes, shaking, mosaic, the spotlight and moving tiles.

; @routine C0:A784 EventStopColourMath
; WHAT IT DOES: Event command $54: ends a tint of the whole screen at once.
; HOW: Zeroes the strength and its step and brings back the layer settings that were
; put aside at $4F and $53.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A784, $C0A6B9)
EventStopColourMath:
    stz.b tint_strength
    stz.b tint_step
    lda.b colour_math_layers_kept
    sta.b colour_math_layers
    lda.b sub_screen_layers_kept
    sta.b sub_screen_layers
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A795 EventFlashScreen
; WHAT IT DOES: Event command $55: flashes the screen in a colour, which then dies down.
; HOW: Puts the layer settings aside unless a tint is on already, adds the fixed colour
; to the first three layers at full strength and lets it fall by 8 each time.
; WAITS: no.
; Entry: the colour in the top three bits of the byte after the command. Exit: what the
; script's next commands leave.
    %at($C0A795, $C0A6CA)
EventFlashScreen:
    lda.b tint_strength
    bne .L1
    lda.b colour_math_layers
    sta.b colour_math_layers_kept
    lda.b sub_screen_layers
    sta.b sub_screen_layers_kept
    stz.b sub_screen_layers
.L1:
    lda.b #$07
    sta.b colour_math_layers
    lda.b event_parameters
    and.b #$E0
    sta.b tint_colour
    lda.b #$F8
    sta.b tint_strength
    lda.b #$08
    sta.b tint_step
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A7BA EventAddColour
; WHAT IT DOES: Event command $56: brings up a colour added to the screen, or lets one that is on go.
; HOW: With no tint on, the parameter starts one. With one on, its step loses the top
; bit, which makes it fall instead of rise, and the parameter is not looked at.
; WAITS: no.
; Entry: colour, speed and strength in the byte after the command. Exit: what the script's
; next commands leave.
    %at($C0A7BA, $C0A6EF)
EventAddColour:
    lda.b tint_strength
    bne .L1
    lda.b event_parameters
    jsr.w FieldColourAddFade
    bra .L2
.L1:
    lda.b tint_step
    and.b #$7F
    sta.b tint_step
.L2:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A7D0 EventSubtractColour
; WHAT IT DOES: Event command $57: brings up a colour taken from the screen, or lets one that is on go.
; HOW: As command $56, starting the tint with the routine that subtracts.
; WAITS: no.
; Entry: colour, speed and strength in the byte after the command. Exit: what the script's
; next commands leave.
    %at($C0A7D0, $C0A705)
EventSubtractColour:
    lda.b tint_strength
    bne .L1
    lda.b event_parameters
    jsr.w FieldColourTakeFade
    bra .L2
.L1:
    lda.b tint_step
    and.b #$7F
    sta.b tint_step
.L2:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A7E6 EventShakeScreen
; WHAT IT DOES: Event command $58: shakes the screen, or stops it.
; HOW: Stores the parameter: bits 0 and 1 how far, 2 and 3 how often, 4 to 6 which
; backgrounds, 7 the sprites.
; WAITS: no.
; Entry: the parameter byte after the command. Exit: what the script's next commands leave.
    %at($C0A7E6, $C0A71B)
EventShakeScreen:
    lda.b event_parameters
    sta.w shake_order
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A7F0 EventFadeIn
; WHAT IT DOES: Event command $96: starts fading the screen in at the usual speed.
; HOW: Step $10 in $4A, brightness starting from $10 in $4C.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A7F0, $C0A725)
EventFadeIn:
    lda.b #$10
    sta.b field_fade_step
    lda.b #$10
    sta.b fade_brightness
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A7FD EventFadeOut
; WHAT IT DOES: Event command $97: starts fading the screen out at the usual speed.
; HOW: Step $10 in $4A with the top bit for down, brightness starting from $F0 in $4C.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A7FD, $C0A732)
EventFadeOut:
    lda.b #$90
    sta.b field_fade_step
    lda.b #$F0
    sta.b fade_brightness
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A80A EventFadeInAtSpeed
; WHAT IT DOES: Event command $59: starts fading the screen in at a given speed.
; HOW: As command $96, with the step from the script.
; WAITS: no.
; Entry: the step in the byte after the command. Exit: what the script's next commands leave.
    %at($C0A80A, $C0A73F)
EventFadeInAtSpeed:
    lda.b event_parameters
    sta.b field_fade_step
    lda.b #$10
    sta.b fade_brightness
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A817 EventFadeOutAtSpeed
; WHAT IT DOES: Event command $5A: starts fading the screen out at a given speed.
; HOW: As command $97, with the step from the script.
; WAITS: no.
; Entry: the step in the byte after the command. Exit: what the script's next commands leave.
    %at($C0A817, $C0A74C)
EventFadeOutAtSpeed:
    lda.b event_parameters
    ora.b #$80
    sta.b field_fade_step
    lda.b #$F0
    sta.b fade_brightness
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A826 EventStopFade
; WHAT IT DOES: Event command $5B: stops a fade where it is.
; HOW: Zeroes its step.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A826, $C0A75B)
EventStopFade:
    stz.b field_fade_step
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A82D EventHoldForFade
; WHAT IT DOES: Event command $5C: holds the script until the fade is over.
; HOW: Sets the flag $40 in $E1; the command loop then waits for $4A to be zero.
; WAITS: no; the script is held, not the program.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A82D, $C0A762)
EventHoldForFade:
    lda.b event_wait_for
    ora.b #$40
    sta.b event_wait_for
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:AACB EventMosaic
; WHAT IT DOES: Event command $62: breaks the picture into large blocks that get smaller again.
; HOW: Stores the speed and starts the countdown at $1E00.
; WAITS: no.
; Entry: the speed in the byte after the command. Exit: what the script's next commands leave.
    %at($C0AACB, $C0AA00)
EventMosaic:
    lda.b event_parameters
    sta.w mosaic_speed
    ldx.w #$1E00
    stx.w mosaic_count
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:AADB EventSpotlight
; WHAT IT DOES: Event command $63: opens or closes the circle of light round the leader.
; HOW: The size wanted, 0 to 31, with the top bit set to say it is on; the size on
; show moves towards twice that, and at zero the light goes off by itself.
; WAITS: no.
; Entry: the size in the byte after the command. Exit: what the script's next commands leave.
    %at($C0AADB, $C0AA10)
EventSpotlight:
    lda.b event_parameters
    and.b #$1F
    ora.b #$80
    sta.w lamp_order
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:AAE9 EventMovingTilesFrame
; WHAT IT DOES: Event command $64: meant to choose the picture a group of moving tiles shows.
; HOW: Writes twice the number to the low byte of the group's counter and zero to the
; high byte. The picture is taken from bits 1 and 2 of the high byte, so in effect
; every number starts the group again at its first picture.
; WAITS: no.
; Entry: the group and the picture after the command. Exit: what the script's next commands leave.
    %at($C0AAE9, $C0AA1E)
EventMovingTilesFrame:
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$0D
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.b event_parameters+1
    and.b #$03
    asl a
    sta.w tile_anim_clock,x
    stz.w tile_anim_clock+1,x
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:AB09 EventMovingTilesSpeed
; WHAT IT DOES: Event command $65: sets how fast, and which way, a group of moving tiles runs.
; HOW: The low seven bits times 16 are what is added to the counter each time; with the top
; bit set it is taken away instead.
; WAITS: no.
; Entry: the group and the speed after the command. Exit: what the script's next commands leave.
    %at($C0AB09, $C0AA3E)
EventMovingTilesSpeed:
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$0D
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    lda.b event_parameters+1
    and.b #$7F
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_3
    tdc
    sep #$20
    lda.b event_parameters+1
    bpl .L1
    rep #$20
    lda.b field_scratch_3
    eor.b all_ones_word
    inc a
    sta.b field_scratch_3
    tdc
    sep #$20
.L1:
    rep #$20
    lda.b field_scratch_3
    sta.w tile_anim_speed,x
    tdc
    sep #$20
    lda.b #$03
    jmp.w EventNextCommand
