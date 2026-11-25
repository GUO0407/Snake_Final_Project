#include "app.h"
#include "art.h"

#include <math.h>
#include <stddef.h>

#define NIGHT   ((Color){10, 18, 23, 255})
#define PANEL   ((Color){17, 29, 36, 255})
#define DEEP    ((Color){12, 23, 30, 255})
#define EDGE    ((Color){37, 57, 66, 255})
#define INK     ((Color){235, 246, 244, 255})
#define MUTED   ((Color){177, 201, 205, 255})
#define MINT    ((Color){134, 255, 201, 255})
#define AMBER   ((Color){255, 203, 119, 255})
#define ICE    ((Color){137, 211, 255, 255})
#define CORAL     ((Color){255, 135, 131, 255})
#define LILAC    ((Color){209, 174, 255, 255})

typedef struct { Rectangle rect; float cell; } BoardView;

static Camera2D FitCamera(void)
{
    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();
    float zoom = fmaxf(0.01f, fminf(width / SCREEN_WIDTH, height / SCREEN_HEIGHT));
    return (Camera2D){
        .offset = {(width - SCREEN_WIDTH * zoom) / 2, (height - SCREEN_HEIGHT * zoom) / 2},
        .zoom = zoom
    };
}

Vector2 ViewPointer(Vector2 screen_point)
{
    return GetScreenToWorld2D(screen_point, FitCamera());
}

Rectangle ViewControl(Control control)
{
    switch (control) {
        case FIELD_WIDTH:   return (Rectangle){64, 431, 172, 60};
        case FIELD_HEIGHT:  return (Rectangle){254, 431, 172, 60};
        case LAUNCH:        return (Rectangle){64, 531, 362, 58};
        case CHOOSE_OVERLAP: return (Rectangle){64, 602, 172, 42};
        case CHOOSE_CLASSIC: return (Rectangle){254, 602, 172, 42};
#ifdef __EMSCRIPTEN__
        case AUDIO:         return (Rectangle){936, 34, 134, 42};
        case LANGUAGE:      return (Rectangle){782, 34, 140, 42};
#else
        case AUDIO:         return (Rectangle){744, 34, 134, 42};
        case LANGUAGE:      return (Rectangle){590, 34, 140, 42};
#endif
        case FULL_SCREEN:   return (Rectangle){892, 34, 178, 42};
        case CHOOSE_COIL:
        case CHOOSE_EMBER:
        case CHOOSE_AEGIS:   return (Rectangle){526, 190 + (control - CHOOSE_COIL) * 145, 522, 128};
        case RESUME:        return (Rectangle){706, 675, 170, 36};
        case BACK_TO_SETUP: return (Rectangle){892, 675, 180, 36};
        case RETRY_RESULT:  return (Rectangle){353, 391, 414, 50};
        case NEW_RUN:       return (Rectangle){353, 455, 203, 50};
        case END_SESSION:   return (Rectangle){568, 455, 199, 50};
        case REOPEN:        return (Rectangle){386, 379, 348, 53};
    }
    return (Rectangle){0};
}

static const char *Local(const App *app, const char *english, const char *chinese)
{
    return app->chinese ? chinese : english;
}

static Font TextFont(const App *app)
{
    return app->chinese ? app->chinese_font : app->sans;
}

static Font MonoFont(const App *app)
{
    return app->chinese ? app->chinese_font : app->mono;
}

static void Text(const App *app, const char *text, float x, float y, float size, Color color)
{
    DrawTextEx(TextFont(app), text, (Vector2){x, y}, size, size * 0.019f, color);
}

static void Mono(const App *app, const char *text, float x, float y, float size, Color color)
{
    DrawTextEx(MonoFont(app), text, (Vector2){x, y}, size, 0.9f, color);
}

static void Center(const App *app, const char *text, float y, float size, Color color)
{
    float width = MeasureTextEx(TextFont(app), text, size, size * 0.019f).x;
    Text(app, text, ((float)SCREEN_WIDTH - width) * 0.5f, y, size, color);
}

static void Line(float x1, float y1, float x2, float y2, float thickness, Color color)
{
    DrawLineEx((Vector2){x1, y1}, (Vector2){x2, y2}, thickness, color);
}

static void Box(Rectangle rect, float roundness, Color fill, Color outline)
{
    DrawRectangleRounded(rect, roundness, 10, fill);
    DrawRectangleRoundedLinesEx(rect, roundness, 10, 1, outline);
}

static void Button(const App *app, Control control, const char *label, bool primary)
{
    Rectangle rect = ViewControl(control);
    bool hover = CheckCollisionPointRec(ViewPointer(GetMousePosition()), rect);
    Color fill = primary ? (hover ? INK : MINT) : (hover ? EDGE : PANEL);
    Box(rect, 0.25f, fill, primary ? fill : EDGE);
    const float size = rect.height < 45 ? 18 : 23;
    const float spacing = size * 0.019f;
    Font font = control == LANGUAGE ? app->chinese_font : TextFont(app);
    float width = MeasureTextEx(font, label, size, spacing).x;
    DrawTextEx(font, label, (Vector2){rect.x + (rect.width - width) / 2,
                                    rect.y + (rect.height - size) / 2 - 1},
               size, spacing, primary ? NIGHT : INK);
}

static void Diamond(Vector2 center, float size, Color color)
{
    DrawPoly(center, 4, size, 0, color);
}

