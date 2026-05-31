// =============================================================
//  raycaster.cpp — raycasting (DDA)
// =============================================================

#include "raycaster.h"
#include "config.h"
#include "raylib.h"
#include <cmath>

// Colors (will be refined in Phase 5)
static const Color CEILING_COLOR = { 45, 45, 60, 255 };   // dark blue-grey ceiling
static const Color FLOOR_COLOR   = { 70, 60, 50, 255 };   // dark brown floor
static const Color WALL_COLOR    = { 200, 200, 210, 255 }; // light grey wall

float CastRay(const Map& map, float posX, float posY,
              float rayDirX, float rayDirY, int& side)
{
    int mapX = static_cast<int>(posX);
    int mapY = static_cast<int>(posY);

    // distance the ray travels to cross one grid cell
    float deltaDistX = (rayDirX == 0.0f) ? 1e30f : fabsf(1.0f / rayDirX);
    float deltaDistY = (rayDirY == 0.0f) ? 1e30f : fabsf(1.0f / rayDirY);

    int stepX, stepY;
    float sideDistX, sideDistY;

    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0f - posX) * deltaDistX; }
    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0f - posY) * deltaDistY; }

    // DDA: advance one grid step at a time toward the nearest boundary until we hit a wall
    side = 0;
    int guard = 0;
    while (guard++ < 10000)
    {
        if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
        else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }

        if (IsWall(map, mapX, mapY)) break;
    }

    float perp = ...; // perpendicular wall distance (camera-plane based, no fisheye)
    float perp = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
    return (perp < 0.0001f) ? 0.0001f : perp;
}

void RenderView(const Player& player, const Map& map)
{
    // ceiling (top half) / floor (bottom half)
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT / 2, CEILING_COLOR);
    DrawRectangle(0, SCREEN_HEIGHT / 2, SCREEN_WIDTH, SCREEN_HEIGHT / 2, FLOOR_COLOR);

    // camera direction + plane (plane length = tan(FOV/2) -> determines FOV)
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);   // DEG2RAD provided by raylib
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;

    // one ray per screen column
    for (int x = 0; x < SCREEN_WIDTH; ++x)
    {
        // -1 (left edge) .. +1 (right edge)
        float cameraX = 2.0f * x / SCREEN_WIDTH - 1.0f;
        float rayDirX = dirX + planeX * cameraX;
        float rayDirY = dirY + planeY * cameraX;

        int side;
        float perpDist = CastRay(map, player.x, player.y, rayDirX, rayDirY, side);

        // wall slice height inversely proportional to distance
        int lineHeight = static_cast<int>(SCREEN_HEIGHT / perpDist);
        int drawStart = -lineHeight / 2 + SCREEN_HEIGHT / 2;
        int drawEnd   =  lineHeight / 2 + SCREEN_HEIGHT / 2;
        if (drawStart < 0) drawStart = 0;
        if (drawEnd >= SCREEN_HEIGHT) drawEnd = SCREEN_HEIGHT - 1;

        // wall colour: darken horizontal faces for depth; also dim with distance
        Color c = WALL_COLOR;
        if (side == 1) { c.r /= 2; c.g /= 2; c.b /= 2; }
        float shade = 1.0f / (1.0f + perpDist * 0.08f);   // distance falloff
        c.r = static_cast<unsigned char>(c.r * shade);
        c.g = static_cast<unsigned char>(c.g * shade);
        c.b = static_cast<unsigned char>(c.b * shade);

        DrawLine(x, drawStart, x, drawEnd, c);
    }
}
