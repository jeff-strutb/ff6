; Bringing in the enemies' pictures and colours when a battle opens or its enemies change.

; @routine C1:2014 BattleGfxClearPictureBuffer
; WHAT IT DOES: Clears the 8192 bytes at $AE3F where enemies' tiles are put together.
; HOW: Both halves side by side.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C12014, $C11FF8)
BattleGfxClearPictureBuffer:
    tdc
    tax
.L1:
    sta.w tile_work_buffer,x
    sta.w tile_work_buffer+4096,x
    inx
    cpx.w #$1000
    bne .L1
    rts

; @routine C1:2023 BattleGfxCentrePicture
; WHAT IT DOES: Works out how far into an enemy's tile space a replacing picture begins, so
; that it stands in the middle at the foot of the old one.
; HOW: The old picture's width and height in tiles look up two tables, C2:BB70 for the
; tiles to skip across and C2:BB92 for the rows; both are in bytes and are added at $0026.
; WAITS: no.
; Entry: the enemy's number at $81A7; the high byte of A, always 0, goes into the index.
; Exit: the offset at $0026.
    %at($C12023, $C12007)
BattleGfxCentrePicture:
    lda.w picture_enemy
    asl a
    tay
    rep #$20
    lda.w enemy_size_tiles,y
    sta.b display_scratch_10
    and.w #$00FF
    asl a
    tax
    lda.l changed_picture_across,x
    sta.b display_scratch_12
    lda.b display_scratch_10+1
    and.w #$00FF
    asl a
    tax
    lda.l changed_picture_down,x
    clc
    adc.b display_scratch_12
    sta.b display_scratch_12
    tdc
    sep #$20
    rts

; @routine C1:204E BattleGfxFindPicture
; WHAT IT DOES: Looks up an enemy's picture: where its tiles are in ROM, its shape and its
; palette, and where in the buffer the tiles go.
; HOW: The record of five bytes at D2:7000 by the enemy's number: the tiles' place in units
; of eight bytes and in bit 15 whether they have few colours; then the large shape's flag,
; the shape number's ninth bit and the ten bit palette number, high byte first; then the
; shape's low byte. $62C2 marks an enemy that has been changed into something else: it gets
; the record at $0816 and its old size places it. Where the tiles go and how large they may
; be is in a list for the formation's layout at $2000, four bytes to an enemy.
; WAITS: no.
; Entry: the enemy's place in the formation, 0 to 5. Exit: $81A8 to $81AC the record, $0061
; the tiles' destination, $0064 their source, $8256 the largest width and height, $8254 0,
; the palette's number in the list at $8117.
    %at($C1204E, $C12032)
BattleGfxFindPicture:
    sta.w picture_enemy
    asl a
    tax
    phx
    rep #$20
    stz.b display_scratch_12
    lda.w formation_enemy_numbers,x
    asl a
    asl a
    clc
    adc.w formation_enemy_numbers,x
    tax
    lda.l enemy_pictures+2,x
    xba
    and.w #$03FF
    sta.b display_scratch_4
    tdc
    sep #$20
    lda.w picture_enemy
    tay
    lda.w enemy_changed,y
    beq .L1
    jsr.w BattleGfxCentrePicture
    ldx.w #$0816
.L1:
    rep #$20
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
    lda.w picture_enemy
    asl a
    asl a
    tax
    stx.b display_scratch_1
    lda.b #$C2
    sta.b display_scratch_3
    lda.w formation_layout
    asl a
    tax
    rep #$20
    lda.l formation_layout_addresses,x
    clc
    adc.b display_scratch_1
    sta.b display_scratch_2
    lda.b [display_scratch_2]
    clc
    adc.w #ver($AE3F,$AE0F)
    adc.b display_scratch_12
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
    plx
    lda.b display_scratch_4
    sta.w enemy_palette_numbers,x
    tdc
    sep #$20
    lda.w picture_tiles_at+1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b enemy_picture_tiles+2

