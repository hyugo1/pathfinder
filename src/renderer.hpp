#pragma once

#include "grid.hpp"
#include "appstate.hpp"
#include "searchworker.hpp"
#include "ui.hpp"
#include <SFML/Graphics.hpp>
#include <optional>

void handleKeyboardEvent(AppState& appState, AnimationState& animationState, GenerationSettings& generationState, const std::optional<sf::Event>& event, sf::RenderWindow& window);
void handleMouseEvent(AppState& appState, AnimationState& animationState, const std::optional<sf::Event>& event, const sf::RenderWindow& window);
void handleTextInputEvent(AppState& appState, GenerationSettings& generationState, const std::optional<sf::Event>& event, UI& ui);
void processWorkerResult(AppState& appState, AnimationState& animationState, SearchWorker& worker);
void processGridChanges(AppState& appState, AnimationState& animationState, bool threadedMode
, SearchWorker& worker);
void clearAll(AppState& appState, AnimationState& animationState);
void applyUiAction(AppState& appState, AnimationState& animationState, GenerationSettings& generationState, UiAction action, UI& ui);
sf::Vector2u logicalWindowSize();
sf::RenderWindow createWindow();
sf::View makeLetterboxView(sf::Vector2u windowSize, sf::Vector2f logicalSize);
void processGUIFrame(sf::RenderWindow& window, AppState& appState, AnimationState
& animationState, GenerationSettings& generationState, bool threadedMode, SearchWorker& worker, UI& ui, sf::Vector2f logicalSize);
void renderGUI(sf::RenderWindow& window, const AppState& appState, const AnimationState& animationState);
void runGuiMode(AppState& appState, bool threadedMode);
void setCellColor(sf::RectangleShape& cell, CellType cellType, const AnimationState& animationState, int row, int col);