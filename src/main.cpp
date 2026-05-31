// =============================================================
//  main.cpp — entry point + main loop
//
//  Phase 2: generate a random maze at startup and display it top-down.
//           Press R to generate a new maze instantly.
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"

#include <ctime>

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

    // 4) faint grid lines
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

    // Use the current time as the initial seed so each run is different.
    unsigned int seed = static_cast<unsigned int>(time(nullptr));
    Map map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);
    TraceLog(LOG_INFO, "MAZE: %dx%d tiles, seed=%u", map.width, map.height, seed);

    while (!WindowShouldClose())
    {
        // R: generate a new maze (advance the seed with an LCG step)
        if (IsKeyPressed(KEY_R))
        {
            seed = seed * 1664525u + 1013904223u;   // LCG step for next seed
            map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);
            TraceLog(LOG_INFO, "MAZE regenerated, seed=%u", seed);
        }

        BeginDrawing();
            ClearBackground(BLACK);

            DrawMap2D(map);

            DrawText("Phase 2: Random Maze (top-down)", 10, 10, 20, RAYWHITE);
            DrawText("R: new maze    ESC: quit", 10, 32, 18, GRAY);
            DrawFPS(SCREEN_WIDTH - 90, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
