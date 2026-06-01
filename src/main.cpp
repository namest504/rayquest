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
#include "audio.h"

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

// First-person view model: the spray can the player is holding, drawn as
// chunky "dots" but shaded as a 2.5D cylinder — a cosine light gradient across
// the body, perspective ellipses for the lid/cap, and rounded fingers gripping
// it. Banded (quantized) shading keeps the pixel-art look. A gentle idle / walk
// bob, plus recoil and a puff of nozzle mist while spraying.
static void DrawSprayCan(bool spraying, bool moving)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    float dot = sh / 64.0f;          // size of one "dot" — scales with the window
    if (dot < 2.0f) dot = 2.0f;

    const int   gridW = 16, gridH = 26;
    const float spriteH = gridH * dot;

    // --- geometry (in dot units) ---
    const float cx       = 8.0f;     // horizontal centre of the can
    const float rx       = 4.6f;     // body radius
    const float rx2      = 2.2f;     // actuator (spray head) radius
    const float ery      = 1.8f;     // perspective squish of the top/bottom ellipses
    const float bodyTop  = 6.5f, bodyBot  = 18.0f;
    const float labelTop = 10.0f, labelBot = 13.5f;
    const float capTop   = 3.2f;     // top of the actuator
    const float nozTop   = 1.0f, nozBot = 3.4f, nozHalf = 1.0f;
    const float handTop  = 14.5f, handHalf = rx + 1.1f;

    // Bob: a slow sway at rest, a faster/wider sway while walking.
    float t        = (float)GetTime();
    float bobSpeed = moving ? 9.0f : 2.0f;
    float bobAmp   = moving ? dot * 0.9f : dot * 0.4f;
    float bobX = cosf(t * bobSpeed * 0.5f) * bobAmp * 0.6f;
    float bobY = sinf(t * bobSpeed)        * bobAmp;

    // Recoil: sink a touch and jitter while the spray is held down.
    float recoilX = 0.0f, recoilY = 0.0f;
    if (spraying)
    {
        recoilY = dot * 0.8f;
        recoilX = GetRandomValue(-10, 10) / 10.0f * dot * 0.3f;
    }

    // Anchor lower-right; let the fist run off the bottom edge of the screen.
    float ox = sw * 0.57f + bobX + recoilX;
    float oy = sh - spriteH * 0.80f + bobY + recoilY;

    // Base colours.
    const Color STEEL   = { 150, 158, 172, 255 };
    const Color LABEL   = { 200,  62,  58, 255 };
    const Color LID     = { 196, 202, 214, 255 };
    const Color RIM     = {  22,  22,  28, 255 };
    const Color PLASTIC = {  56,  58,  68, 255 };
    const Color NOZZLE  = {  32,  33,  40, 255 };
    const Color SKIN    = { 212, 166, 128, 255 };

    auto shade = [](Color c, float b) -> Color {
        auto cl = [](float v) -> unsigned char { return v < 0 ? 0 : (v > 255 ? 255 : (unsigned char)v); };
        return (Color){ cl(c.r * b), cl(c.g * b), cl(c.b * b), 255 };
    };
    // Cylinder brightness for a horizontal surface normal offset, quantized to bands.
    auto cyl = [](float n) -> float {
        if (n < -1.0f) n = -1.0f;
        if (n >  1.0f) n =  1.0f;
        float nz = sqrtf(1.0f - n * n);
        float nl = -0.32f * n + 0.94f * nz;            // light from upper-front-left
        if (nl < 0.0f) nl = 0.0f;
        float b = 0.34f + 0.74f * nl;
        return roundf(b * 5.0f) / 5.0f;                // 5 bands -> pixel-art shading
    };
    auto plot = [&](int gx, int gy, Color c) {
        DrawRectangle((int)(ox + gx * dot), (int)(oy + gy * dot),
                      (int)ceilf(dot), (int)ceilf(dot), c);
    };

    for (int gy = 0; gy < gridH; ++gy)
    for (int gx = 0; gx < gridW; ++gx)
    {
        float fx = gx + 0.5f, fy = gy + 0.5f;
        float dxn  = (fx - cx) / rx;     // body surface normal (x)
        float dxn2 = (fx - cx) / rx2;    // actuator surface normal (x)

        Color out; bool draw = false;

        if (fy >= nozTop && fy <= nozBot && fabsf(fx - cx) <= nozHalf)
        {
            // Nozzle nub, with a lighter spray hole near the tip.
            out  = (fy <= nozTop + 1.0f && fabsf(fx - cx) <= 0.6f) ? (Color){ 70, 72, 82, 255 } : NOZZLE;
            draw = true;
        }
        else
        {
            float aex = (fx - cx) / rx2, aey = (fy - capTop) / (ery * 0.9f);
            bool actTop  = (aex * aex + aey * aey) <= 1.0f && fy <= capTop + 0.6f;
            bool actBody = fabsf(dxn2) <= 1.0f && fy > capTop && fy <= bodyTop + 0.2f;

            if (actTop)       { out = shade(PLASTIC, 1.5f);       draw = true; }   // lit button top
            else if (actBody) { out = shade(PLASTIC, cyl(dxn2));  draw = true; }   // actuator body
            else
            {
                float lex = (fx - cx) / rx, ley = (fy - bodyTop) / ery;
                float lr2 = lex * lex + ley * ley;
                if (lr2 <= 1.0f)
                {
                    // Top lid seen in perspective: bright disk with a dark rim ring.
                    if (lr2 > 0.72f) out = RIM;
                    else { float b = 1.06f - 0.30f * lr2 - 0.12f * ley; out = shade(LID, roundf(b * 5.0f) / 5.0f); }
                    draw = true;
                }
                else
                {
                    float hxn  = (fx - cx) / handHalf;
                    float topY = handTop + 1.4f * hxn * hxn;       // knuckles arch down at the sides
                    if (fy >= topY && fabsf(hxn) <= 1.0f)
                    {
                        // Rounded fist: horizontal finger bands over a cylinder-shaded hand.
                        float local = fmodf(fy - handTop, 2.4f) / 2.4f;
                        float fb    = 0.55f + 0.45f * sinf(PI * local);     // bright mid-finger, dark seam
                        float hz    = sqrtf(fmaxf(0.0f, 1.0f - hxn * hxn));
                        float hl    = -0.30f * hxn + 0.95f * hz; if (hl < 0.0f) hl = 0.0f;
                        float hb    = (0.45f + 0.55f * hl) * fb;
                        out  = shade(SKIN, roundf(hb * 5.0f) / 5.0f);
                        draw = true;
                    }
                    else
                    {
                        bool  inBody = fabsf(dxn) <= 1.0f && fy >= bodyTop && fy <= bodyBot;
                        float bey    = (fy - bodyBot) / ery;
                        bool  inBot  = fabsf(dxn) <= 1.0f && fy > bodyBot && (dxn * dxn + bey * bey) <= 1.0f;
                        if (inBody || inBot)
                        {
                            float b    = cyl(dxn);
                            Color base = (inBody && fy >= labelTop && fy <= labelBot) ? LABEL : STEEL;
                            if (inBot) b *= 0.65f;                  // shaded bottom rim
                            out  = shade(base, b);
                            draw = true;
                        }
                    }
                }
            }
        }
        if (draw) plot(gx, gy, out);
    }

    // Nozzle mist: a flickering dot cloud that widens and fades as it rises.
    if (spraying)
    {
        float tipX = ox + cx * dot;
        float tipY = oy + nozTop * dot;
        for (int i = 0; i < 16; ++i)
        {
            float frac    = GetRandomValue(0, 100) / 100.0f;        // 0 at tip .. 1 far
            float up      = frac * dot * 6.0f;
            float spreadX = (GetRandomValue(-100, 100) / 100.0f) * dot * (1.0f + frac * 2.5f);
            float sz      = (float)GetRandomValue(1, SPLAT_MAX_PX);
            DrawRectangle((int)(tipX + spreadX), (int)(tipY - up),
                          (int)sz, (int)sz, Fade(RAYWHITE, 0.7f * (1.0f - frac) + 0.1f));
        }
    }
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

