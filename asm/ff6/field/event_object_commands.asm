; Event commands for one object of the map, and the two routines that turn an
; event command's object number into the places of that object and character.
; 
; Objects are 41 byte records from $0867. Numbers 0 to 15 are the characters,
; 16 to 47 the people of the map, 48 the camera, and 49 to 52 stand for whoever
; is in the active party's first to fourth place.

; @routine C0:9C0B EventStartPartyMemberScript
; WHAT IT DOES: Event commands $31 to $34: the action list that follows is for the
; first to fourth member of the active party.
; HOW: Looks the member's object up in $0803, puts its real number in the command byte
; at $EA and goes on as for a numbered object. An empty place, or somebody of another
; party, becomes the unused object 49.
; WAITS: no.
; Entry: the command number. Exit: what the script's next commands leave.
    %at($C09C0B, $C09B40)
EventStartPartyMemberScript:
    sec
    sbc.b #$31
    asl a
    tax
    ldy.w leader_object,x
    cpy.w #$07B0
    beq .L1
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L1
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
    nop
    lda.w RDDIVL
    sta.b event_command
    jmp.w EventGiveObjectScript
.L1:
    lda.b #$31
    sta.b event_command
    ldy.w #$07D9
    jmp.w EventGiveObjectScript

; @routine C0:9C44 EventWaitForObject
; WHAT IT DOES: Event command $35: holds the script until an object has done its action list.
; HOW: Leaves the object's number in $E2 and the flag $80 in $E1; the command loop
; looks at both. A party place is turned into an object number by dividing by 41, with
; no test for an empty one.
; WAITS: no; the script is held, not the program.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C09C44, $C09B79)
EventWaitForObject:
    lda.b event_parameters
    cmp.b #$31
    bcc .L1
    sec
    sbc.b #$31
    asl a
    tay
    ldx.w leader_object,y
    stx.w WRDIVL
    lda.b #$29
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
.L1:
    sta.b event_wait_object
    lda.b #$80
    sta.b event_wait_for
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:9C6F EventObjectSolid
; WHAT IT DOES: Event command $36: takes the flag $10 from an object, which command $78 sets.
; HOW: Clears the bit in the byte that also holds how the object is being moved.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C09C6F, $C09BA4)
EventObjectSolid:
    jsr.w EventObjectOffset
    lda.w object_movement,y
    and.b #$EF
    sta.w object_movement,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:9C7F EventObjectPassThrough
; WHAT IT DOES: Event command $78: gives an object the flag $10, which command $36 takes away.
; HOW: Sets the bit in the byte that also holds how the object is being moved.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C09C7F, $C09BB4)
EventObjectPassThrough:
    jsr.w EventObjectOffset
    lda.w object_movement,y
    ora.b #$10
    sta.w object_movement,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:9C8F EventObjectSetSprite
; WHAT IT DOES: Event command $37: changes the picture set an object is drawn with.
; HOW: Writes the object's record and, for the sixteen characters, the saved record too.
; For an empty party place the object lookup leaves $31 in $EB, and the character
; lookup then reads that as the party's first place, so its saved picture may change.
; WAITS: no.
; Entry: the object and the picture set in the bytes after the command. Exit: what the
; script's next commands leave.
    %at($C09C8F, $C09BC4)
EventObjectSetSprite:
    jsr.w EventObjectOffset
    lda.b event_parameters+1
    sta.w object_picture_set,y
    jsr.w EventCharacterOffset
    cpy.w #$0250
    bcs .L1
    lda.b event_parameters+1
    sta.w character_sprite,y
.L1:
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:9CA9 EventObjectSetPalette
; WHAT IT DOES: Event command $43: changes the palette an object is drawn with.
; HOW: Puts the number in bits 1 to 3 of the sprite attributes of its upper and lower half.
; WAITS: no.
; Entry: the object and the palette in the bytes after the command. Exit: what the script's
; next commands leave.
    %at($C09CA9, $C09BDE)
