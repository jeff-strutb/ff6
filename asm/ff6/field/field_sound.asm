; The field's two orders to the sound program: an effect, and the map's song.

; @routine C0:02D3 FieldPlayEffect
; WHAT IT DOES: Plays a sound effect in the middle of the stereo picture.
; HOW: Leaves the order, the effect and the balance at $1300 and calls the sound program.
; WAITS: as the sound program does.
; Entry: the effect's number. Exit: nothing.
    %at($C002D3, $C002D3)
FieldPlayEffect:
    sta.w sound_operand_1
    lda.b #$18
    sta.w sound_command
    lda.b #$80
    sta.w sound_operand_2
    jsl SoundDoorRequest
    rts

; @routine C0:034E FieldPlayMapSong
; WHAT IT DOES: Starts the song of the map just entered.
; HOW: The map's own song, which is also remembered as the one that plays; a map without one
; (0) leaves the music alone. While the event flag that holds the music is set, the remembered
; song is played whatever the map says.
; WAITS: as the sound program does.
; Entry: nothing. Exit: nothing.
    %at($C0034E, $C0034E)
FieldPlayMapSong:
    lda.w event_flags+57
    and.b #$10
    bne .L1
    lda.w map_song
    beq .L3
    sta.w song_now
    bra .L2
.L1:
    lda.w song_now
.L2:
    sta.w sound_operand_1
    lda.b #$10
    sta.w sound_command
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
.L3:
    rts
