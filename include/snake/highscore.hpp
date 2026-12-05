#pragma once

namespace snake {

// Persists the best score in $XDG_DATA_HOME/snake-cpp/highscore
// (falls back to ~/.local/share/snake-cpp/highscore). Failures are silent:
// a missing high score must never break the game.
int loadHighScore();
void saveHighScore(int score);

}  // namespace snake
