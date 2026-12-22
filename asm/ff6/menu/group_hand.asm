; The hand on the group screen: its layouts for the upper part and for one, two or more groups.

; @routine C3:73DB MenuGroupsHandDown
; WHAT IT DOES: Puts the hand on the groups when it comes down from the upper part.
; HOW: Loads the layout for the number of groups, then the column: no further than the last one
; for one or two groups, by a table for three.
; WAITS: for the part of a line outside the picture.
; Entry: the old column at $4D. Exit: A's high byte as the hand's routine leaves it.
    %at($C373DB, $C37B6F)
MenuGroupsHandDown:
    lda.b menu_hand_column
    sta.b menu_member_row_kept
    lda.w menu_operand
    and.b #$7F
    cmp.b #$01
    beq .L1
    cmp.b #$02
    beq .L3
    jsr.w MenuGroupsLayoutThree
    jsr.w MenuGroupsColumnDown
    jmp.w MenuGroupsPlaceThree
.L1:
    jsr.w MenuGroupsLayoutOne
    lda.b menu_member_row_kept
    cmp.b #$01
    bcc .L2
    lda.b #$01
.L2:
    sta.b menu_hand_column
    jmp.w MenuGroupsPlaceOne
.L3:
    jsr.w MenuGroupsLayoutTwo
    lda.b menu_member_row_kept
    cmp.b #$03
    bcc .L4
    lda.b #$03
.L4:
    sta.b menu_hand_column
    jmp.w MenuGroupsPlaceTwo

; @routine C3:7415 MenuGroupsHandMove
; WHAT IT DOES: Moves the hand inside the part it is in.
; HOW: $4A is 0 in the upper part; among the groups the number of them picks the places.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: A's high byte as the hand's routine leaves it.
    %at($C37415, $C37BA9)
MenuGroupsHandMove:
    lda.b menu_list_first_row
    beq .L3
    lda.w menu_operand
    and.b #$7F
    cmp.b #$01
    beq .L2
    cmp.b #$02
    beq .L1
    jmp.w MenuGroupsMoveThree
.L1:
    jmp.w MenuGroupsMoveTwo
.L2:
    jmp.w MenuGroupsMoveOne
.L3:
    jmp.w MenuGroupsMoveUpper

; @routine C3:7432 MenuGroupsColumnDown
; WHAT IT DOES: Finds the column among three groups that lies under a column of the upper part.
; HOW: Eight pairs at C3:7466.
; WAITS: no.
; Entry: the column at $5E. Exit: nothing; the new one is at $4D.
    %at($C37432, $C37BC6)
MenuGroupsColumnDown:
    lda.b menu_member_row_kept
    ldx.b zero_word
.L1:
    cmp.l group_columns_down,x
    beq .L2
    inx
    inx
    cpx.w #$0010
    bne .L1
    rts
.L2:
    inx
    lda.l group_columns_down,x
    sta.b menu_hand_column
    rts

; @routine C3:744C MenuGroupsColumnUp
; WHAT IT DOES: Finds the column of the upper part that lies over a column of the groups.
; HOW: Six pairs at C3:7476.
; WAITS: no.
; Entry: the column at $5E. Exit: nothing; the new one is at $4D.
    %at($C3744C, $C37BE0)
MenuGroupsColumnUp:
    lda.b menu_member_row_kept
    ldx.b zero_word
.L1:
    cmp.l group_columns_up,x
    beq .L2
    inx
    inx
    cpx.w #$000C
    bne .L1
    rts
.L2:
    inx
    lda.l group_columns_up,x
    sta.b menu_hand_column
    rts

; @routine C3:7482 MenuGroupsLayoutUpper
; WHAT IT DOES: Loads the hand's layout for the characters in no group: eight columns, two rows.
; HOW: Layout in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37482, $C37C16)
MenuGroupsLayoutUpper:
    ldy.w #ver($74BE,$7C52)
    jmp.w MenuHandLayoutHere

