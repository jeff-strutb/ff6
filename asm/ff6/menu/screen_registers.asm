; The screen registers for the menus and for the two kinds of ending scenes.

; @routine D4:CD48 MenuScreenRegisters
; WHAT IT DOES: Sets the screen up for the menus.
; HOW: Mode 1 with layer 3 in front. The maps of layers 1, 2 and 3 are at $0000, $1000 and $4000 in video
; memory, 64 by 64 tiles each; layer 1 has its tiles at $5000, layers 2 and 3 theirs at $6000. The line by
; line channels stop, every layer is scrolled to 0, and the windows cut the layers, but not the
; sprites, off in the 8 dots at each side.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CD48, $D4CD48)
MenuScreenRegisters:
    lda.b #$01
    sta.w OBSEL
    ldx.b zero_word
    stx.w OAMADDL
    lda.b #$09
    sta.w BGMODE
    lda.b #$00
    sta.w MOSAIC
    lda.b #$03
    sta.w BG1SC
    lda.b #$13
    sta.w BG2SC
    lda.b #$43
    sta.w BG3SC
    lda.b #$65
    sta.w BG12NBA
    lda.b #$66
    sta.w BG34NBA
    tdc
    sta.w HDMAEN
    sta.w MDMAEN
    sta.w BG1HOFS
    sta.w BG1HOFS
    sta.w BG1VOFS
    sta.w BG1VOFS
    sta.w BG2HOFS
    sta.w BG2HOFS
    sta.w BG2VOFS
    sta.w BG2VOFS
    sta.w BG3HOFS
    sta.w BG3HOFS
    sta.w BG3VOFS
    sta.w BG3VOFS
    sta.w BG4HOFS
    sta.w BG4HOFS
    sta.w BG4VOFS
    sta.w BG4VOFS
    lda.b #$80
    sta.w VMAIN
    tdc
    tax
    stx.w VMADDL
    sta.w CGADD
    lda.b #$3F
    sta.w W12SEL
    lda.b #$33
    sta.w W34SEL
    sta.w WOBJSEL
    lda.b #$08
    sta.w WH0
    sta.w WH2
    lda.b #$F7
    sta.w WH1
    sta.w WH3
    tdc
    sta.w TSW
    sta.w SETINI
    sta.w WBGLOG
    sta.w WOBJLOG
    lda.b #$1F
    sta.w TM
    lda.b #$0F
    sta.w TS
    lda.b #$0F
    sta.w TMW
    rtl

; @routine D4:CE8C EndingPlainSceneRegisters
; WHAT IT DOES: Sets the screen up for the ending scenes with flat layers.
; HOW: Mode 1 with layer 3 in front. Layer 1's map is at $0000, layer 2's at $1000, layers 3 and 4 share the
; one at $1800; layers 1 and 2 have their tiles at $3000, layer 3 its own at $2000. Layer 2 also makes up
; the second screen, and its colours are taken away from layer 1 and the sprites at half strength.
; CGWSEL is 0 for a moment before it gets its own value.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CE8C, $D4CE8C)
EndingPlainSceneRegisters:
    lda.b #$03
    sta.w OBSEL
    ldx.b zero_word
    stx.w OAMADDL
    lda.b #$09
    sta.w BGMODE
    lda.b #$03
    sta.w BG1SC
    lda.b #$11
    sta.w BG2SC
    lda.b #$19
    sta.w BG3SC
    sta.w BG4SC
    lda.b #$33
    sta.w BG12NBA
    lda.b #$22
    sta.w BG34NBA
    jsr.w EndingWindowRegisters
    stz.w CGWSEL
    lda.b #$E0
    sta.w COLDATA
    lda.b #$17
    sta.w TM
    lda.b #$02
    sta.w TS
    lda.b #$82
    sta.w CGWSEL
    lda.b #$D1
    sta.w CGADSUB
    rtl

; @routine D4:CED7 EndingGroundSceneRegisters
; WHAT IT DOES: Sets the screen up for the ending scenes that show the turning ground.
; HOW: Mode 7, where only layer 1 and the sprites show; the other layers' map and tile addresses
; are set all the same. The sprites also make up the second screen, whose colours are taken
; away from layer 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CED7, $D4CED7)
EndingGroundSceneRegisters:
    lda.b #$03
    sta.w OBSEL
    ldx.b zero_word
    stx.w OAMADDL
    lda.b #$07
    sta.w BGMODE
    lda.b #$58
    sta.w BG1SC
    lda.b #$50
    sta.w BG2SC
    lda.b #$7C
    sta.w BG3SC
    sta.w BG4SC
    lda.b #$44
    sta.w BG12NBA
    lda.b #$77
    sta.w BG34NBA
    jsr.w EndingWindowRegisters
    stz.w M7SEL
    lda.b #$13
    sta.w TM
    lda.b #$10
    sta.w TS
    lda.b #$E0
    sta.w COLDATA
    lda.b #$82
    sta.w CGWSEL
    lda.b #$81
    sta.w CGADSUB
    rtl

; @routine D4:CF22 EndingWindowRegisters
; WHAT IT DOES: Cuts the ending's picture off in the 8 dots at each side.
; HOW: Every layer has window 1 on, counted outside its edges, which are $08 and $F7; window 2 gets the same
; edges.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D4CF22, $D4CF22)
EndingWindowRegisters:
    lda.b #$33
    sta.w W12SEL
    sta.w W34SEL
    lda.b #$08
    sta.w WH0
    sta.w WH2
    lda.b #$F7
    sta.w WH1
    sta.w WH3
    rts
