// =============================================================
//  raycaster.cpp — raycasting (DDA) + projection + exit beacon
// =============================================================

#include "raycaster.h"
#include "config.h"
#include "raylib.h"
#include <cmath>

// Total darkness: both ceiling and floor are pure black, so the horizon is invisible.
// (Walls are revealed only by spray.)
static const Color CEILING_DARK = { 0, 0, 0, 255 };
static const Color FLOOR_DARK   = { 0, 0, 0, 255 };

RayHit CastRayHit(const Map& map, float posX, float posY, float rayDirX, float rayDirY)
{
    RayHit hit;
    int mapX = static_cast<int>(posX);
    int mapY = static_cast<int>(posY);

    float deltaDistX = (rayDirX == 0.0f) ? 1e30f : fabsf(1.0f / rayDirX);
    float deltaDistY = (rayDirY == 0.0f) ? 1e30f : fabsf(1.0f / rayDirY);

    int stepX, stepY;
    float sideDistX, sideDistY;
    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0f - posX) * deltaDistX; }
    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0f - posY) * deltaDistY; }

    int side = 0;
    int guard = 0;
    while (guard++ < 10000)
    {
        if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
        else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }
        if (IsWall(map, mapX, mapY)) break;
    }

    float perp = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
    if (perp < 0.0001f) perp = 0.0001f;

    hit.perpDist = perp;
    hit.side = side;
    hit.mapX = mapX;
    hit.mapY = mapY;
    // Exact hit point: pos + rayDir * perp (works thanks to the un-normalized rayDir and how perp is defined)
    hit.hitX = posX + rayDirX * perp;
    hit.hitY = posY + rayDirY * perp;
    return hit;
}

float CastRay(const Map& map, float posX, float posY, float rayDirX, float rayDirY, int& side)
{
    RayHit h = CastRayHit(map, posX, posY, rayDirX, rayDirY);
    side = h.side;
    return h.perpDist;
}

void RenderView(const Player& player, const Map& map, float* zbuffer)
{
    // Horizon = screen center + vertical look (pitch)
    int horizon = SCREEN_HEIGHT / 2 + static_cast<int>(player.pitch);
    int hClamp = horizon;
    if (hClamp < 0) hClamp = 0;
    if (hClamp > SCREEN_HEIGHT) hClamp = SCREEN_HEIGHT;

    // Dark ceiling/floor (walls are not drawn)
    DrawRectangle(0, 0, SCREEN_WIDTH, hClamp, CEILING_DARK);
    DrawRectangle(0, hClamp, SCREEN_WIDTH, SCREEN_HEIGHT - hClamp, FLOOR_DARK);

    // Camera direction + plane
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;

    // Record only the wall distance per screen column into the z-buffer (walls aren't drawn)
    for (int x = 0; x < SCREEN_WIDTH; ++x)
    {
        float cameraX = 2.0f * x / SCREEN_WIDTH - 1.0f;
        int side;
        zbuffer[x] = CastRay(map, player.x, player.y,
                             dirX + planeX * cameraX,
                             dirY + planeY * cameraX, side);
    }
}

bool ProjectPoint(const Player& player, float wx, float wy,
                  float& screenX, float& depth, float& scale)
{
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;

    float dx = wx - player.x;
    float dy = wy - player.y;

    float invDet = 1.0f / (planeX * dirY - dirX * planeY);
    float tX = invDet * (dirY * dx - dirX * dy);
    float tY = invDet * (-planeY * dx + planeX * dy);   // camera depth

    if (tY <= 0.05f) return false;   // behind / too close

    screenX = (SCREEN_WIDTH / 2.0f) * (1.0f + tX / tY);
    depth   = tY;
    scale   = SCREEN_HEIGHT / tY;
    return true;
}

void DrawExitBeacon(const Player& player, const Map& map, const float* zbuffer)
{
    float ex = map.exitX + 0.5f;
    float ey = map.exitY + 0.5f;

    float sx, depth, scale;
    if (!ProjectPoint(player, ex, ey, sx, depth, scale)) return;

    int col = static_cast<int>(sx);
    if (col < 0 || col >= SCREEN_WIDTH) return;
    if (depth > zbuffer[col] + 0.05f) return;   // hidden if a wall is in front

    int horizon = SCREEN_HEIGHT / 2 + static_cast<int>(player.pitch);
    float yFloor = horizon + 0.5f * WALL_H * scale;   // floor
    float yTop   = horizon - 0.5f * WALL_H * scale;   // up to the top of the tall wall (long pillar)

    Vector2 a = { sx, yTop };
    Vector2 b = { sx, yFloor };

    // Outer glow first, then the bright core
    float core = scale * 0.10f;
    if (core < 2.0f) core = 2.0f;
    DrawLineEx(a, b, core * 3.0f, Fade(GREEN, 0.10f));
    DrawLineEx(a, b, core * 1.8f, Fade(GREEN, 0.20f));
    DrawLineEx(a, b, core,        Fade(GREEN, 0.90f));
}