static void Mark(float x, float y)
{
    Box((Rectangle){x, y, 36, 36}, 0.38f, Fade(MINT, 0.1f), Fade(MINT, 0.4f));
    Line(x + 9, y + 25, x + 9, y + 16, 2.5f, MINT);
    Line(x + 9, y + 16, x + 18, y + 16, 2.5f, MINT);
    Line(x + 18, y + 16, x + 18, y + 23, 2.5f, MINT);
    Line(x + 18, y + 23, x + 26, y + 23, 2.5f, MINT);
    Line(x + 26, y + 23, x + 26, y + 11, 2.5f, MINT);
    DrawCircleV((Vector2){x + 26, y + 10}, 3.4f, MINT);
}

static void Background(void)
{
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, PANEL, NIGHT);
    for (int x = 24; x < SCREEN_WIDTH; x += 28) {
        for (int y = 20; y < SCREEN_HEIGHT; y += 28) {
            DrawPixel(x, y, Fade(MUTED, 0.19f));
        }
    }
    Line(48, 91, 1072, 91, 1, EDGE);
    Line(48, 667, 1072, 667, 1, EDGE);
}

static void Header(const App *app)
{
    Mark(49, 35);
    Text(app, Local(app, "Wiggle Express", "扭扭快遞"), 98, 33, 26, INK);
    Mono(app, Local(app, "CARGO RELAY", "貨運中繼站"), 99, 62, 14, MUTED);
    if (app->chinese_font.texture.id != GetFontDefault().texture.id) {
        Button(app, LANGUAGE, Local(app, "繁體中文 (L)", "English (L)"), false);
    }
#ifndef __EMSCRIPTEN__
    Button(app, FULL_SCREEN, IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) ?
           Local(app, "Exit full screen (F)", "離開全螢幕 (F)") :
           Local(app, "Full screen (F)", "全螢幕 (F)"), false);
#endif
    if (app->screen == SETUP) {
        Button(app, AUDIO, app->muted ? Local(app, "Sound off", "音效關閉") :
               Local(app, "Sound on", "音效開啟"), false);
    } else if (app->screen != CLOSED) {
#ifdef __EMSCRIPTEN__
        const float best_x = 928;
#else
        const float best_x = 738;
#endif
        Mono(app, TextFormat(Local(app, "BEST %02d", "最佳 %02d"), app->best), best_x, 48, 18, MINT);
        Mono(app, app->game.body_rule == RULE_OVERLAP ? Local(app, "BODY OVERLAP", "蛇身可交疊") :
             Local(app, "CLASSIC", "經典自撞"), 345, 48, 16, MUTED);
    }
}

static void DimensionField(const App *app, int index, const char *label)
{
    Rectangle rect = ViewControl(index == 0 ? FIELD_WIDTH : FIELD_HEIGHT);
    bool active = index == app->selected;
    Mono(app, label, rect.x, rect.y - 28, 18, MUTED);
    Box(rect, 0.23f, DEEP, active ? MINT : EDGE);
    Mono(app, app->dimensions[index], rect.x + 16, rect.y + 10, 31, INK);
    if (active && fmodf(app->clock, 1.0f) < 0.55f) {
        float width = MeasureTextEx(MonoFont(app), app->dimensions[index], 31, 0.9f).x;
        Line(rect.x + 19 + width, rect.y + 16, rect.x + 19 + width, rect.y + 42, 1, MINT);
    }
}

static const char *AbilityName(const App *app, Pilot pilot)
{
    const Copy names[] = {{"Brake pulse", "煞車脈衝"}, {"Flare dash", "流焰衝刺"}, {"Aegis guard", "玄甲護體"}};
    return Local(app, names[pilot].english, names[pilot].chinese);
}

static void DrawPilotPicker(const App *app)
{
    const struct { Copy name, style, perk; } pilots[] = {
        {{"Coil", "線圈"}, {"Space: slow down and delay pursuit", "空白鍵：減速並拖慢雙蛇"},
         {"First warp each stage can restore a charge.", "每關首次傳送可補回 1 格能量。"}},
        {{"Ember", "焰羽"}, {"Space: speed up and cross debris", "空白鍵：加速並穿過障礙"},
         {"First debris crossed each stage refills a charge.", "每關首次穿過障礙可補回 1 格能量。"}},
        {{"Aegis", "玄甲"}, {"Space: absorb the next collision", "空白鍵：擋下下一次撞擊"},
         {"Ride three tiles in a speed strip to recharge.", "沿同色速度帶走三格，補回能量。"}}
    };
    Box((Rectangle){504, 120, 566, 523}, 0.055f, DEEP, EDGE);
    Text(app, Local(app, "Choose a pilot", "選擇角色"), 526, 141, 29, INK);
    Text(app, Local(app, "Click or use Left / Right", "點選卡片或按左右鍵"), 847, 149, 16, MUTED);
    Vector2 pointer = ViewPointer(GetMousePosition());
    for (int i = 0; i < PILOT_COUNT; ++i) {
        Pilot pilot = (Pilot)i;
        Rectangle card = ViewControl((Control)(CHOOSE_COIL + i));
        Color color = ArtPilotColor(pilot);
        bool active = app->pilot == pilot;
        bool hover = CheckCollisionPointRec(pointer, card);
        Box(card, 0.20f, ColorLerp(PANEL, color, active ? 0.11f : hover ? 0.06f : 0),
            active ? color : EDGE);
        Vector2 portrait = {card.x + 68, card.y + 64};
        DrawCircleV(portrait, 47, Fade(color, 0.08f));
        DrawRing(portrait, 39, 40.5f, 0, 360, 40, Fade(color, 0.24f));
        if (active) {
            float angle = fmodf(app->clock * 55, 360);
            DrawRing(portrait, 44, 46, angle, angle + 108, 26, Fade(color, 0.76f));
        }
        ArtPilotHead(pilot, EAST, portrait, 26, color);
        Text(app, Local(app, pilots[i].name.english, pilots[i].name.chinese),
             card.x + 127, card.y + 14, 31, color);
        Text(app, Local(app, pilots[i].style.english, pilots[i].style.chinese),
             card.x + 127, card.y + 53, 20, INK);
        Text(app, Local(app, pilots[i].perk.english, pilots[i].perk.chinese),
             card.x + 127, card.y + 85, 17, color);
        if (active) {
            Box((Rectangle){card.x + 406, card.y + 18, 97, 26}, 0.50f, Fade(color, 0.12f), Fade(color, 0.45f));
            Text(app, Local(app, "Selected", "已選取"), card.x + 425, card.y + 22, 15, color);
        }
    }
}

