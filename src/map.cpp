// =============================================================
//  map.cpp — random maze generation
//
//  1) Recursive backtracking builds a base perfect maze (every cell connected).
//  2) Remove some interior walls -> loops / wide paths / pillars (less monotonous).
//  3) Carve a few random rooms (open areas).
//  4) Upscale the grid by MAZE_SCALE so each tile becomes a block -> roomier corridors.
//  Steps 2-3 only remove walls, so connectivity is preserved (always solvable).
// =============================================================

#include "map.h"
#include "config.h"   // for MAZE_SCALE
#include <random>
#include <algorithm>

// Carve the maze starting from cell (cx, cy), depth-first.
static void Carve(std::vector<std::string>& grid, int cx, int cy, int cols, int rows,
                  std::vector<bool>& visited, std::mt19937& rng)
{
    visited[cy * cols + cx] = true;
    grid[2 * cy + 1][2 * cx + 1] = '.';   // open this cell into a passage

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
        grid[2 * cy + 1 + dy[d]][2 * cx + 1 + dx[d]] = '.';
        Carve(grid, nx, ny, cols, rows, visited, rng);
    }
}

Map GenerateMaze(const MazeConfig& cfg, unsigned int seed)
{
    Map map;
    int cols = cfg.cols < 1 ? 1 : cfg.cols;
    int rows = cfg.rows < 1 ? 1 : cfg.rows;

    int bw = 2 * cols + 1;
    int bh = 2 * rows + 1;
    std::vector<std::string> base(bh, std::string(bw, '#'));   // start all walls

    std::mt19937 rng(seed);

    // 1) base perfect maze (every cell connected)
    std::vector<bool> visited(cols * rows, false);
    Carve(base, 0, 0, cols, rows, visited, rng);

    // 2) remove some interior walls -> loops / wide paths / pillars (walls only, so still connected)
    for (int y = 1; y < bh - 1; ++y)
        for (int x = 1; x < bw - 1; ++x)
            if (base[y][x] == '#' &&
                static_cast<int>(rng() % 100) < cfg.extraOpenPct)
                base[y][x] = '.';

    // 3) carve a few random rooms (open areas)
    int roomSpan = cfg.roomMax - cfg.roomMin;
    int roomCount = cfg.roomMin + (roomSpan > 0 ? static_cast<int>(rng() % (roomSpan + 1)) : 0);
    for (int r = 0; r < roomCount; ++r)
    {
        int rw = 2 + static_cast<int>(rng() % 4);   // width 2..5
        int rh = 2 + static_cast<int>(rng() % 3);   // height 2..4
        int maxX = bw - 1 - rw; if (maxX < 1) maxX = 1;
        int maxY = bh - 1 - rh; if (maxY < 1) maxY = 1;
        int rx = 1 + static_cast<int>(rng() % maxX);
        int ry = 1 + static_cast<int>(rng() % maxY);
        for (int y = ry; y < ry + rh && y < bh - 1; ++y)
            for (int x = rx; x < rx + rw && x < bw - 1; ++x)
                base[y][x] = '.';
    }

    int baseStartX = 1, baseStartY = 1;                     // start = first cell
    int baseExitX = 2 * (cols - 1) + 1;                     // exit = far corner cell
    int baseExitY = 2 * (rows - 1) + 1;

    // 4) upscale by MAZE_SCALE: each base tile becomes a SCALE x SCALE block (roomier corridors)
    const int S = MAZE_SCALE;
    map.width  = bw * S;
    map.height = bh * S;
    map.rows.assign(map.height, std::string(map.width, '#'));
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < map.width; ++x)
            map.rows[y][x] = base[y / S][x / S];

    // Start / exit placed at the center of their scaled blocks
    map.playerStartX = baseStartX * S + S / 2;
    map.playerStartY = baseStartY * S + S / 2;
    map.exitX = baseExitX * S + S / 2;
    map.exitY = baseExitY * S + S / 2;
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
