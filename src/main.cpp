// =============================================================
//  main.cpp — entry point + main loop
//
//  Phase 3: move the player with WASD, rotate with arrows, on the random maze.
//           Wall collision. Show player dot and facing line top-down.
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"
#include "player.h"

#include <ctime>
#include <cmath>

// Compute the tile size and top-left offset so map and player share the same coordinate frame.
static void GetMapLayout(const Map& map, int& tile, int& offX, int& offY)
{
    int tileW = SCREEN_WIDTH  / map.width;
    int tileH = SCREEN_HEIGHT / map.height;
    tile = (tileW < tileH) ? tileW : tileH;   // keep tiles square
    offX = (SCREEN_WIDTH  - tile * map.width)  / 2;
    offY = (SCREEN_HEIGHT - tile * map.height) / 2;
}

// Draw the map top-down. (Will be reused as the minimap in Phase 5.)
static void DrawMap2D(const Map& map)
{
    int tile, offX, offY;
    GetMapLayout(map, tile, offX, offY);

    // wall tiles
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < static_cast<int>(map.rows[y].size()); ++x)
            if (map.rows[y][x] == '#')
                DrawRectangle(offX + x * tile, offY + y * tile, tile, tile, RAYWHITE);

    // exit (E) — green tile
    DrawRectangle(offX + map.exitX * tile, offY + map.exitY * tile, tile, tile, GREEN);

    // faint grid lines
    Color gridColor = Fade(GRAY, 0.35f);
    for (int x = 0; x <= map.width; ++x)
        DrawLine(offX + x * tile, offY, offX + x * tile, offY + tile * map.height, gridColor);
    for (int y = 0; y <= map.height; ++y)
        DrawLine(offX, offY + y * tile, offX + tile * map.width, offY + y * tile, gridColor);
}

// Draw the player (red dot) and facing line (yellow) on the map.
static void DrawPlayer2D(const Player& player, const Map& map)
{
    int tile, offX, offY;
    GetMapLayout(map, tile, offX, offY);

    float px = offX + player.x * tile;
    float py = offY + player.y * tile;

    // facing direction line
    DrawLine(static_cast<int>(px),
             static_cast<int>(py),
             static_cast<int>(px + cosf(player.angle) * tile * 0.9f),
             static_cast<int>(py + sinf(player.angle) * tile * 0.9f),
             YELLOW);

    // player dot
    DrawCircle(static_cast<int>(px), static_cast<int>(py), tile * 0.25f, RED);
}

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);

    unsigned int seed = static_cast<unsigned int>(time(nullptr));
    Map map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);

    Player player;
    InitPlayer(player, map);

    while (!WindowShouldClose())
    {
        // R: new maze + reset player start position
        if (IsKeyPressed(KEY_R))
        {
            seed = seed * 1664525u + 1013904223u;
            map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);
            InitPlayer(player, map);
        }

        UpdatePlayer(player, map);

        BeginDrawing();
            ClearBackground(BLACK);

            DrawMap2D(map);
            DrawPlayer2D(player, map);

            DrawText("Phase 3: WASD move, < > turn", 10, 10, 20, RAYWHITE);
            DrawText("R: new maze    ESC: quit", 10, 32, 18, GRAY);
            DrawFPS(SCREEN_WIDTH - 90, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
