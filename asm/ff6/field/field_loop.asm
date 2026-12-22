; The field's main loop, the two interrupts under it, and the trip to the world map.

; @routine C0:007F FieldStartMap
; WHAT IT DOES: Goes into the main loop so that it begins by bringing in a map.
; HOW: Calls the fade finished and sets the flag that asks for a map.
; WAITS: as the main loop does.
; Entry: what the accumulator holds; its high byte goes on. Exit: none.
    %at($C0007F, $C0007F)
FieldStartMap:
    stz.b field_fade_step
    lda.b #$01
    sta.b map_wanted

; @routine C0:0085 FieldMainLoop
; WHAT IT DOES: One turn of the field's main loop: brings in a new map if one is wanted, then for
; one frame runs the event script, doors, random battles, the menu, the objects, the scrolling and the
; special effects.
; HOW: A map is brought in once the screen has faded out (no fade running, and the map flag
; set); the first three maps are the worlds, which another program runs. After the frame's
; vertical blank the parts are called in turn. Whenever one of them asked for another map or a
; reload, the turn starts again from the top. At the end the beam's place is noted, to know
; how much of the frame the work took, with the longest at $0632.
; The accumulator is carried from part to part because some copy all of it into an index; of a
; value handed on, they read the high byte alone, the low one being written first.
; WAITS: for the vertical blank, once a turn.
; Entry: what the accumulator holds. Exit: none; every way out leads round again.
    %at($C00085, $C00085)
FieldMainLoop:
    lda.b field_fade_step
    bne .L2
    lda.b map_wanted
    beq .L2
    rep #$20
    lda.w map_next
    and.w #$03FF
    tax
    tdc
    sep #$20
    cpx.w #$0003
    bcs .L1
    jsr.w FieldRunWorldMap
    jmp.w FieldStartMap
.L1:
    jsr.w FieldOpenMap
    jsr.w FieldScreenOn
.L2:
    jsr.w FieldWaitVblank
    jsr.w FieldShakeFrame
    jsr.w MapPaletteCycleStep
    ldy.w leader_object
    rep #$20
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b leader_tile_y
    rep #$20
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b leader_tile_x
    tdc
    jsr.w FieldTimerStartEvent
    jsr.w FieldTileTriggerStartEvent
    jsr.w FieldTimersCount
    jsr.w EventFrame
    lda.b field_fade_step
    bne .L3
    lda.b map_wanted
    bne FieldMainLoop
.L3:
    jsr.w MapCheckExits
    lda.b field_fade_step
    bne .L4
    lda.b map_wanted
    bne FieldMainLoop
.L4:
    jsr.w FieldStepEncounter
    lda.w reload_wanted
    beq .L5
    stz.w reload_wanted
    ldx.w #$0000
    stx.b event_pointer
    lda.b #$CA
    sta.b event_pointer+2
    jsr.w FieldReloadKeepExperience
    jsr.w FieldRestorePartyObjects
    jmp.w FieldStartMap
.L5:
    lda.b battle_wanted
    beq .L6
    stz.b battle_wanted
    jsr.w FieldEnterBattle
    jmp.w FieldStartMap
.L6:
    jsr.w DialogUpdate
    jsr.w FieldWindowOpenClose
    jsr.w ObjectMoveSome
    jsr.w MapScrollLayers
    jsr.w ObjectMoveAll
    jsr.w MapBuildLayer1Half
    jsr.w MapBuildLayer2Half
    jsr.w MapLayer3BuildHalfScreen
    jsr.w MapBuildNewStrips
    jsr.w SpriteBuildAll
    jsr.w MapDrawOverlaySprites
    jsr.w FieldCheckPartySwitch
    jsr.w ObjectStartTouchEvent
    jsr.w FieldLampFrame
    jsr.w FieldBeamFrame
    jsr.w FieldSearchlightFrame
    jsr.w FieldTimerDraw
    lda.b field_frame_count_2
    bne .L7
    stz.w work_end_line_most
.L7:
    lda.w SLHV
    lda.w OPHCT
    sta.w work_end_dot
    lda.w OPHCT
    lda.w OPVCT
    sta.w work_end_line
    lda.w OPVCT
    lda.w work_end_line
    cmp.w work_end_line_most
    bcc .L8
    sta.w work_end_line_most
