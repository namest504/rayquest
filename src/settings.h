#ifndef SETTINGS_H
#define SETTINGS_H

// =============================================================
//  settings.h — runtime settings: resolution, display mode, difficulty
// =============================================================

#include "map.h"

// --------------- Resolution presets ---------------

struct Resolution {
    int         width;
    int         height;
    const char* label;
};

static const Resolution RESOLUTION_PRESETS[] = {
    {  960,  540, "960x540"   },
    { 1280,  720, "1280x720"  },
    { 1920, 1080, "1920x1080" },
};
static const int NUM_RES_PRESETS = 3;

// --------------- Difficulty ---------------

enum class Difficulty { Easy = 0, Normal = 1, Hard = 2 };

static const char* DIFFICULTY_LABELS[] = { "Easy", "Normal", "Hard" };

inline MazeConfig MazeConfigFor(Difficulty d)
{
    if (d == Difficulty::Easy) return {  8,  6, 25, 4, 6 };
    if (d == Difficulty::Hard) return { 18, 12,  5, 1, 2 };
    /* Normal */               return { 12,  8, 15, 2, 4 };
}

// --------------- Settings state ---------------

struct Settings {
    int        resIdx      = 0;                  // index into RESOLUTION_PRESETS (windowed)
    bool       fullscreen  = false;
    Difficulty difficulty  = Difficulty::Normal;
    float      musicVolume = 0.20f;              // 0.0 .. 1.0 (background music)   — shown as 0..100
    float      sfxVolume   = 0.20f;              // 0.0 .. 1.0 (all sound effects)  — shown as 0..100
};

#endif // SETTINGS_H
