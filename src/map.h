#ifndef MAP_H
#define MAP_H

// =============================================================
//  map.h — map data (responsibility: load and hold the map only)
//
//  The map is loaded from a text file (assets/maps/level1.txt).
//    '#' wall / '.' empty / 'P' player start / 'E' exit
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

// Load a map from file. Returns valid=false on failure.
Map LoadMapFromFile(const char* path);

// Is tile (x, y) a wall? Anything outside the map counts as a wall (you can't leave).
bool IsWall(const Map& map, int x, int y);

#endif // MAP_H
