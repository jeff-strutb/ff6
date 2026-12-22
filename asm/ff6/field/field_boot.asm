; The head of the program: the doors other banks use, power on, and the clearing and
; saving of the memory everything else stands on.

; @routine C0:0000 FieldDoorLeaderPicture
; WHAT IT DOES: Door for the world map to the routine that sends one pose of the party
; leader's picture to video RAM.
; HOW: A far entry that makes the near call.
; WAITS: no.
; Entry: the number of the pose, and where in video RAM it goes. Exit: nothing.
    %at($C00000, $C00000)
FieldDoorLeaderPicture:
    jsr.w ObjectSendOnePose
    rtl

; @routine C0:0008 FieldDoorWorldEncounter
; WHAT IT DOES: Door for the world map to the field's check for a random battle there.
; HOW: A jump.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: what that routine answers.
    %at($C00008, $C00008)
FieldDoorWorldEncounter:
    jmp.w FieldWorldEncounter

; @routine C0:000B FieldDoorStepEffects
; WHAT IT DOES: Door for the world map to what a step does to the party: poison takes hit points,
; a healing relic gives some.
; HOW: A jump; what the routine leaves in the accumulator is not used.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0000B, $C0000B)
FieldDoorStepEffects:
    jmp.w FieldStepPoisonAndHeal

; @routine C0:000E FieldDoorUnused
; WHAT IT DOES: Room for two more doors, never used.
; HOW: Seven empty instructions, which run on into the door behind them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0000E, $C0000E)
FieldDoorUnused:
    nop
    nop
    nop
    nop
    nop
    nop
    nop

; @routine C0:0015 FieldDoorTimers
; WHAT IT DOES: Door for battle and menu to the countdown of the four event timers, which run on there.
; HOW: A far entry that makes the near call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00015, $C00015)
FieldDoorTimers:
    jsr.w FieldTimersElsewhere
    rtl

; @routine C0:0019 FieldPowerOn
; WHAT IT DOES: Starts the game: the processor, memory, the sound program, the title screen and
; save menu, then a new game's first values, and goes into the field's main loop.
; HOW: Turns interrupts, transfers and the screen off, clears the lower work RAM, and sets the
; two words the field code uses as constants ($0000 zero, $0002 all ones). The first map
; and the party's place on it are the four bytes at C0:0004.
; WAITS: as the title and save menu do.
; Entry: nothing; this is the reset. Exit: none, it goes into the main loop.
    %at($C00019, $C00019)
FieldPowerOn:
    sei
    clc
    xce
    sep #$20
    rep #$10
    ldx.w #$15FF
    txs
    ldx.w #$0000
    phx
    pld
    tdc
    pha
    plb
    lda.b #$01
    sta.w MEMSEL
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    jsr.w FieldClearLowRam
    ldx.w #$0000
    stx.b zero_word
    ldx.w #$FFFF
    stx.b all_ones_word
    jsr.w FieldSetInterrupts
    jsl SoundDoorStart
    jsl MenuDoorButtonsSetup
    lda.l power_on_place
    sta.w arrival_tile_x
    lda.l power_on_place+1
    sta.w arrival_tile_y
    rep #$20
    lda.l power_on_map
    sta.w map_next
    tdc
    sep #$20
    stz.w power_on_unused_bytes+1
    stz.w power_on_unused_bytes
    lda.b #$40
    sta.w map_open_flags
    jsr.w FieldNewGameInit

; @routine C0:0299 FieldCheckRom
; WHAT IT DOES: Adds up all the bytes of the cartridge and stops the machine if the sum is not
; the one in the cartridge's header. Nothing calls it.
; HOW: A 24-bit pointer at $2A goes through banks $C0 to $EF, 64 KB each; the 16-bit sum is at $1E.
; WAITS: for ever, if the sum is wrong.
; Entry: nothing. Exit: only when the sum is right.
    %at($C00299, $C00299)
FieldCheckRom:
    ldx.w #$0000
    stx.b field_scratch_3
    stx.b field_scratch_pointer
    lda.b #$C0
    sta.b field_scratch_pointer+2
.L1:
    ldy.w #$0000
.L2:
    lda.b [field_scratch_pointer],y
    clc
    adc.b field_scratch_3
    sta.b field_scratch_3
    tdc
    adc.b field_scratch_3+1
    sta.b field_scratch_3+1
    iny
    bne .L2
    lda.b field_scratch_pointer+2
    inc a
    sta.b field_scratch_pointer+2
    cmp.b #$F0
    bne .L1
    lda.l header_checksum+1
    cmp.b field_scratch_3+1
    bne .L3
    lda.l header_checksum
    cmp.b field_scratch_3
    bne .L3
    rts
.L3:
    jmp.w .L3

; @routine C0:04F8 FieldClearDirectPage
; WHAT IT DOES: Clears the first 256 bytes of work RAM. Nothing calls it.
; HOW: Byte by byte.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C004F8, $C004F8)
FieldClearDirectPage:
    ldx.w #$0000
.L1:
    stz.w zero_word,x
    inx
    cpx.w #$0100
    bne .L1
    rts

; @routine C0:0505 FieldSaveDirectPage
; WHAT IT DOES: Puts the field's first 256 bytes of work RAM aside, before another part of the
; game that uses the same bytes is called.
; HOW: Copies $0000 to $00FF to $1200.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00505, $C00505)
FieldSaveDirectPage:
    ldx.w #$0000
.L1:
    lda.w zero_word,x
    sta.w direct_page_kept,x
    inx
    cpx.w #$0100
    bne .L1
    rts

; @routine C0:0515 FieldRestoreDirectPage
; WHAT IT DOES: Brings the field's first 256 bytes of work RAM back.
; HOW: Copies $1200 to $12FF to $0000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00515, $C00515)
FieldRestoreDirectPage:
    ldx.w #$0000
.L1:
    lda.w direct_page_kept,x
    sta.w zero_word,x
    inx
    cpx.w #$0100
    bne .L1
    rts

; @routine C0:0525 FieldClearLowRam
; WHAT IT DOES: Clears work RAM from $0000 to $11FF at power on.
; HOW: Writes zeros through the work RAM port, 288 rounds of sixteen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00525, $C00525)
FieldClearLowRam:
    tdc
    tax
    stx.w WMADDL
    sta.w WMADDH
    ldx.w #$0120
.L1:
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    dex
    bne .L1
    rts

; @routine C0:0573 FieldSetInterrupts
; WHAT IT DOES: Makes the field's two interrupt routines the ones that run.
; HOW: The cartridge's vectors lead to $1500 (vertical blank) and $1504 (screen timer) in work
; RAM; a long jump to the field's own routine is written at each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00573, $C00573)
FieldSetInterrupts:
    lda.b #$5C
    sta.w vblank_jump
    sta.w timer_jump
    ldx.w #$0182
    stx.w vblank_jump+1
    lda.b #$C0
    sta.w vblank_jump+3
    ldx.w #$0262
    stx.w timer_jump+1
    lda.b #$C0
    sta.w timer_jump+3
    rts
