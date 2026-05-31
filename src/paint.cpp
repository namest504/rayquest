// =============================================================
//  paint.cpp — spray paint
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

// Add a dot to the ring buffer (overwrites the oldest when MAX_SPLATS is reached)
static void AddSplat(PaintSystem& paint, const Splat& s)
{
    if (static_cast<int>(paint.splats.size()) < MAX_SPLATS)
        paint.splats.push_back(s);
    else
    {
        paint.splats[paint.next] = s;
        paint.next = (paint.next + 1) % MAX_SPLATS;
    }
}

void Spray(PaintSystem& paint, const Player& player, const Map& map)
{
    // Camera direction + plane
    float dirX = cosf(player.angle);
    float dirY = sinf(player.angle);
    float planeLen = tanf((FOV_DEG * DEG2RAD) / 2.0f);
    float planeX = -dirY * planeLen;
    float planeY =  dirX * planeLen;

    int horizon = SCREEN_HEIGHT / 2 + static_cast<int>(player.pitch);

    for (int i = 0; i < SPRAY_PER_FRAME; ++i)
    {
        // random target point inside a disk around the crosshair
        float ang = Rand01() * 2.0f * PI;
        float rad = sqrtf(Rand01()) * SPRAY_SCREEN_RADIUS;   // sqrt -> uniform disk distribution
        float tx = SCREEN_WIDTH / 2.0f + cosf(ang) * rad;
        float ty = horizon + sinf(ang) * rad;

        if (tx < 0 || tx >= SCREEN_WIDTH) continue;

        // fire the ray for that screen column to find the wall hit
        float cameraX = 2.0f * tx / SCREEN_WIDTH - 1.0f;
        RayHit hit = CastRayHit(map, player.x, player.y,
                                dirX + planeX * cameraX,
                                dirY + planeY * cameraX);
        if (hit.perpDist < 0.05f) continue;

        // check if ty falls within that column's wall slice -> determines hit height
        float lineHeight = SCREEN_HEIGHT / hit.perpDist;
        float top = horizon - lineHeight / 2.0f;
        if (ty < top || ty > top + lineHeight) continue;   // missed the wall (ceiling/floor)

        float v = (ty - top) / lineHeight;   // 0 (top) .. 1 (bottom)
        Splat s;
        s.x = hit.hitX;
        s.y = hit.hitY;
        s.z = 1.0f - v;   // 0=floor, 1=ceiling
        s.r = SPLAT_RADIUS_MIN + Rand01() * (SPLAT_RADIUS_MAX - SPLAT_RADIUS_MIN);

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
        int sy = horizon + static_cast<int>((0.5f - s.z) * scale);
        float sr = s.r * scale;
        if (sr < 1.0f) sr = 1.0f;
        if (sr > 40.0f) sr = 40.0f;   // cap size to avoid huge dots when very close

        DrawCircle(col, sy, sr, s.color);
    }
}

void ClearPaint(PaintSystem& paint)
{
    paint.splats.clear();
    paint.next = 0;
}
