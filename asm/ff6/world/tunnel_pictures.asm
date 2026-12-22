; The ride through the tunnel: loading it, its pictures in all sizes, and drawing a frame.

; @routine EE:8C48 WorldTunnelRideSetUp
; WHAT IT DOES: Loads the ride through the tunnel, at its start or after a battle on the way, and
; starts it.
; HOW: After a battle the direct page kept at $0A00 comes back and the place in the list of
; pieces, $34, goes one piece back; at the start the field's variables are put aside. Then the
; music, the palettes, the sprites, the tunnel's pictures, unpacked to $7E:A000 and spread out
; into all sizes, and the tables that say where they go. The turning layer gets 256 tiles of one
; colour each, so that a tile in its map is a dot of the picture, and an empty map. The two halves
; of the tunnel's table are filled from the next two pieces, the half in bit 5 of $36 first.
; WAITS: as the ride does.
; Entry: nothing. Exit: nothing.
    %at($EE8C48, $EE8C42)
WorldTunnelRideSetUp:
    sep #$20
    rep #$10
    lda.b #$80
    sta.w INIDISP
    jsr.w WorldClearRegisters
    stz.b world_heading
    stz.b world_heading+1
    lda.w world_flags
    bit.b #$02
    beq .L1
    jsr.w WorldDirectPageBack
    lda.b world_place_x
    sec
    sbc.b #$05
    sta.b world_place_x
    bra .L2
.L1:
    jsr.w WorldKeepFieldState
.L2:
    lda.b #$10
    sta.w sound_command
    lda.l tunnel_song
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
    sep #$20
    lda.l tunnel_colours_pointer
    sta.b world_scratch_long_1
    lda.l tunnel_colours_pointer+1
    sta.b world_scratch_long_1+1
    lda.l tunnel_colours_pointer+2
    sta.b world_scratch_long_1+2
    jsr.w WorldLoadColours
    lda.l world_party_sprites_1
    sta.b world_unpack_from
    lda.l world_party_sprites_1+1
    sta.b world_unpack_from+1
    lda.l world_party_sprites_1+2
    sta.b world_unpack_from+2
    ldx.w #$2000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldSendSpriteGraphics
    lda.l tunnel_pictures_pointer
    sta.b world_unpack_from
    lda.l tunnel_pictures_pointer+1
    sta.b world_unpack_from+1
    lda.l tunnel_pictures_pointer+2
    sta.b world_unpack_from+2
    ldx.w #$A000
    stx.b world_unpack_to
    lda.b #$7E
    sta.b world_unpack_to+2
    jsr.w WorldUnpack
    jsr.w WorldTunnelSpreadPictures
    ldx.w #$DD00
    stx.b world_scratch_long_1
    lda.b #$D8
    sta.b world_scratch_long_1+2
    jsr.w WorldCopyThroughVram
    jsr.w WorldMakeSolidTiles
    ldx.w #$1808
    stx.w DMAP0
    ldx.w #$0058
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    ldx.w #$4000
    stx.w DAS0L
    stz.b world_scratch_1
    stz.w VMAIN
    stz.w VMADDL
    stz.w VMADDH
    lda.b #$01
    sta.w MDMAEN
    rep #$30
    lda.b trench_row
    and.w #$0020
    pha
    sta.b world_scratch_1
    lda.b world_place_x
    sta.b world_scratch_7
    jsr.w WorldTrenchLoadStep
    lda.b world_place_x
    clc
    adc.w #$0005
    sta.b world_place_x
    pla
    sta.b world_scratch_1
    lda.w #$0020
    sec
    sbc.b world_scratch_1
    sta.b world_scratch_1
    lda.b world_place_x
    sta.b world_scratch_7
    jsr.w WorldTrenchLoadStep
    lda.b world_place_x
    clc
    adc.w #$0005
    sta.b world_place_x
    jmp.w WorldStartTunnelRide

