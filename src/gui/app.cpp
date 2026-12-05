#include "snake/gui/app.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#include "snake/highscore.hpp"

namespace snake::gui {

namespace {

// Layout (logical pixels; the window can be resized, SDL letterboxes it).
constexpr int kCell = 28;
constexpr int kCols = 28;
constexpr int kRows = 20;
constexpr int kMargin = 16;
constexpr int kHudHeight = 72;
constexpr int kBoardW = kCols * kCell;
constexpr int kBoardH = kRows * kCell;
constexpr int kBoardX = kMargin;
constexpr int kBoardY = kHudHeight;
constexpr int kWindowW = kBoardW + 2 * kMargin;
constexpr int kWindowH = kHudHeight + kBoardH + kMargin;

constexpr double kMaxFrameSeconds = 0.1;  // avoids a burst of ticks after a stall

// Palette.
constexpr Color kBackground{16, 18, 26};
constexpr Color kTileA{34, 39, 56};
constexpr Color kTileB{27, 31, 44};
constexpr Color kFrame{58, 66, 92};
constexpr Color kText{235, 238, 245};
constexpr Color kMuted{130, 138, 160};
constexpr Color kAccent{110, 240, 150};
constexpr Color kDanger{235, 80, 80};
constexpr Color kGold{255, 205, 80};
constexpr Color kSnakeHead{120, 245, 160};
constexpr Color kSnakeTail{28, 125, 92};
constexpr Color kApple{235, 64, 70};

}  // namespace

App::App()
    : game_(kCols, kRows),
      highScore_(loadHighScore()),
      rng_(std::random_device{}()) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
    }

    window_ = SDL_CreateWindow("Snake", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               kWindowW, kWindowH, SDL_WINDOW_RESIZABLE);
    if (!window_) {
        const std::string err = SDL_GetError();
        shutdown();
        throw std::runtime_error("SDL_CreateWindow failed: " + err);
    }

    renderer_ = SDL_CreateRenderer(window_, -1,
                                   SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer_) {
        const std::string err = SDL_GetError();
        shutdown();
        throw std::runtime_error("SDL_CreateRenderer failed: " + err);
    }

    SDL_RendererInfo info{};
    if (SDL_GetRendererInfo(renderer_, &info) == 0) {
        vsync_ = (info.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
    }

    SDL_SetWindowMinimumSize(window_, kWindowW / 2, kWindowH / 2);
    SDL_RenderSetLogicalSize(renderer_, kWindowW, kWindowH);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
}

App::~App() { shutdown(); }

void App::shutdown() noexcept {
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_Quit();
}

// ---------------------------------------------------------------- main loop

void App::run() {
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 previous = SDL_GetPerformanceCounter();

    while (running_) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            handleEvent(e);
        }

        const Uint64 now = SDL_GetPerformanceCounter();
        const double dt = std::min(static_cast<double>(now - previous) / freq, kMaxFrameSeconds);
        previous = now;

        update(dt);
        render();

        if (!vsync_) {
            SDL_Delay(2);  // don't burn a core when vsync is unavailable
        }
    }
}

// -------------------------------------------------------------------- input

void App::handleEvent(const SDL_Event& e) {
    switch (e.type) {
        case SDL_QUIT:
            running_ = false;
            break;

        case SDL_WINDOWEVENT:
            // Pause automatically when the window loses focus.
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST && screen_ == Screen::Playing &&
                game_.state() == State::Running) {
                game_.togglePause();
            }
            break;

        case SDL_KEYDOWN: {
            if (e.key.repeat) break;
            switch (e.key.keysym.sym) {
                case SDLK_UP:    case SDLK_w: queueTurn(Direction::Up);    break;
                case SDLK_DOWN:  case SDLK_s: queueTurn(Direction::Down);  break;
                case SDLK_LEFT:  case SDLK_a: queueTurn(Direction::Left);  break;
                case SDLK_RIGHT: case SDLK_d: queueTurn(Direction::Right); break;
                case SDLK_p:
                    togglePause();
                    break;
                case SDLK_SPACE:
                    if (screen_ == Screen::Title) startGame(); else togglePause();
                    break;
                case SDLK_r:
                    if (screen_ == Screen::Playing) startGame();
                    break;
                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    if (screen_ == Screen::Title || game_.state() == State::GameOver) startGame();
                    break;
                case SDLK_F11:
                    toggleFullscreen();
                    break;
                case SDLK_ESCAPE:
                    running_ = false;
                    break;
                default:
                    break;
            }
            break;
        }

        default:
            break;
    }
}

void App::queueTurn(Direction d) {
    if (screen_ != Screen::Playing || game_.state() != State::Running) return;
    if (inputQueue_.size() >= 2) return;
    if (!inputQueue_.empty() && inputQueue_.back() == d) return;
    inputQueue_.push_back(d);
}

void App::togglePause() {
    if (screen_ == Screen::Playing) {
        game_.togglePause();
    }
}