static void DrawSetup(const App *app)
{
    Text(app, Local(app, "Wiggle", "扭扭"), 60, 117, 88, INK);
    Text(app, Local(app, "Express", "快遞"), 60, 200, 88, MINT);
    Text(app, Local(app, "Four stages. One escape.", "闖過四關，再甩開魔王。"), 64, 304, 26, INK);
    Text(app, Local(app, "Collect cargo to open each exit.", "取足貨物，再穿過金色出口。"), 64, 341, 21, MUTED);
    DimensionField(app, 0, Local(app, "GRID WIDTH", "地圖寬度"));
    DimensionField(app, 1, Local(app, "GRID LENGTH", "地圖長度"));
    Text(app, app->invalid ? Local(app, app->notice.english, app->notice.chinese) :
         Local(app, "Stages 1-4: 5-36 per side / Tab to switch", "第 1-4 關每邊 5-36 格 / Tab 切換"),
         64, 502, 18, app->invalid ? CORAL : MUTED);
    Button(app, LAUNCH, Local(app, "Launch run", "開始任務"), true);
    Button(app, CHOOSE_OVERLAP, Local(app, "Body overlap", "蛇身可交疊"), app->body_rule == RULE_OVERLAP);
    Button(app, CHOOSE_CLASSIC, Local(app, "Classic", "經典自撞"), app->body_rule == RULE_CLASSIC);
    Text(app, app->body_rule == RULE_OVERLAP ?
         Local(app, "B switches rule. Snake can cross itself.", "按 B 切換。蛇可以穿過自己的身體。") :
         Local(app, "B switches rule. Self-collision is a hit.", "按 B 切換。撞到蛇身也算碰撞。"),
         64, 648, 15, MUTED);
    DrawPilotPicker(app);
    Mono(app, Local(app, "SPACE  PILOT ABILITY", "空白鍵 角色技能"), 50, 686, 16, MUTED);
    Mono(app, Local(app, "P  PAUSE", "P 暫停"), 279, 686, 16, MUTED);
    Mono(app, Local(app, "M  SOUND", "M 音效"), 410, 686, 16, MUTED);
    Mono(app, Local(app, "ENTER  LAUNCH", "Enter 開始"), 568, 686, 16, MINT);
    Mono(app, Local(app, "WASD / ARROWS", "WASD / 方向鍵"), 763, 686, 16, MUTED);
}

static Vector2 ToScreen(BoardView board, Vector2 point)
{
    return (Vector2){board.rect.x + point.x * board.cell, board.rect.y + point.y * board.cell};
}

static Vector2 CenterCell(BoardView board, Cell cell)
{
    return ToScreen(board, (Vector2){(float)cell.x + 0.5f, (float)cell.y + 0.5f});
}

static BoardView MakeBoard(const Game *game)
{
    float size = fminf(692.0f / (float)game->width, 488.0f / (float)game->height);
    float w = size * (float)game->width;
    float h = size * (float)game->height;
    return (BoardView){{410 - w / 2, 390 - h / 2, w, h}, size};
}

static Color StageColor(int stage)
{
    const Color colors[] = {MINT, ICE, LILAC, AMBER, CORAL};
    return colors[stage - 1];
}

static const char *StageName(const App *app)
{
    const Copy names[] = {
        {"Departure", "起運站"}, {"Switchyard", "調度場"}, {"Warp Docks", "躍遷碼頭"},
        {"Redline Run", "紅線航道"}, {"Twin Vipers", "雙蛇追擊"}
    };
    Copy name = names[app->game.stage - 1];
    return Local(app, name.english, name.chinese);
}

static void DrawTile(const App *app, BoardView board, int x, int y, Tile tile)
{
    float size = board.cell;
    Vector2 top = ToScreen(board, (Vector2){(float)x, (float)y});
    Vector2 center = {top.x + size / 2, top.y + size / 2};
    Color floor = app->game.stage == CAMPAIGN_STAGES ? (Color){39, 24, 34, 255} : (Color){20, 35, 43, 255};
    Color cell = (x + y) % 2 ? ColorLerp(floor, NIGHT, 0.30f) : floor;
    DrawRectangleV(top, (Vector2){size, size}, cell);
    if (tile == ROCK) {
        ArtRock(center, size, app->clock + x * 0.29f + y * 0.41f);
    } else if (tile == CARGO || tile == CHARGED) {
        float glow = size * (0.30f + 0.05f * sinf(app->clock * 5));
        Color color = tile == CHARGED ? AMBER : MINT;
        DrawCircleGradient((int)center.x, (int)center.y, size * 0.60f,
                           Fade(color, 0.28f), Fade(color, 0));
        DrawRing(center, glow, glow + 1.15f, 0, 360, 24, Fade(color, 0.65f));
        Diamond(center, size * 0.23f, color);
        if (tile == CHARGED) Diamond(center, size * 0.10f, DEEP);
    } else if (tile == GATE) {
        ArtGate(center, size, app->clock);
    } else if (tile == EXIT_DOOR) {
        ArtExitDoor(center, size, app->clock);
    } else if (tile == SLOW_ZONE || tile == FAST_ZONE) {
        ArtZone(center, size, tile);
    } else {
        DrawCircleV(center, 1, Fade(MUTED, 0.22f));
    }
}

