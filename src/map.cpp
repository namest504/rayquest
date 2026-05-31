// =============================================================
//  map.cpp — random maze generation
//
//  1) Recursive backtracking builds a base perfect maze (every cell connected).
//  1) Recursive backtracking builds a base perfect maze (every cell connected).
//  1) Recursive backtracking builds a base perfect maze (every cell connected).
//  1) Recursive backtracking builds a base perfect maze (every cell connected).
// =============================================================

#include "map.h"
#include "config.h"
#include <random>
#include <algorithm>

// Carve the maze starting from cell (cx, cy), depth-first.
static void Carve(Map& map, int cx, int cy, int cols, int rows,
                  std::vector<bool>& visited, std::mt19937& rng)
{
    visited[cy * cols + cx] = true;
    map.rows[2 * cy + 1][2 * cx + 1] = '.';   // open this cell into a passage

    // Try the four directions (up/down/left/right) in random order
    int dirs[4] = { 0, 1, 2, 3 };
    std::shuffle(dirs, dirs + 4, rng);

    const int dx[4] = { 0,  0, -1,  1 };
    const int dy[4] = { -1, 1,  0,  0 };

    for (int i = 0; i < 4; ++i)
    {
        int d  = dirs[i];
        int nx = cx + dx[d];
        int ny = cy + dy[d];

        if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) continue; // outside the grid
        if (visited[ny * cols + nx]) continue;                      // already visited

        // Knock down the wall between the two cells
        map.rows[2 * cy + 1 + dy[d]][2 * cx + 1 + dx[d]] = '.';
        Carve(map, nx, ny, cols, rows, visited, rng);
    }
}

Map GenerateMaze(int cols, int rows, unsigned int seed)
{
    Map map;
    if (cols < 1) cols = 1;
    if (rows < 1) rows = 1;

    map.width  = 2 * cols + 1;
    map.height = 2 * rows + 1;
    map.rows.assign(map.height, std::string(map.width, '#'));   // start all walls

    std::mt19937 rng(seed);

    // 1) base perfect maze (every cell connected)
    std::vector<bool> visited(cols * rows, false);
    Carve(map, 0, 0, cols, rows, visited, rng);

    // 2) remove some interior walls -> loops / wide paths / pillars (walls only, so still connected)
    for (int y = 1; y < map.height - 1; ++y)
        for (int x = 1; x < map.width - 1; ++x)
            if (map.rows[y][x] == '#' &&
                static_cast<int>(rng() % 100) < MAZE_EXTRA_OPEN_PCT)
                map.rows[y][x] = '.';

    // 3) carve a few random rooms (open areas)
    int roomCount = MAZE_ROOM_MIN +
                    static_cast<int>(rng() % (MAZE_ROOM_MAX - MAZE_ROOM_MIN + 1));
    for (int r = 0; r < roomCount; ++r)
    {
        int rw = 2 + static_cast<int>(rng() % 4);   // width 2..5
        int rh = 2 + static_cast<int>(rng() % 3);   // height 2..4
        int maxX = map.width  - 1 - rw; if (maxX < 1) maxX = 1;
        int maxY = map.height - 1 - rh; if (maxY < 1) maxY = 1;
        int rx = 1 + static_cast<int>(rng() % maxX);
        int ry = 1 + static_cast<int>(rng() % maxY);
        for (int y = ry; y < ry + rh && y < map.height - 1; ++y)
            for (int x = rx; x < rx + rw && x < map.width - 1; ++x)
                map.rows[y][x] = '.';
    }

    // Start P = first cell (0,0), exit E = far corner
    map.playerStartX = 1;
    map.playerStartY = 1;
    map.exitX = 2 * (cols - 1) + 1;
    map.exitY = 2 * (rows - 1) + 1;

    map.rows[map.playerStartY][map.playerStartX] = 'P';
    map.rows[map.exitY][map.exitX]               = 'E';

    map.valid = true;
    return map;
}

bool IsWall(const Map& map, int x, int y)
{
    if (y < 0 || y >= map.height) return true;
    if (x < 0 || x >= static_cast<int>(map.rows[y].size())) return true;

    return map.rows[y][x] == '#';   // P, E and '.' are all walkable
}
