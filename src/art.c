#include "art.h"

#include <math.h>

static Vector2 Offset(Vector2 center, float x, float y)
{
    return (Vector2){center.x + x, center.y + y};
}

static Vector2 FacePoint(Vector2 center, Vector2 forward, float x, float y)
{
    return Offset(center, forward.x * x - forward.y * y, forward.y * x + forward.x * y);
}

static Vector2 Forward(Direction direction)
{
    const Vector2 axes[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    return axes[direction];
}

Color ArtPilotColor(Pilot pilot)
{
    switch (pilot) {
        case PILOT_COIL: return (Color){134, 255, 201, 255};
        case PILOT_EMBER: return (Color){255, 113, 77, 255};
        case PILOT_AEGIS: return (Color){186, 171, 255, 255};
        case PILOT_COUNT: break;
    }
    return WHITE;
}

void ArtPilotHead(Pilot pilot, Direction direction, Vector2 center, float radius, Color color)
{
    const Vector2 forward = Forward(direction);
    const Color dark = {12, 23, 32, 255};
    const Color light = ColorLerp(color, RAYWHITE, 0.58f);
    const Color shade = ColorLerp(color, dark, 0.36f);
    if (pilot == PILOT_EMBER) {
        const Color gold = {255, 223, 129, 255};
        for (int side = -1; side <= 1; side += 2) {
            for (int plume = 0; plume < 3; ++plume) {
                float wing = side * radius * (0.46f + 0.30f * plume);
                Vector2 root = FacePoint(center, forward, radius * (0.46f - 0.27f * plume), wing * 0.59f);
                Vector2 point = FacePoint(center, forward, radius * (-1.54f + 0.12f * plume), wing);
                DrawLineEx(root, point, fmaxf(2, radius * 0.30f), shade);
                DrawLineEx(root, point, fmaxf(1, radius * 0.16f), ColorLerp(gold, color, plume * 0.42f));
            }
        }
        float angle = direction * 90.0f - 90;
        DrawPoly(center, 5, radius * 0.91f, angle, color);
        DrawTriangle(FacePoint(center, forward, radius * 1.34f, 0),
                     FacePoint(center, forward, radius * 0.50f, -radius * 0.30f),
                     FacePoint(center, forward, radius * 0.50f, radius * 0.30f), gold);
        DrawPoly(FacePoint(center, forward, -radius * 0.25f, 0), 4, radius * 0.26f, angle, gold);
    } else if (pilot == PILOT_AEGIS) {
        float angle = (float)direction * 90 - 90;
        const Color brass = {252, 213, 134, 255};
        DrawPoly(center, 8, radius * 1.24f, angle + 22.5f, dark);
        DrawPoly(center, 8, radius * 1.09f, angle + 22.5f, shade);
        DrawPolyLinesEx(center, 8, radius * 1.09f, angle + 22.5f, fmaxf(1, radius * 0.075f), brass);
        for (int side = -1; side <= 1; side += 2) {
            Vector2 rear = FacePoint(center, forward, -radius * 0.76f, side * radius * 0.78f);
            Vector2 front = FacePoint(center, forward, radius * 0.76f, side * radius * 0.75f);
            DrawLineEx(rear, front, fmaxf(2, radius * 0.24f), color);
            DrawCircleV(rear, fmaxf(1, radius * 0.12f), brass);
            DrawCircleV(front, fmaxf(1, radius * 0.12f), brass);
        }
        DrawLineEx(FacePoint(center, forward, radius * 0.45f, -radius * 0.54f),
                   FacePoint(center, forward, radius * 0.45f, radius * 0.54f),
                   fmaxf(2, radius * 0.22f), dark);
        Vector2 core = FacePoint(center, forward, -radius * 0.39f, 0);
        DrawPoly(core, 6, radius * 0.32f, angle, brass);
        DrawPoly(core, 6, radius * 0.23f, angle, dark);
        DrawCircleV(core, fmaxf(1.0f, radius * 0.16f), (Color){151, 246, 234, 255});
    } else {
        DrawCircleV(center, radius * 1.04f, shade);
        DrawCircleV(FacePoint(center, forward, radius * 0.1f, 0), radius * 0.93f, color);
        DrawLineEx(FacePoint(center, forward, -radius * 0.95f, 0),
                   FacePoint(center, forward, -radius * 1.20f, -radius * 0.45f),
                   fmaxf(1, radius * 0.11f), light);
        DrawCircleV(FacePoint(center, forward, -radius * 1.20f, -radius * 0.45f),
                    radius * 0.13f, light);
    }
    for (int side = -1; side <= 1; side += 2) {
        Vector2 eye = FacePoint(center, forward, radius * 0.43f, side * radius * 0.30f);
        DrawCircleV(eye, fmaxf(1, radius * 0.18f), dark);
        DrawCircleV(Offset(eye, -radius * 0.045f, -radius * 0.050f), radius * 0.065f, light);
    }
}

void ArtExitDoor(Vector2 center, float size, float clock)
{
    const Color gold = {255, 218, 115, 255};
    const Color dark = {52, 33, 20, 255};
    float edge = fmaxf(1, size * 0.038f);
    Rectangle casing = {center.x - size * 0.39f, center.y - size * 0.41f,
                        size * 0.78f, size * 0.82f};
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.66f,
                       Fade(gold, 0.30f), Fade(gold, 0));
    DrawRectangleRounded(casing, 0.34f, 6, dark);
    DrawRectangleRoundedLinesEx(casing, 0.34f, 6, edge, gold);
    float sweep = size * (0.21f + 0.10f * sinf(clock * 5));
    DrawLineEx(Offset(center, -sweep, -size * 0.30f), Offset(center, sweep, -size * 0.30f),
               edge * 1.6f, RAYWHITE);
    for (int i = -1; i <= 1; ++i) {
        float x = size * (i * 0.18f - 0.065f);
        Vector2 point = Offset(center, x + size * 0.13f, 0);
        DrawLineEx(Offset(center, x, -size * 0.15f), point, edge * 1.3f, gold);
        DrawLineEx(point, Offset(center, x, size * 0.15f), edge * 1.3f, gold);
    }
    DrawLineEx(Offset(center, -size * 0.24f, size * 0.29f),
               Offset(center, size * 0.24f, size * 0.29f), edge, gold);
}

