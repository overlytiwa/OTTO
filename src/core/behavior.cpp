#include "otto/behavior.hpp"
namespace otto {
Behavior::Behavior(std::uint32_t seed) : rng_(seed ? seed : 1u) {}
std::uint32_t Behavior::random(std::uint32_t limit) {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_ % limit;
}
int Behavior::side() {
    return random(2) ? 1 : -1;
}
float Behavior::tempo(float fatigue) {
    return .94f + .01f * random(14) - .07f * fatigue;
}
void Behavior::reset(std::uint64_t now) {
    ready_.fill(0);
    last_ = Activity::None;
    rest(now, Activity::None);
    deferBlink(now);
}
void Behavior::rest(std::uint64_t now, Activity finished) {
    if (finished != Activity::None) {
        ready_[static_cast<unsigned>(finished)] = now + clip(finished).cooldownMs;
        last_ = finished;
    }
    decision_ = now + 3200 + random(7400);
}
Activity Behavior::choose(std::uint64_t now, float fatigue) {
    if (now < decision_)
        return Activity::None;
    decision_ = now + 1600 + random(4100);
    // Quiet is itself a choice. Fatigue favors less energetic performances.
    unsigned total = fatigue > .72f ? 55 : 21;
    std::array<unsigned, static_cast<unsigned>(Activity::Count)> weights{};
    for (unsigned i = 1; i < weights.size(); i++) {
        auto id = static_cast<Activity>(i);
        if (id == last_ || ready_[i] > now)
            continue;
        weights[i] = clip(id).weight;
        if (id == Activity::Smile && fatigue > .55f)
            weights[i] *= 2;
        total += weights[i];
    }
    auto pick = random(total);
    for (unsigned i = 1; i < weights.size(); i++) {
        if (pick < weights[i])
            return static_cast<Activity>(i);
        pick -= weights[i];
    }
    return Activity::None;
}
void Behavior::deferBlink(std::uint64_t now) {
    blinkAt_ = now + 1850 + random(4200);
    speed_ = .88f + random(37) * .01f;
    doubleBlink_ = random(100) < 14;
}
void Behavior::eyelids(Pose& p, std::uint64_t now) {
    if (now < blinkAt_)
        return;
    float t = float(now - blinkAt_) * .001f;
    blink(p, t, speed_);
    if (doubleBlink_)
        blink(p, t - .306f, speed_ * 1.11f);
    if (t > .6f)
        deferBlink(now);
}
} // namespace otto
