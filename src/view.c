#include "app.h"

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
#ifdef __EMSCRIPTEN__
        case AUDIO:         return (Rectangle){936, 34, 134, 42};
#else
        case AUDIO:         return (Rectangle){744, 34, 134, 42};
#endif
        case FULL_SCREEN:   return (Rectangle){892, 34, 178, 42};
        case RESUME:        return (Rectangle){382, 369, 356, 51};
        case BACK_TO_SETUP: return (Rectangle){382, 431, 356, 51};
        case NEW_RUN:       return (Rectangle){353, 421, 203, 50};
        case END_SESSION:   return (Rectangle){568, 421, 199, 50};
        case REOPEN:        return (Rectangle){386, 379, 348, 53};
    }
    return (Rectangle){0};
}

static void Text(const App *app, const char *text, float x, float y, float size, Color color)
{
    DrawTextEx(app->sans, text, (Vector2){x, y}, size, size * 0.019f, color);
}

static void Mono(const App *app, const char *text, float x, float y, float size, Color color)
{
    DrawTextEx(app->mono, text, (Vector2){x, y}, size, 0.9f, color);
}

static void Center(const App *app, const char *text, float y, float size, Color color)
{
    float width = MeasureTextEx(app->sans, text, size, size * 0.019f).x;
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
    float width = MeasureTextEx(app->sans, label, size, size * 0.019f).x;
    Text(app, label, rect.x + (rect.width - width) * 0.5f,
         rect.y + (rect.height - size) * 0.5f - 1, size, primary ? NIGHT : INK);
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
    Text(app, "Signal Coil", 98, 33, 26, INK);
    Mono(app, "CARGO RELAY", 99, 62, 14, MUTED);
#ifndef __EMSCRIPTEN__
    Button(app, FULL_SCREEN, IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) ?
           "Exit full screen (F)" : "Full screen (F)", false);
#endif
    if (app->screen == SETUP) {
        Button(app, AUDIO, app->muted ? "Sound off" : "Sound on", false);
    } else if (app->screen != CLOSED) {
        Mono(app, TextFormat("BEST CARGO %02d", app->best), 714, 48, 18, MINT);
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
        float width = MeasureTextEx(app->mono, app->dimensions[index], 31, 0.9f).x;
        Line(rect.x + 19 + width, rect.y + 16, rect.x + 19 + width, rect.y + 42, 1, MINT);
    }
}

static void SetupArt(const App *app)
{
    Rectangle frame = {504, 120, 566, 523};
    Box(frame, 0.055f, DEEP, EDGE);
    Mono(app, "RELAY FIELD", 528, 141, 13, MINT);
    Mono(app, "SIGNAL LIVE", 936, 141, 12, MUTED);
    DrawCircle(922, 148, 3, MINT);
    Rectangle field = {528, 174, 518, 382};
    DrawRectangleGradientV((int)field.x, (int)field.y, (int)field.width,
                           (int)field.height, (Color){23, 49, 53, 255}, NIGHT);
    for (int y = 0; y < 11; ++y) {
        for (int x = 0; x < 15; ++x) {
            Vector2 dot = {field.x + 14 + x * 35, field.y + 15 + y * 35};
            DrawCircleV(dot, 1.15f, Fade(MINT, 0.24f));
        }
    }
    DrawRectangleLinesEx(field, 1, EDGE);
    const Vector2 route[] = {
        {590, 477}, {670, 477}, {670, 400}, {753, 400}, {753, 454},
        {841, 454}, {841, 322}, {927, 322}, {927, 260}, {977, 260}
    };
    for (size_t i = 1; i < sizeof route / sizeof route[0]; ++i) {
        Color shade = ColorLerp((Color){30, 114, 104, 255}, MINT, (float)i / 9);
        DrawLineEx(route[i - 1], route[i], 47, Fade(MINT, 0.075f));
        DrawCircleV(route[i - 1], 23, Fade(MINT, 0.075f));
        DrawCircleV(route[i - 1], 11, shade);
        DrawLineEx(route[i - 1], route[i], 21, shade);
    }
    DrawCircleV(route[9], 15, MINT);
    DrawCircleV((Vector2){982, 255}, 2.8f, NIGHT);
    DrawCircleV((Vector2){982, 265}, 2.8f, NIGHT);
    float halo = 18 + 4 * sinf(app->clock * 3.7f);
    DrawCircleLines(976, 407, halo, Fade(AMBER, 0.55f));
    Diamond((Vector2){976, 407}, 10, AMBER);
    Diamond((Vector2){976, 407}, 3.5f, DEEP);
    const Vector2 wrecks[] = {{609, 299}, {691, 258}, {798, 342}, {912, 502}};
    for (size_t i = 0; i < sizeof wrecks / sizeof wrecks[0]; ++i) {
        Box((Rectangle){wrecks[i].x - 11, wrecks[i].y - 11, 22, 22}, 0.2f, EDGE, MUTED);
        Line(wrecks[i].x - 6, wrecks[i].y + 6, wrecks[i].x + 6, wrecks[i].y - 6, 1, MUTED);
    }
    Line(528, 576, 1046, 576, 1, EDGE);
    Mono(app, "01  APPROACH", 529, 598, 13, MINT);
    Mono(app, "02  TRANSFER", 700, 598, 13, MUTED);
    Mono(app, "03  UPLINK", 876, 598, 13, MUTED);
}

