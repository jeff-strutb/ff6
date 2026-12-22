; Event commands for music and sounds, and the ones that wait for them.

; @routine C0:B780 EventPlaySong
; WHAT IT DOES: Event command $F0: plays a song at full volume.
; HOW: The low seven bits are the song, the top bit its other beginning. The song is noted
; at $1F80 too, so that it can be taken up again.
; WAITS: for the vertical blank flag.
; Entry: acc, whose high byte goes on; the song in $EB. Exit: what the event loop hands back.
    %at($C0B780, $C0B6B5)
EventPlaySong:
    lda.b event_parameters
    and.b #$7F
    sta.w sound_operand_1
    sta.w song_now
    lda.b #$FF
    sta.w sound_operand_2
    lda.b event_parameters
    bpl .L1
    lda.b #$14
    bra .L2
.L1:
    lda.b #$10
.L2:
    sta.w sound_command
    jsl SoundDoorRequest
.L3:
    lda.w RDNMI
    bpl .L3
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B7AA EventPlaySongAtVolume
; WHAT IT DOES: Event command $EF: plays a song at a given volume.
; HOW: As the command for full volume, with the volume from the script.
; WAITS: for the vertical blank flag.
; Entry: acc, whose high byte goes on; the song in $EB, the volume in $EC.
; Exit: what the event loop hands back.
    %at($C0B7AA, $C0B6DF)
EventPlaySongAtVolume:
    lda.b event_parameters
    and.b #$7F
    sta.w sound_operand_1
    sta.w song_now
    lda.b event_parameters+1
    sta.w sound_operand_2
    lda.b event_parameters
    bpl .L1
    lda.b #$14
    bra .L2
.L1:
    lda.b #$10
.L2:
    sta.w sound_command
    jsl SoundDoorRequest
.L3:
    lda.w RDNMI
    bpl .L3
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:B7D4 EventFadeInSong
; WHAT IT DOES: Event command $F1: starts a song softly and brings it up to full volume.
; HOW: Two requests: the song at volume $20, then the volume to $FF in the given time.
; WAITS: for the vertical blank flag.
; Entry: acc, whose high byte goes on; the song in $EB, the time in $EC.
; Exit: what the event loop hands back.
    %at($C0B7D4, $C0B709)
EventFadeInSong:
    lda.b event_parameters
    and.b #$7F
    sta.w sound_operand_1
    sta.w song_now
    lda.b #$20
    sta.w sound_operand_2
    lda.b event_parameters
    bpl .L1
    lda.b #$14
    bra .L2
.L1:
    lda.b #$10
.L2:
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$81
    sta.w sound_command
    lda.b event_parameters+1
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
.L3:
    lda.w RDNMI
    bpl .L3
    lda.b #$03
    jmp.w EventNextCommand

; @routine C0:B811 EventFadeOutSong
; WHAT IT DOES: Event command $F2: lets the song die away.
; HOW: The song's volume to 0 in the given time.
; WAITS: no.
; Entry: acc, whose high byte goes on; the time in $EB. Exit: what the event loop hands back.
    %at($C0B811, $C0B746)
EventFadeOutSong:
    lda.b #$81
    sta.w sound_command
    lda.b event_parameters
    sta.w sound_operand_1
    stz.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B827 EventFadeInLastSong
; WHAT IT DOES: Event command $F3: takes up the song before this one and brings it up to
; full volume.
; HOW: The sound program keeps that song's number at $1309. It is started at volume 0, and
; the volume then goes to $FF in the given time.
; WAITS: no.
; Entry: acc, whose high byte goes on; the time in $EB. Exit: what the event loop hands back.
    %at($C0B827, $C0B75C)
