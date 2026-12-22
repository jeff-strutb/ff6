# The sound driver

The sound processor (SPC700) runs a program of its own beside the game. The
S-CPU uploads it at reset, and from then on the two talk only through four
one-byte ports. The program is 6071 ($17B7) bytes at C5:0710, after a length
word at C5:070E, the same in both versions of the game. It is loaded to $0200 of the sound
processor's 64 KB and entered there.

| What | Where |
|---|---|
| Assembly, one file per responsibility | `asm/ff6/sound/driver/*.asm` |
| The same routines in C, same file names | `src/ff6/sound/driver/*.c`, `driver.h` |
| Names: memory, registers, tables, routines, labels | `config/ff6/spc/*.csv` |
| Code map, and proof that it is complete | `tools/ff6/spcmap.py` |
| Writes the assembly from bytes, names and headers | `tools/ff6/spcemit.py` |
| Assembles and compares with the ROM | `tools/ff6/spcbuild.py` |
| Runs the C against the original bytes | `tools/ff6/spcequiv.py` |

The driver has 127 routines in 5503 bytes and 20 tables in 568. Each routine has a
header above its C and its assembly that says what it does, how, and what it
takes and leaves.

## Memory

| Address | What |
|---|---|
| $0000 to $007F | the song's state: track positions, tempo, echo, key masks. Kept aside with the song |
| $0080 to $00DD | the driver's own state: command, S-CPU fades, voices taken by effects, work bytes |
| $00F0 to $00FF | hardware: DSP, ports, timers |
| $0100 to $01AF | echo filter fades, vibrato and tremolo delay, depth and growth; the stack comes down from the top of the page |
| $0200 to $178E | code, with the table TransferModes inside it at $119F |
| $178F to $19B6 | tables and the eight system sounds |
| $1A00 | InstrumentTuning, two bytes an instrument |
| $1A80 | InstrumentAdsr, two bytes an instrument |
| $1B00 | SampleDirectory, four bytes a sample |
| $1C00 | the song: header, then sequences |
| $2C00 | EffectTracks, two addresses per game effect, then the effects' sequences |
| $4800 up | samples: those always there, then the song's |
| up to $F4FF | the echo buffer, 2 KB for each 16 ms, ending at $F500 |
| $F600 to $F9FF | per-track words and loop slots |
| $FA00 to $FF9F | the song kept aside: a copy of $F600 to $F9FF, $0000 to $007F and $0100 to $019F |

A track is known by its offset, 0 to 30 in steps of 2, which is also the index of
its words: 0 to 14 are the song's eight tracks, 16 to 30 the effects'. Tracks t
and t + 16 share a voice. Two byte arrays are often laced into one array
of words, the second in the odd bytes.

At reset the S-CPU uploads, after the driver, the effects to $2C00, eight
samples to $4800 with their directory, envelopes and tunings at entries 0
up. A song brings its own instruments as numbers 32 up and its samples after
the fixed ones. A song longer than $1000 bytes runs over the effects at
$2C00, which the S-CPU sends again later.

## Ports

A command is up to four bytes: the parameters in ports 1 to 3, then the command
in port 0. The driver reads port 0 until two reads agree, takes all four, clears
the ports, and answers with the command in port 0, where it stands until the next tick. It looks between timer ticks
and once in every music tick. A command number not listed does nothing.

| Command | Port 1 | Port 2 | Port 3 | What |
|---|---|---|---|---|
| $10 | song | volume | | play a song from its first set of tracks; the S-CPU then sends its data |
| $11 | song | volume | | the same from its second set |
| $14, $15 | song | volume | | as $10 and $11, but the song now playing is kept aside first |
| $18 | effect | pan | | play a game effect |
| $20 to $2F | | | | play a system sound; there are eight: 0 to 4, 8, 9 and 12 |
| $80 | time | volume | | set or fade music and effect volume |
| $81 | time | volume | | music volume alone; a fade to 0 is followed in port 3 |
| $82 | time | volume | | effect volume alone; when a fade reaches 0 the effects stop |
| $83 | time | pan | | effect pan |
| $84 | time | ratio | | tempo ratio: 0 as written, up to $7F faster, $80 to $FF slower |
| $85 | time | ratio | | pitch ratio, the same way |
| $89 | | | | every music voice takes its next conditional jump |
| $F0, $F1, $F2 | | | | stop everything; the music; the effects |
| $F3 | mono | | | 0 stereo, else mono |
| $F4 | voices | | | silence these voices |
| $F5 | pause | | | not 0 holds music and effects, 0 goes on; system sounds are not held |
| $F6 | fast | | | not 0 runs the music as fast as it goes |
| $FC | delay | | | echo delay, 0 to 15 times 16 ms |
| $FD | register | value | | write a DSP register |
| $FE | | | | receive data |
| $FF | mode | on | | 1 level report; 2 hold the echo's registers; $F0 back to the boot program |

