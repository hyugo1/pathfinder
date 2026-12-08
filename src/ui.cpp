#include "ui.hpp"
#include "searchworker.hpp"
#include "grid.hpp"
#include "console.hpp"
#include "algorithms.hpp"
#include "input.hpp"
#include "appstate.hpp"
 
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <sstream>
#include <string>
#include <optional>
#include <stdexcept>
#include <SFML/System/Vector2.hpp>  
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Mouse.hpp>

UI::UI() {
    const float x = COLS * CELL_SIZE + UILayout::PANEL_GAP;
    auto addButton = [&](int row, std::string text, UiAction action, sf::Color color) {
        buttonList.emplace_back(
            sf::FloatRect({x, UILayout::PANEL_GAP + row * UILayout::BUTTON_GAP}, {UILayout::BUTTON_WIDTH, UILayout::BUTTON_HEIGHT}), text, action, color);
    };

    addButton(0, "Clear", UiAction::Clear, sf::Color(220, 227, 235));
    addButton(1, "Generate", UiAction::Generate, sf::Color(52, 199, 140));
    addButton(2, "DFS", UiAction::SelectDFS, sf::Color(186, 224, 253));
    addButton(3, "BFS", UiAction::SelectBFS, sf::Color(186, 224, 253));
    addButton(4, "A Star", UiAction::SelectAStar, sf::Color(186, 224, 253));
    addButton(5, "Dijkstra", UiAction::SelectDijkstra, sf::Color(186, 224, 253));
    addButton(6, "Delay Off", UiAction::ToggleDelay, sf::Color(214, 197, 234));
    // addButton(7, "Seed Lock", UiAction::ToggleSeedLock, sf::Color(240, 86,  230));

    auto addInputBox = [&](int row, std::string placeholder, std::string inputtext, InputLabel i, sf::Color color) {
        inputboxList.emplace_back(
            sf::FloatRect({x, UILayout::PANEL_GAP + row * UILayout::TEXTBOX_GAP}, {UILayout::TEXTBOX_WIDTH, UILayout::TEXTBOX_HEIGHT}), placeholder, inputtext, i, color);
    };

    addInputBox(8, "Seed: ", "", InputLabel::Seed, sf::Color(220, 232, 245));
    addInputBox(9, "Wall Density: ", "", InputLabel::WallDensity, sf::Color(220, 232, 245));
    addInputBox(10, "Mud Blob Density: ", "", InputLabel::MudBlobDensity, sf::Color(220, 232, 245));
    addInputBox(11, "Water Blob Density: ", "", InputLabel::WaterBlobDensity, sf::Color(220, 232, 245));

    auto addTextBox = [&](int row, std::string text, StatType s, sf::Color color) {
        textboxList.emplace_back(
            sf::FloatRect({x, UILayout::PANEL_GAP + row * UILayout::TEXTBOX_GAP}, {UILayout::TEXTBOX_WIDTH, UILayout::TEXTBOX_HEIGHT}), text, s, color);
    };

    addTextBox(13, "Algorithm: ", StatType::AlgorithmName, sf::Color(180, 208, 242));
    addTextBox(14, "Nodes Explored: ", StatType::TotalNodesExplored, sf::Color(180, 208, 242));
    addTextBox(15, "Total Cost: ", StatType::TotalCost, sf::Color(180, 208, 242));
    addTextBox(16, "Path Length: ", StatType::PathLength, sf::Color(180, 208, 242));


    consolebox.rect = sf::FloatRect({x, UILayout::PANEL_GAP + 17 * UILayout::CONSOLE_GAP}, {UILayout::CONSOLE_WIDTH, UILayout::CONSOLE_HEIGHT});
    consolebox.title = "Console";
    consolebox.color = sf::Color(38, 52, 69);


    if (!font.openFromFile("assets/OpenSans-Regular.ttf")) {
        throw std::runtime_error("Failed to load both fonts!");
    }
}

void UI::drawButtons(sf::RenderWindow& window) {
    for (const Button& b : buttonList) {
        sf::RectangleShape box(b.rect.size);
        box.setPosition(b.rect.position);
        sf::Color color = b.color;
        std::string labelText = b.text;
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        
        if (b.rect.contains(static_cast<sf::Vector2f>(mousePos))) {
            //make color lighter
            color.r = std::min(255, color.r + 40);
            color.g = std::min(255, color.g + 40);
            color.b = std::min(255, color.b + 40);
        }
        
        if (THREAD_SLEEP_SECONDS == 2 && b.action == UiAction::ToggleDelay) {
            color.r = 152;
            color.g = 86;
            color.b = 230;
            labelText = "Delay On";
        }

        box.setFillColor(color);
        box.setOutlineThickness(1);
        box.setOutlineColor(sf::Color(100, 100, 100));
        
        sf::Text label(font, labelText, 15); 
        label.setFillColor(sf::Color::Black);
        
        // Center the label inside b.rect
        sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.position + bounds.size / 2.f);
        label.setPosition(b.rect.getCenter());

        window.draw(box);
        window.draw(label);
    }
}

