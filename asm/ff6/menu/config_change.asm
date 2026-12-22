; Changing a setting with left and right.

; @routine C3:3D2F MenuConfigChange
; WHAT IT DOES: Left or right was pressed: changes the setting under the hand.
; HOW: One jump table for each page. On the second page the sound of the hand is asked for
; here, on the first each setting does it.
; WAITS: no.
; Entry: the page at $4A, the row at $4B. Exit: nothing.
    %at($C33D2F, $C33E34)
MenuConfigChange:
    tdc
    lda.b menu_hand_number
    asl a
    tax
    lda.b menu_list_first_row
    beq .L1
    phx
    jsr.w MenuSoundHand
    plx
    jmp.w (MenuConfigChangeSecondPageTable,x)
.L1:
    jmp.w (MenuConfigChangeFirstPageTable,x)

; @routine C3:3D61 MenuConfigChangeBattleMode
; WHAT IT DOES: Battle mode: left for Active, right for Wait.
; HOW: Bit 3 of $1D4D; then the setting is drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33D61, $C33E68)
MenuConfigChangeBattleMode:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L1
    lda.b #$08
    trb.w config_battle
    jmp.w MenuConfigShowBattleMode
.L1:
    lda.b #$08
    tsb.w config_battle
    jmp.w MenuConfigShowBattleMode

; @routine C3:3D7A MenuConfigChangeBattleSpeed
; WHAT IT DOES: Battle speed: one down or up, between 1 and 6.
; HOW: Kept as 0 to 5 in the low three bits of $1D4D; at either end nothing is drawn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33D7A, $C33E81)
MenuConfigChangeBattleSpeed:
    jsr.w MenuSoundHand
    lda.w config_battle
    and.b #$07
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L2
    lda.b menu_scratch_byte_1
    cmp.b #$05
    beq .L1
    inc.b menu_scratch_byte_1
    bra .L4
.L1:
    rts
.L2:
    lda.b menu_scratch_byte_1
    beq .L3
    dec.b menu_scratch_byte_1
    bra .L4
.L3:
    rts
.L4:
    lda.w config_battle
    and.b #$F8
    ora.b menu_scratch_byte_1
    sta.w config_battle
    jmp.w MenuConfigShowBattleSpeed

; @routine C3:3DAB MenuConfigChangeMessageSpeed
; WHAT IT DOES: Message speed: one down or up, between 1 and 6.
; HOW: Kept as 0 to 5 in bits 4 to 6 of $1D4D; at either end nothing is drawn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33DAB, $C33EB2)
MenuConfigChangeMessageSpeed:
    jsr.w MenuSoundHand
    lda.w config_battle
    and.b #$70
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L2
    lda.b menu_scratch_byte_1
    cmp.b #$05
    beq .L1
    inc.b menu_scratch_byte_1
    bra .L4
.L1:
    rts
.L2:
    lda.b menu_scratch_byte_1
    beq .L3
    dec.b menu_scratch_byte_1
    bra .L4
.L3:
    rts
.L4:
    lda.b menu_scratch_byte_1
    asl a
    asl a
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.w config_battle
    and.b #$8F
    ora.b menu_scratch_byte_1
    sta.w config_battle
    jmp.w MenuConfigShowMessageSpeed

; @routine C3:3DE8 MenuConfigChangeCommandSet
; WHAT IT DOES: Command menu: left for Window, right for Short.
; HOW: Bit 7 of $1D4D; then the setting is drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33DE8, $C33EEF)
MenuConfigChangeCommandSet:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L1
    lda.b #$80
    trb.w config_battle
    jmp.w MenuConfigShowCommandSet
.L1:
    lda.b #$80
    tsb.w config_battle
    jmp.w MenuConfigShowCommandSet

; @routine C3:3E01 MenuConfigChangeGauge
; WHAT IT DOES: Battle gauge: left for On, right for Off.
; HOW: Bit 7 of $1D4E; then the setting is drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33E01, $C33F08)
MenuConfigChangeGauge:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L1
    lda.b #$80
    trb.w config_display
    jmp.w MenuConfigShowGauge
.L1:
    lda.b #$80
    tsb.w config_display
    jmp.w MenuConfigShowGauge

