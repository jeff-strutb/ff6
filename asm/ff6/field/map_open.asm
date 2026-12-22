; Opening a map: everything that is loaded, drawn and placed before it fades in.

; @routine C0:BEBC FieldOpenMap
; WHAT IT DOES: Opens the map whose number is at $1F64: loads its header, tiles, tile
; properties, palettes and sprites, places the party and the map's objects, draws the screen,
; runs the map's entrance script and starts the music and the fade in.
; HOW: With $58 set the map is the one that was open before (after a battle or the menu),
; so its header, step count, positions and objects are kept. Bits of $11FA: $80 runs the
; entrance script, $40 leaves the fade in to somebody else, $20 leaves the scroll places
; alone. The three background maps are at VRAM $4800, $5000 and $5800. Bit 6 of $1EB6 is
; set while the objects are made and cleared again for a new map. At the end every shown object
; takes its standing pose, and the four quarters of the objects' graphics are copied.
; The US version also makes a shaded copy of the small font first.
; WAITS: no, except as the routines it calls do.
; Entry: the accumulator, of which only the high byte (0 in the game) is ever read. Exit: the
; accumulator from the last copy.
    %at($C0BEBC, $C0BDF1)
FieldOpenMap:
    jsr.w FieldScreenOff
if !JP == 0
    jsr.w FieldDialogBuildWidths
endif
    lda.b field_same_map
    bne .L1
    rep #$20
    lda.w map_next
    and.w #$01FF
    sta.w map_next
    sta.b map_number
    tdc
    sep #$20
    jsr.w MapLoadProperties
    stz.b object_frame_count
    stz.w lamp_order
    lda.b #$01
    sta.b arrival_step_pending
    ldx.b zero_word
    stx.w open_doors_length
    jsr.w ObjectBuildOffsetTable
    jsr.w MapPlaceCamera
    ldx.b zero_word
    stx.w map_step_count
    stz.w map_battle_count
    jsr.w ObjectRestorePlaces
.L1:
    jsr.w ObjectBuildOrder
    jsr.w FieldPartyPlaceOnMap
    lda.w map_open_flags
    and.b #$20
    bne .L2
    jsr.w MapResetScroll
.L2:
    lda.w camera_start_x
    sta.w camera_tile_x
    lda.w camera_start_y
    sta.w camera_tile_y
    jsr.w MapLoadLayerSpeeds
    ldx.w #$4800
    stx.w layer_tilemap_vram
    ldx.w #$5000
    stx.w layer_tilemap_vram+2
    ldx.w #$5800
    stx.w layer_tilemap_vram+4
    ldx.b event_pointer
    bne .L3
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L3
    jsr.w FieldGatherParty
.L3:
    stz.b map_wanted
    stz.b field_step_taken
    stz.b battle_wanted
    stz.b fade_brightness
    stz.w touch_state
    stz.w map_name_clock
    stz.b redrawn_layers
    stz.w layer1_redraw_stage
    stz.w layer2_redraw_stage
    stz.w layer3_redraw_stage
    stz.b dialog_window_step
    stz.b dialog_window_state
    lda.b #$01
    sta.w object_list_stale
    jsr.w FieldTintLoadMapSetting
    jsr.w FieldSetScreen
    jsr.w MapLoadGraphics
    jsr.w MapLoadLayer3Graphics
    jsr.w MapLoadPalette
    jsr.w MapLoadLayouts
    jsr.w MapOpenEmptiedChests
    jsr.w FieldRedrawOpenDoors
    jsr.w MapLoadTileSets
    jsr.w MapUnpackTileProperties
    jsr.w MapPlaceLayers
    jsr.w MapDrawAllLayers
    jsr.w DialogReset
    jsr.w ObjectResetForMap
    jsr.w MapLoadOverlay
    jsr.w FieldWindowLoad
    jsr.w FieldScreenTablesInit
    jsr.w FieldScreenSplitForText
    jsr.w FieldHideSprites
    jsr.w FieldLoadObjectPalettes
    jsr.w SpriteMakeHighBitTables
    jsr.w MapAnimationLoad
    jsr.w MapPaletteCycleLoad
    jsr.w FieldGatherWornEffects
    jsr.w FieldScrollUpdate
    jsr.w FieldTimerLoadDigits
    lda.w event_leader_flags
    ora.b #$40
    sta.w event_leader_flags
    lda.b field_same_map
    bne .L4
    stz.w event_flags+62
    stz.w event_flags+63
    jsr.w ObjectLoadMapObjects
    jsr.w FieldPartyStandStill
    lda.w event_leader_flags
    and.b #$BF
    sta.w event_leader_flags
