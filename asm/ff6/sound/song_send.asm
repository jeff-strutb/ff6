; Sending a song's parts to the sound program: samples, instrument tables, and the song's own data.

; @routine C5:0374 SoundSendSample
; WHAT IT DOES: Sends one sample to the sound program and notes where it lies and where the next can go.
; HOW: Opens a block at the address noted for the place in the list, reads the sample's length from the
; word in front of it, notes the length and the address after it, and sends three bytes a step.
; The length must be a multiple of 3, which it is: samples come in parts of 9 bytes. The data may run
; on into the next bank. The block is left to be ended by whatever is sent next.
; WAITS: for the sound program after every step, without a limit.
; Entry: X the place in the list of loaded samples, times 2; Y the sample's offset in the bank at $1312.
; Exit: nothing.
    %at($C50374, $C50374)
SoundSendSample:
    php
    phx
    sep #$20
    plx
    phx
    lda.b sound_loaded_addresses,x
    sta.w APUIO2
    lda.b sound_loaded_addresses+1,x
    sta.w APUIO3
    lda.b #$03
    sta.w APUIO1
    lda.b sound_port_count
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
    inc a
    and.b #$7F
    sta.b sound_port_count
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch
    sta.b sound_loaded_lengths,x
    clc
    adc.b sound_loaded_addresses,x
    sta.b sound_loaded_addresses+2,x
    iny
    bne .L2
    inc.b sound_data_pointer+2
.L2:
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch+1
    sta.b sound_loaded_lengths+1,x
    adc.b sound_loaded_addresses+1,x
    sta.b sound_loaded_addresses+3,x
    iny
    bne .L3
    inc.b sound_data_pointer+2
.L3:
    ldx.b sound_length_scratch
.L4:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    bne .L5
    inc.b sound_data_pointer+2
.L5:
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    bne .L6
    inc.b sound_data_pointer+2
.L6:
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    bne .L7
    inc.b sound_data_pointer+2
.L7:
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    dex
    dex
    dex
    bne .L4
    lda.b #$F0
    sta.b sound_port_count
    plx
    plp
    rts

; @routine C5:03EA SoundSendSong
; WHAT IT DOES: The second half of starting a song: tells the sound program where the song's
; instruments are and how they sound, sends the song's data, and lets it play.
; HOW: Four blocks of two bytes a step: the sample directory to $1B80, tunings to $1A40, envelopes
; to $1AC0 (instruments 32 up in each table) and the song to $1C00. In between, the
; song that played is noted as the one before, unless there was none, and the new one as the
; one playing. A song of $1000 bytes or more runs over the effects at $2C00; $13F3 counts that, so
; that they are sent again before the next song. An instrument that is not used is number 0, and
; its tuning and envelope are read from ROM far past the tables, at C6:3D98 and C6:3E16; it does
; no harm. A song of even length is sent with two bytes too many. At the end a pause makes up for
; what was left of the wait.
; WAITS: for the sound program after every step, without a limit; at the end at most $400 looks.
; Entry: the request in $1300 to $1303, the song's samples in $1400; s1 and s3 are the caller's Y and A.
; Exit: nothing.
    %at($C503EA, $C503EA)
SoundSendSong:
    rep #$20
    lda.w #$1480
    sta.b sound_data_pointer
    ldx.w #$0000
.L1:
    lda.w sound_song_samples,x
    beq .L4
    ldy.w #$0000
.L2:
    cmp.w sound_loaded_samples,y
    beq .L3
    iny
    iny
    cpy.w #$0040
    bne .L2
    lda.w #$0000
    bra .L4
.L3:
    phx
    dec a
    asl a
    tax
    lda.w sound_loaded_addresses,y
    sta.b (sound_data_pointer)
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    clc
    adc.l sound_sample_loops,x
    sta.b (sound_data_pointer)
    plx
    bra .L5
.L4:
    sta.b (sound_data_pointer)
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    sta.b (sound_data_pointer)
.L5:
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    inx
    inx
    cpx.w #$0020
    bne .L1
    sep #$20
    ldx.w #$1B80
    stx.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_port_count
    sta.w APUIO0
.L6:
    cmp.w APUIO0
    bne .L6
    inc a
    and.b #$7F
    sta.b sound_port_count
    ldx.w #$0000
.L7:
    lda.w sound_song_directory,x
    sta.w APUIO2
    lda.w sound_song_directory+1,x
    sta.w APUIO3
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    inx
    inx
    cpx.w #$0040
    bne .L7
    lda.b #$F0
    sta.b sound_port_count
    sep #$20
    ldx.w #$1A40
    stx.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_port_count
    sta.w APUIO0
.L8:
    cmp.w APUIO0
    bne .L8
    inc a
    and.b #$7F
    sta.b sound_port_count
    ldy.w #$0000
.L9:
    rep #$20
    lda.w sound_song_samples,y
    dec a
    asl a
    tax
    lda.l sound_sample_tunings,x
    sta.w APUIO2
    sep #$20
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    iny
    iny
    cpy.w #$0020
    bne .L9
    lda.b #$F0
    sta.b sound_port_count
    sep #$20
    ldx.w #$1AC0
    stx.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_port_count
    sta.w APUIO0
.L10:
    cmp.w APUIO0
    bne .L10
    inc a
    and.b #$7F
    sta.b sound_port_count
    ldy.w #$0000
.L11:
    rep #$20
    lda.w sound_song_samples,y
    dec a
    asl a
    tax
    lda.l sound_sample_envelopes,x
    sta.w APUIO2
    sep #$20
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    iny
    iny
    cpy.w #$0020
    bne .L11
    lda.b #$F0
    sta.b sound_port_count
    sep #$20
    lda.b sound_playing_song
    bmi .L12
    ldx.b sound_playing_command
    stx.b sound_before_command
    ldx.b sound_playing_operands
    stx.b sound_before_operands
.L12:
    ldx.b sound_command
    stx.b sound_playing_command
    ldx.b sound_operand_2
    stx.b sound_playing_operands
    ldx.w #$1C00
    stx.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_port_count
    sta.w APUIO0
.L13:
    cmp.w APUIO0
    bne .L13
    inc a
    and.b #$7F
    sta.b sound_port_count
    rep #$20
    lda.b sound_operand_1
    and.w #$00FF
    sta.b sound_looked_up_number
    asl a
    clc
    adc.b sound_looked_up_number
    tax
    sep #$20
    lda.l sound_song_pointers,x
    sta.b sound_data_pointer
    lda.l sound_song_pointers+1,x
    sta.b sound_data_pointer+1
    lda.l sound_song_pointers+2,x
    sta.b sound_data_pointer+2
    ldy.b sound_data_pointer
    stz.b sound_data_pointer
    stz.b sound_data_pointer+1
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch
    iny
    bne .L14
    inc.b sound_data_pointer+2
.L14:
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch+1
    iny
    bne .L15
    inc.b sound_data_pointer+2
.L15:
    ldx.b sound_length_scratch
    cpx.w #$1000
    bcc .L16
    inc.b sound_effects_gone
.L16:
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    bne .L17
    inc.b sound_data_pointer+2
.L17:
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    bne .L18
    inc.b sound_data_pointer+2
.L18:
    lda.b sound_port_count
    jsr.w SoundPortStep
    sta.b sound_port_count
    dex
    dex
    bpl .L16
    lda.b #$F0
    ldx.w #$0400
    sta.w APUIO1
    sta.w APUIO0
.L19:
    cmp.w APUIO0
    beq .L20
    dex
    bne .L19
    ldx.w #$0400
.L20:
    dex
    bne .L20
    jmp.w SoundRequestDone