; @routine C3:3E1A MenuConfigChangeSound
; WHAT IT DOES: Sound: left for Stereo, right for Mono.
; HOW: Tells the sound program first, then sets bit 5 of $1D4E and asks for the hand's sound.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33E1A, $C33F21)
MenuConfigChangeSound:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L1
    tdc
    jsr.w MenuSoundStereoOrMono
    lda.b #$20
    trb.w config_display
    jsr.w MenuSoundHand
    jmp.w MenuConfigShowSound
.L1:
    lda.b #$FF
    jsr.w MenuSoundStereoOrMono
    lda.b #$20
    tsb.w config_display
    jsr.w MenuSoundHand
    jmp.w MenuConfigShowSound

; @routine C3:3E3F MenuSoundStereoOrMono
; WHAT IT DOES: Tells the sound program to play in stereo or in mono.
; HOW: Order $F3 with the choice as its operand, through the sound door.
; WAITS: as the sound door does.
; Entry: A is 0 for stereo, $FF for mono. Exit: nothing.
    %at($C33E3F, $C33F46)
MenuSoundStereoOrMono:
    sta.l bank0(sound_operand_1)
    lda.b #$F3
    sta.l bank0(sound_command)
    jsl SoundDoorRequest
    rts

; @routine C3:3E4E MenuConfigChangeCursor
; WHAT IT DOES: Cursor: left for Reset, right for Memory.
; HOW: Bit 6 of $1D4E. Either way the remembered places are put back to their beginning.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33E4E, $C33F55)
MenuConfigChangeCursor:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L1
    jsr.w MenuForgetHands
    lda.b #$40
    trb.w config_display
    jmp.w MenuConfigShowCursor
.L1:
    lda.b #$40
    tsb.w config_display
    jsr.w MenuForgetCursors
    jmp.w MenuConfigShowCursor

; @routine C3:3E6D MenuConfigChangeReequip
; WHAT IT DOES: Equipment after a change of relics: left for Optimum, right for Empty.
; HOW: Bit 4 of $1D4E; then the setting is drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33E6D, $C33F74)
MenuConfigChangeReequip:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .L1
    lda.b #$10
    trb.w config_display
    jmp.w MenuConfigShowReequip
.L1:
    lda.b #$10
    tsb.w config_display
    jmp.w MenuConfigShowReequip

; @routine C3:3E86 MenuConfigChangeNinth
; WHAT IT DOES: The ninth setting. US: controllers, left for Single, right for Multiple.
; Japanese: buttons, left for the usual layout, right for the player's own.
; HOW: Bit 7 or bit 6 of $1D54; then the setting is drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33E86, $C33F8D)
MenuConfigChangeNinth:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
if !JP == 0
    bne .L1
else
    bne .J1
endif
if !JP == 0
    lda.b #$80
    trb.w config_other
    jmp.w MenuConfigShowPads
.L1:
    lda.b #$80
    tsb.w config_other
    jmp.w MenuConfigShowPads
else
    lda.b #$40
    trb.w config_other
    jmp.w MenuConfigShowButtons
.J1:
    lda.b #$40
    tsb.w config_other
    jmp.w MenuConfigShowButtons
endif

if !JP
; @routine_jp C3:3FA6 MenuConfigChangePads
; WHAT IT DOES: Controllers: left for one, right for two.
; HOW: Bit 7 of $1D54; then the setting is drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33FA6, $C33FA6)
MenuConfigChangePads:
    jsr.w MenuSoundHand
    lda.b menu_buttons_repeating+1
    bit.b #$01
    bne .J1
    lda.b #$80
    trb.w config_other
    jmp.w MenuConfigShowPads
.J1:
    lda.b #$80
    tsb.w config_other
    jmp.w MenuConfigShowPads
endif

; @routine C3:3E9F MenuConfigChangeMagicOrder
; WHAT IT DOES: Order of the magic list: one down or up, between 1 and 6.
; HOW: Kept as 0 to 5 in the low three bits of $1D54; at either end nothing is drawn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33E9F, $C33FBF)
MenuConfigChangeMagicOrder:
    lda.w config_other
    and.b #$07
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L2
    lda.b menu_scratch_byte_1
    cmp.b #$05
    beq .L1
    inc.b menu_scratch_byte_1
    bra .L4
