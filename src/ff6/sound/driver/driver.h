/*
 * driver.h: the sound driver's memory, hardware and routines.
 *
 * The driver runs on the console's sound processor, the SPC700, from $0200
 * of its own 64 KB of RAM. Every access to that RAM and to the hardware
 * registers in it goes through rd8 and wr8, which whoever runs this code
 * provides.
 *
 * A track is known by its offset into the per-track words: 0, 2 ... 14 are
 * the song's eight tracks and 16 ... 30 the effects' eight. Tracks n and
 * n + 16 play on the same DSP voice, and the effect wins.
 */
#ifndef FF6_SOUND_DRIVER_H
#define FF6_SOUND_DRIVER_H

#ifndef FF6_TYPES_H
#define FF6_TYPES_H
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
#endif

/* The sound processor's memory, one access a call. */
u8 rd8(u16 address);
void wr8(u16 address, u8 value);

/* Hands the processor back to the console's own boot program, which waits
   for a new upload. It never returns. */
_Noreturn void RunBootRom(void);

/* The hardware registers. */
enum {
    CONTROL = 0xF1, DSP_ADDRESS = 0xF2, DSP_DATA = 0xF3, PORT0 = 0xF4, PORT1 = 0xF5, PORT2
    = 0xF6, PORT3 = 0xF7, TIMER0 = 0xFA, TIMER1 = 0xFB, TIMER2 = 0xFC, COUNTER0 = 0xFD,
    COUNTER1 = 0xFE
};

/* The DSP's registers. The first five are a voice's: add its number times 16. */
enum {
    DSP_VOLUME_LEFT = 0x00, DSP_VOLUME_RIGHT = 0x01, DSP_PITCH = 0x02, DSP_SAMPLE = 0x04,
    DSP_ENVELOPE = 0x05, DSP_GAIN = 0x07, DSP_OUTPUT = 0x09,
    DSP_MAIN_LEFT = 0x0C, DSP_MAIN_RIGHT = 0x1C, DSP_ECHO_LEFT = 0x2C, DSP_ECHO_RIGHT = 0x3C,
    DSP_KEY_OFF = 0x5C, DSP_FLAGS = 0x6C, DSP_PITCH_MOD = 0x2D, DSP_NOISE = 0x3D,
    DSP_ECHO_ON = 0x4D, DSP_DIRECTORY = 0x5D, DSP_ECHO_PAGE = 0x6D, DSP_ECHO_DELAY = 0x7D,
    DSP_VOICE = 0x10, DSP_END = 0x80, DSP_ECHO_WRITES_OFF = 0x20
};

