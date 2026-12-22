; The last screen of the game: the words THE END with a picture behind them, and stars flying past.

; @routine E5:F400 EndingTheEnd
; WHAT IT DOES: The last screen of the game. On a black screen the words THE END rise into a box
; in the middle; a picture comes up inside the letters; the ending's song runs out; some twenty
; seconds later song 1 is heard and stars come up, flying out from the middle. They have flown
; since the start, but in black. It stays there until the machine is turned off.
; HOW: Takes the whole machine over: its own direct page at $0500, data bank 0, its own vertical
; blank interrupt at E5:FCDF by way of the jump at $1500. That interrupt sends the sprites and the
; two fading sets of 16 colours, makes the picture wave, moves a quarter of the stars and counts
; the frame in $0538. The letters are holes in the black front layer, so the picture behind shows
; through them. The windows are opened for the 24 lines of the box alone by a table at $1B00.
; Each colour is brought up by adding a step for red, green and blue, in 256ths, each frame: 128
; frames for the picture and 64 for the stars. Song 1 is asked for twice, at volume 0 and 1,200
; frames later at full volume; the note of the song now playing is set to none in between, so
; that the second request does not count as the song that is playing already.
; The first 128 stars are made before the place in the random table ($0500, a word) is cleared,
; so its high byte is what the map left there, and the first stars depend on it.
; WAITS: for the vertical blank throughout; for the song to reach its marks 1 and 2 (APUIO1) and
; to end (APUIO3 is 0); then for ever.
; Entry: nothing. Exit: none.
    %at($E5F400, $E5F400)
EndingTheEnd:
    clc
    xce
    sep #$20
    rep #$10
    lda.b #$00
    pha
    plb
    ldx.w #$0500
    phx
    pld
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    sei
    lda.b #$5C
    sta.w vblank_jump
    lda.b #$DF
    sta.w vblank_jump+1
    lda.b #$FC
    sta.w vblank_jump+2
    lda.b #$E5
    sta.w vblank_jump+3
    lda.b #$5C
    sta.w timer_jump
    lda.b #$15
    sta.w timer_jump+1
    lda.b #$FE
    sta.w timer_jump+2
    lda.b #$E5
    sta.w timer_jump+3
    lda.b #$00
    sta.w OBSEL
    lda.b #$01
    sta.w BGMODE
    lda.b #$00
    sta.w MOSAIC
    lda.b #$40
    sta.w BG1SC
    lda.b #$50
    sta.w BG2SC
    lda.b #$60
    sta.w BG3SC
    sta.w BG4SC
    lda.b #$00
    sta.w BG12NBA
    sta.w BG34NBA
    lda.b #$B6
    sta.w BG1HOFS
    lda.b #$00
    sta.w BG1HOFS
    lda.b #$A8
    sta.w BG1VOFS
    lda.b #$00
    sta.w BG1VOFS
    lda.b #$B2
    sta.w BG2HOFS
    lda.b #$00
    sta.w BG2HOFS
    lda.b #$AD
    sta.w BG2VOFS
    lda.b #$00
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
    lda.b #$00
    sta.w M7SEL
    sta.w M7A
    sta.w M7A
    sta.w M7B
    sta.w M7B
    sta.w M7C
    sta.w M7C
    sta.w M7D
    sta.w M7D
    sta.w M7X
    sta.w M7X
    sta.w M7Y
    sta.w M7Y
    lda.b #$33
    sta.w W12SEL
    lda.b #$00
    sta.w W34SEL
    lda.b #$08
    sta.w WOBJSEL
    lda.b #$4E
    sta.w WH0
    lda.b #$B1
    sta.w WH1
    lda.b #$00
    sta.w WH2
    sta.w WH3
    lda.b #$00
    sta.w WBGLOG
    lda.b #$00
    sta.w WOBJLOG
    lda.b #$13
    sta.w TM
    lda.b #$00
    sta.w TS
    lda.b #$13
    sta.w TMW
    lda.b #$00
    sta.w TSW
    lda.b #$02
    sta.w CGWSEL
    lda.b #$00
    sta.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
    lda.b #$00
    sta.w SETINI
    lda.b #$FF
    sta.w WRIO
    lda.b #$00
    sta.w WRMPYA
    sta.w WRMPYB
    sta.w WRDIVL
    sta.w WRDIVH
    sta.w WRDIVB
    sta.w HTIMEL
    sta.w HTIMEH
    sta.w VTIMEL
    sta.w VTIMEH
    sta.w MDMAEN
    sta.w HDMAEN
    lda.b #$00
    sta.w VMADDL
    sta.w VMADDH
    lda.b #$01
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    lda.b #$00
    sta.w A1T0L
    lda.b #$63
    sta.w A1T0H
    lda.b #$E9
    sta.w A1B0
    lda.b #$00
    sta.w DAS0L
    lda.b #$0D
    sta.w DAS0H
    lda.b #$01
    sta.w MDMAEN
    lda.b #$00
    sta.w A1T0L
    lda.b #$FE
    sta.w A1T0H
    lda.b #$C9
    sta.w A1B0
    lda.b #$00
    sta.w DAS0L
    lda.b #$01
    sta.w DAS0H
    lda.b #$01
    sta.w MDMAEN
    lda.b #$00
    sta.w CGADD
    lda.b #$00
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    lda.b #$00
    sta.w A1T0L
    lda.b #$FF
    sta.w A1T0H
    lda.b #$C9
    sta.w A1B0
    lda.b #$00
    sta.w DAS0L
    lda.b #$01
    sta.w DAS0H
    lda.b #$01
    sta.w MDMAEN
    lda.b #$00
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    lda.b #$00
    sta.w A1T0L
    lda.b #$FF
    sta.w A1T0H
    lda.b #$C9
    sta.w A1B0
    lda.b #$00
    sta.w DAS0L
    lda.b #$01
    sta.w DAS0H
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$0000
    txy
