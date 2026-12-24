#pragma once
#include "otto/behavior.hpp"
#include "otto/config.hpp"
namespace otto {
enum class Phase : std::uint8_t { Off, Starting, Idle, Acting, Asleep, Waking, Attending, Stopping };
class Companion {
  public:
    explicit Companion(Settings setup = {});
    void power(bool on);
    void power(bool on, const Scene& visible);
    // Keep contact and eyelid clocks live but suspend autonomous decisions.
    void engage(bool active);
    void advance(std::uint32_t deltaMs);
    // Touch points in display pixels. Contact never authorizes audio capture.
    void contactDown(int x, int y);
    void contactMove(int x, int y);
    void contactUp();
    bool play(Activity, int side = 1);
    bool preview(Expression);
    const Scene& scene() const { return scene_; }
    Phase phase() const { return phase_; }
    Activity activity() const { return activity_; }
    std::uint64_t elapsedMs() const { return now_ - since_; }
    bool isOn() const { return phase_ != Phase::Off && phase_ != Phase::Stopping; }
    bool dimmed() const { return phase_ == Phase::Asleep; }

  private:
    void enter(Phase next, Activity activity = Activity::None);
    void step();
    Scene attention(float seconds);
    Settings settings_;
    Behavior behavior_;
    Scene scene_{}, source_{};
    Phase phase_ = Phase::Off;
    Activity activity_ = Activity::None;
    Expression preview_ = Expression::Neutral;
    bool showing_ = false, down_ = false, engaged_ = false;
    float tempo_ = 1;
    std::uint64_t now_ = 0, since_ = 0, lastTouch_ = 0, released_ = 0;
    std::uint32_t remainder_ = 0;
    int side_ = 1;
    float targetX_ = 0, targetY_ = 0;
    Spring headX_{}, headY_{}, eyesX_{}, eyesY_{};
};
} // namespace otto