static Vector2 DrawPosition(const App *app, BoardView board, int index)
{
    const Game *game = &app->game;
    Cell current = GameSegment(game, index);
    Vector2 next = CenterCell(board, current);
    if (!game->smooth_step || app->screen == RESULT) return next;
    Cell old = index + 1 < game->length ? GameSegment(game, index + 1) : game->old_tail;
    if (GameDistance(current, old) > 1) return next;
    Vector2 previous = CenterCell(board, old);
    const float progress = app->phase;
    return (Vector2){previous.x + (next.x - previous.x) * progress,
                     previous.y + (next.y - previous.y) * progress};
}

static void DrawSnake(const App *app, BoardView board)
{
    const Game *game = &app->game;
    Color tip = ArtPilotColor(game->pilot);
    bool active = game->pulse_left > 0;
    Color effect = active ? (game->pilot == PILOT_COIL ? ICE : tip) : AMBER;
    bool boosted = game->pulse_left > 0 || game->speed_left > 0;
    if (boosted) tip = ColorLerp(tip, effect, 0.34f);
    float radius = board.cell * 0.30f;
    Vector2 next = DrawPosition(app, board, game->length - 1);
    for (int i = game->length - 1; i >= 0; --i) {
        Vector2 part = DrawPosition(app, board, i);
        float age = (float)i / (float)game->length;
        Color shade = ColorLerp(tip, DEEP, age * 0.67f);
        float part_radius = radius * (1 - 0.28f * age);
        /* A gate can leave a temporary gap between consecutive body cells. */
        float dx = part.x - next.x, dy = part.y - next.y;
        if (dx * dx + dy * dy <= board.cell * board.cell * 2.25f) {
            DrawLineEx(part, next, part_radius * 1.65f, shade);
        }
        if (i > 0) {
            if (game->pilot == PILOT_AEGIS) DrawPoly(part, 6, part_radius * 1.15f, 30, shade);
            else if (game->pilot == PILOT_EMBER) DrawPoly(part, 4, part_radius * 1.16f, 0, shade);
            else DrawCircleV(part, part_radius, shade);
        }
        next = part;
    }
    if (active && game->pilot == PILOT_AEGIS) {
        DrawPoly(next, 6, radius * 1.66f, 30, Fade(effect, 0.17f));
        DrawPolyLinesEx(next, 6, radius * 1.66f, 30, fmaxf(1.2f, radius * 0.12f), effect);
    } else if (active && game->pilot == PILOT_EMBER) {
        float angle = app->clock * 260;
        DrawRing(next, radius * 1.23f, radius * 1.54f, angle, angle + 194, 18, Fade(AMBER, 0.77f));
    } else if (boosted) {
        DrawRing(next, radius * 1.21f, radius * 1.31f, 0, 360, 24, Fade(effect, 0.68f));
    }
    ArtPilotHead(game->pilot, game->direction, next, radius, tip);
}

static Color BossAccent(int index)
{
    return index == 0 ? (Color){242, 116, 109, 255} : (Color){89, 202, 255, 255};
}

static void DrawBoss(const App *app, BoardView board, int index)
{
    const Boss *boss = &app->game.bosses[index];
    const Color trim = BossAccent(index);
    const Color armor = ColorLerp(DEEP, trim, 0.36f);
    bool moving = boss->moved && app->game.smooth_step && app->screen != RESULT;
    float size = board.cell;
    Vector2 parts[BOSS_LENGTH];
    for (int i = 0; i < BOSS_LENGTH; ++i) {
        Vector2 next = CenterCell(board, boss->body[i]);
        Cell old = i + 1 < BOSS_LENGTH ? boss->body[i + 1] : boss->old_tail;
        Vector2 prev = CenterCell(board, old);
        parts[i] = moving ? (Vector2){prev.x + (next.x - prev.x) * app->phase,
                                     prev.y + (next.y - prev.y) * app->phase} : next;
    }
    for (int i = BOSS_LENGTH - 1; i > 0; --i) {
        DrawLineEx(parts[i], parts[i - 1], size * 0.25f, armor);
        DrawPoly(parts[i], 6, size * 0.27f, 30, armor);
        DrawPolyLinesEx(parts[i], 6, size * 0.27f, 30, fmaxf(1, size * 0.029f), trim);
    }
    const BossAttack *attack = &app->game.attacks[index];
    Direction facing = index == BOSS_IRON && attack->windup > 0 ? attack->direction : boss->direction;
    ArtBossHead(facing, parts[0], size * 0.33f, trim);
}

static Color FlashColor(Flash flash)
{
    switch (flash) {
        case FLASH_IMPACT: return CORAL;
        case FLASH_PULSE: return ICE;
        case FLASH_DASH: return (Color){255, 121, 72, 255};
        case FLASH_GUARD: return LILAC;
        case FLASH_SECTOR: return AMBER;
        case FLASH_GATE: return LILAC;
        case FLASH_CARGO: case FLASH_NONE: return MINT;
    }
    return MINT;
}

static bool ShowingCountdown(const App *app)
{
    return app->screen == READY || (app->screen == PAUSED && app->before_pause == READY);
}

static bool VisibleGateRoute(const App *app, GateArrow *arrow)
{
    if (app->screen == RESULT) return false;
    Direction first = app->turn_count > 0 ? app->turns[0] : app->game.direction;
    Direction second = app->turn_count > 1 ? app->turns[1] : first;
    if (GameGatePreview(&app->game, first, second, arrow)) return true;
    if (app->gate_feedback_left <= 0) return false;
    *arrow = app->gate_feedback;
    return true;
}

