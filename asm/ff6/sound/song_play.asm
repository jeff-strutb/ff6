; Playing a song: what it needs of samples, what the sound processor has, and making room for the rest.

; @routine C5:0180 SoundPlaySong
; WHAT IT DOES: Starts a song. Works out which samples it needs that the sound processor does not
; have yet, makes room for them, sends them, and goes on to send the song itself.
; HOW: Nothing happens if the song is playing already or its number is too high. If the
; song before was so long that it ran over the effects at $2C00, they are sent again first, except
; from song $53 to $54, which are both that long. The command is then sent and the
; sound program waits for data. The song's 16 sample numbers (C5:3F95, 0 for none) are held against the 32
; samples loaded at most, listed at $1320 with their lengths at $1360 and addresses at $13A0. If the missing
; ones would reach into the echo buffer, samples the song does not use are dropped
; from the list and the sound program moves the rest together (block kind 7: source, target, length).
; Whether they fit after that is not looked at again, nor whether the list of 32 runs over.
; WAITS: for the sound program after every step, without a limit.
; Entry: command, song and volume in $1300 to $1302; s1 and s3 are the caller's Y and A.
; Exit: nothing.
    %at($C50180, $C50180)
SoundPlaySong:
    sep #$20
    lda.b sound_operand_1
    cmp.b sound_playing_song
    beq SoundRequestDone
    cmp.l sound_song_count
    bcs SoundRequestDone
    jsr.w SoundKeepSongAside
    lda.b sound_operand_1
    cmp.b #$54
    bne .L1
    lda.b sound_playing_song
    cmp.b #$53
    beq .L2
.L1:
    lda.b sound_effects_gone
    beq .L2
    jsr.w SoundSendEffects
.L2:
    sep #$20
    lda.b sound_operand_2
    sta.w APUIO2
    lda.b sound_operand_1
    sta.w APUIO1
    lda.b sound_command
    sta.w APUIO0
.L3:
    cmp.w APUIO0
    bne .L3
    inc a
    and.b #$7F
    sta.b sound_port_count
    rep #$20
    ldx.w #$0020
.L4:
    stz.w sound_song_samples+30,x
    dex
    bne .L4
    lda.w #$1400
    sta.b sound_data_pointer
    lda.w #$1420
    sta.b sound_data_pointer+2
    lda.b sound_command
    and.w #$FF00
    lsr a
    lsr a
    lsr a
    tax
    adc.w #$0020
    sta.b sound_length_scratch
.L5:
    lda.l sound_song_sample_lists,x
    sta.b (sound_data_pointer)
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    ldy.w #$0040
.L6:
    cmp.w sound_port_count,y
    beq .L7
    dey
    dey
    bne .L6
    sta.b (sound_data_pointer+2)
    inc.b sound_data_pointer+2
    inc.b sound_data_pointer+2
.L7:
    inx
    inx
    cpx.b sound_length_scratch
    bne .L5
    lda.w sound_missing_samples
    bne .L8
    jmp.w SoundSendSong
.L8:
    ldx.w #$0000
    stx.b sound_length_scratch
.L9:
    lda.w sound_missing_samples,x
    beq .L11
    phx
    dec a
    sta.b sound_looked_up_number
    asl a
    clc
    adc.b sound_looked_up_number
    tax
    sep #$20
    lda.l sound_sample_pointers,x
    sta.b sound_data_pointer
    lda.l sound_sample_pointers+1,x
    sta.b sound_data_pointer+1
    lda.l sound_sample_pointers+2,x
    sta.b sound_data_pointer+2
    ldy.b sound_data_pointer
    stz.b sound_data_pointer
    stz.b sound_data_pointer+1
    lda.b [sound_data_pointer],y
    xba
    iny
    bne .L10
    inc.b sound_data_pointer+2
.L10:
    lda.b [sound_data_pointer],y
    xba
    rep #$20
    clc
    adc.b sound_length_scratch
    sta.b sound_length_scratch
    plx
    inx
    inx
    cpx.w #$0020
    bne .L9
.L11:
    ldx.w #$0040
.L12:
    lda.b sound_port_count,x
    bne .L13
    dex
    dex
    bne .L12
    bra .L14
.L13:
    lda.b sound_loaded_addresses,x
    clc
    adc.b sound_length_scratch
    bcs .L15
    cmp.b sound_echo_start
    bcs .L15
