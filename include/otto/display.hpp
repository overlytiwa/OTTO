#pragma once
#include "otto/config.hpp"
namespace otto {
// Mild fixed phosphor pattern, shared by desktop and hardware flush paths.
inline std::uint32_t displayPixel(std::uint32_t color, int x, int y) {
    const unsigned level = (color >> 16) & 255;
    const unsigned dim = (x % pitch == pitch - 1 ? 14u : 0u) + (y % pitch == pitch - 1 ? 19u : 0u);
    const unsigned scale = 255 - dim * (level > 100 ? level : 100) / 255u;
    const auto r = level * scale / 255u;
    const auto g = ((color >> 8) & 255) * scale / 255u;
    const auto b = (color & 255) * scale / 255u;
    return 0xff000000u | (r << 16) | (g << 8) | b;
}
} // namespace otto
