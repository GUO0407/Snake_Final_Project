#include "app.h"

#include <math.h>
#include <stdlib.h>

typedef struct { float start, end, duration, chord, grit, level; } Tone;

/* Blend a pitch sweep, harmonics and a small noise layer, then taper to silence. */
static Sound MakeCue(Tone tone)
{
    const unsigned rate = 22050;
    unsigned count = (unsigned)(tone.duration * rate);
    short *samples = malloc(count * sizeof *samples);
    if (!samples) return (Sound){0};
    float angle = 0;
    unsigned noise = 0x8efa8e21u;
    for (unsigned i = 0; i < count; ++i) {
        float progress = (float)i / (float)count;
        float envelope = fminf(1, progress * 30) * (1 - progress) * (1 - progress);
        angle += 6.2831853f * (tone.start + (tone.end - tone.start) * progress) / rate;
        noise = 1664525u * noise + 1013904223u;
        float grain = (float)((noise >> 20) & 4095u) / 2047.5f - 1.0f;
        float sample = sinf(angle) + 0.18f * sinf(2 * angle) +
                       tone.chord * sinf(1.5f * angle) + tone.grit * grain * (1 - progress);
        samples[i] = (short)(sample * tone.level * envelope);
    }
    Wave wave = {.frameCount = count, .sampleRate = rate, .sampleSize = 16,
                 .channels = 1, .data = samples};
    Sound sound = LoadSoundFromWave(wave);
    free(samples);
    return sound;
}

void AudioStart(App *app)
{
    if (app->audio_ready || app->muted) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    app->audio_ready = true;
    const Tone tones[NOTE_COUNT] = {
        [NOTE_CARGO]        = {630, 880, 0.14f, 0.14f, 0.00f, 8200},
        [NOTE_BOOST]        = {430, 1210, 0.34f, 0.32f, 0.06f, 9000},
        [NOTE_SECTOR]       = {300, 900, 0.42f, 0.27f, 0.00f, 8300},
        [NOTE_PULSE]        = {490, 250, 0.32f, 0.19f, 0.09f, 8600},
        [NOTE_CHAIN]        = {730, 1420, 0.31f, 0.34f, 0.00f, 8200},
        [NOTE_WIN]          = {440, 1100, 0.62f, 0.37f, 0.00f, 8900},
        [NOTE_WALL]         = {165, 52,  0.35f, 0.06f, 0.66f, 11000},
        [NOTE_ROCK]         = {415, 106, 0.28f, 0.59f, 0.28f, 9800},
        [NOTE_BODY]         = {252, 90,  0.28f, 0.28f, 0.24f, 9200},
        [NOTE_GATE]         = {540, 1430, 0.38f, 0.64f, 0.22f, 9700},
        [NOTE_GATE_BLOCKED] = {315, 165, 0.16f, 0.39f, 0.12f, 7000},
        [NOTE_SLOW]         = {520, 230, 0.25f, 0.22f, 0.04f, 7400},
        [NOTE_FAST]         = {480, 1250, 0.23f, 0.25f, 0.09f, 7800},
        [NOTE_SLOW_STEP]    = {320, 192, 0.13f, 0.18f, 0.02f, 5600},
        [NOTE_FAST_STEP]    = {737, 1120, 0.08f, 0.23f, 0.03f, 5700},
        [NOTE_UI_EDIT]      = {760, 590, 0.09f, 0.08f, 0.00f, 5100},
        [NOTE_UI_SELECT]    = {470, 790, 0.14f, 0.30f, 0.00f, 6200},
        [NOTE_UI_TOGGLE]    = {880, 670, 0.15f, 0.15f, 0.00f, 6500},
        [NOTE_UI_START]     = {455, 1040, 0.27f, 0.40f, 0.00f, 7300},
        [NOTE_UI_ERROR]     = {285, 155, 0.22f, 0.25f, 0.15f, 6600},
        [NOTE_UI_PAUSE]     = {610, 390, 0.16f, 0.18f, 0.00f, 5800},
        [NOTE_UI_BACK]      = {520, 310, 0.18f, 0.10f, 0.00f, 5700}
    };
    for (int i = 0; i < NOTE_COUNT; ++i) app->sounds[i] = MakeCue(tones[i]);
}

void AudioPlay(const App *app, Cue cue)
{
    if (app->audio_ready && !app->muted && IsSoundValid(app->sounds[cue])) {
        PlaySound(app->sounds[cue]);
    }
}

void AudioUI(App *app, Cue cue)
{
    AudioStart(app);
    AudioPlay(app, cue);
}

void AudioToggleMute(App *app)
{
    if (app->muted) {
        app->muted = false;
        AudioUI(app, NOTE_UI_TOGGLE);
        return;
    }
    AudioStart(app);
    if (app->audio_ready) {
        for (int i = 0; i < NOTE_COUNT; ++i) {
            if (IsSoundValid(app->sounds[i])) StopSound(app->sounds[i]);
        }
    }
    AudioPlay(app, NOTE_UI_TOGGLE);
    app->muted = true;
}

void AudioStop(App *app)
{
    if (!app->audio_ready) return;
    for (int i = 0; i < NOTE_COUNT; ++i) {
        if (IsSoundValid(app->sounds[i])) UnloadSound(app->sounds[i]);
    }
    CloseAudioDevice();
    app->audio_ready = false;
}
