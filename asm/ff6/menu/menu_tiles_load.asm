; What each menu needs in video memory and in the palette before it is shown.

; @routine C3:6A66 MenuLoadColosseumMatch
; WHAT IT DOES: Loads the tiles and colours for the screen that shows a colosseum match: who fights
; and what monster comes.
; HOW: The routines for each part in turn, then the monster's picture by its number at $0206 and the
; background. Used by one menu step only.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36A66, $C371FA)
MenuLoadColosseumMatch:
    jsr.w MenuClearEmptyPortrait
    jsr.w MenuLoadLetters
    jsr.w MenuLoadTextColours
    jsr.w MenuPartyPortraitColours
    jsr.w MenuSendSpriteTiles
    jsr.w MenuLoadFigureColours
    jsr.w MenuLoadHandColours
    jsr.w MenuSendPortraits
    jsr.w MenuLoadFigures
    jsr.w MenuMonsterSend
    jmp.w MenuArenaBackdrop

; @routine C3:6A87 MenuLoadForMode
; WHAT IT DOES: Loads the tiles and colours the menu asked for will need.
; HOW: Jump table by the mode at $0200.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36A87, $C3721B)
MenuLoadForMode:
    tdc
    lda.w menu_request
    asl a
    tax
    jmp.w (MenuLoadModeTable,x)

; @routine C3:6AA4 MenuLoadModeSix
; WHAT IT DOES: Loads tiles and colours for mode 6.
; HOW: Letters and windows, colours, the menu's own sprites.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36AA4, $C37238)
MenuLoadModeSix:
    jsr.w MenuLoadLettersAndWindows
    jsr.w MenuLoadTextColours
    jsr.w MenuSendSpriteTiles
    jmp.w MenuLoadHandColours

; @routine C3:6AB0 MenuLoadModeParty
; WHAT IT DOES: Loads tiles and colours for the menus with characters to choose from: modes 4, 5, 8
; and 9.
; HOW: Everything, and the map figures of all characters.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36AB0, $C37244)
MenuLoadModeParty:
    jsr.w MenuClearEmptyPortrait
    jsr.w MenuLoadLetters
    jsr.w MenuLoadLettersAndWindows
    jsr.w MenuLoadTextColours
    jsr.w MenuPartyPortraitColours
    jsr.w MenuSendSpriteTiles
    jsr.w MenuLoadFigureColours
    jsr.w MenuLoadHandColours
    jsr.w MenuSendPortraits
    jmp.w MenuLoadFigures

; @routine C3:6ACE MenuLoadModeShop
; WHAT IT DOES: Loads tiles and colours for a shop, mode 3.
; HOW: Everything, and the map figures of the characters in two poses.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36ACE, $C37262)
MenuLoadModeShop:
    jsr.w MenuLoadLetters
    jsr.w MenuLoadLettersAndWindows
    jsr.w MenuLoadTextColours
    jsr.w MenuPartyPortraitColours
    jsr.w MenuSendSpriteTiles
    jsr.w MenuLoadFigureColours
    jsr.w MenuLoadHandColours
    jsr.w MenuSendPortraits
    jmp.w MenuLoadShopFigures

; @routine C3:6AE9 MenuLoadModeMain
; WHAT IT DOES: Loads tiles and colours for the main menu, the choice of a saved game and the
; colosseum: modes 0, 2 and 7.
; HOW: Everything, the map figures, and a second set of sprite colours.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36AE9, $C3727D)
MenuLoadModeMain:
    jsr.w MenuLoadLetters
    jsr.w MenuLoadLettersAndWindows
    jsr.w MenuLoadTextColours
    jsr.w MenuSendSpriteTiles
    jsr.w MenuSendPortraits
    jsr.w MenuPartyPortraitColours
    jsr.w MenuLoadFigures
    jsr.w MenuLoadHandColours
    jmp.w MenuLoadSecondSpriteColours

; @routine C3:6B04 MenuLoadModeName
; WHAT IT DOES: Loads tiles and colours for the naming of a character, mode 1.
; HOW: Letters and windows, colours, the menu's own sprites; the portrait is loaded by the step itself.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36B04, $C37298)
MenuLoadModeName:
    jsr.w MenuLoadLetters
    jsr.w MenuLoadLettersAndWindows
    jsr.w MenuLoadTextColours
    jsr.w MenuSendSpriteTiles
    jmp.w MenuLoadHandColours

; @routine C3:6B13 MenuLoadLetters
; WHAT IT DOES: Sends the letters for layer 3 to video memory, word address $6000.
; HOW: $800 words from C4:7FC0. Behind them the last word is written $400 times more: the count goes
; by one there and nothing new is read.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36B13, $C372A7)
MenuLoadLetters:
    rep #$20
    ldy.w #$6000
    sty.w VMADDL
    ldx.b zero_word
.L1:
    lda.l menu_letter_tiles,x
    sta.w VMDATAL
    inx
    inx
    cpx.w #$1000
    bne .L1
.L2:
    sta.w VMDATAL
    inx
    cpx.w #$1400
    bne .L2
    sep #$20
    rts

