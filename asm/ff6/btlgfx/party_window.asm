; The party window at the bottom of the battle screen: hit points and gauges, a piece at a time.

; @routine C1:44BB BattleGfxPartyWindowStep
; WHAT IT DOES: This frame's share of keeping the party window up to date: a line's hit
; points now and then, and one line's gauge every time.
; HOW: Unless a menu is opening ($7B98) or the last drawn line has not been sent, takes
; the next of eight steps from the table at C1:44EA; they draw a line and ask for its
; transfer by turns. Then the next of four from C1:44E2 draws one gauge.
; WAITS: no.
; Entry: the high byte of A goes into the table indexes; it is 0.
; Exit: A as the gauge's step left it.
    %at($C144BB, $C14496)
BattleGfxPartyWindowStep:
    lda.w party_window_held
if !JP == 0
    ora.w party_hp_send_asked
else
    ora.w jp_party_hp_send_asked
endif
    bne .L1
    lda.w party_hp_step
    asl a
    tax
    jsr.w (BattleGfxPartyHpStepTable,x)
    lda.w party_hp_step
    inc a
    and.b #$07
    sta.w party_hp_step
.L1:
    lda.w party_gauge_step
    inc a
    and.b #$03
    sta.w party_gauge_step
    asl a
    tax
    jmp.w (BattleGfxPartyGaugeLineTable,x)

; @routine C1:44FA BattleGfxPartyStepActingLine
; WHAT IT DOES: The last of the eight steps: draws the hit points and maximum of the
; member whose menu is open, and asks for the last line's transfer.
; HOW: Draws, then runs into the step that asks.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing left it.
    %at($C144FA, $C144D5)
BattleGfxPartyStepActingLine:
    jsr.w BattleGfxPartyActingLine

; @routine C1:44FD BattleGfxPartyStepSendLine
; WHAT IT DOES: The steps between the drawing ones: asks for the line just drawn to be
; sent to video memory.
; HOW: Raises a flag; which line it is stands at $7B9D.
; WAITS: no.
; Entry: nothing. Exit: nothing; A is kept.
    %at($C144FD, $C144D8)
BattleGfxPartyStepSendLine:
if !JP == 0
    inc.w party_hp_send_asked
else
    inc.w jp_party_hp_send_asked
endif
    rts

; @routine C1:4A94 BattleGfxTakeLineGauge
; WHAT IT DOES: Takes over the three gauge values of the member on one line of the party
; window from the battle program, and says which gauge to draw.
; HOW: Copies the waiting gauge, the Morph gauge and the third value at $202A. A Morph
; gauge that is not empty is shown in place of the waiting one.
; WAITS: no.
; Entry: the line, all 16 bits. Exit: 4 for the Morph gauge, 0 for the waiting gauge or
; an empty line.
    %at($C14A94, $C14A33)
BattleGfxTakeLineGauge:
    tax
    lda.w party_window_order,x
    bmi .L1
    and.b #$03
    tax
    lda.w member_wait_gauge,x
    sta.w shown_wait_gauge,x
    lda.w member_morph_gauge,x
    sta.w shown_morph_gauge,x
    lda.w member_countdown,x
    sta.w third_gauges,x
    lda.w member_morph_gauge,x
    beq .L1
    lda.b #$04
    rts
.L1:
    tdc
    rts

; @routine C1:4AB9 BattleGfxPartyGaugeLine1
; WHAT IT DOES: Draws the gauge on the first line and marks it as the one to send.
; HOW: Text $12, or $16 for a Morph gauge.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing left it.
    %at($C14AB9, $C14A58)
BattleGfxPartyGaugeLine1:
    tdc
    jsr.w BattleGfxTakeLineGauge
    clc
    adc.b #$12
    jsr.w BattleGfxDrawText
    stz.w party_gauge_line
    rts

; @routine C1:4AC7 BattleGfxPartyGaugeLine2
; WHAT IT DOES: Draws the gauge on the second line and marks it as the one to send.
; HOW: Text $13, or $17 for a Morph gauge.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 1.
    %at($C14AC7, $C14A66)
BattleGfxPartyGaugeLine2:
    lda.b #$01
    jsr.w BattleGfxTakeLineGauge
    clc
    adc.b #$13
    jsr.w BattleGfxDrawText
    lda.b #$01
    sta.w party_gauge_line
    rts

; @routine C1:4AD8 BattleGfxPartyGaugeLine3
; WHAT IT DOES: Draws the gauge on the third line and marks it as the one to send.
; HOW: Text $14, or $18 for a Morph gauge.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 2.
    %at($C14AD8, $C14A77)
BattleGfxPartyGaugeLine3:
    lda.b #$02
    jsr.w BattleGfxTakeLineGauge
    clc
    adc.b #$14
    jsr.w BattleGfxDrawText
    lda.b #$02
    sta.w party_gauge_line
    rts

