#pragma once
#include <cstdint>
#include <cstddef>
namespace otto {
enum class Expression : std::uint8_t {
    Neutral,
    Happy,
    Curious,
    Surprised,
    Confused,
    Amused,
    Embarrassed,
    Sad,
    Focused,
    Sleepy,
    Annoyed,
    Affectionate,
    Excited,
    Count
};
struct Eye {
    float open = 1, width = 1, bend = 0, slant = 0, lift = 0;
};
struct Mouth {
    float width = 1, curve = 1, gap = 0, skew = 0, dx = 0, dy = 0;
};
struct Pose {
    // Distances in cells. Tilt in radians around the bridge, gaze leads the mouth.
    float x = 0, y = 0, tilt = 0, gazeX = 0, gazeY = 0, stretch = 1;
    Eye left{}, right{};
    Mouth mouth{};
};
enum class Prop : std::uint8_t { None, Notebook, Book };
struct Props {
    Prop kind = Prop::None;
    float lift = 0, open = 0, page = 0, marks = 0, pencilX = 0, pencilY = 0;
    float penLean = .65f; // shaft angle from vertical, in radians
};
struct Scene {
    Pose face{};
    Props props{};
    float gain = 1, beam = 0, beamLight = 0;
};
enum class Ease : std::uint8_t { Smooth, Soft, In, Out, Settle, Linear };
struct Key {
    float time, value;
    Ease ease = Ease::Smooth;
}; // seconds, easing into this key
float ease(Ease, float unit);
float mix(float a, float b, float weight);
float sample(float t, const Key* keys, std::size_t count);
template <std::size_t N> float track(float t, const Key (&keys)[N]) {
    return sample(t, keys, N);
}
Pose expression(Expression);
Pose blend(const Pose&, const Pose&, float weight);
Scene transition(const Scene& from, const Scene& to, float progress);
void blink(Pose&, float seconds, float speed = 1);
struct Spring {
    float value = 0, velocity = 0;
    void follow(float target, float frequency, float dt);
};
} // namespace otto
