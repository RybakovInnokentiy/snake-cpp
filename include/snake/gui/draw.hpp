#pragma once

#include <SDL.h>

#include <string>

// Tiny 2D drawing toolkit on top of SDL_Renderer: shapes and a built-in
// 5x7 bitmap font, so the game has no dependency on SDL_ttf or font files.
namespace snake::gui {

struct Color {
    Uint8 r{};
    Uint8 g{};
    Uint8 b{};
    Uint8 a{255};
};

Color lerp(Color from, Color to, float t);
Color withAlpha(Color c, Uint8 a);

void fillRect(SDL_Renderer* r, int x, int y, int w, int h, Color c);
void fillCircle(SDL_Renderer* r, int cx, int cy, float radius, Color c);
void fillRoundedRect(SDL_Renderer* r, int x, int y, int w, int h, int radius, Color c);

int textWidth(const std::string& text, int scale);
void drawText(SDL_Renderer* r, const std::string& text, int x, int y, int scale, Color c);
void drawTextCentered(SDL_Renderer* r, const std::string& text, int cx, int y, int scale, Color c);

}  // namespace snake::gui
