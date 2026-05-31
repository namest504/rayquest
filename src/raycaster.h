#ifndef RAYCASTER_H
#define RAYCASTER_H

// =============================================================
//  raycaster.h — core rendering (responsibility: draw the first-person 3D view)
//
//  Raycasting: fire one ray per screen column via DDA,
//  measure the distance to the wall and draw a taller bar the closer it is.
//  the exit beacon. Reference: Lode Vandevenne, "Raycasting Tutorial".
// =============================================================

#include "map.h"
#include "player.h"

// Cast a ray from (posX,posY) along (rayDirX,rayDirY) to the nearest wall;
// returns the perpendicular (fisheye-corrected) distance.
// side: 0 = vertical face (x side), 1 = horizontal face (y side).
// Does not depend on raylib, so it is unit-testable on its own.
float CastRay(const Map& map, float posX, float posY,
              float rayDirX, float rayDirY, int& side);

// Draw the first-person 3D view across the full screen.
void RenderView(const Player& player, const Map& map);

#endif // RAYCASTER_H
