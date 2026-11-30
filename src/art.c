#include "art.h"
#include "rlgl.h"

#include <math.h>

static Vector2 Offset(Vector2 center, float x, float y)
{
    return (Vector2){center.x + x, center.y + y};
}

/* Use forward and sideways offsets so effects rotate with the creature. */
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

/* Inset the sample by half a texel to keep filtering from picking up a neighboring sprite. */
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

typedef struct { Vector2 left, right; } BodyEdges;

/* Evaluate a quadratic curve and offset perpendicular to it for the two edges. */
static BodyEdges BodyCrossSection(Vector2 start, Vector2 center, Vector2 end, float t, float width)
{
    Vector2 a = Offset(start, (center.x - start.x) * t, (center.y - start.y) * t);
    Vector2 b = Offset(center, (end.x - center.x) * t, (end.y - center.y) * t);
    Vector2 point = Offset(a, (b.x - a.x) * t, (b.y - a.y) * t);
    float dx = b.x - a.x, dy = b.y - a.y;
    float radius = width * 0.5f / fmaxf(0.001f, hypotf(dx, dy));
    return (BodyEdges){Offset(point, dy * radius, -dx * radius),
                      Offset(point, -dy * radius, dx * radius)};
}

/* Draw a short, tapered texture strip that follows the curve between neighboring segments. */
/* [Use of AI] The textured-body update added curved atlas strips for pilots and Vipers. */
void ArtSerpentSection(Texture2D atlas, SerpentSkin skin, Vector2 start, Vector2 center, Vector2 end,
                       float start_width, float end_width, Color tint)
{
    if (!IsTextureValid(atlas)) {
        DrawLineEx(start, center, start_width, tint);
        DrawLineEx(center, end, end_width, tint);
        return;
    }
    Rectangle source = AtlasCell(atlas, skin % 3, skin / 3, 3, 2);
    float y0 = source.y / atlas.height, y1 = (source.y + source.height) / atlas.height;
    BodyEdges previous = BodyCrossSection(start, center, end, 0, start_width);
    enum { CURVE_STEPS = 8 };
    rlCheckRenderBatchLimit(CURVE_STEPS * 4);
    rlSetTexture(atlas.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    for (int i = 1; i <= CURVE_STEPS; ++i) {
        float t = (float)i / CURVE_STEPS;
        BodyEdges next = BodyCrossSection(start, center, end, t, start_width + (end_width - start_width) * t);
        float u0 = (source.x + source.width * (i - 1) / CURVE_STEPS) / atlas.width;
        float u1 = (source.x + source.width * t) / atlas.width;
        rlTexCoord2f(u0, y0); rlVertex2f(previous.left.x, previous.left.y);
        rlTexCoord2f(u0, y1); rlVertex2f(previous.right.x, previous.right.y);
        rlTexCoord2f(u1, y1); rlVertex2f(next.right.x, next.right.y);
        rlTexCoord2f(u1, y0); rlVertex2f(next.left.x, next.left.y);
        previous = next;
    }
    rlEnd();
    rlSetTexture(0);
}

void ArtCargo(Texture2D atlas, Vector2 center, float size, float clock)
{
    const Color glow = {106, 255, 211, 255};
    const float pulse = 0.57f + 0.43f * sinf(clock * 3.4f);
    DrawCircleGradient((int)center.x, (int)(center.y + size * 0.15f), size * 0.56f,
                       Fade(BLACK, 0.74f), Fade(BLACK, 0));
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.70f,
                       Fade(glow, 0.28f + 0.29f * pulse), Fade(glow, 0));
    if (IsTextureValid(atlas)) {
        AtlasSprite(atlas, AtlasCell(atlas, 0, 0, 3, 2),
                    Offset(center, 0, -size * 0.047f * sinf(clock * 4.2f)), size * 0.94f,
                    11 * sinf(clock * 1.83f), WHITE);
    } else {
        DrawPoly(center, 8, size * 0.28f, 30, glow);
    }
}

static void LightBloom(Vector2 center, float radius, Color light, float intensity)
{
    DrawCircleGradient((int)center.x, (int)center.y, radius, Fade(light, intensity), Fade(light, 0));
}

