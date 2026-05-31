#ifndef PAINT_H
#define PAINT_H

// =============================================================
//  paint.h — spray paint (responsibility: store and draw paint dots)
//
//  Spray reveals the walls in the dark. Each dot (Splat) is stored as the wall
//  surface's world position (x,y) plus a height (z, 0=floor .. 1=ceiling), and is
//  projected onto the screen like a sprite at render time (the z-buffer hides dots
//  behind walls).
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"
#include "player.h"
#include <vector>

struct Splat
{
    float x, y;   // world position on the wall surface
    float z;      // height (0 = floor, 1 = ceiling)
    Color color;
};

struct PaintSystem
{
    std::vector<Splat> splats;            // dots are never removed; they keep accumulating
    float spread = SPRAY_SPREAD_DEFAULT;  // spray spread radius (screen pixels) — adjusted with the mouse wheel
};

// Emit one burst around the crosshair (SPRAY_PER_FRAME dots). Call every frame while held.
void Spray(PaintSystem& paint, const Player& player, const Map& map);

// Draw all paint dots (dots hidden behind walls are skipped via the zbuffer).
void DrawPaint(const PaintSystem& paint, const Player& player, const float* zbuffer);

// Erase visible paint dots inside the aim circle (spread radius) — right-mouse eraser.
void Erase(PaintSystem& paint, const Player& player, const float* zbuffer);

// Clear all paint (when starting a new maze).
void ClearPaint(PaintSystem& paint);

#endif // PAINT_H