.L1:
    lda.l the_end_star_palette,x
    sta.b the_end_scratch
    and.b #$1F
    asl a
    asl a
    sta.w the_end_star_steps,y
    lda.l the_end_star_palette+1,x
    lsr a
    ror.b the_end_scratch
    lsr a
    ror.b the_end_scratch
    asl a
    asl a
    sta.w the_end_star_steps+4,y
    lda.b the_end_scratch
    and.b #$F8
    lsr a
    sta.w the_end_star_steps+2,y
    lda.b #$00
    sta.w the_end_star_levels,y
    sta.w the_end_star_levels+1,y
    sta.w the_end_star_levels+2,y
    sta.w the_end_star_levels+3,y
    sta.w the_end_star_levels+4,y
    sta.w the_end_star_levels+5,y
    sta.w the_end_star_colours,x
    sta.w the_end_star_colours+1,x
    iny
    iny
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L1
    ldx.w #$0000
    txy
.L2:
    lda.l the_end_picture_palette,x
    sta.b the_end_scratch
    and.b #$1F
    asl a
    sta.w the_end_picture_steps,y
    lda.l the_end_picture_palette+1,x
    lsr a
    ror.b the_end_scratch
    lsr a
    ror.b the_end_scratch
    asl a
    sta.w the_end_picture_steps+4,y
    lda.b the_end_scratch
    and.b #$F8
    lsr a
    lsr a
    sta.w the_end_picture_steps+2,y
    lda.b #$00
    sta.w the_end_picture_levels,y
    sta.w the_end_picture_levels+1,y
    sta.w the_end_picture_levels+2,y
    sta.w the_end_picture_levels+3,y
    sta.w the_end_picture_levels+4,y
    sta.w the_end_picture_levels+5,y
    sta.w the_end_picture_colours,x
    sta.w the_end_picture_colours+1,x
    iny
    iny
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L2
    ldx.w #$0000
    lda.b #$00
    sta.w VMADDL
    lda.b #$40
    sta.w VMADDH
.L3:
    lda.b #$06
    sta.w VMDATAL
    lda.b #$24
    sta.w VMDATAH
    inx
    cpx.w #$000D
    bne .L3
    ldx.w #$0000
    lda.b #$20
    sta.w VMADDL
    lda.b #$40
    sta.w VMADDH
