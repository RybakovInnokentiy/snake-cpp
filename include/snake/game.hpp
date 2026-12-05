#pragma once

#include <random>

#include "snake/point.hpp"
#include "snake/snake.hpp"

namespace snake {

enum class State { Running, Paused, GameOver };

class Game {
public:
    Game(int width, int height, unsigned seed = std::random_device{}());

    void tick();            // advance the simulation by one step
    void turn(Direction d);
    void togglePause();
    void restart();

    // Placement hook, mainly for deterministic tests.
    void setFood(Point p) noexcept { food_ = p; }

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    int score() const noexcept { return score_; }
    bool won() const noexcept { return won_; }
    State state() const noexcept { return state_; }
    const Snake& snake() const noexcept { return snake_; }
    Point food() const noexcept { return food_; }

    // Delay between ticks; shrinks as the score grows.
    int tickIntervalMs() const noexcept;

private:
    bool inBounds(Point p) const noexcept;
    void spawnFood();

    int width_;
    int height_;
    int score_{0};
    bool won_{false};
    State state_{State::Running};
    Snake snake_;
    Point food_{};
    std::mt19937 rng_;
};

}  // namespace snake
