; The description of an item or spell, written a letter a frame by a task.

; @routine C3:A796 MenuDescriptionWipe
; WHAT IT DOES: Wipes the picture the description is drawn into.
; HOW: $700 bytes of zeros at $7E:A271, 32 words in a turn of the original's loop.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A796, $C3B0D9)
MenuDescriptionWipe:
    phb
    lda.b #$7E
    pha
    plb
    tdc
    tax
    rep #$20
.L1:
    stz.w menu_letter_strip,x
    stz.w menu_letter_strip+2,x
    stz.w menu_letter_strip+4,x
    stz.w menu_letter_strip+6,x
    stz.w menu_letter_strip+8,x
    stz.w menu_letter_strip+10,x
    stz.w menu_letter_strip+12,x
    stz.w menu_letter_strip+14,x
    stz.w menu_letter_strip+16,x
    stz.w menu_letter_strip+18,x
    stz.w menu_letter_strip+20,x
    stz.w menu_letter_strip+22,x
    stz.w menu_letter_strip+24,x
    stz.w menu_letter_strip+26,x
    stz.w menu_letter_strip+28,x
    stz.w menu_letter_strip+30,x
    stz.w menu_letter_strip+32,x
    stz.w menu_letter_strip+34,x
    stz.w menu_letter_strip+36,x
    stz.w menu_letter_strip+38,x
    stz.w menu_letter_strip+40,x
    stz.w menu_letter_strip+42,x
    stz.w menu_letter_strip+44,x
    stz.w menu_letter_strip+46,x
    stz.w menu_letter_strip+48,x
    stz.w menu_letter_strip+50,x
    stz.w menu_letter_strip+52,x
    stz.w menu_letter_strip+54,x
    stz.w menu_letter_strip+56,x
    stz.w menu_letter_strip+58,x
    stz.w menu_letter_strip+60,x
    stz.w menu_letter_strip+62,x
    txa
    clc
    adc.w #$0040
    tax
    cpx.w #$0700
    bne .L1
    sep #$20
    plb
    rts

; @routine C3:A80E MenuDescriptionTask
; WHAT IT DOES: Task: the description under the list.
; HOW: Jump table of three states: wipe and begin, write, begin again without wiping.
; WAITS: no.
; Entry: A is twice the state. Exit: false ends the task.
    %at($C3A80E, $C3B151)
MenuDescriptionTask:
    tax
    jmp.w (MenuDescriptionStateTable,x)

; @routine C3:A818 MenuDescriptionBegin
; WHAT IT DOES: First state of the description: wipes the old one and begins.
; HOW: Goes on into the third state's part.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C3A818, $C3B15B)
MenuDescriptionBegin:
    jsr.w MenuDescriptionWipe

; @routine C3:A81B MenuDescriptionBeginAgain
; WHAT IT DOES: Third state of the description, after its end: writes it from the first letter again,
; over the same letters.
; HOW: The pen at $8D goes to the left edge, the task's letter count at $33CA and line at $344A to
; 0, and the second state follows in this same frame.
; WAITS: no.
; Entry: the task at $2D. Exit: as the second state.
    %at($C3A81B, $C3B15E)
MenuDescriptionBeginAgain:
    stz.b menu_letter_pen
    ldx.b menu_task_slot
    lda.b #$01
    sta.w menu_task_state,x
    tdc
    rep #$20
    sta.w menu_task_across,x
    sta.w menu_task_down,x
    sep #$20

; @routine C3:A82F MenuDescriptionWrite
; WHAT IT DOES: Second state of the description: writes one letter.
; HOW: The text is at $9EC9. 0 is its end: state 2 follows and bit 0 of $45 is set. 1 begins the
; second line, $380 bytes further on in the picture. After a letter the picture is made the second
; block to be sent. When the hand moves, state 0 follows, which wipes the text. At menu step $17
; the picture is wiped and the task ends.
; WAITS: no.
; Entry: the task at $2D. Exit: false ends the task, true keeps it.
    %at($C3A82F, $C3B172)
