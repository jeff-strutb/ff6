; The settings as they are now: each choice drawn with the chosen one lit.

; @routine C3:3B8C MenuConfigShowBattleMode
; WHAT IT DOES: Draws the battle mode, Active or Wait, with the chosen one white and the other grey.
; HOW: Bit 3 of $1D4D is set for Wait.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33B8C, $C33C60)
MenuConfigShowBattleMode:
    lda.w config_battle
    and.b #$08
    beq .L1
    lda.b #$28
    jsr.w MenuConfigTextActive
    lda.b #$20
    bra MenuConfigTextWait
.L1:
    lda.b #$20
    jsr.w MenuConfigTextActive
    lda.b #$28
    bra MenuConfigTextWait

; @routine C3:3BA5 MenuConfigTextActive
; WHAT IT DOES: Writes the battle mode's first choice, Active.
; HOW: The text at C3:49F1.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33BA5, $C33C79)
MenuConfigTextActive:
    sta.b menu_text_attribute
    ldy.w #ver($49F1,$4ECE)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:3BAE MenuConfigTextWait
; WHAT IT DOES: Writes the battle mode's second choice, Wait.
; HOW: The text at C3:4918.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33BAE, $C33C82)
MenuConfigTextWait:
    sta.b menu_text_attribute
    ldy.w #ver($4918,$4E07)
    jsr.w MenuTextHere
    rts

; @routine C3:3BB7 MenuConfigShowBattleSpeed
; WHAT IT DOES: Draws the battle speeds 1 to 6 in grey and the chosen one over them in white.
; HOW: A text of one digit is built at $F7: its place from a table, the digit, the end.
; WAITS: no.
; Entry: the speed in the low three bits of $1D4D. Exit: nothing.
    %at($C33BB7, $C33C8B)
MenuConfigShowBattleSpeed:
    lda.b #$28
    sta.b menu_text_attribute
    ldy.w #ver($496E,$4E5C)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    tdc
    lda.w config_battle
    and.b #$07
    asl a
    tax
    rep #$20
    lda.l config_battle_speed_places,x
    sta.b menu_digits
    sep #$20
    lda.w config_battle
    and.b #$07
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$54
endif
    sta.b menu_digits+2
    stz.b menu_digits+3
    jmp.w MenuTextBuiltShort

; @routine C3:3BF2 MenuConfigShowMessageSpeed
; WHAT IT DOES: Draws the message speeds 1 to 6 in grey and the chosen one over them in white.
; HOW: As the battle speed, with the table at C3:3C27.
; WAITS: no.
; Entry: the speed in bits 4 to 6 of $1D4D. Exit: nothing.
    %at($C33BF2, $C33CC6)
MenuConfigShowMessageSpeed:
    lda.b #$28
    sta.b menu_text_attribute
    ldy.w #ver($497C,$4E6A)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    tdc
    lda.w config_battle
    and.b #$70
    lsr a
    lsr a
    lsr a
    tax
    rep #$20
    lda.l config_message_speed_places,x
    sta.b menu_digits
    sep #$20
    lda.w config_battle
    and.b #$70
    lsr a
    lsr a
    lsr a
    lsr a
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$54
endif
    sta.b menu_digits+2
    stz.b menu_digits+3
    jmp.w MenuTextBuiltShort

; @routine C3:3C33 MenuConfigShowCommandSet
; WHAT IT DOES: Draws the kind of command menu, Window or Short, with the chosen one white.
; HOW: Bit 7 of $1D4D is set for Short.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33C33, $C33D07)
MenuConfigShowCommandSet:
    lda.w config_battle
    bmi .L1
    lda.b #$28
    jsr.w MenuConfigTextShort
    lda.b #$20
    bra MenuConfigTextWindow
.L1:
    lda.b #$20
    jsr.w MenuConfigTextShort
    lda.b #$28
    bra MenuConfigTextWindow

; @routine C3:3C4A MenuConfigTextShort
; WHAT IT DOES: Writes the command menu's choice Short.
; HOW: The text at C3:492D.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33C4A, $C33D1E)
MenuConfigTextShort:
    sta.b menu_text_attribute
    ldy.w #ver($492D,$4E1A)
    jsr.w MenuTextHere
    rts

