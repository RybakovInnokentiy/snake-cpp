#pragma once

#include <deque>

#include "snake/point.hpp"

namespace snake {

class Snake {
public:
    Snake(Point head, Direction dir, int length);

    // Queues a turn. Reversing into itself is ignored, and only the last
    // valid turn before the next move counts.
    void turn(Direction d) noexcept;

    Point nextHead() const noexcept;
    void move(bool grow);

    bool occupies(Point p) const noexcept;
    bool hitsSelf() const noexcept;

    Point head() const noexcept { return body_.front(); }
    const std::deque<Point>& body() const noexcept { return body_; }

private:
    std::deque<Point> body_;  // front = head
    Direction current_;       // direction of the last executed move
    Direction pending_;       // direction for the next move
};

}  // namespace snake