; @routine C1:20FF BattleGfxAddPictureBase
; WHAT IT DOES: Makes a picture's offset into its address in ROM.
; HOW: Adds E9:7000, where the enemies' tiles begin, to the three bytes at $0064.
; WAITS: no.
; Entry: the offset in place. Exit: the address there.
    %at($C120FF, $C120E3)
BattleGfxAddPictureBase:
    lda.b enemy_picture_tiles
    clc
    adc.b #$00
    sta.b enemy_picture_tiles
    lda.b enemy_picture_tiles+1
    adc.b #$70
    sta.b enemy_picture_tiles+1
    lda.b enemy_picture_tiles+2
    adc.b #$E9
    sta.b enemy_picture_tiles+2
    rts

; @routine C1:2113 BattleGfxReadEnemyShape
; WHAT IT DOES: Reads an enemy's shape and keeps its size.
; HOW: The size goes to $812F, two bytes to an enemy, and a byte of the enemy's own from the
; table at CF:3600, which is added to its lower edge, to $8057. Enemy $106 is always 16 by
; 14 tiles. An enemy that was changed into something else ($62C2) keeps the size it had.
; WAITS: no.
; Entry: the enemy's place in the formation at $8258. Exit: 0, or for a changed enemy its
; mark.
    %at($C12113, $C120F7)
BattleGfxReadEnemyShape:
    jsr.w BattleGfxReadShape
    lda.w picture_enemy_loop
    tax
    lda.w enemy_changed,x
    bne .L2
    lda.w picture_enemy_loop
    asl a
    tax
    lda.w picture_width
    sta.w enemy_size_tiles,x
    lda.w picture_height
    sta.w enemy_size_tiles+1,x
    phx
    rep #$20
    lda.w formation_enemy_numbers,x
    cmp.w #$0106
    bne .L1
    pha
    lda.w #$0E10
    sta.w enemy_size_tiles,x
    pla
.L1:
    tax
    lda.l enemy_foot_offsets,x
    plx
    and.w #$00FF
    sta.w enemy_foot_offset,x
    tdc
    sep #$20
.L2:
    rts

; @routine C1:2153 BattleGfxReadShape
; WHAT IT DOES: Fetches the shape of an enemy's picture, one bit for each tile that is not
; empty, and measures it.
; HOW: Shapes are 8 rows of 8 bits, or 16 rows of 16 for the large ones, in bank $D2 from
; the addresses at D2:A820 and D2:A822. Each row becomes a word at $822D, its first byte
; the left half. The height is the number of rows before the first empty one, the width
; the last column any row uses; neither may be more than $8257 and $8256 allow. A shape
; without a single tile would keep the column left at $0012.
; WAITS: no.
; Entry: the shape's number at $81AA, its flags at $81AC. Exit: the width at $8251 and
; $8252, and in A; the height at $8253; the reading place at $824D and $824E set to 0.
    %at($C12153, $C12137)
BattleGfxReadShape:
    tdc
    tax
.L1:
    sta.w shape_rows,x
    inx
    cpx.w #$0020
    bne .L1
    lda.w picture_flags
    and.b #$40
    bne .L3
    rep #$20
    lda.w picture_shape
    asl a
    asl a
    asl a
    clc
    adc.l small_shapes_address
    tax
    tdc
    sep #$20
    ldy.b zero_word
.L2:
    lda.l enemy_shape_bank,x
    sta.w shape_rows,y
    iny
    iny
    inx
    cpy.w #$0010
    bne .L2
    bra .L5
.L3:
    rep #$20
    lda.w picture_shape
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.l large_shapes_address
    tax
    tdc
    sep #$20
    ldy.b zero_word
.L4:
    lda.l enemy_shape_bank,x
    sta.w shape_rows,y
    iny
    inx
    cpy.w #$0020
    bne .L4