static void DrawGateRoute(BoardView board, const GateArrow *arrow)
{
    Vector2 entry = CenterCell(board, arrow->entry);
    Vector2 exit = CenterCell(board, arrow->exit);
    Vector2 gap = {exit.x - entry.x, exit.y - entry.y};
    float size = board.cell;
    Color signal = arrow->blocked ? CORAL : AMBER;
    int dashes = (int)fmaxf(3, hypotf(gap.x, gap.y) / 14);
    for (int i = 0; i < dashes; ++i) {
        float start = (float)i / dashes;
        float end = ((float)i + 0.48f) / dashes;
        DrawLineEx((Vector2){entry.x + gap.x * start, entry.y + gap.y * start},
                   (Vector2){entry.x + gap.x * end, entry.y + gap.y * end}, 2, Fade(LILAC, 0.62f));
    }
    DrawRing(entry, size * 0.42f, size * 0.50f, 0, 360, 28, LILAC);
    DrawCircleV(exit, size * 0.48f, Fade(DEEP, 0.93f));
    DrawRing(exit, size * 0.45f, size * 0.52f, 0, 360, 28, signal);
    ArtGateArrow(exit, size, arrow->direction, arrow->blocked);
}

static void DrawIceAge(const App *app, BoardView board, const Ultimate *ice)
{
    float clock = app->clock;
    Color cold = {151, 220, 255, 255};
    bool frozen = ice->life > 0;
    float spread = frozen ? 1 : (3 - ice->windup + app->phase) / 3;
    DrawRectangleRec(board.rect, Fade(cold, (frozen ? 0.18f : 0.09f) * spread));
    Vector2 source = CenterCell(board, app->game.bosses[BOSS_FROST].body[0]);
    if (!frozen || ice->life >= ICE_AGE_STEPS - 1) {
        float sweep = hypotf(board.rect.width, board.rect.height) *
                      (frozen ? fminf(1.0f, app->phase + ICE_AGE_STEPS - ice->life) : spread * 0.44f);
        for (int i = 0; i < 3; ++i) {
            float radius = sweep - i * board.cell * 0.75f;
            if (radius > 0) DrawRing(source, radius, radius + 3, 0, 360, 42, Fade(cold, 0.40f - 0.10f * i));
        }
    }
    for (int i = 0; i < 27; ++i) {
        float x = fmodf((float)(i * 173) + clock * 24, board.rect.width);
        float y = fmodf((float)(i * 59) + clock * 9, board.rect.height);
        DrawLineEx((Vector2){board.rect.x + x, board.rect.y + y},
                   (Vector2){board.rect.x + x + 9, board.rect.y + y + 4}, 1.3f, Fade(cold, 0.38f * spread));
    }
    if (!frozen) return;
    for (int y = 0; y < app->game.height; ++y) {
        for (int x = 0; x < app->game.width; ++x) {
            if (app->game.map[y][x] == FLOOR && (x * 19 + y * 37) % 29 == 0) {
                ArtElement(app->elemental_art, ELEMENT_CRYSTAL, CenterCell(board, (Cell){x, y}),
                           board.cell * 0.83f, Fade(WHITE, 0.56f));
            }
        }
    }
}

static void DrawMeteorVolcano(const App *app, BoardView board, const Ultimate *magma)
{
    const Game *game = &app->game;
    const Color ember = {255, 154, 73, 255};
    DrawRectangleRec(board.rect, Fade(ember, magma->windup > 0 ? 0.045f : 0.065f));
    const Cell offsets[] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int i = 0; i < game->meteor_count; ++i) {
        Cell center = game->meteors[i];
        Vector2 land = CenterCell(board, center);
        float size = board.cell;
        for (int j = 0; j < 5; ++j) {
            Cell cell = {center.x + offsets[j].x, center.y + offsets[j].y};
            if (GameMeteorTile(game, cell)) {
                ArtBossAttack(app->elemental_art, CenterCell(board, cell), size,
                              app->clock + i * 0.3f, false, magma->windup > 0);
            }
        }
        if (magma->windup > 0) {
            float progress = fmaxf(0, (4 - magma->windup + app->phase - i * 0.18f) / (4 - i * 0.18f));
            float fall = (1 - progress) * size;
            Vector2 meteor = {land.x + fall * 3.8f, land.y - fall * 9.2f};
            DrawLineEx((Vector2){meteor.x + size * 1.2f, meteor.y - size * 2.4f}, meteor,
                       size * 0.34f, Fade(ember, 0.42f));
            ArtElement(app->elemental_art, ELEMENT_METEOR, meteor, size * 1.72f, WHITE);
        } else if (magma->life == MAGMA_STEPS) {
            float radius = size * (0.6f + 2.0f * app->phase);
            DrawRing(land, radius, radius + 3, 0, 360, 28, Fade(ember, 0.70f * (1 - app->phase)));
        }
    }
}