; @routine EE:9A05 WorldTunnelSpreadPictures
; WHAT IT DOES: Spreads the tunnel's pictures out to a byte a dot, and makes mirror images of the
; first twelve.
; HOW: Each of 29 pictures comes in twelve sizes, square, of 16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4
; and 3 dots. Packed, each is a byte with its palette in the upper half and then two dots a byte,
; the upper half first; an odd last dot has a byte of its own, whose lower half is skipped. The
; numbers of dots are at EE:99D1. A dot of colour 0 stays 0. The result begins at $7E:2000. Then
; every row of the first 12 pictures is copied backward over the last 12, from $7E:68D9 on, with
; the widths at EE:99EB.
; WAITS: no.
; Entry: the packed pictures at $7E:A000. Exit: nothing.
    %at($EE9A05, $EE99FC)
WorldTunnelSpreadPictures:
    php
    phb
    phd
    rep #$30
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$2000
    stx.b WMADDL
    lda.b #$7E
    sta.b WMADDH
    lda.b #$7E
    pha
    plb
    ldy.w #$0000
    lda.b #$1D
    sta.w world_loop_count_1
.L1:
    ldx.w #$0018
    stx.w world_loop_count_2
.L2:
    rep #$20
    stz.w world_scratch_2
    ldx.w world_loop_count_2
    lda.l tunnel_picture_dots,x
    bit.w #$0001
    beq .L3
    inc.w world_scratch_2
.L3:
    lsr a
    tax
    sep #$20
    lda.w tunnel_pictures_packed,y
    sta.w world_scratch_1
    iny
.L4:
    lda.w tunnel_pictures_packed,y
    and.b #$F0
    beq .L5
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w world_scratch_1
    sta.b WMDATA
    bra .L6
.L5:
    stz.b WMDATA
.L6:
    lda.w tunnel_pictures_packed,y
    and.b #$0F
    beq .L7
    ora.w world_scratch_1
    sta.b WMDATA
    bra .L8
.L7:
    stz.b WMDATA
.L8:
    iny
    dex
    bne .L4
    lda.w world_scratch_2
    beq .L11
    lda.w tunnel_pictures_packed,y
    and.b #$F0
    beq .L9
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w world_scratch_1
    sta.b WMDATA
    bra .L10
.L9:
    stz.b WMDATA
.L10:
    iny
.L11:
    dec.w world_loop_count_2
    dec.w world_loop_count_2
    bne .L2
    dec.w world_loop_count_1
    bne .L1
    rep #$20
    lda.w #$68D9
    sta.b WMADDL
    sep #$20
    ldy.w #$0000
    ldx.w #$000C
    stx.w world_loop_count_1
.L12:
    ldx.w #$0018
    stx.w world_loop_count_2
.L13:
    ldx.w world_loop_count_2
    lda.l tunnel_picture_widths,x
    sta.w world_scratch_1
.L14:
    rep #$21
    ldx.w world_loop_count_2
    lda.l tunnel_picture_widths,x
    sta.w world_scratch_2
    tya
    adc.l tunnel_picture_widths,x
    tax
    tay
    sep #$20
.L15:
    lda.w tunnel_pictures_base,x
    sta.b WMDATA
    dex
    dec.w world_scratch_2
    bne .L15
    dec.w world_scratch_1
    bne .L14
    dec.w world_loop_count_2
    dec.w world_loop_count_2
    bne .L13
    dec.w world_loop_count_1
    bne .L12
    pld
    plb
    plp
    rts

; @routine EE:9F14 WorldTunnelDraw
; WHAT IT DOES: Draws one frame of the ride through the tunnel: clears the picture and puts all
; the pieces of the tunnel in it, from the far end to the near one.
; HOW: The picture is 80 by 80 dots at $7F:9618, 256 bytes a row; the interrupts send it to the
; map of the turning layer. The list at $7F:0000 has four bytes an entry: the place of the
; picture's bottom row and the row of the table at $7F:0800 that says where the picture stands in
; its twelve sizes. Place 0 is no picture. Entries $01E0 to $05FF are drawn, in runs of one size
; that grows from 4 dots to 16, so that near pieces cover far ones; sizes 13 and 15 are not there,
; and size 3 and the entries before $01E0 are not used. $24 and $FA are 0 while the frame is
; drawn; $24 is 1 when it is ready to be sent.
; WAITS: no.
; Entry: the list and the table set up, the pictures at $7E:2000. Exit: nothing.
    %at($EE9F14, $EE9F0B)