Times count steps of seven timer ticks, about 34 ms; 0 is at once.

On every tick the driver puts out:

| Port | Normally | In report mode |
|---|---|---|
| 0 | 0 | a voice's level |
| 1 | the song's mark (sequence command $F9 counts it up) | a voice's level |
| 2 | voices that have still to take the conditional jump | a voice's level |
| 3 | voices the song plays; while the music fades to 0, the steps left | a voice's level |

A level has the left side in bits 4 to 6 and the right in bits 0 to 2. Voices 0
to 3 and 4 to 7 take turns, bit 7 set for the second four.

### Sending data

After $10, $11, $14, $15 or $FE the driver takes blocks until it is told to stop.

1. The S-CPU opens a block with an address in ports 2 and 3, a kind in port 1 and a count
   that is not 0 in port 0. The driver answers with the kind in port 1 and the count in port 0.
2. For each step the S-CPU puts data in the ports and a new count in port 0,
   and waits until the driver answers with that count.
3. $F0 in port 0 ends the block and opens the next one in the same step, with its kind and
   address in the other ports. Kind $F0 ends the transfer instead.

| Kind | A step carries |
|---|---|
| 1 | one byte in port 3 |
| 2 | two bytes in ports 2 and 3 |
| 3 | three bytes in ports 1 to 3 |
| 7 | moves within memory: the block's address is the source, then come a target, a length, and the source of the next move |
| others | nothing: the block is skipped |

Addresses below $1A00 and from $F500 up are refused, so data cannot run over the
driver or its work area. $F0 in port 1 with $FF in port 0 in the middle of a block means the
S-CPU was reset: the driver returns to the boot program.

## Clocks

Timer 0 ticks every 4.875 ms. On each tick `MainLoop` writes the DSP, puts out the
ports, and then:

- every seventh tick steps the S-CPU's fades (`StepSoundFades`);
- adds the song's tempo, scaled by the S-CPU's ratio, to a byte; each carry is
  one music tick: every music track, then the song's fades, then a look for commands;
- adds $78 to a second byte; each carry is one effect tick, for tracks 24 to
  30, voices 4 to 7;
- works out volume and pitch of the voices that sound (`UpdateVoice`).

Timer 1, at 16 ms, only measures the echo delay.

## Songs and tracks

A song starts with the address it was written for and an end address, then two sets of eight
track addresses. A track address equal to the end stands for no track. Where a song
lies less where it was written for is added to every address in it, so a song
can be loaded elsewhere than it was made for.

### Notes

| Byte | What |
|---|---|
| $00 to $A7 | a note: the byte over 14 is the semitone (0 to 11), the rest its length |
| $A8 to $B5 | a tie: the note goes on, the byte less $A8 its length |
| $B6 to $C3 | a rest, the byte less $B6 its length |
| $C4 to $FF | a command |

The 14 lengths are in `NoteLengths`. Command $E8 gives the next event another
length in ticks. A note is keyed off when two ticks are left, unless
`FindNextNote`, which reads ahead through loops and jumps, has found a tie, or a slur or
roll that goes on.

### Commands

