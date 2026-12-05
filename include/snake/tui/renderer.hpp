#pragma once

#include "snake/game.hpp"

namespace snake {

enum class Key { None, Up, Down, Left, Right, Pause, Restart, Quit, Resize };

// RAII wrapper around ncurses: the terminal is restored on destruction.
class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Blocks for at most `timeoutMs` waiting for a key press.
    Key readKey(int timeoutMs);
    void draw(const Game& game, int highScore);
};

}  // namespace snake