static void DrawBoard(const App *app, const GateArrow *route)
{
    const Game *game = &app->game;
    BoardView board = MakeBoard(game);
    Rectangle panel = {48, 122, 724, 532};
    Box(panel, 0.035f, DEEP, EDGE);
    Camera2D camera = FitCamera();
    Vector2 origin = GetWorldToScreen2D((Vector2){panel.x + 2, panel.y + 2}, camera);
    BeginScissorMode((int)origin.x, (int)origin.y,
                     (int)((panel.width - 4) * camera.zoom), (int)((panel.height - 4) * camera.zoom));
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) DrawTile(app, board, x, y, game->map[y][x]);
    }
    if (game->stage == CAMPAIGN_STAGES) {
        const Ultimate *ice = &game->ultimates[BOSS_FROST];
        const Ultimate *magma = &game->ultimates[BOSS_IRON];
        if (ice->windup > 0 || ice->life > 0) DrawIceAge(app, board, ice);
        if (magma->windup > 0 || magma->life > 0) DrawMeteorVolcano(app, board, magma);
        for (int i = 0; i < BOSS_COUNT; ++i) {
            const BossAttack *attack = &game->attacks[i];
            if (attack->windup == 0 && attack->life == 0) continue;
            for (int j = 0; j < attack->count; ++j) {
                ArtBossAttack(app->elemental_art, CenterCell(board, attack->cells[j]), board.cell, app->clock,
                              i == BOSS_FROST, attack->windup > 0);
            }
        }
        for (int i = 0; i < BOSS_COUNT; ++i) {
            Cell next = game->bosses[i].next;
            if (!game->ended && next.x >= 0) {
                ArtBossWarning(CenterCell(board, next), board.cell, app->clock, BossAccent(i));
            }
        }
        for (int i = 0; i < BOSS_COUNT; ++i) DrawBoss(app, board, i);
    }
    DrawSnake(app, board);
    if (ShowingCountdown(app)) {
        Direction heading = app->turn_count > 0 ? app->turns[0] : game->direction;
        const Vector2 forward[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        Vector2 center = CenterCell(board, GameSegment(game, 0));
        center.x += forward[heading].x * board.cell * 0.55f;
        center.y += forward[heading].y * board.cell * 0.55f;
        ArtGateArrow(center, board.cell * 0.74f, heading, false);
    }
    for (int i = 0; i < PARTICLE_COUNT; ++i) {
        const Particle *particle = &app->particles[i];
        if (particle->remaining <= 0) continue;
        float alpha = particle->remaining / particle->duration;
        Diamond(ToScreen(board, particle->position), 1 + alpha * 3.8f,
                Fade(FlashColor(particle->style), alpha));
    }
    if (route) DrawGateRoute(board, route);
    Color frame = ColorLerp(Fade(StageColor(game->stage), 0.66f),
                            FlashColor(app->flash), app->flash_left / 0.42f);
    ArtBoundary(board.rect, frame);
    EndScissorMode();
}

static void DrawMeter(float x, float y, float width, float fill, Color color)
{
    DrawRectangleRounded((Rectangle){x, y, width, 5}, 1, 6, EDGE);
    if (fill > 0) DrawRectangleRounded((Rectangle){x, y, width * fill, 5}, 1, 6, color);
}

static void DrawBossSidebar(const App *app)
{
    const Game *game = &app->game;
    for (int i = 0; i < BOSS_COUNT; ++i) {
        const Boss *boss = &game->bosses[i];
        float y = 275 + i * 85;
        Color accent = BossAccent(i);
        ArtBossHead(WEST, (Vector2){858, y + 9}, 32, accent);
        Text(app, i == 0 ? Local(app, "Iron Viper", "鐵牙蝰蛇") : Local(app, "Frost Viper", "霜牙蝰蛇"),
             912, y - 14, 22, INK);
        const BossAttack *attack = &game->attacks[i];
        const char *status = boss->next.x < 0 ? Local(app, "HOLDING", "暫停追擊") :
                             boss->intercepting ? Local(app, "CUTTING AHEAD", "提前攔截") :
                             Local(app, "PURSUING", "追蹤中");
        Color signal = boss->next.x < 0 ? MUTED : accent;
        if (attack->windup > 0) {
            status = TextFormat(i == BOSS_IRON ? Local(app, "MAGMA IN %d", "岩漿倒數 %d") :
                                Local(app, "ICE WALL IN %d", "冰牆倒數 %d"), attack->windup);
            signal = i == BOSS_IRON ? AMBER : ICE;
        } else if (attack->life > 0) {
            status = i == BOSS_IRON ? Local(app, "MAGMA FLOW", "岩漿流動中") : Local(app, "ICE WALL UP", "冰牆已升起");
            signal = i == BOSS_IRON ? AMBER : ICE;
        }
        const Ultimate *ultimate = &game->ultimates[i];
        if (ultimate->windup > 0 || ultimate->life > 0) {
            status = TextFormat(i == BOSS_IRON ? Local(app, "METEOR VOLCANO %d", "流星火山 %d") :
                                Local(app, "ICE AGE %d", "冰河時代 %d"),
                                ultimate->windup > 0 ? ultimate->windup : ultimate->life);
            signal = i == BOSS_IRON ? AMBER : ICE;
        }
        Mono(app, status, 912, y + 16, 15, signal);
    }
    Line(813, 415, 1053, 415, 1, EDGE);
    Mono(app, TextFormat(Local(app, "SHIELDS %02d", "護盾 %02d"), game->lives), 813, 442, 16, MINT);
    Color energy = ArtPilotColor(game->pilot);
    Mono(app, TextFormat(Local(app, "ENERGY %d", "能量 %d"), game->pulse_charges), 955, 442, 16, energy);
    if (game->pulse_left > 0) DrawMeter(813, 473, 240, game->pulse_left / GameAbilityDuration(game->pilot), energy);

    Box((Rectangle){810, 493, 246, 142}, 0.15f, DEEP, EDGE);
    ArtExitDoor((Vector2){835, 524}, 27, app->clock);
    Text(app, Local(app, "Reach the gold door", "穿過金色終點門"), 855, 510, 21, AMBER);
    Text(app, Local(app, "Marks show their next moves.", "驚嘆號標示雙蛇下一步。"), 823, 551, 17, INK);
    Text(app, TextFormat(Local(app, "Space: %s", "空白鍵：%s"), AbilityName(app, game->pilot)), 823, 578, 18, energy);
    Text(app, Local(app, "Stripes warn of magma or ice.", "斜線格預告岩漿或冰牆。"), 823, 603, 16, MUTED);
}

