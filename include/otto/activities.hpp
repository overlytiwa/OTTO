#pragma once
#include "otto/animation.hpp"
namespace otto {
enum class Activity : std::uint8_t {
    None,
    Peek,
    Idea,
    Smile,
    Doze,
    Writing,
    Reading,
    Daydream,
    Wink,
    Count
};
struct Clip {
    const char* name;
    std::uint32_t durationMs, cooldownMs;
    unsigned weight; // zero reserves a clip for a state change or manual preview
    Scene (*sample)(float seconds, int side);
};
const Clip& clip(Activity);
Scene resting(float seconds, float brightness);
Scene waking(float seconds);
Scene starting(float seconds);
Scene stopping(const Scene& source, float seconds);
constexpr std::uint32_t startupMs = 3490, wakeMs = 2180, shutdownMs = 1320;
} // namespace otto
