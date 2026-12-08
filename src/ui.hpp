#pragma once
 
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>  
#include <string>
#include <vector>
#include <deque>
#include "appstate.hpp"
#include "input.hpp"

namespace UILayout {
    constexpr int PANEL_WIDTH = 250;
    constexpr int PANEL_GAP = 10;
    
    constexpr float BUTTON_WIDTH = PANEL_WIDTH - 20.0f;
    constexpr float BUTTON_HEIGHT = 40.0f;
    constexpr float BUTTON_GAP = 50.0f;

    constexpr float TEXTBOX_WIDTH = PANEL_WIDTH - 20.0f;
    constexpr float TEXTBOX_HEIGHT = 40.0f;
    constexpr float TEXTBOX_GAP = 50.0f;

    constexpr float CONSOLE_WIDTH = PANEL_WIDTH - 20.0f;
    constexpr float CONSOLE_HEIGHT = 100.0f;
    constexpr float CONSOLE_GAP = 50.0f;

    constexpr int MAX_LOG_LINES = 3;
}

enum class UiAction {
    None,
    Generate,
    Clear,
    SelectDFS,
    SelectBFS,
    SelectAStar,
    SelectDijkstra,
    ToggleDelay,
    ToggleSeedLock,
};

enum class StatType {
    AlgorithmName,
    TotalNodesExplored,
    TotalCost,
    PathLength
};

class UI {
    private: 
        struct Button {
            sf::FloatRect rect;
            std::string text;
            UiAction action;
            sf::Color color;

            Button (sf::FloatRect r, std::string t, UiAction a, sf::Color c) : rect(r), text(t), action(a), color(c) {}
        };

        std::vector<Button> buttonList;

        //labels need an sf::Font and sf::Text
        sf::Font font;

        struct TextBox {
            sf::FloatRect rect;
            std::string text;
            StatType statType;
            sf::Color color;

            TextBox (sf::FloatRect r, std::string t, StatType s, sf::Color c) : rect(r), text(t), statType(s), color(c) {}
        };

        std::vector<TextBox> textboxList;


        struct InputBox {
            sf::FloatRect rect;
            std::string placeholder;
            std::string inputtext;
            InputLabel label;
            sf::Color color;

            InputBox(sf::FloatRect rect, std::string placeholder, std::string text, InputLabel label, sf::Color color)
                : rect(rect), placeholder(placeholder), inputtext(text), label(label), color(color) {}
        };

        std::vector<InputBox> inputboxList;

        InputLabel focusedInput = InputLabel::None;


        struct ConsoleBox {
            sf::FloatRect rect;
            std::string title;
            sf::Color color;
        };

        ConsoleBox consolebox;
        std::deque<std::string> consoleOutput;

    public:
        UI();
        void drawButtons(sf::RenderWindow& window);
        void drawTextBoxes(sf::RenderWindow& window, const AppState& appState);
        void drawInputBoxes(sf::RenderWindow& window);
        void drawConsoleBox(sf::RenderWindow& window);
        void draw(sf::RenderWindow& window, const AppState& appState);
        void log(const std::string& message);
        void logSeed(const std::string& message, unsigned int seed);
        void logDouble(const std::string& message, GenerationSettings& generationState, InputLabel label);
        UiAction handleClick(sf::Vector2i pos);
        InputLabel handleInputBoxClick(sf::Vector2i pos);
        void handleTyping(char32_t c);
        void handleDelete();
        void handleEnter(GenerationSettings& generationState);
};