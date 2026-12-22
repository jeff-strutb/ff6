; The hand on the skills screen and in its lists: how each is laid out, moved and drawn.

; @routine C3:4B50 MenuSkillsHandLayout
; WHAT IT DOES: Sets the hand up for the seven kinds of skills.
; HOW: One column of seven rows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34B50, $C35213)
MenuSkillsHandLayout:
    ldy.w #ver($4B6F,$5232)
    jmp.w MenuHandLayoutHere

; @routine C3:4B56 MenuSkillsHandMove
; WHAT IT DOES: Moves the hand among the kinds of skills by the pad.
; HOW: The common moving, then the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C34B56, $C35219)
MenuSkillsHandMove:
    jsr.w MenuHandMove

; @routine C3:4B59 MenuSkillsHandPlace
; WHAT IT DOES: Finds the hand's place on the screen and keeps its choice for this member.
; HOW: Column and row go to the member's pair at $0236.
; WAITS: for the part of a line outside the picture.
; Entry: the member at $28. Exit: nothing.
    %at($C34B59, $C3521C)
MenuSkillsHandPlace:
    ldy.w #ver($4B74,$5237)
    jsr.w MenuHandPlaceAcrossFirst
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    lda.b menu_hand_column
    sta.w menu_member_hand_place,x
    lda.b menu_hand_row
    sta.w menu_member_hand_place+1,x
    rts

; @routine C3:4B82 MenuMagicHandLayout
; WHAT IT DOES: Sets the hand up for the list of spells.
; HOW: Hands its layout to the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34B82, $C35245)
MenuMagicHandLayout:
    ldy.w #ver($4BA9,$526C)
    jmp.w MenuHandLayoutHere

; @routine C3:4B88 MenuMagicHandMove
; WHAT IT DOES: Moves the hand in the list of spells by the pad.
; HOW: The moving for lists that scroll, then the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C34B88, $C3524B)
MenuMagicHandMove:
    jsr.w MenuListCursorMove

; @routine C3:4B8B MenuMagicHandPlace
; WHAT IT DOES: Finds the hand's place in the list of spells and keeps it for this member.
; HOW: Column and row in the whole list go to the member's pair at $023E, the first row shown to
; his byte at $0246.
; WAITS: for the part of a line outside the picture.
; Entry: the member at $28. Exit: nothing.
    %at($C34B8B, $C3524E)
MenuMagicHandPlace:
    ldy.w #ver($4BAE,$5271)
    jsr.w MenuHandPlaceInList
    tdc
    lda.b menu_chosen_number
    asl a
    tax
    lda.b menu_hand_list_column
    sta.w menu_member_list_place,x
    lda.b menu_hand_list_row
    sta.w menu_member_list_place+1,x
    lda.b menu_chosen_number
    tax
    lda.b menu_list_first_row
    sta.w menu_member_list_first_row,x
    rts

; @routine C3:4BCE MenuEightHandLayout
; WHAT IT DOES: Sets the hand up for the lists of eight: SwdTech, Blitz and Dance.
; HOW: Hands their layout to the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34BCE, $C352A7)
MenuEightHandLayout:
    ldy.w #ver($4BDF,$52B8)
    jmp.w MenuHandLayoutHere

; @routine C3:4BD4 MenuEightHandMove
; WHAT IT DOES: Moves the hand in a list of eight by the pad.
; HOW: The common moving, then the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C34BD4, $C352AD)
MenuEightHandMove:
    jsr.w MenuHandMove

; @routine C3:4BD7 MenuEightHandPlace
; WHAT IT DOES: Finds the hand's place in a list of eight.
; HOW: Sets the pointer to the places itself, which the common part does once more.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the place search leaves it.
    %at($C34BD7, $C352B0)
MenuEightHandPlace:
    ldy.w #ver($4BE4,$52BD)
    sty.b menu_scratch_address_1
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:4BF4 MenuLoreHandLayout
; WHAT IT DOES: Sets the hand up for the list of lores; in the Japanese version for the espers too.
; HOW: Hands its layout to the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34BF4, $C352CD)
MenuLoreHandLayout:
    ldy.w #ver($4C03,$52DC)
    jmp.w MenuHandLayoutHere

; @routine C3:4BFA MenuLoreHandMove
; WHAT IT DOES: Moves the hand in the list of lores by the pad; Japanese: the espers too.
; HOW: The moving for lists that scroll, then the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C34BFA, $C352D3)
MenuLoreHandMove:
    jsr.w MenuListCursorMove

; @routine C3:4BFD MenuLoreHandPlace
; WHAT IT DOES: Finds the hand's place in the list of lores; Japanese: the espers too.
; HOW: The place search for lists that scroll.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the place search leaves it.
    %at($C34BFD, $C352D6)
MenuLoreHandPlace:
    ldy.w #ver($4C08,$52E1)
    jmp.w MenuHandPlaceInList

; @routine C3:4C18 MenuEsperHandLayout
; WHAT IT DOES: Sets the hand up for the list of espers. In the Japanese version, whose espers
; share the lores' layout, it is the rages' one.
; HOW: Hands its layout to the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34C18, $C35305)
MenuEsperHandLayout:
    ldy.w #ver($4C27,$5314)
    jmp.w MenuHandLayoutHere

; @routine C3:4C1E MenuEsperHandMove
; WHAT IT DOES: Moves the hand in the list of espers by the pad; Japanese: in the list of rages.
; HOW: The moving for lists that scroll, then the place. The Japanese version goes on into
; MenuRageHandPlace, which stands right behind it there.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C34C1E, $C3530B)
MenuEsperHandMove:
    jsr.w MenuListCursorMove

if !JP == 0
; @routine C3:4C21 MenuEsperHandPlace
; WHAT IT DOES: Finds the hand's place in the list of espers.
; HOW: The place search for lists that scroll.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the place search leaves it.
    %at($C34C21, $C34C21)
MenuEsperHandPlace:
    ldy.w #$4C2C
    jmp.w MenuHandPlaceInList
endif

if !JP == 0
; @routine C3:4C4C MenuRageHandLayout
; WHAT IT DOES: Sets the hand up for the list of rages.
; HOW: Hands its layout to the common part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34C4C, $C34C4C)
MenuRageHandLayout:
    ldy.w #$4C5B
    jmp.w MenuHandLayoutHere
endif

if !JP == 0
; @routine C3:4C52 MenuRageHandMove
; WHAT IT DOES: Moves the hand in the list of rages by the pad.
; HOW: The moving for lists that scroll, then the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: nothing.
    %at($C34C52, $C34C52)
MenuRageHandMove:
    jsr.w MenuListCursorMove
endif

; @routine C3:4C55 MenuRageHandPlace
; WHAT IT DOES: Finds the hand's place in the list of rages.
; HOW: The place search for lists that scroll.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: carry as the place search leaves it.
    %at($C34C55, $C3530E)
MenuRageHandPlace:
    ldy.w #ver($4C60,$5319)
    jmp.w MenuHandPlaceInList