; @routine C3:3C53 MenuConfigTextWindow
; WHAT IT DOES: Writes the command menu's choice Window.
; HOW: The text at C3:49FA.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33C53, $C33D27)
MenuConfigTextWindow:
    sta.b menu_text_attribute
    ldy.w #ver($49FA,$4ED6)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:3C5C MenuConfigShowGauge
; WHAT IT DOES: Draws the battle gauge's setting, On or Off, with the chosen one white.
; HOW: Bit 7 of $1D4E is set for Off.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33C5C, $C33D30)
MenuConfigShowGauge:
    lda.w config_display
    bpl .L1
    lda.b #$28
    jsr.w MenuConfigTextGaugeOn
    lda.b #$20
    bra MenuConfigTextGaugeOff
.L1:
    lda.b #$20
    jsr.w MenuConfigTextGaugeOn
    lda.b #$28
    bra MenuConfigTextGaugeOff

; @routine C3:3C73 MenuConfigTextGaugeOn
; WHAT IT DOES: Writes the gauge's choice On.
; HOW: The text at C3:4935.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33C73, $C33D47)
MenuConfigTextGaugeOn:
    sta.b menu_text_attribute
    ldy.w #ver($4935,$4E22)
    jsr.w MenuTextHere
    rts

; @routine C3:3C7C MenuConfigTextGaugeOff
; WHAT IT DOES: Writes the gauge's choice Off.
; HOW: The text at C3:493A.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33C7C, $C33D50)
MenuConfigTextGaugeOff:
    sta.b menu_text_attribute
    ldy.w #ver($493A,$4E27)
    jsr.w MenuTextHere
    rts

; @routine C3:3C85 MenuConfigShowSound
; WHAT IT DOES: Draws the sound setting, Stereo or Mono, with the chosen one white.
; HOW: Bit 5 of $1D4E is set for Mono.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33C85, $C33D59)
MenuConfigShowSound:
    lda.w config_display
    and.b #$20
    beq .L1
    lda.b #$28
    jsr.w MenuConfigTextStereo
    lda.b #$20
    bra MenuConfigTextMono
.L1:
    lda.b #$20
    jsr.w MenuConfigTextStereo
    lda.b #$28
    bra MenuConfigTextMono

; @routine C3:3C9E MenuConfigTextStereo
; WHAT IT DOES: Writes the sound's choice Stereo.
; HOW: The text at C3:4940.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33C9E, $C33D72)
MenuConfigTextStereo:
    sta.b menu_text_attribute
    ldy.w #ver($4940,$4E2C)
    jsr.w MenuTextHere
    rts

; @routine C3:3CA7 MenuConfigTextMono
; WHAT IT DOES: Writes the sound's choice Mono.
; HOW: The text at C3:4949.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33CA7, $C33D7B)
MenuConfigTextMono:
    sta.b menu_text_attribute
    ldy.w #ver($4949,$4E33)
    jsr.w MenuTextHere
    rts

; @routine C3:3CB0 MenuConfigShowCursor
; WHAT IT DOES: Draws the cursor setting, Reset or Memory, with the chosen one white.
; HOW: Bit 6 of $1D4E is set for Memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33CB0, $C33D84)
MenuConfigShowCursor:
    lda.w config_display
    and.b #$40
    beq .L1
    lda.b #$28
    jsr.w MenuConfigTextCursorReset
    lda.b #$20
    bra MenuConfigTextCursorMemory
.L1:
    lda.b #$20
    jsr.w MenuConfigTextCursorReset
    lda.b #$28
    bra MenuConfigTextCursorMemory

; @routine C3:3CC9 MenuConfigTextCursorReset
; WHAT IT DOES: Writes the cursor's choice Reset.
; HOW: The text at C3:4A03.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33CC9, $C33D9D)
MenuConfigTextCursorReset:
    sta.b menu_text_attribute
    ldy.w #ver($4A03,$4EDE)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:3CD2 MenuConfigTextCursorMemory
; WHAT IT DOES: Writes the cursor's choice Memory.
; HOW: The text at C3:4950.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33CD2, $C33DA6)
MenuConfigTextCursorMemory:
    sta.b menu_text_attribute
    ldy.w #ver($4950,$4E3A)
    jsr.w MenuTextHere
    rts

