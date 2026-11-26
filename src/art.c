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
        case PILOT_GLINT: return (Color){255, 218, 111, 255};
        case PILOT_AEGIS: return (Color){186, 171, 255, 255};
        case PILOT_COUNT: break;
    }
    return WHITE;
}

static Rectangle AtlasCell(Texture2D atlas, int column, int row, int columns, int rows)
{
    float width = (float)atlas.width / columns;
    float height = (float)atlas.height / rows;
    return (Rectangle){column * width + 0.5f, row * height + 0.5f, width - 1, height - 1};
}

static void AtlasSprite(Texture2D atlas, Rectangle source, Vector2 center, float size,
                        float angle, Color tint)
{
    DrawTexturePro(atlas, source, (Rectangle){center.x, center.y, size, size},
                   (Vector2){size * 0.5f, size * 0.5f}, angle, tint);
}

void ArtPilotHead(Texture2D atlas, Pilot pilot, Direction direction, Vector2 center,
                  float radius, Color color)
{
    if (IsTextureValid(atlas)) {
        DrawCircleGradient((int)center.x, (int)center.y + (int)(radius * 0.12f),
                           radius * 1.55f, Fade(BLACK, 0.70f), Fade(BLACK, 0));
        AtlasSprite(atlas, AtlasCell(atlas, pilot, 0, 3, 2), center,
                    radius * 3.28f, direction * 90.0f - 90, WHITE);
        return;
    }
    Vector2 forward = Forward(direction);
    DrawCircleV(center, radius, color);
    for (int side = -1; side <= 1; side += 2) {
        DrawCircleV(FacePoint(center, forward, radius * 0.42f, side * radius * 0.33f),
                    fmaxf(1.2f, radius * 0.18f), BLACK);
    }
}

void ArtBodySegment(Pilot pilot, Vector2 center, float radius, float angle, Color color)
{
    Color shadow = ColorLerp(color, (Color){8, 14, 23, 255}, 0.54f);
    Color ridge = ColorLerp(color, WHITE, 0.20f);
    DrawCircleV(Offset(center, 0, radius * 0.19f), radius * 1.06f, Fade(BLACK, 0.53f));
    if (pilot == PILOT_AEGIS) {
        DrawPoly(center, 6, radius * 1.09f, angle, shadow);
        DrawPoly(center, 6, radius * 0.88f, angle, color);
        DrawPolyLinesEx(center, 6, radius * 0.86f, angle, fmaxf(0.8f, radius * 0.095f), ridge);
    } else {
        DrawCircleV(center, radius, shadow);
        DrawCircleGradient((int)center.x, (int)(center.y - radius * 0.22f), radius * 0.74f,
                           ridge, color);
        for (int i = -1; i <= 1; ++i) {
            Vector2 scale = Offset(center, i * radius * 0.45f, i == 0 ? -radius * 0.16f : radius * 0.2f);
            DrawPolyLinesEx(scale, 4, radius * 0.34f, 45, fmaxf(0.55f, radius * 0.065f),
                            Fade(pilot == PILOT_GLINT ? ridge : shadow, 0.78f));
        }
    }
}

Color ArtBoosterColor(Booster booster)
{
    switch (booster) {
        case BOOST_SPEED: return (Color){255, 185, 66, 255};
        case BOOST_SHRINK: return (Color){66, 249, 180, 255};
        case BOOST_LIFE: return (Color){255, 90, 125, 255};
        case BOOST_NONE: return WHITE;
    }
    return WHITE;
}

void ArtBooster(Texture2D atlas, Booster booster, Vector2 center, float size, float clock, float alpha)
{
    if (booster == BOOST_NONE) return;
    Color accent = ArtBoosterColor(booster);
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.79f, Fade(accent, alpha * 0.43f), Fade(accent, 0));
    float angle = booster == BOOST_SPEED ? clock * 205 : 0;
    if (IsTextureValid(atlas)) {
        AtlasSprite(atlas, AtlasCell(atlas, booster - BOOST_SPEED, 1, 3, 2), center,
                    size, angle, Fade(WHITE, alpha));
    } else {
        DrawPoly(center, booster == BOOST_SPEED ? 6 : booster == BOOST_SHRINK ? 4 : 8,
                 size * 0.36f, angle, Fade(accent, alpha));
    }
}

void ArtSurface(Texture2D atlas, SurfaceArt surface, Rectangle target, Color tint)
{
    if (!IsTextureValid(atlas)) return;
    Rectangle source = AtlasCell(atlas, surface % 2, surface / 2, 2, 2);
    DrawTexturePro(atlas, source, target, (Vector2){0, 0}, 0, tint);
}