static void HotStreak(Vector2 start, Vector2 end, float width, Color light, float intensity)
{
    DrawLineEx(start, end, width * 2.8f, Fade(light, intensity * 0.26f));
    DrawLineEx(start, end, width, Fade(light, intensity));
}

Color ArtBoosterColor(Booster booster)
{
    switch (booster) {
        case BOOST_SPEED: return (Color){255, 185, 66, 255};
        case BOOST_SHRINK: return (Color){62, 252, 147, 255};
        case BOOST_LIFE: return (Color){255, 90, 125, 255};
        case BOOST_NONE: return WHITE;
    }
    return WHITE;
}

static float BoosterPower(Booster booster, float clock)
{
    if (booster == BOOST_SPEED) return 0.82f + 0.18f * sinf(clock * 8.0f);
    if (booster == BOOST_SHRINK) return 0.85f + 0.15f * sinf(clock * 3.6f);
    float phase = fmodf(clock, 1.22f);
    float first = fmaxf(0, 1 - fabsf(phase - 0.16f) / 0.16f);
    float second = fmaxf(0, 1 - fabsf(phase - 0.35f) / 0.12f);
    return 0.66f + 0.30f * first + 0.22f * second;
}

void ArtBooster(Texture2D atlas, Booster booster, Vector2 center, float size, float clock, float alpha)
{
    if (booster == BOOST_NONE) return;
    Color accent = ArtBoosterColor(booster);
    float power = BoosterPower(booster, clock) * alpha;
    LightBloom(center, size * 0.82f, accent, power * 0.69f);
    float angle = booster == BOOST_SPEED ? clock * 205 : 0;
    if (IsTextureValid(atlas)) {
        AtlasSprite(atlas, AtlasCell(atlas, booster - BOOST_SPEED, 1, 3, 2), center,
                    size, angle, Fade(WHITE, alpha));
    } else {
        DrawPoly(center, booster == BOOST_SPEED ? 6 : booster == BOOST_SHRINK ? 4 : 8,
                 size * 0.36f, angle, Fade(accent, alpha));
    }
    Color core = ColorLerp(accent, WHITE, 0.62f);
    LightBloom(center, size * 0.24f, accent, power * 0.62f);
    LightBloom(center, size * 0.10f, core, power * 0.77f);
}

/* [Use of AI] Codex helped add animated booster reveals and lighting for each pickup type. */
void ArtBoosterPickup(Texture2D atlas, Booster booster, Vector2 center, float size, float clock)
{
    Color accent = ArtBoosterColor(booster);
    Color glint = ColorLerp(accent, WHITE, 0.45f);
    float power = BoosterPower(booster, clock);
    float edge = fmaxf(0.7f, size * 0.025f);
    /* Separate the broad floor reflection from the much smaller emissive core. */
    LightBloom(center, size * 1.46f, accent, power * 0.43f);
    LightBloom(Offset(center, 0, size * 0.36f), size * 0.98f, accent, power * 0.34f);
    ArtBooster(atlas, booster, center, size, clock, 1);

    if (booster == BOOST_SPEED) {
        for (int i = 0; i < 6; ++i) {
            float angle = clock * 4.0f + i * PI / 3;
            float radius = size * (0.35f + (i % 2) * 0.18f);
            Vector2 tip = Offset(center, cosf(angle) * radius, sinf(angle) * radius);
            Vector2 trail = Offset(tip, sinf(angle) * size * 0.19f, -cosf(angle) * size * 0.19f);
            HotStreak(trail, tip, edge, glint, power * 0.85f);
        }
    } else if (booster == BOOST_SHRINK) {
        for (int i = 0; i < 4; ++i) {
            float angle = PI * (0.25f + i * 0.50f);
            Vector2 a = Offset(center, cosf(angle) * size * 0.39f, sinf(angle) * size * 0.39f);
            Vector2 b = Offset(center, cosf(angle) * size * 0.67f, sinf(angle) * size * 0.67f);
            LightBloom(a, size * 0.21f, accent, power * 0.65f);
            HotStreak(a, b, edge, glint, power * 0.68f);
        }
    } else if (booster == BOOST_LIFE) {
        for (int i = 0; i < 7; ++i) {
            float age = fmodf(clock * 1.15f + i * 0.381966f, 1);
            float x = sinf(i * 2.399963f + age) * size * (0.27f + age * 0.34f);
            Vector2 mote = Offset(center, x, size * (0.25f - age * 0.83f));
            float intensity = fmaxf(0, sinf(PI * age)) * power;
            LightBloom(mote, size * 0.15f, accent, intensity * 0.53f);
            DrawCircleV(mote, edge, Fade(glint, intensity));
        }
    }
}

