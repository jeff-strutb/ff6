; Where the hand may stand in the settings menus: how many places, and where each is.

; @routine C3:36FF MenuGogoHandLayout
; WHAT IT DOES: Lays out the hand for the four commands on the status screen of the character
; who may choose his own, Gogo.
; HOW: Hands the layout at C3:370E to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C336FF, $C337C7)
MenuGogoHandLayout:
    ldy.w #ver($370E,$37D6)
    jmp.w MenuHandLayoutHere

; @routine C3:3705 MenuGogoHandMove
; WHAT IT DOES: Moves the hand among Gogo's four commands by the buttons and places it.
; HOW: The common move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33705, $C337CD)
MenuGogoHandMove:
    jsr.w MenuHandMove

; @routine C3:3708 MenuGogoHandPlace
; WHAT IT DOES: Places the hand at one of Gogo's four commands.
; HOW: Hands the places at C3:3713 to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33708, $C337D0)
MenuGogoHandPlace:
    ldy.w #ver($3713,$37DB)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:3858 MenuConfigHandLayout
; WHAT IT DOES: Lays out the hand for the first page of the settings.
; HOW: Hands the layout at C3:3867, nine rows and in the Japanese version ten, to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33858, $C33927)
MenuConfigHandLayout:
    ldy.w #ver($3867,$3936)
    jmp.w MenuHandLayoutHere

; @routine C3:385E MenuConfigHandMove
; WHAT IT DOES: Moves the hand on the first page of the settings by the buttons and places it.
; HOW: The common move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3385E, $C3392D)
MenuConfigHandMove:
    jsr.w MenuHandMove

; @routine C3:3861 MenuConfigHandPlace
; WHAT IT DOES: Places the hand on the first page of the settings.
; HOW: Hands the places at C3:386C to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33861, $C33930)
MenuConfigHandPlace:
    ldy.w #ver($386C,$393B)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:387E MenuConfigTwoHandLayout
; WHAT IT DOES: Lays out the hand for the second page of the settings.
; HOW: Hands the layout at C3:388D, six rows, to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3387E, $C3394F)
MenuConfigTwoHandLayout:
    ldy.w #ver($388D,$395E)
    jmp.w MenuHandLayoutHere

; @routine C3:3884 MenuConfigTwoHandMove
; WHAT IT DOES: Moves the hand on the second page of the settings by the buttons and places it.
; HOW: The common move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33884, $C33955)
MenuConfigTwoHandMove:
    jsr.w MenuHandMove

; @routine C3:3887 MenuConfigTwoHandPlace
; WHAT IT DOES: Places the hand on the second page of the settings.
; HOW: Hands the places at C3:3892 to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C33887, $C33958)
MenuConfigTwoHandPlace:
    ldy.w #ver($3892,$3963)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:45B6 MenuArrangeHandLayout
; WHAT IT DOES: Lays out the hand for choosing a member on the screen that arranges commands.
; HOW: Hands the layout at C3:45C5, five rows, to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345B6, $C34697)
MenuArrangeHandLayout:
    ldy.w #ver($45C5,$46A6)
    jmp.w MenuHandLayoutHere

; @routine C3:45BC MenuArrangeHandMove
; WHAT IT DOES: Moves the hand among the members and the heading by the buttons and places it.
; HOW: The common move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345BC, $C3469D)
MenuArrangeHandMove:
    jsr.w MenuHandMove

; @routine C3:45BF MenuArrangeHandPlace
; WHAT IT DOES: Places the hand at a member, or at the heading, which is the fifth place.
; HOW: Hands the places at C3:45CA to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345BF, $C346A0)
MenuArrangeHandPlace:
    ldy.w #ver($45CA,$46AB)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:45D4 MenuArrangeCommandHandLayout
; WHAT IT DOES: Lays out the hand for one member's four commands, which stand in a cross.
; HOW: Hands the layout at C3:464A to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345D4, $C346B5)
MenuArrangeCommandHandLayout:
    ldy.w #ver($464A,$472B)
    jmp.w MenuHandLayoutHere

; @routine C3:45DA MenuArrangeCommandHandPlace
; WHAT IT DOES: Places the hand at a command of the member at $64.
; HOW: Jump table of the four members.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345DA, $C346BB)
MenuArrangeCommandHandPlace:
    tdc
    lda.b menu_number_kept
    asl a
    tax
    jmp.w (MenuArrangeHandPlaceTable,x)

; @routine C3:45EA MenuArrangeCommandHandFirst
; WHAT IT DOES: Places the hand at a command of the first member.
; HOW: Hands the four places at C3:464F to the common routine: up, left, right, down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345EA, $C346CB)
MenuArrangeCommandHandFirst:
    ldy.w #ver($464F,$4730)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:45F0 MenuArrangeCommandHandSecond
; WHAT IT DOES: Places the hand at a command of the second member.
; HOW: The same with the places at C3:4657.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345F0, $C346D1)
MenuArrangeCommandHandSecond:
    ldy.w #ver($4657,$4738)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:45F6 MenuArrangeCommandHandThird
