#include "generator.hpp"
#include <random>
#include <queue>
#include <array>
#include <iostream>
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
}

Grid generateRandomGrid(int rows, int cols, double wallDensity, double mudCount, double waterCount, unsigned int seed) {
    if (rows <= 0 || cols <= 0) return {};
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(MIN_PROBABILITY, MAX_PROBABILITY);

    std::cout << "using Wall Density: " << wallDensity << '\n';
    std::cout << "using mudCount: " << mudCount << '\n';
    std::cout << "using waterCount: " << waterCount << '\n';
    std::cout << "using seed: " << seed << '\n';

    Grid grid(rows, std::vector<CellType>(cols, CellType::Open));//empty board
    std::vector<Position> openCells;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (dist(rng) < (wallDensity / PERCENTAGE_CONVERSION)) {
                grid[r][c] = CellType::Wall;
            } else {
                openCells.emplace_back(r, c);
            }
        }
    }

    if (openCells.size() < MIN_OPEN_CELLS) {
        return grid;
    }

    std::uniform_int_distribution<std::size_t> indexDist(0, openCells.size() - 1);
    for (int i = 0; i < mudCount; ++i)
        frontierGrowth(grid, rng, DEFAULT_TERRAIN_INITIAL_PROBABILITY, DEFAULT_TERRAIN_DECAY_RATE, CellType::Mud);
    for (int i = 0; i < waterCount; ++i)
        frontierGrowth(grid, rng, DEFAULT_TERRAIN_INITIAL_PROBABILITY, DEFAULT_TERRAIN_DECAY_RATE, CellType::Water);

    Position start;
    
    do {
        start = openCells[indexDist(rng)];
    } while (grid[start.first][start.second] != CellType::Open);
    grid[start.first][start.second] = CellType::Start;

    Position end;
    do {
        end = openCells[indexDist(rng)];
    } while (end == start || (grid[end.first][end.second] != CellType::Open));
    grid[end.first][end.second] = CellType::End;

    return grid;
}

void frontierGrowth(Grid& grid, std::mt19937& rng, double initialProbability, double decayRate, CellType terrainType) {
    std::uniform_real_distribution<double> dist(MIN_PROBABILITY, MAX_PROBABILITY);
    std::queue<std::pair<Position, int>> q;
    int startDistance = INITIAL_DISTANCE;
    Position start;
    do {
        start = {rng() % grid.size(), rng() % grid[0].size()};
    } while (grid[start.first][start.second] != CellType::Open);
    
    q.push({start, startDistance});
    grid[start.first][start.second] = terrainType;

    while (!q.empty()) {
        auto [current, distance] = q.front();
        q.pop();
        distance++;

        for (const Position& direction : DIRECTIONS) {
            int nr = current.first + direction.first;
            int nc = current.second + direction.second;
            double probability = initialProbability - (decayRate * distance);

            if (nr >= 0 && nr < static_cast<int>(grid.size()) && nc >= 0 && nc < static_cast<int>(grid[0].size()) && grid[nr][nc] == CellType::Open) {
                if (dist(rng) < probability) {
                    grid[nr][nc] = terrainType;
                    q.push({{nr, nc}, distance});
                }
            }
        }
    }
}