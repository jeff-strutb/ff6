; Text in small letters of their own width: the picture it is drawn into and the tiles that show it.

if !JP
; @routine_jp C3:AE09 MenuSmallSwordTechTiles
; WHAT IT DOES: Puts the tiles in the map that show the eight names of the sword techniques.
; HOW: Sixteen rows from a list in ROM, two for each name: end, beginning and first tile.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3AE09, $C3AE09)
MenuSmallSwordTechTiles:
    ldx.w #$8049
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldx.b zero_word
.J1:
    rep #$20
    lda.l small_technique_tile_rows,x
    inx
    inx
    sta.b menu_scratch_address_1
    lda.l small_technique_tile_rows,x
    inx
    inx
    tay
    lda.l small_technique_tile_rows,x
    inx
    inx
    sta.b menu_scratch_byte_1
    sep #$20
    phx
    jsr.w MenuTileRow
    plx
    cpx.w #$0060
    bne .J1
    rts
endif

if !JP
; @routine_jp C3:AE9A MenuSmallSwordTechNames
; WHAT IT DOES: Draws the names of the eight sword techniques and sends them to video memory.
; HOW: Each name is drawn into the same picture and sent at once, $90 words further on each time.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3AE9A, $C3AE9A)
MenuSmallSwordTechNames:
    ldx.b zero_word
    lda.b #$01
    jsr.w MenuSmallSwordTechName
    ldy.w #$6C00
    jsr.w MenuSmallTextSendNow
    ldx.w #$0006
    lda.b #$02
    jsr.w MenuSmallSwordTechName
    ldy.w #$6C90
    jsr.w MenuSmallTextSendNow
    ldx.w #$000C
    lda.b #$04
    jsr.w MenuSmallSwordTechName
    ldy.w #$6D20
    jsr.w MenuSmallTextSendNow
    ldx.w #$0012
    lda.b #$08
    jsr.w MenuSmallSwordTechName
    ldy.w #$6DB0
    jsr.w MenuSmallTextSendNow
    ldx.w #$0018
    lda.b #$10
    jsr.w MenuSmallSwordTechName
    ldy.w #$6E40
    jsr.w MenuSmallTextSendNow
    ldx.w #$001E
    lda.b #$20
    jsr.w MenuSmallSwordTechName
    ldy.w #$6ED0
    jsr.w MenuSmallTextSendNow
    ldx.w #$0024
    lda.b #$40
    jsr.w MenuSmallSwordTechName
    ldy.w #$6F60
    jsr.w MenuSmallTextSendNow
    ldx.w #$002A
    lda.b #$80
    jsr.w MenuSmallSwordTechName
    ldy.w #$6FF0
    jsr.w MenuSmallTextSendNow
    jmp.w MenuAskAlsoReset
endif

; @routine C3:A5DE MenuSmallTextWipe
; WHAT IT DOES: Wipes the part of the small letters' picture that one name takes.
; HOW: $240 bytes of zeros at $A271.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A5DE, $C3AF0C)
MenuSmallTextWipe:
    tdc
    tax
    rep #$20
.L1:
    sta.l menu_letter_strip,x
    inx
    inx
    sta.l menu_letter_strip,x
    inx
    inx
    cpx.w #$0240
    bne .L1
    sep #$20
    rts

if !JP
; @routine_jp C3:AF24 MenuSmallSwordTechName
; WHAT IT DOES: Draws one sword technique's name in small letters, if it is known.
; HOW: Six letters from the saved game at $1CF8, where the player may have changed them; the bit
; in $1CF7 says that the technique is known. Else the picture stays empty.
; WAITS: no.
; Entry: A is the technique's bit, X where its name begins. Exit: nothing.
    %at($C3AF24, $C3AF24)
MenuSmallSwordTechName:
    sta.b menu_scratch_byte_1
    phx
    jsr.w MenuSmallTextWipe
    plx
    lda.w sword_techniques_known
    and.b menu_scratch_byte_1
    beq .J2
    stz.b menu_letter_pen
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    lda.b #$06
    sta.b menu_scratch_word_1