EventObjectSetPalette:
    jsr.w EventObjectOffset
    lda.b event_parameters+1
    asl a
    sta.b field_scratch_1
    lda.w object_upper_attributes,y
    and.b #$F1
    ora.b field_scratch_1
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$F1
    ora.b field_scratch_1
    sta.w object_lower_attributes,y
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:9CCA EventObjectSetVehicle
; WHAT IT DOES: Event command $44: puts an object on a mount or in a machine, or takes it off.
; HOW: Bits 5 to 7 of $0868 say which; they are replaced by those of the command.
; WAITS: no.
; Entry: the object and the vehicle bits in the bytes after the command. Exit: what the
; script's next commands leave.
    %at($C09CCA, $C09BFF)
EventObjectSetVehicle:
    jsr.w EventObjectOffset
    lda.b event_parameters+1
    and.b #$E0
    sta.b field_scratch_1
    lda.w object_look,y
    and.b #$1F
    ora.b field_scratch_1
    sta.w object_look,y
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:9DAD EventCharacterOffset
; WHAT IT DOES: Finds the saved record of the character an event command names.
; HOW: A party place is turned into a character number through $0803; an empty place or
; somebody of another party gives number 17, past the real records. The number times 37
; is the offset.
; WAITS: no.
; Entry: the number in $EB. Exit: the offset from $1600.
    %at($C09DAD, $C09CE2)
EventCharacterOffset:
    lda.b event_parameters
    cmp.b #$31
    bcc .L2
    sec
    sbc.b #$31
    asl a
    tax
    ldy.w leader_object,x
    cpy.w #$07B0
    beq .L1
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L1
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
    lda.w RDDIVL
    bra .L2
.L1:
    lda.b #$11
.L2:
    sta.w WRMPYA
    lda.b #$25
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldy.w RDMPYL
    rts

; @routine C0:9DF0 EventObjectOffset
; WHAT IT DOES: Finds the record of the object an event command names.
; HOW: A party place is looked up in $0803 and $EB is rewritten with the real object
; number; an empty place or somebody of another party gives the unused object 49. Any
; other number is multiplied by 41.
; WAITS: no.
; Entry: the number in $EB. Exit: y the offset from $0867; x as it came, or twice the
; party place if there was one.
    %at($C09DF0, $C09D25)
EventObjectOffset:
    lda.b event_parameters
    cmp.b #$31
    bcc .L2
    sec
    sbc.b #$31
    asl a
    tax
    ldy.w leader_object,x
    cpy.w #$07B0
    beq .L1
    lda.w object_flags,y
    and.b #$07
    cmp.w party_number
    bne .L1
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
    nop
    lda.w RDDIVL
    sta.b event_parameters
    rts
.L1:
    ldy.w #$07D9
    lda.b #$31
    sta.b event_parameters
    rts
.L2:
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$29
    sta.w WRMPYB
    nop
    nop
    nop
    ldy.w RDMPYL
    rts

; @routine C0:9E3C EventObjectCreate
; WHAT IT DOES: Event command $3D: brings an object into being on the map.
; HOW: Sets the flag $40 with $80 (shown) cleared, gives it a place in the list of
; objects to draw, and does the same to the saved flags if it is a character. Nothing
; happens if it is there already.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C09E3C, $C09D71)
EventObjectCreate:
    jsr.w EventObjectOffset
    lda.w object_flags,y
    and.b #$40
    bne .L1
    lda.w object_flags,y
    and.b #$3F
    ora.b #$40
    sta.w object_flags,y
    jsr.w ObjectTakeSlot
    lda.b event_parameters
    cmp.b #$10
    bcs .L1
    tay
    lda.w character_flags,y
    ora.b #$40
    sta.w character_flags,y
