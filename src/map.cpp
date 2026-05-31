// =============================================================
//  map.cpp — map file loading
// =============================================================

#include "map.h"
#include <fstream>

Map LoadMapFromFile(const char* path)
{
    Map map;

    std::ifstream file(path);
    if (!file.is_open())
    {
        // return with valid=false if we can't open the file
        return map;
    }

    std::string line;
    int y = 0;
    while (std::getline(file, line))
    {
        // strip trailing '\r' for Windows line endings (\r\n)
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        // skip completely empty lines
        if (line.empty())
            continue;

        // record P (start) and E (exit) positions on this row
        for (int x = 0; x < static_cast<int>(line.size()); ++x)
        {
            if (line[x] == 'P') { map.playerStartX = x; map.playerStartY = y; }
            else if (line[x] == 'E') { map.exitX = x; map.exitY = y; }
        }

        map.rows.push_back(line);
        ++y;
    }

    map.height = static_cast<int>(map.rows.size());

    // column count = length of the longest row
    map.width = 0;
    for (const std::string& row : map.rows)
    {
        int len = static_cast<int>(row.size());
        if (len > map.width) map.width = len;
    }

    map.valid = (map.height > 0);
    return map;
}

bool IsWall(const Map& map, int x, int y)
{
    // Anything outside the map is treated as a wall.
    if (y < 0 || y >= map.height) return true;
    if (x < 0 || x >= static_cast<int>(map.rows[y].size())) return true;

    return map.rows[y][x] == '#';
}
