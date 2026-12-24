#include "otto/companion.hpp"
#include <algorithm>
namespace otto {
namespace {
constexpr std::uint32_t tickMs = 4;
constexpr float tick = tickMs * .001f;
} // namespace
Companion::Companion(Settings setup) : settings_(setup), behavior_(setup.seed) {
    settings_.sleepBrightness = std::clamp(settings_.sleepBrightness, 0.f, 1.f);
    scene_.gain = 0;
}
void Companion::enter(Phase next, Activity activity) {
    const auto old = activity_;
    source_ = scene_;
    phase_ = next;
    activity_ = activity;
    since_ = now_;
    showing_ = false;
    if (next == Phase::Idle) {
        behavior_.rest(now_, old);
        behavior_.deferBlink(now_);
    } else if (next == Phase::Attending) {
        if (old != Activity::None)
            behavior_.rest(now_, old);
        behavior_.deferBlink(now_);
        headX_ = {source_.face.x};
        headY_ = {source_.face.y};
        eyesX_ = {source_.face.gazeX};
        eyesY_ = {source_.face.gazeY};
    }
}
void Companion::power(bool on) {
    if (on == isOn())
        return;
    down_ = engaged_ = false;
    if (on) {
        behavior_.reset(now_);
        lastTouch_ = now_;
        enter(phase_ == Phase::Stopping && scene_.gain > .05f ? Phase::Waking : Phase::Starting);
    } else
        enter(Phase::Stopping);
}
void Companion::engage(bool active) {
    if (engaged_ == active)
        return;
    engaged_ = active;
    lastTouch_ = now_;
    if (active && phase_ == Phase::Acting) {
        // Interaction already holds the visible pose for its transition.
        enter(Phase::Idle);
        scene_ = {};
    }
    if (!active && phase_ == Phase::Idle) {
        behavior_.rest(now_, Activity::None);
        behavior_.deferBlink(now_);
    }
}
void Companion::power(bool on, const Scene& visible) {
    if (!on && isOn())
        scene_ = visible;
    power(on);
}
void Companion::advance(std::uint32_t ms) {
    // Carry sub-step time across host frames. The host renders once after advancement.
    std::uint64_t pending = std::uint64_t(ms) + remainder_;
    while (pending >= tickMs) {
        now_ += tickMs;
        pending -= tickMs;
        step();
    }
    remainder_ = static_cast<std::uint32_t>(pending);
}
void Companion::contactDown(int x, int y) {
    if (!isOn() || (phase_ == Phase::Starting && scene_.gain < .2f))
        return;
    lastTouch_ = now_;
    down_ = true;
    contactMove(x, y);
    if (phase_ == Phase::Asleep || (activity_ == Activity::Doze && elapsedMs() > 4700))
        enter(Phase::Waking);
    else if (phase_ != Phase::Waking && !(phase_ == Phase::Attending && scene_.props.kind != Prop::None))
        enter(Phase::Attending);
}
void Companion::contactMove(int x, int y) {
    if (!down_)
        return;
    targetX_ = std::clamp(2.f * x / (panelWidth - 1) - 1, -1.f, 1.f);
    targetY_ = std::clamp(2.f * y / (panelHeight - 1) - 1, -1.f, 1.f);
    lastTouch_ = now_;
}
void Companion::contactUp() {
    if (!down_)
        return;
    down_ = false;
    released_ = lastTouch_ = now_;
}
bool Companion::play(Activity id, int side) {
    if (!isOn() || down_ || engaged_ || id == Activity::None || id >= Activity::Count)
        return false;
    tempo_ = 1;
    side_ = side < 0 ? -1 : 1;
    enter(Phase::Acting, id);
    return true;
}
bool Companion::preview(Expression id) {
    if (!isOn() || down_ || engaged_ || id >= Expression::Count)
        return false;
    enter(Phase::Acting);
    preview_ = id;
    showing_ = true;
    return true;
}
Scene Companion::attention(float t) {
    // Let the eyes acquire contact before carrying the whole face over.
    float follow = down_ || now_ - released_ < 540 ? 1.f : 0.f;
    eyesX_.follow(targetX_ * 4.5f * follow, 36, tick);
    eyesY_.follow(targetY_ * 4.1f * follow, 36, tick);
    headX_.follow(targetX_ * 9.3f * follow, 12.8f, tick);
    headY_.follow(targetY_ * 12.1f * follow, 11.9f, tick);
    Pose p = blend({}, expression(Expression::Curious),
                   track(t, {{0, 0}, {.27f, .7f}, {.44f, .7f}, {.95f, 0}}));
    p.x = headX_.value;
    p.y = headY_.value;
    p.gazeX = eyesX_.value;
    p.gazeY = eyesY_.value;
    p.tilt = .0039f * p.x;
    p.stretch += track(t, {{0, 0}, {.16f, .058f, Ease::Out}, {.46f, 0}});
    behavior_.eyelids(p, now_);
    Scene out = transition(source_, {p}, t / .16f);
    if (source_.props.kind != Prop::None)
        out.props = transition(source_, {p}, t / .55f).props;
    return out;
}
void Companion::step() {
    auto elapsed = elapsedMs();
    float t = float(elapsed) * .001f;
    switch (phase_) {
    case Phase::Off:
        return;
    case Phase::Starting:
        scene_ = transition(source_, starting(t), t / .12f);
        if (elapsed >= startupMs) {
            lastTouch_ = now_;
            enter(Phase::Idle);
        }
        return;
    case Phase::Idle: {
        scene_ = {};
        behavior_.eyelids(scene_.face, now_);
        if (engaged_)
            return;
        auto quiet = now_ - lastTouch_;
        if (settings_.napAfterMs && quiet >= settings_.napAfterMs)
            play(Activity::Doze);
        else {
            float fatigue = settings_.napAfterMs ? float(quiet) / settings_.napAfterMs : 0;
            auto id = behavior_.choose(now_, fatigue);
            if (id != Activity::None && play(id, behavior_.side()))
                tempo_ = behavior_.tempo(fatigue);
        }
        return;
    }
    case Phase::Acting: {
        if (showing_) {
            auto pose = expression(preview_);
            float attack = preview_ == Expression::Surprised ? .14f
                           : preview_ == Expression::Sleepy  ? .82f
                                                             : .39f;
            if (preview_ == Expression::Annoyed) {
                pose = blend(pose, expression(Expression::Surprised),
                             track(t, {{0, 1}, {.19f, 1}, {.61f, 0}}));
                pose.gazeX = track(t, {{.34f, 0}, {.61f, -2.35f}, {.83f, -2.35f}, {1.07f, 0}});
                attack = .16f;
            }
            scene_ = transition(source_, {pose}, t / attack);
            if (t > 1.92f)
                scene_ = transition({pose}, {}, (t - 1.92f) / .58f);
            if (elapsed >= 2500)
                enter(Phase::Idle);
            return;
        }
        const auto& c = clip(activity_);
        float lead = source_.props.kind == Prop::None ? .145f : .55f;
        const float clipMs = elapsed * tempo_;
        scene_ = transition(source_, c.sample(clipMs * .001f, side_), t / lead);
        if (clipMs >= c.durationMs)
            enter(activity_ == Activity::Doze ? Phase::Asleep : Phase::Idle);
        return;
    }
    case Phase::Asleep:
        scene_ = resting(t, settings_.sleepBrightness);
        return;
    case Phase::Waking:
        scene_ = transition(source_, waking(t), t / .47f);
        if (elapsed >= wakeMs) {
            lastTouch_ = now_;
            enter(down_ || now_ - released_ < 550 ? Phase::Attending : Phase::Idle);
        }
        return;
    case Phase::Attending:
        scene_ = attention(t);
        if (!down_ && now_ - released_ >= 1490) {
            lastTouch_ = now_;
            enter(Phase::Idle);
        }
        return;
    case Phase::Stopping:
        scene_ = stopping(source_, t);
        if (elapsed >= shutdownMs) {
            scene_ = {};
            scene_.gain = 0;
            enter(Phase::Off);
        }
        return;
    }
}
} // namespace otto
