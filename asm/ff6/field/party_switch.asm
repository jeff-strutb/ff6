; The party on the map: what it wears, who leads it, and changing to another.

; @routine C0:6CF3 FieldGatherWornEffects
; WHAT IT DOES: Works out what the present party's equipment does on the map.
; HOW: Clears the byte of effects at $11DF, then calls the equipment routine of the
; battle bank for each character who is in use and in the present party.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C06CF3, $C06CF3)
FieldGatherWornEffects:
    stz.w party_worn_effects
    ldy.b zero_word
    stz.b field_scratch_1+1
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L2
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L2
    phy
    lda.b field_scratch_1+1
    jsl BattleDoorEquipmentStats
    tdc
    ply
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inc.b field_scratch_1+1
    cpy.w #$0290
    bne .L1
    rts

; @routine C0:6D26 FieldCheckPartySwitch
; WHAT IT DOES: Changes to the next party when the player presses Y, in the places
; where there is more than one party.
; HOW: Goes on only if the event flag that allows it is set, no map is being
; loaded, no object has been run into, no event is running (its pointer rests at
; CA:0000) and the leader stands exactly on a square. $0762 remembers that the
; button was seen up, so holding it changes the party once.
; WAITS: no.
; Entry: a, only its high byte counts. Exit: the high byte as given with the last
; byte looked at, or what the change of party hands back.
    %at($C06D26, $C06D26)
FieldCheckPartySwitch:
    lda.w event_flags+57
    and.b #$40
    beq .L2
    lda.w map_wanted
    bne .L2
    lda.w touch_state
    bne .L2
    ldx.b event_pointer
    cpx.w #$0000
    bne .L2
    lda.b event_pointer+2
    cmp.b #$CA
    bne .L2
    ldy.w leader_object
    lda.w object_x_part,y
    bne .L2
    lda.w object_x,y
    and.b #$0F
    bne .L2
    lda.w object_y_part,y
    bne .L2
    lda.w object_y,y
    and.b #$0F
    bne .L2
    lda.b pad_high
    and.b #$40
    bne .L1
    lda.b #$01
    sta.w party_switch_ready
    bra .L2
.L1:
    lda.w party_switch_ready
    beq .L2
    stz.w party_switch_ready
    bra FieldSwitchParty
.L2:
    rts

; @routine C0:6D77 FieldSwitchParty
; WHAT IT DOES: Hands control to the next of the three parties that has anybody in
; it, and has the map loaded again around its leader.
; HOW: Notes the level the present party stands on, steps the party number round
; 1, 2, 3, and looks among the 16 characters for the new party's member with the
; lowest place; with none it steps on again. If that is the leader already nothing
; more is done. Otherwise the new leader takes over the old one's way of being
; moved, and the old one's drawn facing is made the one it stands in. If the new
; leader is on this map, the map's scrolling starts from its square; if not, its own
; map and square are the ones to load. The screen starts to fade out, and $84
; asks for the load.
; With all three parties empty the original goes round for ever.
; WAITS: no.
; Entry: a, only its high byte counts (high byte of the first index by party).
; Exit: 0, or the new party's level if the leader changed.
    %at($C06D77, $C06D77)
FieldSwitchParty:
    lda.w party_number
    tay
    lda.b party_level
    sta.w saved_party_levels,y
    lda.w party_number
    inc a
    cmp.b #$04
    bne .L1
    lda.b #$01
.L1:
    sta.w party_number
    lda.b #$20
    sta.b field_scratch_1
    ldy.w #$07D9
    sty.w party_objects
    ldy.b zero_word
.L2:
    lda.w object_flags,y
    and.b #$40
    cmp.b #$40
    bne .L3
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L3
    lda.w object_flags,y
    and.b #$18
    cmp.b field_scratch_1
    bcs .L3
    sta.b field_scratch_1
    sty.w party_objects
.L3:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L2
    ldy.w party_objects
    cpy.w #$07D9
    beq FieldSwitchParty
    ldy.w party_objects
    cpy.w leader_object
    beq .L4
    ldx.w #$07D9
    stx.w party_objects+2
    stx.w party_objects+4
    stx.w party_objects+6
    ldx.w leader_object
    lda.w object_movement,x
    sta.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$00
    sta.w object_movement,x
    sta.w object_movement_kept,x
    lda.w object_facing,x
    asl a
    asl a
    asl a
    sta.b field_scratch_1
    lda.w object_look,x
    and.b #$E7
    ora.b field_scratch_1
    sta.w object_look,x
    ldx.w object_map,y
    cpx.b map_number
    bne .L5
    lda.b #$01
    sta.b field_same_map
    lda.b #$80
    sta.w map_open_flags
    lda.w object_tile_x,y
    sta.w arrival_tile_x
    sta.w camera_start_x
    lda.w object_tile_y,y
    sta.w arrival_tile_y
    sta.w camera_start_y
    jsr.w FieldFadeOut
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    lda.w party_number
    tay
    lda.w saved_party_levels,y
    and.b #$03
    sta.w arrival_level
