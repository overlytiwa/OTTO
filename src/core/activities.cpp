#include "otto/activities.hpp"
#include "otto/book_activities.hpp"
#include <cmath>
#include <iterator>
#include <utility>
namespace otto {
namespace {
Pose tint(Pose p, Expression id, float w) {
    return blend(p, expression(id), w);
}
Scene peek(float t, int side) {
    // A speck catches one eye. Check twice, lean in, follow its fall, let it go.
    Pose p = tint(
        {}, Expression::Curious,
        track(t, {{0, 0}, {.3f, .48f}, {.74f, .48f}, {1.36f, 1}, {2.44f, 1}, {2.78f, .6f}, {3.48f, 0}}));
    p = tint(p, Expression::Surprised,
             track(t, {{2.48f, 0}, {2.66f, .86f, Ease::Out}, {2.93f, .86f}, {3.44f, 0}}));
    p = tint(p, Expression::Happy, track(t, {{3.18f, 0}, {3.76f, .81f}, {4.17f, .81f}, {4.91f, 0}}));
    p.gazeX = side * track(t, {{0, 0},
                               {.16f, 4.7f, Ease::Out},
                               {.55f, 4.7f},
                               {.71f, 2.1f},
                               {.86f, 2.1f},
                               {1.02f, 5.4f, Ease::Out},
                               {1.7f, 3.2f},
                               {2.27f, 3.2f},
                               {2.63f, 4.4f},
                               {3.27f, 1.7f},
                               {3.62f, 1.7f},
                               {3.93f, -1.6f},
                               {4.61f, 0}});
    p.gazeY = track(t, {{0, 0},
                        {.23f, -2.7f},
                        {1.66f, -2.7f},
                        {2.28f, .4f},
                        {2.65f, 3.4f, Ease::Out},
                        {3.22f, 3.4f},
                        {3.84f, 0}});
    p.x = side * track(t, {{0, 0},
                           {.46f, 1.25f},
                           {.83f, .45f},
                           {1.67f, 10.1f, Ease::Settle},
                           {2.21f, 10.1f},
                           {2.52f, 10.9f},
                           {2.86f, 8.2f},
                           {3.63f, 8.2f},
                           {4.6f, 0, Ease::Settle}});
    p.y = track(t, {{.72f, 0}, {1.62f, -3.4f}, {2.18f, -2.7f}, {2.57f, 1.2f}, {3.4f, 3.1f}, {4.66f, 0}});
    p.tilt *= side;
    p.mouth.dx *= side;
    p.mouth.skew *= side;
    if (side < 0)
        std::swap(p.left, p.right);
    blink(p, t - 3.76f);
    return {p};
}
Scene idea(float t, int side) {
    // Think, compress, catch the idea in the eyes, then let the grin arrive.
    Pose p = tint({}, Expression::Focused, track(t, {{0, 0}, {.6f, 1}, {1.72f, 1}, {1.96f, 0}}));
    p = tint(p, Expression::Excited,
             track(t, {{1.76f, 0}, {2.03f, 1, Ease::Out}, {2.47f, 1}, {3.2f, 0}}));
    p = tint(p, Expression::Amused, track(t, {{2.51f, 0}, {2.98f, 1}, {3.33f, 1}, {4.16f, 0}}));
    p.gazeX = side *
              track(t, {{0, 0}, {.23f, 2.8f}, {.95f, 2.8f}, {1.14f, 1.45f}, {1.69f, 1.45f}, {1.92f, 0}});
    p.gazeY = track(t, {{0, 0}, {.27f, -3.8f}, {1.58f, -3.8f}, {1.91f, 0}});
    p.y = track(t, {{.05f, 0},
                    {.74f, -2.3f},
                    {1.51f, -2.3f},
                    {1.79f, 1.5f},
                    {2.19f, -5.4f, Ease::Settle},
                    {2.71f, -2.6f},
                    {3.24f, .8f},
                    {4.09f, 0}});
    p.tilt = side * track(t, {{.21f, 0}, {.97f, .055f}, {1.59f, .055f}, {2.27f, 0}});
    p.stretch += track(t, {{1.54f, 0}, {1.78f, -.11f}, {2.12f, .04f}, {2.5f, 0}});
    p.mouth = blend({}, p, track(t, {{0, 0}, {.8f, 1}, {1.68f, 1}, {1.9f, .04f}, {2.36f, 1}})).mouth;
    blink(p, t - 1.69f, 1.22f);
    return {p};
}
Scene smile(float t, int side) {
    Pose p =
        tint({}, Expression::Affectionate, track(t, {{.22f, 0}, {1.05f, 1}, {1.69f, 1}, {2.67f, 0}}));
    p.tilt *= side;
    p.mouth = tint({}, Expression::Happy, track(t, {{0, 0}, {.65f, 1}, {1.79f, 1}, {2.99f, 0}})).mouth;
    p.y = track(t, {{.31f, 0}, {1.22f, 1.25f}, {1.7f, 1.25f}, {2.7f, 0}});
    return {p};
}
Scene wink(float t, int side) {
    // A playful answer to a double tap. One lid goes first, then both smile.
    auto p = tint({}, Expression::Curious, track(t, {{0, 0}, {.26f, .61f}, {.46f, .61f}, {.76f, 0}}));
    const float squeeze = track(t, {{.23f, 0}, {.36f, 1, Ease::Out}, {.62f, 1}, {.86f, 0}});
    p.left.open *= 1 - squeeze;
    p.left.width += .58f * squeeze;
    p.left.bend += 2.2f * squeeze;
    p.right.open += .08f * squeeze;
    if (side < 0)
        std::swap(p.left, p.right);
    p.tilt =
        side *
        track(t, {{.06f, 0}, {.44f, -.088f, Ease::Settle}, {.68f, -.088f}, {1.16f, .022f}, {1.9f, 0}});
    const auto joy = track(t, {{.76f, 0}, {1.04f, .9f}, {1.26f, .9f}, {1.95f, 0}});
    p = tint(p, Expression::Amused, joy);
    p.y = track(t, {{0, 0}, {.24f, 1.1f}, {.54f, -1.46f, Ease::Settle}, {1.14f, .82f}, {1.91f, 0}});
    p.stretch += track(t, {{0, 0}, {.26f, -.04f}, {.53f, .043f}, {.96f, 0}});
    p.mouth = tint({}, Expression::Happy, track(t, {{.09f, 0}, {.62f, .97f}, {1.32f, .97f}, {2.12f, 0}}))
                  .mouth;
    return {p};
}
Pose asleep() {
    Pose p = expression(Expression::Sleepy);
    p.left = p.right = {0, 1.45f, -1.7f};
    p.y = 5;
    p.tilt = .036f;
    p.mouth = {.72f, .57f, 0, 0, 0, .4f};
    return p;
}
Scene doze(float t, int) {
    // A slow blink, yawn, one last effort to stay awake, then sleep.
    Pose p = tint({}, Expression::Sleepy,
                  track(t, {{0, 0},
                            {1.2f, .88f},
                            {1.53f, .92f},
                            {1.94f, .27f},
                            {2.83f, 1},
                            {4.48f, 1},
                            {4.79f, .22f, Ease::Out},
                            {5.26f, .29f},
                            {6.17f, 1}}));
    p.y = track(t, {{0, 0},
                    {1.57f, 2.4f},
                    {2.06f, .4f},
                    {2.77f, 1.4f},
                    {3.91f, -2.3f},
                    {4.59f, 3.5f},
                    {4.93f, .1f, Ease::Settle},
                    {5.29f, .1f},
                    {6.74f, 4.4f}});
    p.tilt =
        track(t, {{0, 0}, {1.45f, .041f}, {2.11f, 0}, {4.58f, -.04f}, {5.15f, .013f}, {6.86f, .036f}});
    float yawn = track(t, {{2.54f, 0}, {3.54f, 1}, {3.84f, 1}, {4.62f, 0}});
    p.mouth.width = mix(p.mouth.width, .56f, yawn);
    p.mouth.curve *= 1 - yawn;
    p.mouth.gap = 6.5f * yawn;
    p.stretch += .11f * yawn;
    p.left.open *= 1 - yawn;
    p.right.open *= 1 - yawn;
    blink(p, t - 1.13f, .38f);
    blink(p, t - 5.53f, .42f);
    return {blend(p, asleep(), ease(Ease::Smooth, (t - 5.87f) / 1.18f))};
}
Scene still(float, int) {
    return {};
}
constexpr Clip library[] = {{"Idle", 0, 0, 0, still},
                            {"Peek", 5000, 20500, 47, peek},
                            {"Idea", 4270, 34500, 23, idea},
                            {"Smile", 3080, 14700, 30, smile},
                            {"Doze", 7120, 0, 0, doze},
                            {"Writing", 13300, 70000, 28, writing},
                            {"Reading", 13300, 61000, 26, reading},
                            {"Daydream", 5700, 24000, 23, daydream},
                            {"Wink", 2180, 45500, 12, wink}};
static_assert(std::size(library) == static_cast<unsigned>(Activity::Count));
} // namespace
const Clip& clip(Activity id) {
    auto i = static_cast<unsigned>(id);
    return library[i < std::size(library) ? i : 0];
}
Scene resting(float t, float brightness) {
    float breath = .5f - .5f * std::cos(t * 1.39f);
    Pose p = asleep();
    p.y -= .73f * breath;
    p.stretch += .035f * breath;
    return {p, {}, mix(1, brightness, ease(Ease::Smooth, t / 2.6f))};
}
Scene waking(float t) {
    Pose p = blend(asleep(), {}, track(t, {{0, 0}, {.8f, .58f}, {1.14f, .75f}, {1.69f, 1}}));
    p.left.open = track(t, {{0, 0}, {.43f, .29f}, {.77f, .12f}, {1.31f, 1, Ease::Settle}});
    p.right.open = track(t, {{.08f, 0}, {.46f, .41f}, {.79f, .12f}, {1.27f, 1, Ease::Settle}});
    p.y = track(t, {{0, 5}, {.68f, 5.51f}, {1.38f, -2.4f, Ease::Settle}, {2.1f, 0}});
    p.stretch += track(t, {{.37f, 0}, {.72f, -.06f}, {1.29f, .13f}, {1.99f, 0}});
    blink(p, t - 1.56f);
    return {p};
}
Scene starting(float t) {
    Pose p;
    p.left.open = track(t, {{.81f, 0}, {1.36f, 1, Ease::Settle}});
    p.right.open = track(t, {{.86f, 0}, {1.41f, 1, Ease::Settle}});
    p.y = track(t, {{.65f, 3}, {1.52f, -.7f}, {1.76f, 0}});
    p.gazeX =
        track(t, {{1.88f, 0}, {2.1f, -3.2f}, {2.33f, -3.2f}, {2.65f, 2.6f}, {2.8f, 2.6f}, {3.12f, 0}});
    p.gazeY = track(t, {{1.93f, 0}, {2.21f, -1.2f}, {2.41f, -1.2f}, {2.94f, 0}});
    p.x = track(t, {{1.94f, 0}, {2.4f, -1.4f}, {2.87f, 1.2f}, {3.27f, 0}});
    p.mouth.curve = track(t, {{2.37f, .03f}, {3.39f, 1, Ease::Settle}});
    p.mouth.width = track(t, {{2.53f, .65f}, {3.27f, 1}});
    blink(p, t - 1.58f);
    return {p,
            {},
            track(t, {{.6f, 0}, {.88f, 1}}),
            track(t, {{.21f, .012f}, {.55f, .86f, Ease::Out}, {.69f, .93f}}),
            track(t, {{.06f, 0}, {.15f, 1}, {.44f, 1}, {.72f, 0}})};
}
Scene stopping(const Scene& source, float t) {
    if (source.gain < .02f && source.beamLight > 0) {
        Scene line = source;
        line.gain = 0;
        line.beam *= 1 - ease(Ease::Smooth, t / .32f);
        line.beamLight *= 1 - ease(Ease::Soft, (t - .23f) / .15f);
        return line;
    }
    Pose closed = asleep();
    closed.tilt = 0;
    closed.y = 1.3f;
    Scene s = transition(source, {closed, {}, source.gain}, t / .62f);
    s.gain *= track(t, {{.63f, 1}, {.89f, 0}});
    s.beam += track(t, {{.68f, 0}, {.86f, .88f}, {1.16f, .012f}, {1.3f, .012f}});
    s.beamLight += track(t, {{.68f, 0}, {.86f, 1}, {1.17f, 1}, {1.31f, 0}});
    return s;
}
} // namespace otto
