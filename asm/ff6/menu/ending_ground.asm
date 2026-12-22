; The ending's turning ground: unpacking its tiles and maps, laying them out for the screen and sending
; them.

; @routine C3:D144 EndingSendExtraSprites
; WHAT IT DOES: Sends the sprites' pictures that only the last names' scene has.
; HOW: $580 bytes that lie behind the others in the unpacked block, to $6C00 in video memory.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D144, $C3E0C8)
EndingSendExtraSprites:
    ldy.w #$D7BA
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0580
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$6C00
    jmp.w EndingSendWords

; @routine C3:D40C EndingGroundProducer
; WHAT IT DOES: Builds and sends the ground of the producer's scene.
; HOW: The credits' letters, the tiles, then the two halves of the ground one after the other: dots with
; their colour rows, tile numbers, sending.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D40C, $C3E39C)
EndingGroundProducer:
    jsr.w EndingSendLetters
    jsr.w EndingTilesSmaller
    jsr.w EndingRowsSmaller
    jsr.w EndingDotsFirstHalf
    jsr.w EndingMapProducer
    jsr.w EndingSendFirstHalf
    jsr.w EndingRowsSmaller
    jsr.w EndingDotsSecondHalf
    jsr.w EndingMapProducer
    jmp.w EndingSendSecondHalf

; @routine C3:D42A EndingMapProducer
; WHAT IT DOES: Puts the tile numbers of the producer's scene into the half ground.
; HOW: Its layout, and the numbers at $7E:FC1A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D42A, $C3E3BA)
EndingMapProducer:
    jsr.w EndingLayoutTwoRows
    ldx.w #$FC1A
    stx.b menu_scratch_word_1
    lda.b #$7E
    sta.b menu_scratch_word_2
    jmp.w EndingMapLayOut

; @routine C3:D439 EndingSendLetters
; WHAT IT DOES: Unpacks and sends the letters the credits are written in, and some small pictures of the
; menu's.
; HOW: The letters go as they are unpacked and once more with an empty tile behind each. All have two bits a
; dot; the sending adds the two empty planes. The US version sends two more tiles from another place.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D439, $C3E3C9)
EndingSendLetters:
    ldy.w #ver($BA00,$B500)
if !JP == 0
    lda.b #$C4
else
    lda.b #$CE
endif
    jsr.w EndingUnpack
    jsr.w EndingLettersSpread
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$0C00
    sty.b menu_scratch_address_2
    ldy.w #$7000
    jsr.w EndingSendTilesWidened
    ldy.w #ver($87C0,$81C0)
    sty.b menu_scratch_address_1
    lda.b #$C4
    sta.b menu_scratch_bank_1
if !JP == 0
    ldy.w #$0200
    sty.b menu_scratch_address_2
    ldy.w #$7E00
    jsr.w EndingSendTilesWidened
    jmp.w .L1
.L1:
    ldy.w #$8C10
    sty.b menu_scratch_address_1
    lda.b #$C4
    sta.b menu_scratch_bank_1
    ldy.w #$0010
    sty.b menu_scratch_address_2
    ldy.w #$7FA0
    jsr.w EndingSendTilesWidened
    ldy.w #$8FB0
    sty.b menu_scratch_address_1
    lda.b #$C4
    sta.b menu_scratch_bank_1
    ldy.w #$0010
else
    ldy.w #$0200
endif
    sty.b menu_scratch_address_2
    ldy.w #ver($7FB0,$7E00)
    jmp.w EndingSendTilesWidened

; @routine C3:D497 EndingLettersSpread
; WHAT IT DOES: Sets out the unpacked letters so that each has an empty tile behind it.
; HOW: 64 tiles of 16 bytes at $7E:C000, taken in the order of a table in ROM, go to $7E:C400, each followed
; by 16 bytes of 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D497, $C3E3FC)
EndingLettersSpread:
    phb
    lda.b #$7E
    pha
    plb
    ldx.b zero_word
    txy
.L1:
    phx
    tdc
    lda.l credit_letter_order,x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    lda.b #$10
    sta.b menu_scratch_byte_1
