// =============================================================
//  game.cpp — clear detection / timer
// =============================================================

#include "game.h"
#include "raylib.h"

void StartLevel(GameState& game)
{
    game.cleared   = false;
    game.startTime = GetTime();
    game.clearTime = 0.0;
    // game.bestTime is a session record, so leave it untouched.
}

void UpdateGame(GameState& game, const Player& player, const Map& map)
{
    if (game.cleared) return;

    // Cleared when the cell the player stands on is the exit cell
    if (static_cast<int>(player.x) == map.exitX &&
        static_cast<int>(player.y) == map.exitY)
    {
        game.cleared   = true;
        game.clearTime = GetTime() - game.startTime;

        if (game.bestTime == 0.0 || game.clearTime < game.bestTime)
            game.bestTime = game.clearTime;
    }
}

double ElapsedTime(const GameState& game)
{
    return game.cleared ? game.clearTime : (GetTime() - game.startTime);
}
