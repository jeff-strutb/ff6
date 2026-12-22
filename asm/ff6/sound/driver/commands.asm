; commands.asm: the commands the S-CPU gives through the four ports, but for
; those that start songs and effects or send data.

org !AT_ClearPorts

; @routine SPC:064D ClearPorts
; WHAT IT DOES: Empties the ports the S-CPU writes, so that a command is taken once.
; HOW: Bit 4 of the control register clears ports 0 and 1; the timers stay on.
; WAITS: no.
; Entry: nothing. Exit: A, X and Y kept.
ClearPorts:
    mov !CONTROL,#$17
    mov !CONTROL,#$07
    ret

org !AT_PollCommand

; @routine SPC:09E1 PollCommand
; WHAT IT DOES: Looks for a command from the S-CPU and carries it out.
; HOW: Port 0 not 0 is a command, read until two reads agree; all four ports are kept
; in zCommand on, the ports cleared, and the command answered in port 0. $10 to $1F go
; through SongCommands by RET, $20 to $2F are system sounds, $80 up go to
; RunControlCommand, the rest does nothing.
; WAITS: as long as the command does.
; Entry: nothing. Exit: true when the command goes to MainLoop, a song started or
; everything paused, instead of returning.
PollCommand:
    mov.b x,!PORT0
    beq .done
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    movw ya,!PORT2
    movw !zParam2,ya
    movw ya,!PORT0
    movw !zCommand,ya
    call ClearPorts
    mov.b !PORT0,a
    mov x,a
    bpl .not_control
    jmp RunControlCommand
.not_control:
    cmp x,#$10
    bcc .done
    cmp x,#$20
    bcs .system_sounds
    and a,#$0F
    asl a
    mov y,a
    mov.w a,SongCommands+1+y
    push a
    mov.w a,SongCommands+y
    push a
    ret
.system_sounds:
    cmp x,#$30
    bcs .done
    jmp PlaySystemSound
.done:
    ret

org !AT_RunControlCommand

; @routine SPC:0C54 RunControlCommand
; WHAT IT DOES: Runs a command from $80 up: volumes, pan, tempo, pitch, pause, stop,
; echo, transfers.
; HOW: $80 to $8F and $F0 to $FF share ControlCommands, entered by RET; $90 to $EF do
; nothing.
; WAITS: as long as the command does.
; Entry: X the command. Exit: true when the command goes to MainLoop instead of
; returning.
RunControlCommand:
    cmp x,#$F0
    bcs .known
    cmp x,#$90
    bcs .done
.known:
    mov a,x
    and a,#$1F
    asl a
    mov y,a
    mov.w a,ControlCommands+1+y
    push a
    mov.w a,ControlCommands+y
    push a
    ; to the command's routine or back
.done:
    ret

org !AT_SetMono

; @routine SPC:0D61 SetMono
; WHAT IT DOES: Command $F3: chooses mono or stereo sound, the menu's setting.
; HOW: A bit that WriteVoiceVolume looks at; every volume is worked out again.
; WAITS: no.
; Entry: zParam1 0 for stereo, else mono. Exit: nothing kept.
SetMono:
    mov.b a,!zParam1
    bne .mono
    clr1 !zSoundFlags.0
    bra .done
.mono:
    set1 !zSoundFlags.0
.done:
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:0D6F StopSounds
; WHAT IT DOES: Commands $F0 to $F2: stops the music and the effects, the music alone,
; or the effects alone.
; HOW: The command's low two bits leave one half out. The music's voices are keyed off
; unless an effect has them, and no song is playing, paused or kept after it. The
; effects' voices are keyed off and every effect track stopped; of the voices only
; zEffectVoices is gone through, so a system sound plays on.
; WAITS: no.
; Entry: zCommand. Exit: nothing kept.
StopSounds:
    bbs !zCommand.1,.effects
    mov.b a,!zEffectVoices
    or.b a,!zSystemVoices
    eor a,#$FF
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    mov a,#$00
    mov.b !zMusicVoices,a
    mov.b !zPausedMusic,a
    mov.b !zMusicEcho,a
    mov.b !zMusicPitchMod,a
    mov.b !zMusicNoise,a
    mov.b !zVoiceQueue,a
    dec a
    mov.b !zSavedSong,a
    mov.b !zSong,a
    clr1 !zSoundFlags.3
    bbs !zCommand.0,.done
.effects:
    mov.b a,!zEffectVoices
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    mov.b !zTemp2,a
    mov x,#$1E
    mov !zVoiceBit,#$80
.next_track:
    asl.b !zTemp2
    bcc .not_playing
    call StopTrack
.not_playing:
    dec x
    dec x
    lsr.b !zVoiceBit
    bbc !zVoiceBit.3,.next_track
.done:
    ret