.L2:
    lda.w menu_unpacked+2419,x
    sta.w credit_letters_spread,y
    inx
    iny
    dec.b menu_scratch_byte_1
    bne .L2
    tdc
    tax
.L3:
    sta.w credit_letters_spread,y
    iny
    inx
    cpx.w #$0010
    bne .L3
    plx
    inx
    cpx.w #$0040
    bne .L1
    plb
    rts

; @routine C3:D4D3 EndingSendBackdrop
; WHAT IT DOES: Unpacks and sends the backdrop above the ground: its tiles and its map.
; HOW: Two packed blocks whose pointers are in a list at EE:B206. $1A20 bytes of tiles go to $4000 in video
; memory, $400 bytes of map to $5000 with $2000 added to each word, which puts them in front.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D4D3, $C3E438)
EndingSendBackdrop:
    rep #$20
    lda.l backdrop_tiles_pointer
    tay
    sep #$20
    lda.l backdrop_tiles_pointer+2
    jsr.w EndingUnpack
    jsr.w EndingSourceUnpacked
    ldy.w #$1A20
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$4000
    jsr.w EndingSendWords
    rep #$20
    lda.l backdrop_map_pointer
    tay
    sep #$20
    lda.l backdrop_map_pointer+2
    jsr.w EndingUnpack
    ldy.w #$2000
    sty.b menu_scratch_bank_2
    jsr.w EndingSourceUnpacked
    ldy.w #$0400
    sty.b menu_scratch_address_2
    ldy.w #$5000
    jmp.w EndingSendWords

; @routine C3:D518 EndingSourceUnpacked
; WHAT IT DOES: Points the sending at the unpacked block.
; HOW: $7E:C000 into the pointer at $E7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D518, $C3E47D)
EndingSourceUnpacked:
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    rts

; @routine C3:D522 EndingGroundDirector
; WHAT IT DOES: Builds and sends the ground of the director's scene.
; HOW: The letters, the tiles, the sprites' pictures, then the two halves of the ground.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D522, $C3E487)
EndingGroundDirector:
    jsr.w EndingSendLetters
    jsr.w EndingTilesSmaller
    jsr.w EndingSendSprites
    jsr.w EndingRowsSmaller
    jsr.w EndingDotsFirstHalf
    jsr.w EndingMapDirector
    jsr.w EndingSendFirstHalf
    jsr.w EndingRowsSmaller
    jsr.w EndingDotsSecondHalf
    jsr.w EndingMapDirector
    jmp.w EndingSendSecondHalf

; @routine C3:D543 EndingMapDirector
; WHAT IT DOES: Puts the tile numbers of the director's scene into the half ground.
; HOW: One block repeated all over, from $7E:FC1A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D543, $C3E4A8)
EndingMapDirector:
    jsr.w EndingLayoutAllAlike
    ldx.w #$FC1A
    stx.b menu_scratch_word_1
    lda.b #$7E
    sta.b menu_scratch_word_2
    jmp.w EndingMapLayOut

; @routine C3:D552 EndingDotsFirstHalf
; WHAT IT DOES: Makes the dots of the first 128 tiles of the ground.
; HOW: From $7F:9800, with the colour rows from the start of their table.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D552, $C3E4B7)
EndingDotsFirstHalf:
    stz.b menu_scratch_byte_5
    stz.b menu_scratch_entry
    lda.b #$80
    sta.b menu_scratch_bank_2
    ldx.w #$9800
    lda.b #$7F
    jmp.w EndingMakeDots

; @routine C3:D562 EndingDotsSecondHalf
; WHAT IT DOES: Makes the dots of the second 128 tiles of the ground.
; HOW: From $7F:A800, with the colour rows from entry $80 on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D562, $C3E4C7)
EndingDotsSecondHalf:
    ldx.w #$0080
    stx.b menu_scratch_byte_5
    lda.b #$80
    sta.b menu_scratch_bank_2
    ldx.w #$A800
    lda.b #$7F
    jmp.w EndingMakeDots