/* The driver's memory (config/ff6/spc/ram.csv says what each is for). */
enum {
    zSongOffset = 0x0000, zTrackPos = 0x0002, zKeyOn = 0x0022, zMusicStarted = 0x0023, zKeyOff =
    0x0024, zTrackWait = 0x0025, zLoopDepth = 0x0026, zTempo = 0x0045, zMusicClock = 0x0047,
    zEffectClock = 0x0048, zTempoFadeTime = 0x0049, zTempoStep = 0x004A, zEchoVolume = 0x004C,
    zEchoVolumeStep = 0x004E, zEchoVolumeFadeTime = 0x0050, zSongVolume = 0x0051, zMusicVoices =
    0x0052, zMusicEcho = 0x0053, zEffectEcho = 0x0054, zMusicNoise = 0x0055, zEffectNoise = 0x0056,
    zMusicPitchMod = 0x0057, zEffectPitchMod = 0x0058, zMusicHold = 0x0059, zEffectHold = 0x005A,
    zMusicSlur = 0x005B, zEffectSlur = 0x005C, zMusicSlurred = 0x005D, zEffectSlurred = 0x005E,
    zMusicRoll = 0x005F, zEffectRoll = 0x0060, zFullVolume = 0x0061, zMusicNoiseClock = 0x0062,
    zEffectNoiseClock = 0x0063, zEchoFilter = 0x0065, zEchoFeedback = 0x0075, zEchoFilterFadeTime =
    0x0077, zEchoFeedbackFadeTime = 0x0078, zEchoFeedbackStep = 0x0079, zSongMark = 0x007B,
    zEchoDelay = 0x0080, zEchoDelayOld = 0x0081, zEffectVoices = 0x0083, zSystemVoices = 0x0084,
    zSoundFlags = 0x0085, zModeFlags = 0x0086, zEchoOn = 0x0087, zNoiseOn = 0x0088, zPitchModOn =
    0x0089, zDspFlags = 0x008A, zCommand = 0x008B, zParam1 = 0x008C, zParam2 = 0x008D, zVoiceBit =
    0x008F, zPointer = 0x0090, zPointer2 = 0x0092, zTemp = 0x0098, zVoiceQueue = 0x00A0, zTemp2 =
    0x00A1, zParam = 0x00A2, zTrack = 0x00A3, zMutedVoices = 0x00A4, zMusicVolume = 0x00A5,
    zEffectVolume = 0x00A7, zMusicVolumeStep = 0x00A9, zEffectVolumeStep = 0x00AB,
    zMusicVolumeFadeTime = 0x00AD, zEffectVolumeFadeTime = 0x00AF, zEffectPan = 0x00B1,
    zEffectPanStep = 0x00B3, zEffectPanFadeTime = 0x00B5, zTempoScale = 0x00B6, zTempoScaleStep =
    0x00B8, zTempoScaleFadeTime = 0x00BA, zPitchScale = 0x00BB, zPitchScaleStep = 0x00BD,
    zPitchScaleFadeTime = 0x00BF, zMath = 0x00C0, zMath2 = 0x00C2, zSongPart = 0x00C4, zPeekDepth =
    0x00C5, zSavedSong = 0x00C6, zSong = 0x00C7, zFadeDivider = 0x00C8, zVoiceLevels = 0x00C9,
    zPausedMusic = 0x00D9, zPausedEffects = 0x00DA, zVolumeChanged = 0x00DB, zPitchChanged = 0x00DC,
    zJumpArmed = 0x00DD, vEchoFilterStep = 0x0100, vVibratoDelay = 0x0110, vVibratoDelayLeft =
    0x0111, vTremoloDelay = 0x0130, vTremoloDelayLeft = 0x0131, vSlideInterval = 0x0150,
    vVibratoDepth = 0x0151, vTremoloDepth = 0x0170, vPanLoopDepth = 0x0171, vLfoGrowth = 0x0190,
    InstrumentTuning = 0x1A00, InstrumentAdsr = 0x1A80, SampleDirectory = 0x1B00, SongHeader =
    0x1C00, SongTracks = 0x1C04, SongData = 0x1C24, EffectTracks = 0x2C00, StrayOperand = 0xADEB,
    vOctave = 0xF600, vInstrument = 0xF601, vVolume = 0xF620, vVolumeStep = 0xF640, vPan = 0xF660,
    vPanStep = 0xF680, vVolumeFadeTime = 0xF6A0, vPanFadeTime = 0xF6A1, vVibratoRate = 0xF6C0,
    vVibratoTimer = 0xF6C1, vTremoloRate = 0xF6E0, vTremoloTimer = 0xF6E1, vPanLoopRate = 0xF700,
    vPanLoopTimer = 0xF701, vSlideTime = 0xF720, vTranspose = 0xF721, vTuning = 0xF740, vDetune =
    0xF760, vNote = 0xF761, vSlideStep = 0xF780, vPanLoopStep = 0xF7A0, vVibratoStep = 0xF7C0,
    vVibratoStepNow = 0xF7E0, vTremoloStep = 0xF800, vTremoloStepNow = 0xF820, vVibratoLevel =
    0xF840, vTremoloLevel = 0xF860, vPanLoopLevel = 0xF880, vSlideStepLow = 0xF8A0, vSlideFraction =
    0xF8A1, vVibratoPitch = 0xF8C0, vPitch = 0xF8E0, vAdsr = 0xF900, vLoopPass = 0xF920, vLoopsLeft
    = 0xF940, vLoopStart = 0xF980, SavedTracks = 0xFA00, SavedZeroPage = 0xFE00, SavedPageOne =
    0xFF00
};

