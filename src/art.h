#ifndef SIGNAL_COIL_ART_H
#define SIGNAL_COIL_ART_H

#include "game.h"
#include "raylib.h"

Color ArtPilotColor(Pilot pilot);
void ArtPilotHead(Texture2D atlas, Pilot pilot, Direction direction, Vector2 center, float radius, Color color);
/* Keep the player skin IDs aligned with Pilot and follow them with the two boss skins. */
/* [Use of AI] These skin IDs cover the atlas-backed bodies added in the serpent art update. */
typedef enum {
    SKIN_COIL = PILOT_COIL, SKIN_GLINT = PILOT_GLINT, SKIN_AEGIS = PILOT_AEGIS,
    SKIN_MAGMA = PILOT_COUNT, SKIN_FROST
} SerpentSkin;
/* Start, center and end describe one bend. The endpoint widths let it taper. */
void ArtSerpentSection(Texture2D atlas, SerpentSkin skin, Vector2 start, Vector2 center, Vector2 end,
                       float start_width, float end_width, Color tint);
Color ArtBoosterColor(Booster booster);
void ArtBooster(Texture2D atlas, Booster booster, Vector2 center, float size, float clock, float alpha);
void ArtBoosterPickup(Texture2D atlas, Booster booster, Vector2 center, float size, float clock);
void ArtCargo(Texture2D atlas, Vector2 center, float size, float clock);
/* Names follow the four cells of the interface material atlas. */
typedef enum { SURFACE_BACKDROP, SURFACE_PANEL, SURFACE_BUTTON, SURFACE_DOOR } SurfaceArt;
void ArtSurface(Texture2D atlas, SurfaceArt surface, Rectangle target, Color tint);
void ArtArenaFloor(Texture2D atlas, Rectangle bounds, float cell, bool chase);
void ArtWallFeedback(Vector2 center, Direction facing, float cell, float progress, bool shattered);
/* [Self-authored] The view calls this for the distinct Space abilities from the pilot redesign. */
void ArtPilotAbility(Pilot pilot, Vector2 head, Direction facing, float cell, float elapsed);
void ArtRock(Texture2D atlas, Vector2 center, float size, float clock);
void ArtGate(Texture2D atlas, Vector2 center, float size, float clock);
void ArtGateArrow(Vector2 center, float size, Direction direction, bool blocked);
/* [Self-authored] Draw the walk-in hatch from the original chase-finale design. */
void ArtExitDoor(Texture2D atlas, Vector2 center, float size, float clock, bool open);
void ArtBossHead(Texture2D atlas, int boss, Direction direction, Vector2 center, float radius, Color accent, float clock);
void ArtBossWarning(Vector2 center, float size, float clock, Color accent);
/* These IDs select the columns of the elemental effects atlas. */
/* [Use of AI] These sprites come from the elemental art update. */
typedef enum { ELEMENT_CRYSTAL, ELEMENT_LAVA, ELEMENT_METEOR } ElementSprite;
void ArtElement(Texture2D atlas, ElementSprite sprite, Vector2 center, float size, Color tint);
void ArtBossAttack(Texture2D atlas, Vector2 center, float size, float clock, bool frost, bool warning);
Color ArtZoneColor(Tile tile);
void ArtZone(Texture2D atlas, Vector2 center, float size, Tile tile, float clock);
void ArtBoundary(Rectangle board, Color signal);

#endif
