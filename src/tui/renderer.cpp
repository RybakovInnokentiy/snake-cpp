#include "snake/tui/renderer.hpp"

#include <ncurses.h>

#include <string>

namespace snake {

namespace {

enum ColorPair : short { kBody = 1, kHead, kFood, kBorder, kText };

constexpr int kCellWidth = 2;  // terminal cells are ~1:2, so use 2 columns

void putCentered(int row, int cols, const std::string& text, int attrs = 0) {
    const int col = (cols - static_cast<int>(text.size())) / 2;
    attron(attrs);
    mvaddstr(row, col < 0 ? 0 : col, text.c_str());
    attroff(attrs);
}

}  // namespace

Renderer::Renderer() {
    initscr();
    set_escdelay(25);  // make ESC respond immediately
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(kBody, COLOR_GREEN, -1);
        init_pair(kHead, COLOR_YELLOW, -1);
        init_pair(kFood, COLOR_RED, -1);
        init_pair(kBorder, COLOR_CYAN, -1);
        init_pair(kText, COLOR_WHITE, -1);
    }
}

Renderer::~Renderer() { endwin(); }

Key Renderer::readKey(int timeoutMs) {
    timeout(timeoutMs);
    switch (getch()) {
        case KEY_UP:    case 'w': case 'W': case 'k': return Key::Up;
        case KEY_DOWN:  case 's': case 'S': case 'j': return Key::Down;
        case KEY_LEFT:  case 'a': case 'A': case 'h': return Key::Left;
        case KEY_RIGHT: case 'd': case 'D': case 'l': return Key::Right;
        case 'p': case 'P': case ' ':                 return Key::Pause;
        case 'r': case 'R':                           return Key::Restart;
        case 'q': case 'Q': case 27 /*ESC*/:          return Key::Quit;
        case KEY_RESIZE:                              return Key::Resize;
        default:                                      return Key::None;
    }
}

void Renderer::draw(const Game& game, int highScore) {
    erase();

    int rows = 0, cols = 0;
    getmaxyx(stdscr, rows, cols);

    const int boardW = game.width() * kCellWidth;
    const int boardH = game.height();
    const int needCols = boardW + 2;
    const int needRows = boardH + 4;

    if (cols < needCols || rows < needRows) {
        putCentered(rows / 2, cols, "Terminal too small:");
        putCentered(rows / 2 + 1, cols,
                    "need " + std::to_string(needCols) + "x" +
                        std::to_string(needRows));
        refresh();
        return;
    }

    const int ox = (cols - needCols) / 2;
    const int oy = (rows - needRows) / 2;

    // HUD
    attron(COLOR_PAIR(kText) | A_BOLD);
    mvprintw(oy, ox, "Score: %d", game.score());
    const std::string best = "Best: " + std::to_string(highScore);
    mvaddstr(oy, ox + needCols - static_cast<int>(best.size()), best.c_str());
    attroff(COLOR_PAIR(kText) | A_BOLD);

    // Border
    const int top = oy + 1;
    const int bottom = top + boardH + 1;
    const int right = ox + boardW + 1;
    attron(COLOR_PAIR(kBorder));
    mvaddch(top, ox, ACS_ULCORNER);
    mvaddch(top, right, ACS_URCORNER);
    mvaddch(bottom, ox, ACS_LLCORNER);
    mvaddch(bottom, right, ACS_LRCORNER);
    for (int x = 1; x <= boardW; ++x) {
        mvaddch(top, ox + x, ACS_HLINE);
        mvaddch(bottom, ox + x, ACS_HLINE);
    }
    for (int y = 1; y <= boardH; ++y) {
        mvaddch(top + y, ox, ACS_VLINE);
        mvaddch(top + y, right, ACS_VLINE);
    }
    attroff(COLOR_PAIR(kBorder));

    // Cells
    auto cellX = [&](int x) { return ox + 1 + x * kCellWidth; };
    auto cellY = [&](int y) { return top + 1 + y; };

    attron(COLOR_PAIR(kFood) | A_BOLD);
    mvaddstr(cellY(game.food().y), cellX(game.food().x), "()");
    attroff(COLOR_PAIR(kFood) | A_BOLD);

    bool first = true;
    for (const Point& p : game.snake().body()) {
        const int pair = first ? kHead : kBody;
        attron(COLOR_PAIR(pair) | A_REVERSE);
        mvaddstr(cellY(p.y), cellX(p.x), "  ");
        attroff(COLOR_PAIR(pair) | A_REVERSE);
        first = false;
    }

    // Footer / overlays
    const int mid = top + boardH / 2;
    if (game.state() == State::Paused) {
        putCentered(mid, cols, " PAUSED ", A_BOLD | A_REVERSE);
    } else if (game.state() == State::GameOver) {
        putCentered(mid - 1, cols,
                    game.won() ? " YOU WIN! " : " GAME OVER ",
                    A_BOLD | A_REVERSE);
        putCentered(mid + 1, cols, " R - restart   Q - quit ", A_BOLD);
    }
    putCentered(bottom + 1, cols,
                "arrows/WASD/hjkl: move   P: pause   R: restart   Q: quit");

    refresh();
}

}  // namespace snake