WorldTunnelDraw:
    phb
    php
    phd
    sep #$20
    lda.b #$7F
    pha
    plb
    lda.b #$00
    sta.l WMADDH
    lda.b #$00
    sta.l bank0(world_frames_passed)
    sta.l bank0(world_vblank_word_1)
    rep #$30
    lda.w #$2100
    tcd
    ldx.w #$0000
.L1:
    stz.w tunnel_frame,x
    stz.w tunnel_frame+2,x
    stz.w tunnel_frame+4,x
    stz.w tunnel_frame+6,x
    stz.w tunnel_frame+8,x
    stz.w tunnel_frame+10,x
    stz.w tunnel_frame+12,x
    stz.w tunnel_frame+14,x
    stz.w tunnel_frame+16,x
    stz.w tunnel_frame+18,x
    stz.w tunnel_frame+20,x
    stz.w tunnel_frame+22,x
    stz.w tunnel_frame+24,x
    stz.w tunnel_frame+26,x
    stz.w tunnel_frame+28,x
    stz.w tunnel_frame+30,x
    stz.w tunnel_frame+32,x
    stz.w tunnel_frame+34,x
    stz.w tunnel_frame+36,x
    stz.w tunnel_frame+38,x
    stz.w tunnel_frame+40,x
    stz.w tunnel_frame+42,x
    stz.w tunnel_frame+44,x
    stz.w tunnel_frame+46,x
    stz.w tunnel_frame+48,x
    stz.w tunnel_frame+50,x
    stz.w tunnel_frame+52,x
    stz.w tunnel_frame+54,x
    stz.w tunnel_frame+56,x
    stz.w tunnel_frame+58,x
    stz.w tunnel_frame+60,x
    stz.w tunnel_frame+62,x
    stz.w tunnel_frame+64,x
    stz.w tunnel_frame+66,x
    stz.w tunnel_frame+68,x
    stz.w tunnel_frame+70,x
    stz.w tunnel_frame+72,x
    stz.w tunnel_frame+74,x
    stz.w tunnel_frame+76,x
    stz.w tunnel_frame+78,x
    txa
    clc
    adc.w #$0100
    tax
    cmp.w #$5000
    beq .L2
    jmp.w .L1
.L2:
    ldy.w #$01E0
.L3:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+20,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L9
    sty.w tunnel_draw_entry
    ldy.w #$0004
.L4:
    sep #$20
    lda.b WMDATA
    beq .L5
    sta.w tunnel_dot_origins+6,x
.L5:
    lda.b WMDATA
    beq .L6
    sta.w tunnel_dot_origins+7,x
.L6:
    lda.b WMDATA
    beq .L7
    sta.w tunnel_dot_origins+8,x
.L7:
    lda.b WMDATA
    beq .L8
    sta.w tunnel_dot_origins+9,x
.L8:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L4
    ldy.w tunnel_draw_entry
.L9:
    iny
    iny
    iny
    iny
    cpy.w #$0300
    bne .L3
.L10:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+18,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L17
    sty.w tunnel_draw_entry
    ldy.w #$0005
.L11:
    sep #$20
    lda.b WMDATA
    beq .L12
    sta.w tunnel_dot_origins+5,x
.L12:
    lda.b WMDATA
    beq .L13
    sta.w tunnel_dot_origins+6,x
.L13:
    lda.b WMDATA
    beq .L14
    sta.w tunnel_dot_origins+7,x
.L14:
    lda.b WMDATA
    beq .L15
    sta.w tunnel_dot_origins+8,x
.L15:
    lda.b WMDATA
    beq .L16
    sta.w tunnel_dot_origins+9,x
.L16:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L11
    ldy.w tunnel_draw_entry
.L17:
    iny
    iny
    iny
    iny
    cpy.w #$03C0
    bne .L10
.L18:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+16,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L26
    sty.w tunnel_draw_entry
    ldy.w #$0006
.L19:
    sep #$20
    lda.b WMDATA
    beq .L20
    sta.w tunnel_dot_origins+5,x
.L20:
    lda.b WMDATA
    beq .L21
    sta.w tunnel_dot_origins+6,x
.L21:
    lda.b WMDATA
    beq .L22
    sta.w tunnel_dot_origins+7,x
