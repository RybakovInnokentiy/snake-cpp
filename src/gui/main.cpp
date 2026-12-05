#include <cstdio>
#include <exception>

#include "snake/gui/app.hpp"

int main() {
    try {
        snake::gui::App app;
        app.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "snake-gui: %s\n", e.what());
        return 1;
    }
    return 0;
}