void ArtSurface(Texture2D atlas, SurfaceArt surface, Rectangle target, Color tint)
{
    if (!IsTextureValid(atlas)) return;
    Rectangle source = AtlasCell(atlas, surface % 2, surface / 2, 2, 2);
    DrawTexturePro(atlas, source, target, (Vector2){0, 0}, 0, tint);
}

/* Repeat the floor at a fixed grid scale and crop the patches at the board edges. */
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

static void BrakeWake(Vector2 head, Vector2 forward, float cell, float elapsed)
{
    const Color vapor = {134, 220, 247, 255};
    const Color white = {225, 253, 255, 255};
    LightBloom(head, cell * 1.35f, vapor, 0.33f);
    for (int band = 0; band < 3; ++band) {
        float phase = fmodf(elapsed * 1.6f + band / 3.0f, 1);
        float radius = cell * (0.38f + 0.72f * phase);
        float alpha = (1 - phase) * 0.76f;
        Vector2 center = FacePoint(head, forward, -cell * (0.10f + 0.9f * phase), 0);
        LightBloom(center, radius * 1.05f, vapor, alpha * 0.28f);
        for (int i = -7; i < 7; ++i) {
            float a = i * 0.19f, b = a + 0.19f;
            Vector2 start = FacePoint(center, forward, cosf(a) * radius * 0.64f, sinf(a) * radius);
            Vector2 end = FacePoint(center, forward, cosf(b) * radius * 0.64f, sinf(b) * radius);
            HotStreak(start, end, fmaxf(0.7f, cell * 0.027f), white, alpha);
        }
    }
    for (int i = 0; i < 14; ++i) {
        float phase = fmodf(elapsed * 2.1f + i * 0.381966f, 1);
        float side = (i % 2 ? 1.0f : -1.0f) * cell * (0.30f + (i % 5) * 0.095f + phase * 0.26f);
        Vector2 a = FacePoint(head, forward, -cell * (1.6f * phase + 0.12f), side);
        Vector2 b = FacePoint(a, forward, cell * (0.12f + phase * 0.34f), -side * 0.06f);
        HotStreak(a, b, fmaxf(0.6f, cell * 0.019f), vapor, (1 - phase) * 0.74f);
    }
}

static void LightTrail(Vector2 head, Vector2 forward, float cell, float elapsed)
{
    const Color gold = {255, 205, 86, 255};
    const Color core = {255, 250, 209, 255};
    for (int i = 0; i < 5; ++i) {
        Vector2 spill = FacePoint(head, forward, -cell * i * 0.48f, 0);
        LightBloom(spill, cell * (1.12f - 0.10f * i), gold, 0.57f - 0.087f * i);
    }
    for (int i = -6; i <= 6; ++i) {
        float q = (float)i;
        float phase = fmodf(elapsed * 6.5f + (i + 6) * 0.381966f, 1.0f);
        float length = cell * (0.95f + 1.7f * phase);
        Vector2 start = FacePoint(head, forward, -length, q * cell * 0.112f);
        Vector2 end = FacePoint(head, forward, cell * (0.57f - fabsf(q) * 0.10f), q * cell * 0.043f);
        HotStreak(start, end, fmaxf(0.65f, cell * (i == 0 ? 0.071f : 0.023f)),
                  i % 3 == 0 ? core : gold, i == 0 ? 0.96f : 0.48f + 0.34f * phase);
    }
    Vector2 focus = FacePoint(head, forward, cell * 0.27f, 0);
    LightBloom(focus, cell * 0.48f, core, 0.89f);
    HotStreak(FacePoint(focus, forward, 0, -cell * 0.49f),
              FacePoint(focus, forward, 0, cell * 0.49f), fmaxf(0.7f, cell * 0.023f), core, 0.85f);
}