.L8:
    jsr.w FieldCheckMenuButton
    jmp.w FieldMenuAndLoop

; @routine C0:0179 FieldNextTurn
; WHAT IT DOES: Starts the main loop's next turn.
; HOW: A jump back to its head.
; WAITS: as the main loop does.
; Entry: what the accumulator holds. Exit: none.
    %at($C00179, $C00179)
FieldNextTurn:
    jmp.w FieldMainLoop

; @routine C0:0182 FieldVblank
; WHAT IT DOES: The field's vertical blank interrupt: everything that has to reach the picture
; chip while the screen is not drawn, then the buttons and the frame counters.
; HOW: The brightness, the colours and the sprites go every time, then the strips of map tiles
; that scrolling has brought in. A strip is ready to go when its flag is 2. Layer 1's upright strip
; goes first. If layer 2's upright strip is ready it goes too, and the level strips of both layers wait
; for the next frame; else those go, and after layer 2's the test starts again at layer 1's.
; Of layer 3 the upright strip goes, or else the level one. Last come the objects' pictures, the
; dialogue's letters, the scrolling, and the tables that change registers line by line.
; All registers are kept.
; WAITS: no.
; Entry: nothing; the vertical blank starts it, through the jump at $1500. Exit: nothing.
    %at($C00182, $C00182)
FieldVblank:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    rep #$10
    sep #$20
    ldx.w #$0000
    phx
    pld
    tdc
    pha
    plb
    lda.w RDNMI
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$A1
    sta.w NMITIMEN
    jsr.w FieldFadeFrame
    jsr.w FieldSendColours
    jsr.w FieldSendSprites
    jsr.w MapSendRedrawnLayers
    lda.w layer1_column_state
    cmp.b #$02
    bne .L1
    jsr.w MapLayer1SendColumn
    stz.w layer1_column_state
.L1:
    lda.w layer2_column_state
    cmp.b #$02
    bne .L2
    jsr.w MapLayer2SendColumn
    stz.w layer2_column_state
    bra .L4
.L2:
    lda.w layer1_row_state
    cmp.b #$02
    bne .L3
    jsr.w MapLayer1SendRow
    stz.w layer1_row_state
.L3:
    lda.w layer2_row_state
    cmp.b #$02
    bne .L4
    jsr.w MapLayer2SendRow
    stz.w layer2_row_state
    bra .L2
.L4:
    lda.w layer3_column_state
    cmp.b #$02
    bne .L5
    jsr.w MapLayer3SendColumn
    stz.w layer3_column_state
    bra .L6
.L5:
    lda.w layer3_row_state
    cmp.b #$02
    bne .L6
    jsr.w MapLayer3SendRow
    stz.w layer3_row_state
.L6:
    jsr.w ObjectSendPictures
    jsr.w FieldChoiceMoveCursor
    jsr.w FieldDialogSendIfReady
    jsr.w FieldDialogClearPart
    lda.b #$E0
    sta.w COLDATA
    stz.w MDMAEN
    lda.b #$43
    sta.w DMAP0
    lda.b #$0F
    sta.w BBAD0
    ldx.w #$7C51
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    lda.w map_flags
    and.b #$08
    lsr a
    lsr a
    lsr a
    ora.b #$FE
    sta.w HDMAEN
    jsr.w FieldScrollUpdate
    jsr.w FieldColourFadeFrame
    jsr.w FieldMosaicFlash
    jsr.w FieldShapeShowCopy
    jsr.w FieldLightWindows
    jsr.w FieldReadPads
    jsl MenuDoorPlayTime
    inc.b field_frame_count_2
    inc.b field_frame_count
    inc.b vblank_seen
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rti

; @routine C0:0262 FieldTimerInterrupt
; WHAT IT DOES: The field's screen timer interrupt, below the picture: sends the
; map's moving tiles, which would not fit into the vertical blank.
; HOW: The timer strikes at line 215. It turns itself and the line by line transfers off
; for the rest of the frame, then does one of two halves of the work, by whether the frame
; is an odd one. An interrupt that is not the timer's does nothing.
; WAITS: no.
; Entry: nothing; the timer starts it, through the jump at $1504. Exit: nothing.
    %at($C00262, $C00262)
