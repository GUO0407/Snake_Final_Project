#ifndef SIGNAL_COIL_APP_H
#define SIGNAL_COIL_APP_H

#include "game.h"
#include "raylib.h"

enum { SCREEN_WIDTH = 1120, SCREEN_HEIGHT = 720, PARTICLE_COUNT = 96 };

/* READY is the launch countdown. CLOSED is the browser's end-of-session screen. */
/* [Self-authored] These screens form the original Raylib app's play and restart flow. */
typedef enum { SETUP, READY, PLAY, PAUSED, RESULT, CLOSED } Screen;
typedef enum {
    FIELD_WIDTH, FIELD_HEIGHT, LAUNCH, AUDIO, LANGUAGE, FULL_SCREEN,
    CHOOSE_COIL, CHOOSE_GLINT, CHOOSE_AEGIS,
    CHOOSE_OVERLAP, CHOOSE_CLASSIC,
    RESUME, BACK_TO_SETUP, RETRY_RESULT, NEW_RUN, END_SESSION, REOPEN
} Control;
typedef enum {
    NOTE_CARGO, NOTE_BOOST, NOTE_TRIM, NOTE_LIFE, NOTE_SECTOR, NOTE_PULSE, NOTE_LIGHT, NOTE_PHASE, NOTE_RAM, NOTE_BREACH, NOTE_CHAIN, NOTE_WIN,
    NOTE_WALL, NOTE_ROCK, NOTE_BODY, NOTE_GATE, NOTE_GATE_BLOCKED, NOTE_SLOW, NOTE_FAST,
    NOTE_SLOW_STEP, NOTE_FAST_STEP, NOTE_PASSIVE,
    NOTE_UI_WIDTH, NOTE_UI_LENGTH, NOTE_UI_TAB, NOTE_UI_BACKSPACE, NOTE_UI_DELETE,
    NOTE_UI_COIL, NOTE_UI_GLINT, NOTE_UI_AEGIS, NOTE_UI_PREVIOUS, NOTE_UI_NEXT,
    NOTE_UI_OVERLAP, NOTE_UI_CLASSIC, NOTE_UI_LANGUAGE, NOTE_UI_DISPLAY, NOTE_UI_SOUND,
    NOTE_UI_START, NOTE_UI_RETRY, NOTE_UI_ERROR, NOTE_UI_PAUSE, NOTE_UI_RESUME, NOTE_UI_BACK,
    NOTE_TURN_NORTH, NOTE_TURN_EAST, NOTE_TURN_SOUTH, NOTE_TURN_WEST,
    NOTE_EXIT_OPEN, NOTE_BOSS_INTRO, NOTE_BOSS_IMPACT,
    NOTE_FIRE_WARN, NOTE_FIRE_CAST, NOTE_FIRE_IMPACT, NOTE_ICE_WARN, NOTE_ICE_CAST, NOTE_ICE_IMPACT,
    NOTE_METEOR_VOICE, NOTE_ICE_AGE_VOICE, NOTE_METEOR_VOLCANO, NOTE_ICE_AGE,
    /* Keep digits consecutive so keyboard input can select its cue by offset. */
    NOTE_DIGIT_FIRST, NOTE_DIGIT_LAST = NOTE_DIGIT_FIRST + 9, NOTE_COUNT
} Cue;
typedef enum { FLASH_NONE, FLASH_CARGO, FLASH_SECTOR, FLASH_PULSE, FLASH_LIGHT, FLASH_RAM, FLASH_BREAK, FLASH_IMPACT, FLASH_GATE,
               FLASH_SPEED, FLASH_TRIM, FLASH_LIFE } Flash;

typedef struct { const char *english, *chinese; } Copy;
typedef struct { Copy name, detail; } BoosterCopy;

typedef struct {
    Vector2 position, velocity;
    float remaining, duration;
    Flash style;
} Particle;

typedef struct {
    /* Keep the grid model alongside the app's screen state, assets and feedback. */
    Game game;
    Screen screen, before_pause;
    Font sans, mono, display, chinese_font, chinese_display;
    Texture2D elemental_art, pilot_art, arena_art, glacial_art, ui_art, boss_art;
    Texture2D serpent_art, prop_art, emblem;
    Sound sounds[NOTE_COUNT];
    Music background_music;
    bool music_paused;
    bool audio_ready, muted, exit_requested, won, recovery, invalid;
    bool was_maximized, chinese;
    Pilot pilot;
    BodyRule body_rule;
    char dimensions[2][3];
    /* [Self-authored] The playable app keeps the selected setup field and saved cargo record here. */
    int selected, best;
    /* Two queued directions let the player enter a pair of quick corners before the next step. */
    Direction turns[2];
    int turn_count;
    /* Phase is the fraction of a grid step used to draw movement between cells. */
    float phase, ready_time, clock, notice_left, flash_left, chain_notice_left;
    /* [Self-authored] The extended warp preview keeps both endpoints and the direction available to the view. */
    GateArrow gate_feedback;
    float gate_feedback_left;
    Copy notice, detail;
    /* [Use of AI] The booster reveal and wall effects use this later presentation state. */
    Cell booster_cell, wall_feedback_cell;
    Booster booster_feedback;
    WallAction wall_feedback;
    Direction wall_heading;
    float booster_left, wall_feedback_left;
    Flash flash;
    Particle particles[PARTICLE_COUNT];
    int next_particle;
} App;

bool AppInit(App *app);
BoosterCopy BoosterText(Booster booster);
const char *AppPath(const char *file);
void AppFrame(void *context);
void AppDestroy(App *app);
void ViewDraw(const App *app);
Rectangle ViewControl(Control control);
/* Map a window or canvas pointer back to the logical coordinates used by controls. */
Vector2 ViewPointer(Vector2 screen_point);
void AudioStart(App *app);
void AudioUpdateMusic(App *app);
void AudioPlay(const App *app, Cue cue);
void AudioUI(App *app, Cue cue);
void AudioToggleMute(App *app);
void AudioStop(App *app);

#endif
