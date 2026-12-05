cmake_minimum_required(VERSION 3.16)
project(snake-cpp VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(SNAKE_BUILD_GUI   "Build the SDL2 graphical version" ON)
option(SNAKE_BUILD_TUI   "Build the ncurses terminal version" ON)
option(SNAKE_BUILD_TESTS "Build unit tests" ON)

set(SNAKE_WARNINGS -Wall -Wextra -Wpedantic)

# ---------------------------------------------------------------- game logic
# No I/O and no UI toolkit: shared by every frontend and easy to unit-test.
add_library(snake_core STATIC
  src/snake.cpp
  src/game.cpp
  src/highscore.cpp)
target_include_directories(snake_core PUBLIC include)
target_compile_options(snake_core PRIVATE ${SNAKE_WARNINGS})

# ------------------------------------------------------------ SDL2 frontend
if(SNAKE_BUILD_GUI)
  find_package(SDL2 REQUIRED)

  add_executable(snake-gui
    src/gui/main.cpp
    src/gui/app.cpp
    src/gui/draw.cpp)
  target_link_libraries(snake-gui PRIVATE snake_core)
  if(TARGET SDL2::SDL2)
    target_link_libraries(snake-gui PRIVATE SDL2::SDL2)
  else()  # older SDL2 packages without imported targets
    target_include_directories(snake-gui PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(snake-gui PRIVATE ${SDL2_LIBRARIES})
  endif()
  target_compile_options(snake-gui PRIVATE ${SNAKE_WARNINGS})
  install(TARGETS snake-gui RUNTIME DESTINATION bin)
endif()

# ------------------------------------------------------- ncurses frontend
if(SNAKE_BUILD_TUI)
  find_package(Curses REQUIRED)

  add_executable(snake-tui
    src/tui/main.cpp
    src/tui/renderer.cpp)
  target_include_directories(snake-tui PRIVATE ${CURSES_INCLUDE_DIRS})
  target_link_libraries(snake-tui PRIVATE snake_core ${CURSES_LIBRARIES})
  target_compile_options(snake-tui PRIVATE ${SNAKE_WARNINGS})
  install(TARGETS snake-tui RUNTIME DESTINATION bin)
endif()

# -------------------------------------------------------------------- tests
if(SNAKE_BUILD_TESTS)
  enable_testing()
  add_executable(snake_tests tests/test_game.cpp)
  target_link_libraries(snake_tests PRIVATE snake_core)
  target_compile_options(snake_tests PRIVATE ${SNAKE_WARNINGS} -UNDEBUG)
  add_test(NAME snake_tests COMMAND snake_tests)
endif()