.L22:
    lda.b WMDATA
    beq .L23
    sta.w tunnel_dot_origins+8,x
.L23:
    lda.b WMDATA
    beq .L24
    sta.w tunnel_dot_origins+9,x
.L24:
    lda.b WMDATA
    beq .L25
    sta.w tunnel_dot_origins+10,x
.L25:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L19
    ldy.w tunnel_draw_entry
.L26:
    iny
    iny
    iny
    iny
    cpy.w #$0420
    bne .L18
.L27:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+14,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L36
    sty.w tunnel_draw_entry
    ldy.w #$0007
.L28:
    sep #$20
    lda.b WMDATA
    beq .L29
    sta.w tunnel_dot_origins+4,x
.L29:
    lda.b WMDATA
    beq .L30
    sta.w tunnel_dot_origins+5,x
.L30:
    lda.b WMDATA
    beq .L31
    sta.w tunnel_dot_origins+6,x
.L31:
    lda.b WMDATA
    beq .L32
    sta.w tunnel_dot_origins+7,x
.L32:
    lda.b WMDATA
    beq .L33
    sta.w tunnel_dot_origins+8,x
.L33:
    lda.b WMDATA
    beq .L34
    sta.w tunnel_dot_origins+9,x
.L34:
    lda.b WMDATA
    beq .L35
    sta.w tunnel_dot_origins+10,x
.L35:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L28
    ldy.w tunnel_draw_entry
.L36:
    iny
    iny
    iny
    iny
    cpy.w #$0480
    bne .L27
.L37:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+12,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L47
    sty.w tunnel_draw_entry
    ldy.w #$0008
.L38:
    sep #$20
    lda.b WMDATA
    beq .L39
    sta.w tunnel_dot_origins+4,x
.L39:
    lda.b WMDATA
    beq .L40
    sta.w tunnel_dot_origins+5,x
.L40:
    lda.b WMDATA
    beq .L41
    sta.w tunnel_dot_origins+6,x
.L41:
    lda.b WMDATA
    beq .L42
    sta.w tunnel_dot_origins+7,x
.L42:
    lda.b WMDATA
    beq .L43
    sta.w tunnel_dot_origins+8,x
.L43:
    lda.b WMDATA
    beq .L44
    sta.w tunnel_dot_origins+9,x
.L44:
    lda.b WMDATA
    beq .L45
    sta.w tunnel_dot_origins+10,x
.L45:
    lda.b WMDATA
    beq .L46
    sta.w tunnel_dot_origins+11,x
.L46:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L38
    ldy.w tunnel_draw_entry
.L47:
    iny
    iny
    iny
    iny
    cpy.w #$04E0
    bne .L37
.L48:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+10,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L59
    sty.w tunnel_draw_entry
    ldy.w #$0009
.L49:
    sep #$20
    lda.b WMDATA
    beq .L50
    sta.w tunnel_dot_origins+3,x
.L50:
    lda.b WMDATA
    beq .L51
    sta.w tunnel_dot_origins+4,x
.L51:
    lda.b WMDATA
    beq .L52
    sta.w tunnel_dot_origins+5,x
.L52:
    lda.b WMDATA
    beq .L53
    sta.w tunnel_dot_origins+6,x
.L53:
    lda.b WMDATA
    beq .L54
    sta.w tunnel_dot_origins+7,x
.L54:
    lda.b WMDATA
    beq .L55
    sta.w tunnel_dot_origins+8,x
.L55:
    lda.b WMDATA
    beq .L56
    sta.w tunnel_dot_origins+9,x
.L56:
    lda.b WMDATA
    beq .L57
    sta.w tunnel_dot_origins+10,x
.L57:
    lda.b WMDATA
    beq .L58
    sta.w tunnel_dot_origins+11,x
.L58:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L49
    ldy.w tunnel_draw_entry
.L59:
    iny
    iny
    iny
    iny
    cpy.w #$0510
    bne .L48
.L60:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+8,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L72
    sty.w tunnel_draw_entry
    ldy.w #$000A
.L61:
    sep #$20
    lda.b WMDATA
    beq .L62
    sta.w tunnel_dot_origins+3,x
.L62:
    lda.b WMDATA
    beq .L63
    sta.w tunnel_dot_origins+4,x
