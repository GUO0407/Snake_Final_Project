#ifndef SIGNAL_COIL_ART_H
#define SIGNAL_COIL_ART_H

#include "game.h"
#include "raylib.h"

Color ArtPilotColor(Pilot pilot);
void ArtPilotHead(Texture2D atlas, Pilot pilot, Direction direction, Vector2 center, float radius, Color color);
void ArtBodySegment(Pilot pilot, Vector2 center, float radius, float angle, Color color);
Color ArtBoosterColor(Booster booster);
void ArtBooster(Texture2D atlas, Booster booster, Vector2 center, float size, float clock, float alpha);
typedef enum { SURFACE_BACKDROP, SURFACE_PANEL, SURFACE_BUTTON, SURFACE_DOOR } SurfaceArt;
void ArtSurface(Texture2D atlas, SurfaceArt surface, Rectangle target, Color tint);
void ArtArenaFloor(Texture2D atlas, Rectangle bounds, float cell, bool chase);
void ArtWallFeedback(Vector2 center, Direction facing, float cell, float progress, bool shattered);
void ArtLightTrail(Vector2 head, Direction facing, float size, float clock);
void ArtRock(Texture2D atlas, Vector2 center, float size, float clock);
void ArtGate(Texture2D atlas, Vector2 center, float size, float clock);
void ArtGateArrow(Vector2 center, float size, Direction direction, bool blocked);
void ArtExitDoor(Texture2D atlas, Vector2 center, float size, float clock);
void ArtBossHead(Texture2D atlas, int boss, Direction direction, Vector2 center, float radius, Color accent);
void ArtBossScale(int boss, Vector2 center, float size, Color accent, float clock);
void ArtBossWarning(Vector2 center, float size, float clock, Color accent);
typedef enum { ELEMENT_CRYSTAL, ELEMENT_LAVA, ELEMENT_METEOR } ElementSprite;
void ArtElement(Texture2D atlas, ElementSprite sprite, Vector2 center, float size, Color tint);
void ArtBossAttack(Texture2D atlas, Vector2 center, float size, float clock, bool frost, bool warning);
Color ArtZoneColor(Tile tile);
void ArtZone(Texture2D atlas, Vector2 center, float size, Tile tile, float clock);
void ArtBoundary(Rectangle board, Color signal);

#endif
