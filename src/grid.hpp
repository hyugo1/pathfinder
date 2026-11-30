#pragma once

#include <utility>
#include <vector>
#include <optional>

enum class CellType { Open, Wall, Start, End, Path, Explored, Mud, Water };

constexpr int ROWS = 50;
constexpr int COLS = 50;

using Position = std::pair<int, int>;
using Grid = std::vector<std::vector<CellType>>;


int rowCount(const Grid& grid);
int colCount(const Grid& grid);
std::optional<Position> findCellPosition(const Grid& grid, CellType target);
bool isInBounds(const Grid& grid, int row, int col);
bool isTraversable(const Grid& grid, int row, int col);
std::vector<std::vector<bool>> createVisitedGrid(int rows, int cols);
bool isGridEmpty(const Grid& grid);
std::optional<std::pair<Position, Position>> findStartAndEndPositions(const Grid& grid);
bool validateExactlyOneStartAndEnd(const Grid& grid);
bool validateGrid(const Grid& grid);
void resetGrid(Grid& grid);