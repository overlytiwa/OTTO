#pragma once
#include "otto/face.hpp"
namespace otto {
Scene reading(float seconds, int side);
Scene writing(float seconds, int side);
Scene daydream(float seconds, int side);
// Both the moving tip and the renderer use the same paper coordinates.
constexpr float inkWidth(int row) {
    return row == 2 ? 6.5f : row == 1 ? 9.f : 10.f;
}
constexpr float inkY(int row, float tipX) {
    return -5.f + row * 3.55f - .12f * tipX;
}
void drawProps(Grid&, const Props&, float gain);
} // namespace otto
