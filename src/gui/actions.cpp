#include "actions.hpp"
#include "../searchworker.hpp"
#include "../ui.hpp"
#include "../generator.hpp"
#include "../console.hpp"
#include "../appstate.hpp"
#include "../input.hpp"
#include "../grid.hpp"
#include "../algorithms.hpp"
#include <iostream>

void toggleDelay() {
    if (THREAD_SLEEP_SECONDS == 2) {
        std::cout << "Removing delay.\n";
        THREAD_SLEEP_SECONDS = 0;
    } else {
        std::cout << "Adding delay of 2 second to make threading more visible.\n";
        THREAD_SLEEP_SECONDS = 2;
    }
}

void regenerateGrid(AppState& appState, AnimationState& animationState, const GenerationSettings& settings) {
    if (!settings.seed) return;

    appState.grid = generateRandomGrid(ROWS, COLS, settings.wallDensity, settings.mudCount, settings.waterCount, *settings.seed);
    auto positions = findStartAndEndPositions(appState.grid);
    if (!positions) return;
    appState.start = positions->first;
    appState.end = positions->second;
    appState.statsRequested = false;
    appState.gridChanged = true;
    appState.chosenAlgo = Algorithm::None;
    resetSearchState(appState.result, animationState);
    ++appState.latestVersion;  
}

void clearAll(AppState& appState, AnimationState& animationState) {
    std::cout << "Clearing the entire grid.\n";
    appState.gridChanged = true;
    appState.chosenAlgo = Algorithm::None;
    appState.start = {-1, -1};
    appState.end = {-1, -1};
    
    appState.statsRequested = false;
    resetGrid(appState.grid);
    resetSearchState(appState.result, animationState);
    ++appState.latestVersion; 
}

void selectAlgorithm(AppState& appState, UI& ui, Algorithm algo) {
    ui.log("Selected: " + algorithmName(algo) + ".\n");
    printAlgorithmName(algo);
    appState.chosenAlgo = algo;
    appState.gridChanged = true;
    appState.statsRequested = true;
}

void applyUiAction(AppState& appState, AnimationState& animationState, GenerationSettings& generationState, UiAction action, UI& ui) {
    switch (action) {
        case UiAction::Clear:
            ui.log("Clearing grid.\n");
            clearAll(appState, animationState);
            break;
        case UiAction::Generate:
            ui.log("Generating new grid...\n");
            regenerateGrid(appState, animationState, generationState);
            break;
        case UiAction::SelectDFS:
            selectAlgorithm(appState, ui, Algorithm::DFS);
            break;
        case UiAction::SelectBFS:
            selectAlgorithm(appState, ui, Algorithm::BFS);
            break;
        case UiAction::SelectAStar:
            selectAlgorithm(appState, ui, Algorithm::AStar);
            break;
        case UiAction::SelectDijkstra:
            selectAlgorithm(appState, ui, Algorithm::Dijkstra);
            break;
        case UiAction::ToggleDelay:
            ui.log("Toggling delay.\n");
            toggleDelay();
            break;
        case UiAction::ToggleSeedLock:
            break;
        case UiAction::None:
            break;
    }
}