EventFadeInLastSong:
    lda.b #$10
    sta.w sound_command
    lda.w sound_song_before
    sta.w sound_operand_1
    sta.w song_now
    stz.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$81
    sta.w sound_command
    lda.b event_parameters
    sta.w sound_operand_1
    lda.b #$FF
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B854 EventPlaySound
; WHAT IT DOES: Event command $F4: plays a sound in the middle.
; HOW: By the routine the field code has for its own sounds.
; WAITS: no.
; Entry: acc, whose high byte goes on; the sound in $EB. Exit: what the event loop hands back.
    %at($C0B854, $C0B789)
EventPlaySound:
    lda.b event_parameters
    jsr.w FieldPlayEffect
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B85E EventPlaySoundMoving
; WHAT IT DOES: Event command $F5: plays a sound that moves from the middle to one side.
; HOW: Two requests: the sound in the middle, then the move to a side in the given time.
; WAITS: no.
; Entry: acc, whose high byte goes on; the sound in $EB, the time in $EC, the side in $ED.
; Exit: what the event loop hands back.
    %at($C0B85E, $C0B793)
EventPlaySoundMoving:
    lda.b #$18
    sta.w sound_command
    lda.b event_parameters
    sta.w sound_operand_1
    lda.b #$80
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$83
    sta.w sound_command
    lda.b event_parameters+1
    sta.w sound_operand_1
    lda.b event_parameters+2
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:B889 EventSoundRequest
; WHAT IT DOES: Event command $F6: hands the sound program any request a script likes.
; HOW: The three operands are the request as it is.
; WAITS: no.
; Entry: acc, whose high byte goes on; the request at $EB. Exit: what the event loop hands back.
    %at($C0B889, $C0B7BE)
EventSoundRequest:
    lda.b event_parameters
    sta.w sound_command
    lda.b event_parameters+1
    sta.w sound_operand_1
    lda.b event_parameters+2
    sta.w sound_operand_2
    jsl SoundDoorRequest
    lda.b #$04
    jmp.w EventNextCommand

; @routine C0:B8A1 EventSongNextPart
; WHAT IT DOES: Event command $F7: lets a song that is going round in a part go on to the next.
; HOW: Request $89 to the sound program.
; WAITS: no.
; Entry: acc, whose high byte goes on. Exit: what the event loop hands back.
    %at($C0B8A1, $C0B7D6)
EventSongNextPart:
    lda.b #$89
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B8AF EventWaitForSoundEnd
; WHAT IT DOES: Event command $F8: the script waits until no sound is playing.
; HOW: The sound program shows 0 in its third port then. Until that is so the command is
; left as the next one and the event's turn ends.
; WAITS: no; asks once a frame.
; Entry: acc goes on. Exit: what the event loop hands back, or acc with the port's
; byte.
    %at($C0B8AF, $C0B7E4)
EventWaitForSoundEnd:
    lda.w APUIO2
    beq .L1
    rts
.L1:
    lda.b #$01
    jmp.w EventNextCommand

; @routine C0:B8BA EventWaitForSongPlace
; WHAT IT DOES: Event command $F9: the script waits until the song reaches a given place.
; HOW: Songs show marks in the sound program's second port; the command is tried again
; each frame until the mark is the one asked for.
; WAITS: no; asks once a frame.
; Entry: acc goes on; the mark in $EB. Exit: what the event loop hands back, or acc
; with the mark asked for.
    %at($C0B8BA, $C0B7EF)
EventWaitForSongPlace:
    lda.b event_parameters
    cmp.w APUIO1
    beq .L1
    rts
.L1:
    lda.b #$02
    jmp.w EventNextCommand

; @routine C0:B8C7 EventWaitForSongEnd
; WHAT IT DOES: Event command $FA: the script waits until the song is over.
; HOW: The sound program shows 0 in its fourth port then.
; WAITS: no; asks once a frame.
; Entry: acc goes on. Exit: what the event loop hands back, or acc with the port's
; byte.
    %at($C0B8C7, $C0B7FC)
EventWaitForSongEnd:
    lda.w APUIO3
    beq .L1
    rts
.L1:
    lda.b #$01
    jmp.w EventNextCommand
