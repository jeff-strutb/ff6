; The menu's sounds.

; @routine C3:0EA3 MenuSoundHand
; WHAT IT DOES: The sound of the hand moving, unless it is the sound that was asked for last.
; HOW: $AE keeps that number, so that one frame's moves sound once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EA3, $C30F0E)
MenuSoundHand:
    lda.b menu_sound_this_frame
    cmp.b #$21
    beq MenuSoundNone

; @routine C3:0EA9 MenuSoundHandAlways
; WHAT IT DOES: The sound of the hand moving, whatever sounded last.
; HOW: The number goes to $AE and to the sound program's port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EA9, $C30F14)
MenuSoundHandAlways:
    lda.b #$21
    sta.b menu_sound_this_frame
    sta.l APUIO0

; @routine C3:0EB1 MenuSoundNone
; WHAT IT DOES: Nothing: the end of the two routines above.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EB1, $C30F1C)
MenuSoundNone:
    rts

; @routine C3:0EB2 MenuSoundChosen
; WHAT IT DOES: The sound of a choice being taken.
; HOW: Number $20 to the sound program's port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EB2, $C30F1D)
MenuSoundChosen:
    lda.b #$20
    sta.l APUIO0
    rts

; @routine C3:0EB9 MenuSoundEquip
; WHAT IT DOES: System sound $23, used by two steps of the menu only.
; HOW: Number $23 to the sound program's port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EB9, $C30F24)
MenuSoundEquip:
    lda.b #$23
    sta.l APUIO0
    rts

; @routine C3:0EC0 MenuSoundWrong
; WHAT IT DOES: The sound of a choice that cannot be taken.
; HOW: Number $22 to the sound program's port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EC0, $C30F2B)
MenuSoundWrong:
    lda.b #$22
    sta.l APUIO0
    rts

; @routine C3:0EC7 MenuSound24
; WHAT IT DOES: System sound $24, used by one step of the menu only.
; HOW: Number $24 to the sound program's port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30EC7, $C30F32)
MenuSound24:
    lda.b #$24
    sta.l APUIO0
    rts

; @routine C3:0ECE MenuEffectBF
; WHAT IT DOES: Sound effect $BF, which the shop asks for.
; HOW: Sets the number and goes on.
; WAITS: as the sound program's entry does.
; Entry: nothing. Exit: nothing.
    %at($C30ECE, $C30F39)
MenuEffectBF:
    lda.b #$BF

; @routine C3:0ED0 MenuEffect
; WHAT IT DOES: Plays a sound effect in the middle.
; HOW: Order $18 with the number and the balance $80, by the sound program's far entry.
; WAITS: as the sound program's entry does.
; Entry: A is the effect. Exit: nothing.
    %at($C30ED0, $C30F3B)
MenuEffect:
    sta.l bank0(sound_operand_1)
    lda.b #$18
    sta.l bank0(sound_command)
    lda.b #$80
    sta.l bank0(sound_operand_2)
    jsl SoundDoorRequest
    rts

; @routine C3:0EE5 MenuEffectC5
; WHAT IT DOES: Sound effect $C5, for things used on the party in the menu.
; HOW: Sets the number and goes on.
; WAITS: as the sound program's entry does.
; Entry: nothing. Exit: nothing.
    %at($C30EE5, $C30F50)
MenuEffectC5:
    lda.b #$C5
    bra MenuEffect
