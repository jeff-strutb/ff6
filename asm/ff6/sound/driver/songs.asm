; songs.asm: starting a song, and keeping one aside to go back to.

org !AT_SaveAndPlaySong

; @routine SPC:0A1B SaveAndPlaySong
; WHAT IT DOES: Command $14: keeps the song now playing aside and starts another.
; HOW: SaveSong, then falls into PlaySong.
; WAITS: for the S-CPU's upload.
; Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
SaveAndPlaySong:
    call SaveSong

; @routine SPC:0A1E PlaySong
; WHAT IT DOES: Command $10: starts a song.
; HOW: The first set of tracks in its header, then StartSong.
; WAITS: for the S-CPU's upload.
; Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
PlaySong:
    mov !zSongPart,#$10
    bra StartSong

; @routine SPC:0A23 SaveAndPlaySongPart2
; WHAT IT DOES: Command $15: keeps the song now playing aside and starts another from
; its second set of tracks.
; HOW: SaveSong, then falls into PlaySongPart2.
; WAITS: for the S-CPU's upload.
; Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
SaveAndPlaySongPart2:
    call SaveSong

; @routine SPC:0A26 PlaySongPart2
; WHAT IT DOES: Command $11: starts a song from its second set of tracks, another way
; into the same music.
; HOW: The second set in its header, then falls into StartSong.
; WAITS: for the S-CPU's upload.
; Entry: zParam1 the song, zParam2 its volume. Exit: to MainLoop.
PlaySongPart2:
    mov !zSongPart,#$20

; @routine SPC:0A29 StartSong
; WHAT IT DOES: Silences everything, takes the song the S-CPU sends, and starts it, or
; goes on with the song kept aside when that is the one asked for.
; HOW: Keys every voice off, waits in ReceiveTransfer for the samples and the
; sequences, and drops effects, pause, fast forward and fade. A kept song comes back
; through RestoreSong: its noise frequency, instruments and pitches are written again,
; its volumes start at 0, every wait is one tick longer, since the song was kept inside
; a tick, and the voices that sounded are keyed on again. If it had no voice left, and
; for any other song, everything starts fresh: eight track addresses from the header's
; chosen set, each moved by where the data lies less where it was written for; an
; address equal to the header's end stands for no track. The echo, noise and pitch
; modulation switches follow, the stack is emptied, and MainLoop starts again.
; WAITS: for the S-CPU's upload.
; Entry: zSongPart, zParam1 the song, zParam2 its volume. Exit: to MainLoop.
StartSong:
    mov a,#$FF
    mov y,#!DSP_KEY_OFF
    call WriteDsp
    mov.b a,!zEchoFeedback+1
    mov !zSong,!zParam1
    mov.b a,!zParam2
    mov.b !zMusicVolume+1,a
    mov !zMusicVolumeFadeTime,#$00
    call ReceiveTransfer
    mov a,#$00
    mov y,a
    movw !zEffectVoices,ya
    clr1 !zModeFlags.5
    clr1 !zSoundFlags.3
    movw !zPausedMusic,ya
    mov.b !zJumpArmed,a
    cmp !zSavedSong,!zSong
    bne .fresh
    call RestoreSong
    mov.b a,!zMusicVoices
    beq .fresh
    and !zDspFlags,#$E0
    or !zDspFlags,!zMusicNoiseClock
    mov x,#$00
    mov !zVoiceBit,#$01
    ; the kept song: every voice's instrument and pitch written again; silent
.resume_voice:
    inc.b !zTrackWait+x
    mov.b !zTrack,x
    call WriteInstrument
    mov a,x
    xcn a
    lsr a
    mov y,a
    mov a,#$00
    call WriteDsp
    inc y
    call WriteDsp
    inc y
    mov.b !zTemp+1,y
    call WriteVoicePitch
    inc x
    inc x
    asl.b !zVoiceBit
    bne .resume_voice
    mov a,#$00
    mov.b !zEffectEcho,a
    mov.b !zEffectNoise,a
    mov.b !zEffectPitchMod,a
    mov !zKeyOn,!zMusicStarted
    mov.b !zKeyOff,a
    bra .start
.fresh:
    mov a,#$00
    mov y,a
    mov.b !zMusicVoices,a
    movw !zMusicEcho,ya
    movw !zMusicNoise,ya
    movw !zMusicPitchMod,ya
    mov.b !zKeyOn,a
    mov.b !zKeyOff,a
    mov.b !zMusicStarted,a
    mov.b !zMusicHold,a
    mov.b !zMusicSlur,a
    mov.b !zMusicRoll,a
    mov.b !zFullVolume,a
    mov !zTempo+1,#$01
    mov !zMusicClock,#$FF
    mov !zSongVolume,#$FF
    mov.b !zSongMark,a
    mov.b y,!zSongPart
    mov x,#$10
    ; the header's eight track addresses