/* The tables in the driver's own image. */
enum {
    TransferModes = 0x119F, NoteFrequencies = 0x178F, EchoFilters = 0x17A9, UnusedLevels = 0x17C9,
    NoteLengths = 0x17D1, SystemSounds = 0x17DF, SystemSound0 = 0x17FF, SystemSound1 = 0x180A,
    SystemSound2 = 0x1815, SystemSound3 = 0x1820, SystemSound4 = 0x1832, SystemSound8 = 0x183E,
    SystemSound9 = 0x1857, SystemSound12 = 0x186F, TrackCommands = 0x1881, TrackCommandLengths =
    0x18F9, SongCommands = 0x1935, ControlCommands = 0x1955, DspShadowRegisters = 0x1995,
    DspShadowSources = 0x19A6
};

enum {
    FIRST_EFFECT_TRACK = 0x10, TRACK_END = 0x20,   /* offsets of the effects' tracks */
    LAST_TRACK = 0x1E, LAST_TRACK_BIT = 0x80,
    EFFECT_VOICES = 0xF0,                          /* the voices an effect may take */
    NO_SONG = 0xFF, ALL = 0xFF,
    /* zSoundFlags */
    SOUND_MONO = 0x01, SOUND_PLAIN = 0x04, SOUND_FADING_OUT = 0x08,
    /* zModeFlags */
    MODE_REPORT_HALF = 0x10, MODE_FAST = 0x20, MODE_NO_ECHO_WRITES = 0x40, MODE_REPORT = 0x80,
    /* sequence bytes: notes below $A8 count length by 14s, then ties, then rests */
    NOTE_LENGTHS = 14, NOTE_TIE = 0xA8, NOTE_REST = 0xB6, TRACK_COMMAND = 0xC4,
    /* the shape in bits 6 and 7 of a vibrato's or tremolo's depth */
    LFO_DOWN = 0x80, LFO_BOTH = 0xC0
};

/* The sequence commands the look-ahead knows. */
enum {
    COMMAND_INSTRUMENT = 0xDC, COMMAND_END_LOOP = 0xE3, COMMAND_SLUR_OFF = 0xE5,
    COMMAND_ROLL_OFF = 0xE7, COMMAND_EFFECT_1 = 0xE9, COMMAND_EFFECT_2 = 0xEA,
    COMMAND_END = 0xEB, COMMAND_JUMP_ON_PASS = 0xF5, COMMAND_JUMP = 0xF6
};

/* What a division leaves, as the processor's DIV does it: past a quotient
   of 511 both results are not a division's any more. */
typedef struct { u8 quotient, remainder; } Division;

static inline Division divide(u16 value, u8 by)
{
    u8 high = (u8)(value >> 8);
    Division d;

    if (high < by * 2) {
        d.quotient = (u8)(value / by);
        d.remainder = (u8)(value % by);
    } else {
        int over = value - by * 512;
        d.quotient = (u8)(255 - over / (256 - by));
        d.remainder = (u8)(by + over % (256 - by));
    }
    return d;
}

static inline u16 word(u8 low, u8 high) { return (u16)(low | high << 8); }
static inline u8 low_byte(u16 v) { return (u8)v; }
static inline u8 high_byte(u16 v) { return (u8)(v >> 8); }

/* The high byte of a product: a fraction of a value. */
static inline u8 scale(u8 value, u8 by) { return (u8)(value * by >> 8); }

/* Words: low byte first unless the name says otherwise. */
static inline u16 rd16(u16 address)
{
    u8 low = rd8(address);
    u8 high = rd8((u16)(address + 1));
    return word(low, high);
}

static inline u16 rd16_high_first(u16 address)
{
    u8 high = rd8((u16)(address + 1));
    u8 low = rd8(address);
    return word(low, high);
}

static inline void wr16(u16 address, u16 value)
{
    wr8(address, low_byte(value));
    wr8((u16)(address + 1), high_byte(value));
}