; @routine C3:3CDB MenuConfigShowReequip
; WHAT IT DOES: Draws what becomes of equipment after a change of relics, Optimum or Empty,
; with the chosen one white.
; HOW: Bit 4 of $1D4E is set for Empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33CDB, $C33DAF)
MenuConfigShowReequip:
    lda.w config_display
    and.b #$10
    beq .L1
    lda.b #$28
if !JP == 0
    jsr.w MenuConfigTextReequipOptimum
else
    jsr.w MenuConfigTextReequipBest
endif
    lda.b #$20
if !JP == 0
    bra MenuConfigTextReequipNone
else
    bra MenuConfigTextReequipEmpty
endif
.L1:
    lda.b #$20
if !JP == 0
    jsr.w MenuConfigTextReequipOptimum
else
    jsr.w MenuConfigTextReequipBest
endif
    lda.b #$28
if !JP == 0
    bra MenuConfigTextReequipNone
else
    bra MenuConfigTextReequipEmpty
endif

if !JP
; @routine_jp C3:3DC8 MenuConfigTextReequipBest
; WHAT IT DOES: Writes the first choice for equipment after a change of relics.
; HOW: The text at C3:4E40.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33DC8, $C33DC8)
MenuConfigTextReequipBest:
    sta.b menu_text_attribute
    ldy.w #$4E40
    jsr.w MenuTextHere
    rts
endif

if !JP
; @routine_jp C3:3DD1 MenuConfigTextReequipEmpty
; WHAT IT DOES: Writes the second choice for equipment after a change of relics.
; HOW: The text at C3:4EE4, which has voicing marks.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33DD1, $C33DD1)
MenuConfigTextReequipEmpty:
    sta.b menu_text_attribute
    ldy.w #$4EE4
    jsr.w MenuFrameTilesOrText
    rts
endif

if !JP
; @routine_jp C3:3DDA MenuConfigShowButtons
; WHAT IT DOES: Draws whether the usual buttons or the player's own are in force, with the
; chosen one white, and puts the layout in force.
; HOW: Bit 6 of $1D54 is set for the player's own layout, which is then copied from $1D50.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33DDA, $C33DDA)
MenuConfigShowButtons:
    lda.w config_other
    and.b #$40
    beq .J1
    jsr.w MenuPadsOwnLayout
    lda.b #$28
    jsr.w MenuConfigTextReequipOptimum
    lda.b #$20
    bra MenuConfigTextReequipNone
.J1:
    jsr.w MenuPadsUsualLayout
    lda.b #$20
    jsr.w MenuConfigTextReequipOptimum
    lda.b #$28
    bra MenuConfigTextReequipNone
endif

; @routine C3:3CF4 MenuConfigTextReequipOptimum
; WHAT IT DOES: Writes the choice Optimum for equipment after a change of relics. In the
; Japanese version the text here is the usual button layout.
; HOW: The text at C3:4959.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33CF4, $C33DF9)
MenuConfigTextReequipOptimum:
    sta.b menu_text_attribute
    ldy.w #ver($4959,$4E48)
    jsr.w MenuTextHere
    rts

; @routine C3:3CFD MenuConfigTextReequipNone
; WHAT IT DOES: Writes the choice Empty for equipment after a change of relics. In the
; Japanese version the text here is the player's own button layout.
; HOW: The text at C3:4A0B.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33CFD, $C33E02)
MenuConfigTextReequipNone:
    sta.b menu_text_attribute
    ldy.w #ver($4A0B,$4E4F)
    jsr.w MenuTextHere
    rts

; @routine C3:3D06 MenuConfigShowPads
; WHAT IT DOES: Draws the controller setting, Single or Multiple, with the chosen one white.
; HOW: Bit 7 of $1D54 is set for Multiple.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33D06, $C33E0B)
MenuConfigShowPads:
    lda.w config_other
    bpl .L1
    lda.b #$28
    jsr.w MenuConfigTextPadSingle
    lda.b #$20
    bra MenuConfigTextPadMultiple
.L1:
    lda.b #$20
    jsr.w MenuConfigTextPadSingle
    lda.b #$28
    bra MenuConfigTextPadMultiple

; @routine C3:3D1D MenuConfigTextPadSingle
; WHAT IT DOES: Writes the controllers' choice Single.
; HOW: The text at C3:4A13.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33D1D, $C33E22)
MenuConfigTextPadSingle:
    sta.b menu_text_attribute
    ldy.w #ver($4A13,$4EED)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts

