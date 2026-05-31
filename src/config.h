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

// Upscale the finished maze grid by this factor so each tile becomes a SCALE x SCALE
// block. This widens corridors and makes the space feel bigger (player size stays the same).
constexpr int MAZE_SCALE = 3;

// Keep the maze from feeling monotonous: add variety to the 1-wide perfect maze.
constexpr int MAZE_EXTRA_OPEN_PCT = 15;  // % of interior walls to also remove — loops/wide paths/pillars
constexpr int MAZE_ROOM_MIN       = 2;   // minimum number of rooms (open areas)
constexpr int MAZE_ROOM_MAX       = 4;   // maximum number of rooms (open areas)

// Player movement / rotation (units: tiles/sec, radians/sec)
constexpr float MOVE_SPEED    = 3.0f;   // tiles moved per second
constexpr float ROT_SPEED     = 2.5f;   // rotation per second (radians) ~143 deg (arrow keys)
constexpr float PLAYER_RADIUS = 0.2f;   // collision radius (in tiles)
constexpr float MOUSE_SENS    = 0.0025f;// horizontal mouse look sensitivity (radians/pixel)

// Vertical look (fake pitch): how far the horizon is pushed up/down, in pixels
constexpr float MOUSE_SENS_PITCH = 1.0f;             // horizon pixels moved per mouse pixel
// Max vertical offset: twice the screen height -> look fully down at the floor and up at the sky (wide 180 deg)
constexpr float PITCH_MAX        = SCREEN_HEIGHT * 2.0f;

// Raycasting field of view (horizontal FOV, in degrees). 66 deg is the classic Wolfenstein-style value.
constexpr float FOV_DEG = 66.0f;

// Wall height multiplier. Taller walls mean that looking up/down (toward ceiling/floor)
// still lands on a wall surface, so spray sticks there.
// (Walls are invisible, so this only affects the vertical range of spray/exit-beacon.)
constexpr float WALL_H = 4.0f;

// Spray (wall reveal) settings
constexpr int   SPRAY_PER_FRAME      = 80;      // particles emitted per frame while the button is held (a lot)
constexpr float SPRAY_SPREAD_DEFAULT = 50.0f;   // default spray spread (screen-pixel radius)
constexpr float SPRAY_SPREAD_MIN     = 5.0f;    // minimum the wheel can shrink it to
constexpr float SPRAY_SPREAD_MAX     = 220.0f;  // maximum the wheel can grow it to
constexpr float SPRAY_SPREAD_STEP    = 8.0f;    // change per mouse-wheel notch
constexpr float SPLAT_WORLD_R        = 0.015f;  // paint dot size (world units) — about 3px on screen
constexpr int   SPLAT_MAX_PX         = 3;       // paint dot max pixel size

#endif // CONFIG_H
