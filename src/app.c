#include "app.h"
#include "desktop_input.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>

EM_JS(int, ReadBrowserBest, (void), {
    try { return Number(localStorage.getItem('wiggle-express-campaign-best')) || 0; }
    catch (_) { return 0; }
})

EM_JS(void, WriteBrowserBest, (int score), {
    try { localStorage.setItem('wiggle-express-campaign-best', String(score)); }
    catch (_) {}
})

/* The shell saves normalized click coordinates so even a quick click survives until the next frame. */
EM_JS(int, ReadBrowserClick, (float *x, float *y), {
    const click = Module.signalClick;
    if (!click) return 0;
    Module.signalClick = null;
    HEAPF32[x >> 2] = click.x;
    HEAPF32[y >> 2] = click.y;
    return 1;
})

/* [Self-authored] Browser physical keys feed the same controls as native keyboard input. */
EM_JS(int, ReadBrowserKey, (void), {
    return Module.signalKeys.shift() || 0;
})

EM_JS(int, BrowserCanvasWidth, (void), {
    return Module.signalWidth || Module.canvas.width;
})

EM_JS(int, ReadBrowserLanguage, (void), {
    return Module.signalChinese ? 1 : 0;
})

EM_JS(void, SetBrowserLanguage, (int chinese), {
    Module.setSignalLanguage(Boolean(chinese));
})

EM_JS(int, TakeDisplayCue, (void), {
    const pending = Module.signalDisplayCue;
    Module.signalDisplayCue = false;
    return pending ? 1 : 0;
})
#endif

typedef struct {
    int keys[32];
    int count;
    bool click;
    Vector2 pointer;
} Input;

static int ReadKey(void)
{
#ifdef __EMSCRIPTEN__
    return ReadBrowserKey();
#else
    return GetKeyPressed();
#endif
}

/* Both platforms produce the same input snapshot, with pointer coordinates in the view's layout. */
static Input ReadInput(void)
{
    Input input = {0};
    for (int key = ReadKey(); key; key = ReadKey()) {
        if (input.count < (int)(sizeof input.keys / sizeof input.keys[0])) {
            input.keys[input.count++] = key;
        }
    }
#ifdef __EMSCRIPTEN__
    input.click = ReadBrowserClick(&input.pointer.x, &input.pointer.y);
    input.pointer.x *= GetScreenWidth();
    input.pointer.y *= GetScreenHeight();
#else
    input.click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    input.pointer = GetMousePosition();
#endif
    input.pointer = ViewPointer(input.pointer);
    return input;
}

static bool Pressed(const Input *input, int key)
{
    for (int i = 0; i < input->count; ++i) {
        if (input->keys[i] == key) return true;
    }
    return false;
}

/* The browser mounts assets at its virtual root. Desktop paths start beside the executable. */
const char *AppPath(const char *file)
{
#ifdef __EMSCRIPTEN__
    return TextFormat("/%s", file);
#else
    return TextFormat("%s%s", GetApplicationDirectory(), file);
#endif
}

static int ReadBest(void)
{
    int score = 0;
#ifdef __EMSCRIPTEN__
    score = ReadBrowserBest();
#else
    FILE *file = fopen(AppPath("wiggle-express-campaign-best.txt"), "r");
    if (file) {
        if (fscanf(file, "%d", &score) != 1) score = 0;
        fclose(file);
    }
#endif
    return score > 0 ? score : 0;
}

/* Keep the saved cargo score to the first four stages. Finale pickups are for the length goal. */
static void SaveBest(App *app)
{
    int score = app->game.cleared_cargo;
    if (app->game.stage != CAMPAIGN_STAGES) score += app->game.delivered;
    if (score <= app->best) return;
    app->best = score;
#ifdef __EMSCRIPTEN__
    WriteBrowserBest(app->best);
#else
    FILE *file = fopen(AppPath("wiggle-express-campaign-best.txt"), "w");
    if (file) {
        fprintf(file, "%d\n", app->best);
        fclose(file);
    }
#endif
}

static Font LoadTypeface(const char *file, int size)
{
    const char *path = AppPath(file);
    if (!FileExists(path)) return GetFontDefault();
    Font font = LoadFontEx(path, size, NULL, 95);
    if (!IsFontValid(font)) return GetFontDefault();
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    return font;
}

