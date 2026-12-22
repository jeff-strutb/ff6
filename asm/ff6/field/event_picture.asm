; Event commands for things drawn over the map: a picture, a shape of light, spare sprites.

; @routine C0:B130 EventHideSpareSprites
; WHAT IT DOES: Event command $A2: takes away the four sprites that follow the map outside of
; any object.
; HOW: Clears their tile numbers; a sprite with tile 0 is not drawn.
; WAITS: no.
; Entry: nothing. Exit: what the event loop hands back.
    %at($C0B130, $C0B065)
EventHideSpareSprites:
    jsr.w MapHideOverlaySprites
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B394 EventChoosePicture
; WHAT IT DOES: Event command $E7: chooses the picture of a character that the next map brings.
; HOW: Leaves its number at $0795, where the loading of the map looks for it.
; WAITS: no.
; Entry: acc goes on; the picture in $EB. Exit: what the event loop hands back.
    %at($C0B394, $C0B2C9)
EventChoosePicture:
    lda.b event_parameters
    sta.w portrait_number
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:BA09 EventLightOff
; WHAT IT DOES: Event command $A6: takes away the shape of light around an object.
; HOW: Clears the flag for it and wipes the window table that drew it.
; WAITS: no.
; Entry: acc goes on. Exit: what the event loop hands back.
    %at($C0BA09, $C0B93E)
EventLightOff:
    stz.w beam_on
    jsr.w FieldLightClear
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:BA14 EventLightOn
; WHAT IT DOES: Event command $A7: has a turning shape of light drawn around an object.
; HOW: Sets the flag for it and notes the object's offset, its number times 41 by the
; hardware multiplier.
; WAITS: no.
; Entry: acc goes on; the object in $EB. Exit: what the event loop hands back.
    %at($C0BA14, $C0B949)
EventLightOn:
    lda.b #$01
    sta.w beam_on
    lda.b event_parameters
    sta.w WRMPYA
    lda.b #$29
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.w RDMPYL
    stx.w beam_object
    lda.b #$02
    jmp.w EventNextCommand