static void RamPlating(Vector2 head, Vector2 forward, float cell, float elapsed)
{
    const Color violet = {169, 140, 255, 255};
    const Color white = {237, 224, 255, 255};
    Vector2 center = FacePoint(head, forward, cell * 0.20f, 0);
    LightBloom(center, cell * 1.32f, violet, 0.50f);
    for (int layer = 0; layer < 3; ++layer) {
        float phase = fmodf(elapsed * 1.8f + layer / 3.0f, 1.0f);
        float radius = cell * (0.47f + 0.55f * phase);
        float alpha = 1 - phase;
        for (int i = -5; i < 5; ++i) {
            float a = i * 0.23f, b = a + 0.21f;
            Vector2 start = FacePoint(center, forward, cosf(a) * radius, sinf(a) * radius);
            Vector2 end = FacePoint(center, forward, cosf(b) * radius, sinf(b) * radius);
            DrawLineEx(start, end, fmaxf(1, cell * 0.09f), Fade((Color){35, 24, 56, 255}, alpha * 0.74f));
            HotStreak(start, end, fmaxf(0.6f, cell * 0.028f), i % 3 == 0 ? white : violet, alpha * 0.93f);
        }
    }
    for (int i = 0; i < 12; ++i) {
        float phase = fmodf(elapsed * 2.8f + i * 0.381966f, 1.0f);
        float side = (i % 2 ? 1.0f : -1.0f) * cell * (0.20f + (i % 6) * 0.10f + phase * 0.30f);
        Vector2 start = FacePoint(center, forward, cell * (0.72f - phase * 1.8f), side);
        Vector2 end = FacePoint(start, forward, cell * 0.23f, -side * 0.09f);
        HotStreak(start, end, fmaxf(0.6f, cell * 0.025f), i % 3 ? violet : white, (1 - phase) * 0.93f);
    }
}

/* [Self-authored] These effects represent the three distinct Space abilities from the pilot redesign. */
void ArtPilotAbility(Pilot pilot, Vector2 head, Direction facing, float cell, float elapsed)
{
    Vector2 forward = Forward(facing);
    switch (pilot) {
        case PILOT_COIL: BrakeWake(head, forward, cell, elapsed); break;
        case PILOT_GLINT: LightTrail(head, forward, cell, elapsed); break;
        case PILOT_AEGIS: RamPlating(head, forward, cell, elapsed); break;
        case PILOT_COUNT: break;
    }
}

/* A phase streak runs through an intact wall. A shatter leaves outward-moving debris. */
/* [Use of AI] The visual refresh added the phase streak and Stonebreaker's debris effect. */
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
    const Color mineral = {183, 162, 201, 255};
    const Vector2 forward = Forward(facing);
    float fade = 1 - progress;
    float spread = cell * (0.18f + 1.68f * progress);
    LightBloom(center, cell * (0.62f + 0.92f * progress), mineral, 0.65f * fade);
    for (int i = 0; i < 20; ++i) {
        float angle = i * 2.399963f;
        float travel = spread * (0.36f + (i % 5) * 0.14f);
        Vector2 rock = FacePoint(center, forward, cosf(angle) * travel + progress * cell * 0.45f, sinf(angle) * travel);
        float size = cell * (0.09f + (i % 4) * 0.035f) * (1 - progress * 0.54f);
        float spin = i * 39 + progress * 225;
        if (i % 3 == 0) LightBloom(rock, size * 3.6f, mineral, fade * 0.34f);
        DrawPoly(rock, 3 + i % 2, size, spin, Fade((Color){53, 42, 63, 255}, fade));
        DrawPolyLinesEx(rock, 3 + i % 2, size, spin, fmaxf(0.6f, cell * 0.016f), Fade(mineral, fade * 0.91f));
        Vector2 spark = Offset(rock, cosf(angle) * cell * 0.21f, sinf(angle) * cell * 0.21f);
        if (i % 2 == 0) HotStreak(rock, spark, fmaxf(0.7f, cell * 0.022f), WHITE, fade * fade);
    }
}

