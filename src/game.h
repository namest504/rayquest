#ifndef GAME_H
#define GAME_H

// =============================================================
//  game.h — game state (responsibility: clear detection + timer)
//
//  Goal: reaching the exit cell (E) clears the level. Tracks the elapsed time
//        and keeps the best time of the session.
// =============================================================

#include "map.h"
#include "player.h"

struct GameState
{
    bool   cleared   = false;  // has this maze been cleared?
    double startTime = 0.0;    // level start time (raylib GetTime, seconds)
    double clearTime = 0.0;    // time taken to clear (seconds)
    double bestTime  = 0.0;    // best time this session (0 = none yet)
};

// Start a new level: reset the timer and clear flag. (best time is kept)
void StartLevel(GameState& game);

// Call every frame: marks cleared when the player reaches the exit cell.
void UpdateGame(GameState& game, const Player& player, const Map& map);

// Elapsed time to show (seconds). After clearing, it's fixed at clearTime.
double ElapsedTime(const GameState& game);

#endif // GAME_H
