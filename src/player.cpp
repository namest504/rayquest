// =============================================================
//  player.cpp — player movement / rotation
// =============================================================

#include "player.h"
#include "config.h"
#include "raylib.h"
#include <cmath>

void InitPlayer(Player& player, const Map& map)
{
    player.x = map.playerStartX + 0.5f;   // cell center
    player.y = map.playerStartY + 0.5f;
    player.angle = 0.0f;                   // facing east
    player.pitch = 0.0f;                   // looking straight ahead (horizon centered)
}

// Can the player (radius PLAYER_RADIUS) stand at (x, y) without touching a wall?
static bool CanStand(const Map& map, float x, float y)
{
    const float r = PLAYER_RADIUS;
    return !IsWall(map, static_cast<int>(x - r), static_cast<int>(y))
        && !IsWall(map, static_cast<int>(x + r), static_cast<int>(y))
        && !IsWall(map, static_cast<int>(x), static_cast<int>(y - r))
        && !IsWall(map, static_cast<int>(x), static_cast<int>(y + r));
}

void MovePlayer(Player& player, const Map& map, float forward, float strafe)
{
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    // Vector perpendicular (to the right) of the look direction — used for strafing
    float perpX = -dirY;
    float perpY = dirX;

    float dx = dirX * forward + perpX * strafe;
    float dy = dirY * forward + perpY * strafe;

    // Check the x and y axes separately so the player slides along walls instead of sticking.
    if (CanStand(map, player.x + dx, player.y)) player.x += dx;
    if (CanStand(map, player.x, player.y + dy)) player.y += dy;
}

void UpdatePlayer(Player& player, const Map& map)
{
    float dt = GetFrameTime();   // seconds since last frame — keeps speed frame-rate independent

    // Horizontal rotation: mouse left/right + arrow keys
    player.angle += GetMouseDelta().x * MOUSE_SENS;
    if (IsKeyDown(KEY_LEFT))  player.angle -= ROT_SPEED * dt;
    if (IsKeyDown(KEY_RIGHT)) player.angle += ROT_SPEED * dt;

    // Vertical look: mouse up = look up (horizon moves down). Clamped to a range.
    player.pitch -= GetMouseDelta().y * MOUSE_SENS_PITCH;
    if (player.pitch >  PITCH_MAX) player.pitch =  PITCH_MAX;
    if (player.pitch < -PITCH_MAX) player.pitch = -PITCH_MAX;

    // Gather movement input (W/S forward-back, A/D strafe)
    float forward = 0.0f;
    float strafe  = 0.0f;
    if (IsKeyDown(KEY_W)) forward += 1.0f;
    if (IsKeyDown(KEY_S)) forward -= 1.0f;
    if (IsKeyDown(KEY_D)) strafe  += 1.0f;
    if (IsKeyDown(KEY_A)) strafe  -= 1.0f;

    // Normalize so diagonal movement isn't faster, then apply speed * time
    float len = sqrtf(forward * forward + strafe * strafe);
    if (len > 0.0001f)
    {
        float step = MOVE_SPEED * dt;
        MovePlayer(player, map, (forward / len) * step, (strafe / len) * step);
    }
}