; @routine C3:7488 MenuGroupsMoveUpper
; WHAT IT DOES: Moves the hand among the characters in no group.
; HOW: Moves, then finds the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: as MenuGroupsPlaceUpper.
    %at($C37488, $C37C1C)
MenuGroupsMoveUpper:
    jsr.w MenuHandMove

; @routine C3:748B MenuGroupsPlaceUpper
; WHAT IT DOES: Finds where the hand is drawn among the characters in no group.
; HOW: The places are counted along the rows.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
    %at($C3748B, $C37C1F)
MenuGroupsPlaceUpper:
    ldy.w #ver($74C3,$7C57)
    jmp.w MenuHandPlaceAcrossFirst

; @routine C3:7491 MenuGroupsLayoutOne
; WHAT IT DOES: Loads the hand's layout for one group: two columns, two rows.
; HOW: Layout in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37491, $C37C25)
MenuGroupsLayoutOne:
    ldy.w #ver($74E3,$7C77)
    jmp.w MenuHandLayoutHere

; @routine C3:7497 MenuGroupsMoveOne
; WHAT IT DOES: Moves the hand in one group.
; HOW: Moves, then finds the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: as MenuGroupsPlaceOne.
    %at($C37497, $C37C2B)
MenuGroupsMoveOne:
    jsr.w MenuHandMove

; @routine C3:749A MenuGroupsPlaceOne
; WHAT IT DOES: Finds where the hand is drawn in one group.
; HOW: The places are counted down the columns, so that each group has four in a row.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
    %at($C3749A, $C37C2E)
MenuGroupsPlaceOne:
    ldy.w #ver($74E8,$7C7C)
    jmp.w MenuHandPlaceDownFirst

; @routine C3:74A0 MenuGroupsLayoutTwo
; WHAT IT DOES: Loads the hand's layout for two groups: four columns, two rows.
; HOW: Layout in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C374A0, $C37C34)
MenuGroupsLayoutTwo:
    ldy.w #ver($74F0,$7C84)
    jmp.w MenuHandLayoutHere

; @routine C3:74A6 MenuGroupsMoveTwo
; WHAT IT DOES: Moves the hand in two groups.
; HOW: Moves, then finds the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: as MenuGroupsPlaceTwo.
    %at($C374A6, $C37C3A)
MenuGroupsMoveTwo:
    jsr.w MenuHandMove

; @routine C3:74A9 MenuGroupsPlaceTwo
; WHAT IT DOES: Finds where the hand is drawn in two groups.
; HOW: The places are counted down the columns.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
    %at($C374A9, $C37C3D)
MenuGroupsPlaceTwo:
    ldy.w #ver($74F5,$7C89)
    jmp.w MenuHandPlaceDownFirst

; @routine C3:74AF MenuGroupsLayoutThree
; WHAT IT DOES: Loads the hand's layout for three groups: six columns, two rows.
; HOW: Layout in this bank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C374AF, $C37C43)
MenuGroupsLayoutThree:
    ldy.w #ver($7505,$7C99)
    jmp.w MenuHandLayoutHere

; @routine C3:74B5 MenuGroupsMoveThree
; WHAT IT DOES: Moves the hand in three groups.
; HOW: Moves, then finds the place.
; WAITS: for the part of a line outside the picture.
; Entry: buttons at $0B. Exit: as MenuGroupsPlaceThree.
    %at($C374B5, $C37C49)
MenuGroupsMoveThree:
    jsr.w MenuHandMove

; @routine C3:74B8 MenuGroupsPlaceThree
; WHAT IT DOES: Finds where the hand is drawn in three groups.
; HOW: The places are counted down the columns.
; WAITS: for the part of a line outside the picture.
; Entry: nothing. Exit: A's high byte as the hand's routine leaves it.
    %at($C374B8, $C37C4C)
MenuGroupsPlaceThree:
    ldy.w #ver($750A,$7C9E)
    jmp.w MenuHandPlaceDownFirst
