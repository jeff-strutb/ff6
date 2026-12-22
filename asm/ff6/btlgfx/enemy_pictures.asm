; Enemy pictures: unpacked from ROM into work RAM and sent to video memory, as tiles or for mode 7.

; @routine C1:2360 BattleGfxMapMode7Picture
; WHAT IT DOES: Unpacks an enemy's tiles and lays them out as a mode 7 map at its usual
; place, one row down from the top.
; HOW: Runs on into BattleGfxLayMode7Map with $7F:C500.
; WAITS: no.
; Entry: the picture's data is set up by BattleGfxFindSinglePicture. Exit: nothing.
    %at($C12360, $C12344)
BattleGfxMapMode7Picture:
    ldy.w #$C500

; @routine C1:2363 BattleGfxLayMode7Map
; WHAT IT DOES: Unpacks an enemy's tiles side by side and writes a mode 7 map that puts
; them where they belong in the picture.
; HOW: The picture's template says bit by bit which squares hold a tile. Each one that
; does is unpacked and gets the next tile number, each other one the blank tile. Unlike
; the drawing for normal modes, empty squares take no room among the tiles. $18 is the
; next tile number, $1A the place in the map row, $1C the tiles of this row, $61 where
; the row's tiles go. The map uses every other byte, as mode 7 has it.
; WAITS: no.
; Entry: y = the map's place in bank $7F. Exit: nothing.
    %at($C12363, $C12347)
BattleGfxLayMode7Map:
    sty.b display_scratch_3
    lda.b #$7F
    sta.b display_scratch_4
    stz.b display_scratch_5
    tdc
    tax
    stx.b display_scratch_6
.L1:
    ldy.b zero_word
    stz.b display_scratch_7
.L2:
    jsr.w BattleGfxNextShapeBit
    bcc .L3
    jsr.w BattleGfxCopyTile
    phy
    ldy.b display_scratch_6
    lda.b display_scratch_5
    sta.b [display_scratch_3],y
    iny
    iny
    sty.b display_scratch_6
    inc.b display_scratch_5
    inc.b display_scratch_7
    ply
    bra .L4
.L3:
    phy
    ldy.b display_scratch_6
    lda.b #$3F
    sta.b [display_scratch_3],y
    iny
    iny
    sty.b display_scratch_6
    ply
.L4:
    dec.w picture_columns_left
    bne .L2
    stz.w shape_bits_left
    lda.w picture_width
    sta.w picture_columns_left
    lda.b display_scratch_7
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b display_scratch_7
    lda.b display_scratch_3
    clc
    adc.w #$0100
    sta.b display_scratch_3
    lda.b enemy_picture_row_at
    clc
    adc.b display_scratch_7
    sta.b enemy_picture_row_at
    stz.b display_scratch_6
    tdc
    sep #$20
    dec.w picture_height
    bne .L1
    rts

; @routine C1:23CC BattleGfxPreparePicture
; WHAT IT DOES: Gets everything ready to unpack one picture into work RAM.
; HOW: Clears the work RAM, finds the picture's entry and reads its template.
; WAITS: no.
; Entry: x = number of the picture. Exit: nothing.
    %at($C123CC, $C123B0)
BattleGfxPreparePicture:
    stx.b display_scratch_1
    jsr.w BattleGfxClearPictureBuffer
    jsr.w BattleGfxFindSinglePicture
    jmp.w BattleGfxReadPictureSize

; @routine C1:23D7 BattleGfxSendMode7Picture
; WHAT IT DOES: Turns the 63 tiles in work RAM into mode 7 pixels and sends them, with
; their map, to the start of video memory.
; HOW: C2:C027 writes the pixels into the high bytes at $7F:C400, between the map's low
; bytes; then 8 KB go out at once.
; WAITS: for the frame interrupt, which takes the 8 KB a kilobyte a frame.
; Entry: the tiles at $AE3F, the map at $7F:C400. Exit: nothing.
    %at($C123D7, $C123BB)
