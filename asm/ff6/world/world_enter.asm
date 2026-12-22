; The way into the world map: which map it is and what the party travels with.

; @routine EE:8399 WorldEnter
; WHAT IT DOES: Starts the world map when the field program hands over to it.
; HOW: Forgets the buttons and that a kept state is to be taken up. Map 2, the third world
; map, has a program of its own. For the others the facing is put in order: $1F68 holds
; it if its top bit is set, otherwise it comes from bits 12 and 13 of the map's word. Then
; the airship if a flight's heading is waiting in $11F2 (top bit set), or what $11FA
; says: 0 on foot, 2 on a chocobo, 1 and 3 the airship.
; WAITS: as the world map does; it returns when the party leaves it.
; Entry: nothing. Exit: nothing.
    %at($EE8399, $EE8393)
WorldEnter:
    sep #$20
    lda.b #$00
    pha
    plb
    lda.w world_flags
    and.b #$FD
    sta.w world_flags
    rep #$20
    stz.b world_pad_held
    stz.b world_buttons_held
    stz.b world_buttons_new
    stz.b world_buttons_repeating
    stz.b world_buttons_before
    stz.b menu_sprite_place
    lda.w map_number_with_flags
    and.w #$01FF
    cmp.w #$0002
    bne .L1
    jmp.w WorldSeaFloorSetUp
.L1:
    sep #$20
    lda.w return_facing
    bpl .L2
    and.b #$7F
    bra .L3
.L2:
    lda.w map_number_with_flags+1
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$03
.L3:
    sta.w return_facing
    lda.w world_start_heading+1
    bpl .L4
    jmp.w WorldLoadAirship
.L4:
    lda.w world_transport
    and.b #$03
    beq .L5
    cmp.b #$02
    beq .L6
    jmp.w WorldLoadAirship
.L5:
    jmp.w WorldLoadWalking
.L6:
    jmp.w WorldLoadChocobo

; @routine EE:83F6 WorldEnterAgain
; WHAT IT DOES: Starts the world map anew from within, when its own program wants everything
; loaded again.
; HOW: The choice of WorldEnter alone: map 2 has its own program, otherwise $11FA says how
; the party travels.
; WAITS: as the world map does; it returns when the party leaves it.
; Entry: nothing. Exit: nothing.
    %at($EE83F6, $EE83F0)
WorldEnterAgain:
    sep #$20
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w map_number_with_flags
    and.w #$01FF
    cmp.w #$0002
    bne .L1
    jmp.w WorldSeaFloorSetUp
.L1:
    sep #$20
    lda.w world_transport
    and.b #$03
    beq .L2
    cmp.b #$02
    beq .L3
    jmp.w WorldLoadAirship
.L2:
    jmp.w WorldLoadWalking
.L3:
    jmp.w WorldLoadChocobo