/* A byte or a word of memory changed in place. */
static inline void set_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) | bits)); }
static inline void clear_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) & ~bits)); }
static inline void flip_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) ^ bits)); }

static inline void put_bit(u16 address, u8 bit, bool on)
{
    u8 rest = (u8)(rd8(address) & ~bit);
    wr8(address, on ? rest | bit : rest);
}

static inline void copy8(u16 to, u16 from) { wr8(to, rd8(from)); }
static inline void copy16(u16 to, u16 from) { copy8(to, from); copy8((u16)(to + 1), (u16)(from + 1)); }

static inline u8 increase(u16 address) { u8 v = (u8)(rd8(address) + 1); wr8(address, v); return v; }
static inline u8 decrease(u16 address) { u8 v = (u8)(rd8(address) - 1); wr8(address, v); return v; }

static inline u16 increase16(u16 address)
{
    u8 low = increase(address);
    u8 high = rd8((u16)(address + 1));
    high = (u8)(high + (low == 0));
    wr8((u16)(address + 1), high);
    return word(low, high);
}

static inline u16 decrease16(u16 address)
{
    u8 low = decrease(address);
    u8 high = rd8((u16)(address + 1));
    high = (u8)(high - (low == 0xFF));
    wr8((u16)(address + 1), high);
    return word(low, high);
}

static inline void negate16(u16 address)
{
    flip_bits(address, 0xFF);
    flip_bits((u16)(address + 1), 0xFF);
    (void)increase16(address);
}

static inline void halve16(u16 address)
{
    u8 high = rd8((u16)(address + 1));
    u8 low;
    wr8((u16)(address + 1), high >> 1);
    low = rd8(address);
    wr8(address, (u8)(high << 7 | low >> 1));
}

static inline void double16(u16 address)
{
    u8 low = rd8(address);
    u8 high;
    wr8(address, (u8)(low << 1));
    high = rd8((u16)(address + 1));
    wr8((u16)(address + 1), (u8)(high << 1 | low >> 7));
}

/* A set of voices shifted by one place; what it held before. */
static inline u8 shift_down(u16 address) { u8 v = rd8(address); wr8(address, v >> 1); return v; }
static inline u8 shift_up(u16 address) { u8 v = rd8(address); wr8(address, (u8)(v << 1)); return v; }

/* The routines, by file. */
/* main.c */
_Noreturn void DriverStart(void);
_Noreturn void MainLoop(void);
bool TickTracks(void);

/* song_fades.c */
void StepSongFades(void);
void SetTempo(u8 param);
void FadeTempo(u8 track, u8 param);
void SetSongVolume(u8 param);
void SetEchoVolume(u8 param);
void FadeEchoVolume(u8 track, u8 param);
void FadeEchoFeedback(u8 track, u8 param);
void FadeEchoFilter(u8 track, u8 param);
void RaiseSongMark(void);
void ClearSongMark(void);

/* tracks.c */
void StepTrack(u8 track);
bool RunTrackCommand(u8 track, u8 command);
u8 ReadTrackByte(u8 track);
u8 FindNextNote(u8 track);
bool EndTrack(u8 track);
void StopTrack(u8 track);

/* pitch.c */
void WorkOutPitch(u8 track, u8 note);
void WriteVoicePitch(u8 track);

/* dsp.c */
void WriteDsp(u8 dsp_register, u8 value);
void WriteDspDirect(void);

/* commands.c */
void ClearPorts(void);
bool PollCommand(void);
bool RunControlCommand(u8 command);
void SetMono(void);
void StopSounds(void);
void MuteVoices(void);
bool PauseSounds(void);
void SetFastForward(void);
void ArmSongJump(void);
void SetDriverMode(void);
void NoCommand(void);

/* voices.c */
void StepTrackFades(u8 track);
void UpdateVoice(u8 track);
void WriteVoiceVolume(u8 track);
u16 TurnLfo(u8 growth);
u8 AddPan(u8 offset, u8 pan);

/* songs.c */
void SaveAndPlaySong(void);
void PlaySong(void);
void SaveAndPlaySongPart2(void);
void PlaySongPart2(void);
void StartSong(void);
void ResetTrack(u8 track);
void SaveSong(void);
void RestoreSong(void);

