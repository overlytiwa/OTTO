#pragma once
#include "otto/animation.hpp"
#include <array>
namespace otto::ports {
// Platform boundaries. Poll and cancel must never block animation.
struct Touch {
    enum class Kind { Down, Move, Up, Cancel };
    Kind kind;
    int x, y;
    std::uint64_t timeMs;
};
struct TouchInput {
    virtual ~TouchInput() = default;
    virtual bool poll(Touch&) = 0;
};
enum class Connectivity { Offline, Connecting, Online };
struct Network {
    virtual ~Network() = default;
    virtual Connectivity status() const = 0;
    virtual void advance(std::uint64_t nowMs) = 0;
};
struct Power {
    virtual ~Power() = default;
    virtual void setDimmed(bool) = 0;
    virtual int batteryPercent() const = 0;
};
class GestureRecognizer;
// Only explicit gesture recognition can issue an activation, never a timeout alone.
class ListeningIntent {
    friend class GestureRecognizer;
    ListeningIntent() = default;

  public:
    ListeningIntent(const ListeningIntent&) = delete;
    ListeningIntent& operator=(const ListeningIntent&) = delete;
};
enum class Result { Pending, Ready, Cancelled, Error, Timeout };
using Request = std::uint32_t;
struct PcmView {
    const std::int16_t* monoSamples;
    std::size_t count;
    unsigned sampleRate;
};
struct AudioCapture {
    virtual ~AudioCapture() = default;
    virtual bool start(ListeningIntent&&, Request) = 0;
    virtual bool active() const = 0;
    // A ready view remains valid until release(). This must never cancel a submitted query.
    virtual Result poll(Request, PcmView& out) = 0;
    virtual void release(Request) = 0;
    virtual void cancel(Request) = 0;
};
struct Answer {
    std::array<std::array<char, 17>, 3> lines{};
    Expression reaction = Expression::Neutral;
};
struct BackendSettings {
    std::array<char, 256> httpsUrl{};
    std::uint32_t timeoutMs = 10000;
    bool mock = true;
};
struct AiClient {
    virtual ~AiClient() = default;
    // Own the samples before returning. Only return a validated, bounded answer.
    virtual bool submit(Request, PcmView, std::uint64_t deadlineMs) = 0;
    virtual Result poll(Request, Answer& out) = 0;
    virtual void cancel(Request) = 0;
};
struct InformationDisplay {
    virtual ~InformationDisplay() = default;
    virtual void show(const Answer&, std::uint64_t nowMs) = 0;
    virtual void dismiss() = 0;
    virtual bool visible() const = 0;
};
} // namespace otto::ports