static Vector2 BossPoint(Vector2 center, Vector2 forward, float radius, float x, float y)
{
    return FacePoint(center, forward, radius * x, radius * y);
}

void ArtBossHead(Direction direction, Vector2 center, float radius, Color edge)
{
    const Vector2 forward = Forward(direction);
    const Color shadow = {27, 14, 26, 255};
    const Color steel = ColorLerp(shadow, edge, 0.30f);
    const Color ember = {255, 176, 83, 255};
    float stroke = fmaxf(1, radius * 0.10f);
    float angle = (float)direction * 90 - 90;
    DrawCircleGradient((int)center.x, (int)center.y, radius * 1.7f,
                       Fade(edge, 0.54f), Fade(edge, 0));
    DrawPoly(center, 6, radius * 1.13f, angle, shadow);
    DrawPoly(center, 6, radius * 1.00f, angle, steel);
    DrawPolyLinesEx(center, 6, radius * 1.00f, angle, stroke, edge);

    for (int side = -1; side <= 1; side += 2) {
        Vector2 horn = BossPoint(center, forward, radius, -1.44f, side * 1.14f);
        Vector2 joint = BossPoint(center, forward, radius, -0.76f, side * 0.83f);
        DrawLineEx(horn, joint, stroke * 2.5f, shadow);
        DrawLineEx(horn, joint, stroke, edge);
        DrawLineEx(joint, BossPoint(center, forward, radius, -0.14f, side * 0.60f), stroke * 2.0f, edge);

        Vector2 eye = BossPoint(center, forward, radius, 0.28f, side * 0.37f);
        Vector2 tip = BossPoint(center, forward, radius, 0.60f, side * 0.18f);
        DrawLineEx(eye, tip, stroke * 2.5f, shadow);
        DrawLineEx(eye, tip, stroke, ember);
        DrawLineEx(BossPoint(center, forward, radius, 0.70f, side * 0.36f),
                   BossPoint(center, forward, radius, 1.24f, side * 0.28f), stroke * 1.5f, RAYWHITE);
    }
    DrawPoly(BossPoint(center, forward, radius, -0.42f, 0), 4, radius * 0.26f, angle, edge);
    DrawPoly(BossPoint(center, forward, radius, -0.42f, 0), 4, radius * 0.14f, angle, ember);
}