.L5:
    ldx.b zero_word
    rep #$20
    stz.b display_scratch_1
.L6:
    lda.w shape_rows,x
    beq .L7
    ora.b display_scratch_1
    sta.b display_scratch_1
    inx
    inx
    cpx.w #$0020
    bne .L6
.L7:
    ldy.b zero_word
    lda.b display_scratch_1
    xba
    sta.b display_scratch_1
.L8:
    asl.b display_scratch_1
    bcc .L9
    sty.b display_scratch_2
.L9:
    iny
    cpy.w #$0010
    bne .L8
    tdc
    sep #$20
    txa
    lsr a
    cmp.w picture_height_limit
    bcc .L10
    lda.w picture_height_limit
.L10:
    sta.w picture_height
    lda.b display_scratch_2
    inc a
    cmp.w picture_width_limit
    bcc .L11
    lda.w picture_width_limit
.L11:
    sta.w picture_width
    sta.w picture_columns_left
    stz.w shape_bits_left
    stz.w shape_row_next
    rts

; @routine C1:21FD BattleGfxNextShapeBit
; WHAT IT DOES: Reads the next bit of an enemy's shape: is there a tile here?
; HOW: Every 16 bits, or when $824D was set to 0 for a new row, the next word of the shape
; is taken to $8250 (left half) and the byte before it; $824E is its place in the shape.
; Both bytes shift left, and the bit that falls out is the answer.
; WAITS: no.
; Entry: the high byte of A, always 0, goes into the index. Exit: carry set for a tile.
    %at($C121FD, $C121E1)
BattleGfxNextShapeBit:
    lda.w shape_bits_left
    bne .L1
    lda.b #$10
    sta.w shape_bits_left
    lda.w shape_row_next
    tax
    lda.w shape_rows,x
    sta.w shape_row_high
    lda.w shape_rows+1,x
if !JP == 0
    sta.w shape_row_low
else
    sta.w member_colours_plain+162
endif
    inc.w shape_row_next
    inc.w shape_row_next
.L1:
    dec.w shape_bits_left
if !JP == 0
    asl.w shape_row_low
else
    asl.w member_colours_plain+162
endif
    rol.w shape_row_high
    rts

; @routine C1:2227 BattleGfxCopyTile
; WHAT IT DOES: Copies an enemy's next tile from ROM into the buffer.
; HOW: A tile of 16 colours is copied as it is, 32 bytes. One of 8 colours has 24: the
; first 16 as they are, then eight single bytes that each get an empty byte for the fourth
; plane. $8254 is how far into the picture the reading is.
; WAITS: no.
; Entry: Y is the tile's place in the row, the row begins at $0061. Exit: A is 0, Y the next
; tile's place.
    %at($C12227, $C1220B)
BattleGfxCopyTile:
    phy
    rep #$20
    tya
    clc
    adc.b enemy_picture_row_at
    sta.b display_scratch_1
    tdc
    sep #$20
    lda.w picture_flags
    bpl .L3
    rep #$20
    lda.w picture_read_place
    tay
    clc
    adc.w #$0018
    sta.w picture_read_place
    lda.w #$0008
    sta.b display_scratch_2
.L1:
    lda.b [enemy_picture_tiles],y
    sta.b (display_scratch_1)
    inc.b display_scratch_1
    inc.b display_scratch_1
    iny
    iny
    dec.b display_scratch_2
    bne .L1
    lda.w #$0008
    sta.b display_scratch_2
.L2:
    lda.b [enemy_picture_tiles],y
    and.w #$00FF
    sta.b (display_scratch_1)
    inc.b display_scratch_1
    inc.b display_scratch_1
    iny
    dec.b display_scratch_2
    bne .L2
    bra .L5
.L3:
    rep #$20
    lda.w picture_read_place
    tay
    clc
    adc.w #$0020
    sta.w picture_read_place
    lda.w #$0010
    sta.b display_scratch_2