; @routine C3:D573 EndingGroundSea
; WHAT IT DOES: Builds and sends the ground that the engineers' scene and those after it share, with the
; letters and the sprites' pictures.
; HOW: The letters, the tiles and the pictures, then the ground itself.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D573, $C3E4D8)
EndingGroundSea:
    jsr.w EndingSendLetters
    jsr.w EndingTilesLarger
    jsr.w EndingSendSprites
    jmp.w EndingGroundSeaHalves

; @routine C3:D57F EndingGroundForWorld
; WHAT IT DOES: Builds and sends the same ground without letters and sprites, for the code outside the menu.
; HOW: The tiles, then the ground. The door at C3:0018 leads here.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D57F, $C3E4E4)
EndingGroundForWorld:
    jsr.w EndingTilesLarger

; @routine C3:D582 EndingGroundSeaHalves
; WHAT IT DOES: Builds and sends the two halves of the shared ground from its tiles.
; HOW: For each half: colour rows, dots, tile numbers, sending.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D582, $C3E4E7)
EndingGroundSeaHalves:
    jsr.w EndingRowsLarger
    jsr.w EndingDotsFirstHalf
    jsr.w EndingMapSea
    jsr.w EndingSendFirstHalf
    jsr.w EndingRowsLarger
    jsr.w EndingDotsSecondHalf
    jsr.w EndingMapSea
    jsr.w EndingSendSecondHalf
    rtl

; @routine C3:D59B EndingMapSea
; WHAT IT DOES: Puts the tile numbers of the shared ground into the half ground.
; HOW: Four different blocks, twice side by side, from $7E:DD3A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D59B, $C3E500)
EndingMapSea:
    jsr.w EndingLayoutFour
    ldx.w #$DD3A
    stx.b menu_scratch_word_1
    lda.b #$7E
    sta.b menu_scratch_word_2
    jmp.w EndingMapLayOut

; @routine C3:D5AA EndingGroundField
; WHAT IT DOES: Builds and sends the ground of the field planners' scene.
; HOW: The letters, the tiles, the sprites' pictures, then the two halves of the ground.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D5AA, $C3E50F)
EndingGroundField:
    jsr.w EndingSendLetters
    jsr.w EndingTilesLarger
    jsr.w EndingSendSprites
    jsr.w EndingRowsLarger
    jsr.w EndingDotsFirstHalf
    jsr.w EndingMapField
    jsr.w EndingSendFirstHalf
    jsr.w EndingRowsLarger
    jsr.w EndingDotsSecondHalf
    jsr.w EndingMapField
    jmp.w EndingSendSecondHalf

; @routine C3:D5CB EndingMapField
; WHAT IT DOES: Puts the tile numbers of the field planners' scene into the half ground.
; HOW: One block all over but for one place, which has the second, from $7F:2CFA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D5CB, $C3E530)
EndingMapField:
    jsr.w EndingLayoutOneOther
    ldx.w #$2CFA
    stx.b menu_scratch_word_1
    lda.b #$7F
    sta.b menu_scratch_word_2
    jmp.w EndingMapLayOut

; @routine C3:D5DA EndingGroundDesigners
; WHAT IT DOES: Builds and sends the ground of the designers' scene.
; HOW: The letters, the tiles, the sprites' pictures, then the two halves of the ground.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D5DA, $C3E53F)
EndingGroundDesigners:
    jsr.w EndingSendLetters
    jsr.w EndingTilesLarger
    jsr.w EndingSendSprites
    jsr.w EndingRowsLarger
    jsr.w EndingDotsFirstHalf
    jsr.w EndingMapDesigners
    jsr.w EndingSendFirstHalf
    jsr.w EndingRowsLarger
    jsr.w EndingDotsSecondHalf
    jsr.w EndingMapDesigners
    jmp.w EndingSendSecondHalf

; @routine C3:D5FB EndingMapDesigners
; WHAT IT DOES: Puts the tile numbers of the designers' scene into the half ground.
; HOW: One block repeated all over, from $7F:2CFA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D5FB, $C3E560)
EndingMapDesigners:
    jsr.w EndingLayoutAllAlike
    ldx.w #$2CFA
    stx.b menu_scratch_word_1
    lda.b #$7F
    sta.b menu_scratch_word_2
    jmp.w EndingMapLayOut