void ArtBossWarning(Vector2 center, float size, float clock, Color accent)
{
    float pulse = 0.76f + 0.20f * sinf(clock * 9);
    Rectangle tile = {center.x - size * 0.43f, center.y - size * 0.43f, size * 0.86f, size * 0.86f};
    DrawRectangleRounded(tile, 0.22f, 4, Fade(accent, 0.25f));
    DrawRectangleRoundedLinesEx(tile, 0.22f, 4, fmaxf(1, size * 0.055f), Fade(accent, pulse));
    DrawLineEx(Offset(center, 0, -size * 0.20f), Offset(center, 0, size * 0.04f),
               fmaxf(1, size * 0.09f), accent);
    DrawCircleV(Offset(center, 0, size * 0.17f), fmaxf(1, size * 0.05f), accent);
}

void ArtElement(Texture2D atlas, ElementSprite sprite, Vector2 center, float size, Color tint)
{
    if (!IsTextureValid(atlas)) return;
    float column = atlas.width / 3.0f;
    Rectangle source = {column * sprite + 1, 0, column - 2, (float)atlas.height};
    Rectangle target = {center.x - size * 0.5f, center.y - size * 0.5f, size, size};
    DrawTexturePro(atlas, source, target, (Vector2){0, 0}, 0, tint);
}

void ArtBossAttack(Texture2D atlas, Vector2 center, float size, float clock, bool frost, bool warning)
{
    Color accent = frost ? (Color){117, 238, 255, 255} : (Color){255, 172, 68, 255};
    Rectangle tile = {center.x - size * 0.44f, center.y - size * 0.44f, size * 0.88f, size * 0.88f};
    float edge = fmaxf(1.25f, size * 0.058f);
    if (warning) {
        float alpha = 0.77f + 0.18f * sinf(clock * 12);
        DrawRectangleRounded(tile, 0.17f, 4, Fade(accent, 0.17f));
        DrawRectangleRoundedLinesEx(tile, 0.17f, 4, edge, Fade(accent, alpha));
        for (int i = -1; i <= 1; ++i) {
            float x = i * size * 0.13f;
            DrawLineEx(Offset(center, x - size * 0.09f, size * 0.17f),
                       Offset(center, x + size * 0.09f, -size * 0.17f), edge, Fade(accent, alpha));
        }
        return;
    }
    if (IsTextureValid(atlas)) {
        float glow = 0.35f + 0.13f * sinf(clock * (frost ? 5 : 13));
        DrawRectangleRounded(tile, 0.26f, 4, Fade(accent, 0.29f));
        DrawCircleGradient((int)center.x, (int)center.y, size * 0.68f, Fade(accent, glow), Fade(accent, 0));
        Vector2 art = Offset(center, 0, frost ? -size * 0.09f : 0);
        float scale = frost ? 1.10f : 1.10f + 0.09f * sinf(clock * 15);
        ArtElement(atlas, frost ? ELEMENT_CRYSTAL : ELEMENT_LAVA, art, size * scale, WHITE);
        if (!frost) {
            for (int i = 0; i < 4; ++i) {
                float age = fmodf(clock * 1.9f + i * 0.27f, 1);
                Vector2 spark = Offset(center, (i - 1.5f) * size * 0.17f, -size * age * 0.65f);
                DrawCircleV(spark, fmaxf(1, size * 0.075f * (1 - age)), Fade(accent, 1 - age));
            }
        }
        return;
    }
    if (frost) {
        DrawRectangleRounded(tile, 0.18f, 4, (Color){21, 96, 137, 255});
        DrawRectangleRoundedLinesEx(tile, 0.18f, 4, edge, accent);
        DrawTriangle(Offset(center, -size * 0.07f, -size * 0.39f),
                     Offset(center, -size * 0.32f, size * 0.30f),
                     Offset(center, size * 0.32f, size * 0.20f), accent);
        DrawLineEx(Offset(center, -size * 0.05f, -size * 0.30f),
                   Offset(center, -size * 0.13f, size * 0.15f), edge, RAYWHITE);
    } else {
        DrawRectangleRounded(tile, 0.28f, 4, (Color){131, 48, 28, 255});
        for (int i = -1; i <= 1; ++i) {
            float x = i * size * 0.22f;
            float tip = size * (-0.25f + 0.11f * sinf(clock * 17 + i));
            DrawTriangle(Offset(center, x - size * 0.04f, tip),
                         Offset(center, x - size * 0.15f, size * 0.24f),
                         Offset(center, x + size * 0.15f, size * 0.24f), accent);
        }
        DrawLineEx(Offset(center, -size * 0.27f, size * 0.25f),
                   Offset(center, size * 0.27f, size * 0.25f), edge, (Color){255, 237, 168, 255});
    }
}