.L63:
    lda.b WMDATA
    beq .L64
    sta.w tunnel_dot_origins+5,x
.L64:
    lda.b WMDATA
    beq .L65
    sta.w tunnel_dot_origins+6,x
.L65:
    lda.b WMDATA
    beq .L66
    sta.w tunnel_dot_origins+7,x
.L66:
    lda.b WMDATA
    beq .L67
    sta.w tunnel_dot_origins+8,x
.L67:
    lda.b WMDATA
    beq .L68
    sta.w tunnel_dot_origins+9,x
.L68:
    lda.b WMDATA
    beq .L69
    sta.w tunnel_dot_origins+10,x
.L69:
    lda.b WMDATA
    beq .L70
    sta.w tunnel_dot_origins+11,x
.L70:
    lda.b WMDATA
    beq .L71
    sta.w tunnel_dot_origins+12,x
.L71:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L61
    ldy.w tunnel_draw_entry
.L72:
    iny
    iny
    iny
    iny
    cpy.w #$0540
    bne .L60
.L73:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+6,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L86
    sty.w tunnel_draw_entry
    ldy.w #$000B
.L74:
    sep #$20
    lda.b WMDATA
    beq .L75
    sta.w tunnel_dot_origins+2,x
.L75:
    lda.b WMDATA
    beq .L76
    sta.w tunnel_dot_origins+3,x
.L76:
    lda.b WMDATA
    beq .L77
    sta.w tunnel_dot_origins+4,x
.L77:
    lda.b WMDATA
    beq .L78
    sta.w tunnel_dot_origins+5,x
.L78:
    lda.b WMDATA
    beq .L79
    sta.w tunnel_dot_origins+6,x
.L79:
    lda.b WMDATA
    beq .L80
    sta.w tunnel_dot_origins+7,x
.L80:
    lda.b WMDATA
    beq .L81
    sta.w tunnel_dot_origins+8,x
.L81:
    lda.b WMDATA
    beq .L82
    sta.w tunnel_dot_origins+9,x
.L82:
    lda.b WMDATA
    beq .L83
    sta.w tunnel_dot_origins+10,x
.L83:
    lda.b WMDATA
    beq .L84
    sta.w tunnel_dot_origins+11,x
.L84:
    lda.b WMDATA
    beq .L85
    sta.w tunnel_dot_origins+12,x
.L85:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L74
    ldy.w tunnel_draw_entry
.L86:
    iny
    iny
    iny
    iny
    cpy.w #$0570
    bne .L73
.L87:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+4,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L101
    sty.w tunnel_draw_entry
    ldy.w #$000C
.L88:
    sep #$20
    lda.b WMDATA
    beq .L89
    sta.w tunnel_dot_origins+2,x
.L89:
    lda.b WMDATA
    beq .L90
    sta.w tunnel_dot_origins+3,x
.L90:
    lda.b WMDATA
    beq .L91
    sta.w tunnel_dot_origins+4,x
.L91:
    lda.b WMDATA
    beq .L92
    sta.w tunnel_dot_origins+5,x
.L92:
    lda.b WMDATA
    beq .L93
    sta.w tunnel_dot_origins+6,x
.L93:
    lda.b WMDATA
    beq .L94
    sta.w tunnel_dot_origins+7,x
.L94:
    lda.b WMDATA
    beq .L95
    sta.w tunnel_dot_origins+8,x
.L95:
    lda.b WMDATA
    beq .L96
    sta.w tunnel_dot_origins+9,x
.L96:
    lda.b WMDATA
    beq .L97
    sta.w tunnel_dot_origins+10,x
.L97:
    lda.b WMDATA
    beq .L98
    sta.w tunnel_dot_origins+11,x
.L98:
    lda.b WMDATA
    beq .L99
    sta.w tunnel_dot_origins+12,x
.L99:
    lda.b WMDATA
    beq .L100
    sta.w tunnel_dot_origins+13,x
.L100:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L88
    ldy.w tunnel_draw_entry
.L101:
    iny
    iny
    iny
    iny
    cpy.w #$05A0
    bne .L87
.L102:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table+2,x
    sta.b WMADDL
    ldx.w world_map,y
    beq .L118
    sty.w tunnel_draw_entry
    ldy.w #$000E
