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

/* A Doppler-like pitch lift with airy turbulence and a short, glassy tail. */
static Sound MakeLightRush(bool crossing)
{
    const unsigned rate = 32000;
    const unsigned count = crossing ? 8000 : 16000;
    float *samples = malloc(count * sizeof *samples);
    if (!samples) return (Sound){0};
    float phase = 0, air = 0;
    unsigned noise = 0x7ca8a19du;
    for (unsigned i = 0; i < count; ++i) {
        float t = (float)i / count;
        float pitch = 205.0f + (crossing ? 2110.0f : 3020.0f) * t * t;
        phase += 6.2831853f * pitch / rate;
        noise = 1664525u * noise + 1013904223u;
        float grain = ((noise >> 16) & 0xffffu) / 32768.0f - 1.0f;
        air = air * 0.71f + grain * 0.29f;
        float envelope = fminf(1, t * 32) * powf(1 - t, 1.6f);
        float shimmer = sinf(phase * 1.505f) + 0.34f * sinf(phase * 2.72f);
        samples[i] = envelope * (0.16f * sinf(phase) + 0.12f * shimmer + 0.26f * air);
    }
    Wave wave = {.frameCount = count, .sampleRate = rate, .sampleSize = 32,
                 .channels = 1, .data = samples};
    Sound sound = LoadSoundFromWave(wave);
    free(samples);
    return sound;
}

static const char *ElementCue(Cue cue)
{
    switch (cue) {
        case NOTE_FIRE_WARN: return "assets/audio/magma-warn.wav";
        case NOTE_FIRE_CAST: case NOTE_FIRE_IMPACT: return "assets/audio/magma-flow.wav";
        case NOTE_ICE_WARN: return "assets/audio/ice-warn.wav";
        case NOTE_ICE_CAST: case NOTE_ICE_IMPACT: return "assets/audio/ice-crack.wav";
        case NOTE_METEOR_VOICE: return "assets/audio/meteor-call.wav";
        case NOTE_ICE_AGE_VOICE: return "assets/audio/ice-age-call.wav";
        case NOTE_METEOR_VOLCANO: return "assets/audio/meteor-volcano.wav";
        case NOTE_ICE_AGE: return "assets/audio/ice-age.wav";
        default: return NULL;
    }
}