| Byte | Parameters | What |
|---|---|---|
| $C4 | volume | track volume, 0 to 127 |
| $C5 | ticks, volume | fade it |
| $C6 | pan | track pan, 0 left, $40 middle, $7F right |
| $C7 | ticks, pan | fade it |
| $C8 | ticks, semitones | the next note slides by so much |
| $C9 | delay, rate, depth | vibrato; the top two bits of the depth are the shape |
| $CA | | vibrato off |
| $CB | delay, rate, depth | tremolo, the same way |
| $CC | | tremolo off |
| $CD | ticks, depth | wander from side to side |
| $CE | | stop that |
| $CF | frequency | noise frequency, 0 to 31 |
| $D0, $D1 | | noise on, off |
| $D2, $D3 | | pitch modulation on, off |
| $D4, $D5 | | echo on, off |
| $D6 | octave | set the octave |
| $D7, $D8 | | octave up, down |
| $D9 | semitones | transpose |
| $DA | semitones | transpose from where it is |
| $DB | amount | detune |
| $DC | instrument | instrument: sample, tuning, envelope |
| $DD, $DE | rate | attack (0 to 15), decay (0 to 7) |
| $DF, $E0 | value | sustain level (0 to 7), sustain rate (0 to 31) |
| $E1 | | the instrument's own envelope again |
| $E2 | count | start of a loop, played once more than the count; 0 loops for ever |
| $E3 | | end of a loop |
| $E4, $E5 | | slur on, off: only the first note is struck |
| $E6, $E7 | | roll on, off: every note is struck, none let go |
| $E8 | ticks | length of the next event |
| $E9, $EA | effect | go on with an effect's first, second sequence |
| $EB | | end of the track |
| $F0 | tempo | tempo |
| $F1 | ticks, tempo | fade it |
| $F2 | volume | echo volume, signed |
| $F3 | ticks, volume | fade it |
| $F4 | volume | volume of the whole song |
| $F5 | pass, address | jump on the given pass of a loop |
| $F6 | address | jump |
| $F7 | ticks, value | echo feedback, signed |
| $F8 | ticks, filter | one of four echo filters |
| $F9 | | raise the mark in port 1 |
| $FA | | set the mark to 0 |
| $FB | | this voice is not scaled by the song's volume |
| $FC | address | jump if command $89 has asked for it |
| $EC to $EF, $FD to $FF | | end the track |

A track has four loop slots, used in a ring, so loops go four deep.

## Voices

Eight voices are shared by three layers. The song has all eight. A game effect
takes one or two of the upper four, a system sound one of them; both take
the voice from the song, whose track goes on unheard and gets the voice back with its next
note. `zEffectVoices` and `zSystemVoices` say who has what.

Echo, noise and pitch modulation have a mask per layer; the DSP gets the song's, less
the voices taken, and the effects'. The one noise frequency is the effects' while
an effect uses it.

What a voice plays is worked out from the track's words only when something marks it in
`zVolumeChanged` or `zPitchChanged`:

- Volume: the track's volume with its tremolo, times the song's own volume (unless $FB was
  used), times the S-CPU's volume, split left and right by the pan with its pan loop. Effects
  add the S-CPU's effect pan. System sounds ignore the S-CPU's settings. Mono plays both sides
  alike. A silenced voice gets 0.
- Pitch: note and instrument tuning give the DSP pitch for octave 4, doubled or halved to the
  octave. A slide moves it, vibrato is added, and the music is scaled by the pitch ratio.

Vibrato, tremolo and pan loop each keep a level and a signed step added every tick and
turned round every so many ticks. A delayed vibrato starts at a quarter of its
step and grows.

The registers the driver shadows go to the DSP together at the start of a tick, from
`DspShadowRegisters` and `DspShadowSources`: key on, key off, noise, pitch modulation,
echo switches, echo volume, feedback, filter, flags. Changing the echo delay stops everything
for as long as the old and the new delay last, so that no old echo is heard at the wrong place.

## Oddities kept as they are

- `StartLfo` puts a tremolo's growth into the vibrato's bits, so a delayed tremolo
  does not grow, and restarts the vibrato's growth.
- `StopTrack` clears the song's "slur begun" bit for an effect track, not the effects'.
- `FindNextNote` reads an instrument command's parameter as the next event.
- `PeekEffectTrack` tests for a missing sequence the wrong way round: it reports the end
  of the track when the sequence exists.
- `PlaySystemSound` would take voice 3 with voice 4's track if effects held all four
  upper voices, which cannot happen.
- `WorkOutPitch` tests for a negative octave that cannot come out of its division.
- `SetTempoScale` marks every pitch as changed, though none is.
- Six two-byte or one-byte instructions hide in the operand of the instruction before
  them, so that a fall through skips them. The assembly writes the hiding opcode as `db`.

## Checks

    python3 tools/ff6/spcmap.py            the map: every byte is code or a table, once
    python3 tools/ff6/spcemit.py --check   the assembly is what map, names and headers give
    python3 tools/ff6/spcbuild.py          assembles, compares all 6071 bytes
    python3 tools/ff6/spcequiv.py          the C against the bytes; writes equiv.json
    python3 tools/ff6/spcequiv.py --plant  shows that a planted bug is caught

`spcequiv.py` compares every access to memory and to the hardware, in order, with the
values read and written, the memory and DSP registers at the end, the way the routine ends,
and its results. Every instruction runs. One of them, the end of the search for a free
voice in `PlaySystemSound`, the game itself never gets to: the search only starts when a
voice is free. The check gets there by changing `zVoiceBit` under the search, for the C and
the original alike. `spcmap.py` works out which registers any caller reads after a routine and
fails if `routines.csv` does not declare one of them.