; @routine C3:3D26 MenuConfigTextPadMultiple
; WHAT IT DOES: Writes the controllers' choice Multiple.
; HOW: The text at C3:4963.
; WAITS: no.
; Entry: A the attribute. Exit: nothing.
    %at($C33D26, $C33E2B)
MenuConfigTextPadMultiple:
    sta.b menu_text_attribute
    ldy.w #ver($4963,$4E56)
    jsr.w MenuTextHere
    rts

; @routine C3:3FFD MenuConfigShowMagicOrder
; WHAT IT DOES: Draws the orders 1 to 6 of the magic list with the chosen one white, and under
; them the names of the three kinds, healing, attack and effect, in the order that one gives.
; HOW: The digit is a text built at $F7. Each kind is a line of its own, drawn from the third
; line's count down; the kinds come from a table with four bytes to an order.
; WAITS: no.
; Entry: the order in the low three bits of $1D54. Exit: nothing.
    %at($C33FFD, $C3411D)
MenuConfigShowMagicOrder:
    lda.b #$28
    sta.b menu_text_attribute
    ldy.w #ver($4AA5,$4F7A)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    tdc
    lda.w config_other
    and.b #$07
    asl a
    tax
    rep #$20
    lda.l config_magic_order_places,x
    sta.b menu_digits
    sep #$20
    lda.w config_other
    and.b #$07
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$54
endif
    sta.b menu_digits+2
    stz.b menu_digits+3
    jsr.w MenuTextBuiltShort
if !JP == 0
    jmp.w .L1
else
    jmp.w .J1
endif
if !JP == 0
    %at($C3403B, $C3403B)
.L1:
    tdc
    sta.l menu_built_text+12
else
    %at($C3415B, $C3415B)
.J1:
    stz.b menu_digits+6
endif
    tdc
    lda.w config_other
    and.b #$07
    asl a
    asl a
    tax
    ldy.w #$0003
.L2:
    phy
    phx
if !JP == 0
    jsr.w MenuConfigMagicKindFirst
else
    jsr.w MenuConfigMagicKind
endif
    plx
    ply
    inx
    dey
    bne .L2
    rts

if !JP == 0
; @routine C3:4058 MenuConfigMagicKindFirst
; WHAT IT DOES: Writes one line of the kinds of magic, with A's high byte cleared first.
; HOW: Clears A and goes on.
; WAITS: no.
; Entry: X the place in the table of orders, Y the line, 3 for the top one. Exit: nothing.
    %at($C34058, $C34058)
MenuConfigMagicKindFirst:
    tdc
endif

; @routine C3:4059 MenuConfigMagicKind
; WHAT IT DOES: Writes the name of one kind of magic in its line.
; HOW: The table of orders gives the name's offset; its letters, 10 or in the Japanese version
; 4, are copied behind a place word taken from a table by line, and the text so built is
; written. The caller has put the end mark behind the letters.
; WAITS: no.
; Entry: A's high byte 0; X the place in the table of orders, Y the line, 3 for the top one.
; Exit: of A only the high byte counts: as the text writer leaves it, which in the US version
; is that of the place word.
    %at($C34059, $C34175)
MenuConfigMagicKind:
    lda.l config_magic_kind_orders,x
    tax
    lda.l magic_kind_names,x
if !JP == 0
    sta.l menu_built_text+2
else
    sta.b menu_digits+2
endif
    lda.l magic_kind_names+1,x
if !JP == 0
    sta.l menu_built_text+3
else
    sta.b menu_digits+3
endif
    lda.l magic_kind_names+2,x
if !JP == 0
    sta.l menu_built_text+4
else
    sta.b menu_digits+4
endif
    lda.l magic_kind_names+3,x
if !JP == 0
    sta.l menu_built_text+5
    lda.l magic_kind_names+4,x
    sta.l menu_built_text+6
    lda.l magic_kind_names+5,x
    sta.l menu_built_text+7
    lda.l magic_kind_names+6,x
    sta.l menu_built_text+8
    lda.l magic_kind_names+7,x
    sta.l menu_built_text+9
    lda.l magic_kind_names+8,x
    sta.l menu_built_text+10
    lda.l magic_kind_names+9,x
    sta.l menu_built_text+11
    tdc
