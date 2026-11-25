#include "app.h"
#include "art.h"

#include <math.h>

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
        case CHOOSE_KITE:
        case CHOOSE_SHELL:   return (Rectangle){526, 190 + (control - CHOOSE_COIL) * 145, 522, 128};
        case RESUME:        return (Rectangle){706, 675, 170, 36};
        case BACK_TO_SETUP: return (Rectangle){892, 675, 180, 36};
        case NEW_RUN:       return (Rectangle){353, 421, 203, 50};
        case END_SESSION:   return (Rectangle){568, 421, 199, 50};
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

static void DrawPilotPicker(const App *app)
{
    const struct { Copy name, style, perk; } pilots[] = {
        {{"Coil", "線圈"}, {"Standard pace and 1 brake", "標準速度，起始 1 次煞車"},
         {"Warp restores 1 brake per sector.", "每區可透過傳送補回 1 次煞車。"}},
        {{"Kite", "紙鳶"}, {"Faster pace and 2 brakes", "移動較快，起始 2 次煞車"},
         {"Chain window extends to 16 moves.", "取貨連鎖的步數上限延長至 16 步。"}},
        {{"Shell", "甲殼"}, {"1 shield and no starting brake", "起始 1 面護盾，無煞車"},
         {"Every 5 deliveries can rebuild an empty shield.", "每送達 5 件貨物，若無盾則補 1 面。"}}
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
    Mono(app, Local(app, "SPACE  BRAKE PULSE", "空白鍵 煞車"), 50, 686, 16, MUTED);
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
    Color effect = game->pulse_left > 0 ? ICE : AMBER;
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
        if (i > 0) DrawCircleV(part, part_radius, shade);
        next = part;
    }
    if (boosted) DrawRing(next, radius * 1.21f, radius * 1.31f, 0, 360, 24, Fade(effect, 0.68f));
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
    ArtBossHead(boss->direction, parts[0], size * 0.33f, trim);
}

