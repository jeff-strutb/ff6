; At reset: the sound program and what goes with it, sent through the sound processor's boot program.

; @routine C5:0000 SoundDoorStart
; WHAT IT DOES: Door to the routine that starts the sound processor.
; HOW: A jump at a fixed place at the head of the bank.
; WAITS: for the sound processor, as SoundStart does.
; Entry: nothing. Exit: nothing.
    %at($C50000, $C50000)
SoundDoorStart:
    jmp.w SoundStart

; @routine C5:0034 SoundStart
; WHAT IT DOES: Brings the sound processor up at reset: sends it the sound program, the game's
; effects and the eight samples that are always there, starts it, and sets up the S-CPU's
; record of what the sound processor holds.
; HOW: Writes $FF and $F0 to ports 0 and 1 until the boot program's $AA and $BB show: after a
; reset button the sound program is still running, and that pair sends it back to the boot program.
; Six blocks follow, their ROM addresses at C5:0010 and their targets at C5:001C: program
; to $0200, effects to $2C00, samples to $4800, their directory to $1B00, envelopes to $1A80,
; tunings to $1A00. Each has its length in front. Then the boot program is told to
; jump to $0200. $7E:1300 to $13FF is cleared from the top down, the song now playing is
; set to $FF for none, and the first free place for a song's samples is put after the fixed ones. The
; echo delay starts at 5, which puts the start of the echo buffer, the samples' limit, at $CD00.
; WAITS: for the sound processor after every byte, without a limit; then a short fixed pause.
; Entry: nothing. Exit: nothing; every register is as it was.
    %at($C50034, $C50034)
SoundStart:
    phb
    phd
    php
    rep #$20
    rep #$10
    pha
    phx
    phy
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$1300
    phx
    pld
    ldx.w #$BBAA
    ldy.w #$F0FF
.L1:
    sty.w APUIO0
    cpx.w APUIO0
    bne .L1
    ldx.w #$0000
    lda.l sound_boot_targets
    sta.w APUIO2
    lda.l sound_boot_targets+1
    sta.w APUIO3
    lda.b #$CC
    sta.w APUIO1
    sta.w APUIO0
.L2:
    cmp.w APUIO0
    bne .L2
.L3:
    lda.b #$00
    xba
    lda.l sound_boot_blocks,x
    sta.b sound_data_pointer
    lda.l sound_boot_blocks+1,x
    sta.b sound_data_pointer+1
    lda.b #$C5
    sta.b sound_data_pointer+2
    ldy.w #$0000
    lda.b [sound_data_pointer],y
    clc
    adc.b #$02
    sta.b sound_length_scratch
    iny
    lda.b [sound_data_pointer],y
    adc.b #$00
    sta.b sound_length_scratch+1
    iny
.L4:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    xba
    sta.w APUIO0
.L5:
    cmp.w APUIO0
    bne .L5
    inc a
    xba
    iny
    cpy.b sound_length_scratch
    bne .L4
    xba
    inc a
    inc a
    inc a
    bne .L6
    inc a
.L6:
    inx
    inx
    cpx.w #$000C
    beq .L8
    xba
    lda.l sound_boot_targets,x
    sta.w APUIO2
    lda.l sound_boot_targets+1,x
    sta.w APUIO3
    xba
    sta.w APUIO1
    sta.w APUIO0
.L7:
    cmp.w APUIO0
    bne .L7
    bra .L3
.L8:
    ldy.w #$0200
    sty.w APUIO2
    xba
    lda.b #$00
    sta.w APUIO1
    xba
    sta.w APUIO0
.L9:
    cmp.w APUIO0
    bne .L9
    xba
    sta.w APUIO0
    ldx.w #$0100
.L10:
    sta.w sound_area_base,x
    dex
    bne .L10
    lda.b #$FF
    sta.b sound_playing_song
    rep #$20
    lda.l sound_fixed_samples_length
    clc
    adc.w #$4800
    sta.b sound_song_samples_start
    sta.b sound_loaded_addresses
    ldx.w #$0800
.L11:
    dex
    bne .L11
    sep #$20
    lda.b #$00
    sta.b sound_start_mark_low
    lda.b #$C5
    sta.b sound_start_mark_high
    lda.b #$05
    sta.b sound_echo_delay
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    clc
    adc.b #$F5
    sta.b sound_echo_start+1
    stz.b sound_echo_start
    bra SoundRequestDone
