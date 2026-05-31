// =============================================================
//  paint.cpp — spray paint
//
//  Emits lots of small dots around the crosshair (screen center). The vertical
//  spread is mapped against the hit wall's on-screen height so it lands where you
//  look. Dots are never removed (they keep accumulating).
// =============================================================

#include "paint.h"
#include "raycaster.h"
#include "config.h"
#include <cmath>

// Random float in 0.0 .. 1.0
static float Rand01()
{
    return GetRandomValue(0, 10000) / 10000.0f;
}

// Add a dot (stop adding if the cap is reached, keeping existing dots)
static void AddSplat(PaintSystem& paint, const Splat& s)
{
    if (static_cast<int>(paint.splats.size()) < SPLAT_SOFT_CAP)
        paint.splats.push_back(s);
}

void Spray(PaintSystem& paint, const Player& player, const Map& map)
{
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;

    int horizon = SCREEN_HEIGHT / 2 + static_cast<int>(player.pitch);

    // The crosshair is fixed at screen center, independent of pitch.
    // (Looking up moves the horizon down -> the crosshair points higher on the wall -> vertical aim is reflected.)
    const float aimX = SCREEN_WIDTH  / 2.0f;
    const float aimY = SCREEN_HEIGHT / 2.0f;

    for (int i = 0; i < SPRAY_PER_FRAME; ++i)
    {
        // Random target point inside a disk around the crosshair (spread = wheel-controlled radius)
        float ang = Rand01() * 2.0f * PI;
        float rad = sqrtf(Rand01()) * paint.spread;
        float tx = aimX + cosf(ang) * rad;
        float ty = aimY + sinf(ang) * rad;
        if (tx < 0 || tx >= SCREEN_WIDTH) continue;

        float cameraX = 2.0f * tx / SCREEN_WIDTH - 1.0f;
        RayHit hit = CastRayHit(map, player.x, player.y,
                                dirX + planeX * cameraX,
                                dirY + planeY * cameraX);
        if (hit.perpDist < 0.05f) continue;

        // Make the wall tall (WALL_H) to widen the vertical range -> looking up/down still hits a wall surface.
        // Make the wall tall (WALL_H) to widen the vertical range -> looking up/down still hits a wall surface.
        // Make the wall tall (WALL_H) to widen the vertical range -> looking up/down still hits a wall surface.
        // Make the wall tall (WALL_H) to widen the vertical range -> looking up/down still hits a wall surface.
        float fullH = WALL_H * (SCREEN_HEIGHT / hit.perpDist);
        float top = horizon - fullH / 2.0f;
        float v = (ty - top) / fullH;             // 0 (top) .. 1 (bottom)
        // Drop particles outside the wall range. (Not clamped to the edge, so corners
        //  don't form a dense straight line — they scatter and fade naturally.)
        if (v < 0.0f || v > 1.0f) continue;

        Splat s;
        s.x = hit.hitX;
        s.y = hit.hitY;
        s.z = 1.0f - v;                           // 0 = floor, 1 = ceiling

        // Bright blue-white (easy to see in the dark), with slight brightness variation
        unsigned char b = static_cast<unsigned char>(200 + GetRandomValue(0, 55));
        s.color = { static_cast<unsigned char>(b * 0.8f), b, b, 255 };

        AddSplat(paint, s);
    }
}

void DrawPaint(const PaintSystem& paint, const Player& player, const float* zbuffer)
{
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;
    float invDet = 1.0f / (planeX * dirY - dirX * planeY);

    int horizon = SCREEN_HEIGHT / 2 + static_cast<int>(player.pitch);

    for (const Splat& s : paint.splats)
    {
        float dx = s.x - player.x;
        float dy = s.y - player.y;

        float tX = invDet * (dirY * dx - dirX * dy);
        float tY = invDet * (-planeY * dx + planeX * dy);   // depth
        if (tY <= 0.05f) continue;

        float sx = (SCREEN_WIDTH / 2.0f) * (1.0f + tX / tY);
        int col = static_cast<int>(sx);
        if (col < 0 || col >= SCREEN_WIDTH) continue;
        if (tY > zbuffer[col] + 0.05f) continue;   // hidden behind a wall

        float scale = SCREEN_HEIGHT / tY;
        int sy = horizon + static_cast<int>((0.5f - s.z) * WALL_H * scale);

        // Small dot (1..3px depending on distance)
        int px = static_cast<int>(scale * SPLAT_WORLD_R + 0.5f);
        if (px < 1) px = 1;
        if (px > SPLAT_MAX_PX) px = SPLAT_MAX_PX;

        DrawRectangle(col - px / 2, sy - px / 2, px, px, s.color);
    }
}

void Erase(PaintSystem& paint, const Player& player, const float* zbuffer)
{
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;
    float invDet = 1.0f / (planeX * dirY - dirX * planeY);
    int horizon = SCREEN_HEIGHT / 2 + static_cast<int>(player.pitch);

    const float cx = SCREEN_WIDTH  / 2.0f;
    const float cy = SCREEN_HEIGHT / 2.0f;
    const float r2 = paint.spread * paint.spread;   // eraser radius = spray spread (aim circle)

    // Erase visible (not wall-occluded) dots inside the aim circle; compact the rest forward.
    size_t w = 0;
    for (size_t i = 0; i < paint.splats.size(); ++i)
    {
        const Splat& s = paint.splats[i];
        bool erase = false;

        float dx = s.x - player.x;
        float dy = s.y - player.y;
        float tX = invDet * (dirY * dx - dirX * dy);
        float tY = invDet * (-planeY * dx + planeX * dy);
        if (tY > 0.05f)
        {
            float sx = (SCREEN_WIDTH / 2.0f) * (1.0f + tX / tY);
            int col = static_cast<int>(sx);
            if (col >= 0 && col < SCREEN_WIDTH && tY <= zbuffer[col] + 0.05f)
            {
                float scale = SCREEN_HEIGHT / tY;
                float sy = horizon + (0.5f - s.z) * WALL_H * scale;
                float ex = sx - cx, ey = sy - cy;
                if (ex * ex + ey * ey <= r2) erase = true;
            }
        }

        if (!erase) paint.splats[w++] = s;
    }
    paint.splats.resize(w);
}

void ClearPaint(PaintSystem& paint)
{
    paint.splats.clear();
}
