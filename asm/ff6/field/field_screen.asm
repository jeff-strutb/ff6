; Turning the field's screen off and on, setting up the picture chip, and the transfers
; of the sprites and colours.

; @routine C0:0374 FieldScreenOff
; WHAT IT DOES: Blanks the screen and stops transfers and interrupts, before a map is brought in or
; another part of the game takes over.
; HOW: Four registers, then interrupts are held off.
; WAITS: no.
; Entry: nothing. Exit: 0, the last value written.
    %at($C00374, $C00374)
FieldScreenOff:
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    sei
    rts

; @routine C0:0386 FieldScreenOn
; WHAT IT DOES: Lets the screen and the vertical blank interrupt run again, with the picture still black.
; HOW: Starts at a vertical blank, and sets the brightness to 0 for the fade to raise.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C00386, $C00386)
FieldScreenOn:
    lda.w RDNMI
    bpl FieldScreenOn
    lda.b #$81
    sta.w NMITIMEN
    lda.b #$00
    sta.w INIDISP
    cli
    rts

; @routine C0:0592 FieldSetScreen
; WHAT IT DOES: Sets the picture chip up for a map, with the screen off.
; HOW: Sprites from $6000 of video RAM in 16 by 16 and 32 by 32 dots; mode 1 with the third
; layer in front; tile maps at $4800, $5000 and $5800; the windows, with window 1 leaving out
; eight dots at each side; colour mathematics limited by the window; and the
; screen timer at line 215.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00592, $C00592)
FieldSetScreen:
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$03
    ora.b #$60
    sta.w OBSEL
    stz.w OAMADDL
    stz.w OAMADDH
    lda.b #$09
    sta.w BGMODE
    stz.w MOSAIC
    lda.b #$48
    sta.w BG1SC
    lda.b #$50
    sta.w BG2SC
    lda.b #$58
    sta.w BG3SC
    lda.b #$00
    sta.w BG12NBA
    lda.b #$03
    sta.w BG34NBA
    lda.b #$80
    sta.w VMAIN
    sta.w CGADD
    lda.b #$33
    sta.w W12SEL
    lda.b #$03
    sta.w W34SEL
    lda.b #$F3
    sta.w WOBJSEL
    lda.b #$08
    sta.w WH0
    lda.b #$F7
    sta.w WH1
    lda.b #$00
    sta.w WH2
    lda.b #$FF
    sta.w WH3
    lda.b #$00
    sta.w WBGLOG
    lda.b #$00
    sta.w WOBJLOG
    lda.b #$17
    sta.w TMW
    stz.w TSW
    lda.b #$22
    sta.w CGWSEL
    lda.b #$E0
    sta.w COLDATA
    lda.b #$00
    sta.w SETINI
    lda.b #$FF
    sta.w WRIO
    stz.w HTIMEL
    stz.w HTIMEH
    ldx.w #$00D7
    stx.w VTIMEL
    rts

; @routine C0:0F95 FieldSendToVram
; WHAT IT DOES: Sends a block of memory to video RAM. Nothing calls it.
; HOW: Channel 0, two bytes at a time into the two halves of the video port, stepping after the
; low byte.
; WAITS: no.
; Entry: the block's 24-bit address at $2A, its length at $39, the place in video RAM at $3B. Exit: nothing.
    %at($C00F95, $C00F95)
FieldSendToVram:
    stz.w VMAIN
    stz.w MDMAEN
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    lda.b field_scratch_pointer+2
    sta.w A1B0
    ldx.b vram_send_to
    stx.w VMADDL
    ldx.b field_scratch_pointer
    stx.w A1T0L
    ldx.b vram_send_length
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:0FBF FieldSendSprites
; WHAT IT DOES: Sends the sprite list to the picture chip, once a frame.
; HOW: Channel 0, 544 bytes from $0300 to sprite memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00FBF, $C00FBF)
FieldSendSprites:
    stz.w OAMADDL
    stz.w MDMAEN
    lda.b #$40
    sta.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$0300
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine C0:0FE9 FieldHideSprites
; WHAT IT DOES: Empties the sprite list: every sprite below the picture, all of them of the small size.
; HOW: Writes line 240 to all 128 sprites, last one first, then clears the 32 bytes that hold
; the sizes and ninth bits.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00FE9, $C00FE9)
FieldHideSprites:
    ldx.w #$0200
    lda.b #$F0
.L1:
    sta.w sprite_rows_loop_base,x
    dex
    dex
    dex
    dex
    bne .L1
    ldx.w #$0020
.L2:
    stz.w sprite_table+511,x
    dex
    bne .L2
    rts

; @routine C0:1001 FieldSendColours
; WHAT IT DOES: Sends all 256 colours to the picture chip, once a frame.
; HOW: Channel 0, 512 bytes from $7E:7400 to colour memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01001, $C01001)
FieldSendColours:
    stz.w CGADD
    stz.w MDMAEN
    lda.b #$42
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    ldx.w #$7400
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0200
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
