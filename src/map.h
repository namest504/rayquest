#ifndef MAP_H
#define MAP_H

// =============================================================
//  map.h — map data (responsibility: generate and hold the maze only)
//
//  The map is generated randomly at runtime.
//    '#' wall / '.' empty / 'P' player start / 'E' exit
//  Every cell of the generated maze is connected, so the exit is always reachable.
// =============================================================

#include <string>
#include <vector>

struct Map
{
    std::vector<std::string> rows;  // one row per string; access as rows[y][x]
    int width  = 0;                 // number of columns
    int height = 0;                 // number of rows

    int playerStartX = 1;           // 'P' position (tile coords)
    int playerStartY = 1;
    int exitX = 0;                  // 'E' position (tile coords)
    int exitY = 0;

    bool valid = false;
};

// Generate a random maze of cols x rows 'cells'.
// The actual tile size becomes (2*cols+1) x (2*rows+1) (a wall sits between cells).
// The same seed always produces the same maze.
Map GenerateMaze(int cols, int rows, unsigned int seed);

// Is tile (x, y) a wall? Anything outside the map counts as a wall (you can't leave).
bool IsWall(const Map& map, int x, int y);

#endif // MAP_H