static void DrawSetup(const App *app)
{
    Text(app, "Signal", 60, 117, 88, INK);
    Text(app, "Coil", 60, 200, 88, MINT);
    Text(app, "Thread the debris field.", 64, 304, 26, INK);
    Text(app, "Link deliveries and find shortcuts.", 64, 341, 21, MUTED);
    DimensionField(app, 0, "GRID WIDTH");
    DimensionField(app, 1, "GRID LENGTH");
    Text(app, app->invalid ? app->notice : "5-36 cells per side / Tab to switch",
         64, 502, 18, app->invalid ? CORAL : MUTED);
    Button(app, LAUNCH, "Launch run", true);
    Mono(app, "ENTER  LAUNCH", 65, 607, 16, MINT);
    Mono(app, "WASD / ARROWS", 230, 607, 16, MUTED);
    SetupArt(app);
    Mono(app, "SPACE  BRAKE PULSE", 50, 686, 16, MUTED);
    Mono(app, "P  PAUSE", 279, 686, 16, MUTED);
    Mono(app, "M  SOUND", 410, 686, 16, MUTED);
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

static Color SectorColor(int sector)
{
    return sector == 1 ? MINT : sector == 2 ? ICE : AMBER;
}

static const char *SectorName(int sector)
{
    const char *names[] = {"Approach", "Transfer", "Uplink"};
    return names[sector - 1];
}

static void DrawTile(const App *app, BoardView board, int x, int y, Tile tile)
{
    float size = board.cell;
    Vector2 top = ToScreen(board, (Vector2){(float)x, (float)y});
    Vector2 center = {top.x + size / 2, top.y + size / 2};
    Color cell = (x + y) % 2 ? (Color){17, 31, 39, 255} : (Color){20, 35, 43, 255};
    DrawRectangleV(top, (Vector2){size, size}, cell);
    if (tile == ROCK) {
        float gap = size * 0.12f;
        Box((Rectangle){top.x + gap, top.y + gap, size - 2 * gap, size - 2 * gap},
            0.3f, (Color){44, 63, 71, 255}, (Color){75, 95, 103, 255});
        Line(center.x - size * 0.18f, center.y + size * 0.17f,
             center.x + size * 0.15f, center.y - size * 0.17f, 1.4f, MUTED);
    } else if (tile == CARGO || tile == CHARGED) {
        float glow = size * (0.30f + 0.05f * sinf(app->clock * 5));
        Color color = tile == CHARGED ? AMBER : MINT;
        DrawCircleGradient((int)center.x, (int)center.y, size * 0.60f,
                           Fade(color, 0.28f), Fade(color, 0));
        DrawRing(center, glow, glow + 1.15f, 0, 360, 24, Fade(color, 0.65f));
        Diamond(center, size * 0.23f, color);
        if (tile == CHARGED) Diamond(center, size * 0.10f, DEEP);
    } else if (tile == GATE) {
        float angle = fmodf(app->clock * 95, 360);
        DrawCircleV(center, size * 0.42f, Fade(LILAC, 0.22f));
        DrawRing(center, size * 0.31f, size * 0.42f, angle, angle + 125, 20, LILAC);
        DrawRing(center, size * 0.31f, size * 0.42f, angle + 180, angle + 305, 20, LILAC);
        DrawPolyLinesEx(center, 4, size * 0.21f, 0, fmaxf(1, size * 0.045f), LILAC);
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
    const float progress = fminf(1, app->phase / 0.65f);
    return (Vector2){previous.x + (next.x - previous.x) * progress,
                     previous.y + (next.y - previous.y) * progress};
}

static void DrawSnake(const App *app, BoardView board)
{
    const Game *game = &app->game;
    Color tip = game->pulse_left > 0 ? ICE : game->speed_left > 0 ? AMBER : MINT;
    float radius = board.cell * 0.30f;
    Vector2 next = DrawPosition(app, board, game->length - 1);
    for (int i = game->length - 1; i >= 0; --i) {
        Vector2 part = DrawPosition(app, board, i);
        float age = (float)i / (float)game->length;
        Color shade = ColorLerp(tip, (Color){34, 132, 114, 255}, age * 0.86f);
        float part_radius = radius * (1 - 0.28f * age);
        /* A gate can leave a temporary gap between consecutive body cells. */
        float dx = part.x - next.x, dy = part.y - next.y;
        if (dx * dx + dy * dy <= board.cell * board.cell * 2.25f) {
            DrawLineEx(part, next, part_radius * 1.65f, shade);
        }
        DrawCircleV(part, part_radius, shade);
        next = part;
    }
    Vector2 forward[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Vector2 direction = forward[game->direction];
    Vector2 eyes = {next.x + direction.x * radius * 0.34f, next.y + direction.y * radius * 0.34f};
    Vector2 gap = {direction.y * radius * 0.42f, -direction.x * radius * 0.42f};
    DrawCircleV((Vector2){eyes.x - gap.x, eyes.y - gap.y}, radius * 0.21f, NIGHT);
    DrawCircleV((Vector2){eyes.x + gap.x, eyes.y + gap.y}, radius * 0.21f, NIGHT);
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
    DrawSnake(app, board);
    for (int i = 0; i < PARTICLE_COUNT; ++i) {
        const Particle *particle = &app->particles[i];
        if (particle->remaining <= 0) continue;
        float alpha = particle->remaining / particle->duration;
        Diamond(ToScreen(board, particle->position), 1 + alpha * 3.8f,
                Fade(FlashColor(particle->style), alpha));
    }
    Color frame = ColorLerp(Fade(SectorColor(game->sector), 0.64f),
                            FlashColor(app->flash), app->flash_left / 0.42f);
    DrawRectangleLinesEx(board.rect, 1.6f, frame);
    EndScissorMode();
    if (app->screen == READY) {
        Box((Rectangle){256, 329, 308, 124}, 0.18f, Fade(DEEP, 0.97f), EDGE);
        Mono(app, app->recovery ? "SHIELD USED" : "RELAY STARTING", 281, 352, 17, MINT);
        Text(app, app->recovery ? "Back in the bay" : "Get ready", 281, 380, 29, INK);
        Mono(app, TextFormat("%d", (int)ceilf(app->ready_time)), 494, 355, 47, MINT);
    }
}

static void DrawMeter(float x, float y, float width, float fill, Color color)
{
    DrawRectangleRounded((Rectangle){x, y, width, 5}, 1, 6, EDGE);
    if (fill > 0) DrawRectangleRounded((Rectangle){x, y, width * fill, 5}, 1, 6, color);
}

static void DrawSidebar(const App *app)
{
    const Game *game = &app->game;
    Color accent = SectorColor(game->sector);
    Box((Rectangle){794, 122, 278, 532}, 0.06f, PANEL, EDGE);
    Mono(app, TextFormat("SECTOR  %d / 3", game->sector), 813, 141, 18, accent);
    Text(app, SectorName(game->sector), 812, 166, 34, INK);
    for (int i = 0; i < 3; ++i) DrawMeter(813 + (float)i * 82, 207, 75, 1, i < game->sector ? accent : EDGE);
    Line(813, 226, 1053, 226, 1, EDGE);
    Mono(app, "CARGO DELIVERED", 813, 240, 17, MUTED);
    Mono(app, TextFormat("%02d", game->delivered), 813, 258, 47, INK);
    Mono(app, TextFormat("/ %02d", game->goal), 886, 277, 23, MUTED);
    DrawMeter(813, 311, 240, (float)game->delivered / (float)game->goal, accent);
    Mono(app, TextFormat("LENGTH %02d", game->length), 813, 330, 16, MUTED);
    Mono(app, TextFormat("SHIELDS %02d", game->lives), 942, 330, 16, game->lives ? MINT : MUTED);
    Line(813, 360, 1053, 360, 1, EDGE);
    Text(app, "Brake pulse", 812, 372, 25, INK);
    Mono(app, "SPACE", 991, 380, 16, ICE);
    for (int i = 0; i < MAX_CHARGES; ++i) {
        Rectangle charge = {813 + (float)i * 82, 411, 75, 12};
        Box(charge, 0.7f, i < game->pulse_charges ? ICE : DEEP,
            i < game->pulse_charges ? ICE : EDGE);
    }
    if (game->pulse_left > 0) {
        DrawMeter(813, 443, 240, game->pulse_left / 2.5f, ICE);
    } else {
        Text(app, "Refills at 4 cargo or a chain", 813, 432, 17, MUTED);
    }
    Line(813, 462, 1053, 462, 1, EDGE);
    if (app->chain_notice_left > 0) {
        Mono(app, "CHAIN COMPLETE", 813, 473, 17, MINT);
        Text(app, "Brake charge restored.", 813, 500, 17, MINT);
    } else {
        Mono(app, TextFormat("CARGO CHAIN %d/%d", game->chain_count, CHAIN_TARGET),
             813, 473, 17, game->chain_count ? MINT : MUTED);
        Text(app, game->chain_count ? TextFormat("Next pickup in %d moves", game->chain_left) :
             TextFormat("Up to %d moves between pickups", CHAIN_WINDOW), 813, 500, 16, MUTED);
    }

    Box((Rectangle){810, 530, 246, 105}, 0.15f, DEEP, EDGE);
    const char *title = game->gates_open ? "Relay gates" : "Charged cargo";
    const char *detail = game->gates_open ? "Violet tiles are shortcuts." : "Amber cargo grants boosters.";
    if (app->notice_left > 0) {
        title = app->notice;
        detail = app->detail;
    }
    Text(app, title, 824, 542, 23, app->notice_left <= 0 && game->gates_open ? LILAC : INK);
    Text(app, detail, 824, 572, 17, MUTED);
    if (game->speed_left > 0) {
        Mono(app, TextFormat("SPEED  %.1fs", game->speed_left), 824, 599, 16, AMBER);
        DrawMeter(824, 620, 217, game->speed_left / 5, AMBER);
    }
}

static void DrawRun(const App *app)
{
    DrawBoard(app);
    DrawSidebar(app);
    Mono(app, TextFormat("%02d x %02d GRID", app->game.width, app->game.height), 50, 686, 16, MUTED);
    Mono(app, "WASD / ARROWS  STEER", 222, 686, 16, MUTED);
    Mono(app, "P  PAUSE", 486, 686, 16, MUTED);
    Mono(app, app->game.gates_open ? "GATES OPEN" : "GATES IN SECTOR 2", 650, 686, 16,
         app->game.gates_open ? LILAC : MUTED);
    Mono(app, app->muted ? "M  SOUND OFF" : "M  SOUND ON", 938, 686, 16, MUTED);
}

static void DrawModal(const App *app)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(NIGHT, 0.82f));
    Box((Rectangle){312, 205, 496, 329}, 0.11f, PANEL, EDGE);
    if (app->screen == PAUSED) {
        Center(app, "Run paused", 246, 47, INK);
        Center(app, "Your position and timers are held.", 316, 19, MUTED);
        Button(app, RESUME, "Resume  /  P", true);
        Button(app, BACK_TO_SETUP, "Back to setup", false);
    } else {
        Center(app, app->won ? "Relay complete" : "Signal lost", 244, 49, app->won ? MINT : CORAL);
        Center(app, TextFormat("%d / %d cargo delivered", app->game.delivered, app->game.goal),
               318, 23, INK);
        Center(app, "Start a new game or end the session.", 363, 17, MUTED);
        Button(app, NEW_RUN, "New run", true);
        Button(app, END_SESSION, "End session", false);
        Center(app, "Enter  setup     /     R  retry     /     Q  end", 490, 15, MUTED);
    }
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
        Center(app, "Session ended", 236, 62, INK);
        Center(app, "Your best delivery count is saved.", 325, 22, MUTED);
        Button(app, REOPEN, "Return to setup", true);
    } else {
        DrawRun(app);
        if (app->screen == PAUSED || app->screen == RESULT) DrawModal(app);
    }
    Header(app);
    EndMode2D();
    EndDrawing();
}