void AudioStart(App *app)
{
    if (app->audio_ready || app->muted) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    app->audio_ready = true;
    const Tone tones[NOTE_DIGIT_FIRST] = {
        [NOTE_CARGO]        = {630, 880, 0.14f, 0.14f, 0.00f, 8200},
        [NOTE_BOOST]        = {430, 1550, 0.36f, 0.32f, 0.06f, 9000},
        [NOTE_TRIM]         = {1160, 280, 0.30f, 0.23f, 0.13f, 8200},
        [NOTE_LIFE]         = {365, 720, 0.60f, 0.58f, 0.00f, 8300},
        [NOTE_SECTOR]       = {300, 900, 0.42f, 0.27f, 0.00f, 8300},
        [NOTE_PULSE]        = {490, 250, 0.32f, 0.19f, 0.09f, 8600},
        [NOTE_RAM]        = {286, 470, 0.39f, 0.64f, 0.02f, 8200},
        [NOTE_BREACH]       = {260, 42, 0.49f, 0.38f, 1.15f, 14000},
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
        [NOTE_PASSIVE]      = {550, 1160, 0.29f, 0.47f, 0.00f, 8100},
        [NOTE_UI_WIDTH]     = {400, 535, 0.10f, 0.13f, 0.00f, 5300},
        [NOTE_UI_LENGTH]    = {570, 710, 0.10f, 0.13f, 0.00f, 5300},
        [NOTE_UI_TAB]       = {1175, 1470, 0.11f, 0.28f, 0.00f, 5900},
        [NOTE_UI_BACKSPACE] = {560, 280, 0.10f, 0.10f, 0.06f, 5800},
        [NOTE_UI_DELETE]    = {315, 155, 0.14f, 0.23f, 0.16f, 6000},
        [NOTE_UI_COIL]      = {470, 790, 0.14f, 0.30f, 0.00f, 6200},
        [NOTE_UI_GLINT]      = {750, 1350, 0.15f, 0.20f, 0.07f, 6200},
        [NOTE_UI_AEGIS]     = {255, 450, 0.17f, 0.55f, 0.10f, 6400},
        [NOTE_UI_PREVIOUS]  = {695, 475, 0.11f, 0.26f, 0.00f, 5500},
        [NOTE_UI_NEXT]      = {485, 735, 0.11f, 0.26f, 0.00f, 5500},
        [NOTE_UI_OVERLAP]   = {440, 665, 0.15f, 0.21f, 0.00f, 6100},
        [NOTE_UI_CLASSIC]   = {678, 285, 0.16f, 0.34f, 0.05f, 6200},
        [NOTE_UI_LANGUAGE]  = {1040, 1260, 0.17f, 0.52f, 0.00f, 6000},
        [NOTE_UI_DISPLAY]   = {610, 915, 0.23f, 0.38f, 0.08f, 6100},
        [NOTE_UI_SOUND]     = {880, 670, 0.15f, 0.15f, 0.00f, 6500},
        [NOTE_UI_START]     = {455, 1040, 0.27f, 0.40f, 0.00f, 7300},
        [NOTE_UI_RETRY]     = {650, 1050, 0.20f, 0.22f, 0.10f, 7000},
        [NOTE_UI_ERROR]     = {285, 155, 0.22f, 0.25f, 0.15f, 6600},
        [NOTE_UI_PAUSE]     = {610, 390, 0.16f, 0.18f, 0.00f, 5800},
        [NOTE_UI_RESUME]    = {390, 650, 0.16f, 0.26f, 0.00f, 5800},
        [NOTE_UI_BACK]      = {520, 310, 0.18f, 0.10f, 0.00f, 5700},
        [NOTE_TURN_NORTH]   = {770, 895, 0.048f, 0.10f, 0.01f, 3400},
        [NOTE_TURN_EAST]    = {575, 685, 0.053f, 0.09f, 0.01f, 3400},
        [NOTE_TURN_SOUTH]   = {430, 320, 0.058f, 0.16f, 0.02f, 3600},
        [NOTE_TURN_WEST]    = {650, 520, 0.050f, 0.09f, 0.01f, 3400},
        [NOTE_EXIT_OPEN]    = {510, 1280, 0.48f, 0.51f, 0.02f, 8400},
        [NOTE_BOSS_INTRO]   = {260, 72, 0.66f, 0.61f, 0.26f, 10000},
        [NOTE_BOSS_IMPACT]  = {220, 58, 0.31f, 0.57f, 0.58f, 9900}
    };
    for (int i = 0; i < NOTE_DIGIT_FIRST; ++i) {
        if (i == NOTE_LIGHT || i == NOTE_PHASE) {
            app->sounds[i] = MakeLightRush(i == NOTE_PHASE);
            continue;
        }
        const char *file = ElementCue((Cue)i);
        app->sounds[i] = file ? LoadSound(AppPath(file)) : MakeCue(tones[i]);
    }
    for (int i = NOTE_DIGIT_FIRST; i <= NOTE_DIGIT_LAST; ++i) {
        float pitch = 390 + (float)(i - NOTE_DIGIT_FIRST) * 52;
        app->sounds[i] = MakeCue((Tone){pitch, pitch * 1.17f, 0.087f, 0.14f, 0.0f, 5200});
    }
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
        AudioUI(app, NOTE_UI_SOUND);
        return;
    }
    AudioStart(app);
    if (app->audio_ready) {
        for (int i = 0; i < NOTE_COUNT; ++i) {
            if (IsSoundValid(app->sounds[i])) StopSound(app->sounds[i]);
        }
    }
    AudioPlay(app, NOTE_UI_SOUND);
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