void ArtRock(Vector2 center, float size, float clock)
{
    const Color metal = {78, 54, 54, 255};
    const Color plate = {125, 77, 61, 255};
    const Color copper = {241, 153, 101, 255};
    const Color warning = {255, 207, 135, 255};
    const float edge = size * 0.41f;
    Rectangle bounds = {center.x - edge, center.y - edge, edge * 2, edge * 2};
    DrawRectangleRounded(bounds, 0.24f, 6, metal);
    DrawRectangleRoundedLinesEx(bounds, 0.24f, 6, fmaxf(1, size * 0.024f), copper);
    DrawRectangleV(Offset(center, -size * 0.26f, -size * 0.16f),
                   (Vector2){size * 0.52f, size * 0.32f}, plate);
    for (int bar = -1; bar <= 1; ++bar) {
        float x = (float)bar * size * 0.14f;
        DrawLineEx(Offset(center, x - size * 0.07f, size * 0.12f),
                   Offset(center, x + size * 0.07f, -size * 0.12f),
                   fmaxf(1, size * 0.065f), warning);
    }
    for (int bolt = -1; bolt <= 1; bolt += 2) {
        DrawCircleV(Offset(center, bolt * size * 0.29f, size * 0.29f), size * 0.04f, copper);
    }
    float blink = 0.60f + 0.28f * sinf(clock * 3.4f);
    DrawCircleV(Offset(center, size * 0.28f, -size * 0.29f), size * 0.055f,
                ColorLerp(copper, RAYWHITE, blink));
}

void ArtGate(Vector2 center, float size, float clock)
{
    const Color orchid = {210, 164, 255, 255};
    const Color cyan = {154, 228, 255, 255};
    const float phase = fmodf(clock * 112, 360);
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.53f,
                       Fade(orchid, 0.58f), Fade(orchid, 0));
    DrawCircleV(center, size * 0.36f, (Color){40, 29, 75, 255});
    DrawRing(center, size * 0.35f, size * 0.43f, phase, phase + 116, 24, orchid);
    DrawRing(center, size * 0.35f, size * 0.43f, phase + 180, phase + 296, 24, cyan);
    for (int i = 0; i < 3; ++i) {
        const float radius = size * (0.12f + (float)i * 0.067f);
        const float start = 300 - phase + (float)i * 84;
        DrawRing(center, radius, radius + size * 0.043f, start, start + 164, 18,
                 ColorLerp(cyan, orchid, (float)i * 0.42f));
    }
    DrawCircleV(center, size * (0.058f + 0.013f * sinf(clock * 7)), RAYWHITE);
}

