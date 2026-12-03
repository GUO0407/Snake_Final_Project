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

/* Scale one logical layout to fit the window, with equal margins on the spare axis. */
/* [Use of AI] Codex helped keep the same layout usable across window sizes and full-screen mode. */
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

/* Drawing and click tests use the same control bounds. */
/* [Self-authored] The original interface shares control positions between the screen and input handling. */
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
        case CHOOSE_GLINT:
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

static void DisplayText(const App *app, const char *text, float x, float y, float size,
                        float available, Color color)
{
    Font font = app->chinese ? app->chinese_display : app->display;
    if (font.texture.id == GetFontDefault().texture.id) font = TextFont(app);
    float width = MeasureTextEx(font, text, size, size * 0.025f).x;
    if (width > available) size *= available / width;
    float spacing = size * 0.025f;
    DrawTextEx(font, text, (Vector2){x + 2, y + 2}, size, spacing, Fade(BLACK, 0.70f));
    DrawTextEx(font, text, (Vector2){x, y}, size, spacing, color);
}

static void Text(const App *app, const char *text, float x, float y, float size, Color color)
{
    DrawTextEx(TextFont(app), text, (Vector2){x, y}, size, size * 0.019f, color);
}

/* Measure the selected typeface before reducing the text size to fit its field. */
static void FitText(const App *app, const char *text, float x, float y, float size, float available, Color color)
{
    float width = MeasureTextEx(TextFont(app), text, size, size * 0.019f).x;
    if (width > available) size *= available / width;
    Text(app, text, x, y, size, color);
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

static void MetalPanel(const App *app, Rectangle rect, Color outline)
{
    DrawRectangleRec((Rectangle){rect.x + 4, rect.y + 7, rect.width, rect.height}, Fade(BLACK, 0.48f));
    Box(rect, 0.06f, DEEP, outline);
    Rectangle inset = {rect.x + 4, rect.y + 4, rect.width - 8, rect.height - 8};
    ArtSurface(app->ui_art, SURFACE_PANEL, inset, Fade(WHITE, 0.38f));
    Line(rect.x + 11, rect.y + 2, rect.x + rect.width - 11, rect.y + 2, 1, Fade(outline, 0.77f));
    Line(rect.x + 12, rect.y + rect.height - 3, rect.x + rect.width - 12, rect.y + rect.height - 3,
         2, Fade(BLACK, 0.64f));
    for (int side = 0; side < 2; ++side) {
        float x = rect.x + (side ? rect.width - 8 : 8);
        DrawCircleV((Vector2){x, rect.y + 8}, 1.4f, Fade(INK, 0.42f));
    }
}

static void Button(const App *app, Control control, const char *label, bool primary)
{
    Rectangle rect = ViewControl(control);
    bool hover = CheckCollisionPointRec(ViewPointer(GetMousePosition()), rect);
    Color signal = primary ? (hover ? INK : MINT) : (hover ? ICE : (Color){99, 127, 143, 255});
    Box((Rectangle){rect.x, rect.y + 3, rect.width, rect.height}, 0.19f, Fade(BLACK, 0.68f), Fade(BLACK, 0));
    Box(rect, 0.18f, primary ? (Color){22, 65, 59, 255} : DEEP, Fade(signal, hover ? 1.0f : 0.70f));
    Rectangle inset = {rect.x + 4, rect.y + 4, rect.width - 8, rect.height - 8};
    ArtSurface(app->ui_art, SURFACE_BUTTON, inset,
               Fade(primary ? ColorLerp(INK, signal, 0.36f) : INK, primary ? 0.81f : 0.62f));
    Line(rect.x + 8, rect.y + 3, rect.x + rect.width - 8, rect.y + 3, 1, Fade(signal, 0.50f));
    Line(rect.x + 9, rect.y + rect.height - 4, rect.x + rect.width - 9, rect.y + rect.height - 4,
         primary ? 2.1f : 1, Fade(signal, primary ? 0.86f : 0.36f));
    const float size = rect.height < 45 ? 18 : 23;
    const float spacing = size * 0.019f;
    Font font = control == LANGUAGE ? app->chinese_font : TextFont(app);
    float width = MeasureTextEx(font, label, size, spacing).x;
    DrawTextEx(font, label, (Vector2){rect.x + (rect.width - width) / 2,
                                    rect.y + (rect.height - size) / 2 - 1},
               size, spacing, primary ? (Color){233, 255, 240, 255} : INK);
}

static void Diamond(Vector2 center, float size, Color color)
{
    DrawPoly(center, 4, size, 0, color);
}

static void Mark(const App *app, float x, float y)
{
    const float size = 47;
    const Texture2D icon = app->emblem;
    DrawCircleGradient((int)(x + size / 2), (int)(y + size / 2), size * 0.65f,
                       Fade(MINT, 0.27f), Fade(MINT, 0));
    if (IsTextureValid(icon)) {
        DrawTexturePro(icon, (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                       (Rectangle){x, y, size, size}, (Vector2){0, 0}, 0, WHITE);
    }
}

static void Background(const App *app)
{
    Rectangle scene = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, PANEL, NIGHT);
    ArtSurface(app->ui_art, SURFACE_BACKDROP, scene, Fade(WHITE, 0.88f));
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(NIGHT, 0.21f), Fade(NIGHT, 0.62f));
    DrawRectangleRec((Rectangle){0, 0, SCREEN_WIDTH, 90}, Fade(NIGHT, 0.92f));
    ArtSurface(app->ui_art, SURFACE_PANEL, (Rectangle){0, 0, SCREEN_WIDTH, 90}, Fade(WHITE, 0.45f));
    DrawRectangleRec((Rectangle){0, 666, SCREEN_WIDTH, 54}, Fade(NIGHT, 0.94f));
    Line(48, 91, 1072, 91, 1, Fade(ICE, 0.29f));
    Line(48, 667, 1072, 667, 1, Fade(ICE, 0.27f));
    Line(48, 91, 144, 91, 2, Fade(MINT, 0.69f));
}

