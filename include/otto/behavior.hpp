#pragma once
#include "otto/activities.hpp"
#include <array>
namespace otto {
class Behavior {
  public:
    explicit Behavior(std::uint32_t seed);
    void reset(std::uint64_t now);
    void rest(std::uint64_t now, Activity finished);
    Activity choose(std::uint64_t now, float fatigue);
    int side();
    float tempo(float fatigue);
    void eyelids(Pose&, std::uint64_t now);
    void deferBlink(std::uint64_t now);

  private:
    std::uint32_t random(std::uint32_t limit);
    std::uint32_t rng_;
    std::uint64_t decision_ = 0, blinkAt_ = 0;
    float speed_ = 1;
    bool doubleBlink_ = false;
    Activity last_ = Activity::None;
    std::array<std::uint64_t, static_cast<unsigned>(Activity::Count)> ready_{};
};
} // namespace otto
