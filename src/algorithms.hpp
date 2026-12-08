#pragma once

#include "grid.hpp"
#include <vector>
#include <array>
#include <optional>

enum class Algorithm { None, DFS, BFS, AStar, Dijkstra };

constexpr int OPEN_COST = 1;
constexpr int WALL_COST = -1; // impassable
constexpr int PATH_COST = 1;
constexpr int EXPLORED_COST = 1;
constexpr int START_COST = 1;
constexpr int END_COST = 1;
constexpr int MUD_COST = 5;
constexpr int WATER_COST = 10;

struct SearchResult {
    std::vector<Position> path;
    std::vector<Position> explorationOrder;
    int totalCost{0};
};

struct SearchState {
    std::vector<std::vector<std::optional<Position>>> cameFrom;  // empty = no parent
    std::vector<Position> explorationOrder;
};

constexpr std::array<Position, 4> DIRECTIONS {{
    {-1, 0}, // Up
    { 1, 0}, // Down
    { 0,-1}, // Left
    { 0, 1}  // Right
}};

int getMovementCost(CellType cellType);
SearchResult breadthFirstSearch(const Grid& grid, Position start, Position end);
SearchResult depthFirstSearch(const Grid& grid, Position start, Position end);
SearchResult aStarSearch(const Grid& grid, Position start, Position end);
SearchResult dijkstraSearch(const Grid& grid, Position start, Position end);
SearchResult runSearch(const Grid& grid, Position start, Position end, Algorithm algo);
int calculatePathCost(const Grid& grid, const std::vector<Position>& path);
void clearSearchResult(SearchResult& result);