FieldTimerInterrupt:
    php
    rep #$30
    pha
    phx
    phy
    phb
    phd
    rep #$10
    sep #$20
    ldx.w #$0000
    phx
    pld
    tdc
    pha
    plb
    lda.w TIMEUP
    bpl .L2
    lda.b #$81
    sta.w NMITIMEN
    stz.w HDMAEN
    lda.b field_frame_count
    lsr a
    bcs .L1
    jsr.w MapTileAnimationSend
    bra .L2
.L1:
    jsr.w MapLayer3AnimationSend
.L2:
    rep #$30
    pld
    plb
    ply
    plx
    pla
    plp
    rti

; @routine C0:0397 FieldRunWorldMap
; WHAT IT DOES: Leaves the field for the world map, and picks up the field's place again when the
; world map ends.
; HOW: If no event is running, forgets the event that was to go on after the world. Puts the
; field's memory aside, notes the object that leads the party with its picture and colours,
; and calls the world map program. Then takes everything back, and splits the word the
; world map left at $1F64 into the map's number (nine bits), the way to face (bits 12 and 13)
; and the wish to show the map's name (bit 11). The world map may also have left an event
; to run at $11FD; without one the event script is told to rest.
; WAITS: as the world map does.
; Entry: nothing. Exit: the bank of the event to run, or 0x80 when there is none.
    %at($C00397, $C00397)
FieldRunWorldMap:
    stz.w menu_answer
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$8F
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    ldx.b event_pointer
    bne .L1
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L1
    stz.w map_change_event
    stz.w map_change_event+1
    stz.w map_change_event+2
.L1:
    jsr.w FieldSaveDirectPage
    jsr.w ObjectSaveCharacterFlags
    jsr.w ObjectSavePalettes
    jsr.w ObjectSavePlaces
    ldx.w leader_object
    stx.w saved_leader_object
    ldy.w leader_object
    lda.w object_picture_set,y
    sta.w world_leader_pictures
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    lda.w saved_palettes,y
    lsr a
    sta.w world_leader_colors
    pha
    phx
    phy
    phd
    phb
    php
    jsl WorldDoorRun
    plp
    plb
    pld
    ply
    plx
    pla
    sei
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$8F
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    xba
    jsr.w FieldSetInterrupts
    jsr.w FieldRestoreDirectPage
    jsr.w ObjectLoadCharacterFlags
    jsr.w ObjectRestoreMaps
    lda.w config_display
    and.b #$07
    sta.w window_design
    rep #$20
    lda.w map_next
    sta.b field_scratch_3
    and.w #$01FF
    sta.w map_next
    lda.w camera_start_x
    sta.w arrival_tile_x
    tdc
    sep #$20
    lda.b field_scratch_3+1
    and.b #$30
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w arrival_facing
    lda.b field_scratch_3+1
    and.b #$08
    sta.w map_name_wanted
    ldx.w map_change_event
    stx.b event_pointer
    lda.w map_change_event+2
    sta.b event_pointer+2
    cmp.b #$CA
    bne .L2
    cpx.w #$0000
    bne .L2
    ldx.b zero_word
    stx.b event_stack_depth
    lda.b #$80
    sta.w map_open_flags
.L2:
    rts

; @routine C0:0564 FieldWaitVblank
; WHAT IT DOES: Waits for the next vertical blank to have been dealt with.
; HOW: Clears the count at $55 and watches it until the interrupt has raised it.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C00564, $C00564)
FieldWaitVblank:
    stz.b vblank_seen
.L1:
    lda.b vblank_seen
    beq .L1
    stz.b vblank_seen
    rts

; @routine C0:056D FieldReadPads
; WHAT IT DOES: Has the buttons read, by the routine in the menu's bank that all parts of the game use.
; HOW: A far call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0056D, $C0056D)
FieldReadPads:
    jsl MenuDoorButtonsRead
    tdc
    rts