// Horizontal 0..100 volume slider (drag the knob). Returns the value in 0..1.
// dragId tracks which slider currently owns the mouse so they don't fight.
static float SettingsSlider(const char* label, int x, int y, int w, float value, int id, int& dragId)
{
    Vector2   mp  = GetMousePosition();
    const int knobR = 9;
    Rectangle hit = { (float)(x - knobR), (float)(y - knobR - 6),
                      (float)(w + 2 * knobR), (float)(2 * knobR + 12) };

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mp, hit)) dragId = id;
    if (dragId == id)
    {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            value = (mp.x - x) / (float)w;
            if (value < 0.0f) value = 0.0f;
            if (value > 1.0f) value = 1.0f;
        }
        else dragId = -1;
    }

    int filled = (int)(value * w);
    DrawText(label, x, y - 28, 18, Fade(RAYWHITE, 0.65f));
    DrawRectangle(x, y - 3, w, 6, (Color){ 45, 45, 62, 255 });        // track
    DrawRectangle(x, y - 3, filled, 6, (Color){ 60, 150, 60, 255 });  // filled portion
    DrawCircle(x + filled, y, knobR, dragId == id ? GREEN : RAYWHITE);
    DrawText(TextFormat("%d", (int)roundf(value * 100.0f)), x + w + 16, y - 9, 18, RAYWHITE);
    return value;
}

