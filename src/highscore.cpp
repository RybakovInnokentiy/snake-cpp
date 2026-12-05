#include "snake/highscore.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace snake {

namespace fs = std::filesystem;

namespace {

fs::path scoreFile() {
    fs::path base;
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg) {
        base = xdg;
    } else if (const char* home = std::getenv("HOME"); home && *home) {
        base = fs::path(home) / ".local" / "share";
    } else {
        return {};
    }
    return base / "snake-cpp" / "highscore";
}

}  // namespace

int loadHighScore() {
    const fs::path file = scoreFile();
    if (file.empty()) return 0;

    std::ifstream in(file);
    int score = 0;
    if (!(in >> score) || score < 0) return 0;
    return score;
}

void saveHighScore(int score) {
    const fs::path file = scoreFile();
    if (file.empty()) return;

    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    if (ec) return;

    std::ofstream out(file, std::ios::trunc);
    out << score << '\n';
}

}  // namespace snake
