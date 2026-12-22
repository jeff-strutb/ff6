; The world map's script for a vehicle: commands that play a scene or change the vehicle's effect.

; @routine EE:74A4 WorldRideScriptFarFlight
; WHAT IT DOES: Commands E1 to F2: meant to play the flight seen from afar.
; HOW: The scene ends in a far return, but is called here by a near call. The original takes the saved
; data bank, 0, for the bank to return to and goes on at 00:74A9, where there is no program: with
; these commands the machine is lost. The C goes on as if the scene had come back.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE74A4, $EE749E)
WorldRideScriptFarFlight:
    php
    phb
    jsr.w WorldSceneFarFlight
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand

; @routine EE:74B0 WorldRideScriptBeamOther
; WHAT IT DOES: Command F3: plays the scene of the beam that sweeps over the world, the sweep to the
; left.
; HOW: Sets bit 3 of $E9, which the scene and its puffs read. The script rests until the next frame.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE74B0, $EE74AA)
WorldRideScriptBeamOther:
    php
    phb
    sep #$20
    lda.b world_scene_flags
    ora.b #$08
    sta.b world_scene_flags
    jsr.w WorldBeamScene
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptRest

; @routine EE:74C4 WorldRideScriptLoadSprites
; WHAT IT DOES: Command F4: brings other sprite tiles and a palette in.
; HOW: Turns the interrupts, the table channels and the picture off, unpacks the block named at
; EE:B251 to $7E:2000, sends $1800 bytes of it to video memory at $6400 by channel 0, copies the
; palette at D2:EF00 to $7E:E100 and turns the interrupts on again. The picture itself comes back with
; the brightness that the interrupt sends.
; WAITS: for the vertical blank interrupt's mark at $24.
; Entry: nothing. Exit: nothing.
    %at($EE74C4, $EE74BE)
WorldRideScriptLoadSprites:
    php
    phb
    sep #$20
    stz.w NMITIMEN
    stz.w HDMAEN
    lda.b #$80
    sta.w INIDISP
    lda.l world_party_sprites_2
    sta.b world_unpack_from
    lda.l world_party_sprites_2+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_2+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    lda.b #$80
    sta.w VMAIN
    ldx.w #$6400
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    ldx.w #$1800
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$0000
.L1:
    lda.l world_color_sets+768,x
    sta.l world_sprite_colors,x
    inx
    cpx.w #$0020
    bne .L1
    lda.b #$B1
    sta.w NMITIMEN
    stz.b world_frames_passed
.L2:
    lda.b world_frames_passed
    beq .L2
    stz.b world_frames_passed
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptRest

; @routine EE:753D WorldRideScriptBeam
; WHAT IT DOES: Command F5: plays the scene of the beam that sweeps over the world, the sweep to the
; right.
; HOW: Clears bit 3 of $E9, which the scene and its puffs read. The script rests until the next frame.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE753D, $EE7537)
WorldRideScriptBeam:
    php
    phb
    sep #$20
    lda.b world_scene_flags
    and.b #$F7
    sta.b world_scene_flags
    jsr.w WorldBeamScene
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptRest

; @routine EE:7551 WorldRideScriptSplitPalette
; WHAT IT DOES: Command F6: takes the palette apart into red, green and blue, for a later dimming.
; HOW: Calls the work with flags and data bank saved, then reads the next command.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE7551, $EE754B)
WorldRideScriptSplitPalette:
    php
    phb
    jsr.w WorldPaletteSplit
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand

; @routine EE:755D WorldRideScriptLoneFlyer
; WHAT IT DOES: Command F7: puts another flying figure in the airship's place.
; HOW: Changes the effect's number to the one that starts it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE755D, $EE7557)
WorldRideScriptLoneFlyer:
    sep #$20
    lda.b #$12
    sta.l bank0(world_picture_routines)
    jmp.w WorldRideScriptNextCommand

; @routine EE:7568 WorldRideScriptTwoBlasts
; WHAT IT DOES: Command F8: plays the scene of two growing discs of light.
; HOW: Calls the scene with flags and data bank saved, then reads the next command.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE7568, $EE7562)
WorldRideScriptTwoBlasts:
    php
    phb
    jsr.w WorldSceneTwoBlasts
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand

; @routine EE:7574 WorldRideScriptRayAndBlasts
; WHAT IT DOES: Command F9: plays the scene of the ray and the row of blasts, which never comes back.
; HOW: Calls the scene; nothing follows the call.
; WAITS: for ever, in the scene.
; Entry: nothing. Exit: none.
    %at($EE7574, $EE756E)
WorldRideScriptRayAndBlasts:
    php
    phb
    jsr.w WorldSceneRayAndBlasts

; @routine EE:7580 WorldRideScriptFlightCrosses
; WHAT IT DOES: Command FA: plays the scene of the airship that rises before the ground seen from high
; up.
; HOW: Calls the scene with flags and data bank saved, then reads the next command.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE7580, $EE757A)
WorldRideScriptFlightCrosses:
    php
    phb
    jsr.w WorldSceneFlightCrosses
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand

; @routine EE:758C WorldRideScriptBreakup
; WHAT IT DOES: Command FB: lets the airship shake and lose pieces.
; HOW: Changes the effect's number to the one that starts it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE758C, $EE7586)
WorldRideScriptBreakup:
    php
    phb
    sep #$20
    lda.b #$10
    sta.b world_picture_routines
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand

; @routine EE:759B WorldRideScriptShakenFlight
; WHAT IT DOES: Command FC: plays the scene of the airship shaken about above the ground.
; HOW: Changes the effect's number back to the plain airship, then calls the scene with flags, data
; bank and direct page saved, and reads the next command.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE759B, $EE7595)
WorldRideScriptShakenFlight:
    php
    phb
    phd
    sep #$20
    lda.b #$01
    sta.b world_picture_routines
    jsr.w WorldSceneShakenFlight
    pld
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand

; @routine EE:75AF WorldRideScriptOtherVehicle
; WHAT IT DOES: Command FD: changes the airship for another flying vehicle, with a palette of its own.
; HOW: Changes the effect's number to the one that starts it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE75AF, $EE75A9)
WorldRideScriptOtherVehicle:
    sep #$20
    lda.b #$0C
    sta.l bank0(world_picture_routines)
    jmp.w WorldRideScriptNextCommand

; @routine EE:75BA WorldRideScriptSwingingBeams
; WHAT IT DOES: Command FE: plays the scene of the four swinging beams of light.
; HOW: Calls the scene with flags, data bank and direct page saved, then reads the next command.
; WAITS: as the scene does.
; Entry: nothing. Exit: nothing.
    %at($EE75BA, $EE75B4)
WorldRideScriptSwingingBeams:
    php
    phb
    phd
    jsr.w WorldSceneSwingingBeams
    pld
    plb
    plp
    sep #$20
    jmp.w WorldRideScriptNextCommand