.J1:
    lda.w sword_technique_names,x
    ldy.w #$3F40
    sty.b menu_scratch_address_2
    phx
    jsr.w MenuLetterJoin
    plx
    inx
    dec.b menu_scratch_word_1
    bne .J1
.J2:
    lda.b #$01
    tsb.b menu_mode_flags
    rts
endif

; @routine C3:A5F6 MenuSmallTextSendNow
; WHAT IT DOES: Sends the first line of the small letters' picture to video memory at once.
; HOW: Makes it the second block of the sending and has that done right away; bit 0 of $45 is
; cleared.
; WAITS: no; the screen is off.
; Entry: Y is the place in video memory. Exit: nothing.
    %at($C3A5F6, $C3AF53)
MenuSmallTextSendNow:
    jsr.w MenuSmallTextSend
    lda.b #$01
    trb.b menu_mode_flags
    jmp.w MenuSendVideoSecond

; @routine C3:A600 MenuSmallTextSend
; WHAT IT DOES: Makes the first line of the small letters' picture the second block to be sent at
; the vertical blank.
; HOW: $120 bytes from $7E:A271.
; WAITS: no.
; Entry: Y is the place in video memory. Exit: nothing.
    %at($C3A600, $C3AF5D)
MenuSmallTextSend:
    sty.b menu_send_second_to
    ldy.w #$A271
    sty.b menu_send_second_from
    ldy.w #$0120
    sty.b menu_send_second_size
    lda.b #$7E
    sta.b menu_send_second_from+2
    rts

; @routine C3:A611 MenuSmallNameTiles
; WHAT IT DOES: Puts the tiles in the map that show a character's name in small letters.
; HOW: Two rows of tiles, a line apart, in the map at $7849.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A611, $C3AF6E)
MenuSmallNameTiles:
    ldx.w #$7849
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #ver($0598,$05A6)
    sty.b menu_scratch_address_1
    ldy.w #ver($0580,$059A)
    ldx.w #$2410
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #ver($05D8,$05E6)
    sty.b menu_scratch_address_1
    ldy.w #ver($05C0,$05DA)
    ldx.w #$2411
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    rts

; @routine C3:A63B MenuSmallName
; WHAT IT DOES: Draws a character's name in small letters.
; HOW: Six letters from $9E89. The US letters have widths of their own; the Japanese are all 8
; wide, set at $B6, and come from a further part of the letters' pictures.
; WAITS: no; it is sent at the next vertical blank.
; Entry: the name at $9E89. Exit: nothing.
    %at($C3A63B, $C3AF98)
MenuSmallName:
    jsr.w MenuSmallTextWipe
if !JP
    lda.b #$08
    sta.b menu_letter_width
endif
    stz.b menu_letter_pen
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    lda.b #$06
    sta.b menu_scratch_word_1
    ldx.b zero_word
.L1:
    lda.l menu_built_text,x
if !JP == 0
    jsr.w MenuLetterNumber
else
    ldy.w #$5540
    sty.b menu_scratch_address_2
endif
    phx
    jsr.w MenuLetterJoin
    plx
    inx
    dec.b menu_scratch_word_1
    bne .L1
    ldy.w #$2080
    jsr.w MenuSmallTextSend
    rts

; @routine C3:A662 MenuSkillDescriptionTiles
; WHAT IT DOES: Puts the tiles in the map that show the description on the skills screen.
; HOW: In the map at $8049, two rows for each line of text: two lines in the US version, one in the
; Japanese.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A662, $C3AFC5)
MenuSkillDescriptionTiles:
    ldx.w #$8049
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #$00BC
    sty.b menu_scratch_address_1
    ldy.w #ver($0084,$0094)
    ldx.w #$3500