else
    sta.b menu_digits+5
endif
    dey
    tya
    asl a
    tax
    rep #$20
    lda.l config_magic_kind_places,x
if !JP == 0
    sta.l menu_built_text
else
    sta.b menu_digits
endif
    sep #$20
    ldy.w #ver($9E89,$00F7)
    sty.b menu_scratch_address_1
if !JP == 0
    lda.b #$7E
else
    lda.b #$00
endif
    sta.b menu_scratch_bank_1
if !JP == 0
    jsr.w MenuText
else
    jsr.w MenuTextTall
endif
    rts

; @routine C3:40EA MenuConfigShowDesign
; WHAT IT DOES: Draws the window designs 1 to 8 in grey and the chosen one over them in white.
; HOW: As the battle speed, with the table at C3:4123.
; WAITS: no.
; Entry: the design in the low four bits of $1D4E. Exit: nothing.
    %at($C340EA, $C341CB)
MenuConfigShowDesign:
    lda.b #$28
    sta.b menu_text_attribute
    ldy.w #ver($4A93,$4F68)
    jsr.w MenuTextHere
    lda.b #$20
    sta.b menu_text_attribute
    tdc
    lda.w config_display
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l config_design_places,x
    sta.b menu_digits
    sep #$20
    lda.w config_display
    and.b #$0F
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$54
endif
    sta.b menu_digits+2
    stz.b menu_digits+3

; @routine C3:4116 MenuTextBuiltShort
; WHAT IT DOES: Writes the short text that was built at $F7.
; HOW: Points the text writer there, bank 0.
; WAITS: no.
; Entry: place word, letters and end at $F7; the attribute at $29. Exit: nothing.
    %at($C34116, $C341F7)
MenuTextBuiltShort:
    ldy.w #$00F7
    sty.b menu_scratch_address_1
    lda.b #$00
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    rts

; @routine C3:4133 MenuConfigShowColourChoice
; WHAT IT DOES: Draws which colour the bars change: the letters' own, or one of the window's
; seven, over which an arrow then stands.
; HOW: Bits 3 to 5 of $1D54: 0 is the letters, 1 to 7 a window colour. The row of colours is
; drawn, the row of arrows blanked, then the one arrow set from a table of texts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34133, $C34214)
MenuConfigShowColourChoice:
    lda.b #$3C
    sta.b menu_text_attribute
    ldy.w #ver($4AC9,$4F9D)
    jsr.w MenuTextHere
    ldy.w #ver($419D,$427E)
    jsr.w MenuTextHere
    tdc
    lda.w config_other
    and.b #$38
    beq .L1
    lsr a
    lsr a
    tax
    lda.b #$20
    sta.b menu_text_attribute
    rep #$20
    lda.l config_colour_arrow_texts,x
    sta.b menu_scratch_address_1
    sep #$20
    lda.b #$C3
    sta.b menu_scratch_bank_1
    jsr.w MenuText
    lda.b #$28
    sta.b menu_text_attribute
    jsr.w MenuConfigTextFont
    lda.b #$20
    sta.b menu_text_attribute
    jmp.w MenuConfigTextWindowColour
.L1:
    lda.b #$20
    sta.b menu_text_attribute
    jsr.w MenuConfigTextFont
    lda.b #$28
    sta.b menu_text_attribute
    jmp.w MenuConfigTextWindowColour

; @routine C3:417F MenuConfigTextFont
; WHAT IT DOES: Writes the choice Font for the colour to change.
; HOW: The text at C3:4AB3.
; WAITS: no.
; Entry: the attribute at $29. Exit: nothing.
    %at($C3417F, $C34260)
MenuConfigTextFont:
    ldy.w #ver($4AB3,$4F88)
    jsr.w MenuTextHere
    rts

; @routine C3:4186 MenuConfigTextWindowColour
; WHAT IT DOES: Writes the choice Window for the colour to change.
; HOW: The text at C3:4ABA.
; WAITS: no.
; Entry: the attribute at $29. Exit: nothing.
    %at($C34186, $C34267)
MenuConfigTextWindowColour:
    ldy.w #ver($4ABA,$4F8F)
if !JP == 0
    jsr.w MenuTextHere
else
    jsr.w MenuFrameTilesOrText
endif
    rts
