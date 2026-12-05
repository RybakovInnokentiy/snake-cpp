#include "snake/snake.hpp"

#include <algorithm>

namespace snake {

Snake::Snake(Point head, Direction dir, int length)
    : current_(dir), pending_(dir) {
    const Point d = step(dir);
    for (int i = 0; i < length; ++i) {
        body_.push_back({head.x - d.x * i, head.y - d.y * i});
    }
}

void Snake::turn(Direction d) noexcept {
    if (d != opposite(current_)) {
        pending_ = d;
    }
}

Point Snake::nextHead() const noexcept {
    const Point d = step(pending_);
    return {head().x + d.x, head().y + d.y};
}

void Snake::move(bool grow) {
    body_.push_front(nextHead());
    current_ = pending_;
    if (!grow) {
        body_.pop_back();
    }
}

bool Snake::occupies(Point p) const noexcept {
    return std::find(body_.begin(), body_.end(), p) != body_.end();
}

bool Snake::hitsSelf() const noexcept {
    return std::find(body_.begin() + 1, body_.end(), head()) != body_.end();
}

}  // namespace snake
