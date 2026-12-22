; The line at the top of the battle screen that names an attack or shows a message.

; @routine C1:997D BattleGfxMessageMapNumbered
; WHAT IT DOES: Lays out the message line's map so that a text drawn into the tiles from
; number 0 on is shown there, then sends the map.
; HOW: The map is emptied first. Then two rows are filled column by column: the upper
; half of a letter has the even tile, the lower half the odd one after it. $3000 is in
; front with palette 4. The Japanese line is two columns shorter.
; WAITS: yes, frame by frame until the map is in video memory.
; Entry: nothing. Exit: 0.
    %at($C1997D, $C1992E)
BattleGfxMessageMapNumbered:
    jsr.w BattleGfxClearMessageMap
    rep #$20
    tdc
    tax
    lda.w #$3000
if !JP == 0
.L1:
    sta.w message_map+4,x
else
.L1:
    sta.w message_map+6,x
endif
    inc a
if !JP == 0
    sta.w message_map+68,x
else
    sta.w message_map+70,x
endif
    inc a
    inx
    inx
    cpx.w #ver($0038,$0034)
    bne .L1
    tdc
    sep #$20

; @routine C1:9999 BattleGfxMessageMapSend
; WHAT IT DOES: Sends the message line's map to video memory and sets its colours.
; HOW: $80 bytes, two rows of 32 tiles, to word address $5440; then goes on into the
; routine for the colours.
; WAITS: yes, frame by frame until the map is in video memory.
; Entry: only the high byte of `kept` counts, it goes on to the sending. Exit: as the
; colours leave it.
    %at($C19999, $C1994A)
BattleGfxMessageMapSend:
    ldx.w #$0080
    stx.b display_scratch_1
    ldx.w #ver($E73F,$E70F)
    lda.b #$7E
    ldy.w #$5440
    jsr.w BattleGfxSendInPieces

; @routine C1:99A9 BattleGfxMessageColours
; WHAT IT DOES: Sets the colours of the message line's palette.
; HOW: Black, red, and the text colour the player chose ($1D55) into colours 1 to 3 of
; background palette 4; then greys them when the battle is shown in grey.
; WAITS: no.
; Entry: only the high byte of `kept` counts, it is handed on. Exit: as the greying leaves it.
    %at($C199A9, $C1995A)
BattleGfxMessageColours:
    ldx.w #$0000
if !JP == 0
    stx.w battle_colours+34
else
    stx.w last_sprite_palette_clean+66
endif
    ldx.w #$001F
    stx.w battle_colours+36
    ldx.w text_colour_chosen
    stx.w battle_colours+38
    jmp.w BattleGfxGreyLayer3Colours