void UI::drawTextBoxes(sf::RenderWindow& window, const AppState& appState) {
    for (const TextBox& t : textboxList) {
        sf::RectangleShape box(t.rect.size);
        box.setPosition(t.rect.position);
        sf::Color color = t.color;
        std::string labelText = t.text;
        box.setFillColor(color);
        box.setOutlineThickness(1);
        box.setOutlineColor(sf::Color(100, 100, 100));
        
        switch(t.statType) {
            case StatType::AlgorithmName:
                labelText = "Algorithm: " + algorithmName(appState.chosenAlgo);
                break;
            case StatType::TotalNodesExplored:
                labelText = "Nodes Explored: " + std::to_string(appState.result.explorationOrder.size());
                break;
            case StatType::TotalCost:
                labelText = "Total Cost: " + std::to_string(appState.result.totalCost);
                break;
            case StatType::PathLength:
                labelText = "Path Length: " + std::to_string(appState.result.path.size());
                break;
        }

        sf::Text label(font, labelText, 15); 
        label.setFillColor(sf::Color::Black);

        // Center the label inside b.rect
        sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.position + bounds.size / 2.f);
        label.setPosition(t.rect.getCenter());

        window.draw(box);
        window.draw(label);
    }   
}


void UI::drawInputBoxes(sf::RenderWindow& window) {
    for (const InputBox& i : inputboxList) {
        sf::RectangleShape box(i.rect.size);
        box.setPosition(i.rect.position);
        sf::Color color = i.color;
        std::string placeholder = i.placeholder;
        std::string inputText = i.inputtext;
        InputLabel inputLabel = i.label;
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        if (i.rect.contains(static_cast<sf::Vector2f>(mousePos))) {
            //make color lighter
            color.r = std::min(255, color.r + 40);
            color.g = std::min(255, color.g + 40);
            color.b = std::min(255, color.b + 40);
        }

        box.setFillColor(color);
        box.setOutlineThickness(1);
        box.setOutlineColor(sf::Color(100, 100, 100));

        switch(inputLabel) {
             case InputLabel::Seed:
                placeholder = "Seed: " + i.inputtext;
                break;
            case InputLabel::WallDensity:
                placeholder = "Wall Density: " + i.inputtext;
                break;
            case InputLabel::MudBlobDensity:
                placeholder = "Mud Blob Density: " + i.inputtext;
                break;
            case InputLabel::WaterBlobDensity:
                placeholder = "Water Blob Density: " + i.inputtext;
                break;
            case InputLabel::None:
                placeholder = "NONE" + i.inputtext;
                break;
            default:
                placeholder = "ERROR";
                break;
        }

        sf::Text label(font, placeholder, 15);
        label.setFillColor(sf::Color::Black);

        // Center the label inside b.rect
        sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.position + bounds.size / 2.f);
        label.setPosition(i.rect.getCenter());

        window.draw(box);
        window.draw(label);
    }   
}
void UI::drawConsoleBox(sf::RenderWindow& window) {
    sf::RectangleShape box(consolebox.rect.size);

    box.setPosition(consolebox.rect.position);
    box.setFillColor(consolebox.color);
    box.setOutlineThickness(1);
    box.setOutlineColor(sf::Color(200, 200, 200));

    window.draw(box);

    const float x = consolebox.rect.position.x;
    const float y = consolebox.rect.position.y;
    sf::Text title(font, consolebox.title, 15);
    title.setPosition({x, y});
    title.setFillColor(sf::Color(255, 255, 255));
    window.draw(title);

    int margin = 20;
    for (int i {0}; i < static_cast<int>(consoleOutput.size()); ++i) {
        sf::Text inputtext(font, consoleOutput[i], 15);
        inputtext.setPosition({x + 20, y + margin});
        margin+=15;
        inputtext.setFillColor(sf::Color(220, 232, 245));
        window.draw(inputtext);    
    }
}