; @routine C1:4AE9 BattleGfxPartyGaugeLine4
; WHAT IT DOES: Draws the gauge on the fourth line and marks it as the one to send.
; HOW: Text $15, or $19 for a Morph gauge.
; WAITS: no.
; Entry: the high byte of A is 0. Exit: 3.
    %at($C14AE9, $C14A88)
BattleGfxPartyGaugeLine4:
    lda.b #$03
    jsr.w BattleGfxTakeLineGauge
    clc
    adc.b #$15
    jsr.w BattleGfxDrawText
    lda.b #$03
    sta.w party_gauge_line
    rts

; @routine C1:4AFA BattleGfxPartyHpLine1
; WHAT IT DOES: Draws the hit points on the first line and notes the line for sending.
; HOW: Text $0E.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14AFA, $C14A99)
BattleGfxPartyHpLine1:
    stz.w party_hp_line
    lda.b #$0E
    bra BattleGfxDrawText

; @routine C1:4B01 BattleGfxPartyHpLine2
; WHAT IT DOES: Draws the hit points on the second line and notes the line for sending.
; HOW: Text $0F.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14B01, $C14AA0)
BattleGfxPartyHpLine2:
    lda.b #$01
    sta.w party_hp_line
    lda.b #$0F
    bra BattleGfxDrawText

; @routine C1:4B0A BattleGfxPartyHpLine3
; WHAT IT DOES: Draws the hit points on the third line and notes the line for sending.
; HOW: Text $10.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14B0A, $C14AA9)
BattleGfxPartyHpLine3:
    lda.b #$02
    sta.w party_hp_line
    lda.b #$10
    bra BattleGfxDrawText

; @routine C1:4B13 BattleGfxPartyHpLine4
; WHAT IT DOES: Draws the hit points on the fourth line and notes the line for sending.
; HOW: Text $11.
; WAITS: no.
; Entry: the high byte of A is passed on. Exit: A as the drawing left it.
    %at($C14B13, $C14AB2)
BattleGfxPartyHpLine4:
    lda.b #$03
    sta.w party_hp_line
    lda.b #$11

; @routine C1:4B1A BattleGfxDrawText
; WHAT IT DOES: Draws one of the fixed texts into its place in work RAM.
; HOW: Loads the text and its place, then runs the text through the menu font.
; WAITS: no.
; Entry: the text's number. Exit: A as the drawing left it.
    %at($C14B1A, $C14AB9)
BattleGfxDrawText:
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; @routine C1:4B28 BattleGfxFindActingLine
; WHAT IT DOES: Finds the line of the party window that the member with the open menu is on.
; HOW: Looks through the four bytes at $64D6; if he is not there the first line stands in.
; WAITS: no.
; Entry: nothing. Exit: X the line, 0 to 3; A the member, or 0 if not found.
    %at($C14B28, $C14AC7)
BattleGfxFindActingLine:
    tdc
    tax
    lda.w menu_member
.L1:
    cmp.w party_window_order,x
    beq .L2
    inx
    cpx.w #$0004
    bne .L1
    tdc
    tax
.L2:
    rts

; @routine C1:4B3B BattleGfxPartyActingLine
; WHAT IT DOES: Draws hit points and maximum of the member whose menu is open.
; HOW: Texts $0A to $0D, one for each line.
; WAITS: no.
; Entry: nothing. Exit: A as the drawing left it.
    %at($C14B3B, $C14ADA)
BattleGfxPartyActingLine:
    jsr.w BattleGfxFindActingLine
    txa
    clc
    adc.b #$0A
    jsr.w BattleGfxLoadText
    jmp.w BattleGfxDrawWindowText

; The jump table of BattleGfxPartyWindowStep.
    %at($C144E2, $C144BD)
BattleGfxPartyGaugeLineTable:
    dw lo16(BattleGfxPartyGaugeLine1)
    dw lo16(BattleGfxPartyGaugeLine2)
    dw lo16(BattleGfxPartyGaugeLine3)
    dw lo16(BattleGfxPartyGaugeLine4)

; The jump table of BattleGfxPartyWindowStep.
    %at($C144EA, $C144C5)
BattleGfxPartyHpStepTable:
    dw lo16(BattleGfxPartyHpLine1)
    dw lo16(BattleGfxPartyStepSendLine)
    dw lo16(BattleGfxPartyHpLine2)
    dw lo16(BattleGfxPartyStepSendLine)
    dw lo16(BattleGfxPartyHpLine3)
    dw lo16(BattleGfxPartyStepSendLine)
    dw lo16(BattleGfxPartyHpLine4)
    dw lo16(BattleGfxPartyStepActingLine)