// Draws the settings overlay and mutates settings. Returns true when the user clicks Close.
static bool DrawSettingsOverlay(Settings& s, std::vector<float>& zbuffer, MusicEngine& music)
{
    static int dragSlider = -1;   // which volume slider is being dragged (-1 = none)

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.72f));

    // Panel
    const int PW = 520, PH = 470;
    int px = sw / 2 - PW / 2;
    int py = sh / 2 - PH / 2;

    // A click anywhere on the panel gives UI feedback.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), (Rectangle){ (float)px, (float)py, (float)PW, (float)PH }))
        TriggerClick(music);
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
    int ry = py + 60;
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
    ry = py + 126;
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
    ry = py + 192;
    DrawText("Difficulty  (applies on new maze)", px + 20, ry, 18, Fade(RAYWHITE, 0.65f));
    for (int i = 0; i < 3; ++i)
    {
        bool sel = (static_cast<int>(s.difficulty) == i);
        int bx   = sw / 2 + (i - 1) * 168;
        if (SettingsBtn(DIFFICULTY_LABELS[i], bx, ry + 32, BW, BH, sel))
            s.difficulty = static_cast<Difficulty>(i);
    }

    // ---- Audio: 0..100 volume sliders ----
    const int SLW = 360;                       // slider track width
    s.musicVolume = SettingsSlider("Music",    px + 30, py + 286, SLW, s.musicVolume, 0, dragSlider);
    s.sfxVolume   = SettingsSlider("Sound FX", px + 30, py + 340, SLW, s.sfxVolume,   1, dragSlider);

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

    MusicEngine music;
    music.volume = settings.musicVolume;
    InitMusic(music);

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

    // SFX bookkeeping
    float       walkDist     = 0.0f;          // tiles travelled since the last footstep
    float       prevX        = player.x;
    float       prevY        = player.y;
    double      lastBumpTime = 0.0;           // debounce wall-bump thuds
    bool        prevCleared  = false;         // detect the clear edge -> jingle
    const float STRIDE       = 1.6f;          // tiles between footsteps (wider = slower cadence)

    while (!WindowShouldClose())
    {
        // Keep the music fed; volumes follow settings, hiss follows the spray button.
        music.volume    = settings.musicVolume;
        music.sfxVolume = settings.sfxVolume;
        bool active     = !showSettings && !game.cleared;
        music.sprayOn   = active && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        music.eraseOn   = active && IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
        UpdateMusic(music);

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

                // The player teleported to the new start — don't read that as a giant stride.
                prevX = player.x;
                prevY = player.y;
                walkDist = 0.0f;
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
                TriggerTick(music);
            }

            if (!game.cleared)
            {
                bool bumped = UpdatePlayer(player, map);
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))  Spray(paint, player, map);
                if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) Erase(paint, player, zbuffer.data());

                // Footsteps: emit one every STRIDE tiles actually travelled.
                walkDist += sqrtf((player.x - prevX) * (player.x - prevX) +
                                  (player.y - prevY) * (player.y - prevY));
                while (walkDist >= STRIDE) { TriggerFootstep(music); walkDist -= STRIDE; }

                // Wall bump thud (debounced so it doesn't machine-gun against a wall).
                if (bumped && GetTime() - lastBumpTime > 0.4)
                {
                    TriggerBump(music);
                    lastBumpTime = GetTime();
                }
            }
        }
        prevX = player.x;
        prevY = player.y;

        // Exit beacon heartbeat: louder/faster as the exit nears and comes into view.
        if (!showSettings && !game.cleared)
        {
            float exCx = map.exitX + 0.5f, exCy = map.exitY + 0.5f;
            float ddx = exCx - player.x, ddy = exCy - player.y;
            float dist = sqrtf(ddx * ddx + ddy * ddy);
            float df = (9.0f - dist) / 8.0f;          // 0 at >=9 tiles .. 1 at <=1 tile
            if (df < 0.0f) df = 0.0f;
            if (df > 1.0f) df = 1.0f;
            int   side;
            float inv      = 1.0f / (dist > 0.001f ? dist : 0.001f);
            float wallDist = CastRay(map, player.x, player.y, ddx * inv, ddy * inv, side);
            bool  los      = wallDist >= dist - 0.3f;  // clear line of sight to the exit?
            music.exitProximity = df * (los ? 1.0f : 0.4f);
        }
        else music.exitProximity = 0.0f;

        UpdateGame(game, player, map);

        // Rising edge of "cleared" -> play the escape jingle once.
        if (game.cleared && !prevCleared) TriggerClear(music);
        prevCleared = game.cleared;

        BeginDrawing();
            ClearBackground(BLACK);

            RenderView(player, map, zbuffer.data());
            DrawExitBeacon(player, map, zbuffer.data());
            DrawPaint(paint, player, zbuffer.data());

            if (showMinimap)
                DrawMinimap(map, player, 10, 40, MINIMAP_TILE);

            if (!showSettings)
            {
                DrawCrosshair(paint.spread);
                bool spraying = !game.cleared && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
                bool moving   = !game.cleared && (IsKeyDown(KEY_W) || IsKeyDown(KEY_S) ||
                                                  IsKeyDown(KEY_A) || IsKeyDown(KEY_D));
                DrawSprayCan(spraying, moving);
            }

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
                bool close = DrawSettingsOverlay(settings, zbuffer, music);
                if (close)
                {
                    showSettings = false;
                    DisableCursor();
                }
            }
        EndDrawing();
    }

    ShutdownMusic(music);
    CloseWindow();
    return 0;
}