.L1:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:9E67 EventObjectDelete
; WHAT IT DOES: Event command $3E: takes an object off the map altogether.
; HOW: Clears its flags $40 and $80, takes it out of the list of objects to draw and out
; of the party places, frees the tile it stood on, and clears the saved flags if it is
; a character. Nothing happens if it is not there.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C09E67, $C09D9C)
EventObjectDelete:
    jsr.w EventObjectOffset
    lda.w object_flags,y
    and.b #$40
    beq .L1
    lda.w object_flags,y
    and.b #$3F
    sta.w object_flags,y
    tdc
    sta.w object_movement_kept,y
    jsr.w ObjectGiveUpSlot
    phy
    jsr.w ObjectLeavePartyPlace
    ply
    ldx.w object_tile_x,y
    lda.b #$FF
    sta.l object_on_tile,x
    lda.b event_parameters
    cmp.b #$10
    bcs .L1
    tay
    lda.w character_flags,y
    and.b #$3F
    sta.w character_flags,y
.L1:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A2FA EventObjectShow
; WHAT IT DOES: Event command $41: makes an object that exists visible.
; HOW: Sets the flag $80, puts both halves of the sprite at priority 2, and sets the
; saved flag if it is a character. Nothing happens if it is not there or shown already.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C0A2FA, $C0A22F)
EventObjectShow:
    jsr.w EventObjectOffset
    lda.w object_flags,y
    and.b #$40
    beq .L1
    lda.w object_flags,y
    bmi .L1
    ora.b #$80
    sta.w object_flags,y
    lda.w object_upper_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_upper_attributes,y
    lda.w object_lower_attributes,y
    and.b #$CF
    ora.b #$20
    sta.w object_lower_attributes,y
    lda.b event_parameters
    cmp.b #$10
    bcs .L1
    tay
    lda.w character_flags,y
    ora.b #$80
    sta.w character_flags,y
.L1:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A336 EventObjectHide
; WHAT IT DOES: Event command $42: makes an object invisible.
; HOW: Clears the flag $80, frees the tile it stood on, stops its movement, and clears
; the saved flag if it is a character.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C0A336, $C0A26B)
EventObjectHide:
    jsr.w EventObjectOffset
    lda.w object_flags,y
    and.b #$7F
    sta.w object_flags,y
    tdc
    sta.w object_movement_kept,y
    ldx.w object_tile_x,y
    lda.b #$FF
    sta.l object_on_tile,x
    lda.w object_movement,y
    and.b #$F0
    sta.w object_movement,y
    lda.b event_parameters
    cmp.b #$10
    bcs .L1
    tay
    lda.w character_flags,y
    and.b #$7F
    sta.w character_flags,y
.L1:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A42A EventObjectSetScript
; WHAT IT DOES: Event command $7A: changes the event that runs when the party deals with an object.
; HOW: Stores the three byte offset from CA:0000 in the object's record.
; WAITS: no.
; Entry: the object and the offset in the bytes after the command. Exit: what the script's
; next commands leave.
    %at($C0A42A, $C0A35F)
EventObjectSetScript:
    jsr.w EventObjectOffset
    lda.b event_parameters+1
    sta.w object_event,y
    lda.b event_parameters+2
    sta.w object_event+1,y
    lda.b event_parameters+3
    sta.w object_event+2,y
    lda.b #$05
    jmp.w EventNextCommand

; @routine C0:A455 EventObjectTouchOn
; WHAT IT DOES: Event command $7C: gives an object the flag $40, which the code that starts
; an object's event on contact asks for.
; HOW: Sets the bit in the byte that also holds how the object is being moved.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C0A455, $C0A38A)
EventObjectTouchOn:
    jsr.w EventObjectOffset
    lda.w object_movement,y
    ora.b #$40
    sta.w object_movement,y
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:A465 EventObjectTouchOff
; WHAT IT DOES: Event command $7D: takes away the flag that command $7C sets.
; HOW: Clears bit $40 of the object's movement byte.
; WAITS: no.
; Entry: the object in the byte after the command. Exit: what the script's next commands leave.
    %at($C0A465, $C0A39A)
EventObjectTouchOff:
    jsr.w EventObjectOffset
    lda.w object_movement,y
    and.b #$BF
    sta.w object_movement,y
    lda.b #$02
    jmp.w EventNextCommand
