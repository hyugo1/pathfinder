#pragma once
#include "../appstate.hpp"
#include "../ui.hpp"
#include "../input.hpp"
#include "../algorithms.hpp"

void toggleDelay();
void clearAll(AppState& appState, AnimationState& animationState);
void regenerateGrid(AppState& appState, AnimationState& animationState, const GenerationSettings& settings);
void selectAlgorithm(AppState& appState, UI& ui, Algorithm algo);
void applyUiAction(AppState& appState,AnimationState& animationState,GenerationSettings& generationState, UiAction action,UI& ui);