MenuDescriptionWrite:
    lda.b menu_step
    cmp.b #$17
    beq .L5
    lda.b menu_hands_shown
    and.b #$C0
    beq .L1
    lda.b menu_buttons_held
    and.b #$30
    bne .L6
.L1:
    lda.b menu_mode_flags
    bit.b #$20
    bne .L2
    lda.b menu_buttons_held+1
    and.b #$0F
    bne .L6
.L2:
    lda.b menu_mode_flags
    bit.b #$10
    bne .L6
    ldy.b menu_task_slot
    ldx.w menu_task_down,y
    stx.b menu_scratch_bank_2
    ldx.w menu_task_across,y
    lda.l menu_letter_text,x
    beq .L7
    cmp.b #$01
    bne .L3
    stz.b menu_letter_pen
    rep #$20
    lda.w #$0380
    sta.w menu_task_down,y
    sep #$20
    bra .L4
if !JP == 0
.L3:
    jsr.w MenuLetterNumber
else
.L3:
    jsr.w MenuLetterFind
endif
    phx
    jsr.w MenuLetterJoin
    plx
.L4:
    inx
    ldy.b menu_task_slot
    rep #$20
    txa
    sta.w menu_task_across,y
    sep #$20
    jsr.w MenuLetterStripAsk
    sec
    rts
.L5:
    jsr.w MenuDescriptionWipe
    jsr.w MenuLetterStripAsk
    clc
    rts
.L6:
    ldx.b menu_task_slot
    stz.w menu_task_state,x
    sec
    rts
.L7:
    lda.b #$01
    tsb.b menu_mode_flags
    ldx.b menu_task_slot
    lda.b #$02
    sta.w menu_task_state,x
    sec
    rts

if !JP
; @routine_jp C3:B1EC MenuLetterFind
; WHAT IT DOES: Finds which picture a letter of a Japanese description has.
; HOW: The codes $1C to $1F each pick another part of the letters' pictures, and the letter is the
; byte after them. All others are in the first part, by their own number.
; WAITS: no.
; Entry: A is the code, X its place in the text at $9EC9. Exit: A is the letter's number in its
; part, X the place of the last byte read, $EB where the part begins.
    %at($C3B1EC, $C3B1EC)
MenuLetterFind:
    cmp.b #$1C
    beq MenuLetterPartSecond
    cmp.b #$1D
    beq MenuLetterSecondSet
    cmp.b #$1E
    beq MenuLetterThirdSet
    cmp.b #$1F
    beq MenuLetterFourthSet
endif

; @routine C3:A8A9 MenuLetterNumber
; WHAT IT DOES: Turns a letter's code into its number among the small letters' pictures.
; HOW: Takes the first code off, $80 in the US version and $20 in the Japanese, and says that the
; pictures begin at 0.
; WAITS: no.
; Entry: the code. Exit: the number; $EB is 0.
    %at($C3A8A9, $C3B1FC)
MenuLetterNumber:
    sec
if !JP == 0
    sbc.b #$80
else
    sbc.b #$20
endif
    stz.b menu_scratch_address_2
    stz.b menu_scratch_address_2+1
if !JP
    bra MenuLetterSetEnd
endif

if !JP
; @routine_jp C3:B205 MenuLetterPartSecond
; WHAT IT DOES: Code $1C: the letter is in the part of the pictures at $1340.
; HOW: Sets $EB; the shared end reads the letter.
; WAITS: no.
; Entry: X is the code's place in the text. Exit: A is the letter, X its place.
    %at($C3B205, $C3B205)
MenuLetterPartSecond:
    ldy.w #$1340
    sty.b menu_scratch_address_2
    bra MenuLetterAfterMark
endif

; The jump table of MenuDescriptionTask.
    %at($C3A812, $C3B155)
MenuDescriptionStateTable:
    dw lo16(MenuDescriptionBegin)
    dw lo16(MenuDescriptionWrite)
    dw lo16(MenuDescriptionBeginAgain)
