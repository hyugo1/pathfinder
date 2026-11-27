//main.cpp
#include <iostream>

#include "console.hpp"
#include "terminal.hpp"
#include "renderer.hpp"
#include "appstate.hpp"
#include "grid.hpp"
#include "ui.hpp"

void runApp(AppState& appState) {
    if (askForModeChoice() == 1) {
        runTerminalMode(appState);
    } else {
        runGuiMode(appState, chooseThreadedMode());
    }
}

int main() {

    AppState appState;
    appState.grid = Grid(ROWS, std::vector<CellType>(COLS, CellType::Open));

    runApp(appState);
    return 0;
}