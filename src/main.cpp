// =============================================================
//  main.cpp — entry point + main loop
//
//  Game: a maze in the dark. Walls are invisible. Holding the mouse sprays
//        paint onto the walls, revealing their shape. Head for the green
//        marker (the exit) and find your way out.
// =============================================================

#include "raylib.h"
#include "config.h"
#include "settings.h"
#include "map.h"
#include "player.h"
#include "raycaster.h"
#include "paint.h"
#include "game.h"

#include <ctime>
#include <cmath>
#include <vector>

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

static void DrawCrosshair(float spread)
{
    int cx = GetScreenWidth()  / 2;
    int cy = GetScreenHeight() / 2;
    DrawCircleLines(cx, cy, spread, Fade(RAYWHITE, 0.25f));
    DrawLine(cx - 8, cy, cx + 8, cy, Fade(RAYWHITE, 0.7f));
    DrawLine(cx, cy - 8, cx, cy + 8, Fade(RAYWHITE, 0.7f));
}

static void DrawClearOverlay(const GameState& game)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.6f));

    const char* title = "ESCAPED!";
    int ts = 48;
    DrawText(title, sw / 2 - MeasureText(title, ts) / 2, sh / 2 - 70, ts, GREEN);

    const char* timeStr = TextFormat("Time: %.1f s", game.clearTime);
    int ms = 28;
    DrawText(timeStr, sw / 2 - MeasureText(timeStr, ms) / 2, sh / 2,      ms, RAYWHITE);

    const char* bestStr = TextFormat("Best: %.1f s", game.bestTime);
    DrawText(bestStr, sw / 2 - MeasureText(bestStr, ms) / 2, sh / 2 + 34, ms, GOLD);

    const char* hint = "Press R for a new maze";
    int hs = 22;
    DrawText(hint, sw / 2 - MeasureText(hint, hs) / 2, sh / 2 + 80, hs, LIGHTGRAY);
}

// ---- Settings overlay ---------------------------------------------------

// Draws one button. Returns true if clicked this frame.
static bool SettingsBtn(const char* label, int cx, int cy, int bw, int bh, bool active)
{
    Rectangle r = { (float)(cx - bw / 2), (float)(cy - bh / 2), (float)bw, (float)bh };
    bool hover  = CheckCollisionPointRec(GetMousePosition(), r);

    Color bg  = active ? (Color){ 25, 90, 25, 220 }
              : hover  ? (Color){ 55, 55, 75, 200 }
                       : (Color){ 32, 32, 48, 200 };
    Color brd = active ? GREEN : (hover ? RAYWHITE : Fade(RAYWHITE, 0.35f));

    DrawRectangleRec(r, bg);
    DrawRectangleLinesEx(r, 1.5f, brd);
    int ts = 18;
    DrawText(label, cx - MeasureText(label, ts) / 2, cy - ts / 2, ts,
             active ? GREEN : RAYWHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Draws the settings overlay and mutates settings. Returns true when the user clicks Close.
static bool DrawSettingsOverlay(Settings& s, std::vector<float>& zbuffer)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.72f));

    // Panel
    const int PW = 520, PH = 370;
    int px = sw / 2 - PW / 2;
    int py = sh / 2 - PH / 2;
    DrawRectangle(px, py, PW, PH, (Color){ 18, 20, 30, 245 });
    DrawRectangleLines(px, py, PW, PH, Fade(RAYWHITE, 0.55f));

    // Title
    const char* title = "SETTINGS";
    DrawText(title, sw / 2 - MeasureText(title, 26) / 2, py + 14, 26, RAYWHITE);
    DrawLine(px + 20, py + 50, px + PW - 20, py + 50, Fade(RAYWHITE, 0.2f));

    // Button geometry: 3-button rows have centers at sw/2 - 168, sw/2, sw/2 + 168
    //                  2-button rows have centers at sw/2 - 90,  sw/2 + 90
    const int BW = 144, BH = 30;

    // ---- Resolution ----
    int ry = py + 68;
    DrawText("Resolution", px + 20, ry, 18, Fade(RAYWHITE, 0.65f));
    for (int i = 0; i < NUM_RES_PRESETS; ++i)
    {
        bool sel = (s.resIdx == i && !s.fullscreen);
        int bx   = sw / 2 + (i - 1) * 168;  // i=0 → -168, i=1 → 0, i=2 → +168
        if (SettingsBtn(RESOLUTION_PRESETS[i].label, bx, ry + 32, BW, BH, sel))
        {
            if (s.fullscreen) { ToggleFullscreen(); s.fullscreen = false; }
            s.resIdx = i;
            SetWindowSize(RESOLUTION_PRESETS[i].width, RESOLUTION_PRESETS[i].height);
            zbuffer.assign(GetScreenWidth(), 0.0f);
        }
    }

    // ---- Display mode ----
    ry = py + 148;
    DrawText("Display", px + 20, ry, 18, Fade(RAYWHITE, 0.65f));
    if (SettingsBtn("Windowed", sw / 2 - 90, ry + 32, BW, BH, !s.fullscreen))
    {
        if (s.fullscreen)
        {
            ToggleFullscreen();
            s.fullscreen = false;
            SetWindowSize(RESOLUTION_PRESETS[s.resIdx].width, RESOLUTION_PRESETS[s.resIdx].height);
            zbuffer.assign(GetScreenWidth(), 0.0f);
        }
    }
    if (SettingsBtn("Fullscreen", sw / 2 + 90, ry + 32, BW, BH, s.fullscreen))
    {
        if (!s.fullscreen)
        {
            int mon = GetCurrentMonitor();
            SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon));
            ToggleFullscreen();
            s.fullscreen = true;
            zbuffer.assign(GetScreenWidth(), 0.0f);
        }
    }

    // ---- Difficulty ----
    ry = py + 228;
    DrawText("Difficulty  (applies on new maze)", px + 20, ry, 18, Fade(RAYWHITE, 0.65f));
    for (int i = 0; i < 3; ++i)
    {
        bool sel = (static_cast<int>(s.difficulty) == i);
        int bx   = sw / 2 + (i - 1) * 168;
        if (SettingsBtn(DIFFICULTY_LABELS[i], bx, ry + 32, BW, BH, sel))
            s.difficulty = static_cast<Difficulty>(i);
    }

    // ---- Close ----
    DrawLine(px + 20, py + PH - 56, px + PW - 20, py + PH - 56, Fade(RAYWHITE, 0.2f));
    bool close = SettingsBtn("Close", sw / 2, py + PH - 28, 120, 30, false);
    DrawText("Tab: close", px + 20, py + PH - 22, 15, Fade(RAYWHITE, 0.35f));
    return close;
}