static void DrawSidebar(const App *app)
{
    const Game *game = &app->game;
    Color accent = StageColor(game->stage);
    Box((Rectangle){794, 122, 278, 532}, 0.06f, PANEL, EDGE);
    Mono(app, TextFormat(Local(app, "STAGE  %d / %d", "第 %d / %d 關"), game->stage, CAMPAIGN_STAGES),
         813, 141, 18, accent);
    Text(app, StageName(app), 812, 166, 34, INK);
    for (int i = 0; i < CAMPAIGN_STAGES; ++i) {
        DrawMeter(813 + (float)i * 49, 207, 44, 1, i < game->stage ? StageColor(i + 1) : EDGE);
    }
    Line(813, 226, 1053, 226, 1, EDGE);
    if (game->stage == CAMPAIGN_STAGES) {
        DrawBossSidebar(app);
        return;
    }
    Mono(app, Local(app, "CARGO DELIVERED", "已送達貨物"), 813, 240, 17, MUTED);
    Mono(app, TextFormat("%02d", game->delivered), 813, 258, 47, INK);
    Mono(app, TextFormat("/ %02d", game->goal), 886, 277, 23, MUTED);
    DrawMeter(813, 311, 240, (float)game->delivered / (float)game->goal, accent);
    Mono(app, TextFormat(Local(app, "LENGTH %02d", "長度 %02d"), game->length), 813, 330, 16, MUTED);
    Mono(app, TextFormat(Local(app, "SHIELDS %02d", "護盾 %02d"), game->lives),
         942, 330, 16, game->lives ? MINT : MUTED);
    Line(813, 360, 1053, 360, 1, EDGE);
    Color energy = ArtPilotColor(game->pilot);
    Text(app, AbilityName(app, game->pilot), 812, 372, 25, INK);
    Mono(app, Local(app, "SPACE", "空白鍵"), 991, 380, 16, energy);
    for (int i = 0; i < MAX_CHARGES; ++i) {
        Rectangle charge = {813 + (float)i * 82, 411, 75, 12};
        Box(charge, 0.7f, i < game->pulse_charges ? energy : DEEP,
            i < game->pulse_charges ? energy : EDGE);
    }
    if (game->pulse_left > 0) {
        DrawMeter(813, 443, 240, game->pulse_left / GameAbilityDuration(game->pilot), energy);
    } else if (game->pilot == PILOT_AEGIS && game->terrain_steps > 0) {
        Text(app, TextFormat(Local(app, "Terrain charge  %d / %d", "地形蓄能  %d / %d"),
                             game->terrain_steps, TERRAIN_CHARGE_STEPS), 813, 432, 17, energy);
    } else {
        Text(app, Local(app, "Refills at 4 cargo or a chain", "每 4 個貨物或完成連鎖可補充"), 813, 432, 17, MUTED);
    }
    Line(813, 462, 1053, 462, 1, EDGE);
    if (app->chain_notice_left > 0) {
        Mono(app, Local(app, "CHAIN COMPLETE", "連鎖完成"), 813, 473, 17, MINT);
        Text(app, Local(app, "Ability charge restored.", "補回 1 格技能能量。"), 813, 500, 17, MINT);
    } else {
        Mono(app, TextFormat(Local(app, "CARGO CHAIN %d/%d", "取貨連鎖 %d/%d"), game->chain_count, CHAIN_TARGET),
             813, 473, 17, game->chain_count ? MINT : MUTED);
        Text(app, game->chain_count ? TextFormat(Local(app, "Next pickup in %d moves", "剩 %d 步可完成下次取貨"), game->chain_left) :
             TextFormat(Local(app, "Up to %d moves between pickups", "兩次取貨最多相隔 %d 步"), CHAIN_WINDOW),
             813, 500, 16, MUTED);
    }

    Box((Rectangle){810, 530, 246, 105}, 0.15f, DEEP, EDGE);
    const char *title = game->gates_open ? Local(app, "Relay gates", "傳送門") :
                        Local(app, "Charged cargo", "充能貨物");
    const char *detail = game->gates_open ? Local(app, "Purple vortices are shortcuts.", "紫色漩渦可用來抄近路。") :
                         Local(app, "Amber cargo grants boosters.", "琥珀色貨物會觸發道具。");
    if (game->exit.x >= 0) {
        title = Local(app, "Exit unlocked", "出口已開啟");
        detail = Local(app, "Enter the gold door.", "走進金色出口前往下一關。");
    } else if (app->notice_left > 0) {
        title = Local(app, app->notice.english, app->notice.chinese);
        detail = Local(app, app->detail.english, app->detail.chinese);
    }
    Text(app, title, 824, 542, 23, app->notice_left <= 0 && game->gates_open ? LILAC : INK);
    Text(app, detail, 824, 572, 17, MUTED);
    if (game->speed_left > 0) {
        Mono(app, TextFormat(Local(app, "SPEED  %.1fs", "加速 %.1f 秒"), game->speed_left), 824, 599, 16, AMBER);
        DrawMeter(824, 620, 217, game->speed_left / 5, AMBER);
    } else {
        Tile zone = GamePaceTile(game);
        if (zone == SLOW_ZONE || zone == FAST_ZONE) {
            Mono(app, zone == SLOW_ZONE ? Local(app, "ON SLOW TILES", "目前位於緩速區") :
                 Local(app, "ON FAST TILES", "目前位於加速區"), 824, 606, 16, ArtZoneColor(zone));
        }
    }
}