.L4:
    lda.b #$06
    sta.w VMDATAL
    lda.b #$24
    sta.w VMDATAH
    inx
    cpx.w #$000D
    bne .L4
    ldx.w #$0000
    lda.b #$40
    sta.w VMADDL
    lda.b #$40
    sta.w VMADDH
.L5:
    lda.b #$06
    sta.w VMDATAL
    lda.b #$24
    sta.w VMDATAH
    inx
    cpx.w #$000D
    bne .L5
    lda.b #$60
    sta.w VMADDL
    lda.b #$40
    sta.w VMADDH
    lda.b #$00
.L6:
    sta.w VMDATAL
    pha
    lda.b #$24
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$0D
    bne .L6
    lda.b #$80
    sta.w VMADDL
    lda.b #$40
    sta.w VMADDH
    lda.b #$10
.L7:
    sta.w VMDATAL
    pha
    lda.b #$24
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$1D
    bne .L7
    lda.b #$A0
    sta.w VMADDL
    lda.b #$40
    sta.w VMADDH
    lda.b #$20
.L8:
    sta.w VMDATAL
    pha
    lda.b #$24
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$2D
    bne .L8
    lda.b #$00
    sta.w VMADDL
    lda.b #$50
    sta.w VMADDH
    lda.b #$30
.L9:
    sta.w VMDATAL
    pha
    lda.b #$2C
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$3E
    bne .L9
    lda.b #$20
    sta.w VMADDL
    lda.b #$50
    sta.w VMADDH
    lda.b #$40
.L10:
    sta.w VMDATAL
    pha
    lda.b #$2C
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$4E
    bne .L10
    lda.b #$40
    sta.w VMADDL
    lda.b #$50
    sta.w VMADDH
    lda.b #$50
.L11:
    sta.w VMDATAL
    pha
    lda.b #$2C
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$5E
    bne .L11
    lda.b #$60
    sta.w VMADDL
    lda.b #$50
    sta.w VMADDH
    lda.b #$60
.L12:
    sta.w VMDATAL
    pha
    lda.b #$2C
    sta.w VMDATAH
    pla
    inc a
    cmp.b #$6E
    bne .L12
    ldy.w #$0200
.L13:
    jsr.w EndingStarStart
    dey
    dey
    dey
    dey
    bne .L13
    ldx.w #$0020
.L14:
    stz.w bag_counts+150,x
    dex
    bne .L14
    lda.b #$57
    sta.w the_end_window_table
    lda.b #$18
    sta.w the_end_window_table+1
    lda.b #$10
    sta.w the_end_window_table+2
    lda.b #$18
    sta.w the_end_window_table+3
    lda.b #$4E
    sta.w the_end_window_table+4
    lda.b #$B1
    sta.w the_end_window_table+5
    lda.b #$01
    sta.w the_end_window_table+6
    lda.b #$18
    sta.w the_end_window_table+7
    lda.b #$10
    sta.w the_end_window_table+8
    lda.b #$00
    sta.w the_end_window_table+9
    ldx.w #$0002
    stx.b the_end_wait
    lda.b #$02
    sta.b the_end_unused_count
    lda.b #$80
    sta.w NMITIMEN
    lda.b #$A8
    sta.b the_end_letters_scroll
    stz.b the_end_wave_turn
    stz.b the_end_wave_turn+1
    lda.b #$01
    sta.b the_end_wave_wait
    stz.b the_end_random_place
    stz.b the_end_random_place+1
    stz.b the_end_frame_done
.L15:
    lda.b the_end_frame_done
    beq .L15
    lda.b #$0F
    sta.w INIDISP
.L16:
    lda.b the_end_frame_done
    beq .L16
    stz.b the_end_frame_done
    jsr.w EndingStarsRenew
    lda.w APUIO1
    beq .L16
.L17:
    lda.b the_end_frame_done
    beq .L17
    stz.b the_end_frame_done
    dec.b the_end_wait
    bne .L17
    lda.b #$02
    sta.b the_end_wait
    lda.b the_end_letters_scroll
    sta.w BG1VOFS
    lda.b #$00
    sta.w BG1VOFS
    lda.b the_end_letters_scroll
    inc a
    sta.b the_end_letters_scroll
    cmp.b #$C1
    bne .L17
