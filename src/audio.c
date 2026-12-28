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

/* Use a contact snap, a body resonance and a separate release contact for controls. */
static Sound MakeButton(Tone tone)
{
    const unsigned rate = 24000;
    const unsigned count = (unsigned)(tone.duration * rate);
    short *samples = malloc(count * sizeof *samples);
    if (!samples) return (Sound){0};
    const float release = tone.duration * 0.29f;
    const float resonant = 480 + tone.start * 2.05f;
    const float return_pitch = 350 + tone.end * 1.38f;
    unsigned noise = 0x78c26a3bu + (unsigned)tone.start;
    float body = 0;
    for (unsigned i = 0; i < count; ++i) {
        float t = (float)i / rate;
        noise = 1664525u * noise + 1013904223u;
        float grain = ((noise >> 16) & 0xffffu) / 32768.0f - 1.0f;
        body += (grain - body) * 0.24f;
        float attack = fminf(1.0f, t * 840);
        float contact = expf(-t * 207) *
                        (0.78f * (grain - body) + 0.54f * sinf(6.2831853f * resonant * t));
        float housing = expf(-t * 57) * (0.58f * sinf(6.2831853f * tone.start * t) +
                                        tone.chord * sinf(6.2831853f * resonant * 1.37f * t));
        float tail = fmaxf(0, t - release);
        float key_up = fminf(1, tail * 1600) * expf(-tail * 151) *
                       (0.36f * sinf(6.2831853f * return_pitch * tail) + 0.26f * (grain - body));
        float edge = fminf(1, (tone.duration - t) * 260);
        samples[i] = (short)((attack * (contact + housing) + key_up) * edge * tone.level);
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

/* File-backed cues use the bundled WAVs. The other cues are built from tones. */
/* [Use of AI] The later audio pass added layered action sounds and elemental boss cues. */
static const char *CueFile(Cue cue)
{
    switch (cue) {
        case NOTE_CARGO: return "assets/audio/action/cargo-pickup.wav";
        case NOTE_BOOST: return "assets/audio/action/speed-booster.wav";
        case NOTE_TRIM: return "assets/audio/action/size-reducer.wav";
        case NOTE_LIFE: return "assets/audio/action/extra-life.wav";
        case NOTE_WALL: return "assets/audio/action/wall-hit.wav";
        case NOTE_ROCK: return "assets/audio/action/basalt-hit.wav";
        case NOTE_BODY: return "assets/audio/action/body-hit.wav";
        case NOTE_EXIT_OPEN: return "assets/audio/action/hatch-unlock.wav";
        case NOTE_SECTOR: return "assets/audio/action/stage-clear.wav";
        case NOTE_WIN: return "assets/audio/action/run-clear.wav";
        case NOTE_FAST: return "assets/audio/action/fast-lane.wav";
        case NOTE_FAST_STEP: return "assets/audio/action/fast-lane-step.wav";
        case NOTE_SLOW: return "assets/audio/action/slow-lane.wav";
        case NOTE_SLOW_STEP: return "assets/audio/action/slow-lane-step.wav";
        case NOTE_BREACH: return "assets/audio/action/stonebreaker.wav";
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

/* [Use of AI] Codex helped add native overrides for the two local boss voices. */
static Sound LoadCueFile(Cue cue, const char *file)
{
#ifdef _WIN32
    /* Local voice overrides live beside the executable, outside release archives. */
    if (cue == NOTE_METEOR_VOICE || cue == NOTE_ICE_AGE_VOICE) {
        const char *private_path = TextFormat("%slocal-voices/%s", GetApplicationDirectory(), GetFileName(file));
        if (FileExists(private_path)) {
            Sound voice = LoadSound(private_path);
            if (IsSoundValid(voice)) return voice;
        }
    }
#else
    (void)cue;
#endif
    return LoadSound(AppPath(file));
}

/* Open the device lazily so the browser has a chance to unlock audio on user input. */
/* [Self-authored] The playable Raylib app includes an audio layer for menu actions and game events. */
void AudioStart(App *app)
{
    if (app->audio_ready || app->muted) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    app->audio_ready = true;
    const char *background = AppPath("assets/audio/juggernaut-preview.ogg");
    if (FileExists(background)) {
        app->background_music = LoadMusicStream(background);
        if (IsMusicValid(app->background_music)) {
            app->background_music.looping = true;
            SetMusicVolume(app->background_music, 0.38f);
            app->music_paused = true;
        }
    }
    const Tone tones[NOTE_DIGIT_FIRST] = {
        [NOTE_PULSE]        = {490, 250, 0.32f, 0.19f, 0.09f, 8600},
        [NOTE_RAM]        = {286, 470, 0.39f, 0.64f, 0.02f, 8200},
        [NOTE_CHAIN]        = {730, 1420, 0.31f, 0.34f, 0.00f, 8200},
        [NOTE_GATE]         = {540, 1430, 0.38f, 0.64f, 0.22f, 9700},
        [NOTE_GATE_BLOCKED] = {315, 165, 0.16f, 0.39f, 0.12f, 7000},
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
        [NOTE_BOSS_INTRO]   = {260, 72, 0.66f, 0.61f, 0.26f, 4900},
        [NOTE_BOSS_IMPACT]  = {220, 58, 0.31f, 0.57f, 0.58f, 9900}
    };
    for (int i = 0; i < NOTE_DIGIT_FIRST; ++i) {
        const char *file = CueFile((Cue)i);
        if (file) {
            app->sounds[i] = LoadCueFile((Cue)i, file);
        } else if (i == NOTE_LIGHT || i == NOTE_PHASE) {
            app->sounds[i] = MakeLightRush(i == NOTE_PHASE);
        } else if (i >= NOTE_UI_WIDTH && i <= NOTE_TURN_WEST) {
            app->sounds[i] = MakeButton(tones[i]);
        } else {
            app->sounds[i] = MakeCue(tones[i]);
        }
    }
    /* Use the same click shape for all digits, with a distinct pitch for each one. */
    for (int i = NOTE_DIGIT_FIRST; i <= NOTE_DIGIT_LAST; ++i) {
        float pitch = 390 + (float)(i - NOTE_DIGIT_FIRST) * 52;
        app->sounds[i] = MakeButton((Tone){pitch, pitch * 1.17f, 0.087f, 0.14f, 0.0f, 5200});
    }
}

void AudioPlay(const App *app, Cue cue)
{
    if (app->audio_ready && !app->muted && IsSoundValid(app->sounds[cue])) {
        PlaySound(app->sounds[cue]);
    }
}

/* [Self-authored] The original interface sends menu input and controls through one audio entry point. */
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
    /* Play the confirmation before setting muted so the player can hear it. */
    AudioPlay(app, NOTE_UI_SOUND);
    app->muted = true;
}

void AudioUpdateMusic(App *app)
{
#ifndef __EMSCRIPTEN__
    if (app->screen == SETUP && !app->muted) AudioStart(app);
#endif
    if (!app->audio_ready || !IsMusicValid(app->background_music)) return;
    const bool should_play = !app->muted && (app->screen == SETUP || app->screen == READY || app->screen == PLAY);
    if (should_play && app->music_paused) {
        if (GetMusicTimePlayed(app->background_music) > 0.0f) {
            ResumeMusicStream(app->background_music);
        } else {
            PlayMusicStream(app->background_music);
        }
        app->music_paused = false;
    } else if (!should_play && !app->music_paused) {
        PauseMusicStream(app->background_music);
        app->music_paused = true;
    }
    if (should_play) UpdateMusicStream(app->background_music);
}

void AudioStop(App *app)
{
    if (!app->audio_ready) return;
    for (int i = 0; i < NOTE_COUNT; ++i) {
        if (IsSoundValid(app->sounds[i])) UnloadSound(app->sounds[i]);
    }
    if (IsMusicValid(app->background_music)) UnloadMusicStream(app->background_music);
    CloseAudioDevice();
    app->audio_ready = false;
}
