; The ending's scenes: the palettes of the credits' letters and of the flying scenes.

; @routine C3:C6DC EndingLettersFadeOut
; WHAT IT DOES: Lets the letters of the credits fade away. Steps 7 and 8 of the ending's table
; are this routine too.
; HOW: Both letter palettes go to the same colours in this bank, a step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C6DC, $C3D64E)
EndingLettersFadeOut:
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C3
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31E9
    sty.b menu_scratch_address_1
    ldx.w #ver($10F4,$115F)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:C703 EndingLettersFadeIn
; WHAT IT DOES: Lets the letters of the credits come up in their usual colours.
; HOW: The two letter palettes go to two palettes eight bytes apart in bank $C2, a step every
; four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C703, $C3D675)
EndingLettersFadeIn:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($9754,$974C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31E9
    sty.b menu_scratch_address_1
    ldx.w #ver($974C,$9744)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:C72A EndingLettersFadeInOther
; WHAT IT DOES: Lets the letters of the credits come up in the colours for scenes that set $B4.
; HOW: As EndingLettersFadeIn, with the palettes before those.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C72A, $C3D69C)
EndingLettersFadeInOther:
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31C9
    sty.b menu_scratch_address_1
    ldx.w #ver($9744,$973C)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    lda.b #$C2
    sta.b menu_scratch_bank_2
    lda.b #$04
    ldy.w #$31E9
    sty.b menu_scratch_address_1
    ldx.w #ver($973C,$9734)
    stx.b menu_scratch_address_2
    jsr.w MenuPaletteFadeStart
    rts

; @routine C3:C751 EndingSceneColours
; WHAT IT DOES: Sets six palettes of the flying scenes.
; HOW: Copies them at once from bank $C2 to the colours kept in bank $7E.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3C751, $C3D6C3)
EndingSceneColours:
    lda.b #$C2
    ldy.w #$3149
    ldx.w #ver($97F4,$97EC)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3169
    ldx.w #ver($9794,$978C)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3189
    ldx.w #ver($97B4,$97AC)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$31A9
    ldx.w #ver($97D4,$97CC)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3209
    ldx.w #ver($9834,$982C)
    jsr.w MenuPaletteCopy
    lda.b #$C2
    ldy.w #$3229
    ldx.w #ver($9814,$980C)
    jsr.w MenuPaletteCopy
    rts
