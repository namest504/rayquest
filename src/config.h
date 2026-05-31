#ifndef CONFIG_H
#define CONFIG_H

// =============================================================
//  config.h — global game constants
//  All tunable constants live here as constexpr, in one place.
// =============================================================

// Window (screen) size
constexpr int SCREEN_WIDTH  = 960;
constexpr int SCREEN_HEIGHT = 540;

// Target frame rate
constexpr int TARGET_FPS = 60;

// Window title
constexpr const char* WINDOW_TITLE = "RayQuest";

// Random maze size (in 'cells'). The actual tile grid is (2*cols+1) x (2*rows+1).
//  e.g. 12 x 8 cells -> 25 x 17 tiles
constexpr int MAZE_COLS = 12;
constexpr int MAZE_ROWS = 8;

#endif // CONFIG_H