.copy_track:
    mov.w a,!SongTracks-1+y
    mov.b !zTrackPos-1+x,a
    dec y
    dec x
    bne .copy_track
    mov.w a,!SongHeader
    mov.b !zSongOffset,a
    mov.w a,!SongHeader+1
    mov.b !zSongOffset+1,a
    mov a,#!SongData&255
    mov y,#!SongData>>8
    subw ya,!zSongOffset
    movw !zSongOffset,ya
    mov x,#$0E
    mov !zVoiceBit,#$80
    mov.w a,!SongHeader+2
    mov.w y,!SongHeader+3
    movw !zTemp,ya
.next_track:
    mov.b a,!zTrackPos+x
    mov.b y,!zTrackPos+1+x
    cmpw ya,!zTemp
    beq .no_track
    or !zMusicVoices,!zVoiceBit
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
    call ResetTrack
.no_track:
    dec x
    dec x
    lsr.b !zVoiceBit
    bne .next_track
.start:
    mov !zEchoOn,!zMusicEcho
    mov !zNoiseOn,!zMusicNoise
    mov !zPitchModOn,!zMusicPitchMod
    mov a,#$00
    mov y,a
    movw !zVolumeChanged,ya
    mov x,#$FF
    mov sp,x
    mov.b a,!COUNTER0
    jmp MainLoop

; @routine SPC:0B12 ResetTrack
; WHAT IT DOES: Makes a track ready for a new sequence: no loops, slides, vibrato,
; tremolo or pan loop, no detune or transposition.
; HOW: The loop slot before its first, zeros, and a wait of one tick, so the next tick
; reads the sequence.
; WAITS: no.
; Entry: X the track. Exit: X and Y kept.
ResetTrack:
    mov a,x
    asl a
    mov.b !zLoopDepth+x,a
    mov a,#$00
    mov.w !vSlideInterval+x,a
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
    mov.w !vSlideStepLow+x,a
    mov.w !vVibratoDepth+x,a
    mov.w !vTremoloDepth+x,a
    mov.w !vPanLoopDepth+x,a
    mov.w !vPanLoopLevel+x,a
    mov.w !vPanLoopLevel+1+x,a
    mov.w !vDetune+x,a
    mov.w !vTranspose+x,a
    inc a
    mov.b !zTrackWait+x,a
    ret

org !AT_SaveSong

; @routine SPC:1054 SaveSong
; WHAT IT DOES: Keeps the song now playing aside, so the one that is about to start (a
; battle's) can give way to it again.
; HOW: Copies the driver's per-track words, the first 128 bytes of the zero page and
; the first 160 of page one to the top of memory. Song $2F is not kept, so that a song
; kept before it stays.
; WAITS: no.
; Entry: zSong the song. Exit: nothing kept.
SaveSong:
    cmp !zSong,#$2F
    beq .done
    mov !zSavedSong,!zSong
    mov a,#$00
    mov.b !zPointer,a
    mov a,#!vOctave>>8
    mov.b !zPointer+1,a
    mov a,#$00
    mov.b !zPointer2,a
    mov a,#!SavedTracks>>8
    mov.b !zPointer2+1,a
    mov y,#$00
.next_byte:
    mov a,(!zPointer)+y
    mov (!zPointer2)+y,a
    inc y
    bne .next_byte
    inc.b !zPointer+1
    inc.b !zPointer2+1
    cmp !zPointer+1,#!SavedTracks>>8
    bne .next_byte
    decw !zPointer2
    mov y,#$80
.next_zero_page_byte:
    mov.w a,!zSongOffset+65535+y
    mov (!zPointer2)+y,a
    dbnz y,.next_zero_page_byte
    inc.b !zPointer2+1
    mov y,#$A0
.next_page_one_byte:
    mov.w a,!vEchoFilterStep-1+y
    mov (!zPointer2)+y,a
    dbnz y,.next_page_one_byte
.done:
    ret

; @routine SPC:1095 RestoreSong
; WHAT IT DOES: Brings back the song SaveSong kept, and fades it in.
; HOW: Copies everything back, then runs command $81 itself: the music's volume from
; $20 to full in 16 steps, by a jump to SetVolumes. No song is kept from here on.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
RestoreSong:
    mov !zSavedSong,#$FF
    mov a,#$00
    mov.b !zPointer,a
    mov a,#!vOctave>>8
    mov.b !zPointer+1,a
    mov a,#$00
    mov.b !zPointer2,a
    mov a,#!SavedTracks>>8
    mov.b !zPointer2+1,a
    mov y,#$00
.next_byte:
    mov a,(!zPointer2)+y
    mov (!zPointer)+y,a
    inc y
    bne .next_byte
    inc.b !zPointer+1
    inc.b !zPointer2+1
    cmp !zPointer+1,#!SavedTracks>>8
    bne .next_byte
    decw !zPointer2
    mov y,#$80
.next_zero_page_byte:
    mov a,(!zPointer2)+y
    mov.w !zSongOffset+65535+y,a
    dbnz y,.next_zero_page_byte
    inc.b !zPointer2+1
    mov y,#$A0
.next_page_one_byte:
    mov a,(!zPointer2)+y
    mov.w !vEchoFilterStep-1+y,a
    dbnz y,.next_page_one_byte
    mov !zCommand,#$81
    mov !zParam1,#$10
    mov !zParam2,#$FF
    mov !zMusicVolume+1,#$20
    jmp SetVolumes
