// =============================================================
//  main.cpp — entry point + main loop
//
//  Phase 2: read the grid map from level1.txt and display it
//           top-down. Walls bright, empty cells black. Show P/E positions.
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"

// Draw the map top-down. (Will be reused as the minimap in Phase 5.)
static void DrawMap2D(const Map& map)
{
    // Compute tile pixel size so the whole map fits on screen (keep tiles square).
    int tileW = SCREEN_WIDTH  / map.width;
    int tileH = SCREEN_HEIGHT / map.height;
    int tile  = (tileW < tileH) ? tileW : tileH;

    // Center the map on screen.
    int offX = (SCREEN_WIDTH  - tile * map.width)  / 2;
    int offY = (SCREEN_HEIGHT - tile * map.height) / 2;

    // 1) draw wall tiles
    for (int y = 0; y < map.height; ++y)
    {
        for (int x = 0; x < static_cast<int>(map.rows[y].size()); ++x)
        {
            if (map.rows[y][x] == '#')
                DrawRectangle(offX + x * tile, offY + y * tile, tile, tile, RAYWHITE);
        }
    }

    // 2) exit (E) — green tile
    DrawRectangle(offX + map.exitX * tile, offY + map.exitY * tile, tile, tile, GREEN);

    // 3) player start (P) — red dot (replaced by real movement in Phase 3)
    DrawCircle(offX + map.playerStartX * tile + tile / 2,
               offY + map.playerStartY * tile + tile / 2,
               tile * 0.30f, RED);

    // 4) faint grid lines — help distinguish cells
    Color gridColor = Fade(GRAY, 0.35f);
    for (int x = 0; x <= map.width; ++x)
        DrawLine(offX + x * tile, offY, offX + x * tile, offY + tile * map.height, gridColor);
    for (int y = 0; y <= map.height; ++y)
        DrawLine(offX, offY + y * tile, offX + tile * map.width, offY + y * tile, gridColor);
}

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);

    // Make assets/ resolve relative to the executable regardless of cwd.
    // Switch working directory to the executable's location.
    ChangeDirectory(GetApplicationDirectory());

    // load map
    Map map = LoadMapFromFile(MAP_PATH);
    if (map.valid)
        TraceLog(LOG_INFO, "MAP: loaded %dx%d, P=(%d,%d) E=(%d,%d)",
                 map.width, map.height,
                 map.playerStartX, map.playerStartY, map.exitX, map.exitY);
    else
        TraceLog(LOG_WARNING, "MAP: failed to load '%s'", MAP_PATH);

    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(BLACK);

            if (map.valid)
            {
                DrawMap2D(map);
                DrawText("Phase 2: 2D Map (top-down)", 10, 10, 20, RAYWHITE);
            }
            else
            {
                DrawText("Map load failed!", 20, 20, 30, RED);
                DrawText(TextFormat("Looked for: %s", MAP_PATH), 20, 60, 20, GRAY);
                DrawText("Put the 'assets' folder next to rayquest.exe", 20, 90, 20, GRAY);
            }

            DrawFPS(SCREEN_WIDTH - 90, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
