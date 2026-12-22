; Event commands that make up, swap and place the parties.

; @routine C0:9CE2 EventRefreshPartyObjects
; WHAT IT DOES: Event command $45: asks for the party's objects to be put in order again.
; HOW: Sets the request flag $0798; the script goes on once it has been dealt with.
; WAITS: no; the script is held, not the program.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C09CE2, $C09C17)
EventRefreshPartyObjects:
    lda.b #$01
    sta.w object_list_stale
    jmp.w EventNextCommand

; @routine C0:9CEA EventSetActiveParty
; WHAT IT DOES: Event command $46: chooses which party the player leads.
; HOW: Stores the number and empties the four asked-for party places at $07FB.
; WAITS: no.
; Entry: the party in the byte after the command. Exit: what the script's next commands leave.
    %at($C09CEA, $C09C1F)
EventSetActiveParty:
    lda.b event_parameters
    sta.w party_number
    ldy.w #$07D9
    sty.w party_objects
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:9D03 EventPartyFrontMemberLeads
; WHAT IT DOES: Event command $47: the active party's front member becomes the one seen on the map.
; HOW: One call finds the front member and moves the party onto the old leader's tile;
; the other copies the sixteen characters' flags back to the saved ones.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C09D03, $C09C38)
EventPartyFrontMemberLeads:
    jsr.w FieldGatherParty
    jsr.w ObjectSaveCharacterFlags
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:9D1E EventGivePlayerControl
; WHAT IT DOES: Event command $3A: the leader is moved by the player.
; HOW: Movement kind 2, both now and for when the present script is over.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C09D1E, $C09C53)
EventGivePlayerControl:
    ldy.w leader_object
    lda.b #$02
    sta.w object_movement,y
    sta.w object_movement_kept,y
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:9D2E EventTakePlayerControl
; WHAT IT DOES: Event command $3B: the leader is moved by the script.
; HOW: Movement kind 1; the kind kept for afterwards is left alone.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C09D2E, $C09C63)
EventTakePlayerControl:
    ldy.w leader_object
    lda.b #$01
    sta.w object_movement,y
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:9D3B EventAssignToParty
; WHAT IT DOES: Event command $3F: puts a character in a party, or in none (party 0).
; HOW: Takes the saved flags as they are, finds the first free place of that party,
; writes party and place into the character's flags, stops the object and takes it out
; of the shown party places, saves the flags and works the party's equipment out again.
; WAITS: no.
; Entry: the character and the party in the bytes after the command. Exit: what the
; script's next commands leave.
    %at($C09D3B, $C09C70)
EventAssignToParty:
    jsr.w ObjectLoadCharacterFlags
    lda.b event_parameters+1
    jsr.w EventFindFreePartyPlace
    ora.b event_parameters+1
    sta.b field_scratch_1
    jsr.w EventObjectOffset
    lda.w object_flags,y
    and.b #$E0
    ora.b field_scratch_1
    sta.w object_flags,y
    sta.b field_scratch_1
    tdc
    sta.w object_movement_kept,y
    jsr.w ObjectLeavePartyPlace
    lda.b event_parameters
    tay
    lda.b field_scratch_1
    sta.w character_flags,y
    jsr.w FieldGatherWornEffects
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:9D6D EventSetPartyPlaces
; WHAT IT DOES: Event command $3C: names the up to four members to be shown for the party.
; HOW: Empties the places at $07FB, then looks each member up until one has its top bit
; set, and asks for the objects to be put in order. The first is always taken. Each
; number is put in $EB for the lookup.
; WAITS: no; the script is held until the request is dealt with, not the program.
; Entry: four members in the bytes after the command, $FF for none. Exit: what the script's
; next commands leave.
    %at($C09D6D, $C09CA2)
EventSetPartyPlaces:
    ldy.w #$07D9
    sty.w party_objects+2
    sty.w party_objects+4
    sty.w party_objects+6
    jsr.w EventObjectOffset
    sty.w party_objects
    lda.b event_parameters+1
    bmi .L1
    sta.b event_parameters
    jsr.w EventObjectOffset
    sty.w party_objects+2
    lda.b event_parameters+2
    bmi .L1
    sta.b event_parameters
    jsr.w EventObjectOffset
    sty.w party_objects+4
    lda.b event_parameters+3
    bmi .L1
    sta.b event_parameters
    jsr.w EventObjectOffset
    sty.w party_objects+6
.L1:
    lda.b #$01
    sta.w object_list_stale
    lda.b #$05
    jmp.w EventNextCommand

; @routine C0:9EA2 EventFindFreePartyPlace
; WHAT IT DOES: Finds the first place of a party that nobody has.
; HOW: Goes through the sixteen characters once for each of the first three places;
; if all are taken it is the fourth, looked at or not. Party 0 has no places.
; WAITS: no.
; Entry: the party's number. Exit: the place, 0 to 3, in bits 3 and 4.
    %at($C09EA2, $C09DD7)