BattleGfxSendMode7Picture:
    lda.b #$3F
    sta.b display_scratch_3
    lda.b #$7E
    ldx.w #ver($AE3F,$AE0F)
    jsl BattleGfxTilesForMode7
    ldx.w #$2000
    stx.b display_scratch_1
    ldx.w #$C400
    ldy.w #$0000
    lda.b #$7F
    jmp.w BattleGfxSendInPieces

; @routine C1:23F4 BattleGfxShowMode7Enemy
; WHAT IT DOES: Puts an enemy's picture into video memory for mode 7, so that it can be
; turned and scaled.
; HOW: Prepares it, lays the map, sends both.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C123F4, $C123D8)
BattleGfxShowMode7Enemy:
    jsr.w BattleGfxPreparePicture
    jsr.w BattleGfxMapMode7Picture
    jsr.w BattleGfxSendMode7Picture
    rtl

; @routine C1:23FE BattleGfxShowMode7EnemyFolded
; WHAT IT DOES: Like BattleGfxShowMode7Enemy, for a picture whose right half belongs
; under its left half.
; HOW: Lays the map six rows down, at $7F:CA00, then moves the eight squares from the
; ninth on in each of the first four rows to the start of the four rows below.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C123FE, $C123E2)
BattleGfxShowMode7EnemyFolded:
    jsr.w BattleGfxPreparePicture
    ldy.w #$CA00
    jsr.w BattleGfxLayMode7Map
    phb
    lda.b #$7F
    pha
    plb
    tdc
    tax
.L1:
    lda.w layer1_frame_maps+1552,x
    sta.w layer1_frame_maps+2560,x
    lda.b #$3F
    sta.w layer1_frame_maps+1552,x
    lda.w layer1_frame_maps+1808,x
    sta.w layer1_frame_maps+2816,x
    lda.b #$3F
    sta.w layer1_frame_maps+1808,x
    lda.w layer1_frame_maps+2064,x
    sta.w layer1_frame_maps+3072,x
    lda.b #$3F
    sta.w layer1_frame_maps+2064,x
    lda.w layer1_frame_maps+2320,x
    sta.w layer1_frame_maps+3328,x
    lda.b #$3F
    sta.w layer1_frame_maps+2320,x
    inx
    inx
    cpx.w #$0010
    bne .L1
    plb
    jsr.w BattleGfxSendMode7Picture
    rtl

; @routine C1:2446 BattleGfxShowPictureLowFar
; WHAT IT DOES: Draws an enemy's picture and sends 6 KB of it to the start of video
; memory; for calls from other banks.
; HOW: The two versions name the near routine differently, it does the same.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C12446, $C1242A)
BattleGfxShowPictureLowFar:
if !JP == 0
    jsr.w BattleGfxShowPictureLow
else
    jsr.w BattleGfxShowPicture
endif
    rtl

; @routine C1:244A BattleGfxShowPicture
; WHAT IT DOES: Draws an enemy's picture in work RAM and sends it to video memory. In
; the US version 5 KB go to $2400; in the Japanese version this is the routine for the
; other place, 6 KB to $0000.
; HOW: Draws, then runs on into BattleGfxSendPictureTiles.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C1244A, $C1242E)
BattleGfxShowPicture:
if !JP == 0
    jsr.w BattleGfxDrawPictureKeepNumber
else
    jsr.w BattleGfxDrawPicture
endif
if !JP == 0
    ldy.w #$2400
    ldx.w #$1400
    bra BattleGfxSendPictureTiles
else
    ldx.w #$1800
endif

if !JP == 0
; @routine C1:2455 BattleGfxShowPictureLow
; WHAT IT DOES: Draws an enemy's picture and sends 6 KB of it to the start of video memory.
; HOW: Draws, then runs on into BattleGfxSendPictureTiles.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C12455, $C12455)
BattleGfxShowPictureLow:
    jsr.w BattleGfxDrawPictureKeepNumber
    ldy.w #$0000
    ldx.w #lo16(BattleGfxSendSound)