; @routine C3:6B37 MenuLoadLettersAndWindows
; WHAT IT DOES: Sends the letters for layers 1 and 2 to video memory at word address $5000, and the
; window patterns to $7800.
; HOW: These layers have 16 colours. First eight plain tiles, each half of one word eight times over;
; then the letters, each tile's eight words with eight words of 0 behind them.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36B37, $C372CB)
MenuLoadLettersAndWindows:
    ldy.w #$5000
    sty.w VMADDL
    rep #$20
    tdc
    tax
.L1:
    ldy.w #$0008
.L2:
    lda.l menu_plain_tile_rows,x
    sta.w VMDATAL
    dey
    bne .L2
    inx
    inx
    cpx.w #$0020
    bne .L1
    ldx.b zero_word
.L3:
    ldy.w #$0008
.L4:
    lda.l menu_letter_tiles+128,x
    sta.w VMDATAL
    inx
    inx
    dey
    bne .L4
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    stz.w VMDATAL
    cpx.w #$0F80
    bne .L3
    ldy.w #$7800
    sty.w VMADDL
    ldx.b zero_word
.L5:
    lda.l window_graphics,x
    sta.w VMDATAL
    inx
    inx
    cpx.w #$1000
    bne .L5
    sep #$20
    rts

; @routine C3:6BBC MenuWindowColoursFromRom
; WHAT IT DOES: Gives the eight window designs their first colours.
; HOW: Seven colours of each design's palette of 16, without the first one, go to $1D57, where the
; player's own are kept.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C36BBC, $C37350)
MenuWindowColoursFromRom:
    ldx.w #$0008
    stx.b menu_scratch_address_1
    ldx.w #$0000
    txy
    rep #$20
.L1:
    lda.w #$0007
    sta.b menu_scratch_bank_1
.L2:
    lda.l starting_window_colours,x
    sta.w window_colours_own,y
    inx
    inx
    iny
    iny
    dec.b menu_scratch_bank_1
    bne .L2
    txa
    clc
    adc.w #$0012
    tax
    dec.b menu_scratch_address_1
    bne .L1
    sep #$20
    rts

; @routine C3:6BE8 MenuLoadTextColours
; WHAT IT DOES: Loads the first 80 colours, those of the letters and windows.
; HOW: Into the palette and into its copy at $7E:3049.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36BE8, $C3737C)
MenuLoadTextColours:
    ldx.b zero_word
    txa
    sta.w CGADD
.L1:
    rep #$20
    lda.l menu_text_colours,x
    sta.l menu_colours,x
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    inx
    inx
    cpx.w #$00A0
    bne .L1
    rts

; @routine C3:6C60 MenuLoadSecondSpriteColours
; WHAT IT DOES: Loads 16 colours into the second sprite palette.
; HOW: Palette entries $90 to $9F, and their copy at $7E:3169. The original counts Y along for nothing.
; WAITS: no; the screen is off.
; Entry: Y as the caller has it, unused. Exit: nothing.
    %at($C36C60, $C373F4)
MenuLoadSecondSpriteColours:
    lda.b #$90
    sta.w CGADD
    ldx.b zero_word
.L1:
    rep #$20
    lda.l menu_second_sprite_colours,x
    sta.l menu_colours+288,x
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L1
    rts

; @routine C3:6C84 MenuLoadHandColours
; WHAT IT DOES: Loads the colours of the menu's own small sprites, the hand among them.
; HOW: Four at the end of the seventh sprite palette, entry $EC, and four at the end of the eighth,
; entry $FC, with their copies at $7E:3221 and $7E:3241.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36C84, $C37418)
MenuLoadHandColours:
    ldx.b zero_word
    lda.b #$EC
    sta.w CGADD
.L1:
    rep #$20
    lda.l menu_hand_colours,x
    sta.l menu_colours+472,x
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    inx
    inx
    cpx.w #$0008
    bne .L1
    ldx.b zero_word
    lda.b #$FC
    sta.w CGADD
.L2:
    rep #$20
    lda.l menu_last_sprite_colours,x
    sta.l menu_colours+504,x
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    inx
    inx
    cpx.w #$0008
    bne .L2
    rts

; @routine C3:6CC7 MenuLoadFigureColours
; WHAT IT DOES: Loads the colours of the characters' map figures.
; HOW: Six sprite palettes from entry $A0 on, and their copy at $7E:3189.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C36CC7, $C3745B)
MenuLoadFigureColours:
    ldx.b zero_word
    lda.b #$A0
    sta.w CGADD
.L1:
    rep #$20
    lda.l look_colours,x
    sta.l menu_colours+320,x
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    inx
    inx
    cpx.w #$00C0
    bne .L1
    rts

; The jump table of MenuLoadForMode.
    %at($C36A90, $C37224)
MenuLoadModeTable:
    dw lo16(MenuLoadModeMain)
    dw lo16(MenuLoadModeName)
    dw lo16(MenuLoadModeMain)
    dw lo16(MenuLoadModeShop)
    dw lo16(MenuLoadModeParty)
    dw lo16(MenuLoadModeParty)
    dw lo16(MenuLoadModeSix)
    dw lo16(MenuLoadModeMain)
    dw lo16(MenuLoadModeParty)
    dw lo16(MenuLoadModeParty)