/* Load only the code points in the shipped glyph list so both Chinese faces stay compact. */
/* [Use of AI] Codex helped create the offline Traditional Chinese font subset used here. */
static Font LoadChineseTypeface(const char *file, int size)
{
    char *glyphs = LoadFileText(AppPath("assets/chinese-glyphs.txt"));
    if (!glyphs) return GetFontDefault();
    int count = 0;
    int *codepoints = LoadCodepoints(glyphs, &count);
    Font font = GetFontDefault();
    if (codepoints && count > 0) {
        font = LoadFontEx(AppPath(file), size, codepoints, count);
        if (IsFontValid(font)) SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    if (codepoints) UnloadCodepoints(codepoints);
    UnloadFileText(glyphs);
    return IsFontValid(font) ? font : GetFontDefault();
}

static bool ReadLanguage(void)
{
#ifdef __EMSCRIPTEN__
    return ReadBrowserLanguage();
#else
    FILE *file = fopen(AppPath("signal-coil-language.txt"), "r");
    if (!file) return false;
    bool chinese = fgetc(file) == '1';
    fclose(file);
    return chinese;
#endif
}

static void ApplyLanguage(const App *app)
{
#ifdef __EMSCRIPTEN__
    SetBrowserLanguage(app->chinese);
#else
    SetWindowTitle(app->chinese ? "溜之大吉" : "Hiss & Run");
#endif
}

/* Only switch to Chinese if its text font loaded successfully. */
static void ToggleLanguage(App *app)
{
    if (app->chinese_font.texture.id == GetFontDefault().texture.id) return;
    app->chinese = !app->chinese;
    ApplyLanguage(app);
    AudioUI(app, NOTE_UI_LANGUAGE);
#ifndef __EMSCRIPTEN__
    FILE *file = fopen(AppPath("signal-coil-language.txt"), "w");
    if (file) {
        fputc(app->chinese ? '1' : '0', file);
        fclose(file);
    }
#endif
}

static Texture2D LoadArt(const char *file)
{
    Texture2D texture = LoadTexture(AppPath(file));
    if (IsTextureValid(texture)) SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    return texture;
}

/* [Self-authored] The playable interface work establishes the Raylib window and loads the app's resources. */
/* [Use of AI] Codex contributed Raylib code during implementation of the playable app. */
bool AppInit(App *app)
{
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hiss & Run");
    if (!IsWindowReady()) return false;
    SetExitKey(KEY_NULL);
#ifndef __EMSCRIPTEN__
    DisableWindowIme(GetWindowHandle());
    StyleGameWindow(GetWindowHandle());
    Image icon = LoadImage(AppPath("assets/window-icon.png"));
    if (IsImageValid(icon)) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
    SetWindowMinSize(720, 460);
    SetTargetFPS(60);
#endif
    struct timespec now;
    unsigned seed = (unsigned)time(NULL);
    if (timespec_get(&now, TIME_UTC) == TIME_UTC) seed = (unsigned)now.tv_sec ^ (unsigned)now.tv_nsec;
    srand(seed);
    app->sans = LoadTypeface("assets/ChakraPetch-Medium.ttf", 48);
    app->mono = LoadTypeface("assets/ShareTechMono-Regular.ttf", 38);
    app->display = LoadTypeface("assets/ChakraPetch-Bold.ttf", 88);
    app->chinese_font = LoadChineseTypeface("assets/HissRunTextTC.ttf", 48);
    app->chinese_display = LoadChineseTypeface("assets/HissRunDisplayTC.ttf", 80);
    app->elemental_art = LoadArt("assets/elemental-atlas.png");
    app->pilot_art = LoadArt("assets/pilots-and-boosters.png");
    app->arena_art = LoadArt("assets/arena-tiles.png");
    app->glacial_art = LoadArt("assets/glacial-ice.png");
    app->ui_art = LoadArt("assets/interior-surfaces.png");
    app->boss_art = LoadArt("assets/vipers.png");
    app->serpent_art = LoadArt("assets/serpent-scales.png");
    app->prop_art = LoadArt("assets/reactor-props.png");
    app->emblem = LoadArt("assets/window-icon.png");
    app->chinese = app->chinese_font.texture.id != GetFontDefault().texture.id && ReadLanguage();
    ApplyLanguage(app);
    strcpy(app->dimensions[0], "16");
    strcpy(app->dimensions[1], "12");
    /* [Use of AI] The default-body-rule update made Classic the initial setting. */
    app->body_rule = RULE_CLASSIC;
    app->best = ReadBest();
    return true;
}

/* Release textures and fonts before closing the graphics context. Raylib owns the fallback font. */
void AppDestroy(App *app)
{
    GameDestroy(&app->game);
    AudioStop(app);
    if (IsTextureValid(app->elemental_art)) UnloadTexture(app->elemental_art);
    if (IsTextureValid(app->pilot_art)) UnloadTexture(app->pilot_art);
    if (IsTextureValid(app->arena_art)) UnloadTexture(app->arena_art);
    if (IsTextureValid(app->glacial_art)) UnloadTexture(app->glacial_art);
    if (IsTextureValid(app->ui_art)) UnloadTexture(app->ui_art);
    if (IsTextureValid(app->boss_art)) UnloadTexture(app->boss_art);
    if (IsTextureValid(app->serpent_art)) UnloadTexture(app->serpent_art);
    if (IsTextureValid(app->prop_art)) UnloadTexture(app->prop_art);
    if (IsTextureValid(app->emblem)) UnloadTexture(app->emblem);
    if (app->chinese_display.texture.id != GetFontDefault().texture.id) UnloadFont(app->chinese_display);
    if (app->chinese_font.texture.id != GetFontDefault().texture.id) UnloadFont(app->chinese_font);
    if (app->display.texture.id != GetFontDefault().texture.id) UnloadFont(app->display);
    if (app->mono.texture.id != GetFontDefault().texture.id) UnloadFont(app->mono);
    if (app->sans.texture.id != GetFontDefault().texture.id) UnloadFont(app->sans);
    CloseWindow();
}

static void Announce(App *app, const char *title, const char *title_zh,
                     const char *detail, const char *detail_zh, float seconds)
{
    app->notice = (Copy){title, title_zh};
    app->detail = (Copy){detail, detail_zh};
    app->notice_left = seconds;
}

static bool Clicked(const Input *input, Control control)
{
    return input->click && CheckCollisionPointRec(input->pointer, ViewControl(control));
}

#ifndef __EMSCRIPTEN__
/* Remember the maximized state so exiting borderless mode restores the previous layout. */
/* [Use of AI] Codex helped add the resizable and borderless display modes. */
static void ToggleDisplay(App *app)
{
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
        ToggleBorderlessWindowed();
        if (app->was_maximized) MaximizeWindow();
        return;
    }
    app->was_maximized = IsWindowMaximized();
    if (app->was_maximized) RestoreWindow();
    ToggleBorderlessWindowed();
}
#endif