if !JP == 0
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$00FC
    sty.b menu_scratch_address_1
    ldy.w #$00C4
    ldx.w #$3501
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$013C
    sty.b menu_scratch_address_1
    ldy.w #$0104
    ldx.w #$3538
endif
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #ver($017C,$00FC)
    sty.b menu_scratch_address_1
    ldy.w #ver($0144,$00D4)
    ldx.w #ver($3539,$3501)
    stx.b menu_scratch_byte_1
    jmp.w MenuTileRow

; @routine C3:A6AB MenuRelicDescriptionTiles
; WHAT IT DOES: Puts the tiles in the map that show the description on the relic screen.
; HOW: Four rows from place $0184 of the map at $7849.
; WAITS: no.
; Entry: nothing. Exit: true.
    %at($C3A6AB, $C3AFEE)
MenuRelicDescriptionTiles:
    ldx.w #$7849
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #$01BC
    sty.b menu_scratch_address_1
    ldy.w #$0184
    ldx.w #$3500
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$01FC
    sty.b menu_scratch_address_1
    ldy.w #$01C4
    ldx.w #$3501
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$023C
    sty.b menu_scratch_address_1
    ldy.w #$0204
    ldx.w #$3538
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$027C
    sty.b menu_scratch_address_1
    ldy.w #$0244
    ldx.w #$3539
    stx.b menu_scratch_byte_1
    jmp.w MenuTileRow

; @routine C3:A6F4 MenuShopDescriptionTiles
; WHAT IT DOES: Puts the tiles in the map that show the description lower on the screen, in the shop.
; HOW: Four rows from place $0484 of the map at $7849.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A6F4, $C3B037)
MenuShopDescriptionTiles:
    ldx.w #$7849
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #$04BC
    sty.b menu_scratch_address_1
    ldy.w #$0484
    ldx.w #$3500
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$04FC
    sty.b menu_scratch_address_1
    ldy.w #$04C4
    ldx.w #$3501
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$053C
    sty.b menu_scratch_address_1
    ldy.w #$0504
    ldx.w #$3538
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$057C
    sty.b menu_scratch_address_1
    ldy.w #$0544
    ldx.w #$3539
    stx.b menu_scratch_byte_1
    jmp.w MenuTileRow

; @routine C3:A73D MenuItemDescriptionTiles
; WHAT IT DOES: Puts the tiles in the map that show the description on the item screens.
; HOW: The same four rows as on the relic screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3A73D, $C3B080)
MenuItemDescriptionTiles:
    ldx.w #$7849
    stx.b menu_scratch_address_2
    lda.b #$7E
    sta.b menu_scratch_bank_2
    ldy.w #$01BC
    sty.b menu_scratch_address_1
    ldy.w #$0184
    ldx.w #$3500
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$01FC
    sty.b menu_scratch_address_1
    ldy.w #$01C4
    ldx.w #$3501
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$023C
    sty.b menu_scratch_address_1
    ldy.w #$0204
    ldx.w #$3538
    stx.b menu_scratch_byte_1
    jsr.w MenuTileRow
    ldy.w #$027C
    sty.b menu_scratch_address_1
    ldy.w #$0244
    ldx.w #$3539
    stx.b menu_scratch_byte_1

; @routine C3:A783 MenuTileRow
; WHAT IT DOES: Writes a row of tiles for the small letters into a map.
; HOW: The tile number goes up by two each time: the letters are two tiles high, and the tile
; below has the number after.
; WAITS: no.
; Entry: Y is the place to begin, $E7 the end, $EB the map's 24-bit address, $E0 the first tile.
; Exit: true.
    %at($C3A783, $C3B0C6)
MenuTileRow:
    rep #$20
.L1:
    lda.b menu_scratch_byte_1
    sta.b [menu_scratch_address_2],y
    inc.b menu_scratch_byte_1
    inc.b menu_scratch_byte_1
    iny
    iny
    cpy.b menu_scratch_address_1
    bne .L1
    sep #$20
    rts
