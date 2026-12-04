#pragma once
#include "../appstate.hpp"
#include "../ui.hpp"

void toggleDelay();
void clearAll(AppState& appState, AnimationState& animationState);
void regenerateGrid(AppState& appState, AnimationState& animationState, const GenerationSettings& settings);