static void OpenSetup(App *app)
{
    AudioUI(app, NOTE_UI_BACK);
    GameDestroy(&app->game);
    app->screen = SETUP;
    app->invalid = false;
    app->selected = 0;
}

static void EndSession(App *app)
{
#ifdef __EMSCRIPTEN__
    AudioUI(app, NOTE_UI_BACK);
    GameDestroy(&app->game);
    app->screen = CLOSED;
#else
    app->exit_requested = true;
#endif
}

/* A launch or rescue starts with a clean turn queue and interpolation phase. */
/* [Self-authored] A stage transition or retry keeps countdown and play state together. */
static void ReadyRound(App *app, float seconds, bool recovery)
{
    app->screen = READY;
    app->recovery = recovery;
    app->turn_count = 0;
    app->phase = 0;
    app->ready_time = seconds;
}

static void BeginRun(App *app, Cue cue, float countdown)
{
    AudioUI(app, cue);
    ReadyRound(app, countdown, false);
    app->invalid = false;
    app->won = false;
    app->flash_left = 0;
    app->notice_left = 0;
    app->chain_notice_left = 0;
    app->booster_left = app->wall_feedback_left = 0;
    app->gate_feedback_left = 0;
    memset(app->particles, 0, sizeof app->particles);
}

/* [Self-authored] The setup screen starts the five-stage campaign using the selected grid and pilot. */
static void StartRun(App *app)
{
    int width = atoi(app->dimensions[0]);
    int height = atoi(app->dimensions[1]);
    if (width < MIN_EDGE || width > MAX_EDGE || height < MIN_EDGE || height > MAX_EDGE) {
        app->invalid = true;
        AudioUI(app, NOTE_UI_ERROR);
        Announce(app, "Enter a value from 5 to 36 for each edge.", "長寬請各輸入 5 至 36。", "", "", 0);
        return;
    }
    if (!GameStartCampaign(&app->game, width, height, app->pilot, app->body_rule)) {
        app->invalid = true;
        AudioUI(app, NOTE_UI_ERROR);
        Announce(app, "Map allocation failed. Try a smaller grid.", "地圖建立失敗，請縮小尺寸。", "", "", 0);
        return;
    }
    BeginRun(app, NOTE_UI_START, 1.8f);
}