endif

; @routine C1:245E BattleGfxSendPictureTiles
; WHAT IT DOES: Sends the picture in work RAM to video memory.
; HOW: Hands place and size to the sender. The Japanese version always sends to $0000.
; WAITS: for the frame interrupt, a kilobyte a frame.
; Entry: a = high byte always 0, x = how many bytes, y = where to in video memory (US).
; Exit: nothing.
    %at($C1245E, $C12434)
BattleGfxSendPictureTiles:
    stx.b display_scratch_1
    ldx.w #ver($AE3F,$AE0F)
if !JP
    ldy.w #$0000
endif
    lda.b #$7E
    jmp.w BattleGfxSendInPieces

; @routine C1:2468 BattleGfxShowPicture18F
; WHAT IT DOES: Draws picture $18F and sends its first 2 KB to $2000 of video memory.
; HOW: Like the others, with number, place and size fixed.
; WAITS: for the frame interrupt, two kilobytes.
; Entry: nothing. Exit: nothing.
    %at($C12468, $C12441)
BattleGfxShowPicture18F:
    ldx.w #$018F
if !JP == 0
    jsr.w BattleGfxDrawPictureKeepNumber
else
    jsr.w BattleGfxDrawPicture
endif
    ldx.w #$0800
    stx.b display_scratch_1
    ldx.w #ver($AE3F,$AE0F)
    ldy.w #$2000
    lda.b #$7E
    jsr.w BattleGfxSendInPieces
    rtl

; @routine C1:247F BattleGfxShowPictureHighFar
; WHAT IT DOES: Draws an enemy's picture and sends 5 KB of it to $2400 of video memory;
; for calls from other banks.
; HOW: The two versions name the near routine differently, it does the same.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C1247F, $C12458)
BattleGfxShowPictureHighFar:
if !JP == 0
    jsr.w BattleGfxShowPicture
else
    jsr.w BattleGfxShowPictureHigh
endif
    rtl

if !JP
; @routine_jp C1:245C BattleGfxShowPictureHigh
; WHAT IT DOES: Draws an enemy's picture and sends 5 KB of it to $2400 of video memory.
; HOW: What C1:244A does in the US version.
; WAITS: for the frame interrupt, while the picture is sent.
; Entry: x = number of the picture. Exit: nothing.
    %at($C1245C, $C1245C)
BattleGfxShowPictureHigh:
    jsr.w BattleGfxDrawPicture
    ldx.w #$1400
    stx.b display_scratch_1
    ldx.w #$AE0F
    ldy.w #$2400
    lda.b #$7E
    jmp.w BattleGfxSendInPieces
endif

if !JP == 0
; @routine C1:2483 BattleGfxDrawPictureKeepNumber
; WHAT IT DOES: Draws an enemy's picture in work RAM and has its number handed back,
; which one caller compares afterwards.
; HOW: Runs on into BattleGfxDrawPicture, which pulls the number pushed here.
; WAITS: no.
; Entry: x = number of the picture. Exit: what the drawing leaves in A.
    %at($C12483, $C12483)
BattleGfxDrawPictureKeepNumber:
    phx
endif

; @routine C1:2484 BattleGfxDrawPicture
; WHAT IT DOES: Draws an enemy's picture in work RAM: clears the room, finds the
; picture, reads its template and unpacks its tiles.
; HOW: The number goes to $10 for BattleGfxFindSinglePicture. The US version pulls the number its
; caller pushed back into X; the Japanese one does not.
; WAITS: no.
; Entry: x = number of the picture, s1 = the number once more (US).
; Exit: A as the unpacking leaves it.
    %at($C12484, $C1246F)
BattleGfxDrawPicture:
    stx.b display_scratch_1
    jsr.w BattleGfxClearPictureBuffer
    jsr.w BattleGfxFindSinglePicture
    jsr.w BattleGfxReadPictureSize