// ---- Main ---------------------------------------------------------------

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);
    DisableCursor();

    Settings settings;

    unsigned int seed = static_cast<unsigned int>(time(nullptr));
    MazeConfig mazeCfg = MazeConfigFor(settings.difficulty);
    Map map = GenerateMaze(mazeCfg, seed);

    Player player;
    InitPlayer(player, map);

    GameState game;
    StartLevel(game);

    PaintSystem paint;

    std::vector<float> zbuffer(SCREEN_WIDTH, 0.0f);

    bool showSettings  = false;
    bool showMinimap   = false;
    bool mapComboPrev  = false;
    const int MINIMAP_TILE = 8;

    while (!WindowShouldClose())
    {
        // Ensure zbuffer matches current screen width (guards against any 1-frame resize lag)
        if (static_cast<int>(zbuffer.size()) != GetScreenWidth())
            zbuffer.assign(GetScreenWidth(), 0.0f);

        // Tab: toggle settings overlay
        if (IsKeyPressed(KEY_TAB))
        {
            showSettings = !showSettings;
            if (showSettings) EnableCursor();
            else              DisableCursor();
        }

        if (!showSettings)
        {
            // R: new maze with current difficulty
            if (IsKeyPressed(KEY_R))
            {
                seed = seed * 1664525u + 1013904223u;
                mazeCfg = MazeConfigFor(settings.difficulty);
                map = GenerateMaze(mazeCfg, seed);
                InitPlayer(player, map);
                StartLevel(game);
                ClearPaint(paint);
            }

            // Hidden minimap combo: Ctrl + Shift + M
            bool mapCombo = IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_LEFT_SHIFT) && IsKeyDown(KEY_M);
            if (mapCombo && !mapComboPrev) showMinimap = !showMinimap;
            mapComboPrev = mapCombo;

            // Mouse wheel: adjust spray spread (scroll up = narrower)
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
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))  Spray(paint, player, map);
                if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) Erase(paint, player, zbuffer.data());
            }
        }

        UpdateGame(game, player, map);

        BeginDrawing();
            ClearBackground(BLACK);

            RenderView(player, map, zbuffer.data());
            DrawExitBeacon(player, map, zbuffer.data());
            DrawPaint(paint, player, zbuffer.data());

            if (showMinimap)
                DrawMinimap(map, player, 10, 40, MINIMAP_TILE);

            if (!showSettings)
                DrawCrosshair(paint.spread);

            // HUD
            int sw = GetScreenWidth();
            int sh = GetScreenHeight();

            DrawText(TextFormat("Time: %.1f s", ElapsedTime(game)),
                     sw / 2 - 60, 10, 24, RAYWHITE);

            DrawText(DIFFICULTY_LABELS[static_cast<int>(settings.difficulty)],
                     10, 10, 18, Fade(RAYWHITE, 0.55f));

            DrawText("LMB:spray  RMB:erase  Wheel:spread  WASD:move  Mouse:look  R:new maze  Tab:settings",
                     10, sh - 24, 18, Fade(RAYWHITE, 0.8f));

            DrawFPS(sw - 90, 10);

            if (game.cleared)
                DrawClearOverlay(game);

            // Settings overlay is drawn last (on top)
            if (showSettings)
            {
                bool close = DrawSettingsOverlay(settings, zbuffer);
                if (close)
                {
                    showSettings = false;
                    DisableCursor();
                }
            }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