static void Header(const App *app)
{
    Mark(app, 47, 30);
    DisplayText(app, Local(app, "Hiss & Run", "溜之大吉"), 105, 32, 28, 205, INK);
    Mono(app, Local(app, "CARGO RELAY", "貨運中繼站"), 106, 63, 14, MUTED);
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
             Local(app, "CLASSIC", "經典自撞"), 320, 34, 16, MUTED);
    }
}

static void DimensionField(const App *app, int index, const char *label)
{
    Rectangle rect = ViewControl(index == 0 ? FIELD_WIDTH : FIELD_HEIGHT);
    bool active = index == app->selected;
    Mono(app, label, rect.x, rect.y - 28, 18, MUTED);
    MetalPanel(app, rect, active ? MINT : EDGE);
    Mono(app, app->dimensions[index], rect.x + 16, rect.y + 10, 31, INK);
    if (active && fmodf(app->clock, 1.0f) < 0.55f) {
        float width = MeasureTextEx(MonoFont(app), app->dimensions[index], 31, 0.9f).x;
        Line(rect.x + 19 + width, rect.y + 16, rect.x + 19 + width, rect.y + 42, 1, MINT);
    }
}

static const char *AbilityName(const App *app, Pilot pilot)
{
    const Copy names[] = {{"Brake pulse", "煞車脈衝"}, {"Light phase", "閃光穿行"}, {"Stonebreaker", "破壁重撞"}};
    return Local(app, names[pilot].english, names[pilot].chinese);
}

