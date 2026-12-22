; The hand on the screens for equipment and relics: how each set of choices lies, and its moves.

; @routine C3:8E50 MenuEquipOptionsHandLayout
; WHAT IT DOES: Takes the hand layout of the equipment screen's four options.
; HOW: Four side by side; hands its place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38E50, $C395C5)
MenuEquipOptionsHandLayout:
    ldy.w #ver($8E5F,$95D4)
    jmp.w MenuHandLayoutHere

; @routine C3:8E56 MenuEquipOptionsHandMove
; WHAT IT DOES: Moves the hand among the equipment screen's four options, as the player presses.
; HOW: Works the pad, then puts the hand where it now belongs.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C38E56, $C395CB)
MenuEquipOptionsHandMove:
    jsr.w MenuHandMove

; @routine C3:8E59 MenuEquipOptionsHandPlace
; WHAT IT DOES: Puts the hand beside the chosen one of the four options.
; HOW: Hands the list of places on.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C38E59, $C395CE)
MenuEquipOptionsHandPlace:
    ldy.w #ver($8E64,$95D9)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:8E6C MenuEquipSlotsHandLayout
; WHAT IT DOES: Takes the hand layout of the four places for equipment: two hands, head and body.
; HOW: Four one below the other; hands its place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38E6C, $C395E1)
MenuEquipSlotsHandLayout:
    ldy.w #ver($8E7B,$95F0)
    jmp.w MenuHandLayoutHere

; @routine C3:8E72 MenuEquipSlotsHandMove
; WHAT IT DOES: Moves the hand among the four places for equipment, as the player presses.
; HOW: Works the pad, then puts the hand where it now belongs.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C38E72, $C395E7)
MenuEquipSlotsHandMove:
    jsr.w MenuHandMove

; @routine C3:8E75 MenuEquipSlotsHandPlace
; WHAT IT DOES: Puts the hand beside the chosen one of the four places for equipment.
; HOW: Hands the list of places on.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the common routine leaves it.
    %at($C38E75, $C395EA)
MenuEquipSlotsHandPlace:
    ldy.w #ver($8E80,$95F5)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:8E88 MenuGearListLongHandLayout
; WHAT IT DOES: Takes the hand layout of the list of things to put on, for a list that scrolls.
; HOW: Nine rows; hands its place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38E88, $C395FD)
MenuGearListLongHandLayout:
    ldy.w #ver($8EA6,$961B)
    jmp.w MenuHandLayoutHere

; @routine C3:8E8E MenuGearListLongHandMove
; WHAT IT DOES: Moves the hand in a list of things to put on that scrolls, as the player presses.
; HOW: Works the pad for a scrolling list, then puts the hand where it now belongs.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C38E8E, $C39603)
MenuGearListLongHandMove:
    jsr.w MenuListCursorMove

; @routine C3:8E91 MenuGearListLongHandPlace
; WHAT IT DOES: Puts the hand beside the chosen row of a list of things to put on that scrolls.
; HOW: Hands the list of places on.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C38E91, $C39606)
MenuGearListLongHandPlace:
    ldy.w #ver($8EAB,$9620)
    jmp.w MenuHandPlaceInList

; @routine C3:8E97 MenuGearListShortHandLayout
; WHAT IT DOES: Takes the hand layout of the list of things to put on, for a list that fits.
; HOW: The same as for the long list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38E97, $C3960C)
MenuGearListShortHandLayout:
    ldy.w #ver($8EA6,$961B)
    jmp.w MenuHandLayoutHere

; @routine C3:8E9D MenuGearListShortHandMove
; WHAT IT DOES: Moves the hand in a list of things to put on that fits, as the player presses.
; HOW: Works the pad, then puts the hand where it now belongs.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C38E9D, $C39612)
MenuGearListShortHandMove:
    jsr.w MenuHandMove

; @routine C3:8EA0 MenuGearListShortHandPlace
; WHAT IT DOES: Puts the hand beside the chosen row of a list of things to put on that fits.
; HOW: Hands the list of places on.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C38EA0, $C39615)
MenuGearListShortHandPlace:
    ldy.w #ver($8EAB,$9620)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:8EBD MenuRelicOptionsHandLayout
; WHAT IT DOES: Takes the hand layout of the relic screen's two options.
; HOW: Two side by side; hands its place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38EBD, $C39632)
MenuRelicOptionsHandLayout:
    ldy.w #ver($8ECC,$9641)
    jmp.w MenuHandLayoutHere

; @routine C3:8EC3 MenuRelicOptionsHandMove
; WHAT IT DOES: Moves the hand between the relic screen's two options, as the player presses.
; HOW: Works the pad, then puts the hand where it now belongs.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C38EC3, $C39638)
MenuRelicOptionsHandMove:
    jsr.w MenuHandMove

; @routine C3:8EC6 MenuRelicOptionsHandPlace
; WHAT IT DOES: Puts the hand beside the chosen one of the relic screen's two options.
; HOW: Hands the list of places on.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: nothing.
    %at($C38EC6, $C3963B)
MenuRelicOptionsHandPlace:
    ldy.w #ver($8ED1,$9646)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:8ED5 MenuRelicSlotsHandLayout
; WHAT IT DOES: Takes the hand layout of the two places for relics.
; HOW: One below the other; hands its place in ROM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C38ED5, $C3964A)
MenuRelicSlotsHandLayout:
    ldy.w #ver($8EE4,$9659)
    jmp.w MenuHandLayoutHere

; @routine C3:8EDB MenuRelicSlotsHandMove
; WHAT IT DOES: Moves the hand between the two places for relics, as the player presses.
; HOW: Works the pad, then puts the hand where it now belongs.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C38EDB, $C39650)
MenuRelicSlotsHandMove:
    jsr.w MenuHandMove

; @routine C3:8EDE MenuRelicSlotsHandPlace
; WHAT IT DOES: Puts the hand beside the chosen one of the two places for relics.
; HOW: Hands the list of places on.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the common routine leaves it.
    %at($C38EDE, $C39653)
MenuRelicSlotsHandPlace:
    ldy.w #ver($8EE9,$965E)
    jmp.w MenuHandPlaceAcrossFirst