/* A victory starts a finale rematch. A loss retries the current stage. */
static void ReplayStage(App *app)
{
    if (app->won) {
        if (GameRematch(&app->game)) BeginRun(app, NOTE_BOSS_INTRO, 2.7f);
    } else {
        GameRetryStage(&app->game);
        int stage = app->game.stage;
        BeginRun(app, NOTE_UI_RETRY, stage == CAMPAIGN_STAGES ? 2.7f : stage >= FROST_STAGE ? 2.1f : 1.8f);
    }
}

static void SelectPilot(App *app, const Input *input)
{
    for (int pilot = 0; pilot < PILOT_COUNT; ++pilot) {
        if (Clicked(input, (Control)(CHOOSE_COIL + pilot))) {
            app->pilot = (Pilot)pilot;
            AudioUI(app, (Cue)(NOTE_UI_COIL + pilot));
        }
    }
    int movement = Pressed(input, KEY_RIGHT) - Pressed(input, KEY_LEFT);
    if (movement != 0) {
        app->pilot = (Pilot)(((int)app->pilot + PILOT_COUNT + movement) % PILOT_COUNT);
        AudioUI(app, movement < 0 ? NOTE_UI_PREVIOUS : NOTE_UI_NEXT);
    }
}

static void SelectBodyRule(App *app, const Input *input)
{
    if (Pressed(input, KEY_B)) {
        app->body_rule = app->body_rule == RULE_CLASSIC ? RULE_OVERLAP : RULE_CLASSIC;
    } else if (Clicked(input, CHOOSE_OVERLAP)) {
        app->body_rule = RULE_OVERLAP;
    } else if (Clicked(input, CHOOSE_CLASSIC)) {
        app->body_rule = RULE_CLASSIC;
    } else {
        return;
    }
    AudioUI(app, app->body_rule == RULE_OVERLAP ? NOTE_UI_OVERLAP : NOTE_UI_CLASSIC);
}

static void EditDimensions(App *app, const Input *input)
{
    if (Clicked(input, FIELD_WIDTH) || Clicked(input, FIELD_HEIGHT)) {
        app->selected = Clicked(input, FIELD_HEIGHT);
        AudioUI(app, app->selected == 0 ? NOTE_UI_WIDTH : NOTE_UI_LENGTH);
    }

    /* Process digits and field changes in event order, even in the same frame. */
    for (int i = 0; i < input->count; ++i) {
        int key = input->keys[i];
        if (key == KEY_TAB) {
            app->selected = 1 - app->selected;
            AudioUI(app, NOTE_UI_TAB);
            continue;
        }
        char *field = app->dimensions[app->selected];
        int length = (int)strlen(field);
        if (key == KEY_BACKSPACE) {
            if (length > 0) field[length - 1] = '\0';
            AudioUI(app, NOTE_UI_BACKSPACE);
            continue;
        }
        if (key == KEY_DELETE) {
            field[0] = '\0';
            AudioUI(app, NOTE_UI_DELETE);
            continue;
        }
        int digit;
        if (key >= KEY_ZERO && key <= KEY_NINE) digit = key - KEY_ZERO;
        else if (key >= KEY_KP_0 && key <= KEY_KP_9) digit = key - KEY_KP_0;
        else continue;
        if (length == 2) length = 0;
        field[length++] = (char)('0' + digit);
        field[length] = '\0';
        app->invalid = false;
        AudioUI(app, (Cue)(NOTE_DIGIT_FIRST + digit));
    }
}

/* Check each new turn against the last queued heading so quick corners stay in order. */
/* [Self-authored] The original controls buffer direction changes before the next movement step. */
static void QueueTurn(App *app, Direction turn)
{
    Direction current = app->turn_count > 0 ? app->turns[app->turn_count - 1] : app->game.direction;
    if (app->turn_count < 2 && turn != current && GameCanTurn(current, turn)) {
        app->turns[app->turn_count++] = turn;
        AudioPlay(app, (Cue)(NOTE_TURN_NORTH + turn));
    }
}

