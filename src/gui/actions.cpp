#include "actions.hpp"
#include "../searchworker.hpp"
#include "../ui.hpp"
#include "../generator.hpp"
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