if !JP == 0
    jsr.w BattleGfxBuildPicture
    plx
    rts
else
    jmp.w BattleGfxBuildPicture
endif

if !JP == 0
; @routine C1:24C0 BattleGfxShowPictureOrNone
; WHAT IT DOES: Draws an enemy's picture and sends it to the start of video memory; the
; number $FFFF sends an empty picture.
; HOW: Draws first in either case and clears the work RAM again for $FFFF.
; WAITS: for the frame interrupt, eight kilobytes.
; Entry: x = number of the picture, $FFFF for none. Exit: nothing.
    %at($C124C0, $C124C0)
BattleGfxShowPictureOrNone:
    jsr.w BattleGfxDrawPictureKeepNumber
    cpx.w #$FFFF
    bne BattleGfxSendWholePicture
endif

; @routine C1:24C8 BattleGfxShowEmptyPicture
; WHAT IT DOES: US: clears the picture in work RAM and sends the empty one. Japanese:
; the entry from other banks that draws a picture and sends it, with no case for none.
; HOW: Runs on into BattleGfxSendWholePicture.
; WAITS: for the frame interrupt, eight kilobytes.
; Entry: x = number of the picture (used by the Japanese version alone). Exit: nothing.
    %at($C124C8, $C124A9)
BattleGfxShowEmptyPicture:
if !JP == 0
    jsr.w BattleGfxClearPictureBuffer
else
    jsr.w BattleGfxDrawPicture
endif

; @routine C1:24CB BattleGfxSendWholePicture
; WHAT IT DOES: Sends all 8 KB of the picture in work RAM to the start of video memory.
; HOW: Place and size for the sender.
; WAITS: for the frame interrupt, eight kilobytes.
; Entry: a = high byte always 0. Exit: nothing.
    %at($C124CB, $C124AC)
BattleGfxSendWholePicture:
    ldx.w #$2000
    stx.b display_scratch_1
    ldx.w #ver($AE3F,$AE0F)
    ldy.w #$0000
    lda.b #$7E
    jsr.w BattleGfxSendInPieces
    rtl

; @routine C1:24DC BattleGfxReadPictureSize
; WHAT IT DOES: Reads the picture's template and keeps its width and height in tiles at
; $616B and $616C for whoever places the picture.
; HOW: The template reader measures them.
; WAITS: no.
; Entry: the picture found. Exit: the height in the low byte of A.
    %at($C124DC, $C124BD)
BattleGfxReadPictureSize:
    jsr.w BattleGfxReadShape
    lda.w picture_width
    sta.w shown_picture_width
    lda.w picture_height
    sta.w shown_picture_height
    rts

; @routine C1:24EC BattleGfxFindSinglePicture
; WHAT IT DOES: Takes a picture's entry apart: where its tiles are in ROM, how they are
; packed, its colours and its template.
; HOW: Entries of five bytes at D2:7000. The first word is the place of the tiles in
; units of 8 bytes, its top bit says three bits a pixel instead of four. The next two
; bytes, high one first, hold the number of the colours in their low ten bits, bit 6
; of the high one is bit 8 of the template's number and bit 7 asks for a template of 16
; by 16. The last byte is the rest of the template's number. The place to draw at comes
; from the seventh list at C2:D01A, whose first entry is one picture alone. The US
; version looks for number $FFFF, meaning none, but adds the number once more after
; setting it to 0, so that it reads an entry far past the table; its caller throws that
; picture away.
; WAITS: no.
; Entry: $10 = number of the picture. Exit: $61 = where to draw, $64 = 24-bit place of
; the tiles, $81A8 to $81AC the entry, $8256 the greatest width and height.
    %at($C124EC, $C124CD)
BattleGfxFindSinglePicture:
    rep #$20
    lda.b display_scratch_1
if !JP == 0
    cmp.w #$FFFF
    bne .L1
    tdc