; @routine SPC:0DC3 MuteVoices
; WHAT IT DOES: Command $F4: silences the voices of a mask while they play on.
; HOW: WriteVoiceVolume writes 0 for them; every volume is worked out again.
; WAITS: no.
; Entry: zParam1 the voices. Exit: nothing kept.
MuteVoices:
    mov !zMutedVoices,!zParam1
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:0DCA PauseSounds
; WHAT IT DOES: Command $F5: holds the music and the effects where they are, or lets
; them go on.
; HOW: To pause, every voice's envelope is switched off, so that it stands still, its
; volumes go to 0, and the voices that play move to zPausedMusic and zPausedEffects,
; unless nothing plays; MainLoop does nothing while either holds one. Then the stack is
; emptied and MainLoop entered anew. To go on, the envelopes are switched on, the masks
; moved back and all volumes worked out again. A system sound's voice is not held: it
; goes on with the rest.
; WAITS: no.
; Entry: zParam1 0 to go on, else pause. Exit: true (to MainLoop) for a pause, false
; after going on.
PauseSounds:
    mov.b a,!zParam1
    beq .go_on
    mov y,#$05
.next_envelope:
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    and a,#$7F
    mov.b !DSP_DATA,a
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_envelope
    mov x,#$00
    mov y,#$00
.next_volume:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    inc y
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    mov a,y
    clrc
    adc a,#$0F
    mov y,a
    bpl .next_volume
    mov !zTemp,!zMusicVoices
    mov !zTemp+1,!zEffectVoices
    movw ya,!zTemp
    beq .nothing_plays
    movw !zPausedMusic,ya
    mov a,#$00
    mov.b !zMusicVoices,a
    mov.b !zEffectVoices,a
    mov.b !zVolumeChanged,a
.nothing_plays:
    mov.b !zKeyOn,a
    mov y,#$10
.clear_level:
    mov.w !zVoiceLevels-1+y,a
    dbnz y,.clear_level
    mov x,#$FF
    mov sp,x
    jmp MainLoop
.go_on:
    mov y,#$05
.next_envelope_on:
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    or a,#$80
    mov.b !DSP_DATA,a
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_envelope_on
    movw ya,!zPausedMusic
    beq .done
    mov !zVolumeChanged,#$FF
    mov.b !zMusicVoices,a
    mov.b !zEffectVoices,y
    mov a,#$00
    mov y,a
    movw !zPausedMusic,ya
.done:
    ret

org !AT_SetFastForward

; @routine SPC:0F83 SetFastForward
; WHAT IT DOES: Command $F6: runs the music as fast as it will go, or at its own speed
; again.
; HOW: Timer 0 is set to its shortest period, and TickTracks makes every timer tick a
; music tick.
; WAITS: no.
; Entry: zParam1 0 for normal, else fast. Exit: nothing kept.
SetFastForward:
    mov.b a,!zParam1
    clrc
    adc a,#$FF
    mov1 !zModeFlags.5,c
    bcs .fast
    mov a,#$27
    bra .set_timer
.fast:
    mov a,#$01
.set_timer:
    mov !CONTROL,#$06
    mov.b !TIMER0,a
    mov !CONTROL,#$07
    ret

; @routine SPC:0F9C ArmSongJump
; WHAT IT DOES: Command $89: lets the song go on past the part it repeats, for music
; that follows what happens in the game.
; HOW: Every music voice takes its next conditional jump (sequence command $FC). Port 2
; shows the voices that have still to do so.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
ArmSongJump:
    mov !zJumpArmed,!zMusicVoices
    mov !PORT2,!zMusicVoices
    ret

; @routine SPC:0FA3 SetDriverMode
; WHAT IT DOES: Command $FF: sets one of the driver's modes, or gives the sound
; processor back to the console.
; HOW: The first parameter is 1 for the level report, 2 for holding the echo's
; registers, each on when the second is not 0; $F0 switches the DSP to reset, muted,
; with echo writes off, and jumps to the boot program.
; WAITS: no.
; Entry: zParam1, zParam2. Exit: nothing kept; never after $F0.
SetDriverMode:
    mov.b a,!zParam1
    cmp a,#$01
    bne .not_report
    mov.b a,!zParam2
    clrc
    adc a,#$FF
    mov1 !zModeFlags.7,c
    bra .done
.not_report:
    cmp a,#$02
    bne .not_echo
    mov.b a,!zParam2
    clrc
    adc a,#$FF
    mov1 !zModeFlags.6,c
    bra .done
.not_echo:
    cmp a,#$F0
    bne .done
    mov a,#$E0
    mov y,#!DSP_FLAGS
    call WriteDsp
    mov !CONTROL,#$80
    jmp !BOOT_ROM
.done:
    ret

; @routine SPC:0FD3 NoCommand
; WHAT IT DOES: What a command number without a meaning does: nothing.
; HOW: A RET. The sequence commands that end a slur and a roll come here too:
; FindNextNote has done their work.
; WAITS: no.
; Entry: nothing. Exit: everything kept.
NoCommand:
    ret
