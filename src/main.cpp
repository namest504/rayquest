// =============================================================
//  main.cpp — entry point + main loop
//
//  Phase 1: open a blank window and print "Hello RayQuest".
//  (No game logic yet — just confirming the window opens.)
// =============================================================

#include "raylib.h"
#include "config.h"

int main()
{
    // 1) open window
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    SetTargetFPS(TARGET_FPS);

    // 2) main loop — exits on ESC or window close button
    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(BLACK);

            // print title text at screen center
            const char* title = "Hello RayQuest";
            int titleSize = 40;
            int titleW = MeasureText(title, titleSize);
            DrawText(title,
                     SCREEN_WIDTH / 2 - titleW / 2,
                     SCREEN_HEIGHT / 2 - titleSize / 2,
                     titleSize, RAYWHITE);

            const char* hint = "Press ESC to quit";
            int hintSize = 20;
            int hintW = MeasureText(hint, hintSize);
            DrawText(hint,
                     SCREEN_WIDTH / 2 - hintW / 2,
                     SCREEN_HEIGHT / 2 + titleSize,
                     hintSize, GRAY);

            DrawFPS(10, 10);
        EndDrawing();
    }

    // 3) close window (release resources)
    CloseWindow();
    return 0;
}
