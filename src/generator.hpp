#pragma once
#include "grid.hpp"

Grid generateRandomGrid(int rows, int cols, double wallDensity = 30.0, double mudCount = 10.0, double waterCount = 10.0, unsigned int seed = 0);