void UI::draw(sf::RenderWindow& window, const AppState& appState) {
    drawButtons(window);
    drawTextBoxes(window, appState);
    drawInputBoxes(window);
    drawConsoleBox(window);
}

void UI::log(const std::string& message) {
    if (static_cast<int>(consoleOutput.size()) >= UILayout::MAX_LOG_LINES) {
        consoleOutput.pop_front();
    }
    consoleOutput.push_back(message);
}

void UI::logSeed(const std::string& message, unsigned int seed) {
    if (static_cast<int>(consoleOutput.size()) >= UILayout::MAX_LOG_LINES) {
        consoleOutput.pop_front();
    }
    std::string newseed = std::to_string(seed);
    std::string newMessage = message + newseed;
    consoleOutput.push_back(newMessage);
}

void UI::logDouble(const std::string& message, GenerationSettings& generationState, InputLabel label) {
    if (static_cast<int>(consoleOutput.size()) >= UILayout::MAX_LOG_LINES) {
        consoleOutput.pop_front();
    }

    double value = 0.0;

    switch (label) {
        case InputLabel::WallDensity:
            value = generationState.wallDensity;
            break;

        case InputLabel::MudBlobDensity:
            value = generationState.mudCount;
            break;

        case InputLabel::WaterBlobDensity:
            value = generationState.waterCount;
            break;

        default:
            return;
    }

    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << value;

    consoleOutput.push_back(message + stream.str());
}


UiAction UI::handleClick(sf::Vector2i pos) {
    for (const Button& b : buttonList) {
        if (b.rect.contains(static_cast<sf::Vector2f>(pos))) {
            return b.action;
        }
    }
    return UiAction::None;
}

std::ostream& operator<<(std::ostream& os, InputLabel input) {
    switch (input) {
        case InputLabel::None:  os << "NONE"; break;
        case InputLabel::Seed:  os << "seed"; break;
        case InputLabel::WallDensity:   os << "Wall density"; break;
        case InputLabel::WaterBlobDensity: os << "Water Blob Density"; break;
        case InputLabel::MudBlobDensity: os << "Mud Blob Density"; break;
        default:              os << '?'; break;
    }
    return os;
}

InputLabel UI::handleInputBoxClick(sf::Vector2i pos) {
    for (const InputBox& i : inputboxList) {
        if (i.rect.contains(static_cast<sf::Vector2f>(pos))) {
            focusedInput = i.label;            
            std::cout << focusedInput << '\n';
            return focusedInput;
        }
    }
    focusedInput = InputLabel::None;
    return focusedInput;
}


void UI::handleTyping(char32_t c) {
    for (InputBox& i : inputboxList) {
        if (focusedInput == i.label) {
            std::cout << static_cast<char>(c);
            i.inputtext += static_cast<char>(c);
        }
    }
}

void UI::handleDelete() {
    for (InputBox& i : inputboxList) {
        if (focusedInput == i.label) {
            if (!i.inputtext.empty()) {
                i.inputtext.pop_back();
            }
        }
    }
}

std::ostream& operator<<(std::ostream& os, const GenerationSettings& settings) {
    os << "Seed: " << settings.seed.value_or(0) << '\n'
       << "Wall density: " << settings.wallDensity << '\n'
       << "Water Count: " << settings.waterCount << '\n'
       << "Mud count: " << settings.mudCount;
    return os;
}

void UI::handleEnter(GenerationSettings& generationState) {
    for (InputBox& i : inputboxList) {
        if (focusedInput != i.label) continue;
            auto result = parseUserInput(focusedInput, i.inputtext);

            if (!result) {
                std::cout << "Please correct your input.\n";
                log("Please correct your input.\n");
                return;
            }

            switch(focusedInput) {
                case InputLabel::Seed:
                    generationState.seed = std::get<unsigned int>(*result);
                    logSeed("Entered seed: ", std::get<unsigned int>(*result));
                    break;
                case InputLabel::WallDensity:
                    generationState.wallDensity = std::get<double>(*result);
                    logDouble("Entered WallDensity: ", generationState, focusedInput);
                    break;
                case InputLabel::MudBlobDensity:
                    generationState.mudCount = std::get<double>(*result);
                    logDouble("Entered Mud Density: ", generationState, focusedInput);
                    break;
                case InputLabel::WaterBlobDensity:
                    generationState.waterCount = std::get<double>(*result);
                    logDouble("Entered Water Density: ", generationState, focusedInput);
                    break;
                case InputLabel::None:
                    return;
            }
            return;
        }
}