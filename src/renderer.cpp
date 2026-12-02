#include "appstate.hpp"
#include "searchworker.hpp"
#include "algorithms.hpp"
#include "grid.hpp"
#include "console.hpp"
#include "renderer.hpp"
#include "generator.hpp"
#include "ui.hpp"
#include <SFML/Graphics.hpp>
#include <chrono>
#include <iostream>
#include <optional>
#include <thread>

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

    void regenerateGrid(AppState& appState, AnimationState& animationState,
                    const GenerationSettings& settings) {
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
    
    void handleKeyboardEvent(AppState& appState, AnimationState& animationState, GenerationSettings& generationState, const std::optional<sf::Event>& event, sf::RenderWindow& window) {
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            //FIXME: add start and end setter reminder if no generation and select algo first
            switch (keyPressed->code) {
                case sf::Keyboard::Key::Escape:
                    window.close();
                    break;
                case sf::Keyboard::Key::C:
                    clearAll(appState, animationState);
                    break;
                case sf::Keyboard::Key::D:
                    toggleDelay();
                    break;
                case sf::Keyboard::Key::G:
                    regenerateGrid(appState, animationState, generationState);
                    break;
                case sf::Keyboard::Key::LShift:
                    break;
                default:
                    break;
            }
        }
    }
    
    void handleMouseEvent(AppState& appState, AnimationState& animationState, const std::optional<sf::Event>& event, const sf::RenderWindow& window) {
        if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            sf::Vector2f world = window.mapPixelToCoords(mousePressed->position);
            int col = static_cast<int>(world.x) / CELL_SIZE;
            int row = static_cast<int>(world.y) / CELL_SIZE;
            
            if (row >= 0 && row < ROWS && col >= 0 && col < COLS) {
                switch (mousePressed->button) {
                    case sf::Mouse::Button::Left:
                        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
                            updateCellType(appState, animationState, row, col, CellType::Mud);
                        } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl)) {
                            updateCellType(appState, animationState, row, col, CellType::Water);
                        } else {
                            updateCellType(appState, animationState, row, col, CellType::Wall);
                        }
                        break;
                    case sf::Mouse::Button::Right:
                        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
                            updateCellType(appState, animationState, row, col, CellType::Start);
                        } else {
                            updateCellType(appState, animationState, row, col, CellType::End);
                        }
                        break;
                    default:
                        std::cout << "Unknown mouse button pressed.\n";
                        break;
                }
            }
        }
    }
    
    
    void handleTextInputEvent(GenerationSettings& generationState, const std::optional<sf::Event>& event, UI& ui) {
        if (!event.has_value()) {
            return;
        }
        
        if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
            if (textEntered->unicode == 8) {
                //backspace
                ui.handleDelete();
            } else if (textEntered->unicode == 10) {
                //Enter
                ui.handleEnter(generationState);
                // } else if (textEntered->unicode == ) {
                    // whitespace
                    
                } else if (textEntered->unicode < 128) {
                    ui.handleTyping(textEntered->unicode);
                }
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

    void toggleDelay() {
        if (THREAD_SLEEP_SECONDS == 2) {
            std::cout << "Removing delay.\n";
            THREAD_SLEEP_SECONDS = 0;
        } else {
            std::cout << "Adding delay of 2 second to make threading more visible.\n";
            THREAD_SLEEP_SECONDS = 2;
        }
    }

    void applyUiAction(AppState& appState, AnimationState& animationState, GenerationSettings& generationState, UiAction action, UI& ui) {
        switch (action) {
            case UiAction::Clear:
                clearAll(appState, animationState);
                ui.log("Clearing grid.\n");
                break;
            case UiAction::Generate: {
                ui.log("Generating new grid...\n");
                regenerateGrid(appState, animationState, generationState);
                break;
            }
            case UiAction::SelectDFS:
                printAlgorithmName(Algorithm::DFS);
                ui.log("Selected: DFS.\n");
                appState.chosenAlgo = Algorithm::DFS;
                appState.gridChanged = true;
                appState.statsRequested = true;
                break;
            case UiAction::SelectBFS:
                printAlgorithmName(Algorithm::BFS);
                ui.log("Selected: BFS.\n");
                appState.chosenAlgo = Algorithm::BFS;
                appState.gridChanged = true;
                appState.statsRequested = true;
                break;
            case UiAction::SelectAStar:
                printAlgorithmName(Algorithm::AStar);
                ui.log("Selected: A star.\n");
                appState.chosenAlgo = Algorithm::AStar;
                appState.gridChanged = true;
                appState.statsRequested = true;
                break;
            case UiAction::SelectDijkstra:
                printAlgorithmName(Algorithm::Dijkstra);
                ui.log("Selected: Dijkstra.\n");
                appState.chosenAlgo = Algorithm::Dijkstra;
                appState.gridChanged = true;
                appState.statsRequested = true;
                break;
            case UiAction::ToggleDelay:
                ui.log("Toggling delay.\n");
                toggleDelay();
                break;
            case UiAction::ToggleSeedLock:
                break;
            case UiAction::None:
                break;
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

    void processGUIFrame(sf::RenderWindow& window, AppState& appState, AnimationState& animationState, GenerationSettings& generationState, bool threadedMode, SearchWorker& worker, UI& ui) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mousePressed->button == sf::Mouse::Button::Left) {
                    sf::Vector2f world = window.mapPixelToCoords(mousePressed->position);
                    sf::Vector2i logicalPos = static_cast<sf::Vector2i>(world);
                    UiAction action = ui.handleClick(logicalPos);
                    applyUiAction(appState, animationState, generationState, action, ui);
                    ui.handleInputBoxClick(logicalPos);
                }
            }
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto* resized = event->getIf<sf::Event::Resized>())
                window.setView(makeLetterboxView(resized->size, sf::Vector2f(logicalWindowSize())));

            handleKeyboardEvent(appState, animationState, generationState, event, window);
            handleMouseEvent(appState, animationState, event, window);
            handleTextInputEvent(generationState, event, ui);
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

    while (window.isOpen()) {

        // --- EVENT ---
        processGUIFrame(window, appState, animationState, generationState, threadedMode, worker, ui);

        // --- RENDER ---
        window.clear(sf::Color(244, 246, 250));

        renderGUI(window, appState, animationState);
        ui.draw(window, appState);

        window.display();
    }
}