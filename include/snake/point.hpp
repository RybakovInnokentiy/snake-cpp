#pragma once

namespace snake {

struct Point {
    int x{};
    int y{};
    bool operator==(const Point&) const = default;
};

enum class Direction { Up, Down, Left, Right };

constexpr Point step(Direction d) noexcept {
    switch (d) {
        case Direction::Up:    return {0, -1};
        case Direction::Down:  return {0, 1};
        case Direction::Left:  return {-1, 0};
        case Direction::Right: return {1, 0};
    }
    return {0, 0};
}

constexpr Direction opposite(Direction d) noexcept {
    switch (d) {
        case Direction::Up:    return Direction::Down;
        case Direction::Down:  return Direction::Up;
        case Direction::Left:  return Direction::Right;
        case Direction::Right: return Direction::Left;
    }
    return d;
}

}  // namespace snake
