#ifndef RAYCASTER_H
#define RAYCASTER_H

// =============================================================
//  raycaster.h — core rendering (responsibility: view/distance math + dark background)
//
//  In this game the walls are invisible. RenderView only draws the dark background
//  and fills the per-column wall distance (z-buffer). Walls are revealed only by
//  spray (paint). ProjectPoint / the z-buffer handle occlusion for the spray and
//  the exit beacon. Reference: Lode Vandevenne, "Raycasting Tutorial".
// =============================================================

#include "map.h"
#include "player.h"

// Result of a single ray
struct RayHit
{
    float perpDist;    // perpendicular distance from the camera (no fisheye)
    int   side;        // 0 = vertical face (x side), 1 = horizontal face (y side)
    int   mapX, mapY;  // the wall cell the ray hit
    float hitX, hitY;  // exact world coordinate where the wall was hit
};

// Cast a ray from (posX,posY) along (rayDirX,rayDirY) to a wall via DDA. raylib-free (testable).
RayHit CastRayHit(const Map& map, float posX, float posY, float rayDirX, float rayDirY);

// Simple version for when only perpDist is needed.
float CastRay(const Map& map, float posX, float posY, float rayDirX, float rayDirY, int& side);

// Draw the dark background and fill the per-column wall distance into zbuffer[x].
// (The walls themselves are not drawn — they only show through spray.)
void RenderView(const Player& player, const Map& map, float* zbuffer);

// Project a world point (wx,wy) to the screen. Returns true if in front of the camera.
//   screenX: horizontal screen position, depth: camera depth, scale: pixels per world unit at that depth
bool ProjectPoint(const Player& player, float wx, float wy,
                  float& screenX, float& depth, float& scale);

// Draw the exit as a glowing green marker (hidden when a wall is in the way).
void DrawExitBeacon(const Player& player, const Map& map, const float* zbuffer);

#endif // RAYCASTER_H