.L4:
    rts
.L5:
    lda.b #$80
    sta.w map_open_flags
    rep #$20
    lda.w object_map,y
    sta.w map_next
    lda.w object_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w arrival_tile_x
    rep #$20
    lda.w object_y,y
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w arrival_tile_y
    tdc
    jsr.w FieldFadeOut
    lda.b #$80
    sta.w arrival_facing
    lda.b #$01
    sta.b map_wanted
    jsr.w ObjectSavePlaces
    lda.w party_number
    tay
    lda.w saved_party_levels,y
    and.b #$03
    sta.w arrival_level
    rts

; @routine C0:6F67 FieldGatherParty
; WHAT IT DOES: Puts every member of the present party on the leader's square and
; makes the member with the lowest place the one who is seen and moved.
; HOW: Goes through the characters' flags at $1850. Each member gets the old
; leader's place in pixels, and is taken out of the map of who stands where at the
; square it had. If the new leader is not the old one, it takes over the old one's
; square, priority, facing, pose and way of being moved; the old one is hidden. Both
; flag bytes are also copied back to $1850, with the character number got by
; dividing the object's offset. The other three places of the party are emptied,
; and $0798 asks for the list of drawn objects to be made again.
; If the party has nobody, whoever was found last time ($07FB) is used.
; WAITS: no.
; Entry: nothing. Exit: 1.
    %at($C06F67, $C06F67)
FieldGatherParty:
    ldy.w leader_object
    sty.b field_scratch_3
    ldx.w object_x,y
    stx.b field_scratch_7
    ldx.w object_y,y
    stx.b field_scratch_8
    lda.b #$20
    sta.b field_scratch_1
    ldx.b zero_word
    txy
.L1:
    lda.w character_flags,y
    and.b #$07
    cmp.w party_number
    bne .L2
    rep #$20
    lda.b field_scratch_7
    sta.w object_x,x
    lda.b field_scratch_8
    sta.w object_y,x
    lda.w object_tile_x,x
    sta.b field_scratch_4
    tdc
    sep #$20
    sta.w object_x_part,x
    sta.w object_y_part,x
    phx
    ldx.b field_scratch_4
    lda.b #$FF
    sta.l object_on_tile,x
    plx
    lda.w character_flags,y
    and.b #$18
    cmp.b field_scratch_1
    bcs .L2
    sta.b field_scratch_1
    stx.w party_objects
.L2:
    rep #$21
    txa
    adc.w #$0029
    tax
    tdc
    sep #$20
    iny
    cpy.w #$0010
    bne .L1
    ldx.w party_objects
    lda.w object_flags,x
    ora.b #$80
    sta.w object_flags,x
    cpx.b field_scratch_3
    bne .L3
    jmp.w .L4
.L3:
    ldy.b field_scratch_3
    rep #$20
    lda.w object_tile_x,y
    sta.w object_tile_x,x
    tdc
    sep #$20
    lda.w object_upper_attributes,y
    and.b #$30
    sta.b field_scratch_1
    lda.w object_upper_attributes,x
    and.b #$CF
    ora.b field_scratch_1
    sta.w object_upper_attributes,x
    lda.w object_lower_attributes,y
    and.b #$30
    sta.b field_scratch_1
    lda.w object_lower_attributes,x
    and.b #$CF
    ora.b field_scratch_1
    sta.w object_lower_attributes,x
    lda.w object_look,y
    sta.w object_look,x
    lda.w object_direction,y
    sta.w object_direction,x
    lda.w object_facing,y
    sta.w object_facing,x
    lda.w object_pose,y
    sta.w object_pose,x
    lda.w object_movement,y
    sta.w object_movement,x
    sta.w object_movement_kept,x
    lda.b #$00
    sta.w object_movement,y
    sta.w object_movement_kept,y
    sty.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    lda.w object_flags,y
    and.b #$7F
    sta.w object_flags,y
    nop
    nop
    nop
    ldy.w RDDIVL
    sta.w character_flags,y
    stx.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    lda.w object_flags,x
    ora.b #$80
    sta.w object_flags,x
    nop
    nop
    nop
    ldy.w RDDIVL
    sta.w character_flags,y
.L4:
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    lda.b #$01
    sta.w object_list_stale
    rts
