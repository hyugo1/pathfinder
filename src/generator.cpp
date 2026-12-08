#include "generator.hpp"
#include <random>
#include <queue>
#include <array>
#include <vector>
#include <algorithm>
#include <utility>  // std::pair
#include <cstddef>
#include "grid.hpp"

namespace {
    constexpr double MIN_PROBABILITY = 0.0;
    constexpr double MAX_PROBABILITY = 1.0;

    constexpr double DEFAULT_TERRAIN_INITIAL_PROBABILITY = 0.5;
    constexpr double DEFAULT_TERRAIN_DECAY_RATE = 0.1;

    constexpr double PERCENTAGE_CONVERSION = 100.0;

    constexpr int MIN_OPEN_CELLS = 2;
    constexpr int INITIAL_DISTANCE = 0;

    constexpr int NEIGHBOUR_COUNT = 4;

    constexpr std::array<Position, NEIGHBOUR_COUNT> DIRECTIONS = {{
        {-1, 0}, // Up
        {1, 0},  // Down
        {0, -1}, // Left
        {0, 1}   // Right
    }};
    
    
    Grid createEmptyGrid(int rows, int cols) {
        return Grid(rows, std::vector<CellType>(cols, CellType::Open));
    }

    std::vector<Position> getOpenCells(const Grid& grid) {
        std::vector<Position> openCells;
        if (grid.empty()) return openCells;

        const int rows = static_cast<int>(grid.size());
        const int cols = static_cast<int>(grid[0].size());

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (grid[r][c] == CellType::Open) {
                    openCells.emplace_back(r, c);
                }
            }
        }

        return openCells;
    }
    
    void generateWalls(Grid& grid, std::uniform_real_distribution<double>& dist, std::mt19937& rng, double wallDensity) {
        const int rows = static_cast<int>(grid.size());
        const int cols = static_cast<int>(grid[0].size());
        
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (dist(rng) < (wallDensity / PERCENTAGE_CONVERSION)) {
                    grid[r][c] = CellType::Wall;
                } 
            }
        }
    }

    void frontierGrowth(Grid& grid, std::mt19937& rng, double initialProbability, double decayRate, CellType terrainType) {
        std::uniform_real_distribution<double> dist(MIN_PROBABILITY, MAX_PROBABILITY);
        std::queue<std::pair<Position, int>> q;
        int startDistance = INITIAL_DISTANCE;
        
        std::vector<Position> openCells = getOpenCells(grid);
        if (openCells.empty()) return;
        std::uniform_int_distribution<std::size_t> indexDist(0, openCells.size() - 1);
        Position start = openCells[indexDist(rng)];

        
        q.push({start, startDistance});
        grid[start.first][start.second] = terrainType;

        while (!q.empty()) {
            auto [current, distance] = q.front();
            q.pop();
            const int nextDistance = distance + 1;;

            for (const Position& direction : DIRECTIONS) {
                int nr = current.first + direction.first;
                int nc = current.second + direction.second;
                const double probability = std::max(MIN_PROBABILITY, initialProbability - (decayRate * nextDistance));

                if (nr >= 0 && nr < static_cast<int>(grid.size()) && nc >= 0 && nc < static_cast<int>(grid[0].size()) && grid[nr][nc] == CellType::Open) {
                    if (dist(rng) < probability) {
                        grid[nr][nc] = terrainType;
                        q.push({{nr, nc}, nextDistance});
                    }
                }
            }
        }
    }

    void generateTerrain(Grid& grid, std::mt19937& rng, double mudCount, double waterCount) {
        for (int i = 0; i < mudCount; ++i)
            frontierGrowth(grid, rng, DEFAULT_TERRAIN_INITIAL_PROBABILITY, DEFAULT_TERRAIN_DECAY_RATE, CellType::Mud);
        for (int i = 0; i < waterCount; ++i)
            frontierGrowth(grid, rng, DEFAULT_TERRAIN_INITIAL_PROBABILITY, DEFAULT_TERRAIN_DECAY_RATE, CellType::Water);
    }

    void placeStartAndEnd(Grid& grid, std::mt19937& rng) {
        std::vector<Position> openCells = getOpenCells(grid);
        
        if (openCells.size() < MIN_OPEN_CELLS) {
            return;
        }

        std::uniform_int_distribution<std::size_t> indexDist(0, openCells.size() - 1);

        Position start {openCells[indexDist(rng)] };
        grid[start.first][start.second] = CellType::Start;

        openCells.erase(
            std::remove(openCells.begin(), openCells.end(), start),
            openCells.end()
        );

        std::uniform_int_distribution<std::size_t> endDist(0, openCells.size() - 1);
        Position end = openCells[endDist(rng)];
        grid[end.first][end.second] = CellType::End;
    }
}


Grid generateRandomGrid(int rows, int cols, double wallDensity, double mudCount, double waterCount, unsigned int seed) {
    if (rows <= 0 || cols <= 0) return {};
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(MIN_PROBABILITY, MAX_PROBABILITY);

    Grid grid = createEmptyGrid(rows, cols);

    generateWalls(grid, dist, rng, wallDensity);
    generateTerrain(grid, rng, mudCount, waterCount);
    placeStartAndEnd(grid, rng);

    return grid;
}