static void DrawRunBanner(const App *app, const GateArrow *route)
{
    const Game *game = &app->game;
    if (ShowingCountdown(app)) {
        const char *title = app->recovery ? Local(app, "Shield used", "已消耗護盾") : StageName(app);
        int seconds = (int)ceilf(app->ready_time);
        Mono(app, TextFormat(Local(app, "%s / Starts in %d", "%s / %d 秒後開始"), title, seconds),
             49, 98, 16, StageColor(game->stage));
        return;
    }
    if (game->stage >= 2) {
        DrawCircle(58, 106, 4, ArtZoneColor(SLOW_ZONE));
        Text(app, Local(app, "Slow zone", "緩速區"), 70, 97, 16, ArtZoneColor(SLOW_ZONE));
    }
    if (game->stage >= 3) {
        DrawCircle(192, 106, 4, ArtZoneColor(FAST_ZONE));
        Text(app, Local(app, "Fast zone", "加速區"), 204, 97, 16, ArtZoneColor(FAST_ZONE));
    }
    if (route) {
        const Copy headings[] = {{"UP / W", "向上 / W"}, {"RIGHT / D", "向右 / D"},
                                 {"DOWN / S", "向下 / S"}, {"LEFT / A", "向左 / A"}};
        Copy heading = headings[route->direction];
        const char *label = route->blocked ? Local(app, "WARP EXIT BLOCKED", "傳送出口受阻") :
                            TextFormat(Local(app, "WARP EXIT  %s", "傳送出口  %s"), Local(app, heading.english, heading.chinese));
        Mono(app, label, 333, 97, 19, route->blocked ? CORAL : AMBER);
    } else if (app->game.gates_open) {
        Text(app, Local(app, "Approach a vortex to preview its exit.", "靠近漩渦即可預覽出口方向。"), 333, 97, 16, LILAC);
    }
}

static void DrawRun(const App *app)
{
    const Game *game = &app->game;
    GateArrow arrow;
    const GateArrow *route = VisibleGateRoute(app, &arrow) ? &arrow : NULL;
    DrawRunBanner(app, route);
    DrawBoard(app, route);
    DrawSidebar(app);
    if (app->screen == PAUSED) {
        Mono(app, Local(app, "PAUSED", "遊戲暫停"), 50, 682, 21, AMBER);
        Text(app, Local(app, "Board and timers held.", "位置與計時已保留。"), 197, 682, 18, MUTED);
        Button(app, RESUME, Local(app, "Resume / P", "繼續遊戲 / P"), true);
        Button(app, BACK_TO_SETUP, Local(app, "Setup / Q", "返回設定 / Q"), false);
        return;
    }
    Mono(app, TextFormat(Local(app, "%02d x %02d GRID", "%02d x %02d 格"), app->game.width, app->game.height),
         50, 686, 16, MUTED);
    Mono(app, Local(app, "WASD / ARROWS  STEER", "WASD / 方向鍵移動"), 222, 686, 16, MUTED);
    Mono(app, Local(app, "P  PAUSE", "P 暫停"), 486, 686, 16, MUTED);
    if (game->stage != CAMPAIGN_STAGES && game->exit.x >= 0) {
        Mono(app, Local(app, "EXIT OPEN", "出口已開啟"), 650, 686, 16, AMBER);
    } else {
        Mono(app, TextFormat(Local(app, "SPACE  %s", "空白鍵：%s"), AbilityName(app, game->pilot)),
             650, 686, 16, ArtPilotColor(game->pilot));
    }
    Mono(app, app->muted ? Local(app, "M  SOUND OFF", "M 音效關閉") :
         Local(app, "M  SOUND ON", "M 音效開啟"), 938, 686, 16, MUTED);
}

static void DrawResult(const App *app)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(NIGHT, 0.82f));
    Box((Rectangle){312, 205, 496, 349}, 0.11f, PANEL, EDGE);
    Center(app, app->won ? Local(app, "Outran both Vipers", "成功甩開雙蛇") :
           Local(app, "Signal lost", "訊號中斷"), 244, 49, app->won ? MINT : CORAL);
    Center(app, app->won ? Local(app, "All five stages cleared", "五關全數通過") :
           TextFormat(Local(app, "Stage %d / %d", "第 %d / %d 關"), app->game.stage, CAMPAIGN_STAGES), 318, 23, INK);
    Center(app, app->won ? Local(app, "The rematch generates a fresh arena.", "再戰會重新生成整張地圖。") :
           Local(app, "Retry this stage with a fresh map.", "重新生成地圖，再試這一關。"), 353, 17, MUTED);
    Button(app, RETRY_RESULT, app->won ? Local(app, "Rematch the Vipers / R", "再戰雙蛇 / R") :
           Local(app, "Retry stage / R", "重試當關 / R"), true);
    Button(app, NEW_RUN, Local(app, "New run", "新任務"), false);
    Button(app, END_SESSION, Local(app, "End session", "結束遊戲"), false);
    Center(app, Local(app, "Enter  setup     /     Q  end", "Enter 返回設定  /  Q 結束"), 524, 15, MUTED);
}

void ViewDraw(const App *app)
{
    BeginDrawing();
    ClearBackground(NIGHT);
    BeginMode2D(FitCamera());
    Background();
    if (app->screen == SETUP) {
        DrawSetup(app);
    } else if (app->screen == CLOSED) {
        Center(app, Local(app, "Session ended", "遊戲已結束"), 236, 62, INK);
        Center(app, Local(app, "Your best delivery count is saved.", "已儲存最佳送貨紀錄。"), 325, 22, MUTED);
        Button(app, REOPEN, Local(app, "Return to setup", "返回設定"), true);
    } else {
        DrawRun(app);
        if (app->screen == RESULT) DrawResult(app);
    }
    Header(app);
    EndMode2D();
    EndDrawing();
}
