; The cartridge RAM's mark, and the values that a game starts with before one is loaded.

; @routine C3:7023 MenuCheckSaveMemory
; WHAT IT DOES: Says whether the cartridge RAM carries the game's mark, and clears it if not.
; HOW: The mark stands four times at $30:7FF8; one good one is enough.
; WAITS: no.
; Entry: nothing. Exit: carry set if the mark is there.
    %at($C37023, $C377B7)
MenuCheckSaveMemory:
    rep #$20
    lda.w #$E41B
    cmp.l save_memory_mark
    beq .L1
    cmp.l save_memory_mark+2
    beq .L1
    cmp.l save_memory_mark+4
    beq .L1
    cmp.l save_memory_mark+6
    beq .L1
    sep #$20
    jsr.w MenuClearSaveMemory
    clc
    rts
.L1:
    sep #$20
    sec
    rts

; @routine C3:704B MenuClearSaveMemory
; WHAT IT DOES: Clears all 8 KB of the cartridge RAM.
; HOW: Word by word from $30:6000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3704B, $C377DF)
MenuClearSaveMemory:
    phb
    lda.b #$30
    pha
    plb
    ldx.w #$0000
    rep #$20
.L1:
    stz.w saved_games,x
    inx
    inx
    stz.w saved_games,x
    inx
    inx
    cpx.w #$2000
    bne .L1
    sep #$20
    plb
    rts

; @routine C3:7068 MenuForgetCursors
; WHAT IT DOES: Puts the cursor places that the menu remembers back to the beginning.
; HOW: Clears $022B to $0249; then the second byte of the four words from $0236 on, the row
; for each party member, becomes 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37068, $C377FC)
MenuForgetCursors:
    ldx.w #$0000
.L1:
    stz.w menu_main_hand_place,x
    inx
    cpx.w #$001F
    bne .L1
    lda.b #$01
    sta.w menu_member_hand_place+1
    sta.w menu_member_hand_place+3
    sta.w menu_member_hand_place+5
    sta.w menu_member_hand_place+7
    rts

; @routine C3:7083 MenuMarkSaveMemory
; WHAT IT DOES: Marks the cartridge RAM as written by the game.
; HOW: The word $E41B four times at $30:7FF8.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C37083, $C37817)
MenuMarkSaveMemory:
    rep #$20
    lda.w #$E41B
    sta.l save_memory_mark
    sta.l save_memory_mark+2
    sta.l save_memory_mark+4
    sta.l save_memory_mark+6
    sep #$20
    rts

; @routine C3:709B MenuStartingValues
; WHAT IT DOES: Gives settings, gold, steps, play time and the count of saves the values that a
; new game begins with.
; HOW: Text is white, the buttons at $1D50 are laid out 1 2 3 4 5 6 0 6 (one half byte each),
; settings byte $1D4D is $2A, gold and steps are 0, and the window colours come from ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3709B, $C3782F)
MenuStartingValues:
    jsr.w MenuForgetCursors
    ldy.w #$7FFF
    sty.w text_colour_chosen
    lda.b #$12
    sta.w config_button_layout
    lda.b #$34
    sta.w config_button_layout+1
    lda.b #$56
    sta.w config_button_layout+2
    lda.b #$06
    sta.w config_button_layout+3
    lda.b #$2A
    sta.w config_battle
    tdc
    tay
    sty.w times_saved
    stz.w config_other
    stz.w config_display
    stz.w second_pad_members
    sty.w saved_play_time
    stz.w saved_play_seconds
    sty.w party_money
    stz.w party_money+2
    sty.w party_steps
    stz.w party_steps+2
    sty.w play_time_hours
    sty.w play_time_seconds
    jsr.w MenuWindowColoursFromRom
    rts
