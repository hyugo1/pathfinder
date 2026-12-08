#include "appstate.hpp"
#include "searchworker.hpp"
#include "algorithms.hpp"
#include "grid.hpp"
#include "console.hpp"
#include "renderer.hpp"
#include "ui.hpp"
#include "input.hpp"
#include "gui/inputcontroller.hpp"
#include <chrono>
#include <optional>
#include <thread>
#include <algorithm>                          // std::min

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/ContextSettings.hpp>
#include <SFML/Window/WindowEnums.hpp>        // sf::Style, sf::State
#include <SFML/Window/Event.hpp>

namespace {
    void setCellColor(sf::RectangleShape& cell, CellType cellType, const AnimationState& animationState, int row, int col) {
        switch (cellType) {
            case CellType::Open:  cell.setFillColor(sf::Color(222, 222, 222)); break;
            case CellType::Wall:  cell.setFillColor(sf::Color(61, 72, 92)); break;
            case CellType::Path:  cell.setFillColor(sf::Color(255, 171, 64)); break;
            case CellType::Explored:  cell.setFillColor(sf::Color(196, 181, 253)); break;
            case CellType::Start: cell.setFillColor(sf::Color(16, 185, 129)); break;
            case CellType::End:   cell.setFillColor(sf::Color(99, 102, 241)); break;
            case CellType::Mud:   cell.setFillColor(sf::Color(166, 124, 92)); break;
            case CellType::Water: cell.setFillColor(sf::Color(56, 189, 248)); break;
        }

        if (animationState.animatedGrid[row][col] && cellType != CellType::Start && cellType != CellType::End && cellType != CellType::Mud && cellType != CellType::Water && cellType != CellType::Wall) {
            cell.setFillColor(sf::Color(196, 181, 253));
        }
        
        if (animationState.animatedPath[row * COLS + col] && cellType != CellType::Start && cellType != CellType::End) {
            cell.setFillColor(sf::Color(255, 171, 64));
        }
    }
    
    void processWorkerResult(AppState& appState, AnimationState& animationState, SearchWorker& worker) {
        if (const std::optional<Response> response = worker.poll()) {
            if (response->version == appState.latestVersion) {
                appState.result = response->result;
                displayPerformanceStats(appState.statsRequested, appState.chosenAlgo, appState.result, response->executionTimeMs);
                resetAnimationStates(animationState);
            }
        }
    }
    
    void processGridChanges(AppState& appState, AnimationState& animationState, bool threadedMode, SearchWorker& worker) {
        if (appState.gridChanged) {
            if (threadedMode) {
                if (appState.start.first != -1 && appState.end.first != -1) {
                    worker.submit(Request{appState.grid, appState.start, appState.end, appState.chosenAlgo, ++appState.latestVersion});
                }
            } else {
                if (appState.start.first != -1 && appState.end.first != -1) {
                    std::this_thread::sleep_for(std::chrono::seconds(THREAD_SLEEP_SECONDS));
                    double executionTime = measureExecutionTime([&]() {
                    appState.result = runSearch(appState.grid, appState.start, appState.end, appState.chosenAlgo);
                });
                
                displayPerformanceStats(appState.statsRequested, appState.chosenAlgo, appState.result, executionTime);
                resetAnimationStates(animationState);
                }
            }
            appState.gridChanged = false;
        }
    }

    sf::Vector2u logicalWindowSize() {
        return {COLS * CELL_SIZE + UILayout::PANEL_WIDTH, ROWS * CELL_SIZE};
    }

    sf::View makeLetterboxView(sf::Vector2u windowSize, sf::Vector2f logicalSize) {
        sf::View view(sf::FloatRect({0.f, 0.f}, logicalSize));

        float windowRatio  = static_cast<float>(windowSize.x) / windowSize.y;
        float logicalRatio = logicalSize.x / logicalSize.y;

        float sizeX = 1.f, sizeY = 1.f, posX = 0.f, posY = 0.f;
        if (windowRatio > logicalRatio) {
            sizeX = logicalRatio / windowRatio;
            posX  = (1.f - sizeX) / 2.f;
        } else {
            sizeY = windowRatio / logicalRatio;
            posY  = (1.f - sizeY) / 2.f;
        }
        view.setViewport(sf::FloatRect({posX, posY}, {sizeX, sizeY}));
        return view;
    }

    sf::RenderWindow createWindow() {
        const sf::Vector2u logical = logicalWindowSize();
        const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;

        //leave room for taskbar / title bar; never upscale past 1:1
        const float scale = std::min({desktop.x * 0.9f / logical.x, desktop.y * 0.85f / logical.y, 1.f});

        const sf::Vector2u windowSize {static_cast<unsigned>(logical.x * scale), static_cast<unsigned>(logical.y * scale)};

        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;
        sf::RenderWindow window(sf::VideoMode(windowSize), "Pathfinding Visualizer",
                                sf::Style::Default, sf::State::Windowed, settings);
        window.setView(makeLetterboxView(windowSize, sf::Vector2f(logical)));
        return window;
    }

    void processGUIFrame(sf::RenderWindow& window, AppState& appState, AnimationState& animationState, bool threadedMode, SearchWorker& worker, InputController input) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto* resized = event->getIf<sf::Event::Resized>())
                window.setView(makeLetterboxView(resized->size, sf::Vector2f(logicalWindowSize())));

            input.handleKeyboardEvent(event);
            input.handleTextInputEvent(event);
            input.handleMouseClick(event);
            input.handleMouseEvent(event);
        }

        processGridChanges(appState, animationState, threadedMode, worker);
        
        if (threadedMode) {
            processWorkerResult(appState, animationState, worker);
        }

        updateAnimation(animationState, appState);
    }

    void renderGUI(sf::RenderWindow& window, const AppState& appState, const AnimationState& animationState) {
        sf::RectangleShape cell({CELL_SIZE, CELL_SIZE});
        cell.setOutlineThickness(1);
        cell.setOutlineColor(sf::Color(10, 12, 18));
        
        for (int row {0}; row < ROWS; ++row) {
            for (int col {0}; col < COLS; ++col) {

                cell.setPosition({col * CELL_SIZE * 1.f, row * CELL_SIZE * 1.f});

                setCellColor(cell, appState.grid[row][col], animationState, row, col);


                window.draw(cell);
            }
        }
    }
}


void runGuiMode(AppState& appState, bool threadedMode) {
    
    AnimationState animationState;
    GenerationSettings generationState;    
    SearchWorker worker;
    UI ui;
    ui.log("Welcome to the pathfinder!\n");
    sf::RenderWindow window = createWindow();
    InputController input(appState, animationState, generationState, ui, window);

    while (window.isOpen()) {

        // --- EVENT ---
        processGUIFrame(window, appState, animationState, threadedMode, worker, input);

        // --- RENDER ---
        window.clear(sf::Color(244, 246, 250));

        renderGUI(window, appState, animationState);
        ui.draw(window, appState);

        window.display();
    }
}