; WHAT IT DOES: Places the hand at a command of the third member.
; HOW: The same with the places at C3:465F.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345F6, $C346D7)
MenuArrangeCommandHandThird:
    ldy.w #ver($465F,$4740)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:45FC MenuArrangeCommandHandFourth
; WHAT IT DOES: Places the hand at a command of the fourth member.
; HOW: The same with the places at C3:4667.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C345FC, $C346DD)
MenuArrangeCommandHandFourth:
    ldy.w #ver($4667,$4748)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:4602 MenuArrangeCommandHandMove
; WHAT IT DOES: Moves the hand in the cross of the four commands of the member at $64 and places it.
; HOW: The move by direction, then a jump table of the four members.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34602, $C346E3)
MenuArrangeCommandHandMove:
    jsr.w MenuArrangeCommandHandDirection
    tdc
    lda.b menu_number_kept
    asl a
    tax
    jmp.w (MenuArrangeHandMoveTable,x)

; @routine C3:4615 MenuArrangeCommandHandDirection
; WHAT IT DOES: Puts the hand at the command that lies in the direction pressed: up is place 0,
; left 1, right 2, down 3.
; HOW: Tries up, down, left, right in turn; with two pressed the later one holds. The sound is
; asked for even when the hand stood there already.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34615, $C346F6)
MenuArrangeCommandHandDirection:
    stz.b menu_hand_column
    lda.b menu_buttons_repeating+1
    bit.b #$08
    beq .L1
    stz.b menu_hand_row
    jsr.w MenuSoundHand
.L1:
    lda.b menu_buttons_repeating+1
    bit.b #$04
    beq .L2
    lda.b #$03
    sta.b menu_hand_row
    jsr.w MenuSoundHand
.L2:
    lda.b menu_buttons_repeating+1
    bit.b #$02
    beq .L3
    lda.b #$01
    sta.b menu_hand_row
    jsr.w MenuSoundHand
.L3:
    lda.b menu_buttons_repeating+1
    bit.b #$01
    beq .L4
    lda.b #$02
    sta.b menu_hand_row
    jsr.w MenuSoundHand
.L4:
    rts

; @routine C3:48D7 MenuPadHandLayout
; WHAT IT DOES: Lays out the hand for the screen that gives each member a controller.
; HOW: Hands the layout at C3:48E6, four rows, to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C348D7, $C34A0C)
MenuPadHandLayout:
    ldy.w #ver($48E6,$4A1B)
    jmp.w MenuHandLayoutHere

; @routine C3:48DD MenuPadHandMove
; WHAT IT DOES: Moves the hand on the controller screen by the buttons and places it.
; HOW: The common move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C348DD, $C34A12)
MenuPadHandMove:
    jsr.w MenuHandMove

; @routine C3:48E0 MenuPadHandPlace
; WHAT IT DOES: Places the hand at a member on the controller screen.
; HOW: Hands the places at C3:48EB to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C348E0, $C34A15)
MenuPadHandPlace:
    ldy.w #ver($48EB,$4A20)
    jmp.w MenuHandPlaceAcrossFirst

if !JP
; @routine_jp C3:4AD4 MenuButtonsHandLayout
; WHAT IT DOES: Lays out the hand for the screen that gives the buttons their work.
; HOW: Hands the layout at C3:4AE3, seven rows, to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34AD4, $C34AD4)
MenuButtonsHandLayout:
    ldy.w #$4AE3
    jmp.w MenuHandLayoutHere
endif

if !JP
; @routine_jp C3:4ADA MenuButtonsHandMove
; WHAT IT DOES: Moves the hand on the button screen and places it.
; HOW: The common move, then on into the placing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34ADA, $C34ADA)
MenuButtonsHandMove:
    jsr.w MenuHandMove
endif

if !JP
; @routine_jp C3:4ADD MenuButtonsHandPlace
; WHAT IT DOES: Places the hand on the button screen.
; HOW: Hands the places at C3:4AE8 to the common routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C34ADD, $C34ADD)
MenuButtonsHandPlace:
    ldy.w #$4AE8
    jmp.w MenuHandPlaceAcrossFirst
endif

; The jump table of MenuArrangeCommandHandPlace.
    %at($C345E2, $C346C3)
MenuArrangeHandPlaceTable:
    dw lo16(MenuArrangeCommandHandFirst)
    dw lo16(MenuArrangeCommandHandSecond)
    dw lo16(MenuArrangeCommandHandThird)
    dw lo16(MenuArrangeCommandHandFourth)

; The jump table of MenuArrangeCommandHandMove.
    %at($C3460D, $C346EE)
MenuArrangeHandMoveTable:
    dw lo16(MenuArrangeCommandHandFirst)
    dw lo16(MenuArrangeCommandHandSecond)
    dw lo16(MenuArrangeCommandHandThird)
    dw lo16(MenuArrangeCommandHandFourth)