static void ReadTurns(App *app, const Input *input)
{
    for (int i = 0; i < input->count; ++i) {
        switch (input->keys[i]) {
            case KEY_W: case KEY_UP: QueueTurn(app, NORTH); break;
            case KEY_D: case KEY_RIGHT: QueueTurn(app, EAST); break;
            case KEY_S: case KEY_DOWN: QueueTurn(app, SOUTH); break;
            case KEY_A: case KEY_LEFT: QueueTurn(app, WEST); break;
            default: break;
        }
    }
}

static Direction PopTurn(App *app)
{
    if (app->turn_count == 0) return app->game.direction;
    Direction result = app->turns[0];
    app->turns[0] = app->turns[1];
    --app->turn_count;
    return result;
}

/* Reuse the fixed particle pool so effects never allocate memory during play. */
static void Burst(App *app, Cell where, Flash style, int count)
{
    for (int i = 0; i < count; ++i) {
        float angle = (float)GetRandomValue(0, 628) * 0.01f;
        float speed = (float)GetRandomValue(65, 245) * 0.01f;
        float duration = (float)GetRandomValue(30, 70) * 0.01f;
        Particle *particle = &app->particles[app->next_particle];
        *particle = (Particle){
            .position = {(float)where.x + 0.5f, (float)where.y + 0.5f},
            .velocity = {cosf(angle) * speed, sinf(angle) * speed},
            .remaining = duration, .duration = duration, .style = style
        };
        app->next_particle = (app->next_particle + 1) % PARTICLE_COUNT;
    }
    app->flash = style;
    app->flash_left = 0.42f;
}

BoosterCopy BoosterText(Booster booster)
{
    switch (booster) {
        case BOOST_SPEED:
            return (BoosterCopy){{"Amber Turbine", "琥珀渦輪"}, {"Speeds up for 5 seconds.", "加速 5 秒。"}};
        case BOOST_SHRINK:
            return (BoosterCopy){{"Emerald Compressor", "翡翠壓縮器"}, {"Trims up to 3 segments.", "尾部最多縮短 3 格。"}};
        case BOOST_LIFE:
            return (BoosterCopy){{"Ruby Heart", "紅寶石心臟"}, {"Grants one shield.", "獲得 1 面防撞護盾。"}};
        case BOOST_NONE:
            return (BoosterCopy){{"", ""}, {"", ""}};
    }
    return (BoosterCopy){{"", ""}, {"", ""}};
}

static void AnnounceDelivery(App *app)
{
    Game *game = &app->game;
    Cell head = GameSegment(game, 0);
    if (game->chain_reward) {
        app->chain_notice_left = 2.2f;
        AudioPlay(app, NOTE_CHAIN);
    }
    if (game->last_booster != BOOST_NONE) {
        app->booster_feedback = game->last_booster;
        app->booster_cell = head;
        app->booster_left = 1.55f;
        BoosterCopy copy = BoosterText(game->last_booster);
        Announce(app, copy.name.english, copy.name.chinese, copy.detail.english, copy.detail.chinese, 3.4f);
    }
    switch (game->last_booster) {
        case BOOST_SPEED:
            Burst(app, head, FLASH_SPEED, 28);
            AudioPlay(app, NOTE_BOOST);
            break;
        case BOOST_SHRINK:
            Burst(app, head, FLASH_TRIM, 24);
            AudioPlay(app, NOTE_TRIM);
            break;
        case BOOST_LIFE:
            Burst(app, head, FLASH_LIFE, 24);
            AudioPlay(app, NOTE_LIFE);
            break;
        case BOOST_NONE:
            Burst(app, head, FLASH_CARGO, 14);
            AudioPlay(app, NOTE_CARGO);
            if ((game->cleared_cargo + game->delivered) % 4 == 0 && !game->chain_reward) {
                Announce(app, "Ability recharge", "技能充能", "One charge restored.", "補回 1 格能量。", 2.4f);
            }
            break;
    }
}

static void UpdateEffects(App *app, float elapsed)
{
    app->notice_left = fmaxf(0, app->notice_left - elapsed);
    app->booster_left = fmaxf(0, app->booster_left - elapsed);
    app->wall_feedback_left = fmaxf(0, app->wall_feedback_left - elapsed);
    app->flash_left = fmaxf(0, app->flash_left - elapsed);
    app->chain_notice_left = fmaxf(0, app->chain_notice_left - elapsed);
    app->gate_feedback_left = fmaxf(0, app->gate_feedback_left - elapsed);
    for (int i = 0; i < PARTICLE_COUNT; ++i) {
        Particle *particle = &app->particles[i];
        if (particle->remaining <= 0) continue;
        particle->remaining -= elapsed;
        particle->position.x += particle->velocity.x * elapsed;
        particle->position.y += particle->velocity.y * elapsed;
    }
}

