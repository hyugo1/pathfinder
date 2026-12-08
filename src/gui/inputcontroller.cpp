#include "inputcontroller.hpp"
#include "actions.hpp"
#include "../input.hpp"
#include "../appstate.hpp"
#include "../ui.hpp"
#include "../grid.hpp" 

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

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

void InputController::handleMouseClick(const std::optional<sf::Event>& event) {
    if (!event.has_value()) return;

    if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePressed->button != sf::Mouse::Button::Left) return;

        sf::Vector2f world = window_.mapPixelToCoords(mousePressed->position);
        sf::Vector2i logicalPos = static_cast<sf::Vector2i>(world);

        UiAction action = ui_.handleClick(logicalPos);
        applyUiAction(appState_, animationState_, settings_, action, ui_);
        ui_.handleInputBoxClick(logicalPos);
    }
}

void InputController::handleTextInputEvent(const std::optional<sf::Event>& event) {
    if (!event.has_value()) return;
    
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

void InputController::handleMouseEvent(const std::optional<sf::Event>& event) {
    if (!event.has_value()) return;
    
    if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
        sf::Vector2f world = window_.mapPixelToCoords(mousePressed->position);
        int col = static_cast<int>(world.x) / CELL_SIZE;
        int row = static_cast<int>(world.y) / CELL_SIZE;
        
        if (row >= 0 && row < ROWS && col >= 0 && col < COLS) {
            switch (mousePressed->button) {
                case sf::Mouse::Button::Left:
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
                        updateCellType(appState_, animationState_, row, col, CellType::Mud);
                    } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl)) {
                        updateCellType(appState_, animationState_, row, col, CellType::Water);
                    } else {
                        updateCellType(appState_, animationState_, row, col, CellType::Wall);
                    }
                    break;
                case sf::Mouse::Button::Right:
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
                        updateCellType(appState_, animationState_, row, col, CellType::Start);
                    } else {
                        updateCellType(appState_, animationState_, row, col, CellType::End);
                    }
                    break;
                default:
                    break;
            }
        }
    }
}