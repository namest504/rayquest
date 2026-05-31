// =============================================================
//  main.cpp — entry point + main loop
//
//  Phase 4 + game elements:
//   - raycasting first-person 3D view (mouse left/right=turn, up/down=look)
//   - reaching exit (E) clears the level + timer / best time
//   - corner minimap (M toggle)
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"
#include "player.h"
#include "raycaster.h"
#include "game.h"

#include <ctime>
#include <cmath>

// Draw a small minimap in a corner (walls/exit/player/facing line).
static void DrawMinimap(const Map& map, const Player& player, int originX, int originY, int tile)
{
    DrawRectangle(originX, originY, tile * map.width, tile * map.height, Fade(BLACK, 0.55f));

    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < static_cast<int>(map.rows[y].size()); ++x)
            if (map.rows[y][x] == '#')
                DrawRectangle(originX + x * tile, originY + y * tile, tile, tile, Fade(RAYWHITE, 0.85f));

    DrawRectangle(originX + map.exitX * tile, originY + map.exitY * tile, tile, tile, GREEN);

    float px = originX + player.x * tile;
    float py = originY + player.y * tile;
    DrawLine(static_cast<int>(px), static_cast<int>(py),
             static_cast<int>(px + cosf(player.angle) * tile * 1.6f),
             static_cast<int>(py + sinf(player.angle) * tile * 1.6f), YELLOW);
    DrawCircle(static_cast<int>(px), static_cast<int>(py), tile * 0.45f, RED);

    DrawRectangleLines(originX, originY, tile * map.width, tile * map.height, Fade(RAYWHITE, 0.5f));
}

// Overlay shown at screen center when the maze is cleared.
static void DrawClearOverlay(const GameState& game)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.5f));

    const char* title = "MAZE CLEARED!";
    int ts = 48;
    DrawText(title, SCREEN_WIDTH / 2 - MeasureText(title, ts) / 2,
             SCREEN_HEIGHT / 2 - 70, ts, GREEN);

    const char* timeStr = TextFormat("Time: %.1f s", game.clearTime);
    int ms = 28;
    DrawText(timeStr, SCREEN_WIDTH / 2 - MeasureText(timeStr, ms) / 2,
             SCREEN_HEIGHT / 2, ms, RAYWHITE);

    const char* bestStr = TextFormat("Best: %.1f s", game.bestTime);
    DrawText(bestStr, SCREEN_WIDTH / 2 - MeasureText(bestStr, ms) / 2,
             SCREEN_HEIGHT / 2 + 34, ms, GOLD);

    const char* hint = "Press R for a new maze";
    int hs = 22;
    DrawText(hint, SCREEN_WIDTH / 2 - MeasureText(hint, hs) / 2,
             SCREEN_HEIGHT / 2 + 80, hs, LIGHTGRAY);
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

    GameState game;
    StartLevel(game);

    bool showMinimap = true;
    const int MINIMAP_TILE = 8;

    while (!WindowShouldClose())
    {
        // R: new maze + reset player and timer
        if (IsKeyPressed(KEY_R))
        {
            seed = seed * 1664525u + 1013904223u;
            map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);
            InitPlayer(player, map);
            StartLevel(game);
        }
        if (IsKeyPressed(KEY_M)) showMinimap = !showMinimap;

        // only move before clearing (freeze on clear)
        if (!game.cleared)
            UpdatePlayer(player, map);

        UpdateGame(game, player, map);

        BeginDrawing();
            ClearBackground(BLACK);

            RenderView(player, map);                 // first-person 3D

            if (showMinimap)
                DrawMinimap(map, player, 10, 40, MINIMAP_TILE);

            // HUD
            DrawText("Phase: Raycasting 3D + Goal", 10, 10, 20, RAYWHITE);
            DrawText(TextFormat("Time: %.1f s", ElapsedTime(game)),
                     SCREEN_WIDTH / 2 - 60, 10, 24, RAYWHITE);
            DrawText("WASD move  Mouse look  R new  M map  ESC quit",
                     10, SCREEN_HEIGHT - 24, 18, RAYWHITE);
            DrawFPS(SCREEN_WIDTH - 90, 10);

            if (game.cleared)
                DrawClearOverlay(game);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
