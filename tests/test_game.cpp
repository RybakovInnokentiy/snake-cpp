#include <cassert>
#include <cstdio>

#include "snake/game.hpp"
#include "snake/snake.hpp"

using namespace snake;

static void test_moves_forward() {
    Snake s({5, 5}, Direction::Right, 3);
    s.move(false);
    assert(s.head() == (Point{6, 5}));
    assert(s.body().size() == 3);
}

static void test_grows_when_eating() {
    Snake s({5, 5}, Direction::Right, 3);
    s.move(true);
    assert(s.body().size() == 4);
}

static void test_cannot_reverse() {
    Snake s({5, 5}, Direction::Right, 3);
    s.turn(Direction::Left);
    s.move(false);
    assert(s.head() == (Point{6, 5}));
}

static void test_double_turn_cannot_reverse() {
    // Up then Left within one tick must not fold the snake into itself.
    Snake s({5, 5}, Direction::Right, 3);
    s.turn(Direction::Up);
    s.turn(Direction::Left);
    s.move(false);
    assert(s.head() == (Point{5, 4}));
}

static void test_wall_collision() {
    Game g(10, 10, 1);
    for (int i = 0; i < 20 && g.state() == State::Running; ++i) g.tick();
    assert(g.state() == State::GameOver);
}

static void test_eating_increases_score() {
    Game g(10, 10, 1);
    g.setFood({g.snake().head().x + 1, g.snake().head().y});
    g.tick();
    assert(g.score() == 1);
    assert(g.snake().body().size() == 4);
    assert(!g.snake().occupies(g.food()));
}

static void test_self_collision() {
    Game g(20, 20, 1);
    // Grow to length 5 so a tight U-turn is possible.
    for (int i = 0; i < 2; ++i) {
        g.setFood({g.snake().head().x + 1, g.snake().head().y});
        g.tick();
    }
    g.turn(Direction::Down);  g.tick();
    g.turn(Direction::Left);  g.tick();
    g.turn(Direction::Up);    g.tick();
    assert(g.state() == State::GameOver);
}

static void test_pause() {
    Game g(10, 10, 1);
    const Point head = g.snake().head();
    g.togglePause();
    g.tick();
    assert(g.snake().head() == head);
    g.togglePause();
    g.tick();
    assert(!(g.snake().head() == head));
}

static void test_restart() {
    Game g(10, 10, 1);
    for (int i = 0; i < 20; ++i) g.tick();
    g.restart();
    assert(g.state() == State::Running);
    assert(g.score() == 0);
    assert(g.snake().body().size() == 3);
}

static void test_speed_increases() {
    Game g(40, 40, 1);
    const int slow = g.tickIntervalMs();
    for (int i = 0; i < 5; ++i) {
        g.setFood({g.snake().head().x + 1, g.snake().head().y});
        g.tick();
    }
    assert(g.score() == 5);
    assert(g.tickIntervalMs() < slow);
}

int main() {
    test_moves_forward();
    test_grows_when_eating();
    test_cannot_reverse();
    test_double_turn_cannot_reverse();
    test_wall_collision();
    test_eating_increases_score();
    test_self_collision();
    test_pause();
    test_restart();
    test_speed_increases();
    std::puts("All tests passed.");
    return 0;
}