static void DrawPilotPicker(const App *app)
{
    const struct { Copy name, style, perk; } pilots[] = {
        {{"Jade Lock", "碧鎖"}, {"Space: slow down and delay pursuit", "空白鍵：減速並拖慢雙蛇"},
         {"First warp each stage can restore a charge.", "每關首次傳送可補回 1 格能量。"}},
        {{"Solar Flash", "金曜"}, {"Space: phase through walls", "空白鍵：化身光束，穿透牆壁"},
         {"First wall crossed each stage refills a charge.", "每關首次穿牆可補回 1 格能量。"}},
        {{"Onyx Ram", "破嶽"}, {"Space: smash one wall, then slow down", "空白鍵：撞碎一面牆，隨後減速"},
         {"Cross three matching speed tiles to recharge.", "沿同色速度帶走三格，補回能量。"}}
    };
    MetalPanel(app, (Rectangle){504, 120, 566, 523}, (Color){74, 100, 116, 255});
    DisplayText(app, Local(app, "Choose a pilot", "選擇角色"), 526, 141, 29, 290, INK);
    Text(app, Local(app, "Click or use Left / Right", "點選卡片或按左右鍵"), 847, 149, 16, MUTED);
    Vector2 pointer = ViewPointer(GetMousePosition());
    for (int i = 0; i < PILOT_COUNT; ++i) {
        Pilot pilot = (Pilot)i;
        Rectangle card = ViewControl((Control)(CHOOSE_COIL + i));
        Color color = ArtPilotColor(pilot);
        bool active = app->pilot == pilot;
        bool hover = CheckCollisionPointRec(pointer, card);
        MetalPanel(app, card, active ? color : hover ? Fade(color, 0.69f) : EDGE);
        DrawRectangleGradientH((int)card.x + 5, (int)card.y + 6, 184, (int)card.height - 12,
                               Fade(color, active ? 0.22f : 0.12f), Fade(color, 0));
        Vector2 portrait = {card.x + 68, card.y + 64};
        DrawCircleV(portrait, 47, Fade(color, 0.08f));
        DrawRing(portrait, 39, 40.5f, 0, 360, 40, Fade(color, 0.24f));
        if (active) {
            float angle = fmodf(app->clock * 55, 360);
            DrawRing(portrait, 44, 46, angle, angle + 108, 26, Fade(color, 0.76f));
        }
        ArtPilotHead(app->pilot_art, pilot, EAST, portrait, 29, color);
        DisplayText(app, Local(app, pilots[i].name.english, pilots[i].name.chinese),
                    card.x + 127, card.y + 12, 33, 265, color);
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

/* [Self-authored] The playable interface includes a setup screen for the board, pilot, and basic controls. */
static void DrawSetup(const App *app)
{
    DrawRectangleGradientH(49, 117, 446, 253, Fade(NIGHT, 0.92f), Fade(NIGHT, 0.11f));
    DisplayText(app, Local(app, "HISS & RUN", "溜之大吉"), 60, 183, app->chinese ? 78 : 79, 427,
                (Color){255, 221, 145, 255});
    Line(64, 295, 417, 295, 1, Fade(AMBER, 0.57f));
    Text(app, Local(app, "Grow. Then escape.", "加長蛇身，穿過出口。"), 64, 304, 26, INK);
    Text(app, Local(app, "Bosses enter in Stage 3.", "第 3 關開始會有魔王追擊。"), 64, 341, 21, MUTED);
    DimensionField(app, 0, Local(app, "GRID WIDTH", "地圖寬度"));
    DimensionField(app, 1, Local(app, "GRID LENGTH", "地圖長度"));
    Text(app, app->invalid ? Local(app, app->notice.english, app->notice.chinese) :
         Local(app, "Starting grid: 5-36 per side / Tab to switch", "起始地圖每邊 5-36 格 / Tab 切換"),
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

/* Use the tighter dimension to keep cells square, then center the board in its panel. */
static BoardView MakeBoard(const Game *game, Rectangle panel)
{
    const float rim = 10;
    float size = fminf((panel.width - 2 * rim) / game->width, (panel.height - 2 * rim) / game->height);
    float w = size * (float)game->width;
    float h = size * (float)game->height;
    return (BoardView){{panel.x + (panel.width - w) / 2, panel.y + (panel.height - h) / 2, w, h}, size};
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
    Booster booster = GameTileBooster(tile);
    if (tile == ROCK) {
        ArtRock(app->arena_art, center, size, app->clock + x * 0.29f + y * 0.41f);
    } else if (booster != BOOST_NONE) {
        ArtBoosterPickup(app->prop_art, booster, center, size * 1.16f, app->clock);
    } else if (tile == CARGO) {
        ArtCargo(app->prop_art, center, size, app->clock);
    } else if (tile == GATE) {
        ArtGate(app->prop_art, center, size, app->clock);
    } else if (tile == SLOW_ZONE || tile == FAST_ZONE) {
        ArtZone(app->arena_art, center, size, tile, app->clock + x * 0.08f + y * 0.09f);
    }
}

/* Draw between the previous and current cells, but snap across a portal jump. */
/* [Use of AI] Codex helped smooth movement across the full step interval. */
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

static bool AdjacentBodyPoint(Vector2 a, Vector2 b, float cell)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    float distance_squared = dx * dx + dy * dy;
    return distance_squared > 0.01f && distance_squared <= cell * cell * 2.25f;
}

static Vector2 Between(Vector2 a, Vector2 b, float amount)
{
    return (Vector2){a.x + (b.x - a.x) * amount, a.y + (b.y - a.y) * amount};
}

static void DrawBodyPiece(const App *app, SerpentSkin skin, float cell, Vector2 rear, Vector2 center,
                          Vector2 front, float rear_width, float front_width, bool neck, Color tint)
{
    /* Two halves meet at the midpoint of each valid link, leaving a gap at portals. */
    bool has_rear = AdjacentBodyPoint(center, rear, cell);
    bool has_front = AdjacentBodyPoint(center, front, cell);
    if (!has_rear && !has_front) return;
    Vector2 start = has_rear ? Between(center, rear, 0.5f) : Between(center, front, -0.32f);
    Vector2 end = has_front ? Between(center, front, neck ? 1.0f : 0.5f) : Between(center, rear, -0.29f);
    ArtSerpentSection(app->serpent_art, skin, start, center, end,
                      has_rear ? rear_width : rear_width * 0.18f,
                      has_front ? front_width : front_width * 0.36f, tint);
}

/* Draw from tail to head so the head and its effects sit on top of the body. */
static void DrawSnake(const App *app, BoardView board)
{
    const Game *game = &app->game;
    Color tip = ArtPilotColor(game->pilot);
    bool active = game->pulse_left > 0;
    Color effect = active ? (game->pilot == PILOT_COIL ? ICE : tip) : AMBER;
    bool boosted = active || game->speed_left > 0;
    if (boosted) tip = ColorLerp(tip, effect, 0.34f);
    float radius = board.cell * 0.30f;
    bool light = active && game->pilot == PILOT_GLINT;
    Vector2 rear = DrawPosition(app, board, game->length - 1);
    Vector2 next = rear;
    const Color shade = {127, 149, 161, 255};
    for (int i = game->length - 1; i > 0; --i) {
        Vector2 front = DrawPosition(app, board, i - 1);
        float age = (float)i / game->length;
        float rear_width = board.cell * (0.72f - 0.22f * (i + 0.5f) / game->length);
        float front_width = board.cell * (0.72f - 0.22f * (i - 0.5f) / game->length);
        Color tint = ColorLerp(WHITE, shade, age * 0.42f);
        if (active) tint = ColorLerp(tint, effect, light ? 0.48f : 0.25f);
        DrawBodyPiece(app, (SerpentSkin)game->pilot, board.cell, rear, next, front,
                      rear_width, front_width, i == 1, tint);
        rear = next;
        next = front;
    }
    if (active) {
        float elapsed = GameAbilityDuration(game->pilot) - game->pulse_left;
        ArtPilotAbility(game->pilot, next, game->direction, board.cell, elapsed);
    } else if (game->recoil_left > 0) {
        DrawRing(next, radius * 1.25f, radius * 1.36f, 0, 360, 20, Fade(LILAC, 0.71f));
    } else if (boosted) {
        DrawRing(next, radius * 1.21f, radius * 1.31f, 0, 360, 24, Fade(effect, 0.68f));
    }
    ArtPilotHead(app->pilot_art, game->pilot, game->direction, next, radius, tip);
}

static Color BossAccent(int index)
{
    return index == 0 ? (Color){242, 116, 109, 255} : (Color){89, 202, 255, 255};
}

/* Reuse the step fraction for boss movement so it stays in sync with the player. */
/* [Use of AI] The later Viper art pass draws all six segments with textured curves and lit heads. */
static void DrawBoss(const App *app, BoardView board, int index)
{
    const Boss *boss = &app->game.bosses[index];
    const Color trim = BossAccent(index);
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
    const SerpentSkin skin = index == BOSS_IRON ? SKIN_MAGMA : SKIN_FROST;
    const Color scales = index == BOSS_IRON ? (Color){220, 172, 153, 255} : (Color){174, 206, 235, 255};
    const float taper = 0.42f / (BOSS_LENGTH - 1);
    for (int i = BOSS_LENGTH - 1; i > 0; --i) {
        Vector2 rear = i + 1 < BOSS_LENGTH ? parts[i + 1] : parts[i];
        float front_width = i == 1 ? 0.56f : (0.90f - (i - 0.5f) * taper);
        DrawBodyPiece(app, skin, size, rear, parts[i], parts[i - 1],
                      size * (0.90f - (i + 0.5f) * taper), size * front_width, i == 1, scales);
    }
    const BossAttack *attack = &app->game.attacks[index];
    Direction facing = index == BOSS_IRON && attack->windup > 0 ? attack->direction : boss->direction;
    ArtBossHead(app->boss_art, index, facing, parts[0], size * 0.39f, trim, app->clock);
}

static Color FlashColor(Flash flash)
{
    switch (flash) {
        case FLASH_IMPACT: return CORAL;
        case FLASH_PULSE: return ICE;
        case FLASH_LIGHT: return (Color){255, 223, 120, 255};
        case FLASH_BREAK: return (Color){197, 170, 235, 255};
        case FLASH_SPEED: return ArtBoosterColor(BOOST_SPEED);
        case FLASH_TRIM: return ArtBoosterColor(BOOST_SHRINK);
        case FLASH_LIFE: return ArtBoosterColor(BOOST_LIFE);
        case FLASH_RAM: return LILAC;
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

/* Prefer the next queued route, then briefly show the last successful crossing. */
/* [Self-authored] The extended warp preview uses two queued turns and keeps the last route visible briefly after crossing. */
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

/* [Self-authored] The pilot and warp update pairs both gate highlights with a visible exit heading. */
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
    DrawRing(entry, size * 0.54f, size * 0.59f, 0, 360, 28, Fade(LILAC, 0.86f));
    DrawRing(exit, size * 0.53f, size * 0.61f, 0, 360, 28, Fade(signal, 0.9f));
    const Vector2 forward[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Vector2 heading = forward[arrow->direction];
    Vector2 marker = {exit.x + heading.x * size * 0.19f, exit.y + heading.y * size * 0.19f};
    ArtGateArrow(marker, size * 0.90f, arrow->direction, arrow->blocked);
}

/* Expand the effect from the caster using step progress, so it freezes on pause. */
/* [Use of AI] Codex helped add the spreading Ice Age field and its warning. */
static void DrawIceAge(const App *app, BoardView board, const Ultimate *ice)
{
    const Color cold = {138, 223, 255, 255}, frost = {219, 247, 255, 255};
    bool frozen = ice->life > 0;
    float windup = (3 - ice->windup + app->phase) / 3;
    float age = ICE_AGE_STEPS - ice->life + app->phase;
    float strength = frozen ? fminf(1, (ice->life + 1 - app->phase) / 2.2f) : 0.42f * windup;
    float diagonal = hypotf(board.rect.width, board.rect.height);
    float reach = diagonal * (frozen ? fminf(1.13f, (age + 0.2f) / 1.8f) : windup * 0.22f);
    float clock = app->clock;
    Vector2 source = CenterCell(board, ice->source);
    if (frozen && IsTextureValid(app->glacial_art)) {
        const Texture2D texture = app->glacial_art;
        for (int y = 0; y < 7; ++y) {
            for (int x = 0; x < 10; ++x) {
                Rectangle patch = {board.rect.x + board.rect.width * x / 10,
                                   board.rect.y + board.rect.height * y / 7,
                                   board.rect.width / 10 + 0.15f, board.rect.height / 7 + 0.15f};
                Vector2 center = {patch.x + patch.width / 2, patch.y + patch.height / 2};
                float distance = hypotf(center.x - source.x, center.y - source.y);
                float frozen_alpha = fmaxf(0, fminf(1, (reach + 48 - distance) / 115));
                if (frozen_alpha <= 0) continue;
                Rectangle sample = {texture.width * x / 10.0f, texture.height * y / 7.0f,
                                    texture.width / 10.0f, texture.height / 7.0f};
                DrawTexturePro(texture, sample, patch, (Vector2){0, 0}, 0,
                               Fade(WHITE, frozen_alpha * strength * 0.65f));
            }
        }
    }
    DrawRectangleRec(board.rect, Fade(cold, strength * 0.13f));
    if (!frozen || age < 2.5f) {
        DrawCircleGradient((int)source.x, (int)source.y, board.cell * (1.6f + 0.6f * windup),
                           Fade(frost, strength * 0.84f), Fade(cold, 0));
        for (int i = 0; i < 17; ++i) {
            float offset = i * 21.18f + i * sinf(clock * 2.1f);
            float arc = fmaxf(0, reach - (i % 4) * 10);
            DrawRing(source, arc, arc + 1.5f + i % 3, offset, offset + 10 + i % 9, 9,
                     Fade(i % 3 ? cold : frost, (frozen ? 0.79f : 0.55f) * strength));
        }
    }
    for (int i = 0; i < 55; ++i) {
        float x = fmodf((float)(i * 173) + clock * (30 + i % 5 * 9), board.rect.width);
        float y = fmodf((float)(i * 59) + clock * (13 + i % 4 * 4), board.rect.height);
        Vector2 point = {board.rect.x + x, board.rect.y + y};
        float glint = (0.42f + 0.40f * sinf(clock * 8.3f + i)) * strength;
        if (i % 8 == 0) {
            DrawCircleGradient((int)point.x, (int)point.y, 26 + i % 5 * 6, Fade(frost, glint * 0.20f), Fade(cold, 0));
        } else {
            DrawLineEx(point, (Vector2){point.x + 2 + i % 7, point.y + 2}, i % 3 ? 0.9f : 1.6f, Fade(frost, glint));
        }
    }
    if (!frozen) return;
    for (int y = 0; y < app->game.height; ++y) {
        for (int x = 0; x < app->game.width; ++x) {
            if ((x * 19 + y * 37) % 21 != 0 || app->game.map[y][x] != FLOOR) continue;
            Vector2 center = CenterCell(board, (Cell){x, y});
            float distance = hypotf(center.x - source.x, center.y - source.y);
            if (distance > reach) continue;
            float fade = fminf(1, (reach - distance) / fmaxf(1, board.cell));
            float size = board.cell * (0.71f + (x + y) % 3 * 0.09f);
            ArtElement(app->elemental_art, ELEMENT_CRYSTAL, center, size, Fade(WHITE, 0.57f * fade * strength));
        }
    }
}

/* Use the same tile check as collisions to place the visible meteor hazards. */
/* [Use of AI] Codex helped add the meteor preview and animated landing zones. */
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

/* [Use of AI] The booster preview update added a reveal for the item picked up on the board. */
static void DrawBoosterReveal(const App *app, BoardView board)
{
    if (app->booster_left <= 0) return;
    Vector2 origin = CenterCell(board, app->booster_cell);
    Booster booster = app->booster_feedback;
    Color color = ArtBoosterColor(booster);
    float time = 1.55f - app->booster_left;
    float alpha = fminf(1, app->booster_left / 0.38f);
    float radius = board.cell * (0.52f + 0.9f * time);
    if (booster == BOOST_SHRINK) {
        for (int i = 0; i < 4; ++i) {
            float angle = 0.7854f + i * 1.5708f;
            float reach = fmaxf(0.32f, 1.29f - time) * board.cell;
            Vector2 point = {origin.x + cosf(angle) * reach, origin.y + sinf(angle) * reach};
            DrawLineEx(point, (Vector2){origin.x + (point.x-origin.x) * 0.51f, origin.y + (point.y-origin.y) * 0.51f},
                       2.5f, Fade(color, alpha));
            DrawPoly(point, 4, fmaxf(2.5f, board.cell * 0.10f), 45, Fade(WHITE, alpha));
        }
    } else if (booster == BOOST_LIFE) {
        float wave = 0.82f + 0.11f * sinf(time * 11);
        DrawPolyLinesEx(origin, 6, radius * wave, 30, 2.4f, Fade(color, alpha));
        DrawPolyLinesEx(origin, 6, radius * (wave + 0.14f), 30, 1.1f, Fade(WHITE, alpha * 0.50f));
    } else {
        for (int i = 0; i < 3; ++i) {
            float angle = time * 125 + i * 120;
            DrawRing(origin, radius, radius + 2.5f, angle, angle + 43, 12, Fade(color, alpha));
        }
    }
    Vector2 emblem = {origin.x, origin.y - board.cell * (0.45f + time * 0.38f)};
    emblem.y = fmaxf(board.rect.y + board.cell * 0.45f, emblem.y);
    ArtBooster(app->prop_art, booster, emblem, fmaxf(29, board.cell * 0.96f), app->clock, alpha);
}

/* Clip board effects to the panel so they cannot cover the HUD or footer. */
/* [Self-authored] The campaign view draws playable cargo stages and the chase hatch on the board. */
static void DrawBoard(const App *app, const GateArrow *route)
{
    const Game *game = &app->game;
    Rectangle panel = {16, 99, 878, 566};
    BoardView board = MakeBoard(game, panel);
    MetalPanel(app, panel, (Color){73, 99, 112, 255});
    Camera2D camera = FitCamera();
    Vector2 origin = GetWorldToScreen2D((Vector2){panel.x + 2, panel.y + 2}, camera);
    BeginScissorMode((int)origin.x, (int)origin.y,
                     (int)((panel.width - 4) * camera.zoom), (int)((panel.height - 4) * camera.zoom));
    ArtArenaFloor(app->arena_art, board.rect, board.cell, game->stage == CAMPAIGN_STAGES);
    if (GameHasBoss(game, BOSS_FROST)) {
        const Ultimate *ice = &game->ultimates[BOSS_FROST];
        if (ice->windup > 0 || ice->life > 0) DrawIceAge(app, board, ice);
    }
    Color grid = Fade((Color){149, 177, 197, 255}, 0.12f);
    for (int x = 1; x < game->width; ++x) {
        float grid_x = board.rect.x + x * board.cell;
        Line(grid_x, board.rect.y, grid_x, board.rect.y + board.rect.height, 0.8f, grid);
    }
    for (int y = 1; y < game->height; ++y) {
        float grid_y = board.rect.y + y * board.cell;
        Line(board.rect.x, grid_y, board.rect.x + board.rect.width, grid_y, 0.8f, grid);
    }
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) {
            Tile tile = game->map[y][x];
            if (tile != FLOOR) DrawTile(app, board, x, y, tile);
        }
    }
    if (game->exit.x >= 0) {
        ArtExitDoor(app->ui_art, CenterCell(board, game->exit), board.cell * 1.08f, app->clock, GameExitOpen(game));
    }
    if (game->stage >= FROST_STAGE) {
        const Ultimate *magma = &game->ultimates[BOSS_IRON];
        if (magma->windup > 0 || magma->life > 0) DrawMeteorVolcano(app, board, magma);
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (!GameHasBoss(game, i)) continue;
            const BossAttack *attack = &game->attacks[i];
            if (attack->windup == 0 && attack->life == 0) continue;
            for (int j = 0; j < attack->count; ++j) {
                ArtBossAttack(app->elemental_art, CenterCell(board, attack->cells[j]), board.cell, app->clock,
                              i == BOSS_FROST, attack->windup > 0);
            }
        }
        /* [Self-authored] The chase design exposes each pursuer's next tile as a warning. */
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (!GameHasBoss(game, i)) continue;
            Cell next = game->bosses[i].next;
            if (!game->ended && next.x >= 0) {
                ArtBossWarning(CenterCell(board, next), board.cell, app->clock, BossAccent(i));
            }
        }
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (GameHasBoss(game, i)) DrawBoss(app, board, i);
        }
    }
    DrawSnake(app, board);
    if (app->wall_feedback_left > 0) {
        ArtWallFeedback(CenterCell(board, app->wall_feedback_cell), app->wall_heading, board.cell,
                        1 - app->wall_feedback_left / 0.72f, app->wall_feedback == WALL_BROKEN);
    }
    DrawBoosterReveal(app, board);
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

/* [Self-authored] Distinct movement cues made it possible to track both Vipers in the expanded finale. */
static Booster VisibleBooster(const Game *game)
{
    for (int i = 0; i < game->food_count; ++i) {
        Cell cell = game->food[i];
        Booster booster = GameTileBooster(game->map[cell.y][cell.x]);
        if (booster != BOOST_NONE) return booster;
    }
    return BOOST_NONE;
}

static void DrawBossSidebar(const App *app, float x, float width)
{
    const Game *game = &app->game;
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        const Boss *boss = &game->bosses[i];
        float y = game->stage == CAMPAIGN_STAGES ? 246 + i * 72 : 265;
        Color accent = BossAccent(i);
        ArtBossHead(app->boss_art, i, WEST, (Vector2){x + 20, y + 10}, 20, accent, app->clock);
        DisplayText(app, i == BOSS_IRON ? Local(app, "Magma Tyrant", "熔獄") :
                    Local(app, "Glacier Wraith", "霜魘"), x + 54, y - 8, 21, width - 54, INK);
        const BossAttack *attack = &game->attacks[i];
        const char *status = boss->next.x < 0 ? Local(app, "HOLDING", "暫停追擊") :
                             boss->turning_back ? Local(app, "TURNING BACK", "換向中") :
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
        FitText(app, status, x + 54, y + 16, 14, width - 54, signal);
    }
    Line(x, 378, x + width, 378, 1, EDGE);
    Mono(app, TextFormat(Local(app, "SHIELDS %02d", "護盾 %02d"), game->lives), x, 398, 14, MINT);
    Color energy = ArtPilotColor(game->pilot);
    Mono(app, TextFormat(Local(app, "ENERGY %d", "能量 %d"), game->pulse_charges), x + width / 2, 398, 15, energy);
    if (game->pulse_left > 0) DrawMeter(x, 428, width, game->pulse_left / GameAbilityDuration(game->pilot), energy);
    else if (game->recoil_left > 0) DrawMeter(x, 428, width, game->recoil_left / 1.6f, LILAC);

    bool open = GameExitOpen(game);
    float inner = x + 10, available = width - 20;
    Box((Rectangle){x, 450, width, 194}, 0.15f, DEEP, EDGE);
    ArtExitDoor(app->ui_art, (Vector2){x + 24, 474}, 23, app->clock, open);
    FitText(app, open ? Local(app, "Exit unlocked", "出口已開啟") : Local(app, "Exit locked", "出口鎖定"),
            x + 43, 464, 19, width - 53, open ? AMBER : MUTED);
    if (open) {
        FitText(app, Local(app, "Enter the gold door.", "穿過金色終點門。"),
                inner, 497, 17, available, AMBER);
    } else {
        Mono(app, TextFormat(Local(app, "LENGTH %d / %d", "蛇身長度 %d / %d"), game->length, game->goal),
             inner, 497, 17, INK);
    }
    DrawMeter(inner, 524, available, open ? 1 : (float)game->length / game->goal, open ? AMBER : MINT);
    Booster badge = app->booster_left > 0 ? app->booster_feedback : BOOST_NONE;
    if (badge == BOOST_NONE) badge = VisibleBooster(game);
    if (badge != BOOST_NONE) {
        BoosterCopy copy = BoosterText(badge);
        FitText(app, Local(app, copy.name.english, copy.name.chinese), inner, 541, 16,
                available - 27, ArtBoosterColor(badge));
        ArtBooster(app->prop_art, badge, (Vector2){inner + available - 11, 550}, 22, app->clock, 1);
    } else if (!open) {
        FitText(app, Local(app, "Collect cargo to grow.", "取貨可加長蛇身。"), inner, 541, 16, available, INK);
    }
    FitText(app, Local(app, "Marks show the next move.", "驚嘆號標示下一步。"),
            inner, 570, 16, available, MUTED);
    FitText(app, TextFormat(Local(app, "Space: %s", "空白鍵：%s"), AbilityName(app, game->pilot)),
            inner, 599, 17, available, energy);
    FitText(app, Local(app, "Viper contact is fatal.", "撞上魔王，遊戲結束。"),
            inner, 623, 16, available, CORAL);
}

