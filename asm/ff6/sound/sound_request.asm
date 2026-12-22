; The game's requests to the sound program: four bytes at $7E:1300, and who looks after which.

; @routine C5:0004 SoundDoorRequest
; WHAT IT DOES: Door for all of the game's sound: carries out the request at $7E:1300.
; HOW: A jump at a fixed place at the head of the bank.
; WAITS: for the sound program, as the request needs.
; Entry: the request in $1300 to $1303. Exit: nothing.
    %at($C50004, $C50004)
SoundDoorRequest:
    jmp.w SoundRequest

; @routine C5:0131 SoundRequest
; WHAT IT DOES: Carries out the sound request at $7E:1300, with every register kept for the caller.
; HOW: Saves the registers, turns to its own direct page at $1300 and data bank 0, and goes on into
; SoundTakeRequest. The registers are pulled again by SoundRequestDone, where every path ends.
; WAITS: for the sound program, as the request needs.
; Entry: the request in $1300 to $1303. Exit: nothing.
    %at($C50131, $C50131)
SoundRequest:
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

; @routine C5:0146 SoundTakeRequest
; WHAT IT DOES: Looks at the command of a sound request and hands it to the routine for its kind.
; HOW: 0 to $0F and $40 to $7F do nothing. $10 to $17 go through the table at C5:06FE: $10, $11,
; $14 and $15 play a song, the others do nothing. $18 to $2F (effects, system sounds) and $80 to $FF
; (settings) are sent as they are. $30 to $3F are short for a song number at full volume.
; WAITS: for the sound program, as the request needs.
; Entry: the request in $1300 to $1303; s1 and s3 are the caller's Y and A, saved by SoundRequest.
; Exit: nothing.
    %at($C50146, $C50146)
SoundTakeRequest:
    sep #$20
    lda.b sound_command
    beq SoundRequestDone
    bmi .L2
    cmp.b #$10
    bcc SoundRequestDone
    cmp.b #$18
    bcs .L1
    and.b #$0F
    asl a
    xba
    lda.b #$00
    pha
    xba
    pha
    plx
    jmp.w (SoundSongRequestTable,x)
.L1:
    cmp.b #$30
    bcs .L3
.L2:
    jmp.w SoundSendCommand
.L3:
    cmp.b #$40
    bcs SoundRequestDone
    jmp.w SoundSongByNumber

; @routine C5:0171 SoundRequestDone
; WHAT IT DOES: The end of every sound request: marks it as done and gives the caller its registers back.
; HOW: Clears the command, so that the same request is not carried out twice, and pulls what
; SoundRequest or SoundStart pushed.
; WAITS: no.
; Entry: s1 and s3 are the caller's Y and A. Exit: nothing; every register is as the caller had it.
    %at($C50171, $C50171)
SoundRequestDone:
    sep #$20
    stz.b sound_command
    rep #$20
    rep #$10
    ply
    plx
    pla
    plp
    pld
    plb
    rtl

; @routine C5:05A6 SoundSendCommand
; WHAT IT DOES: Sends a command that needs no data with it: an effect, a system sound, a fade, a setting.
; HOW: Parameters go into ports 3, 2 and 1, then the command into port 0. Two kinds change the
; S-CPU's records too. After $F0 (stop everything) and $F1 (stop the music) the song
; that played becomes the song before, and none is playing. After $FC (echo delay) the limit
; for samples moves with the start of the echo buffer, and the list of loaded samples is
; emptied, so that the next song brings all of its own again.
; WAITS: for the sound program's answer, at most $400 looks.
; Entry: the command in $1300, its parameters in $1301 to $1303; s1 and s3 are the caller's Y and A.
; Exit: nothing.
    %at($C505A6, $C505A6)
SoundSendCommand:
    sep #$20
    lda.b sound_operand_3
    sta.w APUIO3
    lda.b sound_operand_2
    sta.w APUIO2
    lda.b sound_operand_1
    sta.w APUIO1
    lda.b sound_command
    ldx.w #$0400
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    beq .L2
    dex
    bne .L1
.L2:
    cmp.b #$F0
    bcc .L6
    cmp.b #$F2
    bcs .L4
    lda.b sound_playing_song
    bmi .L3
    sta.b sound_song_before
    lda.b sound_playing_command
    sta.b sound_before_command
    ldx.b sound_playing_operands
    stx.b sound_before_operands
.L3:
    lda.b #$FF
    sta.b sound_playing_song
    bra .L6
.L4:
    cmp.b #$FC
    bne .L6
    lda.b sound_operand_1
    and.b #$0F
    sta.b sound_echo_delay
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    clc
    adc.b #$F5
    sta.b sound_echo_start+1
    ldx.w #$0000
    lda.b #$00
.L5:
    sta.b sound_loaded_samples,x
    inx
    cpx.w #$0040
    bne .L5
.L6:
    jmp.w SoundRequestDone

; @routine C5:0608 SoundSongByNumber
; WHAT IT DOES: Turns a command $30 to $3F into the request for song 0 to 15 and starts again with that.
; HOW: The table at C5:06B9 has a whole request of four bytes for each: command $10, the song,
; full volume, 0. It goes over the one at $1300, and SoundTakeRequest looks at it anew.
; WAITS: for the sound program, as playing a song does.
; Entry: A the command; s1 and s3 are the caller's Y and A. Exit: nothing.
    %at($C50608, $C50608)
SoundSongByNumber:
    rep #$20
    and.w #$000F
    asl a
    asl a
    tax
    lda.l sound_song_requests+2,x
    sta.b sound_operand_2
    lda.l sound_song_requests,x
    sta.b sound_command
    jmp.w SoundTakeRequest

; The jump table of SoundTakeRequest.
    %at($C506FE, $C506FE)
SoundSongRequestTable:
    dw lo16(SoundPlaySong)
    dw lo16(SoundPlaySong)
    dw lo16(SoundRequestDone)
    dw lo16(SoundRequestDone)
    dw lo16(SoundPlaySong)
    dw lo16(SoundPlaySong)
    dw lo16(SoundRequestDone)
    dw lo16(SoundRequestDone)