; @routine C3:D60A EndingGroundRecede
; WHAT IT DOES: Builds and sends the ground of the receding scene.
; HOW: The tiles, then the two halves of the ground; this scene has no credits.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D60A, $C3E56F)
EndingGroundRecede:
    jsr.w EndingTilesSmaller
    jsr.w EndingRowsSmaller
    jsr.w EndingDotsFirstHalf
    jsr.w EndingMapRecede
    jsr.w EndingSendFirstHalf
    jsr.w EndingRowsSmaller
    jsr.w EndingDotsSecondHalf
    jsr.w EndingMapRecede
    jmp.w EndingSendSecondHalf

; @routine C3:D625 EndingMapRecede
; WHAT IT DOES: Puts the tile numbers of the receding scene into the half ground.
; HOW: Four different blocks, twice side by side, from $7F:041A.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D625, $C3E58A)
EndingMapRecede:
    jsr.w EndingLayoutFour
    ldx.w #$041A
    stx.b menu_scratch_word_1
    lda.b #$7F
    sta.b menu_scratch_word_2
    jmp.w EndingMapLayOut

; @routine C3:D634 EndingSendFirstHalf
; WHAT IT DOES: Sends the half ground just built as the first one.
; HOW: $4000 bytes to the start of video memory.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D634, $C3E599)
EndingSendFirstHalf:
    ldy.w #$B800
    sty.b menu_scratch_address_1
    lda.b #$7F
    sta.b menu_scratch_bank_1
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$4000
    sty.b menu_scratch_address_2
    ldy.w #$0000
    jmp.w EndingSendWords

; @routine C3:D64C EndingSendSecondHalf
; WHAT IT DOES: Sends the half ground just built as the second one.
; HOW: $4000 bytes to $2000 in video memory.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D64C, $C3E5B1)
EndingSendSecondHalf:
    ldy.w #$B800
    sty.b menu_scratch_address_1
    lda.b #$7F
    sta.b menu_scratch_bank_1
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$4000
    sty.b menu_scratch_address_2
    ldy.w #$2000
    jmp.w EndingSendWords

; @routine C3:D664 EndingRowsLarger
; WHAT IT DOES: Chooses the colour rows that go with the larger set of ground tiles.
; HOW: Hands the table's address on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D664, $C3E5C9)
EndingRowsLarger:
    ldx.w #ver($F9E1,$F991)
    lda.b #$CF
    bra EndingRowsSet

; @routine C3:D66B EndingRowsSmaller
; WHAT IT DOES: Chooses the colour rows that go with the smaller set of ground tiles.
; HOW: Hands the table's address on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D66B, $C3E5D0)
EndingRowsSmaller:
    ldx.w #ver($F969,$F919)
    lda.b #$CF

; @routine C3:D670 EndingRowsSet
; WHAT IT DOES: Sets the table of colour rows for the ground's tiles.
; HOW: The pointer at $91; the table has a byte for each tile.
; WAITS: no.
; Entry: A is the bank, X the address. Exit: nothing.
    %at($C3D670, $C3E5D5)
EndingRowsSet:
    stx.b menu_saved_first_sum
    sta.b menu_saved_second_sum
    rts

; @routine C3:D675 EndingLayoutFour
; WHAT IT DOES: Chooses the layout of four different blocks, twice side by side.
; HOW: Hands the table's address on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D675, $C3E5DA)
EndingLayoutFour:
    ldx.w #ver($FAE9,$FA99)
    lda.b #$CF

; @routine C3:D67A EndingLayoutSet
; WHAT IT DOES: Sets the layout of blocks in the ground.
; HOW: The pointer at $F7.
; WAITS: no.
; Entry: A is the bank, X the address. Exit: nothing.
    %at($C3D67A, $C3E5DF)
EndingLayoutSet:
    stx.b menu_digits
    sta.b menu_digits+2
    rts

