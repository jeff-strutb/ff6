/*
 * synth.c: the voices and their mix (synth.h). A voice reads its sample at a
 * place between two values, smoothed over four of them by a bell curve, the
 * soft top the samples were made for. It starts at a sample's second value: a
 * high note that skips every other one sounds of those it meets. It goes into
 * the mix and, if it is routed there, into the echo: a delay line whose end
 * passes a filter of eight taps, is heard at a volume of its own and goes back
 * into the line.
 */
#include "sound/synth.h"

#include <math.h>
#include <string.h>

#include "system/state.h"

typedef enum Stage { SILENT, RISING, FALLING, SUSTAINED, LET_GO } Stage;

typedef struct SynthVoice {
    SynthSample sample;
    u32 at;                     /* the place in the sample, and how far on to the next value */
    float between;
    float rate;
    float volume[2];
    SynthEnvelope envelope;
    float level;                /* the envelope's now */
    Stage stage;
    bool held, noise, echo, bent;
} SynthVoice;

enum { SMOOTHING = 256, SMOOTHED = 4, ECHO_LONGEST = 15 * 512, ECHO_TAPPED = 8 };
#define LET_GO_STEP (1.0f / 256.0f)

static SynthVoice voices[SYNTH_VOICES];
STATE_LINKS(voices, sample.values);
static float main_volume;

/* Of the values before, at, and two after a place in a sample, by how far on it is. */
static float weights[SMOOTHING][SMOOTHED];
static bool weights_made;

static u32 noise_bits;                          /* 15 bits that feed on themselves */
static float noise_step, noise_due;

static float echo_line[ECHO_LONGEST][2];
static u32 echo_frames, echo_at;
static float echo_heard[ECHO_TAPPED][2];        /* the line's last eight frames, from echo_newest back */
static unsigned echo_newest;
static float echo_taps[ECHO_TAPPED], echo_volume, echo_feedback;

/* How many frames lie between two steps of an envelope or of the noise, by rate; 0 for never. */
static const u16 rate_frames[32] = {
    0, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80,
    64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1
};

/* A fall takes a 256th of the level at each step of its rate. */
static float fall_at(unsigned rate)
{
    return rate_frames[rate] == 0 ? 0.0f : 1.0f / (256.0f * rate_frames[rate]);
}

SynthEnvelope synth_envelope_of(u8 attack, u8 decay, u8 sustain_level, u8 sustain_rate)
{
    enum { FASTEST_ATTACK = 15 };
    SynthEnvelope envelope;

    envelope.rise = attack == FASTEST_ATTACK ? 0.5f : 1.0f / (64.0f * rate_frames[attack * 2 + 1]);
    envelope.fall = fall_at(decay * 2u + 16);
    envelope.sustain = (float)(sustain_level + 1) / 8.0f;
    envelope.held_fall = fall_at(sustain_rate);
    return envelope;
}

static void make_weights(void)
{
    for (unsigned i = 0; i < SMOOTHING; i++) {
        float on = (float)i / SMOOTHING;
        float sum = 0.0f;

        for (int k = 0; k < SMOOTHED; k++) {
            float distance = on - (float)(k - 1);

            weights[i][k] = expf(-1.26f * distance * distance);
            sum += weights[i][k];
        }
        for (int k = 0; k < SMOOTHED; k++) {
            weights[i][k] /= sum;
        }
    }
    weights_made = true;
}

void synth_reset(void)
{
    if (!weights_made) {
        make_weights();
    }
    memset(voices, 0, sizeof voices);
    main_volume = 0.0f;
    noise_bits = 0x4000;
    noise_step = 0.0f;
    noise_due = 0.0f;
    echo_volume = 0.0f;
    echo_feedback = 0.0f;
    memset(echo_taps, 0, sizeof echo_taps);
    synth_echo_length(0);
}

void synth_key_on(unsigned v, SynthSample sample)
{
    SynthVoice *voice = &voices[v];

    voice->sample = sample;
    voice->at = sample.length > 1 ? 1 : 0;
    voice->between = 0.0f;
    voice->level = 0.0f;
    voice->stage = sample.values == NULL ? SILENT : RISING;
}

void synth_key_off(unsigned v)
{
    if (voices[v].stage != SILENT) {
        voices[v].stage = LET_GO;
    }
}

void synth_envelope(unsigned v, SynthEnvelope envelope)
{
    voices[v].envelope = envelope;
    voices[v].held = false;
}

void synth_hold(unsigned v, bool on)
{
    voices[v].held = on;
}

void synth_rate(unsigned v, float rate)
{
    voices[v].rate = rate;
}

void synth_volume(unsigned v, float left, float right)
{
    voices[v].volume[0] = left;
    voices[v].volume[1] = right;
}

void synth_route(unsigned v, bool noise, bool echo, bool bent)
{
    voices[v].noise = noise;
    voices[v].echo = echo;
    voices[v].bent = bent;
}

void synth_main_volume(float volume)
{
    main_volume = volume;
}

void synth_noise_rate(u8 rate)
{
    noise_step = rate_frames[rate] == 0 ? 0.0f : 1.0f / rate_frames[rate];
}

void synth_echo_length(u32 frames)
{
    echo_frames = frames > ECHO_LONGEST ? ECHO_LONGEST : frames == 0 ? 1 : frames;
    echo_at = 0;
    memset(echo_line, 0, sizeof echo_line);
    memset(echo_heard, 0, sizeof echo_heard);
}

