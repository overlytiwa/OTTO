#pragma once
#include "otto/animation.hpp"
#include "otto/config.hpp"
#include <array>
namespace otto {
struct Grid {
    using Cells = std::array<std::uint8_t, columns * rows>;
    Cells cells{};
    void light(int x, int y, float value);
    void stroke(float x0, float y0, float x1, float y1, float width, float gain);
};
void drawFace(Grid&, const Scene&, const Appearance& style = {});
} // namespace otto
