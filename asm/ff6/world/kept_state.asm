; Putting the field program's variables and the world map's direct page aside, and back.

; @routine EE:908C WorldKeepFieldState
; WHAT IT DOES: Puts the field program's variables aside, so that the world map can use their
; place.
; HOW: Copies the $06E0 bytes from $0520 on to $7E:F120 with one block move.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE908C, $EE9086)
WorldKeepFieldState:
    phb
    php
    rep #$30
    ldx.w #$0520
    ldy.w #$F120
    lda.w #$06DF
    mvn $7E,$00
    plp
    plb
    rts

; @routine EE:909F WorldFieldStateBack
; WHAT IT DOES: Brings back the field program's variables when the world map is left.
; HOW: Copies the $06E0 bytes at $7E:F120 to $0520 and on with one block move. The world map's
; direct page copy at $0A00 is overwritten by it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE909F, $EE9099)
WorldFieldStateBack:
    phb
    php
    rep #$30
    ldx.w #$F120
    ldy.w #$0520
    lda.w #$06DF
    mvn $00,$7E
    plp
    plb
    rts

; @routine EE:90B2 WorldKeepDirectPage
; WHAT IT DOES: Puts the world map's direct page aside before a battle, which uses the same page.
; HOW: Copies $0000 to $00FF to $0A00, a word at a time, in rows of 16 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE90B2, $EE90AC)
WorldKeepDirectPage:
    php
    phb
    sep #$30
    lda.b #$00
    pha
    plb
    rep #$21
    lda.w #$0000
.L1:
    tax
    lda.w world_direct_page,x
    sta.w world_direct_page_kept,x
    lda.w world_direct_page+2,x
    sta.w world_direct_page_kept+2,x
    lda.w world_pad_held,x
    sta.w world_direct_page_kept+4,x
    lda.w world_buttons_held,x
    sta.w world_direct_page_kept+6,x
    lda.w world_buttons_new,x
    sta.w world_direct_page_kept+8,x
    lda.w world_buttons_repeating,x
    sta.w world_direct_page_kept+10,x
    lda.w world_buttons_before,x
    sta.w world_direct_page_kept+12,x
    lda.w menu_sprite_place,x
    sta.w world_direct_page_kept+14,x
    txa
    adc.w #$0010
    cmp.w #$0100
    bne .L1
    plb
    plp
    rts

; @routine EE:90FC WorldDirectPageBack
; WHAT IT DOES: Brings back the world map's direct page after a battle, so that the map goes on
; where it was.
; HOW: Copies $0A00 to $0AFF to $0000, a word at a time, in rows of 16 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($EE90FC, $EE90F6)
WorldDirectPageBack:
    php
    phb
    sep #$30
    lda.b #$00
    pha
    plb
    rep #$21
    lda.w #$0000
.L1:
    tax
    lda.w world_direct_page_kept,x
    sta.w world_direct_page,x
    lda.w world_direct_page_kept+2,x
    sta.w world_direct_page+2,x
    lda.w world_direct_page_kept+4,x
    sta.w world_pad_held,x
    lda.w world_direct_page_kept+6,x
    sta.w world_buttons_held,x
    lda.w world_direct_page_kept+8,x
    sta.w world_buttons_new,x
    lda.w world_direct_page_kept+10,x
    sta.w world_buttons_repeating,x
    lda.w world_direct_page_kept+12,x
    sta.w world_buttons_before,x
    lda.w world_direct_page_kept+14,x
    sta.w menu_sprite_place,x
    txa
    adc.w #$0010
    cmp.w #$0100
    bne .L1
    plb
    plp
    rts
