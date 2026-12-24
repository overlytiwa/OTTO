#pragma once
#include <cstdint>
namespace otto {
constexpr int panelWidth = 320, panelHeight = 480, pitch = 4;
constexpr int columns = panelWidth / pitch, rows = panelHeight / pitch;
// Virtual cells calibrated against the supplied 1122 x 1402 product photograph.
struct Appearance {
    float eyeY = 53.5f, spacing = 35, eyeWidth = 5, eyeHeight = 11;
    float mouthY = 66, mouthWidth = 14, smileRise = 3;
    std::uint32_t glass = 0x291e15, phosphor = 0xf3aa46;
    float brightness = 1, halo = .32f;
};
struct Settings {
    std::uint32_t seed = 0x74a1110u, napAfterMs = 180000;
    float sleepBrightness = .38f;
};
} // namespace otto
