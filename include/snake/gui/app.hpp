#pragma once

#include <SDL.h>

#include <deque>
#include <random>
#include <vector>

#include "snake/game.hpp"
#include "snake/gui/draw.hpp"

namespace snake::gui {

// SDL2 frontend: window, input, fixed-timestep simulation and rendering.
class App {
public:
    App();
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void run();

private:
    enum class Screen { Title, Playing };

    struct Particle {
        float x, y, vx, vy;
        float life, maxLife;
        Color color;
    };

    // input / simulation
    void handleEvent(const SDL_Event& e);
    void queueTurn(Direction d);
    void togglePause();
    void toggleFullscreen();
    void startGame();
    void update(double dt);
    void stepSimulation();
    void spawnParticles(Point cell);

    // rendering
    void render();
    void drawHud();
    void drawBoard();
    void drawFood();
    void drawSnake();
    void drawParticles();
    void drawOverlay();
    int cellX(int x) const;
    int cellY(int y) const;

    void shutdown() noexcept;

    SDL_Window* window_{nullptr};
    SDL_Renderer* renderer_{nullptr};
    bool vsync_{false};
    bool running_{true};

    Game game_;
    int highScore_;
    bool newRecord_{false};
    Screen screen_{Screen::Title};

    std::deque<Direction> inputQueue_;  // at most 2 buffered turns
    double accumulatorMs_{0.0};
    double time_{0.0};
    double shake_{0.0};
    int shakeX_{0};
    int shakeY_{0};

    std::vector<Particle> particles_;
    std::mt19937 rng_;
};

}  // namespace snake::gui
