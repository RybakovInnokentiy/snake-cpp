# snake-cpp

A classic Snake game for Linux, written in modern C++20. Two frontends share one
tested game core:

- **`snake-gui`**: graphical version on SDL2 (smooth look, particles, screen shake,
  title / pause / game-over screens, resizable and fullscreen window)
- **`snake-tui`**: terminal version on ncurses

The GUI has no dependency on SDL_ttf or image files: shapes are drawn procedurally
and text uses a small built-in 5x7 bitmap font, so the only runtime dependency is SDL2.

## Features

- Rounded, gradient-coloured snake with eyes that follow the direction of travel
- Pulsing apple, particle burst on eating, screen shake on game over
- Speed increases as your score grows
- Input queue (2 turns) so quick key combos like Up+Left are not lost
- Auto-pause when the window loses focus; F11 toggles fullscreen
- Persistent high score (`~/.local/share/snake-cpp/highscore`, honours `$XDG_DATA_HOME`)
- Win condition: fill the entire board
- Fixed-timestep simulation decoupled from the (vsync) render loop

## Build & run

Requirements: a C++20 compiler (GCC 10+ / Clang 12+), CMake 3.16+, SDL2 (GUI) and/or ncurses (TUI) development files.

```bash
# Debian / Ubuntu
sudo apt install build-essential cmake libsdl2-dev libncurses-dev
# Fedora
sudo dnf install gcc-c++ cmake SDL2-devel ncurses-devel
# Arch
sudo pacman -S base-devel cmake sdl2 ncurses

cmake -S . -B build
cmake --build build
./build/snake-gui      # graphical version
./build/snake-tui      # terminal version
```

Build only one frontend: `-DSNAKE_BUILD_TUI=OFF` or `-DSNAKE_BUILD_GUI=OFF`.

Run the tests:

```bash
ctest --test-dir build --output-on-failure
```

## Controls

| Key                          | Action                  |
|------------------------------|-------------------------|
| Arrows / WASD (TUI also hjkl)| Move                    |
| Enter                        | Start / restart         |
| `P` / Space                  | Pause                   |
| `R`                          | Restart                 |
| `F11` (GUI)                  | Fullscreen              |
| `Q` / Esc (TUI), Esc (GUI)   | Quit                    |

The terminal version needs a terminal of at least 62x24.

## Project layout

```
include/snake/
  point.hpp       Point, Direction helpers
  snake.hpp       Snake: body, movement, turn buffering
  game.hpp        Game: rules, scoring, food placement, difficulty
  highscore.hpp   Load/save the best score
  gui/            SDL2 frontend: App (loop, input, rendering) and draw helpers
  tui/            ncurses frontend
src/              Implementations (core in src/, frontends in src/gui and src/tui)
tests/            Unit tests for the logic (no UI libraries needed)
```

### Design notes

- **Logic != UI.** `snake_core` is a static library without any I/O, so the rules
  are tested headlessly and new frontends can be added without touching them.
- **Fixed timestep.** The GUI renders at display refresh rate while the simulation
  advances by an accumulator, so game speed does not depend on frame rate and a long
  stall (e.g. dragging the window) cannot cause a burst of moves.
- **Procedural graphics.** Rounded rectangles, circles and text are rasterised with
  SDL's primitive API; segments are bridged with connector rectangles so the snake
  looks like one continuous body.
- **Fair collisions.** Self-collision is checked after the move, so moving into the
  cell the tail is just leaving is legal, as in the original game.
- **Food placement** picks uniformly from free cells, so it never lands on the snake
  and never loops forever on a nearly full board.
- **Deterministic tests.** `Game` takes an RNG seed and exposes `setFood()`.
