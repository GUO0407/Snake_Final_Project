#include "app.h"

#include <math.h>
#include <stdlib.h>

/* Generate short two-harmonic cues with a quick attack and soft release. */
static Sound MakeCue(float start, float end, float duration)
{
    const unsigned rate = 22050;
    unsigned count = (unsigned)(duration * rate);
    short *samples = malloc(count * sizeof *samples);
    if (!samples) return (Sound){0};
    float angle = 0;
    for (unsigned i = 0; i < count; ++i) {
        float progress = (float)i / (float)count;
        float envelope = fminf(1, progress * 30) * (1 - progress) * (1 - progress);
        angle += 6.2831853f * (start + (end - start) * progress) / rate;
        samples[i] = (short)((sinf(angle) + 0.18f * sinf(2 * angle)) * 8200 * envelope);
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
    app->sounds[NOTE_CARGO] = MakeCue(620, 820, 0.14f);
    app->sounds[NOTE_BOOST] = MakeCue(430, 1210, 0.34f);
    app->sounds[NOTE_SECTOR] = MakeCue(300, 900, 0.42f);
    app->sounds[NOTE_PULSE] = MakeCue(490, 250, 0.32f);
    app->sounds[NOTE_CRASH] = MakeCue(210, 68, 0.35f);
    app->sounds[NOTE_WIN] = MakeCue(440, 1100, 0.62f);
    app->sounds[NOTE_GATE] = MakeCue(980, 310, 0.32f);
}

void AudioPlay(const App *app, Cue cue)
{
    if (app->audio_ready && !app->muted && IsSoundValid(app->sounds[cue])) {
        PlaySound(app->sounds[cue]);
    }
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
