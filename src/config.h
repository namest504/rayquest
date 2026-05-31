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

// Map file path (relative to the executable location)
constexpr const char* MAP_PATH = "assets/maps/level1.txt";

#endif // CONFIG_H