void ArtArenaFloor(Texture2D atlas, Rectangle bounds, float cell, bool chase)
{
    Color dark = chase ? (Color){37, 22, 30, 255} : (Color){26, 39, 49, 255};
    DrawRectangleRec(bounds, dark);
    if (!IsTextureValid(atlas)) return;
    Rectangle source = AtlasCell(atlas, 2, chase, 3, 2);
    const float repeat = cell * 5;
    for (float y = 0; y < bounds.height - 0.05f; y += repeat) {
        for (float x = 0; x < bounds.width - 0.05f; x += repeat) {
            float w = fminf(repeat, bounds.width - x), h = fminf(repeat, bounds.height - y);
            Rectangle patch = {source.x, source.y, source.width * w / repeat, source.height * h / repeat};
            DrawTexturePro(atlas, patch, (Rectangle){bounds.x + x, bounds.y + y, w, h},
                           (Vector2){0, 0}, 0, (Color){169, 184, 201, 255});
        }
    }
}

void ArtLightTrail(Vector2 head, Direction facing, float size, float clock)
{
    Vector2 forward = Forward(facing);
    const Color gold = {255, 205, 86, 255};
    DrawCircleGradient((int)head.x, (int)head.y, size * 0.84f, Fade(gold, 0.47f), Fade(gold, 0));
    for (int i = -3; i <= 3; ++i) {
        float q = (float)i;
        float length = size * (0.54f + 1.16f * fmodf(clock * 4.4f + fabsf(q) * 0.31f, 1.0f));
        Vector2 start = FacePoint(head, forward, -length, q * size * 0.089f);
        Vector2 end = FacePoint(head, forward, size * (0.40f - fabsf(q) * 0.065f), q * size * 0.047f);
        DrawLineEx(start, end, fmaxf(1, size * (i == 0 ? 0.18f : 0.043f)), Fade(gold, 0.68f));
        if (i == 0) DrawLineEx(start, end, fmaxf(1, size * 0.064f), Fade(WHITE, 0.96f));
    }
}

void ArtWallFeedback(Vector2 center, Direction facing, float cell, float progress, bool shattered)
{
    if (!shattered) {
        Vector2 forward = Forward(facing);
        Color gold = {255, 224, 130, 255};
        DrawCircleGradient((int)center.x, (int)center.y, cell * 0.83f,
                           Fade(gold, (1 - progress) * 0.74f), Fade(gold, 0));
        for (int i = -2; i <= 2; ++i) {
            float offset = i * cell * 0.12f;
            Vector2 start = FacePoint(center, forward, -cell * (0.72f + progress), offset);
            Vector2 end = FacePoint(center, forward, cell * (0.94f + progress), offset * 0.60f);
            DrawLineEx(start, end, fmaxf(1, cell * (i == 0 ? 0.14f : 0.044f)),
                       Fade(i == 0 ? WHITE : gold, 1 - progress));
        }
        return;
    }
    Color mineral = {189, 181, 205, 255};
    float spread = cell * (0.15f + 1.48f * progress);
    DrawCircleGradient((int)center.x, (int)center.y, cell * (0.58f + 0.76f * progress),
                       Fade(mineral, 0.52f * (1 - progress)), Fade(mineral, 0));
    for (int i = 0; i < 16; ++i) {
        float angle = i * 2.399963f;
        float travel = spread * (0.36f + (i % 5) * 0.14f);
        Vector2 rock = Offset(center, cosf(angle) * travel, sinf(angle) * travel);
        float size = cell * (0.10f + (i % 4) * 0.025f) * (1 - progress * 0.54f);
        DrawPoly(rock, 3 + i % 2, size, i * 39 + progress * 225,
                 Fade(i % 3 ? mineral : WHITE, 1 - progress));
    }
}

void ArtExitDoor(Texture2D atlas, Vector2 center, float size, float clock)
{
    const Color gold = {255, 218, 115, 255};
    const Color dark = {52, 33, 20, 255};
    float edge = fmaxf(1, size * 0.038f);
    Rectangle casing = {center.x - size * 0.39f, center.y - size * 0.41f,
                        size * 0.78f, size * 0.82f};
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.66f,
                       Fade(gold, 0.30f), Fade(gold, 0));
    if (IsTextureValid(atlas)) {
        ArtSurface(atlas, SURFACE_DOOR, (Rectangle){center.x - size * 0.50f, center.y - size * 0.50f,
                                                   size, size}, WHITE);
        float pulse = 0.55f + 0.35f * sinf(clock * 5);
        DrawCircleGradient((int)center.x, (int)center.y, size * 0.27f,
                           Fade((Color){207, 255, 184, 255}, pulse), Fade(gold, 0));
        DrawRectangleRoundedLinesEx(casing, 0.16f, 4, edge, Fade(gold, pulse));
        return;
    }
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