static void PlayImpact(const App *app)
{
    switch (app->game.last_impact) {
        case IMPACT_WALL: AudioPlay(app, NOTE_WALL); break;
        case IMPACT_ROCK: AudioPlay(app, NOTE_ROCK); break;
        case IMPACT_BODY: AudioPlay(app, NOTE_BODY); break;
        case IMPACT_BOSS: AudioPlay(app, NOTE_BOSS_IMPACT); break;
        case IMPACT_FIRE: AudioPlay(app, NOTE_FIRE_IMPACT); break;
        case IMPACT_ICE: AudioPlay(app, NOTE_ICE_IMPACT); break;
        case IMPACT_NONE: break;
    }
}

/* [Use of AI] Codex helped add distinct sounds for entering and moving within pace strips. */
static void PlayZoneStep(App *app, Tile previous)
{
    Tile current = GamePaceTile(&app->game);
    if (current == SLOW_ZONE) {
        AudioPlay(app, current == previous ? NOTE_SLOW_STEP : NOTE_SLOW);
        if (current != previous) {
            Announce(app, "Slow zone", "緩速區", "Blue tiles slow movement.", "藍色地格會降低速度。", 1.6f);
        }
    } else if (current == FAST_ZONE) {
        AudioPlay(app, current == previous ? NOTE_FAST_STEP : NOTE_FAST);
        if (current != previous) {
            Announce(app, "Fast zone", "加速區", "Pink tiles quicken movement.", "粉紅地格會提高速度。", 1.6f);
        }
    }
}

static void PlayWallCrossing(App *app)
{
    Game *game = &app->game;
    app->wall_feedback = game->wall_action;
    app->wall_feedback_cell = game->wall_cell;
    app->wall_heading = game->direction;
    app->wall_feedback_left = 0.72f;
    if (game->wall_action == WALL_BROKEN) {
        Burst(app, game->wall_cell, FLASH_BREAK, 34);
        AudioPlay(app, NOTE_BREACH);
        Announce(app, "Wall shattered", "牆壁已撞碎", "Recoil slows movement.", "反作用力短暫減速。", 1.6f);
    } else {
        Burst(app, game->wall_cell, FLASH_LIGHT, 23);
        AudioPlay(app, NOTE_PHASE);
        if (game->passive_triggered) {
            Announce(app, "Solar Flash recharge", "金曜充能", "First wall crossed.", "首次穿牆，補回能量。", 2.3f);
        }
    }
}