; @routine C3:D67F EndingLayoutOneOther
; WHAT IT DOES: Chooses the layout of one block all over, with the second block at one place.
; HOW: Hands the table's address on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D67F, $C3E5E4)
EndingLayoutOneOther:
    ldx.w #ver($FAC9,$FA79)
    lda.b #$CF
    bra EndingLayoutSet

; @routine C3:D686 EndingLayoutAllAlike
; WHAT IT DOES: Chooses the layout of one block all over.
; HOW: Hands the table's address on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D686, $C3E5EB)
EndingLayoutAllAlike:
    ldx.w #ver($FAA9,$FA59)
    lda.b #$CF
    bra EndingLayoutSet

; @routine C3:D68D EndingLayoutTwoRows
; WHAT IT DOES: Chooses the layout with the second block all along the upper row and the first along the
; lower.
; HOW: Hands the table's address on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D68D, $C3E5F2)
EndingLayoutTwoRows:
    ldx.w #ver($FB09,$FAB9)
    lda.b #$CF
    bra EndingLayoutSet

; @routine C3:D694 EndingTilesLarger
; WHAT IT DOES: Unpacks the ending's pictures and puts the larger set of ground tiles in place.
; HOW: $18E0 bytes from $7F:141A, deep in the unpacked block, to $7F:9800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D694, $C3E5F9)
EndingTilesLarger:
    jsr.w EndingUnpackPictures
    ldx.w #$141A
    stx.b menu_scratch_address_1
    lda.b #$7F
    sta.b menu_scratch_bank_1
    ldy.w #$9800
    sty.b menu_scratch_address_2
    lda.b #$7F
    sta.b menu_scratch_bank_2
    ldy.w #$18E0
    sty.b menu_scratch_address_3
    jmp.w EndingCopyWords

; @routine C3:D6B1 EndingTilesSmaller
; WHAT IT DOES: Unpacks the ending's pictures and puts the smaller set of ground tiles in place.
; HOW: $EE0 bytes from $7E:ED3A in the unpacked block to $7F:9800.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D6B1, $C3E616)
EndingTilesSmaller:
    jsr.w EndingUnpackPictures
    ldx.w #$ED3A
    stx.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$9800
    sty.b menu_scratch_address_2
    lda.b #$7F
    sta.b menu_scratch_bank_2
    ldy.w #$0EE0
    sty.b menu_scratch_address_3
    jmp.w EndingCopyWords

; @routine C3:D6CE EndingUnpackPictures
; WHAT IT DOES: Unpacks the block with the ending's sprites, ground tiles and ground maps.
; HOW: From D9:568F to $7E:C000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D6CE, $C3E633)
EndingUnpackPictures:
    ldy.w #$568F
    lda.b #$D9
    jmp.w EndingUnpack

; @routine C3:D6D6 EndingSendSprites
; WHAT IT DOES: Sends the sprites' pictures.
; HOW: The first $17BA bytes of the unpacked block, to $6000 in video memory.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C3D6D6, $C3E63B)
EndingSendSprites:
    ldy.w #$C000
    sty.b menu_scratch_address_1
    lda.b #$7E
    sta.b menu_scratch_bank_1
    ldy.w #$17BA
    sty.b menu_scratch_address_2
    stz.b menu_scratch_bank_2
    stz.b menu_scratch_bank_2+1
    ldy.w #$6000
    jmp.w EndingSendWords

; @routine C3:D6EE EndingCopyWords
; WHAT IT DOES: Copies words from one place to another.
; HOW: From the pointer at $E7 to the one at $EB until the length at $EF is reached. The word at $F1 is added
; to each, but is set to 0 first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D6EE, $C3E653)
EndingCopyWords:
    stz.b menu_scratch_word_1
    stz.b menu_scratch_word_1+1
    rep #$20
    ldy.b zero_word
.L1:
    lda.b [menu_scratch_address_1],y
    clc
    adc.b menu_scratch_word_1
    sta.b [menu_scratch_address_2],y
    iny
    iny
    cpy.b menu_scratch_address_3
    bne .L1
    sep #$20
    rts