void ArtGateArrow(Vector2 center, float size, Direction direction, bool blocked)
{
    Vector2 forward = Forward(direction);
    const Color shadow = {15, 19, 31, 255};
    const Color ink = blocked ? (Color){255, 131, 124, 255} : (Color){253, 242, 146, 255};
    if (blocked) {
        for (int side = -1; side <= 1; side += 2) {
            Vector2 a = FacePoint(center, forward, -size * 0.22f, side * size * 0.22f);
            Vector2 b = FacePoint(center, forward, size * 0.22f, -side * size * 0.22f);
            DrawLineEx(a, b, fmaxf(3, size * 0.096f), shadow);
            DrawLineEx(a, b, fmaxf(1.5f, size * 0.061f), ink);
        }
        return;
    }
    Vector2 stem = FacePoint(center, forward, -size * 0.27f, 0);
    Vector2 neck = FacePoint(center, forward, size * 0.17f, 0);
    float weight = fmaxf(2.5f, size * 0.13f);
    DrawLineEx(stem, neck, weight + 3, shadow);
    DrawTriangle(FacePoint(center, forward, size * 0.49f, 0),
                 FacePoint(center, forward, size * 0.06f, -size * 0.29f),
                 FacePoint(center, forward, size * 0.06f, size * 0.29f), shadow);
    DrawLineEx(stem, neck, weight, ink);
    DrawTriangle(FacePoint(center, forward, size * 0.41f, 0),
                 FacePoint(center, forward, size * 0.10f, -size * 0.22f),
                 FacePoint(center, forward, size * 0.10f, size * 0.22f), ink);
}

Color ArtZoneColor(Tile tile)
{
    return tile == SLOW_ZONE ? (Color){107, 208, 255, 255} : (Color){255, 132, 166, 255};
}

void ArtZone(Vector2 center, float size, Tile tile)
{
    Color accent = ArtZoneColor(tile);
    float sign = tile == SLOW_ZONE ? -1 : 1;
    float edge = size * 0.46f;
    Rectangle pad = {center.x - edge, center.y - edge, edge * 2, edge * 2};
    DrawRectangleRounded(pad, 0.19f, 6, Fade(accent, 0.19f));
    DrawRectangleRoundedLinesEx(pad, 0.19f, 6, 1, Fade(accent, 0.42f));
    for (int arrow = -1; arrow <= 1; arrow += 2) {
        float y = (float)arrow * size * 0.135f;
        Vector2 tip = Offset(center, 0, y - sign * size * 0.13f);
        float width = fmaxf(1, size * 0.061f);
        DrawLineEx(Offset(center, -size * 0.18f, y + sign * size * 0.06f),
                   tip, width, accent);
        DrawLineEx(tip, Offset(center, size * 0.18f, y + sign * size * 0.06f),
                   width, accent);
    }
}

void ArtBoundary(Rectangle board, Color signal)
{
    const Rectangle rim = {board.x - 6, board.y - 6, board.width + 12, board.height + 12};
    DrawRectangleLinesEx(rim, 5, (Color){78, 58, 54, 255});
    for (float x = board.x + 7; x < board.x + board.width - 7; x += 19) {
        DrawLineEx((Vector2){x, rim.y + 4}, (Vector2){x + 3, rim.y + 1}, 1.5f, signal);
        DrawLineEx((Vector2){x, rim.y + rim.height - 1},
                   (Vector2){x + 3, rim.y + rim.height - 4}, 1.5f, signal);
    }
    for (float y = board.y + 7; y < board.y + board.height - 7; y += 19) {
        DrawLineEx((Vector2){rim.x + 1, y + 3}, (Vector2){rim.x + 4, y}, 1.5f, signal);
        DrawLineEx((Vector2){rim.x + rim.width - 4, y + 3},
                   (Vector2){rim.x + rim.width - 1, y}, 1.5f, signal);
    }
    DrawRectangleLinesEx(board, 1.5f, signal);
}
