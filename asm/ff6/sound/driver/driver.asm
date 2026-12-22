; driver.asm: the sound driver, as the S-CPU loads it to $0200 of the sound processor's
; memory (C5:070E holds its length and then its bytes, in both versions of the game).
; python3 tools/ff6/spcbuild.py assembles it and compares.

arch spc700
norom

incsrc "names.inc"

incsrc "main.asm"
incsrc "song_fades.asm"
incsrc "tracks.asm"
incsrc "pitch.asm"
incsrc "dsp.asm"
incsrc "commands.asm"
incsrc "voices.asm"
incsrc "songs.asm"
incsrc "effects.asm"
incsrc "sound_fades.asm"
incsrc "transfer.asm"
incsrc "echo_delay.asm"
incsrc "level_report.asm"
incsrc "track_levels.asm"
incsrc "track_notes.asm"
incsrc "track_lfo.asm"
incsrc "track_switches.asm"
incsrc "track_jumps.asm"
incsrc "tables.asm"