; @routine C3:D706 EndingMapLayOut
; WHAT IT DOES: Fills the half ground's map with eight blocks of 32 by 32 tiles.
; HOW: The layout at $F7 has two words for each: where the block begins in the tile numbers and where it
; goes in the map.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C3D706, $C3E66B)
EndingMapLayOut:
    tdc
    tay
.L1:
    rep #$20
    lda.b [menu_digits],y
    tax
    iny
    iny
    lda.b [menu_digits],y
    sta.b menu_scratch_address_1
    iny
    iny
    sep #$20
    phy
    txy
    jsr.w EndingMapBlock
    ply
    cpy.w #$0020
    bne .L1
    rts

; @routine C3:D723 EndingMapBlock
; WHAT IT DOES: Puts one block of 32 by 32 tile numbers into the half ground's map.
; HOW: The numbers go into the even bytes; a line of the map is 128 tiles, $100 bytes.
; WAITS: no.
; Entry: Y is where the block begins in the numbers at $F1; $E7 its place in the map. Exit: nothing.
    %at($C3D723, $C3E688)
EndingMapBlock:
    phb
    lda.b #$7F
    pha
    plb
    lda.b #$20
    sta.b menu_scratch_byte_1
.L1:
    lda.b #$20
    sta.b menu_scratch_byte_2
    ldx.b menu_scratch_address_1
.L2:
    lda.b [menu_scratch_word_1],y
    sta.w ground_half,x
    iny
    inx
    inx
    dec.b menu_scratch_byte_2
    bne .L2
    rep #$21
    lda.b menu_scratch_address_1
    adc.w #$0100
    sta.b menu_scratch_address_1
    sep #$20
    dec.b menu_scratch_byte_1
    bne .L1
    plb
    rts

; @routine C3:D74F EndingMakeDots
; WHAT IT DOES: Turns 128 tiles of four bit planes into mode 7's dots of one byte.
; HOW: For each line the two pairs of planes go to $F1 and $EF and are shifted out bit by bit. A dot that
; is not 0 gets the tile's colour row, from the table at $91, in its upper four bits. The dots go into
; the odd bytes of the half ground. $E4 counts the tiles, $ED those left, $E6 the lines left.
; WAITS: no.
; Entry: A and X are the bank and address of the tiles; $E4 the first tile's place in the table of rows,
; $ED how many tiles. Exit: nothing.
    %at($C3D74F, $C3E6B4)
EndingMakeDots:
    sta.b menu_scratch_bank_1
    stx.b menu_scratch_address_1
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    lda.b #$08
    sta.b menu_scratch_row
.L2:
    rep #$20
    ldy.w #$0010
    lda.b [menu_scratch_address_1]
    sta.b menu_scratch_word_1
    lda.b [menu_scratch_address_1],y
    sta.b menu_scratch_address_3
    tdc
    sep #$20
    ldy.w #$0008
.L3:
    tdc
    asl.b menu_scratch_address_3+1
    rol a
    asl.b menu_scratch_address_3
    rol a
    asl.b menu_scratch_word_1+1
    rol a
    asl.b menu_scratch_word_1
    rol a
    and.b #$0F
    beq .L4
    sta.b menu_scratch_byte_1
    phy
    ldy.b menu_scratch_byte_5
    lda.b [menu_saved_first_sum],y
    ply
    asl a
    asl a
    asl a
    asl a
    and.b #$F0
    ora.b menu_scratch_byte_1
.L4:
    sta.w ground_half+1,x
    inx
    inx
    dey
    bne .L3
    ldy.b menu_scratch_address_1
    iny
    iny
    sty.b menu_scratch_address_1
    dec.b menu_scratch_row
    bne .L2
    rep #$20
    inc.b menu_scratch_byte_5
    lda.b menu_scratch_address_1
    clc
    adc.w #$0010
    sta.b menu_scratch_address_1
    tdc
    sep #$20
    dec.b menu_scratch_bank_2
    bne .L1
    plb
    rts