/* Compare attack timers before and after the step so a sound plays once per transition. */
static void TakeStep(App *app)
{
    Game *game = &app->game;
    Tile previous_zone = GamePaceTile(game);
    int previous_windup[BOSS_COUNT];
    int previous_ultimate[BOSS_COUNT];
    for (int i = 0; i < BOSS_COUNT; ++i) {
        previous_windup[i] = game->attacks[i].windup;
        previous_ultimate[i] = game->ultimates[i].windup;
    }
    Step result = GameStep(game, PopTurn(app));
    if (game->stage >= FROST_STAGE) {
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (!GameHasBoss(game, i)) continue;
            const BossAttack *attack = &game->attacks[i];
            if (previous_windup[i] == 0 && attack->windup > 0) {
                AudioPlay(app, i == BOSS_IRON ? NOTE_FIRE_WARN : NOTE_ICE_WARN);
            } else if (previous_windup[i] > 0 && attack->windup == 0 && attack->life > 0) {
                AudioPlay(app, i == BOSS_IRON ? NOTE_FIRE_CAST : NOTE_ICE_CAST);
            }
            const Ultimate *ultimate = &game->ultimates[i];
            if (previous_ultimate[i] == 0 && ultimate->windup > 0) {
                AudioPlay(app, i == BOSS_IRON ? NOTE_METEOR_VOICE : NOTE_ICE_AGE_VOICE);
            } else if (previous_ultimate[i] > 0 && ultimate->windup == 0 && ultimate->life > 0) {
                AudioPlay(app, i == BOSS_IRON ? NOTE_METEOR_VOLCANO : NOTE_ICE_AGE);
            }
        }
    }
    switch (result) {
        case STEP_MOVED:
            PlayZoneStep(app, previous_zone);
            if (game->wall_action != WALL_NONE) PlayWallCrossing(app);
            if (game->pilot == PILOT_AEGIS && game->passive_triggered) {
                AudioPlay(app, NOTE_PASSIVE);
                Burst(app, GameSegment(game, 0), FLASH_RAM, 14);
                Announce(app, "Terrain charge", "地形蓄能", "Three tiles restored a charge.", "沿速度帶走三步，補回能量。", 2.3f);
            }
            break;
        case STEP_WARPED:
            app->gate_feedback = (GateArrow){game->warp_entry, GameSegment(game, 0), game->direction, false};
            app->gate_feedback_left = 1.45f;
            Burst(app, game->warp_entry, FLASH_GATE, 18);
            Burst(app, GameSegment(game, 0), FLASH_GATE, 18);
            AudioPlay(app, NOTE_GATE);
            if (game->passive_triggered) {
                AudioPlay(app, NOTE_PASSIVE);
                Announce(app, "Warp recharge", "傳送充能", "Jade Lock restored a brake.", "碧鎖補回 1 次煞車。", 2.8f);
            } else {
                Announce(app, "Gate crossed", "穿越傳送門", "Same heading at the exit.", "離開時維持原方向。", 2.2f);
            }
            break;
        case STEP_GATE_BLOCKED:
            AudioPlay(app, NOTE_GATE_BLOCKED);
            Announce(app, "Gate blocked", "傳送門受阻", "Your body blocks the exit.", "蛇身擋住了出口。", 2.2f);
            break;
        case STEP_ATE:
            if (game->wall_action != WALL_NONE) PlayWallCrossing(app);
            AnnounceDelivery(app);
            SaveBest(app);
            break;
        case STEP_EXIT_OPEN:
            if (game->wall_action != WALL_NONE) PlayWallCrossing(app);
            AnnounceDelivery(app);
            if (!game->gates_open) app->gate_feedback_left = 0;
            Burst(app, game->exit, FLASH_SECTOR, 22);
            AudioPlay(app, NOTE_EXIT_OPEN);
            SaveBest(app);
            break;
        case STEP_STAGE:
            memset(app->particles, 0, sizeof app->particles);
            app->flash_left = 0;
            app->chain_notice_left = 0;
            app->booster_left = app->wall_feedback_left = 0;
            app->gate_feedback_left = 0;
            app->notice_left = 0;
            AudioPlay(app, NOTE_SECTOR);
            if (game->stage >= FROST_STAGE) AudioPlay(app, NOTE_BOSS_INTRO);
            ReadyRound(app, game->stage == CAMPAIGN_STAGES ? 2.7f : game->stage >= FROST_STAGE ? 2.1f : 1.35f, false);
            break;
        case STEP_RESCUED:
            app->gate_feedback_left = 0;
            Burst(app, game->impact, FLASH_IMPACT, 24);
            PlayImpact(app);
            ReadyRound(app, 1.6f, true);
            break;
        case STEP_LOST:
        case STEP_WON:
            app->won = result == STEP_WON;
            Burst(app, app->won ? game->exit : game->impact,
                  app->won ? FLASH_SECTOR : FLASH_IMPACT, 30);
            if (app->won) AudioPlay(app, NOTE_WIN);
            else PlayImpact(app);
            SaveBest(app);
            app->screen = RESULT;
            break;
    }
}

/* [Use of AI] Codex helped extend interpolation across a full step and handle speed changes during it. */
static void AdvanceMotion(App *app, float remaining)
{
    Game *game = &app->game;
    /* Consume time at the current pace until a step or timed effect changes it. */
    while (remaining > 0 && app->screen == PLAY) {
        float interval = GameInterval(game);
        float to_step = fmaxf(0, (1 - app->phase) * interval);
        float slice = fminf(remaining, to_step);
        if (game->speed_left > 0) slice = fminf(slice, game->speed_left);
        if (game->pulse_left > 0) slice = fminf(slice, game->pulse_left);
        if (game->recoil_left > 0) slice = fminf(slice, game->recoil_left);
        GameAdvanceTimers(game, slice);
        remaining -= slice;
        if (slice >= to_step) {
            app->phase = 0;
            TakeStep(app);
        } else {
            app->phase += slice / interval;
        }
    }
}