EventFindFreePartyPlace:
    sta.b field_scratch_1
    cmp.b #$00
    beq .L3
    ldy.b zero_word
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L2
    lda.w object_flags,y
    and.b #$07
    cmp.b field_scratch_1
    bne .L2
    lda.w object_flags,y
    and.b #$18
    cmp.b #$00
    beq .L4
.L2:
    rep #$20
    tya
    clc
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L1
    tdc
.L3:
    rts
.L4:
    ldy.b zero_word
.L5:
    lda.w object_flags,y
    and.b #$40
    beq .L6
    lda.w object_flags,y
    and.b #$07
    cmp.b field_scratch_1
    bne .L6
    lda.w object_flags,y
    and.b #$18
    cmp.b #$08
    beq .L7
.L6:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L5
    lda.b #$08
    rts
.L7:
    ldy.b zero_word
.L8:
    lda.w object_flags,y
    and.b #$40
    beq .L9
    lda.w object_flags,y
    and.b #$07
    cmp.b field_scratch_1
    bne .L9
    lda.w object_flags,y
    and.b #$18
    cmp.b #$10
    beq .L10
.L9:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L8
    lda.b #$10
    rts
.L10:
    lda.b #$18
    rts

; @routine C0:A36A EventSetPartyMap
; WHAT IT DOES: Event command $79: says which map a party is on.
; HOW: Writes the map number into the record of each of the party's characters.
; WAITS: no.
; Entry: the party, then the map in two bytes. Exit: what the script's next commands leave.
    %at($C0A36A, $C0A29F)
EventSetPartyMap:
    ldy.b zero_word
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L2
    lda.w object_flags,y
    and.b #$07
    cmp.b event_parameters
    bne .L2
    rep #$20
    lda.b event_parameters+1
    sta.w object_map,y
    tdc
    sep #$20
.L2:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    cpy.w #$0290
    bne .L1
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:A39A EventPlaceParty
; WHAT IT DOES: Event command $7E: puts the active party on another tile of the same map.
; HOW: Each member's old tile is freed if it was marked with that member, then the new
; tile goes into the record as a tile and as a position in sixteenths of a tile. The
; place is saved and a reload of the map is asked for ($58 and $84).
; WAITS: no.
; Entry: across and down in the bytes after the command. Exit: the script is left until the
; next pass.
    %at($C0A39A, $C0A2CF)
EventPlaceParty:
    rep #$20
    lda.b event_parameters
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_7
    lda.b event_parameters+1
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_8
    tdc
    sep #$20
    ldy.b zero_word
    stz.b field_scratch_1+1
.L1:
    lda.w object_flags,y
    and.b #$40
    beq .L3
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L3
    ldx.w object_tile_x,y
    lda.l object_on_tile,x
    cmp.b field_scratch_1+1
    bne .L2
    lda.b #$FF
    sta.l object_on_tile,x
.L2:
    rep #$20
    lda.b field_scratch_7
    sta.w object_x,y
    lda.b field_scratch_8
    sta.w object_y,y
    tdc
    sep #$20
    sta.w object_x_part,y
    sta.w object_y_part,y
    lda.b event_parameters
    sta.w object_tile_x,y
    lda.b event_parameters+1
    sta.w object_tile_y,y
.L3:
    rep #$21
    tya
    adc.w #$0029
    tay
    tdc
    sep #$20
    inc.b field_scratch_1+1
    inc.b field_scratch_1+1
    cpy.w #$0290
    bne .L1
    lda.b #$01
    sta.b field_same_map
    lda.b event_parameters
    sta.w arrival_tile_x
    sta.w camera_start_x
    lda.b event_parameters+1
    sta.w arrival_tile_y
    sta.w camera_start_y
    lda.b #$01
    sta.b map_wanted
    lda.b #$03
    jmp.w EventPassCommand

; @routine C0:A441 EventRestoreParty
; WHAT IT DOES: Event command $7B: makes the party in $055D the active one again.
; HOW: The routine that swaps parties goes on to the next number, so the active party is
; first set to one less. Nothing happens if it is the active one already.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A441, $C0A376)
EventRestoreParty:
    lda.w party_to_restore
    cmp.w party_number
    beq .L1
    dec a
    sta.w party_number
    jsr.w FieldSwitchParty
.L1:
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:A570 EventRestorePartyOne
; WHAT IT DOES: Event command $82: makes party 1 the one command $7B goes back to.
; HOW: Writes 1 to $055D.
; WAITS: no.
; Entry: nothing of its own. Exit: what the script's next commands leave.
    %at($C0A570, $C0A4A5)
EventRestorePartyOne:
    lda.b #$01
    sta.w party_to_restore
    jmp.w EventNextCommand