/* Give an unlocked hatch a steady visual signal with a soft pulsing glow. */
/* [Self-authored] The Iron Viper chase introduced the walk-in gold hatch as the finale's finish. */
void ArtExitDoor(Texture2D atlas, Vector2 center, float size, float clock, bool open)
{
    const Color gold = {255, 183, 62, 255};
    const Color core = {255, 248, 187, 255};
    const Color steel = {96, 111, 127, 255};
    float edge = fmaxf(1, size * 0.045f);
    Rectangle casing = {center.x - size * 0.39f, center.y - size * 0.41f,
                        size * 0.78f, size * 0.82f};
    float pulse = 0.79f + 0.21f * sinf(clock * 4.1f);
    if (open) {
        LightBloom(center, size * 1.45f, gold, 0.63f * pulse);
        LightBloom(Offset(center, 0, size * 0.43f), size * 1.12f, gold, 0.38f * pulse);
    }
    if (IsTextureValid(atlas)) {
        ArtSurface(atlas, SURFACE_DOOR, (Rectangle){center.x - size * 0.50f, center.y - size * 0.50f,
                                                   size, size}, open ? WHITE : steel);
    } else {
        DrawRectangleRounded(casing, 0.20f, 6, (Color){41, 38, 35, 255});
    }
    DrawRectangleRoundedLinesEx(casing, 0.19f, 6, edge, open ? core : steel);
    if (!open) {
        DrawLineEx(Offset(center, -size * 0.27f, 0), Offset(center, size * 0.27f, 0),
                   edge * 2, (Color){24, 28, 33, 255});
        LightBloom(center, size * 0.27f, (Color){237, 82, 66, 255}, 0.73f);
        DrawCircleV(center, fmaxf(1, size * 0.065f), (Color){255, 102, 78, 255});
        return;
    }
    LightBloom(center, size * 0.71f, gold, pulse * 0.88f);
    LightBloom(center, size * 0.32f, core, 0.92f);
    HotStreak(Offset(center, -size * 0.34f, 0), Offset(center, size * 0.34f, 0), edge * 1.35f, core, 0.98f);
    HotStreak(Offset(center, 0, -size * 0.31f), Offset(center, 0, size * 0.31f), edge, core, 0.91f);
    for (int i = 0; i < 9; ++i) {
        float age = fmodf(clock * 0.83f + i * 0.381966f, 1);
        float angle = i * 2.399963f;
        float reach = size * (0.26f + 0.82f * age);
        Vector2 spark = Offset(center, cosf(angle) * reach, sinf(angle) * reach);
        Vector2 trail = Offset(spark, -cosf(angle) * size * 0.10f, -sinf(angle) * size * 0.10f);
        HotStreak(trail, spark, edge * 0.65f, i % 2 ? gold : core, fmaxf(0, sinf(age * PI)));
    }
}

static Vector2 BossPoint(Vector2 center, Vector2 forward, float radius, float x, float y)
{
    return FacePoint(center, forward, radius * x, radius * y);
}

static void BossEye(Vector2 center, Vector2 forward, float radius, int side, bool magma, float clock)
{
    const Color halo = magma ? (Color){255, 73, 12, 255} : (Color){40, 166, 255, 255};
    const Color iris = magma ? (Color){255, 154, 37, 255} : (Color){106, 231, 255, 255};
    const Color core = magma ? (Color){255, 227, 145, 255} : (Color){227, 253, 255, 255};
    float pulse = 0.91f + 0.09f * sinf(clock * 4.6f + (magma ? 0 : 1.3f));
    LightBloom(center, radius * 0.58f, halo, pulse * 0.86f);
    Vector2 start = BossPoint(center, forward, radius, -0.19f, side * 0.05f);
    Vector2 end = BossPoint(center, forward, radius, 0.19f, -side * 0.09f);
    HotStreak(start, end, fmaxf(1.8f, radius * 0.20f), iris, pulse);
    DrawCircleV(center, fmaxf(1.05f, radius * 0.105f), core);
}

