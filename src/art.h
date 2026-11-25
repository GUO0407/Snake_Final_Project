#ifndef SIGNAL_COIL_ART_H
#define SIGNAL_COIL_ART_H

#include "game.h"
#include "raylib.h"

Color ArtPilotColor(Pilot pilot);
void ArtPilotHead(Pilot pilot, Direction direction, Vector2 center, float radius, Color color);
void ArtRock(Vector2 center, float size, float clock);
void ArtGate(Vector2 center, float size, float clock);
void ArtGateArrow(Vector2 center, float size, Direction direction, bool blocked);
void ArtExitDoor(Vector2 center, float size, float clock);
void ArtBossHead(Direction direction, Vector2 center, float radius, Color accent);
void ArtBossWarning(Vector2 center, float size, float clock, Color accent);
typedef enum { ELEMENT_CRYSTAL, ELEMENT_LAVA, ELEMENT_METEOR } ElementSprite;
void ArtElement(Texture2D atlas, ElementSprite sprite, Vector2 center, float size, Color tint);
void ArtBossAttack(Texture2D atlas, Vector2 center, float size, float clock, bool frost, bool warning);
Color ArtZoneColor(Tile tile);
void ArtZone(Vector2 center, float size, Tile tile);
void ArtBoundary(Rectangle board, Color signal);

#endif
