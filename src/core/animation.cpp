#include "otto/animation.hpp"
#include <algorithm>
#include <cmath>
namespace otto {
namespace {
Eye interpolate(const Eye& a, const Eye& b, float w) {
    return {mix(a.open, b.open, w), mix(a.width, b.width, w), mix(a.bend, b.bend, w),
            mix(a.slant, b.slant, w), mix(a.lift, b.lift, w)};
}
Mouth interpolate(const Mouth& a, const Mouth& b, float w) {
    return {mix(a.width, b.width, w), mix(a.curve, b.curve, w), mix(a.gap, b.gap, w),
            mix(a.skew, b.skew, w),   mix(a.dx, b.dx, w),       mix(a.dy, b.dy, w)};
}
} // namespace
float mix(float a, float b, float w) {
    return a + (b - a) * w;
}
float ease(Ease curve, float u) {
    float x = std::clamp(u, 0.f, 1.f), y = x - 1;
    switch (curve) {
    case Ease::Smooth:
        return x * x * x * (10 + x * (6 * x - 15));
    case Ease::Soft:
        return x * x * (3 - 2 * x);
    case Ease::In:
        return x * x * x;
    case Ease::Out:
        return 1 + y * y * y;
    case Ease::Settle:
        return 1 + y * y * (2.15f * y + 1.15f);
    case Ease::Linear:
        return x;
    }
    return x;
}
float sample(float t, const Key* keys, std::size_t count) {
    if (!count)
        return 0;
    if (t <= keys[0].time)
        return keys[0].value;
    for (std::size_t i = 1; i < count; i++) {
        auto &a = keys[i - 1], &b = keys[i];
        if (t > b.time)
            continue;
        if (b.time <= a.time)
            return b.value;
        return mix(a.value, b.value, ease(b.ease, (t - a.time) / (b.time - a.time)));
    }
    return keys[count - 1].value;
}
Pose expression(Expression id) {
    Pose p;
    auto both = [&](float open, float width, float bend) { p.left = p.right = Eye{open, width, bend}; };
    switch (id) {
    case Expression::Happy:
        both(.65f, 1.06f, 1.5f);
        p.mouth = {1.18f, 1.23f, 0, 0, 0, -.7f};
        break;
    case Expression::Curious:
        p.left = {.82f, 1, 0, 0, -.45f};
        p.right = {1.12f, 1.07f, 0, 0, .75f};
        p.tilt = -.086f;
        p.mouth = {.78f, .65f, 0, -.46f, .7f, .5f};
        break;
    case Expression::Surprised:
        both(1.22f, 1.16f, 0);
        p.stretch = 1.04f;
        p.mouth = {.43f, 0, 4.8f, 0, 0, .6f};
        break;
    case Expression::Confused:
        p.left = {.46f, 1, .15f, -1.3f};
        p.right = {1.05f, 1, 0, 0, 1.1f};
        p.tilt = .094f;
        p.mouth = {.84f, -.14f, 0, 1, -1.6f, .7f};
        break;
    case Expression::Amused:
        both(.08f, 1.4f, 2.65f);
        p.mouth = {1.16f, 1.28f, 0, 1, .9f, -1};
        p.stretch = .94f;
        break;
    case Expression::Embarrassed:
        both(.62f, 1, -.6f);
        p.tilt = .045f;
        p.gazeX = -1.8f;
        p.gazeY = 1;
        p.mouth = {.76f, .74f, 0, -1, 1.5f};
        break;
    case Expression::Sad:
        both(.58f, .88f, -.4f);
        p.left.slant = -1.6f;
        p.right.slant = 1.6f;
        p.gazeY = 1;
        p.mouth = {.8f, -.87f, 0, 0, 0, 2};
        break;
    case Expression::Focused:
        both(.62f, .94f, 0);
        p.left.slant = .9f;
        p.right.slant = -.9f;
        p.mouth = {.68f, .08f, 0, 0, -.25f, .8f};
        break;
    case Expression::Sleepy:
        both(.32f, 1.2f, -1.2f);
        p.stretch = .95f;
        p.mouth = {.77f, .45f, 0, 0, 0, .6f};
        break;
    case Expression::Annoyed:
        both(.34f, 1.2f, 0);
        p.left.slant = 1.32f;
        p.right.slant = -1.32f;
        p.mouth = {.79f, -.17f, 0, .2f, 0, 1};
        break;
    case Expression::Affectionate:
        both(.14f, 1.4f, 2.15f);
        p.tilt = -.052f;
        p.mouth = {.94f, 1.04f, 0, 0, 0, -.5f};
        break;
    case Expression::Excited:
        both(1.12f, 1.08f, 0);
        p.stretch = 1.1f;
        p.mouth = {1.22f, 1.31f, 0, 0, 0, -.43f};
        break;
    case Expression::Neutral:
    case Expression::Count:
        break;
    }
    return p;
}
Pose blend(const Pose& a, const Pose& b, float w) {
    return {mix(a.x, b.x, w),
            mix(a.y, b.y, w),
            mix(a.tilt, b.tilt, w),
            mix(a.gazeX, b.gazeX, w),
            mix(a.gazeY, b.gazeY, w),
            mix(a.stretch, b.stretch, w),
            interpolate(a.left, b.left, w),
            interpolate(a.right, b.right, w),
            interpolate(a.mouth, b.mouth, w)};
}
Scene transition(const Scene& a, const Scene& b, float progress) {
    if (progress >= 1)
        return b;
    if (progress <= 0)
        return a;
    const float w = ease(Ease::Soft, progress);
    Scene s;
    s.face = blend(a.face, b.face, w);
    // The eyes reach the subject first. Mouth and hands finish later.
    const float e = ease(Ease::Soft, progress * 1.55f);
    s.face.left = interpolate(a.face.left, b.face.left, e);
    s.face.right = interpolate(a.face.right, b.face.right, e);
    s.face.gazeX = mix(a.face.gazeX, b.face.gazeX, e);
    s.face.gazeY = mix(a.face.gazeY, b.face.gazeY, e);
    s.face.mouth = interpolate(a.face.mouth, b.face.mouth, ease(Ease::Soft, (progress - .1f) / .9f));
    s.gain = mix(a.gain, b.gain, w);
    s.beam = mix(a.beam, b.beam, w);
    s.beamLight = mix(a.beamLight, b.beamLight, w);
    // Park the pen rather than rewinding the last stroke.
    if (a.props.kind != Prop::None && b.props.kind == Prop::None) {
        s.props = a.props;
        // Lift the tip and clear the closing leaf without drawing another mark.
        const float park = ease(Ease::Smooth, (progress - .07f) / .44f);
        if (s.props.kind == Prop::Notebook && a.props.pencilY < 7) {
            s.props.pencilX = mix(a.props.pencilX, 17, park);
            s.props.pencilY = mix(a.props.pencilY, 5, park) - 17 * park * (1 - park);
            s.props.penLean = mix(a.props.penLean, .15f, park);
        }
        s.props.open *= 1 - ease(Ease::Smooth, (progress - .20f) / .48f);
        s.props.lift *= 1 - ease(Ease::Smooth, (progress - .25f) / .75f);
    } else {
        s.props = b.props;
        s.props.lift = mix(a.props.lift, b.props.lift, w);
    }
    return s;
}
void blink(Pose& p, float t, float speed) {
    constexpr Key lid[] = {{0, 1}, {.059f, 0, Ease::Soft}, {.084f, 0}, {.207f, 1, Ease::Soft}};
    p.left.open *= track(t * speed, lid);
    p.right.open *= track(t * speed - .007f, lid);
}
void Spring::follow(float target, float frequency, float dt) {
    // Closed form for a critically damped spring with a piecewise constant target.
    const float d = value - target, j = velocity + frequency * d, decay = std::exp(-frequency * dt);
    value = target + (d + j * dt) * decay;
    velocity = (velocity - frequency * j * dt) * decay;
}
} // namespace otto
