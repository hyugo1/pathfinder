#pragma once

#include "../appstate.hpp"
#include "../input.hpp"
#include "../ui.hpp"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>
#include <optional>

class InputController {
public:
    InputController(AppState& appState, AnimationState& animationState,
                    GenerationSettings& settings, UI& ui, sf::RenderWindow& window);

    void handleKeyboardEvent(const std::optional<sf::Event>& event);
    void handleMouseClick(const std::optional<sf::Event>& event);
    void handleTextInputEvent(const std::optional<sf::Event>& event);
    void handleMouseEvent(const std::optional<sf::Event>& event);

private:
    AppState& appState_;
    AnimationState& animationState_;
    GenerationSettings& settings_;
    UI& ui_;
    sf::RenderWindow& window_;
};