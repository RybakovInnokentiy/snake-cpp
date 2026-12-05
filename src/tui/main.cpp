#include <algorithm>
#include <chrono>

#include "snake/game.hpp"
#include "snake/highscore.hpp"
#include "snake/tui/renderer.hpp"

namespace {
constexpr int kBoardWidth = 30;
constexpr int kBoardHeight = 20;
}  // namespace

int main() {
    using Clock = std::chrono::steady_clock;
    using std::chrono::milliseconds;

    snake::Game game(kBoardWidth, kBoardHeight);
    int highScore = snake::loadHighScore();

    snake::Renderer renderer;
    auto nextTick = Clock::now() + milliseconds(game.tickIntervalMs());

    renderer.draw(game, highScore);

    for (bool running = true; running;) {
        // Wait for input, but never longer than until the next tick.
        const auto remaining = std::chrono::duration_cast<milliseconds>(
            nextTick - Clock::now());
        const int waitMs = static_cast<int>(std::max<long long>(0, remaining.count()));

        switch (renderer.readKey(waitMs)) {
            case snake::Key::Up:      game.turn(snake::Direction::Up); break;
            case snake::Key::Down:    game.turn(snake::Direction::Down); break;
            case snake::Key::Left:    game.turn(snake::Direction::Left); break;
            case snake::Key::Right:   game.turn(snake::Direction::Right); break;
            case snake::Key::Pause:   game.togglePause(); break;
            case snake::Key::Restart:
                game.restart();
                nextTick = Clock::now() + milliseconds(game.tickIntervalMs());
                break;
            case snake::Key::Quit:    running = false; break;
            case snake::Key::Resize:
            case snake::Key::None:    break;
        }

        const auto now = Clock::now();
        if (now >= nextTick) {
            game.tick();
            nextTick = now + milliseconds(game.tickIntervalMs());

            if (game.score() > highScore) {
                highScore = game.score();
                if (game.state() == snake::State::GameOver) {
                    snake::saveHighScore(highScore);
                }
            }
        }

        renderer.draw(game, highScore);
    }

    // Persist a new record even if the player quits mid-game.
    if (game.score() > 0 && game.score() >= highScore) {
        snake::saveHighScore(highScore);
    }
    return 0;
}
