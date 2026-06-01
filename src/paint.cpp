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

// Add a dot (no count limit — they keep accumulating)
static void AddSplat(PaintSystem& paint, const Splat& s)
{
    paint.splats.push_back(s);
}

void Spray(PaintSystem& paint, const Player& player, const Map& map)
{
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int horizon = sh / 2 + static_cast<int>(player.pitch);

    const float aimX = sw / 2.0f;
    const float aimY = sh / 2.0f;

    for (int i = 0; i < SPRAY_PER_FRAME; ++i)
    {
        float ang = Rand01() * 2.0f * PI;
        float rad = sqrtf(Rand01()) * paint.spread;
        float tx = aimX + cosf(ang) * rad;
        float ty = aimY + sinf(ang) * rad;
        if (tx < 0 || tx >= sw) continue;

        float cameraX = 2.0f * tx / sw - 1.0f;
        RayHit hit = CastRayHit(map, player.x, player.y,
                                dirX + planeX * cameraX,
                                dirY + planeY * cameraX);
        if (hit.perpDist < 0.05f) continue;

        float fullH = WALL_H * (sh / hit.perpDist);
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

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int horizon = sh / 2 + static_cast<int>(player.pitch);

    for (const Splat& s : paint.splats)
    {
        float dx = s.x - player.x;
        float dy = s.y - player.y;

        float tX = invDet * (dirY * dx - dirX * dy);
        float tY = invDet * (-planeY * dx + planeX * dy);
        if (tY <= 0.05f) continue;

        float sx = (sw / 2.0f) * (1.0f + tX / tY);
        int col = static_cast<int>(sx);
        if (col < 0 || col >= sw) continue;
        if (tY > zbuffer[col] + 0.05f) continue;

        float scale = sh / tY;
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
    int sw2 = GetScreenWidth();
    int sh2 = GetScreenHeight();
    int horizon = sh2 / 2 + static_cast<int>(player.pitch);

    const float cx = sw2 / 2.0f;
    const float cy = sh2 / 2.0f;
    const float r2 = paint.spread * paint.spread;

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
            float sx = (sw2 / 2.0f) * (1.0f + tX / tY);
            int col = static_cast<int>(sx);
            if (col >= 0 && col < sw2 && tY <= zbuffer[col] + 0.05f)
            {
                float scale = sh2 / tY;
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