.L4:
    lda.b [enemy_picture_tiles],y
    sta.b (display_scratch_1)
    inc.b display_scratch_1
    inc.b display_scratch_1
    iny
    iny
    dec.b display_scratch_2
    bne .L4
.L5:
    pla
    clc
    adc.w #$0020
    tay
    tdc
    sep #$20
    rts

; @routine C1:2299 BattleGfxBuildPicture
; WHAT IT DOES: Puts an enemy's picture together in the buffer, tile by tile.
; HOW: Row by row, 16 tiles of space to a row: where the shape has a bit the next tile of
; the picture is copied, elsewhere the space stays empty.
; WAITS: no.
; Entry: the shape and the size as C1:2153 leaves them, the high byte of A 0. Exit: 0.
    %at($C12299, $C1227D)
BattleGfxBuildPicture:
    ldy.b zero_word
.L1:
    jsr.w BattleGfxNextShapeBit
    bcc .L2
    jsr.w BattleGfxCopyTile
    bra .L3
.L2:
    rep #$20
    tya
    clc
    adc.w #$0020
    tay
    tdc
    sep #$20
.L3:
    dec.w picture_columns_left
    bne .L1
    stz.w shape_bits_left
    lda.w picture_width
    sta.w picture_columns_left
    rep #$20
    lda.b enemy_picture_row_at
    clc
    adc.w #$0200
    sta.b enemy_picture_row_at
    tdc
    sep #$20
    dec.w picture_height
    bne BattleGfxBuildPicture
    rts

; @routine C1:22D1 BattleGfxLoadEnemyPalettes
; WHAT IT DOES: Loads the enemies' colours, each different palette once, and tells every
; enemy which one is its own.
; HOW: The numbers at $8117 are gathered without repeats at $8123. Only the first three of
; them are loaded; an enemy whose palette is a fourth one gets the first. Each enemy's
; bytes at $80DB, $80DC and $8100 become its palette times 2, $31 and $20. The colours, 32
; bytes for two numbers of 16 each, go to the sprite palettes at $7F00.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C122D1, $C122B5)
BattleGfxLoadEnemyPalettes:
    rep #$20
    stz.b display_scratch_1
    ldx.b zero_word
.L1:
    lda.w enemy_palette_numbers,x
    cmp.w #$FFFF
    beq .L3
    ldy.b zero_word
.L2:
    cmp.w palettes_in_use,y
    beq .L3
    iny
    iny
    cpy.w #$000C
    bne .L2
    ldy.b display_scratch_1
    sta.w palettes_in_use,y
    iny
    iny
    sty.b display_scratch_1
.L3:
    inx
    inx
    cpx.w #$000C
    bne .L1
    ldx.b zero_word
.L4:
    lda.w enemy_palette_numbers,x
    ldy.b zero_word
.L5:
    cmp.w palettes_in_use,y
    beq .L6
    iny
    iny
    cpy.w #$0006
    bne .L5
    ldy.b zero_word
.L6:
    tya
    lsr a
    asl a
    sta.w enemy_sprite_flags,x
    lda.w #$0031
    sta.w enemy_layer,x
    lda.w #$0020
    sta.w enemy_layer_looks+1,x
    inx
    inx
    cpx.w #$000C
    bne .L4
    lda.w #ver($7F00,$7ED0)
    sta.b display_scratch_1
    ldy.b zero_word
.L7:
    lda.w palettes_in_use,y
    asl a
    asl a
    asl a
    asl a
    tax
    phy
    ldy.b zero_word
.L8:
    lda.l enemy_palette_colours,x
    sta.b (display_scratch_1),y
    inx
    inx
    iny
    iny
    cpy.w #$0020
    bne .L8
    lda.b display_scratch_1
    clc
    adc.w #$0020
    sta.b display_scratch_1
    ply
    iny
    iny
    cpy.w #$0006
    bne .L7
    tdc
    sep #$20
    rts