.L14:
    jmp.w .L31
.L15:
    sep #$20
    lda.b #$07
    sta.w APUIO1
    rep #$20
    ldx.w #$0000
.L16:
    lda.b sound_loaded_samples,x
    beq .L19
    ldy.w #$0000
.L17:
    cmp.w sound_song_samples,y
    beq .L18
    iny
    iny
    cpy.w #$0020
    bne .L17
    stz.b sound_loaded_samples,x
.L18:
    inx
    inx
    cpx.w #$0040
    bne .L16
.L19:
    ldx.w #$0000
.L20:
    lda.b sound_loaded_samples,x
    beq .L21
    inx
    inx
    cpx.w #$0040
    bne .L20
.L21:
    stx.b sound_length_scratch
    ldx.w #$0040
.L22:
    lda.b sound_port_count,x
    bne .L23
    dex
    dex
    bne .L22
.L23:
    cpx.b sound_length_scratch
    bne .L24
    jmp.w .L31
.L24:
    ldy.w #$0000
.L25:
    lda.w sound_loaded_samples,y
    bne .L29
    tyx
    bra .L27
.L26:
    lda.b sound_loaded_samples,x
    bne .L28
.L27:
    inx
    inx
    cpx.w #$0040
    bne .L26
    bra .L30
.L28:
    sta.w sound_loaded_samples,y
    stz.b sound_loaded_samples,x
    lda.b sound_loaded_addresses,x
    sta.w APUIO2
    sep #$20
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    rep #$20
    lda.w sound_loaded_addresses,y
    sta.w APUIO2
    clc
    adc.b sound_loaded_lengths,x
    sta.w sound_loaded_addresses+2,y
    sep #$20
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    rep #$20
    lda.b sound_loaded_lengths,x
    sta.w APUIO2
    sta.w sound_loaded_lengths,y
    sep #$20
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
.L29:
    rep #$20
    iny
    iny
    cpy.w #$0040
    bne .L25
.L30:
    sep #$20
    lda.b #$F0
    sta.b sound_port_count
.L31:
    sep #$20
    ldx.w #$0000
.L32:
    lda.b sound_loaded_samples,x
    beq .L34
    inx
    inx
    cpx.w #$0040
    bne .L32
    lda.b #$00
.L33:
    sta.b sound_loaded_samples_base,x
    dex
    bne .L33
.L34:
    ldy.w #$0000
.L35:
    rep #$20
    lda.w sound_missing_samples,y
    beq .L36
    sta.b sound_loaded_samples,x
    phy
    phx
    dec a
    sta.b sound_looked_up_number
    asl a
    clc
    adc.b sound_looked_up_number
    tax
    sep #$20
    lda.l sound_sample_pointers,x
    sta.b sound_data_pointer
    lda.l sound_sample_pointers+1,x
    sta.b sound_data_pointer+1
    lda.l sound_sample_pointers+2,x
    sta.b sound_data_pointer+2
    ldy.b sound_data_pointer
    stz.b sound_data_pointer
    stz.b sound_data_pointer+1
    plx
    jsr.w SoundSendSample
    ply
    iny
    iny
    inx
    inx
    cpy.w #$0020
    bne .L35
.L36:
    jmp.w SoundSendSong

; @routine C5:061F SoundKeepSongAside
; WHAT IT DOES: Decides whether the song now playing is to be kept aside while the new one plays.
; HOW: Four songs always do that to the one before them: $24, $38, $14 and $33, in the list at C5:06F9,
; which ends with $FF. For them command $10 or $11 becomes $14 or $15. A command from $14 up has
; the bit already and gets it once more.
; WAITS: no.
; Entry: command and song in $1300 and $1301. Exit: nothing; $1300 may have changed.
    %at($C5061F, $C5061F)
SoundKeepSongAside:
    php
    sep #$20
    lda.b sound_command
    cmp.b #$14
    bcs .L2
    ldx.w #$0000
.L1:
    lda.l sound_songs_that_interrupt,x
    bmi .L3
    cmp.b sound_operand_1
    beq .L2
    inx
    bra .L1
.L2:
    lda.b #$04
    ora.b sound_command
    sta.b sound_command
.L3:
    plp
    rts