void ArtBossHead(Texture2D atlas, int boss, Direction direction, Vector2 center, float radius, Color edge)
{
    if (IsTextureValid(atlas)) {
        DrawCircleGradient((int)center.x, (int)center.y, radius * 1.74f,
                           Fade(edge, 0.50f), Fade(edge, 0));
        AtlasSprite(atlas, AtlasCell(atlas, boss, 0, 2, 1), center,
                    radius * 3.42f, direction * 90.0f - 90, WHITE);
        return;
    }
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

void ArtBossScale(int boss, Vector2 center, float size, Color accent, float clock)
{
    bool ice = boss == BOSS_FROST;
    Color base = ice ? (Color){36, 77, 106, 255} : (Color){34, 24, 23, 255};
    Color face = ice ? (Color){71, 151, 188, 255} : (Color){63, 39, 37, 255};
    DrawCircleGradient((int)center.x, (int)center.y, size * 1.67f, Fade(accent, 0.40f), Fade(accent, 0));
    DrawPoly(Offset(center, 0, size * 0.15f), 6, size * 1.03f, 30, (Color){12, 15, 20, 255});
    DrawPoly(center, 6, size * 0.96f, 30, base);
    DrawPoly(Offset(center, -size * 0.08f, -size * 0.16f), 5, size * 0.69f, 32, face);
    float light = 0.61f + 0.35f * sinf(clock * 5.8f + center.y * 0.08f);
    for (int i = 0; i < 3; ++i) {
        float angle = i * 2.0944f + 1.3f;
        Vector2 tip = Offset(center, cosf(angle) * size * 0.89f, sinf(angle) * size * 0.76f);
        Vector2 bend = Offset(center, cosf(angle + 0.62f) * size * 0.34f, sinf(angle + 0.62f) * size * 0.36f);
        DrawLineEx(center, bend, fmaxf(0.75f, size * (ice ? 0.10f : 0.17f)), Fade(accent, light));
        DrawLineEx(bend, tip, fmaxf(0.75f, size * 0.12f), Fade(accent, light));
        if (ice) DrawCircleV(tip, fmaxf(0.55f, size * 0.10f), Fade(WHITE, 0.82f));
    }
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

void ArtRock(Texture2D atlas, Vector2 center, float size, float clock)
{
    if (IsTextureValid(atlas)) {
        DrawCircleGradient((int)center.x, (int)center.y + 2, size * 0.61f, Fade(BLACK, 0.76f), Fade(BLACK, 0));
        AtlasSprite(atlas, AtlasCell(atlas, 0, 0, 3, 2), center, size, 0, WHITE);
        float faceted = 0.10f + 0.18f * (0.5f + 0.5f * sinf(clock * 2));
        DrawCircleGradient((int)(center.x - size * 0.13f), (int)(center.y - size * 0.19f),
                           size * 0.25f, Fade((Color){217, 228, 255, 255}, faceted), Fade(WHITE, 0));
        return;
    }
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

void ArtGate(Texture2D atlas, Vector2 center, float size, float clock)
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
    if (IsTextureValid(atlas)) {
        AtlasSprite(atlas, AtlasCell(atlas, 1, 0, 3, 2), center, size * 1.01f, 0, WHITE);
        DrawRing(center, size * 0.42f, size * 0.46f, phase, phase + 54, 14, Fade(orchid, 0.86f));
    }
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

void ArtZone(Texture2D atlas, Vector2 center, float size, Tile tile, float clock)
{
    Color accent = ArtZoneColor(tile);
    float sign = tile == SLOW_ZONE ? -1 : 1;
    float edge = size * 0.46f;
    Rectangle pad = {center.x - edge, center.y - edge, edge * 2, edge * 2};
    if (IsTextureValid(atlas)) {
        AtlasSprite(atlas, AtlasCell(atlas, tile == FAST_ZONE ? 0 : 1, 1, 3, 2),
                    center, size, 0, WHITE);
        float pulse = fmodf(clock * (tile == FAST_ZONE ? 3.4f : 0.8f), 1.0f);
        if (tile == FAST_ZONE) {
            for (int side = -1; side <= 1; side += 2) {
                Vector2 beam = Offset(center, size * (pulse - 0.50f), side * size * 0.24f);
                DrawLineEx(beam, Offset(beam, size * 0.18f, 0), fmaxf(1, size * 0.054f), Fade(WHITE, 0.70f));
            }
        } else {
            Vector2 mist = Offset(center, sinf(clock * 2.3f) * size * 0.15f, (pulse - 0.5f) * size * 0.54f);
            DrawCircleGradient((int)mist.x, (int)mist.y, size * 0.33f, Fade(accent, 0.38f), Fade(accent, 0));
        }
        return;
    }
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
