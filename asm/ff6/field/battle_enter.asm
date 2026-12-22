; From the field into a battle and back.

; @routine C0:C0EF FieldBattleMosaic
; WHAT IT DOES: The sound and the picture breaking up into blocks before a battle.
; HOW: Bit 6 of $078A leaves the sound out, bit 7 the blocks. For 32 frames the mosaic values
; of the eight table entries at $7E:8233, four bytes apart, are set from the frame
; counter: the block size climbs 0 to 7 twice, then 0 to 15 once, on all four backgrounds.
; WAITS: for each frame, until the counter at $46 is 32.
; Entry: nothing. Exit: nothing.
    %at($C0C0EF, $C0C021)
FieldBattleMosaic:
    lda.w battle_enter_flags
    and.b #$40
    bne .L1
    lda.b #$C1
    jsr.w FieldPlayEffect
.L1:
    lda.w battle_enter_flags
    bmi .L5
    stz.b field_frame_count_2
.L2:
    jsr.w FieldWaitVblank
    lda.b field_frame_count_2
    cmp.b #$10
    bcs .L3
    and.b #$07
    bra .L4
.L3:
    and.b #$0F
.L4:
    asl a
    asl a
    asl a
    asl a
    ora.b #$0F
    sta.l tilemap_set_map
    sta.l tilemap_set_map+4
    sta.l tilemap_set_map+8
    sta.l tilemap_set_map+12
    sta.l tilemap_set_map+16
    sta.l tilemap_set_map+20
    sta.l tilemap_set_map+24
    sta.l tilemap_set_map+28
    lda.b field_frame_count_2
    cmp.b #$20
    bne .L2
.L5:
    rts

; @routine C0:C13E FieldEnterBattle
; WHAT IT DOES: Goes from the field to the battle that was chosen, and makes the field ready to
; be drawn again after it.
; HOW: Puts aside the direct page, the objects' state, the leader's object, facing
; and level, calls the battle program, and takes them back. $58 tells the map
; opening that the map is the same one. The interrupt hooks in RAM are written again, since the
; battle has its own.
; WAITS: for the frames of the mosaic, and as the battle does.
; Entry: nothing. Exit: the accumulator: the bank of the
; interrupt hooks, $C0, under the high byte of the objects' restore.
    %at($C0C13E, $C0C070)
FieldEnterBattle:
    jsr.w FieldBattleMosaic
    jsr.w FieldScreenOff
    jsr.w FieldSaveDirectPage
    jsr.w ObjectSaveCharacterFlags
    ldx.w leader_object
    stx.w saved_leader_object
    lda.w object_facing,x
    sta.w return_facing
    lda.b party_level
    sta.w arrival_level
    php
    phb
    phd
    jsl BattleDoorFight
    pld
    plb
    plp
    jsr.w FieldScreenOff
    jsr.w FieldRestoreDirectPage
    jsr.w ObjectLoadCharacterFlags
    lda.b #$01
    sta.b field_same_map
    jsr.w FieldSetInterrupts
    rts