.L4:
    jsr.w ObjectGiveSlotsAll
    jsr.w ObjectLoadSpecialGraphicsAll
    jsr.w FieldLoadPortrait
    jsr.w ObjectMarkPlacesAll
    lda.w map_open_flags
    bmi .L5
    jmp.w .L9
.L5:
    rep #$20
    lda.w map_next
    and.w #$01FF
    sta.b field_scratch_3
    asl a
    clc
    adc.b field_scratch_3
    tax
    tdc
    sep #$20
    lda.b #$B2
    sta.w event_entrance_caller
    lda.l map_entrance_scripts,x
    sta.w event_entrance_caller+1
    sta.b field_scratch_pointer
    lda.l map_entrance_scripts+1,x
    sta.w event_entrance_caller+2
    sta.b field_scratch_pointer+1
    lda.l map_entrance_scripts+2,x
    sta.w event_entrance_caller+3
    clc
    adc.b #$CA
    sta.b field_scratch_pointer+2
    lda.b [field_scratch_pointer]
    cmp.b #$FE
    bne .L6
    jmp.w .L9
.L6:
    lda.b #$D3
    sta.w event_entrance_caller+4
    lda.b #$CF
    sta.w event_entrance_caller+5
    lda.b #$FD
    sta.w event_entrance_caller+6
    lda.b #$FE
    sta.w event_entrance_caller+7
    lda.w event_flags+57
    ora.b #$80
    sta.w event_flags+57
    ldx.b event_stack_depth
    lda.b event_pointer
    sta.w event_stack_return,x
    lda.b event_pointer+1
    sta.w event_stack_return+1,x
    lda.b event_pointer+2
    sta.w event_stack_return+2,x
    lda.b #$24
    sta.b event_pointer
    sta.w event_stack_begin,x
    lda.b #$06
    sta.b event_pointer+1
    sta.w event_stack_begin+1,x
    lda.b #$00
    sta.b event_pointer+2
    sta.l bank0(event_stack_begin)+2,x
    inx
    inx
    inx
    stx.b event_stack_depth
    lda.b #$01
    sta.w event_stack_repeats,x
    ldy.w leader_object
    lda.w object_movement,y
    sta.w object_movement_kept,y
.L7:
    jsr.w EventFrame
    lda.w event_flags+57
    bpl .L8
    jsr.w ObjectMoveSome
    jsr.w ObjectMoveAll
    jsr.w MapBuildLayer1Half
    jsr.w MapBuildLayer2Half
    jsr.w MapLayer3BuildHalfScreen
    jsr.w MapSendRedrawnLayers
    bra .L7
.L8:
    lda.b [event_pointer]
    cmp.b #$FE
    bne .L9
    ldx.b event_stack_depth
    dex
    dex
    dex
    ldy.w event_stack_return,x
    bne .L9
    lda.w event_stack_return+2,x
    cmp.b #$CA
    bne .L9
    jsr.w EventFrame
.L9:
    lda.w map_open_flags
    and.b #$40
    bne .L10
    jsr.w FieldFadeIn
.L10:
    jsr.w FieldPartySetLevel
    jsr.w MapPlaceOverlaySprites
    jsr.w FieldPlayMapSong
    stz.w map_open_flags
    stz.b field_same_map
    jsr.w MapShowTitle
    stz.b object_list_place
.L11:
    lda.b object_list_place
    cmp.b object_list_length
    beq .L12
    tax
    ldy.w leader_object,x
    jsr.w ObjectChoosePicture
    lda.w object_pose,y
    sta.w object_pose_drawn,y
    inc.b object_list_place
    inc.b object_list_place
    bra .L11
.L12:
    stz.b object_frame_count
    jsr.w ObjectSendPictures
    inc.b object_frame_count
    jsr.w ObjectSendPictures
    inc.b object_frame_count
    jsr.w ObjectSendPictures
    inc.b object_frame_count
    jsr.w ObjectSendPictures
    rts
