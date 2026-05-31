// =============================================================
//  main.cpp — entry point + main loop
//
//  Phase 4: render a first-person 3D view via raycasting.
//           Mouse + WASD to move/look. Corner minimap (M toggle).
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"
#include "player.h"
#include "raycaster.h"

#include <ctime>
#include <cmath>

// Draw a small minimap in a corner (walls/exit/player/facing line).
static void DrawMinimap(const Map& map, const Player& player, int originX, int originY, int tile)
{
    // semi-transparent background
    DrawRectangle(originX, originY, tile * map.width, tile * map.height, Fade(BLACK, 0.55f));

    // walls
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < static_cast<int>(map.rows[y].size()); ++x)
            if (map.rows[y][x] == '#')
                DrawRectangle(originX + x * tile, originY + y * tile, tile, tile, Fade(RAYWHITE, 0.85f));

    // exit (E)
    DrawRectangle(originX + map.exitX * tile, originY + map.exitY * tile, tile, tile, GREEN);

    // player + facing line
    float px = originX + player.x * tile;
    float py = originY + player.y * tile;
    DrawLine(static_cast<int>(px), static_cast<int>(py),
             static_cast<int>(px + cosf(player.angle) * tile * 1.6f),
             static_cast<int>(py + sinf(player.angle) * tile * 1.6f), YELLOW);
    DrawCircle(static_cast<int>(px), static_cast<int>(py), tile * 0.45f, RED);

    // border
    DrawRectangleLines(originX, originY, tile * map.width, tile * map.height, Fade(RAYWHITE, 0.5f));
}

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    DisableCursor();   // lock and hide cursor -> FPS mouse look

    unsigned int seed = static_cast<unsigned int>(time(nullptr));
    Map map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);

    Player player;
    InitPlayer(player, map);

    bool showMinimap = true;
    const int MINIMAP_TILE = 8;   // minimap tile size in pixels

    while (!WindowShouldClose())
    {
        // input: R (new maze), M (minimap toggle)
        if (IsKeyPressed(KEY_R))
        {
            seed = seed * 1664525u + 1013904223u;
            map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);
            InitPlayer(player, map);
        }
        if (IsKeyPressed(KEY_M)) showMinimap = !showMinimap;

        UpdatePlayer(player, map);

        BeginDrawing();
            ClearBackground(BLACK);

            // first-person 3D view
            RenderView(player, map);

            // minimap (top-left)
            if (showMinimap)
                DrawMinimap(map, player, 10, 40, MINIMAP_TILE);

            // HUD
            DrawText("Phase 4: Raycasting 3D", 10, 10, 20, RAYWHITE);
            DrawText("WASD move  Mouse/< > turn  R new  M map  ESC quit",
                     10, SCREEN_HEIGHT - 24, 18, RAYWHITE);
            DrawFPS(SCREEN_WIDTH - 90, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