/* [Use of AI] The visibility pass compacted the HUD to leave more space for the board. */
static void DrawSidebar(const App *app)
{
    const Game *game = &app->game;
    Color accent = StageColor(game->stage);
    const Rectangle panel = {904, 99, 200, 566};
    const float x = panel.x + 13, width = panel.width - 26;
    MetalPanel(app, panel, (Color){74, 100, 116, 255});
    Mono(app, TextFormat(Local(app, "STAGE  %d / %d", "第 %d / %d 關"), game->stage, CAMPAIGN_STAGES),
         x, 119, 16, accent);
    DisplayText(app, StageName(app), x, 143, 29, width, INK);
    const float stage_step = (width + 4) / CAMPAIGN_STAGES;
    for (int i = 0; i < CAMPAIGN_STAGES; ++i) {
        DrawMeter(x + i * stage_step, 184, stage_step - 4, 1, i < game->stage ? StageColor(i + 1) : EDGE);
    }
    Line(x, 205, x + width, 205, 1, EDGE);
    if (game->stage >= FROST_STAGE) {
        DrawBossSidebar(app, x, width);
        return;
    }
    Mono(app, Local(app, "SNAKE LENGTH", "蛇身長度"), x, 222, 16, MUTED);
    Mono(app, TextFormat("%02d", game->length), x, 240, 42, INK);
    Mono(app, TextFormat("/ %02d", game->goal), x + 60, 256, 21, MUTED);
    DrawMeter(x, 290, width, GameExitOpen(game) ? 1 : (float)game->length / game->goal, accent);
    Mono(app, TextFormat(Local(app, "CARGO %02d", "貨物 %02d"), game->delivered), x, 307, 15, MUTED);
    Mono(app, TextFormat(Local(app, "SHIELDS %02d", "護盾 %02d"), game->lives),
         x + width / 2, 307, 15, game->lives ? MINT : MUTED);
    Line(x, 335, x + width, 335, 1, EDGE);
    Color energy = ArtPilotColor(game->pilot);
    FitText(app, AbilityName(app, game->pilot), x, 350, 22, width - 55, INK);
    Mono(app, Local(app, "SPACE", "空白鍵"), x + width - 50, 356, 15, energy);
    const float charge_step = (width + 6) / MAX_CHARGES;
    for (int i = 0; i < MAX_CHARGES; ++i) {
        Rectangle charge = {x + i * charge_step, 389, charge_step - 6, 10};
        Box(charge, 0.7f, i < game->pulse_charges ? energy : DEEP,
            i < game->pulse_charges ? energy : EDGE);
    }
    if (game->pulse_left > 0) {
        DrawMeter(x, 419, width, game->pulse_left / GameAbilityDuration(game->pilot), energy);
    } else if (game->recoil_left > 0) {
        Mono(app, Local(app, "RECOIL", "破牆減速"), x, 409, 15, LILAC);
        DrawMeter(x + 73, 419, width - 73, game->recoil_left / 1.6f, LILAC);
    } else if (game->pilot == PILOT_AEGIS && game->terrain_steps > 0) {
        Text(app, TextFormat(Local(app, "Terrain charge  %d / %d", "地形蓄能  %d / %d"),
                             game->terrain_steps, TERRAIN_CHARGE_STEPS), x, 410, 16, energy);
    } else {
        FitText(app, Local(app, "Refills at 4 cargo or a chain", "每 4 個貨物或完成連鎖可補充"),
                x, 410, 16, width, MUTED);
    }
    Line(x, 444, x + width, 444, 1, EDGE);
    if (app->chain_notice_left > 0) {
        Mono(app, Local(app, "CHAIN COMPLETE", "連鎖完成"), x, 458, 16, MINT);
        Text(app, Local(app, "Ability charge restored.", "補回 1 格技能能量。"), x, 483, 16, MINT);
    } else {
        Mono(app, TextFormat(Local(app, "CARGO CHAIN %d/%d", "取貨連鎖 %d/%d"), game->chain_count, CHAIN_TARGET),
             x, 458, 16, game->chain_count ? MINT : MUTED);
        FitText(app, game->chain_count ? TextFormat(Local(app, "Next pickup in %d moves", "剩 %d 步可完成下次取貨"),
                                                   game->chain_left) :
                TextFormat(Local(app, "Up to %d moves between pickups", "兩次取貨最多相隔 %d 步"), CHAIN_WINDOW),
                x, 483, 16, width, MUTED);
    }

    Box((Rectangle){x, 520, width, 126}, 0.15f, DEEP, EDGE);
    const float inner = x + 9, inner_width = width - 18;
    const char *title = game->gates_open ? Local(app, "Relay gates", "傳送門") :
                        Local(app, "Charged cargo", "充能貨物");
    const char *detail = game->gates_open ? Local(app, "Purple vortices are shortcuts.", "紫色漩渦可用來抄近路。") :
                         Local(app, "Collect cargo to grow.", "取貨可加長蛇身。");
    Booster badge = BOOST_NONE;
    if (app->booster_left > 0) {
        badge = app->booster_feedback;
    } else if (game->exit.x >= 0) {
        title = Local(app, "Exit unlocked", "出口已開啟");
        detail = Local(app, "Enter the gold door.", "走進金色出口前往下一關。");
    } else if (app->notice_left > 0) {
        title = Local(app, app->notice.english, app->notice.chinese);
        detail = Local(app, app->detail.english, app->detail.chinese);
    } else {
        badge = VisibleBooster(game);
    }
    if (badge != BOOST_NONE) {
        BoosterCopy copy = BoosterText(badge);
        title = Local(app, copy.name.english, copy.name.chinese);
        detail = Local(app, copy.detail.english, copy.detail.chinese);
        ArtBooster(app->prop_art, badge, (Vector2){inner + inner_width - 13, 545}, 27, app->clock, 1);
    }
    FitText(app, title, inner, 535, 21, inner_width - (badge != BOOST_NONE ? 31 : 0),
            badge != BOOST_NONE ? ArtBoosterColor(badge) : INK);
    FitText(app, detail, inner, 567, 16, inner_width, MUTED);
    if (game->speed_left > 0) {
        Mono(app, TextFormat(Local(app, "SPEED  %.1fs", "加速 %.1f 秒"), game->speed_left), inner, 601, 16, AMBER);
        DrawMeter(inner, 624, inner_width, game->speed_left / 5, AMBER);
    } else {
        Tile zone = GamePaceTile(game);
        if (zone == SLOW_ZONE || zone == FAST_ZONE) {
            Mono(app, zone == SLOW_ZONE ? Local(app, "ON SLOW TILES", "目前位於緩速區") :
                 Local(app, "ON FAST TILES", "目前位於加速區"), inner, 606, 16, ArtZoneColor(zone));
        }
    }
}