void synth_echo(float volume, float feedback, const float taps[8])
{
    echo_volume = volume;
    echo_feedback = feedback;
    memcpy(echo_taps, taps, sizeof echo_taps);
}

static float within_one(float value)
{
    return value < -1.0f ? -1.0f : value > 1.0f ? 1.0f : value;
}

/* The next value of the noise, or the same one again until its rate asks for another. */
static float next_noise(void)
{
    noise_due += noise_step;
    if (noise_due >= 1.0f) {
        noise_due -= 1.0f;
        noise_bits = noise_bits >> 1 | ((noise_bits ^ noise_bits >> 1) & 1) << 14;
    }
    return (float)(noise_bits >= 0x4000 ? (s32)noise_bits - 0x8000 : (s32)noise_bits) / 0x4000;
}

/* What a fall takes off a level in one frame. The quieter a note, the more even its fall, so that it does end. */
static float fallen(float level, float part)
{
    return level - (level + 1.0f / 16.0f) * part;
}

/* One frame of a voice's envelope. */
static void step_envelope(SynthVoice *voice)
{
    if (voice->stage == LET_GO) {
        voice->level -= LET_GO_STEP;
        if (voice->level <= 0.0f) {
            voice->level = 0.0f;
            voice->stage = SILENT;
        }
        return;
    }
    if (voice->held) {
        return;
    }
    switch (voice->stage) {
    case RISING:
        voice->level += voice->envelope.rise;
        if (voice->level >= 1.0f) {
            voice->level = 1.0f;
            voice->stage = FALLING;
        }
        break;
    case FALLING:
        if (voice->level <= voice->envelope.sustain) {
            voice->stage = SUSTAINED;
        }
        voice->level = fallen(voice->level, voice->stage == FALLING ? voice->envelope.fall : voice->envelope.held_fall);
        break;
    default:
        voice->level = fallen(voice->level, voice->envelope.held_fall);
        break;
    }
    if (voice->level < 0.0f) {
        voice->level = 0.0f;
    }
}

/* Moves a voice on in its sample; one that does not loop falls silent at its end, noise or not. */
static void step_place(SynthVoice *voice, float rate)
{
    const SynthSample *sample = &voice->sample;
    u32 whole;

    voice->between += rate;
    whole = (u32)voice->between;
    voice->between -= (float)whole;
    voice->at += whole;
    if (voice->at < sample->length) {
        return;
    }
    if (sample->loop < sample->length) {
        voice->at = sample->loop + (voice->at - sample->length) % (sample->length - sample->loop);
    } else {
        voice->at = 0;
        voice->stage = SILENT;
    }
}

/* The rate of a voice bent by what the one below gives: as far down as to stand still, and up to twice as fast, but
   never more than four values a frame. The bend goes in steps, each rounded down. That is a little flat on the whole, and
   two voices at the same pitch drift apart by it, which is the sound of some effects. */
static float bent_rate(float rate, float below)
{
    const float bend_steps = 1024.0f, rate_steps = 4096.0f, fastest = 4.0f;
    float bend = floorf(below * bend_steps) / bend_steps;
    float bent = rate + floorf(rate * bend * rate_steps) / rate_steps;

    return bent > fastest ? fastest : bent;
}

/* One frame of a voice before its volumes. `below` is what the voice below gave in this frame. */
static float step_voice(SynthVoice *voice, float noise, float below)
{
    float value;

    step_envelope(voice);
    if (voice->noise) {
        value = noise;
    } else {
        const s16 *values = voice->sample.values + voice->at;
        const float *weight = weights[(unsigned)(voice->between * SMOOTHING) % SMOOTHING];

        value = (weight[0] * values[-1] + weight[1] * values[0] + weight[2] * values[1] + weight[3] * values[2])
                / 32768.0f;
    }
    value *= voice->level;
    step_place(voice, voice->bent ? bent_rate(voice->rate, below) : voice->rate);
    return value;
}

/* One frame of the echo on one side: what is heard of it. `in` is what the voices send it. */
static float step_echo(unsigned side, float in)
{
    float heard = 0.0f;

    echo_heard[echo_newest][side] = echo_line[echo_at][side];
    for (unsigned tap = 0; tap < ECHO_TAPPED; tap++) {
        heard += echo_heard[(echo_newest + 1 + tap) % ECHO_TAPPED][side] * echo_taps[tap];
    }
    heard = within_one(heard);
    echo_line[echo_at][side] = within_one(in + heard * echo_feedback);
    return heard;
}

void synth_render(float *lr, u32 frames)
{
    for (u32 frame = 0; frame < frames; frame++) {
        float mix[2] = { 0.0f, 0.0f }, into_echo[2] = { 0.0f, 0.0f };
        float noise = next_noise();
        float out = 0.0f;       /* of the voice before in this frame, for the one it bends */

        for (unsigned v = 0; v < SYNTH_VOICES; v++) {
            SynthVoice *voice = &voices[v];

            out = voice->stage == SILENT ? 0.0f : step_voice(voice, noise, out);
            for (unsigned side = 0; side < 2; side++) {
                float part = out * voice->volume[side];

                mix[side] = within_one(mix[side] + part);
                if (voice->echo) {
                    into_echo[side] = within_one(into_echo[side] + part);
                }
            }
        }
        echo_newest = (echo_newest + 1) % ECHO_TAPPED;
        for (unsigned side = 0; side < 2; side++) {
            lr[2 * frame + side] += mix[side] * main_volume + step_echo(side, into_echo[side]) * echo_volume;
        }
        echo_at = (echo_at + 1) % echo_frames;
    }
}