/* effects.c */
void PlayEffect(void);
void PlaySystemSound(u8 command);

/* sound_fades.c */
void SetVolumes(void);
u16 FadeStep(u8 distance, bool up);
void SetEffectPan(void);
void SetTempoScale(void);
void SetPitchScale(void);
void StepSoundFades(void);

/* transfer.c */
void ReceiveTransfer(void);
void ReceiveTriples(u8 *count);
void ReceiveWords(u8 *count);
void ReceiveBytes(u8 *count);
void SkipTransfer(u8 *count);
void MoveBlocks(u8 *count);
bool NextTransferWord(u8 *count);

/* echo_delay.c */
void WaitEchoTime(u16 address);
void SetEchoDelay(void);
void BeginEchoDelay(void);
void FinishEchoDelay(void);

/* level_report.c */
void ReportLevels(void);

/* track_levels.c */
void SetTrackVolume(u8 track, u8 param);
void FadeTrackVolume(u8 track, u8 param);
void SetTrackPan(u8 track, u8 param);
void FadeTrackPan(u8 track, u8 param);

/* track_notes.c */
void SetSlide(u8 track, u8 param);
void AddTranspose(u8 track, u8 param);
void SetTranspose(u8 track, u8 param);
void RaiseOctave(u8 track);
void LowerOctave(u8 track);
void SetOctave(u8 track, u8 param);
void SetInstrument(u8 track, u8 instrument);
void WriteInstrument(u8 track);
void SetAttack(u8 track, u8 param);
void WriteEnvelope(u8 track);
void SetDecay(u8 track, u8 param);
void SetSustainLevel(u8 track, u8 param);
void SetSustainRate(u8 track, u8 param);
void ResetEnvelope(u8 track);
void SetNoteLength(u8 track, u8 param);
void SetDetune(u8 track, u8 param);

/* track_lfo.c */
void SetVibrato(u8 track, u8 param);
void RestartVibrato(u8 track);
void WorkOutLfoStep(u8 param);
u8 StartLfo(u8 delay, u8 other_growth);
void StopVibrato(u8 track, u8 param);
void SetTremolo(u8 track, u8 param);
void RestartTremolo(u8 track);
void StopTremolo(u8 track, u8 param);
void SetPanLoop(u8 track, u8 param);
void StopPanLoop(u8 track, u8 param);

/* track_switches.c */
void EchoOn(u8 track);
void UpdateEcho(void);
void EchoOff(u8 track);
void NoiseOn(u8 track);
void UpdateNoise(void);
void NoiseOff(u8 track);
void SetNoiseFrequency(u8 track, u8 param);
void PitchModOn(u8 track);
void UpdatePitchMod(void);
void PitchModOff(u8 track);
void IgnoreSongVolume(void);
void SlurOn(u8 track);
void SlurOff(u8 track);
void RollOn(u8 track);
void RollOff(u8 track);

/* track_jumps.c */
bool PlayEffectTrack1(u8 track, u8 effect);
bool PlayEffectTrack2(u8 track, u8 effect);
bool GoToEffectTrack(u8 track, u8 effect, u8 which);
u16 FindEffectTrack(u8 effect, u8 which);
bool PeekEffectTrack1(u8 offset);
bool PeekEffectTrack2(u8 offset);
bool PeekEffectTrack(u8 effect, u8 which);
void JumpTrack(u8 track, u8 param);
void PeekJump(u8 offset);
void JumpOnPass(u8 track, u8 pass);
void PeekJumpOnPass(u8 track);
void StartLoop(u8 track);
void EndLoop(u8 track);
void PeekEndLoop(u8 track);
void JumpIfArmed(u8 track, u8 param);

/* The first two bytes of a fade: its time, kept twice, and its target. */
static inline u8 read_fade(u8 track, u16 time, u8 ticks)
{
    wr8(time, ticks);
    wr8(zParam1, ticks);
    return ReadTrackByte(track);
}

#endif