static void DrawRunBanner(const App *app, const GateArrow *route)
{
    const Game *game = &app->game;
    if (ShowingCountdown(app)) {
        const char *title = app->recovery ? Local(app, "Shield used", "已消耗護盾") : StageName(app);
        int seconds = (int)ceilf(app->ready_time);
        FitText(app, TextFormat(Local(app, "%s / Starts in %d", "%s / %d 秒後開始"), title, seconds),
                320, 60, 17, 260, StageColor(game->stage));
        return;
    }
    if (route) {
        const Copy headings[] = {{"UP / W", "向上 / W"}, {"RIGHT / D", "向右 / D"},
                                 {"DOWN / S", "向下 / S"}, {"LEFT / A", "向左 / A"}};
        Copy heading = headings[route->direction];
        const char *label = route->blocked ? Local(app, "WARP EXIT BLOCKED", "傳送出口受阻") :
                            TextFormat(Local(app, "WARP EXIT  %s", "傳送出口  %s"), Local(app, heading.english, heading.chinese));
        FitText(app, label, 320, 60, 17, 260, route->blocked ? CORAL : AMBER);
        return;
    }
    if (game->stage >= 2) {
        DrawCircle(324, 68, 4, ArtZoneColor(SLOW_ZONE));
        Text(app, Local(app, "Slow zone", "緩速區"), 336, 60, 16, ArtZoneColor(SLOW_ZONE));
    }
    if (game->stage >= 3) {
        DrawCircle(442, 68, 4, ArtZoneColor(FAST_ZONE));
        Text(app, Local(app, "Fast zone", "加速區"), 454, 60, 16, ArtZoneColor(FAST_ZONE));
    }
}