.L103:
    sep #$20
    lda.b WMDATA
    beq .L104
    sta.w tunnel_dot_origins+1,x
.L104:
    lda.b WMDATA
    beq .L105
    sta.w tunnel_dot_origins+2,x
.L105:
    lda.b WMDATA
    beq .L106
    sta.w tunnel_dot_origins+3,x
.L106:
    lda.b WMDATA
    beq .L107
    sta.w tunnel_dot_origins+4,x
.L107:
    lda.b WMDATA
    beq .L108
    sta.w tunnel_dot_origins+5,x
.L108:
    lda.b WMDATA
    beq .L109
    sta.w tunnel_dot_origins+6,x
.L109:
    lda.b WMDATA
    beq .L110
    sta.w tunnel_dot_origins+7,x
.L110:
    lda.b WMDATA
    beq .L111
    sta.w tunnel_dot_origins+8,x
.L111:
    lda.b WMDATA
    beq .L112
    sta.w tunnel_dot_origins+9,x
.L112:
    lda.b WMDATA
    beq .L113
    sta.w tunnel_dot_origins+10,x
.L113:
    lda.b WMDATA
    beq .L114
    sta.w tunnel_dot_origins+11,x
.L114:
    lda.b WMDATA
    beq .L115
    sta.w tunnel_dot_origins+12,x
.L115:
    lda.b WMDATA
    beq .L116
    sta.w tunnel_dot_origins+13,x
.L116:
    lda.b WMDATA
    beq .L117
    sta.w tunnel_dot_origins+14,x
.L117:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L103
    ldy.w tunnel_draw_entry
.L118:
    iny
    iny
    iny
    iny
    cpy.w #$05D0
    beq .L119
    jmp.w .L102
.L119:
    ldx.w world_map+2,y
    lda.w tunnel_picture_table,x
    sta.b WMADDL
    ldx.w world_map,y
    bne .L120
    jmp.w .L138
.L120:
    sty.w tunnel_draw_entry
    ldy.w #$0010
.L121:
    sep #$20
    lda.b WMDATA
    beq .L122
    sta.w tunnel_dot_origins,x
.L122:
    lda.b WMDATA
    beq .L123
    sta.w tunnel_dot_origins+1,x
.L123:
    lda.b WMDATA
    beq .L124
    sta.w tunnel_dot_origins+2,x
.L124:
    lda.b WMDATA
    beq .L125
    sta.w tunnel_dot_origins+3,x
.L125:
    lda.b WMDATA
    beq .L126
    sta.w tunnel_dot_origins+4,x
.L126:
    lda.b WMDATA
    beq .L127
    sta.w tunnel_dot_origins+5,x
.L127:
    lda.b WMDATA
    beq .L128
    sta.w tunnel_dot_origins+6,x
.L128:
    lda.b WMDATA
    beq .L129
    sta.w tunnel_dot_origins+7,x
.L129:
    lda.b WMDATA
    beq .L130
    sta.w tunnel_dot_origins+8,x
.L130:
    lda.b WMDATA
    beq .L131
    sta.w tunnel_dot_origins+9,x
.L131:
    lda.b WMDATA
    beq .L132
    sta.w tunnel_dot_origins+10,x
.L132:
    lda.b WMDATA
    beq .L133
    sta.w tunnel_dot_origins+11,x
.L133:
    lda.b WMDATA
    beq .L134
    sta.w tunnel_dot_origins+12,x
.L134:
    lda.b WMDATA
    beq .L135
    sta.w tunnel_dot_origins+13,x
.L135:
    lda.b WMDATA
    beq .L136
    sta.w tunnel_dot_origins+14,x
.L136:
    lda.b WMDATA
    beq .L137
    sta.w tunnel_dot_origins+15,x
.L137:
    rep #$21
    txa
    sbc.w #$00FF
    tax
    dey
    bne .L121
    ldy.w tunnel_draw_entry
.L138:
    iny
    iny
    iny
    iny
    cpy.w #$0600
    beq .L139
    jmp.w .L119
.L139:
    lda.w #$0001
    sta.l bank0(world_frames_passed)
    pld
    plp
    plb
    rts
