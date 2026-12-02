#include "inputcontroller.hpp"
#include "actions.hpp"

InputController::InputController(AppState& appState, AnimationState& animationState,
                                 GenerationSettings& settings, UI& ui, sf::RenderWindow& window)
    : appState_(appState), animationState_(animationState),
      settings_(settings), ui_(ui), window_(window) {}

void InputController::handleKeyboardEvent(const std::optional<sf::Event>& event) {
    if (!event.has_value()) return;

    if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
        switch (keyPressed->code) {
            case sf::Keyboard::Key::Escape: window_.close(); break;
            case sf::Keyboard::Key::C: clearAll(appState_, animationState_); break;
            case sf::Keyboard::Key::D: toggleDelay(); break;
            case sf::Keyboard::Key::G: regenerateGrid(appState_, animationState_, settings_); break;
            default: break;
        }
    }
}

void InputController::handleTextInputEvent(const std::optional<sf::Event>& event) {
    if (!event.has_value()) {
        return;
    }
    
    if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
        if (textEntered->unicode == 8) {
            //backspace
            ui_.handleDelete();
        } else if (textEntered->unicode == 10) {
            //Enter
            ui_.handleEnter(settings_);
        } else if (textEntered->unicode < 128) {
            ui_.handleTyping(textEntered->unicode);
        }
    }
}