static Color FlashColor(Flash flash)
{
    switch (flash) {
        case FLASH_IMPACT: return CORAL;
        case FLASH_PULSE: return ICE;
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

static void DrawBoard(const App *app)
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
        ArtGateArrow(CenterCell(board, GameSegment(game, 0)), board.cell, heading, false);
    }
    for (int i = 0; i < PARTICLE_COUNT; ++i) {
        const Particle *particle = &app->particles[i];
        if (particle->remaining <= 0) continue;
        float alpha = particle->remaining / particle->duration;
        Diamond(ToScreen(board, particle->position), 1 + alpha * 3.8f,
                Fade(FlashColor(particle->style), alpha));
    }
    if (app->screen != RESULT) {
        GateArrow arrow;
        Direction next = app->turn_count > 0 ? app->turns[0] : game->direction;
        bool preview = GameGateAhead(game, next, &arrow);
        if (preview || app->gate_feedback_left > 0) {
            if (!preview) arrow = app->gate_feedback;
            ArtGateArrow(CenterCell(board, arrow.exit), board.cell, arrow.direction, arrow.blocked);
        }
    }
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
        const char *status = boss->next.x < 0 ? Local(app, "HOLDING", "暫停追擊") :
                             boss->intercepting ? Local(app, "CUTTING AHEAD", "提前攔截") :
                             Local(app, "PURSUING", "追蹤中");
        Mono(app, status, 912, y + 16, 15, boss->next.x < 0 ? MUTED : accent);
    }
    Line(813, 415, 1053, 415, 1, EDGE);
    Mono(app, TextFormat(Local(app, "SHIELDS %02d", "護盾 %02d"), game->lives), 813, 442, 16, MINT);
    Mono(app, TextFormat(Local(app, "BRAKE %d", "煞車 %d"), game->pulse_charges), 955, 442, 16, ICE);
    if (game->pulse_left > 0) DrawMeter(813, 473, 240, game->pulse_left / 2.5f, ICE);

    Box((Rectangle){810, 493, 246, 142}, 0.15f, DEEP, EDGE);
    ArtExitDoor((Vector2){835, 524}, 27, app->clock);
    Text(app, Local(app, "Reach the gold door", "穿過金色終點門"), 855, 510, 21, AMBER);
    Text(app, Local(app, "Marks show their next moves.", "驚嘆號標示雙蛇下一步。"), 823, 551, 17, INK);
    Text(app, Local(app, "Space delays both snakes.", "空白鍵可拖慢雙蛇。"), 823, 578, 18, INK);
    Text(app, Local(app, "Use pink strips to pull away.", "利用粉紅加速區拉開距離。"), 823, 603, 17, MUTED);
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
    Text(app, Local(app, "Brake pulse", "煞車脈衝"), 812, 372, 25, INK);
    Mono(app, Local(app, "SPACE", "空白鍵"), 991, 380, 16, ICE);
    for (int i = 0; i < MAX_CHARGES; ++i) {
        Rectangle charge = {813 + (float)i * 82, 411, 75, 12};
        Box(charge, 0.7f, i < game->pulse_charges ? ICE : DEEP,
            i < game->pulse_charges ? ICE : EDGE);
    }
    if (game->pulse_left > 0) {
        DrawMeter(813, 443, 240, game->pulse_left / 2.5f, ICE);
    } else {
        Text(app, Local(app, "Refills at 4 cargo or a chain", "每 4 個貨物或完成連鎖可補充"), 813, 432, 17, MUTED);
    }
    Line(813, 462, 1053, 462, 1, EDGE);
    if (app->chain_notice_left > 0) {
        Mono(app, Local(app, "CHAIN COMPLETE", "連鎖完成"), 813, 473, 17, MINT);
        Text(app, Local(app, "Brake charge restored.", "補充 1 次煞車。"), 813, 500, 17, MINT);
    } else {
        Mono(app, TextFormat(Local(app, "CARGO CHAIN %d/%d", "取貨連鎖 %d/%d"), game->chain_count, CHAIN_TARGET),
             813, 473, 17, game->chain_count ? MINT : MUTED);
        Text(app, game->chain_count ? TextFormat(Local(app, "Next pickup in %d moves", "剩 %d 步可完成下次取貨"), game->chain_left) :
             TextFormat(Local(app, "Up to %d moves between pickups", "兩次取貨最多相隔 %d 步"), GameChainWindow(game)),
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

static void DrawRunBanner(const App *app)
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
    if (app->game.gates_open) {
        Text(app, Local(app, "Gate arrow shows the exit heading.", "箭頭顯示傳送出口方向。"),
             333, 97, 16, LILAC);
    }
}

static void DrawRun(const App *app)
{
    const Game *game = &app->game;
    DrawRunBanner(app);
    DrawBoard(app);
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
    if (game->stage == CAMPAIGN_STAGES) {
        Mono(app, Local(app, "SPACE  DELAY VIPERS", "空白鍵 拖慢雙蛇"), 650, 686, 16, ICE);
    } else if (game->exit.x >= 0) {
        Mono(app, Local(app, "EXIT OPEN", "出口已開啟"), 650, 686, 16, AMBER);
    }
    Mono(app, app->muted ? Local(app, "M  SOUND OFF", "M 音效關閉") :
         Local(app, "M  SOUND ON", "M 音效開啟"), 938, 686, 16, MUTED);
}

static void DrawResult(const App *app)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(NIGHT, 0.82f));
    Box((Rectangle){312, 205, 496, 329}, 0.11f, PANEL, EDGE);
    Center(app, app->won ? Local(app, "Outran both Vipers", "成功甩開雙蛇") :
           Local(app, "Signal lost", "訊號中斷"), 244, 49, app->won ? MINT : CORAL);
    Center(app, app->won ? Local(app, "All five stages cleared", "五關全數通過") :
           TextFormat(Local(app, "Stage %d / %d", "第 %d / %d 關"), app->game.stage, CAMPAIGN_STAGES), 318, 23, INK);
    Center(app, app->won ? Local(app, "Start a new relay to play again.", "開始新任務即可再次挑戰。") :
           Local(app, "Press R to retry this stage.", "按 R 重試這一關。"), 363, 17, MUTED);
    Button(app, NEW_RUN, Local(app, "New run", "新任務"), true);
    Button(app, END_SESSION, Local(app, "End session", "結束遊戲"), false);
    Center(app, Local(app, "Enter  setup     /     R  retry     /     Q  end",
                      "Enter 返回設定  /  R 重試  /  Q 結束"), 490, 15, MUTED);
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