endif
.L1:
    asl a
    asl a
    clc
    adc.b display_scratch_1
    tax
    lda.l enemy_pictures+2,x
    xba
    and.w #$03FF
    asl a
    asl a
    asl a
    asl a
    sta.w picture_colours
    lda.l enemy_pictures,x
    and.w #$7FFF
    sta.w picture_tiles_at
    tdc
    sep #$20
    lda.l enemy_pictures+1,x
    and.b #$80
    sta.w picture_flags
    lda.l enemy_pictures+2,x
    lsr a
    ora.w picture_flags
    sta.w picture_flags
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$01
    sta.w picture_shape+1
    lda.l enemy_pictures+4,x
    sta.w picture_shape
    lda.b #$C2
    sta.b display_scratch_3
    lda.b #$06
    asl a
    tax
    rep #$20
    lda.l formation_layout_addresses,x
    sta.b display_scratch_2
    lda.b [display_scratch_2]
    clc
    adc.w #ver($AE3F,$AE0F)
    sta.b enemy_picture_row_at
    inc.b display_scratch_2
    inc.b display_scratch_2
    lda.b [display_scratch_2]
    sta.w picture_width_limit
    lda.w picture_tiles_at
    asl a
    asl a
    asl a
    sta.b enemy_picture_tiles
    stz.w picture_read_place
    tdc
    sep #$20
    lda.w picture_tiles_at+1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b enemy_picture_tiles+2
    jmp.w BattleGfxAddPictureBase

; @routine C1:2579 BattleGfxDrawFormation
; WHAT IT DOES: Draws the pictures of all the enemies of a formation in work RAM.
; HOW: Clears the room and the lists of their colours, then goes through the six places;
; $FF in the high byte of an enemy's number means nobody. Each one's place comes from
; the formation's layout. Afterwards C2:B532 swaps in a special picture for one enemy.
; WAITS: no.
; Entry: nothing. Exit: 6 in the low byte of A.
    %at($C12579, $C12554)
BattleGfxDrawFormation:
    jsr.w BattleGfxClearPictureBuffer
    tdc
    tax
    lda.b #$FF
.L1:
    sta.w enemy_palette_numbers,x
    sta.w palettes_in_use,x
    inx
    cpx.w #$000C
    bne .L1
    stz.w picture_enemy_loop
.L2:
    lda.w picture_enemy_loop
    asl a
    tax
    lda.w formation_enemy_numbers+1,x
    cmp.b #$FF
    beq .L3
    phx
    phx
    lda.w picture_enemy_loop
    jsr.w BattleGfxFindPicture
    plx
    jsr.w BattleGfxReadEnemyShape
    jsr.w BattleGfxBuildPicture
    plx
    jsl BattleGfxEnemyFromBackground
.L3:
    inc.w picture_enemy_loop
    lda.w picture_enemy_loop
    cmp.b #$06
    bne .L2
    rts

; @routine C1:25BE BattleGfxSendFormation
; WHAT IT DOES: Sends the enemies' pictures to $3000 of video memory while the battle
; runs.
; HOW: 8 KB through the sender.
; WAITS: for the frame interrupt, eight kilobytes.
; Entry: a = high byte always 0. Exit: what the sender leaves.
    %at($C125BE, $C12599)
BattleGfxSendFormation:
    ldx.w #$2000
    stx.b display_scratch_1
    ldx.w #ver($AE3F,$AE0F)
    ldy.w #$3000
    lda.b #$7E
    jmp.w BattleGfxSendInPieces

; @routine C1:25CE BattleGfxSendFormationAtOnce
; WHAT IT DOES: Sends the enemies' pictures to $3000 of video memory in one go, for when
; the screen is off.
; HOW: One DMA of 8 KB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C125CE, $C125A9)
BattleGfxSendFormationAtOnce:
    ldx.w #$2000
    stx.b battle_nmi_scratch_6
    ldx.w #ver($AE3F,$AE0F)
    ldy.w #$3000
    lda.b #$7E
    jmp.w BattleGfxSendToVideo
