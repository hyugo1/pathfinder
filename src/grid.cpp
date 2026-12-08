#include "grid.hpp"
#include <algorithm>
#include <vector>
#include <utility>  // std::pair
#include <optional>

namespace {
    int rowCount(const Grid& grid) {
        return static_cast<int>(grid.size());
    }
    
    int colCount(const Grid& grid) {
        return grid.empty() ? 0 : static_cast<int>(grid[0].size());
    }
}
    
std::optional<Position> findCellPosition(const Grid& grid, CellType target) {
    for (int r {0}; r < rowCount(grid); ++r) {
        for (int c {0}; c < colCount(grid); ++c) {
            if (grid[r][c] == target) {
                return Position{r, c};
            }
        }
    }
    return std::nullopt;
}

bool isInBounds(const Grid& grid, int row, int col) {
    return row >= 0 && row < rowCount(grid) &&
           col >= 0 && col < colCount(grid);
}

bool isTraversable(const Grid& grid, int row, int col) {
    return isInBounds(grid, row, col) && grid[row][col] != CellType::Wall;
}

std::vector<std::vector<bool>> createVisitedGrid(int rows, int cols) {
    return std::vector<std::vector<bool>>(rows, std::vector<bool>(cols, false));
}

std::optional<std::pair<Position, Position>> findStartAndEndPositions(const Grid& grid) {
    auto start = findCellPosition(grid, CellType::Start);
    auto end = findCellPosition(grid, CellType::End);
    if (!start || !end) {
        return std::nullopt;
    }
    return std::pair{*start, *end};
}

bool isGridEmpty(const Grid& grid) {
    return rowCount(grid) == 0 || colCount(grid) == 0;
}

bool validateExactlyOneStartAndEnd(const Grid& grid) {
    int startCount = 0;
    int endCount = 0;

    for (const auto& row : grid) {
        startCount += std::count(row.begin(), row.end(), CellType::Start);
        endCount += std::count(row.begin(), row.end(), CellType::End);
    }

    return startCount == 1 && endCount == 1;
}

bool validateGrid(const Grid& grid) {
    return !isGridEmpty(grid) && validateExactlyOneStartAndEnd(grid);
}

void resetGrid(Grid& grid) {
    for (auto& row : grid) {
        for (auto& cell : row) {
            cell = CellType::Open;
        }
    }
}