/* Keep the same board in view during pause and put the controls below it. */
static void DrawRun(const App *app)
{
    const Game *game = &app->game;
    GateArrow arrow;
    const GateArrow *route = VisibleGateRoute(app, &arrow) ? &arrow : NULL;
    DrawRunBanner(app, route);
    DrawBoard(app, route);
    DrawSidebar(app);
    /* [Use of AI] Codex helped move pause controls to the footer so the board stays visible. */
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
    if (GameExitOpen(game)) {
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
    MetalPanel(app, (Rectangle){312, 205, 496, 349}, (Color){115, 140, 157, 255});
    Center(app, app->won ? Local(app, "Outran both Vipers", "成功甩開雙蛇") :
           Local(app, "Signal lost", "訊號中斷"), 244, 49, app->won ? MINT : CORAL);
    Center(app, app->won ? Local(app, "All five stages cleared", "五關全數通過") :
           TextFormat(Local(app, "Stage %d / %d", "第 %d / %d 關"), app->game.stage, CAMPAIGN_STAGES), 318, 23, INK);
    const char *detail = app->won ? Local(app, "The rematch generates a fresh arena.", "再戰會重新生成整張地圖。") :
                         app->game.last_impact == IMPACT_BOSS ?
                         Local(app, "Viper collision. Press R to retry.", "撞上魔王。按 R 重試當關。") :
                         Local(app, "Retry this stage with a fresh map.", "重新生成地圖，再試這一關。");
    Center(app, detail, 353, 17, MUTED);
    Button(app, RETRY_RESULT, app->won ? Local(app, "Rematch the Vipers / R", "再戰雙蛇 / R") :
           Local(app, "Retry stage / R", "重試當關 / R"), true);
    Button(app, NEW_RUN, Local(app, "New run", "新任務"), false);
    Button(app, END_SESSION, Local(app, "End session", "結束遊戲"), false);
    Center(app, Local(app, "Enter  setup     /     Q  end", "Enter 返回設定  /  Q 結束"), 524, 15, MUTED);
}

/* Choose layout and overlays from the current screen without advancing the game state. */
void ViewDraw(const App *app)
{
    BeginDrawing();
    ClearBackground(NIGHT);
    BeginMode2D(FitCamera());
    Background(app);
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
