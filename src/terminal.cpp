#include "terminal.hpp"
#include "appstate.hpp"
#include "console.hpp"
#include "algorithms.hpp"
#include "grid.hpp"
#include "generator.hpp"
#include <string>
#include <fstream>
#include <optional>
#include <iostream>
#include <vector>
#include <cstddef>

std::string parseLine(const std::string& line) {
    std::string result;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\'') {
            if (i + 1 < line.size()) {
                result += line[i + 1];
                i += 2; // skip 'X'
            }
        }
    }
    return result;
}

Grid readFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file: " << filename << '\n';
        return {};
    }

    std::string line;
    Grid grid;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '@') {
            continue;
        }
        if (line[0] == '+' || line[0] == '-') {
            line = line.substr(1);
        }
        std::string parsed = parseLine(line);
        if (!parsed.empty()) {
            std::vector<CellType> row;
            for (char c : parsed) {
                switch (c) {
                    case '#': row.push_back(CellType::Wall); break;
                    case '.': row.push_back(CellType::Open); break;
                    case 'S': row.push_back(CellType::Start); break;
                    case 'E': row.push_back(CellType::End); break;
                    case '*': row.push_back(CellType::Path); break;
                    case 'o': row.push_back(CellType::Explored); break;
                    case 'M': row.push_back(CellType::Mud); break;
                    case 'W': row.push_back(CellType::Water); break;
                    default: row.push_back(CellType::Open);
                }
            }
            grid.push_back(row);
        }
    }

    return grid;
}

void runTerminalMode(AppState& appState) {
    std::optional<unsigned int> seed{askForSeed()};
    if (!seed) {
        return;
    }
    std::optional<double> wallDensity{askForWallDensity()};
    if (!wallDensity) {
        return;
    }
    std::optional<double> mudCount{askForMudCount()};
    if (!mudCount) {
        return;
    }
    std::optional<double> waterCount{askForWaterCount()};
    if (!waterCount) {
        return;
    }

    appState.grid = generateRandomGrid(ROWS, COLS, *wallDensity, *mudCount, *waterCount, *seed);
    // appState.grid = readFromFile("grids/testgrid.txt");
    
    if (!validateGrid(appState.grid)) {
        return;
    }

    auto positions = findStartAndEndPositions(appState.grid);
    if (!positions) return;
    auto [start, end] = *positions;
    appState.start = start;
    appState.end = end;

    Algorithm algorithmChoice {askForAlgorithmChoice()};
    
    appState.chosenAlgo = algorithmChoice;

    appState.result = runSearch(appState.grid, appState.start, appState.end, appState.chosenAlgo);
    
    Grid copy = appState.grid;
    printTerminalGridAndStats(copy, appState.result, appState.chosenAlgo);
}