.L1:
    rts
.L2:
    lda.b menu_scratch_byte_1
    beq .L3
    dec.b menu_scratch_byte_1
    bra .L4
.L3:
    rts
.L4:
    lda.w config_other
    and.b #$F8
    ora.b menu_scratch_byte_1
    sta.w config_other
    jmp.w MenuConfigShowMagicOrder

; @routine C3:3ECD MenuConfigChangeDesign
; WHAT IT DOES: Window design: one down or up, between 1 and 8, seen at once.
; HOW: Kept as 0 to 7 in the low four bits of $1D4E. The number, the design's tiles and
; colours and the colour bars are all done again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33ECD, $C33FED)
MenuConfigChangeDesign:
    lda.w config_display
    and.b #$0F
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L2
    lda.b menu_scratch_byte_1
    cmp.b #$07
    beq .L1
    inc.b menu_scratch_byte_1
    bra .L4
.L1:
    rts
.L2:
    lda.b menu_scratch_byte_1
    beq .L3
    dec.b menu_scratch_byte_1
    bra .L4
.L3:
    rts
.L4:
    lda.w config_display
    and.b #$F0
    ora.b menu_scratch_byte_1
    sta.w config_display
    jsr.w MenuConfigShowDesign
    jsr.w MenuWindowDesignSet
    jmp.w MenuConfigShowColour

; @routine C3:3F01 MenuConfigChangeColourChoice
; WHAT IT DOES: Picks the colour that the bars change: the letters' or one of the window's seven.
; HOW: 0 to 7 in bits 3 to 5 of $1D54; the choice and the bars are drawn again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33F01, $C34021)
MenuConfigChangeColourChoice:
    lda.w config_other
    and.b #$38
    lsr a
    lsr a
    lsr a
    sta.b menu_scratch_byte_1
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L2
    lda.b menu_scratch_byte_1
    cmp.b #$07
    beq .L1
    inc.b menu_scratch_byte_1
    bra .L4
.L1:
    rts
.L2:
    lda.b menu_scratch_byte_1
    beq .L3
    dec.b menu_scratch_byte_1
    bra .L4
.L3:
    rts
.L4:
    lda.b menu_scratch_byte_1
    asl a
    asl a
    asl a
    sta.b menu_scratch_byte_1
    lda.w config_other
    and.b #$C7
    ora.b menu_scratch_byte_1
    sta.w config_other
    jsr.w MenuConfigShowColourChoice
    jmp.w MenuConfigShowColour

; The jump table of MenuConfigChange.
    %at($C33D43, $C33E48)
MenuConfigChangeFirstPageTable:
if !JP
    dw lo16(MenuConfigChangeBattleMode)
    dw lo16(MenuConfigChangeBattleSpeed)
    dw lo16(MenuConfigChangeMessageSpeed)
    dw lo16(MenuConfigChangeCommandSet)
    dw lo16(MenuConfigChangeGauge)
    dw lo16(MenuConfigChangeSound)
    dw lo16(MenuConfigChangeCursor)
    dw lo16(MenuConfigChangeReequip)
    dw lo16(MenuConfigChangeNinth)
    dw lo16(MenuConfigChangePads)
else
    dw lo16(MenuConfigChangeBattleMode)
    dw lo16(MenuConfigChangeBattleSpeed)
    dw lo16(MenuConfigChangeMessageSpeed)
    dw lo16(MenuConfigChangeCommandSet)
    dw lo16(MenuConfigChangeGauge)
    dw lo16(MenuConfigChangeSound)
    dw lo16(MenuConfigChangeCursor)
    dw lo16(MenuConfigChangeReequip)
    dw lo16(MenuConfigChangeNinth)
endif

; The jump table of MenuConfigChange.
    %at($C33D55, $C33E5C)
MenuConfigChangeSecondPageTable:
    dw lo16(MenuConfigChangeMagicOrder)
    dw lo16(MenuConfigChangeDesign)
    dw lo16(MenuConfigChangeColourChoice)
    dw lo16(MenuConfigChangeRed)
    dw lo16(MenuConfigChangeGreen)
    dw lo16(MenuConfigChangeBlue)
