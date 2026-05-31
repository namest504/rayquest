// =============================================================
//  main.cpp — entry point + main loop
//
//  Game: a maze in the dark. Walls are invisible. Holding the mouse sprays
//  Game: a maze in the dark. Walls are invisible. Holding the mouse sprays
// =============================================================

#include "raylib.h"
#include "config.h"
#include "map.h"
#include "player.h"
#include "raycaster.h"
#include "paint.h"
#include "game.h"

#include <ctime>
#include <cmath>

// Corner minimap (off by default, toggled by a hidden combo — a navigation aid)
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

// Screen center (crosshair) — where the spray comes out. The outer circle shows the spread radius.
static void DrawCrosshair(float spread)
{
    int cx = SCREEN_WIDTH / 2;
    int cy = SCREEN_HEIGHT / 2;
    DrawCircleLines(cx, cy, spread, Fade(RAYWHITE, 0.25f));   // spray range indicator
    DrawLine(cx - 8, cy, cx + 8, cy, Fade(RAYWHITE, 0.7f));
    DrawLine(cx, cy - 8, cx, cy + 8, Fade(RAYWHITE, 0.7f));
}

static void DrawClearOverlay(const GameState& game)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));

    const char* title = "ESCAPED!";
    int ts = 48;
    DrawText(title, SCREEN_WIDTH / 2 - MeasureText(title, ts) / 2,
             SCREEN_HEIGHT / 2 - 70, ts, GREEN);

    const char* timeStr = TextFormat("Time: %.1f s", game.clearTime);
    int ms = 28;
    DrawText(timeStr, SCREEN_WIDTH / 2 - MeasureText(timeStr, ms) / 2, SCREEN_HEIGHT / 2, ms, RAYWHITE);

    const char* bestStr = TextFormat("Best: %.1f s", game.bestTime);
    DrawText(bestStr, SCREEN_WIDTH / 2 - MeasureText(bestStr, ms) / 2, SCREEN_HEIGHT / 2 + 34, ms, GOLD);

    const char* hint = "Press R for a new maze";
    int hs = 22;
    DrawText(hint, SCREEN_WIDTH / 2 - MeasureText(hint, hs) / 2, SCREEN_HEIGHT / 2 + 80, hs, LIGHTGRAY);
}

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    DisableCursor();

    unsigned int seed = static_cast<unsigned int>(time(nullptr));
    Map map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);

    Player player;
    InitPlayer(player, map);

    GameState game;
    StartLevel(game);

    PaintSystem paint;

    static float zbuffer[SCREEN_WIDTH];   // wall distance per screen column (for occlusion)

    bool showMinimap = false;
    bool mapComboPrev = false;   // previous-frame state of the hidden minimap combo
    const int MINIMAP_TILE = 8;

    while (!WindowShouldClose())
    {
        // R: new maze + reset all state
        if (IsKeyPressed(KEY_R))
        {
            seed = seed * 1664525u + 1013904223u;
            map = GenerateMaze(MAZE_COLS, MAZE_ROWS, seed);
            InitPlayer(player, map);
            StartLevel(game);
            ClearPaint(paint);
        }
        // Hidden feature: pressing Ctrl + Shift + M together toggles the minimap
        bool mapCombo = IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_LEFT_SHIFT) && IsKeyDown(KEY_M);
        if (mapCombo && !mapComboPrev) showMinimap = !showMinimap;
        mapComboPrev = mapCombo;

        // Mouse wheel: adjust spray spread (reversed — scroll up to narrow)
        // Mouse wheel: adjust spray spread (reversed — scroll up to narrow)
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f)
        {
            paint.spread -= wheel * SPRAY_SPREAD_STEP;
            if (paint.spread < SPRAY_SPREAD_MIN) paint.spread = SPRAY_SPREAD_MIN;
            if (paint.spread > SPRAY_SPREAD_MAX) paint.spread = SPRAY_SPREAD_MAX;
        }

        if (!game.cleared)
        {
            UpdatePlayer(player, map);
            // Left click: spray / right click: erase (remove visible dots inside the aim circle)
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))  Spray(paint, player, map);
            if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) Erase(paint, player, zbuffer);
        }

        UpdateGame(game, player, map);

        BeginDrawing();
            ClearBackground(BLACK);

            RenderView(player, map, zbuffer);     // dark background + z-buffer
            DrawExitBeacon(player, map, zbuffer); // green exit marker
            DrawPaint(paint, player, zbuffer);    // walls revealed by spray

            if (showMinimap)
                DrawMinimap(map, player, 10, 40, MINIMAP_TILE);

            DrawCrosshair(paint.spread);

            // HUD
            DrawText(TextFormat("Time: %.1f s", ElapsedTime(game)),
                     SCREEN_WIDTH / 2 - 60, 10, 24, RAYWHITE);
            DrawText("LMB:spray  RMB:erase  Wheel:spread  WASD:move  Mouse:look  R:new maze",
                     10, SCREEN_HEIGHT - 24, 18, Fade(RAYWHITE, 0.8f));
            DrawFPS(SCREEN_WIDTH - 90, 10);

            if (game.cleared)
                DrawClearOverlay(game);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