/* [Use of AI] Codex helped integrate Viper textures and align the eye lights with the sprites. */
void ArtBossHead(Texture2D atlas, int boss, Direction direction, Vector2 center, float radius, Color edge, float clock)
{
    const Vector2 forward = Forward(direction);
    bool magma = boss == BOSS_IRON;
    if (IsTextureValid(atlas)) {
        DrawCircleGradient((int)center.x, (int)center.y, radius * 1.61f,
                           Fade(BLACK, 0.70f), Fade(BLACK, 0));
        AtlasSprite(atlas, AtlasCell(atlas, boss, 0, 2, 1), center,
                    radius * 3.42f, direction * 90.0f - 90, WHITE);
        /* Align the light with the painted eye sockets as the head rotates. */
        for (int side = -1; side <= 1; side += 2) {
            Vector2 eye = BossPoint(center, forward, radius, magma ? 0.62f : 0.56f,
                                    side * (magma ? 0.49f : 0.32f));
            BossEye(eye, forward, radius, side, magma, clock);
        }
        return;
    }
    const Color shadow = {27, 14, 26, 255};
    const Color steel = ColorLerp(shadow, edge, 0.30f);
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

        Vector2 eye = BossPoint(center, forward, radius, 0.40f, side * 0.37f);
        BossEye(eye, forward, radius, side, magma, clock);
        DrawLineEx(BossPoint(center, forward, radius, 0.70f, side * 0.36f),
                   BossPoint(center, forward, radius, 1.24f, side * 0.28f), stroke * 1.5f, RAYWHITE);
    }
    DrawPoly(BossPoint(center, forward, radius, -0.42f, 0), 4, radius * 0.26f, angle, edge);
    DrawPoly(BossPoint(center, forward, radius, -0.42f, 0), 4, radius * 0.14f, angle, RAYWHITE);
}

/* [Self-authored] The original chase design warns the player about a pursuer's marked next cell. */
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

/* Use an outlined tile for the warning so it reads differently from active fire or ice. */
/* [Use of AI] Fire and ice warnings distinguish a coming attack from an active hazard. */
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

/* Animate the vortex inside the portal ring rather than animating the whole sprite. */
void ArtGate(Texture2D atlas, Vector2 center, float size, float clock)
{
    const Color violet = {192, 121, 255, 255}, cyan = {136, 232, 255, 255};
    float phase = fmodf(clock * 124.0f, 360.0f);
    float pulse = 0.55f + 0.20f * sinf(clock * 6.6f);
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.79f,
                       Fade(violet, pulse * 0.79f), Fade(violet, 0));
    DrawCircleV(center, size * 0.43f, (Color){24, 13, 51, 255});
    DrawCircleGradient((int)center.x, (int)center.y, size * 0.37f,
                       Fade(cyan, pulse * 0.91f), Fade(violet, 0.05f));
    for (int i = 0; i < 5; ++i) {
        float radius = size * (0.047f + i * 0.059f);
        float start = 340 - phase * (1.50f - 0.17f * i) + i * 60;
        DrawRing(center, radius, radius + fmaxf(0.9f, size * 0.038f), start, start + 132, 14,
                 Fade(ColorLerp(cyan, violet, i * 0.23f), 0.89f - i * 0.075f));
    }
    if (IsTextureValid(atlas)) {
        AtlasSprite(atlas, AtlasCell(atlas, 2, 0, 3, 2), center, size * 1.19f, 0, WHITE);
    } else {
        DrawRing(center, size * 0.42f, size * 0.50f, 0, 360, 32, violet);
    }
    for (int i = 0; i < 9; ++i) {
        float angle = clock * 4.4f + i * 2.39996f;
        float radius = size * (0.55f + (i % 3) * 0.063f);
        Vector2 light = Offset(center, cosf(angle) * radius, sinf(angle) * radius);
        Vector2 tail = Offset(center, cosf(angle - 0.13f) * radius, sinf(angle - 0.13f) * radius);
        DrawLineEx(light, tail, fmaxf(0.6f, size * 0.034f), Fade(i % 3 ? violet : cyan, pulse));
    }
}

/* Use a cross for a blocked exit and reserve the arrow for a usable route. */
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

/* The speed-strip highlights animate at different rates to reinforce the pace change. */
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