void App::toggleFullscreen() {
    const bool isFullscreen = (SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(window_, isFullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

void App::startGame() {
    game_.restart();
    inputQueue_.clear();
    particles_.clear();
    accumulatorMs_ = 0.0;
    newRecord_ = false;
    screen_ = Screen::Playing;
}

// ------------------------------------------------------------------- update

void App::update(double dt) {
    time_ += dt;
    shake_ = std::max(0.0, shake_ - dt);

    for (Particle& p : particles_) {
        p.x += p.vx * static_cast<float>(dt);
        p.y += p.vy * static_cast<float>(dt);
        p.vy += 260.0f * static_cast<float>(dt);
        p.life -= static_cast<float>(dt);
    }
    std::erase_if(particles_, [](const Particle& p) { return p.life <= 0.0f; });

    if (screen_ == Screen::Playing && game_.state() == State::Running) {
        accumulatorMs_ += dt * 1000.0;
        while (game_.state() == State::Running && accumulatorMs_ >= game_.tickIntervalMs()) {
            accumulatorMs_ -= game_.tickIntervalMs();
            stepSimulation();
        }
    }
}

void App::stepSimulation() {
    if (!inputQueue_.empty()) {
        game_.turn(inputQueue_.front());
        inputQueue_.pop_front();
    }

    const int before = game_.score();
    game_.tick();

    if (game_.score() > before) {
        spawnParticles(game_.snake().head());  // food was eaten where the head is now
    }

    if (game_.state() == State::GameOver) {
        shake_ = 0.25;
        if (game_.score() > highScore_) {
            highScore_ = game_.score();
            saveHighScore(highScore_);
            newRecord_ = true;
        }
    }
}

void App::spawnParticles(Point cell) {
    std::uniform_real_distribution<float> angle(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> speed(60.0f, 190.0f);
    std::uniform_real_distribution<float> life(0.35f, 0.7f);

    const float cx = static_cast<float>(cellX(cell.x) + kCell / 2);
    const float cy = static_cast<float>(cellY(cell.y) + kCell / 2);

    for (int i = 0; i < 16; ++i) {
        const float a = angle(rng_);
        const float s = speed(rng_);
        const float l = life(rng_);
        const Color c = lerp(kApple, kGold, static_cast<float>(i % 4) / 3.0f);
        particles_.push_back({cx, cy, std::cos(a) * s, std::sin(a) * s - 40.0f, l, l, c});
    }
}

// ---------------------------------------------------------------- rendering

int App::cellX(int x) const { return kBoardX + x * kCell + shakeX_; }
int App::cellY(int y) const { return kBoardY + y * kCell + shakeY_; }

void App::render() {
    shakeX_ = static_cast<int>(std::sin(time_ * 90.0) * shake_ * 40.0);
    shakeY_ = static_cast<int>(std::cos(time_ * 77.0) * shake_ * 40.0);

    SDL_SetRenderDrawColor(renderer_, kBackground.r, kBackground.g, kBackground.b, 255);
    SDL_RenderClear(renderer_);

    drawHud();
    drawBoard();
    if (screen_ == Screen::Playing) {
        drawFood();
        drawSnake();
    }
    drawParticles();
    drawOverlay();

    SDL_RenderPresent(renderer_);
}

void App::drawHud() {
    const int best = std::max(highScore_, game_.score());

    drawText(renderer_, "SCORE", kBoardX, 14, 2, kMuted);
    drawText(renderer_, std::to_string(game_.score()), kBoardX, 32, 4, kText);

    const std::string bestStr = std::to_string(best);
    const int rightEdge = kBoardX + kBoardW;
    drawText(renderer_, "BEST", rightEdge - textWidth("BEST", 2), 14, 2, kMuted);
    drawText(renderer_, bestStr, rightEdge - textWidth(bestStr, 4), 32, 4, kGold);

    if (screen_ == Screen::Playing) {  // the title screen already shows the big logo
        drawTextCentered(renderer_, "SNAKE", kWindowW / 2, 20, 5, kAccent);
    }
}

void App::drawBoard() {
    fillRoundedRect(renderer_, kBoardX - 6 + shakeX_, kBoardY - 6 + shakeY_, kBoardW + 12,
                    kBoardH + 12, 10, kFrame);
    for (int y = 0; y < kRows; ++y) {
        for (int x = 0; x < kCols; ++x) {
            fillRect(renderer_, cellX(x), cellY(y), kCell, kCell,
                     ((x + y) % 2 == 0) ? kTileA : kTileB);
        }
    }
}

void App::drawFood() {
    const Point f = game_.food();
    const int cx = cellX(f.x) + kCell / 2;
    const int cy = cellY(f.y) + kCell / 2 + 1;
    const float pulse = 1.0f + 0.08f * static_cast<float>(std::sin(time_ * 6.0));
    const float radius = 10.0f * pulse;

    fillCircle(renderer_, cx + 1, cy + 3, radius, {0, 0, 0, 70});          // soft shadow
    fillCircle(renderer_, cx, cy, radius, kApple);
    fillCircle(renderer_, cx - 3, cy - 4, 3.0f, {255, 175, 175, 255});     // highlight
    fillRect(renderer_, cx - 1, cy - 13, 2, 5, {110, 74, 40, 255});        // stem
    fillCircle(renderer_, cx + 4, cy - 11, 3.0f, {90, 200, 100, 255});     // leaf
}

void App::drawSnake() {
    const auto& body = game_.snake().body();
    const int n = static_cast<int>(body.size());
    constexpr int pad = 2;
    constexpr int radius = 9;
    constexpr int thick = kCell - 2 * pad;

    auto colorAt = [&](float i) {
        return lerp(kSnakeHead, kSnakeTail, n > 1 ? i / static_cast<float>(n - 1) : 0.0f);
    };
    auto centerX = [&](const Point& p) { return cellX(p.x) + kCell / 2; };
    auto centerY = [&](const Point& p) { return cellY(p.y) + kCell / 2; };

    // Tail -> head, so the head ends up on top.
    for (int i = n - 1; i >= 0; --i) {
        const Point& p = body[static_cast<std::size_t>(i)];
        const bool isHead = (i == 0);
        const int inset = isHead ? pad - 1 : pad;

        // Bridge the gap towards the next segment (the one closer to the head).
        if (i > 0) {
            const Point& next = body[static_cast<std::size_t>(i - 1)];
            const int x0 = std::min(centerX(p), centerX(next));
            const int y0 = std::min(centerY(p), centerY(next));
            const int w = std::abs(centerX(p) - centerX(next));
            const int h = std::abs(centerY(p) - centerY(next));
            const Color c = colorAt(static_cast<float>(i) - 0.5f);
            if (w > 0) {
                fillRect(renderer_, x0, centerY(p) - thick / 2, w, thick, c);
            } else {
                fillRect(renderer_, centerX(p) - thick / 2, y0, thick, h, c);
            }
        }

        fillRoundedRect(renderer_, cellX(p.x) + inset, cellY(p.y) + inset, kCell - 2 * inset,
                        kCell - 2 * inset, radius, colorAt(static_cast<float>(i)));
    }

    // Eyes look in the direction of travel.
    const Point& head = body.front();
    int dx = 1, dy = 0;
    if (n > 1) {
        dx = head.x - body[1].x;
        dy = head.y - body[1].y;
    }
    const int px = -dy;  // perpendicular
    const int py = dx;
    for (const int side : {-1, 1}) {
        const int ex = centerX(head) + dx * 5 + px * side * 6;
        const int ey = centerY(head) + dy * 5 + py * side * 6;
        fillCircle(renderer_, ex, ey, 4.0f, {250, 250, 250, 255});
        fillCircle(renderer_, ex + dx * 1, ey + dy * 1, 2.0f, {20, 24, 34, 255});
    }
}

void App::drawParticles() {
    for (const Particle& p : particles_) {
        const float t = p.life / p.maxLife;
        fillCircle(renderer_, static_cast<int>(p.x), static_cast<int>(p.y), 1.0f + 3.0f * t,
                   withAlpha(p.color, static_cast<Uint8>(255.0f * t)));
    }
}

void App::drawOverlay() {
    const bool title = (screen_ == Screen::Title);
    const bool paused = !title && game_.state() == State::Paused;
    const bool over = !title && game_.state() == State::GameOver;
    if (!title && !paused && !over) return;

    fillRect(renderer_, kBoardX + shakeX_, kBoardY + shakeY_, kBoardW, kBoardH, {8, 10, 16, 175});

    const int cx = kBoardX + kBoardW / 2 + shakeX_;
    const int cy = kBoardY + kBoardH / 2 + shakeY_;
    const Uint8 blink = static_cast<Uint8>(150 + 105 * std::sin(time_ * 4.0));

    if (title) {
        drawTextCentered(renderer_, "SNAKE", cx, cy - 100, 12, kAccent);
        drawTextCentered(renderer_, "PRESS ENTER TO START", cx, cy + 10, 3,
                         withAlpha(kText, blink));
        drawTextCentered(renderer_, "ARROWS/WASD MOVE   P PAUSE   R RESTART   F11 FULLSCREEN", cx,
                         cy + 80, 2, kMuted);
    } else if (paused) {
        drawTextCentered(renderer_, "PAUSED", cx, cy - 50, 8, kText);
        drawTextCentered(renderer_, "PRESS P TO RESUME", cx, cy + 30, 3, withAlpha(kMuted, 255));
    } else {
        drawTextCentered(renderer_, game_.won() ? "YOU WIN!" : "GAME OVER", cx, cy - 100, 8,
                         game_.won() ? kGold : kDanger);
        drawTextCentered(renderer_, "SCORE " + std::to_string(game_.score()), cx, cy - 20, 4,
                         kText);
        if (newRecord_) {
            drawTextCentered(renderer_, "NEW RECORD!", cx, cy + 30, 3, kGold);
        }
        drawTextCentered(renderer_, "PRESS ENTER TO RESTART", cx, cy + 85, 3,
                         withAlpha(kText, blink));
    }
}

}  // namespace snake::gui