.L18:
    lda.b the_end_frame_done
    beq .L18
    stz.b the_end_frame_done
    jsr.w EndingStarsRenew
    lda.b #$02
    cmp.w APUIO1
    bne .L18
    lda.b #$80
    sta.b the_end_fade_left
.L19:
    lda.b the_end_frame_done
    beq .L19
    stz.b the_end_frame_done
    ldx.w #$0000
    txy
.L20:
    lda.w the_end_picture_steps,y
    clc
    adc.w the_end_picture_levels,y
    sta.w the_end_picture_levels,y
    lda.b #$00
    adc.w the_end_picture_levels+1,y
    sta.w the_end_picture_levels+1,y
    sta.b the_end_red
    lda.w the_end_picture_steps+4,y
    clc
    adc.w the_end_picture_levels+4,y
    sta.w the_end_picture_levels+4,y
    lda.b #$00
    adc.w the_end_picture_levels+5,y
    sta.w the_end_picture_levels+5,y
    sta.w the_end_picture_colours+1,x
    lda.w the_end_picture_steps+2,y
    clc
    adc.w the_end_picture_levels+2,y
    sta.w the_end_picture_levels+2,y
    lda.b #$00
    adc.w the_end_picture_levels+3,y
    sta.w the_end_picture_levels+3,y
    asl a
    asl a
    asl a
    asl a
    rol.w the_end_picture_colours+1,x
    asl a
    rol.w the_end_picture_colours+1,x
    ora.b the_end_red
    sta.w the_end_picture_colours,x
    iny
    iny
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L20
    jsr.w EndingStarsRenew
    dec.b the_end_fade_left
    bne .L19
.L21:
    lda.b the_end_frame_done
    beq .L21
    stz.b the_end_frame_done
    jsr.w EndingStarsRenew
    lda.w APUIO3
    bne .L21
    lda.b #$10
    sta.w sound_command
    lda.b #$01
    sta.w sound_operand_1
    lda.b #$00
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$FF
    sta.w sound_playing_song
    ldx.w #$04B0
    stx.b the_end_wait
    lda.b #$40
    sta.b the_end_fade_left
.L22:
    lda.b the_end_frame_done
    beq .L22
    stz.b the_end_frame_done
    jsr.w EndingStarsRenew
    ldx.b the_end_wait
    dex
    stx.b the_end_wait
    bne .L22
    lda.b #$10
    sta.w sound_command
    lda.b #$01
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$40
    sta.b the_end_fade_left
.L23:
    lda.b the_end_frame_done
    beq .L23
    stz.b the_end_frame_done
    ldx.w #$0000
    txy
.L24:
    lda.w the_end_star_steps,y
    clc
    adc.w the_end_star_levels,y
    sta.w the_end_star_levels,y
    lda.b #$00
    adc.w the_end_star_levels+1,y
    sta.w the_end_star_levels+1,y
    sta.b the_end_red
    lda.w the_end_star_steps+4,y
    clc
    adc.w the_end_star_levels+4,y
    sta.w the_end_star_levels+4,y
    lda.b #$00
    adc.w the_end_star_levels+5,y
    sta.w the_end_star_levels+5,y
    sta.w the_end_star_colours+1,x
    lda.w the_end_star_steps+2,y
    clc
    adc.w the_end_star_levels+2,y
    sta.w the_end_star_levels+2,y
    lda.b #$00
    adc.w the_end_star_levels+3,y
    sta.w the_end_star_levels+3,y
    asl a
    asl a
    asl a
    asl a
    rol.w the_end_star_colours+1,x
    asl a
    rol.w the_end_star_colours+1,x
    ora.b the_end_red
    sta.w the_end_star_colours,x
    iny
    iny
    iny
    iny
    iny
    iny
    inx
    inx
    cpx.w #$0020
    bne .L24
    jsr.w EndingStarsRenew
    dec.b the_end_fade_left
    bne .L23
.L25:
    lda.b the_end_frame_done
    beq .L25
    stz.b the_end_frame_done
    jsr.w EndingStarsRenew
    bra .L25
