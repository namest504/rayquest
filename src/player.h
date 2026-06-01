#ifndef PLAYER_H
#define PLAYER_H

// =============================================================
//  player.h — player state (responsibility: position/facing + input-driven movement)
//
//  Coordinates are floats in 'tile' units. e.g. x=1.5, y=1.5 is the center of cell (1,1).
//  angle is the look direction (radians). 0 = +x (east), increasing clockwise.
// =============================================================

#include "map.h"

struct Player
{
    float x = 1.5f;      // tile coordinate (cell center)
    float y = 1.5f;
    float angle = 0.0f;  // horizontal look direction (radians)
    float pitch = 0.0f;  // vertical look offset (pixels). positive = looking up (fake pitch)
};

// Place the player at the center of the start cell (P) and reset facing.
void InitPlayer(Player& player, const Map& map);

// Apply forward/back (forward) and left/right strafe with wall-collision checks.
// Distance unit is 'tiles'. Does not depend on raylib, so it is unit-testable on its own.
// Returns true when the player pushed into a wall head-on (barely moved despite intent).
bool MovePlayer(Player& player, const Map& map, float forward, float strafe);

// Read input (WASD/arrows) each frame and update the player. (uses raylib input)
// Returns true if the player bumped into a wall this frame.
bool UpdatePlayer(Player& player, const Map& map);

#endif // PLAYER_H
