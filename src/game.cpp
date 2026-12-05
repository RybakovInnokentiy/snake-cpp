#include "snake/game.hpp"

#include <algorithm>
#include <vector>

namespace snake {

namespace {
constexpr int kInitialLength = 3;
constexpr int kBaseIntervalMs = 130;
constexpr int kMinIntervalMs = 55;
constexpr int kSpeedUpEvery = 5;   // foods per speed level
constexpr int kSpeedUpStepMs = 8;
}  // namespace

Game::Game(int width, int height, unsigned seed)
    : width_(width),
      height_(height),
      snake_({width / 2, height / 2}, Direction::Right, kInitialLength),
      rng_(seed) {
    spawnFood();
}

void Game::restart() {
    score_ = 0;
    won_ = false;
    state_ = State::Running;
    snake_ = Snake({width_ / 2, height_ / 2}, Direction::Right, kInitialLength);
    spawnFood();
}

void Game::turn(Direction d) {
    if (state_ == State::Running) {
        snake_.turn(d);
    }
}

void Game::togglePause() {
    if (state_ == State::Running) {
        state_ = State::Paused;
    } else if (state_ == State::Paused) {
        state_ = State::Running;
    }
}

void Game::tick() {
    if (state_ != State::Running) {
        return;
    }

    const Point next = snake_.nextHead();
    if (!inBounds(next)) {
        state_ = State::GameOver;
        return;
    }

    const bool eats = (next == food_);
    snake_.move(eats);

    // Checked after the move so that stepping into the cell the tail has
    // just vacated is (correctly) legal.
    if (snake_.hitsSelf()) {
        state_ = State::GameOver;
        return;
    }

    if (eats) {
        ++score_;
        spawnFood();
    }
}

int Game::tickIntervalMs() const noexcept {
    const int level = score_ / kSpeedUpEvery;
    return std::max(kMinIntervalMs, kBaseIntervalMs - level * kSpeedUpStepMs);
}

bool Game::inBounds(Point p) const noexcept {
    return p.x >= 0 && p.x < width_ && p.y >= 0 && p.y < height_;
}

void Game::spawnFood() {
    std::vector<Point> freeCells;
    freeCells.reserve(static_cast<std::size_t>(width_) * height_);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (!snake_.occupies({x, y})) {
                freeCells.push_back({x, y});
            }
        }
    }

    if (freeCells.empty()) {  // the board is full: the player has won
        won_ = true;
        state_ = State::GameOver;
        return;
    }

    std::uniform_int_distribution<std::size_t> pick(0, freeCells.size() - 1);
    food_ = freeCells[pick(rng_)];
}

}  // namespace snake
