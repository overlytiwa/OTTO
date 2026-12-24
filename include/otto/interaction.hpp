#pragma once
#include "otto/companion.hpp"
#include "otto/services.hpp"
namespace otto::ports {
enum class Gesture { None, Single, Double, Rapid };
class GestureRecognizer {
  public:
    void feed(Touch, Phase);
    Gesture advance(std::uint64_t nowMs);
    bool listen(AudioCapture&, Request);
    bool testMicrophone(AudioCapture& capture, Request id) {
        cancel();
        return capture.start(ListeningIntent{}, id);
    }
    void cancel();

  private:
    int x_ = 0, y_ = 0;
    unsigned taps_ = 0;
    std::uint64_t began_ = 0, ended_ = 0;
    bool pressed_ = false, eligible_ = false, intent_ = false;
};

enum class InteractionPhase { Quiet, Listening, Thinking, Reaction, Answer, Error, Returning };
struct Feedback {
    Answer answer{};
    float text = 0.f;
    bool recording = false, error = false;
};
class Interaction final : public InformationDisplay {
  public:
    Interaction(Companion&, AudioCapture&, AiClient&, Network&);
    void touch(Touch);
    void advance(std::uint64_t nowMs);
    void cancel(bool restoreFace = true);
    void power(bool on);
    void setTimeout(std::uint32_t ms);
    bool microphoneTest();
    InteractionPhase phase() const { return phase_; }
    Feedback feedback() const;
    Scene scene() const;
    void show(const Answer&, std::uint64_t nowMs) override;
    void dismiss() override { cancel(); }
    bool visible() const override { return phase_ == InteractionPhase::Answer; }

  private:
    void enter(InteractionPhase);
    void error(const char*);
    Companion& companion_;
    AudioCapture& audio_;
    AiClient& ai_;
    Network& network_;
    GestureRecognizer gestures_;
    InteractionPhase phase_ = InteractionPhase::Quiet;
    std::uint64_t now_ = 0, since_ = 0, deadline_ = 0;
    std::uint32_t timeoutMs_ = 10000;
    Request request_ = 0;
    Scene source_{};
    Answer answer_{};
    bool swallow_ = false, errorWasShowing_ = false;
    float returnText_ = 0;
    Feedback shutdownText_{};
    Gesture pending_ = Gesture::None;
    std::uint64_t pendingUntil_ = 0;
};
} // namespace otto::ports