/* [Self-authored] The pilot update gave each Space ability its own feedback. */
static void PlayAbility(App *app)
{
    Cell head = GameSegment(&app->game, 0);
    switch (app->game.pilot) {
        case PILOT_COIL:
            Announce(app, "Brake pulse", "煞車脈衝", "Slower for 2.5 seconds.", "減速 2.5 秒。", 2.5f);
            Burst(app, head, FLASH_PULSE, 14);
            AudioPlay(app, NOTE_PULSE);
            break;
        case PILOT_GLINT:
            Announce(app, "Light phase", "閃光穿行", "Phase through walls.", "化為光束穿過場內牆壁。", 1.8f);
            Burst(app, head, FLASH_LIGHT, 22);
            AudioPlay(app, NOTE_LIGHT);
            break;
        case PILOT_AEGIS:
            Announce(app, "Stonebreaker", "破壁重撞", "Smash a wall, then slow.", "撞碎一面牆後會減速。", 4.0f);
            Burst(app, head, FLASH_RAM, 18);
            AudioPlay(app, NOTE_RAM);
            break;
        case PILOT_COUNT: break;
    }
}

/* Keep the countdown and motion in the same frame path so pause can freeze either one. */
static void RunFrame(App *app, const Input *input, float elapsed)
{
    bool pause = Pressed(input, KEY_P) || Pressed(input, KEY_ESCAPE);
    if (pause || !IsWindowFocused()) {
        if (pause) AudioUI(app, NOTE_UI_PAUSE);
        app->before_pause = app->screen;
        app->screen = PAUSED;
        return;
    }
    ReadTurns(app, input);
    if (Pressed(input, KEY_SPACE) && GamePulse(&app->game)) PlayAbility(app);
    if (app->screen == READY) {
        app->ready_time -= elapsed;
        if (app->ready_time > 0) return;
        elapsed = -app->ready_time;
        app->screen = PLAY;
        TakeStep(app);
        if (app->screen != PLAY) return;
    }
    AdvanceMotion(app, elapsed);
}

/* Handle global shortcuts first, then let the active screen decide what the input means. */
/* [Self-authored] The playable app routes input through setup, the active game, and the result screen. */
void AppFrame(void *context)
{
    App *app = context;
#ifdef __EMSCRIPTEN__
    int width = BrowserCanvasWidth();
    if (width != GetScreenWidth()) SetWindowSize(width, width * SCREEN_HEIGHT / SCREEN_WIDTH);
#endif
    Input input = ReadInput();
    float elapsed = fminf(GetFrameTime(), 0.08f);
    if (Pressed(&input, KEY_L) || Clicked(&input, LANGUAGE)) ToggleLanguage(app);
#ifdef __EMSCRIPTEN__
    if (TakeDisplayCue()) AudioUI(app, NOTE_UI_DISPLAY);
#else
    if (Pressed(&input, KEY_F) || Pressed(&input, KEY_F11) || Clicked(&input, FULL_SCREEN)) {
        AudioUI(app, NOTE_UI_DISPLAY);
        ToggleDisplay(app);
    }
#endif
    if ((app->screen == SETUP && Clicked(&input, AUDIO)) || Pressed(&input, KEY_M)) {
        AudioToggleMute(app);
    }
    switch (app->screen) {
        case SETUP:
            EditDimensions(app, &input);
            SelectPilot(app, &input);
            SelectBodyRule(app, &input);
            if (Pressed(&input, KEY_ENTER) || Pressed(&input, KEY_KP_ENTER) ||
                Clicked(&input, LAUNCH)) StartRun(app);
            break;
        case READY: case PLAY: RunFrame(app, &input, elapsed); break;
        case PAUSED:
            if (Pressed(&input, KEY_P) || Pressed(&input, KEY_ESCAPE) || Clicked(&input, RESUME)) {
                AudioUI(app, NOTE_UI_RESUME);
                app->screen = app->before_pause;
            } else if (Clicked(&input, BACK_TO_SETUP) || Pressed(&input, KEY_Q)) {
                OpenSetup(app);
            }
            break;
        case RESULT:
            if (Pressed(&input, KEY_ENTER) || Clicked(&input, NEW_RUN)) OpenSetup(app);
            else if (Pressed(&input, KEY_R) || Clicked(&input, RETRY_RESULT)) ReplayStage(app);
            else if (Pressed(&input, KEY_Q) || Clicked(&input, END_SESSION)) EndSession(app);
            break;
        case CLOSED:
            if (Pressed(&input, KEY_ENTER) || Clicked(&input, REOPEN)) OpenSetup(app);
            break;
    }
    if (app->screen != PAUSED) {
        app->clock += elapsed;
        UpdateEffects(app, elapsed);
    }
    AudioUpdateMusic(app);
    ViewDraw(app);
}
